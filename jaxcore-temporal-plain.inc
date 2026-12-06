/* ISO calendar and without-time-zone Temporal objects. */
enum { P_DATE, P_TIME, P_DATETIME, P_YEARMONTH, P_MONTHDAY, P_COUNT };
enum { F_YEAR, F_MONTH, F_DAY, F_HOUR, F_MINUTE, F_SECOND, F_MILLI, F_MICRO, F_NANO,
       F_CALENDAR, F_MONTHCODE, F_DOW, F_DOY, F_WEEK, F_WEEK_YEAR, F_DIM, F_DIY,
       F_LEAP, F_DIW, F_MIY, F_ERA, F_ERA_YEAR };

static int iso_month_days(int year, int month)
{
    return month_days[month - 1] + (month == 2 && days_in_year(year) == 366);
}

static int64_t iso_day(const ISOPlain *p)
{
    int64_t days = days_from_year(p->year) + p->day - 1;
    for (int month = 1; month < p->month; month++)
        days += iso_month_days(p->year, month);
    return days;
}

static ISOPlain iso_from_day(int64_t day, int64_t time)
{
    int year = year_from_days(&day);
    int month = 1;
    while (day >= iso_month_days(year, month))
        day -= iso_month_days(year, month++);
    return (ISOPlain){ year, month, day + 1, time };
}

static bool plain_valid(const ISOPlain *p, int type)
{
    if (p->time < 0 || p->time >= duration_unit_ns[DUR_DAY])
        return false;
    if (type == P_TIME)
        return true;
    if (p->year < -271821 || p->year > 275760 ||
        p->month < 1 || p->month > 12 || p->day < 1 ||
        p->day > iso_month_days(p->year, p->month))
        return false;
    if (type == P_YEARMONTH)
        return (p->year != -271821 || p->month >= 4) &&
               (p->year != 275760 || p->month <= 9);
    int64_t day = iso_day(p);
    return day >= -100000001 && day <= 100000000 &&
           (type != P_DATETIME || day != -100000001 || p->time);
}

static void js_plain_finalizer(JSRuntime *rt, JSValueConst obj)
{
    js_free_rt(rt, JS_VALUE_GET_OBJ(obj)->u.opaque);
}

static ISOPlain *plain_opaque(JSValueConst value, int *type)
{
    int cls = JS_GetClassID(value);
    if (cls < JS_CLASS_TEMPORAL_DATE || cls > JS_CLASS_TEMPORAL_MONTHDAY)
        return NULL;
    if (type)
        *type = cls - JS_CLASS_TEMPORAL_DATE;
    return JS_GetOpaque(value, cls);
}

static ISOPlain *plain_receiver(JSContext *ctx, JSValueConst self, int type)
{
    ISOPlain *p = JS_GetOpaque(self, JS_CLASS_TEMPORAL_DATE + type);
    if (!p)
        JS_ThrowTypeError(ctx, "expected a Temporal Plain object");
    return p;
}

static JSValue plain_new(JSContext *ctx, JSValueConst target, int type, const ISOPlain *p)
{
    if (!plain_valid(p, type))
        return JS_ThrowRangeError(ctx, "ISO value outside supported range");
    JSValue obj = js_create_from_ctor(ctx, target, JS_CLASS_TEMPORAL_DATE + type);
    if (JS_IsException(obj))
        return obj;
    ISOPlain *data = js_malloc(ctx, sizeof(*data));
    if (!data) {
        JS_FreeValue(ctx, obj);
        return JS_EXCEPTION;
    }
    *data = *p;
    JS_SetOpaqueInternal(obj, data);
    return obj;
}

static bool iso_id(const char *text, size_t length)
{
    return length == 7 && (text[0] | 32) == 'i' && (text[1] | 32) == 's' &&
           (text[2] | 32) == 'o' && !memcmp(text + 3, "8601", 4);
}

static bool iso_parse_plain(const char *s, int type, ISOPlain *p);

static int iso_calendar(JSContext *ctx, JSValueConst value)
{
    if (JS_IsUndefined(value))
        return 0;
    int type;
    if ((plain_opaque(value, &type) && type != P_TIME) ||
        JS_GetClassID(value) == JS_CLASS_TEMPORAL_ZONED)
        return 0;
    if (!JS_IsString(value)) {
        JS_ThrowTypeError(ctx, "expected a calendar string");
        return -1;
    }
    size_t len;
    const char *id = JS_ToCStringLen(ctx, &len, value);
    if (!id)
        return -1;
    ISOPlain p;
    bool valid = iso_id(id, len) ||
                 (strlen(id) == len && (iso_parse_plain(id, P_DATE, &p) ||
                                           iso_parse_plain(id, P_YEARMONTH, &p) ||
                                           iso_parse_plain(id, P_MONTHDAY, &p) ||
                                           iso_parse_plain(id, P_TIME, &p)));
    JS_FreeCString(ctx, id);
    if (!valid) {
        JS_ThrowRangeError(ctx, "only the ISO 8601 calendar is available");
        return -1;
    }
    return 0;
}

static int plain_number(JSContext *ctx, JSValueConst val, int *result)
{
    double number;
    if (JS_ToFloat64(ctx, &number, val))
        return -1;

    if (!isfinite(number)) {
        JS_ThrowRangeError(ctx, "invalid ISO number");
        return -1;
    }
    *result = number <= INT_MIN ? INT_MIN : number >= INT_MAX ? INT_MAX : (int)number;
    return 0;
}

static const int time_limits[] = {23, 59, 59, 999, 999, 999};
static const char *const time_fields[] = {
    "hour", "minute", "second", "millisecond", "microsecond", "nanosecond"
};

static int64_t iso_time(const int parts[6], bool constrain)
{
    int64_t time = 0;
    for (int i = 0; i < 6; i++) {
        int n = parts[i];
        if (n < 0 || n > time_limits[i]) {
            if (!constrain)
                return -1;
            n = n < 0 ? 0 : time_limits[i];
        }
        time += n * duration_unit_ns[DUR_HOUR + i];
    }
    return time;
}

static JSValue js_plain_constructor(JSContext *ctx, JSValueConst target, int argc,
                                     JSValueConst *argv, int type)
{
    ISOPlain p = {1972, 1, 1, 0};
    int time[6] = {0};
    int date_args = type == P_DATE || type == P_DATETIME ? 3 : 2;
    if (type != P_TIME) {
        if (type == P_MONTHDAY) {
            if (plain_number(ctx, argv[0], &p.month) || plain_number(ctx, argv[1], &p.day))
                return JS_EXCEPTION;
        } else {
            if (plain_number(ctx, argv[0], &p.year) || plain_number(ctx, argv[1], &p.month) ||
                (date_args == 3 && plain_number(ctx, argv[2], &p.day)))
                return JS_EXCEPTION;
        }
    }
    if (type == P_DATETIME || type == P_TIME) {
        int start = type == P_TIME ? 0 : 3;
        for (int i = 0; i < 6 && start + i < argc; i++)
            if (!JS_IsUndefined(argv[start + i]) && plain_number(ctx, argv[start + i], &time[i]))
                return JS_EXCEPTION;
        p.time = iso_time(time, false);
    }
    if (type != P_TIME) {
        int cal = type == P_DATETIME ? 9 : date_args;
        if (cal < argc && iso_calendar(ctx, argv[cal]))
            return JS_EXCEPTION;
        if ((type == P_YEARMONTH || type == P_MONTHDAY) && cal + 1 < argc &&
            !JS_IsUndefined(argv[cal + 1]) &&
            plain_number(ctx, argv[cal + 1], type == P_YEARMONTH ? &p.day : &p.year))
            return JS_EXCEPTION;
    }
    return plain_new(ctx, target, type, &p);
}

static const char *iso_parse_year(const char *s, int *year)
{
    int sign = 1;
    bool extended = instant_sign(&s, &sign);
    s = instant_digits(s, extended ? 6 : 4, year);
    if (!s || (sign < 0 && !*year))
        return NULL;
    *year *= sign;
    return s;
}

static bool iso_annotations(const char *s, bool ignore_calendar)
{
    if (!instant_annotations(s))
        return false;
    bool calendar_seen = false;
    for (const char *p = s; *p; ) {
        const char *key = p + 1;
        key += *key == '!';
        const char *end = strchr(key, ']');
        if (end - key >= 5 && !memcmp(key, "u-ca=", 5) && !calendar_seen) {
            if (!ignore_calendar && !iso_id(key + 5, end - key - 5))
                return false;
            calendar_seen = true;
        }
        p = end + 1;
    }
    return true;
}

static bool iso_parse_plain(const char *s, int type, ISOPlain *p)
{
    *p = (ISOPlain){1972, 1, 1, 0};
    const char *end = NULL, *clock = NULL;
    bool shorthand = false;
    if (type == P_TIME) {
        const char *t = s + (*s == 'T' || *s == 't');
        end = instant_clock(t, false, &p->time);
        int year, month_candidate;
        const char *year_end = iso_parse_year(s, &year);
        const char *month_end = year_end && *year_end == '-' ?
                                instant_digits(year_end + 1, 2, &month_candidate) : NULL;
        bool iso_prefix = month_end && (month_candidate >= 1 && month_candidate <= 12) &&
                          (*month_end == '-' || !*month_end || *month_end == '[');
        if (!iso_prefix && end && (*end == '\0' || *end == '[' || *end == '+' || *end == '-')) {
            /* Bare month-day strings are ambiguous unless prefixed by T. */
            int month, day;
            const char *m = instant_digits(s, 2, &month);
            const char *d = m ? instant_digits(m + (*m == '-'), 2, &day) : NULL;
            if (d && (d == end || *end == '-') && month >= 1 && month <= 12 && day >= 1 &&
                day <= iso_month_days(1972, month))
                return false;
            clock = t;
        }
    }
    if (!clock) {
        const char *date = iso_parse_year(s, &p->year);
        bool dash = date && *date == '-';
        if (date)
            date = instant_digits(date + dash, 2, &p->month);
        if (date && (!dash || *date == '-'))
            end = instant_digits(date + dash, 2, &p->day);
        else
            end = NULL;
        if (!end && type == P_YEARMONTH && date && (!*date || *date == '[')) {
            end = date;
            shorthand = true;
        }
        if (!end && type == P_MONTHDAY) {
            const char *md = s + (s[0] == '-' && s[1] == '-' ? 2 : 0);
            md = instant_digits(md, 2, &p->month);
            end = md ? instant_digits(md + (*md == '-'), 2, &p->day) : NULL;
            p->year = 1972;
            shorthand = true;
        }
        if (!end || p->month < 1 || p->month > 12 || p->day < 1 ||
            p->day > iso_month_days(p->year, p->month))
            return false;
        if (!shorthand && (*end == 'T' || *end == 't' || *end == ' ')) {
            clock = end + 1;
            end = instant_clock(clock, false, &p->time);
            if (!end)
                return false;
        }
        if (type == P_TIME && !clock)
            return false;
    }
    if (clock) {
        int sign;
        int64_t offset;
        if (instant_sign(&end, &sign)) {
            end = instant_clock(end, true, &offset);
            if (!end)
                return false;
        }
    }
    if (!iso_annotations(end, type == P_TIME))
        return false;
    if (!plain_valid(p, type))
        return false;
    if (type == P_MONTHDAY)
        p->year = 1972;
    if (type == P_YEARMONTH)
        p->day = 1;
    if (type != P_TIME && type != P_DATETIME)
        p->time = 0;
    return true;
}

static int iso_overflow(JSContext *ctx, JSValueConst opts)
{
    static const char *const values[] = {"constrain", "reject"};
    if (JS_IsUndefined(opts))
        return 0;
    if (!JS_IsObject(opts)) {
        JS_ThrowTypeError(ctx, "expected options object");
        return -1;
    }
    int value = instant_option(ctx, opts, "overflow", values, countof(values), false);
    return value == -2 ? -1 : value == 1;
}

static int plain_get_number(JSContext *ctx, JSValueConst obj, const char *key,
                             int *value, bool *present)
{
    JSValue field = JS_GetPropertyStr(ctx, obj, key);
    if (JS_IsException(field))
        return -1;
    *present = !JS_IsUndefined(field);
    int err = *present ? plain_number(ctx, field, value) : 0;
    JS_FreeValue(ctx, field);
    return err;
}

static int plain_month_code(JSContext *ctx, JSValueConst obj, int *month, bool *present)
{
    JSValue value = JS_GetPropertyStr(ctx, obj, "monthCode");
    if (JS_IsException(value))
        return -1;
    *present = !JS_IsUndefined(value);
    if (!*present)
        return 0;
    if (JS_IsSymbol(value)) {
        JS_FreeValue(ctx, value);
        JS_ThrowTypeError(ctx, "invalid monthCode");
        return -1;
    }
    size_t len;
    const char *text = JS_ToCStringLen(ctx, &len, value);
    JS_FreeValue(ctx, value);
    if (!text)
        return -1;
    bool valid = len == 3 && text[0] == 'M' && instant_digits(text + 1, 2, month) &&
                 *month >= 1 && *month <= 12;
    JS_FreeCString(ctx, text);
    if (!valid) {
        JS_ThrowRangeError(ctx, "invalid ISO monthCode");
        return -1;
    }
    return 0;
}

static int plain_fields(JSContext *ctx, JSValueConst obj, int type, ISOPlain *p,
                         bool partial, bool extra_field, JSValueConst opts)
{
    /* Read fields in lexicographic order before applying overflow policy. */
    bool has_day = false, has_month = false, has_code = false, has_year = false, has_time = false;
    int code = 0, time[6] = {0};
    for (int i = 0; i < 6; i++)
        time[i] = p->time / duration_unit_ns[DUR_HOUR + i] % (time_limits[i] + 1);
    if (type != P_TIME || partial) {
        JSValue cal = JS_GetPropertyStr(ctx, obj, "calendar");
        if (JS_IsException(cal))
            return -1;
        bool forbid = partial && !JS_IsUndefined(cal);
        int err = partial ? 0 : iso_calendar(ctx, cal);
        JS_FreeValue(ctx, cal);
        if (forbid || err) {
            if (forbid)
                JS_ThrowTypeError(ctx, "cannot replace calendar through with()");
            return -1;
        }
    }
    if (partial) {
        JSValue zone = JS_GetPropertyStr(ctx, obj, "timeZone");
        if (JS_IsException(zone))
            return -1;
        bool has_zone = !JS_IsUndefined(zone);
        JS_FreeValue(ctx, zone);
        if (has_zone) {
            JS_ThrowTypeError(ctx, "cannot replace timeZone through with()");
            return -1;
        }
    }
    if (type != P_TIME) {
        if (type != P_YEARMONTH && plain_get_number(ctx, obj, "day", &p->day, &has_day))
            return -1;
    }
    static const int order[] = {0, 4, 3, 1, 5, 2};
    bool has_clock = type == P_TIME || type == P_DATETIME;
    if (has_clock) {
        for (int i = 0; i < 4; i++) {
            bool present;
            int field = order[i];
            if (plain_get_number(ctx, obj, time_fields[field], &time[field], &present))
                return -1;
            has_time |= present;
        }
    }
    if (type != P_TIME &&
        (plain_get_number(ctx, obj, "month", &p->month, &has_month) ||
         plain_month_code(ctx, obj, &code, &has_code)))
        return -1;
    if (has_clock) {
        for (int i = 4; i < 6; i++) {
            bool present;
            int field = order[i];
            if (plain_get_number(ctx, obj, time_fields[field], &time[field], &present))
                return -1;
            has_time |= present;
        }
    }
    if (type != P_TIME &&
        plain_get_number(ctx, obj, "year", &p->year, &has_year))
        return -1;
    if (partial ? !(has_day || has_month || has_code || has_year || has_time || extra_field) :
        type == P_TIME ? !has_time :
        (!(has_month || has_code) || (type != P_MONTHDAY && !has_year) ||
         (type != P_YEARMONTH && !has_day))) {
        JS_ThrowTypeError(ctx, "missing ISO fields");
        return -1;
    }
    int reject = iso_overflow(ctx, opts);
    if (reject < 0)
        return -1;
    if (has_code) {
        if (has_month && p->month != code) {
            JS_ThrowRangeError(ctx, "month and monthCode disagree");
            return -1;
        }
        p->month = code;
    }
    if (type != P_TIME && ((has_month && p->month <= 0) || (has_day && p->day <= 0))) {
        JS_ThrowRangeError(ctx, "month and day must be positive");
        return -1;
    }
    if (type != P_TIME && !reject) {
        p->month = max_int(1, min_int(12, p->month));
        p->day = max_int(1, min_int(iso_month_days(p->year, p->month), p->day));
    }
    p->time = has_clock ? iso_time(time, !reject) : 0;
    if (type == P_MONTHDAY) {
        if (p->month == 2 && p->day == 29 && has_year && days_in_year(p->year) != 366) {
            JS_ThrowRangeError(ctx, "invalid reference year");
            return -1;
        }
        p->year = 1972;
    }
    return 0;
}

static bool zoned_get_local(JSValueConst value, ISOPlain *local);
static JSValue js_plain_to_zoned(JSContext *ctx, JSValueConst self, int argc,
                                 JSValueConst *argv, int type);
static int zoned_relative_read(JSContext *ctx, JSValueConst value, TemporalRelative *ref);
static int zoned_relative_add(JSContext *ctx, const TemporalZoned *ref,
                              const JSTemporalDuration *d, ISOPlain *end, JSTemporalInstant *span);

static int plain_read(JSContext *ctx, JSValueConst arg, int type, JSValueConst opts, ISOPlain *p)
{
    int actual;
    ISOPlain *existing = plain_opaque(arg, &actual);
    if (existing && (actual == type ||
        ((actual == P_DATE || actual == P_DATETIME) && type != P_TIME) ||
        (actual == P_DATETIME && type == P_TIME))) {
        *p = *existing;
        if (type != P_DATETIME && type != P_TIME)
            p->time = 0;
        if (actual != type && type == P_MONTHDAY)
            p->year = 1972;
        if (actual != type && type == P_YEARMONTH)
            p->day = 1;
        return iso_overflow(ctx, opts) < 0 ? -1 : 0;
    }
    if (zoned_get_local(arg, p)) {
        if (type != P_DATETIME && type != P_TIME)
            p->time = 0;
        if (type == P_MONTHDAY)
            p->year = 1972;
        if (type == P_YEARMONTH)
            p->day = 1;
        return iso_overflow(ctx, opts) < 0 ? -1 : 0;
    }
    if (JS_IsObject(arg)) {
        *p = (ISOPlain){1972, 1, 1, 0};
        if (plain_fields(ctx, arg, type, p, false, false, opts))
            return -1;
    } else if (JS_IsString(arg)) {
        size_t len;
        const char *s = JS_ToCStringLen(ctx, &len, arg);
        if (!s)
            return -1;
        bool valid = strlen(s) == len && iso_parse_plain(s, type, p);
        JS_FreeCString(ctx, s);
        if (!valid) {
            JS_ThrowRangeError(ctx, "invalid ISO string");
            return -1;
        }
        if (iso_overflow(ctx, opts) < 0)
            return -1;
    } else {
        JS_ThrowTypeError(ctx, "expected an ISO string or field object");
        return -1;
    }
    if (!plain_valid(p, type)) {
        JS_ThrowRangeError(ctx, "invalid ISO fields");
        return -1;
    }
    return 0;
}

static JSValue js_plain_from(JSContext *ctx, JSValueConst self, int argc,
                             JSValueConst *argv, int type)
{
    ISOPlain p;
    if (plain_read(ctx, argv[0], type, argc > 1 ? argv[1] : JS_UNDEFINED, &p))
        return JS_EXCEPTION;
    return plain_new(ctx, JS_UNDEFINED, type, &p);
}

static int plain_cmp(const ISOPlain *a, const ISOPlain *b, int type)
{
    if (type != P_TIME) {
        int64_t x = iso_day(a), y = iso_day(b);
        if (x != y)
            return x < y ? -1 : 1;
    }
    return (a->time > b->time) - (a->time < b->time);
}

static JSValue js_plain_compare(JSContext *ctx, JSValueConst self, int argc,
                                JSValueConst *argv, int type)
{
    ISOPlain a, b;
    if (plain_read(ctx, argv[0], type, JS_UNDEFINED, &a) ||
        plain_read(ctx, argv[1], type, JS_UNDEFINED, &b))
        return JS_EXCEPTION;
    return js_int32(plain_cmp(&a, &b, type));
}

static JSValue js_plain_equals(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv, int type)
{
    ISOPlain *a = plain_receiver(ctx, self, type), b;
    if (!a || plain_read(ctx, argv[0], type, JS_UNDEFINED, &b))
        return JS_EXCEPTION;
    return js_bool(!plain_cmp(a, &b, type));
}

static int iso_weekday(int64_t day)
{
    return (day % 7 + 10) % 7 + 1;
}

static JSValue iso_get(JSContext *ctx, const ISOPlain *p, int field)
{
    switch (field) {
    case F_YEAR: return js_int32(p->year);
    case F_MONTH: return js_int32(p->month);
    case F_DAY: return js_int32(p->day);
    case F_CALENDAR: return JS_NewString(ctx, "iso8601");
    case F_MONTHCODE: {
        char code[] = {'M', '0' + p->month / 10, '0' + p->month % 10};
        return JS_NewStringLen(ctx, code, sizeof(code));
    }
    case F_DOW: return js_int32(iso_weekday(iso_day(p)));
    case F_DOY: return js_int32(iso_day(p) - days_from_year(p->year) + 1);
    case F_WEEK: case F_WEEK_YEAR: {
        int64_t day = iso_day(p);
        int64_t thursday = day + 4 - iso_weekday(day);
        int year = year_from_days(&thursday);
        return js_int32(field == F_WEEK_YEAR ? year : thursday / 7 + 1);
    }
    case F_DIM: return js_int32(iso_month_days(p->year, p->month));
    case F_DIY: return js_int32(days_in_year(p->year));
    case F_LEAP: return js_bool(days_in_year(p->year) == 366);
    case F_DIW: return js_int32(7);
    case F_MIY: return js_int32(12);
    case F_ERA: case F_ERA_YEAR: return JS_UNDEFINED;
    default: {
        int i = field - F_HOUR;
        return js_int32(p->time / duration_unit_ns[DUR_HOUR + i] % (time_limits[i] + 1));
    }
    }
}

static JSValue js_plain_get(JSContext *ctx, JSValueConst self, int field)
{
    ISOPlain *p = plain_receiver(ctx, self, field >> 5);
    return p ? iso_get(ctx, p, field & 31) : JS_EXCEPTION;
}

static JSValue js_plain_with(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv, int type)
{
    ISOPlain *data = plain_receiver(ctx, self, type);
    if (!data)
        return JS_EXCEPTION;
    if (!JS_IsObject(argv[0]) || plain_opaque(argv[0], NULL))
        return JS_ThrowTypeError(ctx, "expected a partial ISO field object");
    ISOPlain p = *data;
    if (plain_fields(ctx, argv[0], type, &p, true, false, argc > 1 ? argv[1] : JS_UNDEFINED))
        return JS_EXCEPTION;
    return plain_new(ctx, JS_UNDEFINED, type, &p);
}

static int iso_add_months(JSContext *ctx, ISOPlain *p, int64_t months, bool reject)
{
    int64_t index = (int64_t)p->year * 12 + p->month - 1 + months;
    int64_t year = floor_div_int64(index, 12);
    if (year < -271822 || year > 275761) {
        JS_ThrowRangeError(ctx, "ISO year out of range");
        return -1;
    }
    p->year = year;
    p->month = index - year * 12 + 1;
    int last = iso_month_days(p->year, p->month);
    if (reject && p->day > last) {
        JS_ThrowRangeError(ctx, "invalid day in resulting month");
        return -1;
    }
    p->day = min_int(p->day, last);
    return 0;
}

static int iso_add_duration(JSContext *ctx, ISOPlain *p, const JSTemporalDuration *d,
                             int type, bool reject)
{
    JSTemporalInstant fixed = duration_fixed(d);
    if (type == P_TIME) {
        int64_t sec = fixed.seconds % 86400;
        p->time = (p->time + sec * INSTANT_NS_PER_SECOND + fixed.nanos) % duration_unit_ns[DUR_DAY];
        if (p->time < 0)
            p->time += duration_unit_ns[DUR_DAY];
        return 0;
    }
    if (iso_add_months(ctx, p, (int64_t)d->field[DUR_YEAR] * 12 + (int64_t)d->field[DUR_MONTH], reject))
        return -1;
    int64_t days = (int64_t)d->field[DUR_WEEK] * 7, time = 0;
    if (type == P_DATETIME) {
        JSTemporalInstant combined = instant_normalize(fixed.seconds, p->time + fixed.nanos);
        int64_t carry = floor_div_int64(combined.seconds, 86400);
        days += carry;
        time = (combined.seconds - carry * 86400) * INSTANT_NS_PER_SECOND + combined.nanos;
    } else {
        int64_t seconds = fixed.seconds + (fixed.seconds < 0 && fixed.nanos != 0);
        days += seconds / 86400;
    }
    int64_t day = iso_day(p) + days;
    if (day < -100000032 || day > 100000032) {
        JS_ThrowRangeError(ctx, "ISO date out of range");
        return -1;
    }
    *p = iso_from_day(day, time);
    if (type == P_YEARMONTH)
        p->day = 1;
    return 0;
}

static JSValue js_plain_add(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv, int magic)
{
    int type = magic >> 5, subtract = magic & 31;
    ISOPlain *data = plain_receiver(ctx, self, type);
    JSTemporalDuration d;
    if (!data || duration_read(ctx, argv[0], &d))
        return JS_EXCEPTION;
    int reject = type == P_TIME ? 0 : iso_overflow(ctx, argc > 1 ? argv[1] : JS_UNDEFINED);
    if (reject < 0)
        return JS_EXCEPTION;
    if (subtract)
        for (int i = 0; i < DUR_FIELDS; i++)
            d.field[i] = -d.field[i];
    ISOPlain p = *data;
    if (type == P_YEARMONTH) {
        if (d.field[DUR_WEEK] || d.field[DUR_DAY] || d.field[DUR_HOUR] || d.field[DUR_MINUTE] ||
            d.field[DUR_SECOND] || d.field[DUR_MILLI] || d.field[DUR_MICRO] || d.field[DUR_NANO])
            return JS_ThrowRangeError(ctx, "year-month arithmetic requires years and months");
        p.day = duration_sign(&d) < 0 ? iso_month_days(p.year, p.month) : 1;
        if (!plain_valid(&p, P_DATE))
            return JS_ThrowRangeError(ctx, "year-month anchor outside ISO date range");
        reject = false;
    }
    if (iso_add_duration(ctx, &p, &d, type, reject))
        return JS_EXCEPTION;
    return plain_new(ctx, JS_UNDEFINED, type, &p);
}

static JSTemporalInstant iso_span(const ISOPlain *a, const ISOPlain *b)
{
    return instant_normalize((iso_day(b) - iso_day(a)) * 86400, b->time - a->time);
}

/* Find the greatest whole number of months that does not pass the target.
   ISO month ends are constrained exactly as they are for date addition. */
static int iso_whole_months(JSContext *ctx, const ISOPlain *a, const ISOPlain *b,
                            ISOPlain *pivot, int64_t *months)
{
    *months = (int64_t)(b->year - a->year) * 12 + b->month - a->month;
    *pivot = *a;
    if (iso_add_months(ctx, pivot, *months, false))
        return -1;
    int direction = plain_cmp(a, b, P_DATETIME);
    if ((direction < 0 && plain_cmp(pivot, b, P_DATETIME) > 0) ||
        (direction > 0 && plain_cmp(pivot, b, P_DATETIME) < 0)) {
        *months += direction < 0 ? -1 : 1;
        *pivot = *a;
        if (iso_add_months(ctx, pivot, *months, false))
            return -1;
    }
    return 0;
}

static JSValue iso_difference(JSContext *ctx, const ISOPlain *a, const ISOPlain *b,
                              int largest, int smallest, int increment, int mode)
{
    JSTemporalDuration d = {0};
    ISOPlain pivot = *a;
    if (largest <= DUR_MONTH) {
        int64_t months;
        if (iso_whole_months(ctx, a, b, &pivot, &months))
            return JS_EXCEPTION;
        if (smallest <= DUR_MONTH) {
            int scale = smallest == DUR_YEAR ? 12 : 1;
            int64_t step = (int64_t)scale * increment;
            int64_t count = months / step;
            ISOPlain near = *a, far = *a;
            if (iso_add_months(ctx, &near, count * step, false))
                return JS_EXCEPTION;
            int direction = plain_cmp(&near, b, P_DATETIME);
            if (direction) {
                int sign = direction < 0 ? 1 : -1;
                if (iso_add_months(ctx, &far, (count + sign) * step, false))
                    return JS_EXCEPTION;
                JSTemporalInstant x = iso_span(&near, b), y = iso_span(b, &far);
                int half = sign * instant_compare(x, y);
                if (temporal_round_up(sign < 0 ? temporal_negate_mode(mode) : mode, false,
                                      half, count % 2 != 0))
                    count += sign;
            }
            months = count * step;
            if (largest == DUR_YEAR) {
                d.field[DUR_YEAR] = months / 12;
                months %= 12;
            }
            d.field[DUR_MONTH] = months;
            return duration_new(ctx, JS_UNDEFINED, &d);
        }
        if (largest == DUR_YEAR) {
            d.field[DUR_YEAR] = months / 12;
            months %= 12;
        }
        d.field[DUR_MONTH] = months;
    }
    JSTemporalInstant rest = iso_span(&pivot, b);
    if (smallest >= DUR_WEEK) {
        if (smallest <= DUR_DAY)
            rest = temporal_round_seconds(rest, (smallest == DUR_WEEK ? 604800LL : 86400LL) * increment, mode);
        else
            rest = temporal_round(rest, duration_unit_ns[smallest] * increment, mode);
    }
    int fixed = max_int(largest, DUR_DAY);
    if (largest == DUR_WEEK || smallest == DUR_WEEK) {
        int64_t seconds = rest.seconds + (rest.seconds < 0 && rest.nanos != 0);
        int64_t weeks = seconds / 604800;
        d.field[DUR_WEEK] = weeks;
        rest.seconds -= weeks * 604800;
    }
    JSValue tail = temporal_duration_result(ctx, rest, fixed);
    if (JS_IsException(tail))
        return tail;
    JSTemporalDuration *fields = JS_GetOpaque(tail, JS_CLASS_TEMPORAL_DURATION);
    for (int i = 0; i < DUR_DAY; i++)
        fields->field[i] = d.field[i];
    return tail;
}

static JSValue js_plain_difference(JSContext *ctx, JSValueConst self, int argc,
                                    JSValueConst *argv, int magic)
{
    int type = magic >> 5, since = magic & 31;
    ISOPlain *data = plain_receiver(ctx, self, type), b;
    if (!data || plain_read(ctx, argv[0], type, JS_UNDEFINED, &b))
        return JS_EXCEPTION;
    const ISOPlain *a = data;
    int smallest = type == P_DATE ? DUR_DAY : type == P_YEARMONTH ? DUR_MONTH : DUR_NANO;
    int largest = type == P_TIME ? DUR_HOUR : type == P_YEARMONTH ? DUR_YEAR : DUR_DAY;
    int increment = 1, mode = TEMP_TRUNC;
    if (argc > 1 && !JS_IsUndefined(argv[1])) {
        JSValueConst opts = argv[1];
        if (!JS_IsObject(opts))
            return JS_ThrowTypeError(ctx, "expected difference options");
        int l = temporal_unit(ctx, opts, "largestUnit", false);
        if (l == -2)
            return JS_EXCEPTION;
        increment = temporal_increment(ctx, opts);
        if (increment < 0)
            return JS_EXCEPTION;
        int m = instant_option(ctx, opts, "roundingMode", temporal_modes, countof(temporal_modes), false);
        if (m == -2)
            return JS_EXCEPTION;
        int s = temporal_unit(ctx, opts, "smallestUnit", false);
        if (s == -2)
            return JS_EXCEPTION;
        if (m >= 0)
            mode = m;
        if (s >= 0)
            smallest = s;
        largest = l < 0 || l == DUR_FIELDS ? min_int(largest, smallest) : l;
    }
    int min_unit = type == P_TIME ? DUR_HOUR : DUR_YEAR;
    int max_unit = type == P_DATE ? DUR_DAY : type == P_YEARMONTH ? DUR_MONTH : DUR_NANO;
    if (largest < min_unit || smallest > max_unit || smallest < largest ||
        (type == P_YEARMONTH && smallest > DUR_MONTH))
        return JS_ThrowRangeError(ctx, "invalid ISO difference units");
    if (smallest >= DUR_HOUR) {
        int radix = smallest == DUR_HOUR ? 24 : smallest <= DUR_SECOND ? 60 : 1000;
        if (increment >= radix || radix % increment)
            return JS_ThrowRangeError(ctx, "invalid difference increment");
    } else if (type != P_YEARMONTH && increment > 1 && largest != smallest) {
        return JS_ThrowRangeError(ctx, "invalid calendar difference increment");
    }
    if (type == P_TIME) {
        int64_t delta = b.time - a->time;
        return temporal_duration_result(ctx, temporal_round(instant_normalize(0, since ? -delta : delta),
                                         duration_unit_ns[smallest] * increment, mode), largest);
    }
    JSValue out = iso_difference(ctx, a, &b, largest, smallest, increment,
                                 since ? temporal_negate_mode(mode) : mode);
    if (since && !JS_IsException(out)) {
        JSTemporalDuration *d = JS_GetOpaque(out, JS_CLASS_TEMPORAL_DURATION);
        for (int i = 0; i < DUR_FIELDS; i++)
            if (d->field[i])
                d->field[i] = -d->field[i];
    }
    return out;
}

typedef struct { int unit, increment, mode; } ISORound;

static int iso_round_options(JSContext *ctx, int type, JSValueConst options, ISORound *out)
{
    bool shorthand = JS_IsString(options);
    if (!shorthand && !JS_IsObject(options)) {
        JS_ThrowTypeError(ctx, "expected rounding options");
        return -1;
    }
    int increment = 1, mode = TEMP_HALF_EXPAND;
    if (!shorthand) {
        increment = temporal_increment(ctx, options);
        if (increment < 0)
            return -1;
        int m = instant_option(ctx, options, "roundingMode", temporal_modes, countof(temporal_modes), false);
        if (m == -2)
            return -1;
        if (m >= 0)
            mode = m;
    }
    int unit = temporal_unit(ctx, options, "smallestUnit", shorthand);
    if (unit == -2)
        return -1;
    if (unit < (type == P_TIME ? DUR_HOUR : DUR_DAY) || unit > DUR_NANO) {
        JS_ThrowRangeError(ctx, "invalid rounding unit");
        return -1;
    }
    int radix = unit == DUR_DAY ? 1 : unit == DUR_HOUR ? 24 : unit <= DUR_SECOND ? 60 : 1000;
    if ((unit == DUR_DAY ? increment != 1 : increment >= radix) || radix % increment) {
        JS_ThrowRangeError(ctx, "invalid rounding increment");
        return -1;
    }
    *out = (ISORound){unit, increment, mode};
    return 0;
}

static ISOPlain iso_round_record(const ISOPlain *data, int type, ISORound options)
{
    JSTemporalInstant r = temporal_round(instant_normalize(0, data->time),
                                         duration_unit_ns[options.unit] * options.increment, options.mode);
    int64_t time = (r.seconds % 86400) * INSTANT_NS_PER_SECOND + r.nanos;
    return type == P_TIME ? (ISOPlain){1972, 1, 1, time} :
           iso_from_day(iso_day(data) + r.seconds / 86400, time);
}

static JSValue js_plain_round(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv, int type)
{
    ISOPlain *data = plain_receiver(ctx, self, type);
    ISORound options;
    if (!data || iso_round_options(ctx, type, argv[0], &options))
        return JS_EXCEPTION;
    ISOPlain out = iso_round_record(data, type, options);
    return plain_new(ctx, JS_UNDEFINED, type, &out);
}

static JSValue js_plain_convert(JSContext *ctx, JSValueConst self, int argc,
                                JSValueConst *argv, int magic)
{
    int type = magic >> 5, dest = magic & 31;
    ISOPlain *data = plain_receiver(ctx, self, type);
    if (!data)
        return JS_EXCEPTION;
    if (dest == P_COUNT) {
        if (iso_calendar(ctx, argv[0]))
            return JS_EXCEPTION;
        return plain_new(ctx, JS_UNDEFINED, type, data);
    }
    ISOPlain p = *data;
    if (dest == P_DATE || dest == P_DATETIME) {
        if (type == P_YEARMONTH || type == P_MONTHDAY) {
            if (!JS_IsObject(argv[0]))
                return JS_ThrowTypeError(ctx, "expected date fields");
            bool present;
            const char *key = type == P_YEARMONTH ? "day" : "year";
            if (plain_get_number(ctx, argv[0], key, type == P_YEARMONTH ? &p.day : &p.year, &present))
                return JS_EXCEPTION;
            if (!present)
                return JS_ThrowTypeError(ctx, "missing date field");
            p.day = max_int(1, min_int(p.day, iso_month_days(p.year, p.month)));
        }
        if (dest == P_DATETIME) {
            ISOPlain time;
            if (argc && !JS_IsUndefined(argv[0])) {
                if (plain_read(ctx, argv[0], P_TIME, JS_UNDEFINED, &time))
                    return JS_EXCEPTION;
                p.time = time.time;
            } else {
                p.time = 0;
            }
        } else {
            p.time = 0;
        }
    } else if (dest == P_YEARMONTH) {
        p.day = 1;
        p.time = 0;
    } else if (dest == P_MONTHDAY) {
        p.year = 1972;
        p.time = 0;
    }
    return plain_new(ctx, JS_UNDEFINED, dest, &p);
}

typedef struct {
    JSTemporalInstant instant;
    const TemporalZone *zone;
    const char *id;
} ISOZoneText;

static JSValue iso_format(JSContext *ctx, ISOPlain p, int type, JSValueConst opts,
                          const ISOZoneText *zone_text)
{
    bool clock = type == P_TIME || type == P_DATETIME;
    int calendar = 0, digits = -1, unit = -1, mode = TEMP_TRUNC;
    int offset_display = 0, zone_display = 0;
    if (!JS_IsUndefined(opts)) {
        if (!JS_IsObject(opts))
            return JS_ThrowTypeError(ctx, "expected ISO formatting options");
        if (type != P_TIME) {
            static const char *const options[] = {"auto", "always", "never", "critical"};
            calendar = instant_option(ctx, opts, "calendarName", options, countof(options), false);
            if (calendar == -2)
                return JS_EXCEPTION;
        }
        if (clock) {
            JSValue v = JS_GetPropertyStr(ctx, opts, "fractionalSecondDigits");
            if (JS_IsException(v))
                return JS_EXCEPTION;
            if (JS_IsNumber(v)) {
                double n;
                JS_ToFloat64Free(ctx, &n, v);
                if (!(floor(n) >= 0 && floor(n) <= 9))
                    return JS_ThrowRangeError(ctx, "invalid fractionalSecondDigits");
                digits = floor(n);
            } else if (!JS_IsUndefined(v)) {
                size_t len;
                const char *text = JS_ToCStringLen(ctx, &len, v);
                JS_FreeValue(ctx, v);
                if (!text)
                    return JS_EXCEPTION;
                bool valid = len == 4 && !memcmp(text, "auto", 4);
                JS_FreeCString(ctx, text);
                if (!valid)
                    return JS_ThrowRangeError(ctx, "invalid fractionalSecondDigits");
            }
            if (zone_text) {
                static const char *const values[] = {"auto", "never"};
                offset_display = instant_option(ctx, opts, "offset", values, countof(values), false);
                if (offset_display == -2)
                    return JS_EXCEPTION;
            }
            int m = instant_option(ctx, opts, "roundingMode", temporal_modes, countof(temporal_modes), false);
            if (m == -2)
                return JS_EXCEPTION;
            if (m >= 0)
                mode = m;
            unit = temporal_unit(ctx, opts, "smallestUnit", false);
            if (unit == -2)
                return JS_EXCEPTION;
            if (unit >= 0) {
                if (unit < DUR_MINUTE || unit > DUR_NANO)
                    return JS_ThrowRangeError(ctx, "invalid ISO formatting unit");
                digits = unit <= DUR_SECOND ? 0 : (unit - DUR_SECOND) * 3;
            }
        }
    }
    if (zone_text && JS_IsObject(opts)) {
        static const char *const values[] = {"auto", "never", "critical"};
        zone_display = instant_option(ctx, opts, "timeZoneName", values, countof(values), false);
        if (zone_display == -2)
            return JS_EXCEPTION;
    }
    JSTemporalInstant display = zone_text ? zone_text->instant : (JSTemporalInstant){0};
    if (clock && digits >= 0) {
        int64_t step = 1;
        if (unit == DUR_MINUTE)
            step = duration_unit_ns[unit];
        else
            for (int i = digits; i < 9; i++)
                step *= 10;
        if (zone_text) {
            int64_t base = floor_div_int64(display.seconds, 86400) * 86400;
            JSTemporalInstant remainder = {display.seconds - base, display.nanos};
            display = temporal_round(remainder, step, mode);
            display.seconds += base;
            if (!instant_in_range(display))
                return JS_ThrowRangeError(ctx, "rounded instant outside supported range");
            int64_t local_seconds = display.seconds + temporal_zone_offset(zone_text->zone, display.seconds);
            int64_t day = floor_div_int64(local_seconds, 86400);
            p = iso_from_day(day, (local_seconds - day * 86400) * INSTANT_NS_PER_SECOND + display.nanos);
        } else {
            JSTemporalInstant r = temporal_round(instant_normalize(0, p.time), step, mode);
            if (type == P_DATETIME && r.seconds >= 86400)
                p = iso_from_day(iso_day(&p) + 1, 0);
            p.time = (r.seconds % 86400) * INSTANT_NS_PER_SECOND + r.nanos;
        }
        if (!plain_valid(&p, type))
            return JS_ThrowRangeError(ctx, "rounded ISO time outside supported range");
    }
#ifdef JAXCORE_JS_TEMPORAL_NAMED_ZONES
    char text[336], *out = text;
#else
    char text[80], *out = text;
#endif
    bool show_calendar = calendar == 1 || calendar == 3;
    if (type != P_TIME) {
        if (type != P_MONTHDAY || show_calendar) {
            out += p.year >= 0 && p.year <= 9999 ?
                   sprintf(out, "%04d-", p.year) : sprintf(out, "%+07d-", p.year);
        }
        out += sprintf(out, "%02d", p.month);
        if (type != P_YEARMONTH || show_calendar)
            out += sprintf(out, "-%02d", p.day);
    }
    if (clock) {
        if (type == P_DATETIME)
            *out++ = 'T';
        int seconds = p.time / INSTANT_NS_PER_SECOND;
        out += sprintf(out, "%02d:%02d", seconds / 3600, seconds / 60 % 60);
        if (unit != DUR_MINUTE)
            out += sprintf(out, ":%02d", seconds % 60);
        char frac[12];
        snprintf(frac, sizeof(frac), "%09u", (unsigned)(p.time % INSTANT_NS_PER_SECOND));
        if (digits < 0) {
            digits = 9;
            while (digits && frac[digits - 1] == '0')
                digits--;
        }
        if (digits) {
            *out++ = '.';
            memcpy(out, frac, digits);
            out += digits;
        }
    }
    if (zone_text) {
        if (offset_display != 1) {
            char offset[12];
            temporal_offset_text(temporal_zone_offset(zone_text->zone, display.seconds), true, offset);
            size_t length = strlen(offset);
            memcpy(out, offset, length);
            out += length;
        }
        if (zone_display != 1) {
            *out++ = '[';
            if (zone_display == 2)
                *out++ = '!';
            size_t length = strlen(zone_text->id);
            memcpy(out, zone_text->id, length);
            out += length;
            *out++ = ']';
        }
    }
    if (show_calendar) {
        const char *annotation = calendar == 3 ? "[!u-ca=iso8601]" : "[u-ca=iso8601]";
        memcpy(out, annotation, strlen(annotation));
        out += strlen(annotation);
    }
    return JS_NewStringLen(ctx, text, out - text);
}

static JSValue js_plain_string(JSContext *ctx, JSValueConst self, int argc,
                                JSValueConst *argv, int magic)
{
    int type = magic >> 5, basic = magic & 31;
    ISOPlain *record = plain_receiver(ctx, self, type);
    return record ? iso_format(ctx, *record, type, !basic && argc ? argv[0] : JS_UNDEFINED, NULL) :
                    JS_EXCEPTION;
}

#define PMAGIC(field) ((PTYPE << 5) | (field))
#define PGET(name, field) JS_CGETSET_MAGIC_DEF(name, js_plain_get, NULL, PMAGIC(field))
#define PCONVERT(name, argc, type) JS_CFUNC_MAGIC_DEF(name, argc, js_plain_convert, PMAGIC(type))
#define PCORE(tag) \
    JS_CFUNC_MAGIC_DEF("equals", 1, js_plain_equals, PTYPE), \
    JS_CFUNC_MAGIC_DEF("with", 1, js_plain_with, PTYPE), \
    JS_CFUNC_MAGIC_DEF("toString", 0, js_plain_string, PMAGIC(0)), \
    JS_CFUNC_MAGIC_DEF("toJSON", 0, js_plain_string, PMAGIC(1)), \
    JS_CFUNC_DEF("valueOf", 0, js_instant_value_of), \
    JS_PROP_STRING_DEF("[Symbol.toStringTag]", "Temporal." tag, JS_PROP_CONFIGURABLE)
#define PARITH \
    JS_CFUNC_MAGIC_DEF("add", 1, js_plain_add, PMAGIC(0)), \
    JS_CFUNC_MAGIC_DEF("subtract", 1, js_plain_add, PMAGIC(1)), \
    JS_CFUNC_MAGIC_DEF("until", 1, js_plain_difference, PMAGIC(0)), \
    JS_CFUNC_MAGIC_DEF("since", 1, js_plain_difference, PMAGIC(1))
#define PCLOCK \
    PGET("hour", F_HOUR), PGET("minute", F_MINUTE), PGET("second", F_SECOND), \
    PGET("millisecond", F_MILLI), PGET("microsecond", F_MICRO), PGET("nanosecond", F_NANO)
#define PCAL \
    PGET("calendarId", F_CALENDAR), PGET("monthCode", F_MONTHCODE)
#define PYM \
    PCAL, PGET("year", F_YEAR), PGET("month", F_MONTH), \
    PGET("daysInMonth", F_DIM), PGET("daysInYear", F_DIY), PGET("inLeapYear", F_LEAP), \
    PGET("monthsInYear", F_MIY), PGET("era", F_ERA), PGET("eraYear", F_ERA_YEAR)
#define PDATE \
    PYM, PGET("day", F_DAY), PGET("dayOfWeek", F_DOW), PGET("dayOfYear", F_DOY), \
    PGET("weekOfYear", F_WEEK), PGET("yearOfWeek", F_WEEK_YEAR), PGET("daysInWeek", F_DIW), \
    PCONVERT("withCalendar", 1, P_COUNT)

#define PTYPE P_DATE
static const JSCFunctionListEntry plain_date_proto[] = {
    PCORE("PlainDate"), PARITH, PDATE,
    PCONVERT("toPlainDateTime", 0, P_DATETIME), PCONVERT("toPlainYearMonth", 0, P_YEARMONTH),
    PCONVERT("toPlainMonthDay", 0, P_MONTHDAY),
    JS_CFUNC_MAGIC_DEF("toZonedDateTime", 1, js_plain_to_zoned, P_DATE),
};
#undef PTYPE
#define PTYPE P_TIME
static const JSCFunctionListEntry plain_time_proto[] = {
    PCORE("PlainTime"), PARITH, PCLOCK,
    JS_CFUNC_MAGIC_DEF("round", 1, js_plain_round, PTYPE),
};
#undef PTYPE
#define PTYPE P_DATETIME
static const JSCFunctionListEntry plain_datetime_proto[] = {
    PCORE("PlainDateTime"), PARITH, PDATE, PCLOCK,
    PCONVERT("toPlainDate", 0, P_DATE), PCONVERT("toPlainTime", 0, P_TIME),
    PCONVERT("withPlainTime", 0, P_DATETIME),
    JS_CFUNC_MAGIC_DEF("toZonedDateTime", 1, js_plain_to_zoned, P_DATETIME),
    JS_CFUNC_MAGIC_DEF("round", 1, js_plain_round, PTYPE),
};
#undef PTYPE
#define PTYPE P_YEARMONTH
static const JSCFunctionListEntry plain_yearmonth_proto[] = {
    PCORE("PlainYearMonth"), PARITH, PYM,
    PCONVERT("toPlainDate", 1, P_DATE),
};
#undef PTYPE
#define PTYPE P_MONTHDAY
static const JSCFunctionListEntry plain_monthday_proto[] = {
    PCORE("PlainMonthDay"), PCAL, PGET("day", F_DAY), PCONVERT("toPlainDate", 1, P_DATE),
};
#undef PTYPE
#undef PMAGIC
#undef PGET
#undef PCONVERT
#undef PCORE
#undef PARITH
#undef PCLOCK
#undef PCAL
#undef PYM
#undef PDATE

static int js_add_temporal_plain(JSContext *ctx, JSValueConst ns)
{
    static const struct {
        const char *name;
        int length;
        const JSCFunctionListEntry *proto;
        int count;
    } definitions[] = {
        {"PlainDate", 3, plain_date_proto, countof(plain_date_proto)},
        {"PlainTime", 0, plain_time_proto, countof(plain_time_proto)},
        {"PlainDateTime", 3, plain_datetime_proto, countof(plain_datetime_proto)},
        {"PlainYearMonth", 2, plain_yearmonth_proto, countof(plain_yearmonth_proto)},
        {"PlainMonthDay", 2, plain_monthday_proto, countof(plain_monthday_proto)},
    };
    static const JSCFunctionListEntry methods[][2] = {
#define PLAIN_STATIC(type) { JS_CFUNC_MAGIC_DEF("from", 1, js_plain_from, type), \
                             JS_CFUNC_MAGIC_DEF("compare", 2, js_plain_compare, type) }
        PLAIN_STATIC(P_DATE), PLAIN_STATIC(P_TIME), PLAIN_STATIC(P_DATETIME),
        PLAIN_STATIC(P_YEARMONTH), PLAIN_STATIC(P_MONTHDAY),
#undef PLAIN_STATIC
    };
    static const JSClassShortDef def = { JS_ATOM_Object, js_plain_finalizer, NULL };
    JSCFunctionType constructor = {.generic_magic = js_plain_constructor};
    for (int type = 0; type < P_COUNT; type++) {
        int cls = JS_CLASS_TEMPORAL_DATE + type;
        if (!JS_IsRegisteredClass(ctx->rt, cls) && init_class_range(ctx->rt, &def, cls, 1))
            return -1;
        JSValue ctor = JS_NewCConstructor(ctx, cls, definitions[type].name, constructor.generic,
                                          definitions[type].length, JS_CFUNC_constructor_magic, type,
                                          JS_UNDEFINED, methods[type], type == P_MONTHDAY ? 1 : 2,
                                          definitions[type].proto, definitions[type].count, JS_NEW_CTOR_NO_GLOBAL);
        if (JS_IsException(ctor))
            return -1;
        if (JS_DefinePropertyValueStr(ctx, ns, definitions[type].name, ctor,
                                      JS_PROP_WRITABLE | JS_PROP_CONFIGURABLE) < 0)
            return -1;
    }
    return 0;
}

static int iso_relative_read(JSContext *ctx, JSValueConst options, TemporalRelative *ref)
{
    if (JS_IsUndefined(options))
        return 0;
    if (!JS_IsObject(options)) {
        JS_ThrowTypeError(ctx, "expected duration options");
        return -1;
    }
    JSValue val = JS_GetPropertyStr(ctx, options, "relativeTo");
    if (JS_IsException(val))
        return -1;
    if (JS_IsUndefined(val))
        return 0;
    bool zoned = false;
    if (JS_IsString(val)) {
        const char *text = JS_ToCString(ctx, val);
        if (!text) {
            JS_FreeValue(ctx, val);
            return -1;
        }
        for (const char *s = strchr(text, '['); s; s = strchr(s + 1, '[')) {
            const char *end = strchr(s, ']');
            if (end && !memchr(s, '=', end - s)) {
                zoned = true;
                break;
            }
        }
        JS_FreeCString(ctx, text);
    } else if (JS_IsObject(val) && !plain_opaque(val, NULL)) {
        JSValue tz = JS_GetPropertyStr(ctx, val, "timeZone");
        if (JS_IsException(tz)) {
            JS_FreeValue(ctx, val);
            return -1;
        }
        zoned = !JS_IsUndefined(tz);
        JS_FreeValue(ctx, tz);
    }
    if (zoned || JS_GetClassID(val) == JS_CLASS_TEMPORAL_ZONED) {
        int result = zoned_relative_read(ctx, val, ref);
        JS_FreeValue(ctx, val);
        return result;
    }
    int err = plain_read(ctx, val, P_DATETIME, JS_UNDEFINED, &ref->local);
    if (!err) {
        ref->local.time = 0;
        ref->has_zone = false;
    }
    JS_FreeValue(ctx, val);
    return err ? -1 : 1;
}

static int iso_relative_span(JSContext *ctx, const TemporalRelative *ref, const JSTemporalDuration *d,
                             ISOPlain *end, JSTemporalInstant *span)
{
    if (ref->has_zone)
        return zoned_relative_add(ctx, &ref->zoned, d, end, span);
    *end = ref->local;
    if (iso_add_duration(ctx, end, d, P_DATETIME, false))
        return -1;
    if (!plain_valid(end, P_DATETIME)) {
        JS_ThrowRangeError(ctx, "relative duration ends outside supported ISO range");
        return -1;
    }
    *span = iso_span(&ref->local, end);
    return 0;
}

static double iso_seconds(JSTemporalInstant delta)
{
    if (delta.seconds < 0) {
        delta = temporal_negate(delta);
        return -((double)delta.seconds + delta.nanos / 1e9);
    }
    return (double)delta.seconds + delta.nanos / 1e9;
}

static JSValue iso_relative_total(JSContext *ctx, const ISOPlain *ref, const ISOPlain *end, int unit)
{
    ISOPlain pivot;
    int64_t months;
    if (iso_whole_months(ctx, ref, end, &pivot, &months))
        return JS_EXCEPTION;
    int scale = unit == DUR_YEAR ? 12 : 1;
    int64_t whole = months / scale;
    pivot = *ref;
    if (iso_add_months(ctx, &pivot, whole * scale, false))
        return JS_EXCEPTION;
    int direction = plain_cmp(&pivot, end, P_DATETIME);
    if (!direction)
        return JS_NewInt64(ctx, whole);
    ISOPlain next = *ref;
    if (iso_add_months(ctx, &next, (whole + (direction < 0 ? 1 : -1)) * scale, false))
        return JS_EXCEPTION;
    return js_float64(whole + iso_seconds(iso_span(&pivot, end)) /
                      fabs(iso_seconds(iso_span(&pivot, &next))));
}
