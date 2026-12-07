/* Numeric duration records shared by Intl.DurationFormat and Temporal. */
#define INSTANT_NS_PER_SECOND 1000000000

typedef struct {
    int64_t seconds;
    int32_t nanos; /* always in [0, 1 second) */
} JSTemporalInstant;

static JSTemporalInstant instant_normalize(int64_t seconds, int64_t nanos)
{
    int64_t carry = floor_div_int64(nanos, INSTANT_NS_PER_SECOND);
    return (JSTemporalInstant){ seconds + carry, nanos - carry * INSTANT_NS_PER_SECOND };
}

static bool instant_sign(const char **p, int *sign)
{
    if (**p == '+' || **p == '-') {
        *sign = *(*p)++ == '-' ? -1 : 1;
        return true;
    }
    return false;
}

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

static bool duration_fixed_in_range(JSTemporalInstant value)
{
    return value.seconds < INT64_C(9007199254740992) &&
           (value.seconds > -INT64_C(9007199254740992) ||
            (value.seconds == -INT64_C(9007199254740992) && value.nanos));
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
    return duration_fixed_in_range(duration_fixed(d));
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
#ifdef JAXCORE_JS_TEMPORAL
    const JSTemporalDuration *original = JS_GetOpaque(arg, JS_CLASS_TEMPORAL_DURATION);
    if (original) {
        *d = *original;
        return 0;
    }
#endif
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

#if JX_INTL_LEVEL
static JSValue js_intl_duration_record(JSContext *ctx, JSValueConst self,
                                      int argc, JSValueConst *argv)
{
    JSTemporalDuration duration;
    if (duration_read(ctx, argv[0], &duration))
        return JS_EXCEPTION;
    JSValue fields[DUR_FIELDS];
    for (int i = 0; i < DUR_FIELDS; i++)
        fields[i] = js_float64(duration.field[i]);
    return JS_NewArrayFrom(ctx, countof(fields), fields);
}

#endif
