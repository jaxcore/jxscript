/* Phase one: precise instants, independent of calendar and zone providers. */
#define INSTANT_LIMIT_SECONDS INT64_C(8640000000000)
static bool instant_in_range(JSTemporalInstant instant)
{
    return instant.seconds >= -INSTANT_LIMIT_SECONDS &&
           (instant.seconds < INSTANT_LIMIT_SECONDS ||
            (instant.seconds == INSTANT_LIMIT_SECONDS && instant.nanos == 0));
}

static void js_instant_finalizer(JSRuntime *rt, JSValueConst val)
{
    js_free_rt(rt, JS_GetOpaque(val, JS_CLASS_TEMPORAL_INSTANT));
}

static JSValue instant_new(JSContext *ctx, JSValueConst target, JSTemporalInstant instant)
{
    if (!instant_in_range(instant))
        return JS_ThrowRangeError(ctx, "instant outside supported range");
    JSValue obj = js_create_from_ctor(ctx, target, JS_CLASS_TEMPORAL_INSTANT);
    if (JS_IsException(obj))
        return obj;
    JSTemporalInstant *data = js_malloc(ctx, sizeof(*data));
    if (!data) {
        JS_FreeValue(ctx, obj);
        return JS_EXCEPTION;
    }
    *data = instant;
    JS_SetOpaqueInternal(obj, data);
    return obj;
}

static int instant_read_ns(JSContext *ctx, JSValueConst arg, JSTemporalInstant *out)
{
    JSValue bigint = JS_ToBigInt(ctx, arg);
    if (JS_IsException(bigint))
        return -1;
    /* Reject huge values before allocating a decimal representation. */
    JSBigIntBuf buf;
    JSBigInt *value = JS_ToBigIntBuf(ctx, &buf, bigint);
    if (value->len > (75 + JS_LIMB_BITS - 1) / JS_LIMB_BITS) {
        JS_FreeValue(ctx, bigint);
        JS_ThrowRangeError(ctx, "instant outside supported range");
        return -1;
    }
    JSValue str = js_bigint_to_string(ctx, bigint);
    JS_FreeValue(ctx, bigint);
    if (JS_IsException(str))
        return -1;
    JSString *digits = JS_VALUE_GET_STRING(str);
    bool negative = string_get(digits, 0) == '-';
    int count = digits->len - negative;
    int64_t sec = 0, ns = 0;
    if (count <= 22) {
        for (int i = 0; i < count; i++) {
            int digit = string_get(digits, i + negative) - '0';
            if (i < count - 9)
                sec = sec * 10 + digit;
            else
                ns = ns * 10 + digit;
        }
    } else {
        sec = INSTANT_LIMIT_SECONDS + 1;
    }
    JS_FreeValue(ctx, str);
    *out = instant_normalize(negative ? -sec : sec, negative ? -ns : ns);
    return 0;
}

static JSValue instant_from_ns(JSContext *ctx, JSValueConst target, JSValueConst arg)
{
    JSTemporalInstant instant;
    if (instant_read_ns(ctx, arg, &instant))
        return JS_EXCEPTION;
    return instant_new(ctx, target, instant);
}

static JSValue js_instant_constructor(JSContext *ctx, JSValueConst target,
                                      int argc, JSValueConst *argv)
{
    return instant_from_ns(ctx, target, argv[0]);
}

static const char *instant_digits(const char *p, int n, int *v)
{
    int value = 0;
    for (int i = 0; i < n; i++, p++) {
        if (*p < '0' || *p > '9')
            return NULL;
        value = value * 10 + *p - '0';
    }
    *v = value;
    return p;
}

static const char *instant_clock(const char *p, bool offset, int64_t *ns)
{
    int h, m = 0, s = 0, frac = 0;
    p = instant_digits(p, 2, &h);
    if (!p || h > 23)
        return NULL;
    bool colon = *p == ':';
    if (colon || (*p >= '0' && *p <= '9')) {
        p = instant_digits(p + colon, 2, &m);
        if (!p || m > 59)
            return NULL;
        if (colon ? *p == ':' : (*p >= '0' && *p <= '9')) {
            p = instant_digits(p + colon, 2, &s);
            if (!p || s > (offset ? 59 : 60))
                return NULL;
            if (*p == '.' || *p == ',') {
                int count = 0;
                for (++p; *p >= '0' && *p <= '9' && count < 9; p++, count++)
                    frac = frac * 10 + *p - '0';
                if (!count)
                    return NULL;
                while (count++ < 9)
                    frac *= 10;
            }
        }
    }
    *ns = ((int64_t)h * 3600 + m * 60 + (s == 60 ? 59 : s)) * INSTANT_NS_PER_SECOND + frac;
    return p;
}

static bool instant_ascii_alnum(int c)
{
    return (c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z');
}

static bool instant_annotations(const char *p)
{
    bool zone = false, calendar = false, critical_calendar = false;
    while (*p == '[') {
        const char *start = ++p;
        bool critical = *start == '!';
        start += critical;
        const char *end = strchr(start, ']');
        if (!end || start == end)
            return false;
        const char *eq = memchr(start, '=', end - start);
        if (eq) {
            if (eq == start || eq + 1 == end ||
                !((*start >= 'a' && *start <= 'z') || *start == '_'))
                return false;
            for (const char *q = start; q < eq; q++) {
                if (!((*q >= 'a' && *q <= 'z') || (*q >= '0' && *q <= '9') || *q == '-' || *q == '_'))
                    return false;
            }
            for (const char *q = eq + 1; q < end; q++) {
                if (!(instant_ascii_alnum(*q) || (*q == '-' && q != eq + 1 && q + 1 != end && q[-1] != '-')))
                    return false;
            }
            bool is_calendar = eq - start == 4 && !memcmp(start, "u-ca", 4);
            if ((critical && !is_calendar) || (is_calendar && calendar && (critical || critical_calendar)))
                return false;
            calendar |= is_calendar;
            critical_calendar |= is_calendar && critical;
        } else {
            if (zone || calendar)
                return false;
            zone = true;
            const char *q = start;
            int sign;
            if (instant_sign(&q, &sign)) {
                int h, m;
                q = instant_digits(q, 2, &h);
                if (!q || h > 23)
                    return false;
                if (q != end) {
                    q = instant_digits(q + (*q == ':'), 2, &m);
                    if (!q || q != end || m > 59)
                        return false;
                }
            } else {
                for (; q < end; q++) {
                    if (!(instant_ascii_alnum(*q) || strchr("_-+./", *q)))
                        return false;
                }
            }
        }
        p = end + 1;
    }
    return *p == '\0';
}

static bool instant_parse(const char *p, JSTemporalInstant *result)
{
    int sign = 1, year, month, day;
    bool extended = instant_sign(&p, &sign);
    p = instant_digits(p, extended ? 6 : 4, &year);
    if (!p || (sign < 0 && year == 0))
        return false;
    year *= sign;
    bool dash = *p == '-';
    p = instant_digits(p + dash, 2, &month);
    if (!p || month < 1 || month > 12 || (dash && *p != '-'))
        return false;
    p = instant_digits(p + dash, 2, &day);
    if (!p || day < 1 || day > month_days[month - 1] + (month == 2 && days_in_year(year) == 366))
        return false;
    if (*p != 'T' && *p != 't' && *p != ' ')
        return false;
    int64_t clock, offset = 0;
    p = instant_clock(p + 1, false, &clock);
    if (!p)
        return false;
    if (*p == 'Z' || *p == 'z') {
        p++;
    } else {
        if (!instant_sign(&p, &sign))
            return false;
        p = instant_clock(p, true, &offset);
        if (!p)
            return false;
        offset *= sign;
    }
    if (!instant_annotations(p))
        return false;

    int64_t days = days_from_year(year) + day - 1;
    for (int i = 1; i < month; i++)
        days += month_days[i - 1] + (i == 2 && days_in_year(year) == 366);
    *result = instant_normalize(days * 86400, clock - offset);
    return instant_in_range(*result);
}

static bool zoned_get_instant(JSValueConst value, JSTemporalInstant *out);
typedef struct {
    int seconds;
    bool utc;
#ifdef JAXCORE_JS_TEMPORAL_NAMED_ZONES
    struct JXTemporalMacZone *named;
#endif
} TemporalZone;

static int temporal_zone_read(JSContext *ctx, JSValueConst value, bool allow_iso, TemporalZone *zone);
static int temporal_zone_offset(const TemporalZone *zone, int64_t second);
static void temporal_offset_text(int seconds, bool round_minute, char out[12]);

static int instant_to_record(JSContext *ctx, JSValueConst value, JSTemporalInstant *out)
{
    JSTemporalInstant *instant = JS_GetOpaque(value, JS_CLASS_TEMPORAL_INSTANT);
    if (instant) {
        *out = *instant;
        return 0;
    }
    if (zoned_get_instant(value, out))
        return 0;
    JSValue primitive = JS_ToPrimitive(ctx, value, HINT_STRING);
    if (JS_IsException(primitive))
        return -1;
    if (!JS_IsString(primitive)) {
        JS_FreeValue(ctx, primitive);
        JS_ThrowTypeError(ctx, "expected an instant or ISO timestamp");
        return -1;
    }
    size_t len;
    const char *text = JS_ToCStringLen(ctx, &len, primitive);
    JS_FreeValue(ctx, primitive);
    if (!text)
        return -1;
    bool valid = strlen(text) == len && instant_parse(text, out);
    JS_FreeCString(ctx, text);
    if (!valid) {
        JS_ThrowRangeError(ctx, "invalid ISO timestamp");
        return -1;
    }
    return 0;
}

static JSValue js_instant_from(JSContext *ctx, JSValueConst self,
                               int argc, JSValueConst *argv)
{
    JSTemporalInstant instant;
    if (instant_to_record(ctx, argv[0], &instant))
        return JS_EXCEPTION;
    return instant_new(ctx, JS_UNDEFINED, instant);
}

static JSValue instant_from_milliseconds(JSContext *ctx, double ms)
{
    if (!isfinite(ms) || fabs(ms) > 8640000000000000.0 || trunc(ms) != ms)
        return JS_ThrowRangeError(ctx, "invalid epoch milliseconds");
    int64_t millis = ms;
    return instant_new(ctx, JS_UNDEFINED, instant_normalize(millis / 1000,
                                                          millis % 1000 * 1000000));
}

static JSValue js_date_toTemporalInstant(JSContext *ctx, JSValueConst self,
                                         int argc, JSValueConst *argv)
{
    double ms;
    if (JS_ThisTimeValue(ctx, &ms, self))
        return JS_EXCEPTION;
    return instant_from_milliseconds(ctx, ms);
}

static JSValue js_instant_from_epoch(JSContext *ctx, JSValueConst self,
                                     int argc, JSValueConst *argv, int ns)
{
    if (ns)
        return instant_from_ns(ctx, JS_UNDEFINED, argv[0]);
    double ms;
    if (JS_ToFloat64(ctx, &ms, argv[0]))
        return JS_EXCEPTION;
    return instant_from_milliseconds(ctx, ms);
}

static JSValue instant_epoch_value(JSContext *ctx, const JSTemporalInstant *p, int ns)
{
    if (!ns)
        return JS_NewInt64(ctx, p->seconds * 1000 + p->nanos / 1000000);
    int64_t seconds = p->seconds;
    unsigned nanos = p->nanos;
    bool negative = seconds < 0;
    if (negative) {
        seconds = -seconds;
        if (nanos) {
            seconds--;
            nanos = INSTANT_NS_PER_SECOND - nanos;
        }
    }
    char text[32];
    if (seconds)
        snprintf(text, sizeof(text), "%s%" PRId64 "%09u", negative ? "-" : "", seconds, nanos);
    else
        snprintf(text, sizeof(text), "%s%u", negative ? "-" : "", nanos);
    JSValue str = JS_NewString(ctx, text);
    if (JS_IsException(str))
        return str;
    return JS_StringToBigIntErr(ctx, str);
}

static JSValue js_instant_epoch(JSContext *ctx, JSValueConst self, int ns)
{
    const JSTemporalInstant *p = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_INSTANT);
    return p ? instant_epoch_value(ctx, p, ns) : JS_EXCEPTION;
}

static int instant_compare(JSTemporalInstant a, JSTemporalInstant b)
{
    if (a.seconds != b.seconds)
        return a.seconds < b.seconds ? -1 : 1;
    return (a.nanos > b.nanos) - (a.nanos < b.nanos);
}

static JSValue js_instant_compare(JSContext *ctx, JSValueConst self,
                                  int argc, JSValueConst *argv, int equals)
{
    JSTemporalInstant a, b;
    if (equals) {
        JSTemporalInstant *p = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_INSTANT);
        if (!p)
            return JS_EXCEPTION;
        a = *p;
    } else if (instant_to_record(ctx, argv[0], &a)) {
        return JS_EXCEPTION;
    }
    if (instant_to_record(ctx, argv[!equals], &b))
        return JS_EXCEPTION;
    int cmp = instant_compare(a, b);
    return equals ? js_bool(cmp == 0) : js_int32(cmp);
}

static JSValue js_instant_value_of(JSContext *ctx, JSValueConst self,
                                   int argc, JSValueConst *argv)
{
    return JS_ThrowTypeError(ctx, "cannot convert Temporal.Instant to a primitive number");
}

static int instant_option(JSContext *ctx, JSValueConst options, const char *key,
                          const char *const *values, int count, bool plural)
{
    JSValue value = JS_GetPropertyStr(ctx, options, key);
    if (JS_IsException(value))
        return -2;
    if (JS_IsUndefined(value))
        return -1;
    size_t len;
    const char *str = JS_ToCStringLen(ctx, &len, value);
    JS_FreeValue(ctx, value);
    if (!str)
        return -2;
    for (int i = 0; i < count; i++) {
        size_t n = strlen(values[i]);
        if ((len == n || (plural && len == n + 1 && str[n] == 's')) &&
            !memcmp(str, values[i], n)) {
            JS_FreeCString(ctx, str);
            return i;
        }
    }
    JS_FreeCString(ctx, str);
    JS_ThrowRangeError(ctx, "invalid %s", key);
    return -2;
}

static JSValue js_instant_string(JSContext *ctx, JSValueConst self,
                                 int argc, JSValueConst *argv, int json)
{
    JSTemporalInstant *p = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_INSTANT);
    if (!p)
        return JS_EXCEPTION;
    JSTemporalInstant instant = *p;
    int precision = -1, mode = -1, unit = -1;
    TemporalZone zone_spec = { .utc = true };
    bool offset_output = false;
    enum { CEIL, FLOOR, EXPAND, TRUNC, HALF_CEIL, HALF_FLOOR, HALF_EXPAND, HALF_TRUNC, HALF_EVEN };
    if (!json && argc && !JS_IsUndefined(argv[0])) {
        static const char *const modes[] = {
            "ceil", "floor", "expand", "trunc", "halfCeil", "halfFloor", "halfExpand", "halfTrunc", "halfEven"
        };
        static const char *const units[] = {
            "nanosecond", "microsecond", "millisecond", "second", "minute",
            "hour", "day", "week", "month", "year"
        };
        JSValueConst options = argv[0];
        if (!JS_IsObject(options))
            return JS_ThrowTypeError(ctx, "expected options object");
        JSValue digits = JS_GetPropertyStr(ctx, options, "fractionalSecondDigits");
        if (JS_IsException(digits))
            return JS_EXCEPTION;
        if (JS_IsNumber(digits)) {
            double n = JS_VALUE_GET_TAG(digits) == JS_TAG_INT ?
                       JS_VALUE_GET_INT(digits) : floor(JS_VALUE_GET_FLOAT64(digits));
            if (!(n >= 0 && n <= 9))
                return JS_ThrowRangeError(ctx, "invalid fractionalSecondDigits");
            precision = n;
        } else if (!JS_IsUndefined(digits)) {
            size_t len;
            const char *str = JS_ToCStringLen(ctx, &len, digits);
            JS_FreeValue(ctx, digits);
            if (!str)
                return JS_EXCEPTION;
            bool auto_digits = len == 4 && !memcmp(str, "auto", 4);
            JS_FreeCString(ctx, str);
            if (!auto_digits)
                return JS_ThrowRangeError(ctx, "invalid fractionalSecondDigits");
        }
        mode = instant_option(ctx, options, "roundingMode", modes, countof(modes), false);
        if (mode == -2)
            return JS_EXCEPTION;
        unit = instant_option(ctx, options, "smallestUnit", units, countof(units), true);
        if (unit == -2)
            return JS_EXCEPTION;
        JSValue tz = JS_GetPropertyStr(ctx, options, "timeZone");
        if (JS_IsException(tz))
            return JS_EXCEPTION;
        if (!JS_IsUndefined(tz)) {
            int status = temporal_zone_read(ctx, tz, true, &zone_spec);
            JS_FreeValue(ctx, tz);
            if (status < 0)
                return JS_EXCEPTION;
            offset_output = true;
        }
        if (unit > 4)
            return JS_ThrowRangeError(ctx, "invalid smallestUnit");
        if (unit >= 0)
            precision = unit == 4 ? 0 : 9 - 3 * unit;
    }
    if (precision >= 0 && precision < 9) {
        int64_t step = 1, rem;
        bool odd;
        if (unit == 4) {
            step = 60LL * INSTANT_NS_PER_SECOND;
            int64_t minutes = floor_div_int64(instant.seconds, 60);
            rem = (instant.seconds - minutes * 60) * INSTANT_NS_PER_SECOND + instant.nanos;
            odd = minutes % 2 != 0;
        } else {
            for (int i = precision; i < 9; i++)
                step *= 10;
            rem = instant.nanos % step;
            odd = ((instant.seconds & 1) * (INSTANT_NS_PER_SECOND / step) + instant.nanos / step) & 1;
        }
        /* Instant formatting rounds along the timeline from its lower end. */
        bool up = false;
        if (rem) {
            switch (mode) {
            case CEIL: case EXPAND:
                up = true;
                break;
            case HALF_CEIL: case HALF_FLOOR: case HALF_EXPAND: case HALF_TRUNC: case HALF_EVEN:
                up = rem * 2 > step ||
                     (rem * 2 == step && (mode == HALF_CEIL || mode == HALF_EXPAND ||
                                          (mode == HALF_EVEN && odd)));
                break;
            default:
                break;
            }
        }
        instant = instant_normalize(instant.seconds, instant.nanos - rem + (up ? step : 0));
        if (!instant_in_range(instant))
            return JS_ThrowRangeError(ctx, "rounded instant outside supported range");
    }
    int offset = temporal_zone_offset(&zone_spec, instant.seconds);
    int64_t local = instant.seconds + offset;
    int64_t days = floor_div_int64(local, 86400);
    int seconds = local - days * 86400;
    int year = year_from_days(&days), month = 0;
    while (month < 11) {
        int length = month_days[month] + (month == 1 && days_in_year(year) == 366);
        if (days < length)
            break;
        days -= length;
        month++;
    }
    char text[48], fraction[12], zone[12] = "Z";
    char *out = text;
    out += (year >= 0 && year <= 9999) ? sprintf(out, "%04d", year) : sprintf(out, "%+07d", year);
    out += sprintf(out, "-%02d-%02dT%02d:%02d", month + 1, (int)days + 1,
                   seconds / 3600, seconds / 60 % 60);
    if (unit != 4)
        out += sprintf(out, ":%02d", seconds % 60);
    snprintf(fraction, sizeof(fraction), "%09u", (unsigned)instant.nanos);
    if (precision < 0) {
        precision = 9;
        while (precision && fraction[precision - 1] == '0')
            precision--;
    }
    if (precision) {
        *out++ = '.';
        memcpy(out, fraction, precision);
        out += precision;
    }
    if (offset_output)
        temporal_offset_text(offset, true, zone);
    strcpy(out, zone);
    return JS_NewString(ctx, text);
}

#if JX_INTL_LEVEL
static JSValue js_temporal_locale_string(JSContext *ctx, JSValueConst receiver,
                                          int argc, JSValueConst *argv, int type)
{
    if (JS_GetClassID(receiver) != type)
        return JS_ThrowTypeError(ctx, "incompatible Temporal receiver");
    JSValueConst args[] = {receiver, argc > 0 ? argv[0] : JS_UNDEFINED,
                            argc > 1 ? argv[1] : JS_UNDEFINED, js_int32(4)};
    return js_call_number_formatter(ctx, countof(args), args);
}
#define TEMPORAL_LOCALE(type) JS_CFUNC_MAGIC_DEF("toLocaleString", 0, js_temporal_locale_string, type),
#else
#define TEMPORAL_LOCALE(type)
#endif

#include "jaxcore-temporal-duration.inc"
#include "jaxcore-temporal-plain.inc"
#include "jaxcore-temporal-zoned.inc"

static const JSCFunctionListEntry instant_static[] = {
    JS_CFUNC_DEF("from", 1, js_instant_from),
    JS_CFUNC_MAGIC_DEF("fromEpochMilliseconds", 1, js_instant_from_epoch, 0),
    JS_CFUNC_MAGIC_DEF("fromEpochNanoseconds", 1, js_instant_from_epoch, 1),
    JS_CFUNC_MAGIC_DEF("compare", 2, js_instant_compare, 0),
};

static const JSCFunctionListEntry instant_proto[] = {
    TEMPORAL_LOCALE(JS_CLASS_TEMPORAL_INSTANT)
    JS_CGETSET_MAGIC_DEF("epochMilliseconds", js_instant_epoch, NULL, 0),
    JS_CGETSET_MAGIC_DEF("epochNanoseconds", js_instant_epoch, NULL, 1),
    JS_CFUNC_MAGIC_DEF("add", 1, js_instant_arithmetic, 0),
    JS_CFUNC_MAGIC_DEF("subtract", 1, js_instant_arithmetic, 1),
    JS_CFUNC_MAGIC_DEF("since", 1, js_instant_difference, 1),
    JS_CFUNC_MAGIC_DEF("until", 1, js_instant_difference, 0),
    JS_CFUNC_DEF("round", 1, js_instant_round),
    JS_CFUNC_MAGIC_DEF("equals", 1, js_instant_compare, 1),
    JS_CFUNC_DEF("toZonedDateTimeISO", 1, js_instant_to_zoned),
    JS_CFUNC_MAGIC_DEF("toString", 0, js_instant_string, 0),
    JS_CFUNC_MAGIC_DEF("toJSON", 0, js_instant_string, 1),
    JS_CFUNC_DEF("valueOf", 0, js_instant_value_of),
    JS_PROP_STRING_DEF("[Symbol.toStringTag]", "Temporal.Instant", JS_PROP_CONFIGURABLE),
};

static int js_add_temporal(JSContext *ctx)
{
    static const JSClassShortDef instant_class = { JS_ATOM_Object, js_instant_finalizer, NULL };
    if (!JS_IsRegisteredClass(ctx->rt, JS_CLASS_TEMPORAL_INSTANT) &&
        init_class_range(ctx->rt, &instant_class, JS_CLASS_TEMPORAL_INSTANT, 1))
        return -1;
    JSValue ctor = JS_NewCConstructor(ctx, JS_CLASS_TEMPORAL_INSTANT, "Instant",
                                     js_instant_constructor, 1, JS_CFUNC_constructor, 0,
                                     JS_UNDEFINED, instant_static, countof(instant_static),
                                     instant_proto, countof(instant_proto), JS_NEW_CTOR_NO_GLOBAL);
    if (JS_IsException(ctor))
        return -1;
    JSValue ns = JS_NewObject(ctx);
    if (JS_IsException(ns)) {
        JS_FreeValue(ctx, ctor);
        return -1;
    }
    if (JS_DefinePropertyValueStr(ctx, ns, "Instant", ctor, JS_PROP_WRITABLE | JS_PROP_CONFIGURABLE) < 0 ||
        JS_DefinePropertyValue(ctx, ns, JS_ATOM_Symbol_toStringTag,
                               JS_NewString(ctx, "Temporal"), JS_PROP_CONFIGURABLE) < 0) {
        JS_FreeValue(ctx, ns);
        return -1;
    }
    if (js_add_temporal_duration(ctx, ns) < 0 || js_add_temporal_plain(ctx, ns) < 0 ||
        js_add_temporal_zoned(ctx, ns) < 0 || js_add_temporal_now(ctx, ns) < 0) {
        JS_FreeValue(ctx, ns);
        return -1;
    }
    return JS_DefinePropertyValueStr(ctx, ctx->global_obj, "Temporal", ns,
                                     JS_PROP_WRITABLE | JS_PROP_CONFIGURABLE) < 0 ? -1 : 0;
}

#if JX_INTL_LEVEL
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
#include "jaxcore-temporal-calendar-labels.inc"
#endif
static JSValue js_temporal_calendar_ids(JSContext *ctx)
{
    JSValue array = JS_NewArray(ctx);
    if (JS_IsException(array))
        return array;
    for (int i = 0; i < countof(calendar_ids); i++) {
        if (JS_DefinePropertyValueUint32(ctx, array, i, JS_NewString(ctx, calendar_ids[i]), JS_PROP_C_W_E) < 0) {
            JS_FreeValue(ctx, array);
            return JS_EXCEPTION;
        }
    }
    return array;
}

static JSValue js_temporal_intl(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    if (argc == 0)
        return js_temporal_calendar_ids(ctx);
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (argc == 5) {
        /* CLDR English/French labels, in leap-year order, plus common Adar. */
        static const char *const labels[3][14] = {
            {"Tishri", "Heshvan", "Kislev", "Tevet", "Shevat", "Adar I", "Adar II", "Nisan", "Iyar", "Sivan", "Tamuz", "Av", "Elul", "Adar"},
            {"tichri", "hèchvan", "kislev", "téveth", "chevat", "adar I", "adar II", "nissan", "iyar", "sivan", "tamouz", "av", "éloul", "adar"},
            {"tich.", "hèch.", "kis.", "tév.", "chev.", "ad.I", "ad.II", "nis.", "iyar", "siv.", "tam.", "av", "él.", "adar"},
        };
        int32_t month, width, year;
        if (JS_ToInt32(ctx, &month, argv[1]) || JS_ToInt32(ctx, &width, argv[3]) ||
            JS_ToInt32(ctx, &year, argv[4]))
            return JS_EXCEPTION;
        bool leap = hebrew_leap(year);
        if (month < 0 || month >= 12 + leap)
            return JS_ThrowRangeError(ctx, "invalid localized Hebrew month");
        if (width == 5) {
            char number[3];
            snprintf(number, sizeof(number), "%d", month + 1 + (!leap && month >= 5));
            return JS_NewString(ctx, number);
        }
        int slot = leap || month < 5 ? month : month == 5 ? 13 : month + 1;
        return JS_NewString(ctx, labels[JS_ToBool(ctx, argv[2]) ? (width == 3 ? 2 : 1) : 0][slot]);
    }
#endif
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (argc == 4) {
        size_t len;
        const char *id = JS_ToCStringLen(ctx, &len, argv[0]);
        if (!id)
            return JS_EXCEPTION;
        int cal = calendar_lookup(id, len);
        JS_FreeCString(ctx, id);
        int32_t month, width;
        if (JS_ToInt32(ctx, &month, argv[1]) || JS_ToInt32(ctx, &width, argv[3]))
            return JS_EXCEPTION;
        if (cal < CAL_ISLAMIC_CIVIL || cal > CAL_ETHIOAA || month < 0 || month >= calendar_month_count(cal, 0))
            return JS_ThrowRangeError(ctx, "invalid localized calendar month");
        const char *const *labels = islamic_month_labels[JS_ToBool(ctx, argv[2])][width == 3 ? 1 : width == 5 ? 2 : 0];
        if (calendar_islamic(cal)) return JS_NewString(ctx, labels[month]);
        int family = cal == CAL_COPTIC ? 0 : 1;
        return JS_NewString(ctx, calendar_month_labels[family][JS_ToBool(ctx, argv[2])]
                             [width == 3 ? 1 : width == 5 ? 2 : 0][month]);
    }
#endif
    if (argc > 1) {
        /* Numeric Gregorian epoch day -> calendar projection for DateTimeFormat. */
        int64_t day;
        int32_t cal;
        if (JS_ToInt64(ctx, &day, argv[0]) || JS_ToInt32(ctx, &cal, argv[1]))
            return JS_EXCEPTION;
        if (day < -100001000 || day > 100001000 || (unsigned)cal >= CAL_COUNT)
            return JS_ThrowRangeError(ctx, "invalid calendar formatting date");
        ISOPlain p = iso_from_day(day, 0);
        p.calendar = cal;
        CalendarFields fields = calendar_project(p);
        bool lunisolar = calendar_lunisolar(cal);
        JSValue values[] = {js_int32(fields.year), js_int32(fields.month),
                            js_int32(fields.day), fields.era ? js_int32(fields.era_year) : JS_UNDEFINED,
                            fields.era ? JS_NewString(ctx, fields.era) : JS_UNDEFINED,
                            lunisolar ? js_int32(calendar_month_code(cal, fields.year, fields.month)) : JS_UNDEFINED};
        if (JS_IsException(values[4]))
            return JS_EXCEPTION;
        return JS_NewArrayFrom(ctx, lunisolar ? countof(values) : countof(values) - 1, values);
    }
    int type;
    double ms;
    const char *calendar = NULL;
    const char *zone = NULL;
    char zone_buffer[12];
    ISOPlain *plain = plain_opaque(argv[0], &type);
    TemporalZoned *zoned = JS_GetOpaque(argv[0], JS_CLASS_TEMPORAL_ZONED);
    JSTemporalInstant *instant = JS_GetOpaque(argv[0], JS_CLASS_TEMPORAL_INSTANT);
    if (plain) {
        calendar = calendar_ids[plain->calendar];
        ms = iso_day(plain) * 86400000 + plain->time / 1000000;
    } else if (zoned) {
        type = P_COUNT + 1;
        ms = zoned->instant.seconds * 1000 + zoned->instant.nanos / 1000000;
        calendar = calendar_ids[zoned->calendar];
        zone = temporal_zone_id(&zoned->zone, zone_buffer);
    } else if (instant) {
        type = P_COUNT;
        ms = instant->seconds * 1000 + instant->nanos / 1000000;
    } else {
        return JS_UNDEFINED;
    }
    JSValue values[] = {js_int32(type), js_float64(ms),
                        calendar ? JS_NewString(ctx, calendar) : JS_UNDEFINED,
                        zone ? JS_NewString(ctx, zone) : JS_UNDEFINED};
    if (JS_IsException(values[2]) || JS_IsException(values[3])) {
        JS_FreeValue(ctx, values[2]);
        JS_FreeValue(ctx, values[3]);
        return JS_EXCEPTION;
    }
    return JS_NewArrayFrom(ctx, countof(values), values);
}
#endif
