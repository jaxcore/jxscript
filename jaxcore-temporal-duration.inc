/* Fixed-length duration arithmetic uses the same exact seconds/nanos pair as
   Instant. Calendar fields are retained for later calendar-relative operations. */
enum { DUR_YEAR, DUR_MONTH, DUR_WEEK, DUR_DAY, DUR_HOUR, DUR_MINUTE, DUR_SECOND,
       DUR_MILLI, DUR_MICRO, DUR_NANO, DUR_FIELDS };
typedef struct { double field[DUR_FIELDS]; } JSTemporalDuration;

static const char *const duration_names[] = {
    "years", "months", "weeks", "days", "hours", "minutes", "seconds",
    "milliseconds", "microseconds", "nanoseconds"
};
static const int64_t duration_unit_ns[] = {
    0, 0, 0, INT64_C(86400000000000), INT64_C(3600000000000), INT64_C(60000000000),
    1000000000, 1000000, 1000, 1
};

static int duration_sign(const JSTemporalDuration *d)
{
    for (int i = 0; i < DUR_FIELDS; i++)
        if (d->field[i])
            return d->field[i] < 0 ? -1 : 1;
    return 0;
}

static int duration_largest(const JSTemporalDuration *d)
{
    for (int i = 0; i < DUR_NANO; i++)
        if (d->field[i])
            return i;
    return DUR_NANO;
}

static JSTemporalInstant temporal_negate(JSTemporalInstant a)
{
    return instant_normalize(-a.seconds, -a.nanos);
}

/* Split represented integer Numbers using radix 2^32, avoiding a rounded
   floating-point division at the seconds boundary for large subsecond fields. */
static JSTemporalInstant duration_fixed(const JSTemporalDuration *d)
{
    const double radix = 0x1p32;
    int64_t sec = 0, ns = 0;
    for (int i = DUR_DAY; i < DUR_FIELDS; i++) {
        double v = fabs(d->field[i]);
        if (!v)
            continue;
        if (i <= DUR_SECOND) {
            sec += (int64_t)v * (duration_unit_ns[i] / INSTANT_NS_PER_SECOND);
        } else {
            uint64_t divisor = INSTANT_NS_PER_SECOND / duration_unit_ns[i];
            uint64_t high = (uint64_t)(v / radix);
            uint64_t low = ((high % divisor) << 32) + (uint64_t)(v - (double)high * radix);
            sec += ((high / divisor) << 32) + low / divisor;
            ns += (low % divisor) * duration_unit_ns[i];
        }
    }
    int sign = duration_sign(d);
    return instant_normalize(sec * sign, ns * sign);
}

static bool duration_valid(const JSTemporalDuration *d)
{
    int sign = duration_sign(d);
    for (int i = 0; i < DUR_FIELDS; i++) {
        double n = d->field[i];
        if (!isfinite(n) || trunc(n) != n || (n && (n < 0 ? -1 : 1) != sign))
            return false;
        if (i < DUR_DAY ? fabs(n) >= 0x1p32 :
            fabs(n) >= 0x1p53 * (INSTANT_NS_PER_SECOND / (double)duration_unit_ns[i]))
            return false;
    }
    JSTemporalInstant value = duration_fixed(d);
    return value.seconds < INT64_C(9007199254740992) &&
           (value.seconds > -INT64_C(9007199254740992) ||
            (value.seconds == -INT64_C(9007199254740992) && value.nanos));
}

static void js_duration_finalizer(JSRuntime *rt, JSValueConst obj)
{
    js_free_rt(rt, JS_GetOpaque(obj, JS_CLASS_TEMPORAL_DURATION));
}

static JSValue duration_new(JSContext *ctx, JSValueConst target, const JSTemporalDuration *d)
{
    if (!duration_valid(d))
        return JS_ThrowRangeError(ctx, "invalid duration");
    JSValue obj = js_create_from_ctor(ctx, target, JS_CLASS_TEMPORAL_DURATION);
    if (JS_IsException(obj))
        return obj;
    JSTemporalDuration *data = js_malloc(ctx, sizeof(*data));
    if (!data) {
        JS_FreeValue(ctx, obj);
        return JS_EXCEPTION;
    }
    *data = *d;
    JS_SetOpaqueInternal(obj, data);
    return obj;
}

static int duration_number(JSContext *ctx, JSValueConst arg, double *n)
{
    if (JS_ToFloat64(ctx, n, arg))
        return -1;
    if (isnan(*n) || !*n)
        *n = 0;
    if (!isfinite(*n) || trunc(*n) != *n) {
        JS_ThrowRangeError(ctx, "expected integral duration field");
        return -1;
    }
    return 0;
}

static JSValue js_duration_constructor(JSContext *ctx, JSValueConst target,
                                        int argc, JSValueConst *argv)
{
    JSTemporalDuration d = {0};
    for (int i = 0; i < DUR_FIELDS && i < argc; i++)
        if (duration_number(ctx, argv[i], &d.field[i]))
            return JS_EXCEPTION;
    return duration_new(ctx, target, &d);
}

static bool duration_parse(const char *p, JSTemporalDuration *d)
{
    int sign = 1, previous = -1;
    bool time = false;
    instant_sign(&p, &sign);
    if ((*p | 32) != 'p')
        return false;
    p++;
    while (*p) {
        if ((*p | 32) == 't' && !time) {
            time = true;
            if (!*++p)
                return false;
        }
        double whole = 0;
        if (*p < '0' || *p > '9')
            return false;
        do {
            whole = whole * 10 + (*p++ - '0');
        } while (*p >= '0' && *p <= '9');
        int fraction = 0, digits = 0;
        bool fractional = *p == '.' || *p == ',';
        if (fractional) {
            for (++p; *p >= '0' && *p <= '9' && digits < 9; p++, digits++)
                fraction = fraction * 10 + *p - '0';
            if (!digits || !time)
                return false;
        }
        if (!*p)
            return false;
        static const char date_units[] = "ymwd";
        static const char time_units[] = "hms";
        const char *unit_codes = time ? time_units : date_units;
        const char *letter = strchr(unit_codes, *p++ | 32);
        if (!letter)
            return false;
        int unit = letter - unit_codes + (time ? DUR_HOUR : DUR_YEAR);
        if (unit <= previous || (fractional && *p))
            return false;
        previous = unit;
        d->field[unit] = whole;
        if (fractional) {
            while (digits++ < 9)
                fraction *= 10;
            int64_t rest = (int64_t)fraction * (duration_unit_ns[unit] / INSTANT_NS_PER_SECOND);
            for (int i = unit + 1; i < DUR_FIELDS; i++) {
                d->field[i] = rest / duration_unit_ns[i];
                rest %= duration_unit_ns[i];
            }
        }
    }
    for (int i = 0; i < DUR_FIELDS; i++)
        if (d->field[i])
            d->field[i] *= sign;
    return previous >= 0;
}

static int duration_fields(JSContext *ctx, JSValueConst arg, JSTemporalDuration *d)
{
    static const int order[] = { DUR_DAY, DUR_HOUR, DUR_MICRO, DUR_MILLI, DUR_MINUTE,
                                 DUR_MONTH, DUR_NANO, DUR_SECOND, DUR_WEEK, DUR_YEAR };
    bool any = false;
    for (int j = 0; j < DUR_FIELDS; j++) {
        int i = order[j];
        JSValue field = JS_GetPropertyStr(ctx, arg, duration_names[i]);
        if (JS_IsException(field))
            return -1;
        if (!JS_IsUndefined(field)) {
            any = true;
            int ret = duration_number(ctx, field, &d->field[i]);
            JS_FreeValue(ctx, field);
            if (ret)
                return -1;
        }
    }
    if (!any) {
        JS_ThrowTypeError(ctx, "duration object has no fields");
        return -1;
    }
    return 0;
}

static int duration_read(JSContext *ctx, JSValueConst arg, JSTemporalDuration *d)
{
    *d = (JSTemporalDuration){0};
    const JSTemporalDuration *original = JS_GetOpaque(arg, JS_CLASS_TEMPORAL_DURATION);
    if (original) {
        *d = *original;
        return 0;
    }
    if (JS_IsObject(arg)) {
        if (duration_fields(ctx, arg, d))
            return -1;
    } else if (JS_IsString(arg)) {
        size_t len;
        const char *str = JS_ToCStringLen(ctx, &len, arg);
        if (!str)
            return -1;
        bool valid = strlen(str) == len && duration_parse(str, d);
        JS_FreeCString(ctx, str);
        if (!valid) {
            JS_ThrowRangeError(ctx, "invalid ISO duration");
            return -1;
        }
    } else {
        JS_ThrowTypeError(ctx, "expected a duration object or string");
        return -1;
    }
    if (!duration_valid(d)) {
        JS_ThrowRangeError(ctx, "invalid duration");
        return -1;
    }
    return 0;
}

static JSValue js_duration_from(JSContext *ctx, JSValueConst self,
                                int argc, JSValueConst *argv)
{
    JSTemporalDuration d;
    if (duration_read(ctx, argv[0], &d))
        return JS_EXCEPTION;
    return duration_new(ctx, JS_UNDEFINED, &d);
}

static JSValue js_duration_get(JSContext *ctx, JSValueConst self, int field)
{
    const JSTemporalDuration *d = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_DURATION);
    if (!d)
        return JS_EXCEPTION;
    if (field == DUR_FIELDS)
        return js_int32(duration_sign(d));
    if (field == DUR_FIELDS + 1)
        return js_bool(!duration_sign(d));
    return js_float64(d->field[field]);
}

static JSValue js_duration_transform(JSContext *ctx, JSValueConst self, int argc,
                                     JSValueConst *argv, int operation)
{
    const JSTemporalDuration *original = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_DURATION);
    if (!original)
        return JS_EXCEPTION;
    JSTemporalDuration d = *original;
    if (operation == 2) {
        if (!JS_IsObject(argv[0]))
            return JS_ThrowTypeError(ctx, "expected duration field object");
        if (duration_fields(ctx, argv[0], &d))
            return JS_EXCEPTION;
    } else {
        for (int i = 0; i < DUR_FIELDS; i++)
            if (d.field[i])
                d.field[i] = operation ? fabs(d.field[i]) : -d.field[i];
    }
    return duration_new(ctx, JS_UNDEFINED, &d);
}

/* Choose the nearest multiple on a grid with nanosecond precision. All steps
   are either whole seconds or exact divisors of one second. */
enum { TEMP_CEIL, TEMP_FLOOR, TEMP_EXPAND, TEMP_TRUNC, TEMP_HALF_CEIL, TEMP_HALF_FLOOR,
       TEMP_HALF_EXPAND, TEMP_HALF_TRUNC, TEMP_HALF_EVEN };
static const char *const temporal_modes[] = {
    "ceil", "floor", "expand", "trunc", "halfCeil", "halfFloor", "halfExpand", "halfTrunc", "halfEven"
};

static int temporal_negate_mode(int mode)
{
    switch (mode) {
    case TEMP_CEIL: return TEMP_FLOOR;
    case TEMP_FLOOR: return TEMP_CEIL;
    case TEMP_HALF_CEIL: return TEMP_HALF_FLOOR;
    case TEMP_HALF_FLOOR: return TEMP_HALF_CEIL;
    default: return mode;
    }
}

static bool temporal_round_up(int mode, bool negative, int half, bool odd)
{
    switch (mode) {
    case TEMP_CEIL: return true;
    case TEMP_FLOOR: return false;
    case TEMP_EXPAND: return !negative;
    case TEMP_TRUNC: return negative;
    default:
        if (half)
            return half > 0;
        return mode == TEMP_HALF_CEIL || (mode == TEMP_HALF_EXPAND && !negative) ||
               (mode == TEMP_HALF_TRUNC && negative) || (mode == TEMP_HALF_EVEN && odd);
    }
}

static JSTemporalInstant temporal_round_seconds(JSTemporalInstant a, int64_t step, int mode)
{
    int64_t index = floor_div_int64(a.seconds, step), start = index * step;
    int64_t seconds = a.seconds - start;
    if (!seconds && !a.nanos)
        return a;
    int64_t halves = 2 * seconds - step;
    int half = halves > 0 ? 1 : halves < -1 ? -1 :
               halves == -1 ? (a.nanos > 500000000) - (a.nanos < 500000000) :
               a.nanos != 0;
    bool up = temporal_round_up(mode, a.seconds < 0, half, index & 1);
    return (JSTemporalInstant){ start + (up ? step : 0), 0 };
}

static JSTemporalInstant temporal_round(JSTemporalInstant a, int64_t step, int mode)
{
    if (step >= INSTANT_NS_PER_SECOND)
        return temporal_round_seconds(a, step / INSTANT_NS_PER_SECOND, mode);
    int64_t index = (a.seconds & 1) * (INSTANT_NS_PER_SECOND / step) + a.nanos / step;
    int64_t rem = a.nanos % step;
    if (!rem)
        return a;
    int half = (rem > step - rem) - (rem < step - rem);
    bool up = temporal_round_up(mode, a.seconds < 0, half, index & 1);
    return instant_normalize(a.seconds, a.nanos - rem + (up ? step : 0));
}

static JSValue temporal_duration_result(JSContext *ctx, JSTemporalInstant span, int largest)
{
    int sign = span.seconds < 0 ? -1 : 1;
    if (sign < 0)
        span = temporal_negate(span);
    JSTemporalDuration d = {0};
    for (int i = largest; i <= DUR_SECOND; i++) {
        int64_t scale = duration_unit_ns[i] / INSTANT_NS_PER_SECOND;
        d.field[i] = sign * (span.seconds / scale);
        span.seconds %= scale;
    }
    if (!span.seconds) {
        for (int i = largest > DUR_MILLI ? largest : DUR_MILLI; i <= DUR_NANO; i++) {
            d.field[i] = sign * (span.nanos / duration_unit_ns[i]);
            span.nanos %= duration_unit_ns[i];
        }
    } else {
        int64_t scale = duration_unit_ns[largest];
        char digits[48];
        int width = largest == DUR_MILLI ? 3 : largest == DUR_MICRO ? 6 : 9;
        snprintf(digits, sizeof(digits), "%s%" PRId64 "%0*d", sign < 0 ? "-" : "",
                 span.seconds, width, (int)(span.nanos / scale));
        const char *end;
        JSValue value = js_atof(ctx, digits, &end, 10, 0);
        if (JS_IsException(value))
            return value;
        JS_ToFloat64Free(ctx, &d.field[largest], value);
        span.nanos %= scale;
        for (int i = largest + 1; i <= DUR_NANO; i++) {
            d.field[i] = sign * (span.nanos / duration_unit_ns[i]);
            span.nanos %= duration_unit_ns[i];
        }
    }
    return duration_new(ctx, JS_UNDEFINED, &d);
}

static int temporal_increment(JSContext *ctx, JSValueConst opts)
{
    JSValue v = JS_GetPropertyStr(ctx, opts, "roundingIncrement");
    if (JS_IsException(v))
        return -1;
    if (JS_IsUndefined(v))
        return 1;
    double x;
    if (JS_ToFloat64Free(ctx, &x, v))
        return -1;
    x = trunc(x);
    if (!(x >= 1 && x <= 1000000000)) {
        JS_ThrowRangeError(ctx, "invalid roundingIncrement");
        return -1;
    }
    return x;
}

static int temporal_unit(JSContext *ctx, JSValueConst arg, const char *key, bool shorthand)
{
    if (shorthand) {
        JSValue opts = JS_NewObjectProto(ctx, JS_NULL);
        if (JS_IsException(opts))
            return -2;
        if (JS_DefinePropertyValueStr(ctx, opts, key, JS_DupValue(ctx, arg), JS_PROP_C_W_E) < 0) {
            JS_FreeValue(ctx, opts);
            return -2;
        }
        int unit = temporal_unit(ctx, opts, key, false);
        JS_FreeValue(ctx, opts);
        return unit;
    }
    static const char *const choices[] = {
        "year", "month", "week", "day", "hour", "minute", "second",
        "millisecond", "microsecond", "nanosecond", "auto"
    };
    return instant_option(ctx, arg, key, choices, countof(choices), true);
}

static JSValue js_instant_arithmetic(JSContext *ctx, JSValueConst self, int argc,
                                     JSValueConst *argv, int subtract)
{
    const JSTemporalInstant *a = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_INSTANT);
    if (!a)
        return JS_EXCEPTION;
    JSTemporalDuration d;
    if (duration_read(ctx, argv[0], &d))
        return JS_EXCEPTION;
    if (duration_largest(&d) < DUR_HOUR)
        return JS_ThrowRangeError(ctx, "instant arithmetic requires time units");
    JSTemporalInstant span = duration_fixed(&d);
    if (subtract)
        span = temporal_negate(span);
    return instant_new(ctx, JS_UNDEFINED, instant_normalize(a->seconds + span.seconds, a->nanos + span.nanos));
}

static JSValue js_instant_round(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    const JSTemporalInstant *a = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_INSTANT);
    if (!a)
        return JS_EXCEPTION;
    int increment = 1, mode = TEMP_HALF_EXPAND, unit;
    if (JS_IsString(argv[0])) {
        unit = temporal_unit(ctx, argv[0], "smallestUnit", true);
    } else {
        if (!JS_IsObject(argv[0]))
            return JS_ThrowTypeError(ctx, "expected rounding options or unit string");
        increment = temporal_increment(ctx, argv[0]);
        if (increment < 0)
            return JS_EXCEPTION;
        mode = instant_option(ctx, argv[0], "roundingMode", temporal_modes, countof(temporal_modes), false);
        if (mode == -2)
            return JS_EXCEPTION;
        if (mode < 0)
            mode = TEMP_HALF_EXPAND;
        unit = temporal_unit(ctx, argv[0], "smallestUnit", false);
    }
    if (unit == -2)
        return JS_EXCEPTION;
    if (unit < 0)
        return JS_ThrowRangeError(ctx, "smallestUnit is required");
    if (unit < DUR_HOUR || unit > DUR_NANO)
        return JS_ThrowRangeError(ctx, "invalid smallestUnit");
    if (increment > duration_unit_ns[DUR_DAY] / duration_unit_ns[unit])
        return JS_ThrowRangeError(ctx, "invalid roundingIncrement");
    int64_t step = duration_unit_ns[unit] * increment;
    if (duration_unit_ns[DUR_DAY] % step)
        return JS_ThrowRangeError(ctx, "increment must divide the day");
    /* Round relative to midnight, so expand/trunc use the positive grid. */
    int64_t day = floor_div_int64(a->seconds, 86400) * 86400;
    JSTemporalInstant within = {a->seconds - day, a->nanos};
    if (step % INSTANT_NS_PER_SECOND && INSTANT_NS_PER_SECOND % step) {
        int64_t value = within.seconds * INSTANT_NS_PER_SECOND + within.nanos;
        int64_t rem = value % step;
        bool up = rem && (mode == TEMP_CEIL || mode == TEMP_EXPAND ||
                          (mode >= TEMP_HALF_CEIL &&
                           (rem > step - rem || (rem == step - rem &&
                            (mode == TEMP_HALF_CEIL || mode == TEMP_HALF_EXPAND ||
                             (mode == TEMP_HALF_EVEN && ((value / step) & 1)))))));
        within = instant_normalize(0, value - rem + (up ? step : 0));
    } else {
        within = temporal_round(within, step, mode);
    }
    within.seconds += day;
    return instant_new(ctx, JS_UNDEFINED, within);
}

static JSValue js_instant_difference(JSContext *ctx, JSValueConst self, int argc,
                                     JSValueConst *argv, int since)
{
    const JSTemporalInstant *a = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_INSTANT);
    if (!a)
        return JS_EXCEPTION;
    JSTemporalInstant b;
    if (instant_to_record(ctx, argv[0], &b))
        return JS_EXCEPTION;
    int largest = -1, smallest = DUR_NANO, increment = 1, mode = TEMP_TRUNC;
    if (argc > 1 && !JS_IsUndefined(argv[1])) {
        JSValueConst opts = argv[1];
        if (!JS_IsObject(opts))
            return JS_ThrowTypeError(ctx, "expected difference options");
        largest = temporal_unit(ctx, opts, "largestUnit", false);
        if (largest == -2)
            return JS_EXCEPTION;
        increment = temporal_increment(ctx, opts);
        if (increment < 0)
            return JS_EXCEPTION;
        int rounding = instant_option(ctx, opts, "roundingMode", temporal_modes, countof(temporal_modes), false);
        if (rounding == -2)
            return JS_EXCEPTION;
        if (rounding >= 0)
            mode = rounding;
        int unit = temporal_unit(ctx, opts, "smallestUnit", false);
        if (unit == -2)
            return JS_EXCEPTION;
        if (unit >= 0)
            smallest = unit;
    }
    if (largest < 0 || largest == DUR_FIELDS)
        largest = smallest < DUR_SECOND ? smallest : DUR_SECOND;
    if (largest < DUR_HOUR || smallest > DUR_NANO || largest > smallest)
        return JS_ThrowRangeError(ctx, "invalid unit range");
    int radix = smallest == DUR_HOUR ? 24 : smallest <= DUR_SECOND ? 60 : 1000;
    if (increment >= radix || radix % increment)
        return JS_ThrowRangeError(ctx, "invalid difference increment");
    JSTemporalInstant span = instant_normalize(b.seconds - a->seconds, b.nanos - a->nanos);
    if (since)
        span = temporal_negate(span);
    return temporal_duration_result(ctx, temporal_round(span, duration_unit_ns[smallest] * increment, mode),
                                    largest);
}

typedef struct {
    int year, month, day;
    int64_t time; /* nanoseconds since midnight */
    int calendar;
} ISOPlain;

typedef struct {
    JSTemporalInstant instant;
    TemporalZone zone;
    int calendar;
} TemporalZoned;

typedef struct {
    ISOPlain local;
    bool has_zone;
    TemporalZoned zoned;
} TemporalRelative;

static int iso_relative_read(JSContext *ctx, JSValueConst options, TemporalRelative *ref);
static int iso_relative_span(JSContext *ctx, const TemporalRelative *ref, const JSTemporalDuration *d,
                             ISOPlain *end, JSTemporalInstant *span);
static JSValue iso_relative_total(JSContext *ctx, const ISOPlain *ref, const ISOPlain *end, int unit);
static JSValue iso_difference(JSContext *ctx, const ISOPlain *a, const ISOPlain *b,
                              int largest, int smallest, int increment, int mode);
static JSValue zoned_calendar_total(JSContext *ctx, const TemporalZoned *a,
                                    JSTemporalInstant b, int unit);
static JSValue zoned_calendar_difference(JSContext *ctx, const TemporalZoned *a,
                                         JSTemporalInstant b, int largest, int smallest,
                                         int increment, int mode);

static JSValue js_duration_compare(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    JSTemporalDuration a, b;
    if (duration_read(ctx, argv[0], &a) || duration_read(ctx, argv[1], &b))
        return JS_EXCEPTION;
    TemporalRelative ref;
    ISOPlain end;
    int relative = iso_relative_read(ctx, argc > 2 ? argv[2] : JS_UNDEFINED, &ref);
    if (relative < 0)
        return JS_EXCEPTION;
    if (relative) {
        JSTemporalInstant x, y;
        if (iso_relative_span(ctx, &ref, &a, &end, &x) || iso_relative_span(ctx, &ref, &b, &end, &y))
            return JS_EXCEPTION;
        return js_int32(instant_compare(x, y));
    }
    if (duration_largest(&a) < DUR_DAY || duration_largest(&b) < DUR_DAY) {
        if (!memcmp(a.field, b.field, sizeof(a.field)))
            return js_int32(0);
        return JS_ThrowRangeError(ctx, "calendar units require relativeTo");
    }
    return js_int32(instant_compare(duration_fixed(&a), duration_fixed(&b)));
}

static JSValue js_duration_arithmetic(JSContext *ctx, JSValueConst self, int argc,
                                      JSValueConst *argv, int subtract)
{
    const JSTemporalDuration *a = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_DURATION);
    if (!a)
        return JS_EXCEPTION;
    JSTemporalDuration b;
    if (duration_read(ctx, argv[0], &b))
        return JS_EXCEPTION;
    int largest = min_int(duration_largest(a), duration_largest(&b));
    if (largest < DUR_DAY)
        return JS_ThrowRangeError(ctx, "duration arithmetic requires fixed units");
    JSTemporalInstant x = duration_fixed(a), y = duration_fixed(&b);
    if (subtract)
        y = temporal_negate(y);
    return temporal_duration_result(ctx, instant_normalize(x.seconds + y.seconds, x.nanos + y.nanos), largest);
}

static JSValue js_duration_total(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    const JSTemporalDuration *d = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_DURATION);
    if (!d)
        return JS_EXCEPTION;
    JSValueConst opts = argv[0];
    bool shorthand = JS_IsString(opts);
    if (!shorthand && !JS_IsObject(opts))
        return JS_ThrowTypeError(ctx, "expected total options");
    TemporalRelative ref;
    ISOPlain end;
    int relative = shorthand ? 0 : iso_relative_read(ctx, opts, &ref);
    if (relative < 0)
        return JS_EXCEPTION;
    int unit = temporal_unit(ctx, opts, "unit", shorthand);
    if (unit == -2)
        return JS_EXCEPTION;
    if (unit < 0)
        return JS_ThrowRangeError(ctx, "unit is required");
    if (unit > DUR_NANO)
        return JS_ThrowRangeError(ctx, "invalid duration unit");
    JSTemporalInstant value;
    if (relative) {
        if (iso_relative_span(ctx, &ref, d, &end, &value))
            return JS_EXCEPTION;
        if (unit <= DUR_DAY && ref.has_zone) {
            JSTemporalInstant target = instant_normalize(ref.zoned.instant.seconds + value.seconds,
                                                         ref.zoned.instant.nanos + value.nanos);
            return zoned_calendar_total(ctx, &ref.zoned, target, unit);
        }
        if (unit < DUR_WEEK)
            return iso_relative_total(ctx, &ref.local, &end, unit);
    } else {
        if (unit < DUR_DAY || duration_largest(d) < DUR_DAY)
            return JS_ThrowRangeError(ctx, "calendar units require relativeTo");
        value = duration_fixed(d);
    }
    bool negative = value.seconds < 0;
    if (negative)
        value = temporal_negate(value);
    int64_t divisor = unit == DUR_WEEK ? duration_unit_ns[DUR_DAY] * 7 : duration_unit_ns[unit], rem;
    char text[80], *out = text;
    if (negative)
        *out++ = '-';
    if (unit <= DUR_SECOND) {
        int64_t seconds = divisor / INSTANT_NS_PER_SECOND;
        out += sprintf(out, "%" PRId64, value.seconds / seconds);
        rem = (value.seconds % seconds) * INSTANT_NS_PER_SECOND + value.nanos;
    } else {
        int width = (unit - DUR_SECOND) * 3;
        out += sprintf(out, "%" PRId64 "%0*d", value.seconds, width, (int)(value.nanos / divisor));
        rem = value.nanos % divisor;
    }
    /* Decimal long division preserves the exact integer fields until the
       final conversion to the nearest Number. The bounded divisors and
       minimum nonzero result (1 ns in days) make 40 places sufficient. */
    if (rem) {
        *out++ = '.';
        for (int i = 0; i < 40 && rem; i++) {
            rem *= 10;
            *out++ = '0' + rem / divisor;
            rem %= divisor;
        }
    }
    *out = '\0';
    const char *parsed;
    return js_atof(ctx, text, &parsed, 10, 0);
}

static JSValue js_duration_round(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    const JSTemporalDuration *d = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_DURATION);
    if (!d)
        return JS_EXCEPTION;
    JSValueConst opts = argv[0];
    bool shorthand = JS_IsString(opts);
    if (!shorthand && !JS_IsObject(opts))
        return JS_ThrowTypeError(ctx, "expected rounding options");
    int largest = -1, mode = TEMP_HALF_EXPAND, increment = 1, relative = 0;
    TemporalRelative ref;
    ISOPlain end;
    if (!shorthand) {
        largest = temporal_unit(ctx, opts, "largestUnit", false);
        if (largest == -2)
            return JS_EXCEPTION;
        relative = iso_relative_read(ctx, opts, &ref);
        if (relative < 0)
            return JS_EXCEPTION;
        increment = temporal_increment(ctx, opts);
        if (increment < 0)
            return JS_EXCEPTION;
        int rounding = instant_option(ctx, opts, "roundingMode", temporal_modes, countof(temporal_modes), false);
        if (rounding == -2)
            return JS_EXCEPTION;
        if (rounding >= 0)
            mode = rounding;
    }
    int smallest = temporal_unit(ctx, opts, "smallestUnit", shorthand);
    if (smallest == -2)
        return JS_EXCEPTION;
    int original = duration_largest(d);
    if (!relative && original < DUR_DAY)
        return JS_ThrowRangeError(ctx, "calendar units require relativeTo");
    if (smallest < 0 && largest < 0)
        return JS_ThrowRangeError(ctx, "a rounding unit is required");
    if (smallest < 0)
        smallest = DUR_NANO;
    if (largest < 0 || largest == DUR_FIELDS)
        largest = min_int(smallest, original);
    if ((!relative && largest < DUR_DAY) || smallest > DUR_NANO || largest > smallest)
        return JS_ThrowRangeError(ctx, "invalid duration unit range");
    if (relative && smallest <= DUR_DAY && increment > 1 && largest != smallest)
        return JS_ThrowRangeError(ctx, "calendar increments require matching largest and smallest units");
    int radix = smallest <= DUR_DAY ? 0 : smallest == DUR_HOUR ? 24 : smallest <= DUR_SECOND ? 60 : 1000;
    if ((radix && (increment >= radix || radix % increment)) ||
        (!relative && smallest != DUR_DAY && increment > INT64_MAX / duration_unit_ns[smallest]))
        return JS_ThrowRangeError(ctx, "invalid duration increment");
    if (relative) {
        JSTemporalInstant span;
        if (iso_relative_span(ctx, &ref, d, &end, &span))
            return JS_EXCEPTION;
        if (ref.has_zone) {
            if (largest >= DUR_HOUR)
                return temporal_duration_result(ctx,
                    temporal_round(span, duration_unit_ns[smallest] * increment, mode), largest);
            JSTemporalInstant target = instant_normalize(ref.zoned.instant.seconds + span.seconds,
                                                         ref.zoned.instant.nanos + span.nanos);
            return zoned_calendar_difference(ctx, &ref.zoned, target, largest, smallest, increment, mode);
        }
        return iso_difference(ctx, &ref.local, &end, largest, smallest, increment, mode);
    }
    JSTemporalInstant span = duration_fixed(d);
    span = smallest == DUR_DAY ? temporal_round_seconds(span, 86400LL * increment, mode) :
           temporal_round(span, duration_unit_ns[smallest] * increment, mode);
    return temporal_duration_result(ctx, span, largest);
}

static JSValue js_duration_string(JSContext *ctx, JSValueConst self, int argc,
                                   JSValueConst *argv, int basic)
{
    const JSTemporalDuration *d = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_DURATION);
    if (!d)
        return JS_EXCEPTION;
    int precision = -1, mode = TEMP_TRUNC;
    if (!basic && argc && !JS_IsUndefined(argv[0])) {
        JSValueConst opts = argv[0];
        if (!JS_IsObject(opts))
            return JS_ThrowTypeError(ctx, "expected duration options");
        JSValue digits = JS_GetPropertyStr(ctx, opts, "fractionalSecondDigits");
        if (JS_IsException(digits))
            return JS_EXCEPTION;
        if (JS_IsNumber(digits)) {
            double n;
            JS_ToFloat64Free(ctx, &n, digits);
            n = floor(n);
            if (!(n >= 0 && n <= 9))
                return JS_ThrowRangeError(ctx, "invalid fractionalSecondDigits");
            precision = n;
        } else if (!JS_IsUndefined(digits)) {
            size_t len;
            const char *str = JS_ToCStringLen(ctx, &len, digits);
            JS_FreeValue(ctx, digits);
            if (!str)
                return JS_EXCEPTION;
            bool automatic = len == 4 && !memcmp(str, "auto", 4);
            JS_FreeCString(ctx, str);
            if (!automatic)
                return JS_ThrowRangeError(ctx, "invalid fractionalSecondDigits");
        }
        int rounding = instant_option(ctx, opts, "roundingMode", temporal_modes, countof(temporal_modes), false);
        if (rounding == -2)
            return JS_EXCEPTION;
        if (rounding >= 0)
            mode = rounding;
        int unit = temporal_unit(ctx, opts, "smallestUnit", false);
        if (unit == -2)
            return JS_EXCEPTION;
        if (unit >= 0) {
            if (unit < DUR_SECOND || unit > DUR_NANO)
                return JS_ThrowRangeError(ctx, "invalid smallestUnit");
            precision = (unit - DUR_SECOND) * 3;
        }
    }
    int sign = duration_sign(d);
    JSTemporalDuration formatted = *d;
    JSTemporalDuration fractions = *d;
    int largest = precision >= 0 ? max_int(DUR_DAY, duration_largest(d)) : DUR_SECOND;
    if (largest > DUR_SECOND)
        largest = DUR_SECOND;
    for (int i = 0; i < largest; i++)
        fractions.field[i] = 0;
    JSTemporalInstant tail = duration_fixed(&fractions);
    if (precision >= 0 && precision < 9) {
        int64_t step = 1;
        for (int i = precision; i < 9; i++)
            step *= 10;
        tail = temporal_round(tail, step, mode);
        if (tail.seconds >= INT64_C(9007199254740992) ||
            tail.seconds < -INT64_C(9007199254740992) ||
            (tail.seconds == -INT64_C(9007199254740992) && !tail.nanos))
            return JS_ThrowRangeError(ctx, "rounded duration outside supported range");
    }
    if (tail.seconds < 0)
        tail = temporal_negate(tail);
    for (int i = largest; i < DUR_SECOND; i++) {
        int64_t scale = duration_unit_ns[i] / INSTANT_NS_PER_SECOND;
        formatted.field[i] = tail.seconds / scale;
        tail.seconds %= scale;
    }
    char text[192], decimal[12], *out = text;
    bool head = false, time = false;
    if (sign < 0 && (duration_largest(&formatted) < DUR_SECOND || tail.seconds || tail.nanos))
        *out++ = '-';
    *out++ = 'P';
    for (int i = 0; i < DUR_SECOND; i++) {
        if (!formatted.field[i])
            continue;
        if (i >= DUR_HOUR && !time) {
            *out++ = 'T';
            time = true;
        }
        out += sprintf(out, "%.0f%c", fabs(formatted.field[i]), "YMWDHM"[i]);
        head = true;
    }
    if (tail.seconds || tail.nanos || precision >= 0 || !head) {
        if (!time)
            *out++ = 'T';
        out += sprintf(out, "%" PRId64, tail.seconds);
        snprintf(decimal, sizeof(decimal), "%09u", (unsigned)tail.nanos);
        if (precision < 0) {
            precision = 9;
            while (precision && decimal[precision - 1] == '0')
                precision--;
        }
        if (precision) {
            *out++ = '.';
            memcpy(out, decimal, precision);
            out += precision;
        }
        *out++ = 'S';
    }
    return JS_NewStringLen(ctx, text, out - text);
}

static const JSCFunctionListEntry duration_static[] = {
    JS_CFUNC_DEF("from", 1, js_duration_from),
    JS_CFUNC_DEF("compare", 2, js_duration_compare),
};

static const JSCFunctionListEntry duration_proto[] = {
    JS_CGETSET_MAGIC_DEF("years", js_duration_get, NULL, DUR_YEAR),
    JS_CGETSET_MAGIC_DEF("months", js_duration_get, NULL, DUR_MONTH),
    JS_CGETSET_MAGIC_DEF("weeks", js_duration_get, NULL, DUR_WEEK),
    JS_CGETSET_MAGIC_DEF("days", js_duration_get, NULL, DUR_DAY),
    JS_CGETSET_MAGIC_DEF("hours", js_duration_get, NULL, DUR_HOUR),
    JS_CGETSET_MAGIC_DEF("minutes", js_duration_get, NULL, DUR_MINUTE),
    JS_CGETSET_MAGIC_DEF("seconds", js_duration_get, NULL, DUR_SECOND),
    JS_CGETSET_MAGIC_DEF("milliseconds", js_duration_get, NULL, DUR_MILLI),
    JS_CGETSET_MAGIC_DEF("microseconds", js_duration_get, NULL, DUR_MICRO),
    JS_CGETSET_MAGIC_DEF("nanoseconds", js_duration_get, NULL, DUR_NANO),
    JS_CGETSET_MAGIC_DEF("sign", js_duration_get, NULL, DUR_FIELDS),
    JS_CGETSET_MAGIC_DEF("blank", js_duration_get, NULL, DUR_FIELDS + 1),
    JS_CFUNC_MAGIC_DEF("negated", 0, js_duration_transform, 0),
    JS_CFUNC_MAGIC_DEF("abs", 0, js_duration_transform, 1),
    JS_CFUNC_MAGIC_DEF("with", 1, js_duration_transform, 2),
    JS_CFUNC_MAGIC_DEF("add", 1, js_duration_arithmetic, 0),
    JS_CFUNC_MAGIC_DEF("subtract", 1, js_duration_arithmetic, 1),
    JS_CFUNC_DEF("round", 1, js_duration_round),
    JS_CFUNC_DEF("total", 1, js_duration_total),
    JS_CFUNC_MAGIC_DEF("toString", 0, js_duration_string, 0),
    JS_CFUNC_MAGIC_DEF("toJSON", 0, js_duration_string, 1),
    JS_CFUNC_MAGIC_DEF("toLocaleString", 0, js_duration_string, 1),
    JS_CFUNC_DEF("valueOf", 0, js_instant_value_of),
    JS_PROP_STRING_DEF("[Symbol.toStringTag]", "Temporal.Duration", JS_PROP_CONFIGURABLE),
};

static int js_add_temporal_duration(JSContext *ctx, JSValueConst ns)
{
    static const JSClassShortDef duration_class = { JS_ATOM_Object, js_duration_finalizer, NULL };
    if (!JS_IsRegisteredClass(ctx->rt, JS_CLASS_TEMPORAL_DURATION) &&
        init_class_range(ctx->rt, &duration_class, JS_CLASS_TEMPORAL_DURATION, 1))
        return -1;
    JSValue ctor = JS_NewCConstructor(ctx, JS_CLASS_TEMPORAL_DURATION, "Duration",
                                      js_duration_constructor, 0, JS_CFUNC_constructor, 0,
                                      JS_UNDEFINED, duration_static, countof(duration_static),
                                      duration_proto, countof(duration_proto), JS_NEW_CTOR_NO_GLOBAL);
    if (JS_IsException(ctor))
        return -1;
    return JS_DefinePropertyValueStr(ctx, ns, "Duration", ctor, JS_PROP_WRITABLE | JS_PROP_CONFIGURABLE);
}
