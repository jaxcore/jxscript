/* UTC and fixed offsets do not require a host time-zone database. Keep UTC
   distinct from +00:00, since the identifier is observable. */
typedef struct {
    JSTemporalInstant instant;
    int offset_minutes;
    bool utc;
} FixedZoned;

enum { Z_EPOCH_MS = 32, Z_EPOCH_NS, Z_ZONE, Z_OFFSET, Z_OFFSET_NS, Z_HOURS_IN_DAY,
       Z_INSTANT, Z_DATE, Z_TIME, Z_DATETIME, Z_START_OF_DAY };

typedef struct {
    const char *offset;
    size_t offset_length;
    const char *zone;
    size_t zone_length;
    bool zulu;
    const char *annotations;
} ZonedSuffix;

static bool fixed_zone_parse_id(const char *s, size_t len, int *minutes, bool *utc)
{
    if (len == 3 && (s[0] | 32) == 'u' && (s[1] | 32) == 't' && (s[2] | 32) == 'c') {
        *minutes = 0;
        *utc = true;
        return true;
    }
    if ((len != 3 && len != 5 && len != 6) || (*s != '+' && *s != '-'))
        return false;
    int hours, mins = 0;
    const char *end = instant_digits(s + 1, 2, &hours);
    if (!end || hours > 23)
        return false;
    if (len > 3) {
        if (len == 6 && *end++ != ':')
            return false;
        if (!instant_digits(end, 2, &mins) || mins > 59)
            return false;
    }
    *minutes = (*s == '-' ? -1 : 1) * (hours * 60 + mins);
    *utc = false;
    return true;
}

static bool zoned_suffix(const char *s, ZonedSuffix *p)
{
    *p = (ZonedSuffix){0};
    int n;
    const char *date = iso_parse_year(s, &n);
    if (!date)
        return false;
    bool dash = *date == '-';
    date = instant_digits(date + dash, 2, &n);
    if (!date || (dash && *date != '-'))
        return false;
    date = instant_digits(date + dash, 2, &n);
    if (!date)
        return false;
    if (*date == 'T' || *date == 't' || *date == ' ') {
        int64_t ignored;
        date = instant_clock(date + 1, false, &ignored);
        if (!date)
            return false;
        if (*date == 'z' || *date == 'Z') {
            p->zulu = true;
            date++;
        } else if (*date == '+' || *date == '-') {
            p->offset = date;
            date = instant_clock(date + 1, true, &ignored);
            if (!date)
                return false;
            p->offset_length = date - p->offset;
        }
    }
    p->annotations = date;
    if (!instant_annotations(date))
        return false;
    for (const char *bracket = date; *bracket; ) {
        const char *start = bracket + 1;
        start += *start == '!';
        const char *end = strchr(start, ']');
        if (!memchr(start, '=', end - start)) {
            p->zone = start;
            p->zone_length = end - start;
            break;
        }
        bracket = end + 1;
    }
    return true;
}

static int fixed_zone_read(JSContext *ctx, JSValueConst value, bool allow_iso,
                           int *minutes, bool *utc)
{
    if (!JS_IsString(value)) {
        JS_ThrowTypeError(ctx, "expected a time zone string");
        return -1;
    }
    size_t len;
    const char *s = JS_ToCStringLen(ctx, &len, value);
    if (!s)
        return -1;
    bool valid = false;
    if (strlen(s) == len) {
        valid = fixed_zone_parse_id(s, len, minutes, utc);
        ZonedSuffix parts;
        if (!valid && allow_iso && zoned_suffix(s, &parts)) {
            ISOPlain local;
            if (parts.zulu) {
                JSTemporalInstant instant;
                valid = instant_parse(s, &instant);
            } else {
                valid = iso_parse_plain(s, P_DATETIME, &local);
            }
            if (valid) {
                if (parts.zone)
                    valid = fixed_zone_parse_id(parts.zone, parts.zone_length, minutes, utc);
                else if (parts.offset)
                    valid = fixed_zone_parse_id(parts.offset, parts.offset_length, minutes, utc);
                else {
                    *minutes = 0;
                    *utc = true;
                    valid = parts.zulu;
                }
            }
        }
    }
    JS_FreeCString(ctx, s);
    if (!valid) {
        JS_ThrowRangeError(ctx, "time zone requires UTC or a fixed offset");
        return -1;
    }
    return 0;
}

static void fixed_zone_text(int minutes, bool utc, char out[8])
{
    if (utc) {
        memcpy(out, "UTC", 4);
    } else {
        unsigned absolute = abs(minutes);
        snprintf(out, 8, "%c%02u:%02u", minutes < 0 ? '-' : '+', absolute / 60, absolute % 60);
    }
}

static ISOPlain zoned_local(const FixedZoned *z)
{
    int64_t seconds = z->instant.seconds + z->offset_minutes * 60;
    int64_t day = floor_div_int64(seconds, 86400);
    return iso_from_day(day, (seconds - day * 86400) * INSTANT_NS_PER_SECOND + z->instant.nanos);
}

static JSTemporalInstant zoned_from_local(const ISOPlain *p, int minutes)
{
    return instant_normalize(iso_day(p) * 86400 - minutes * 60, p->time);
}

static bool zoned_get_instant(JSValueConst value, JSTemporalInstant *out)
{
    FixedZoned *z = JS_GetOpaque(value, JS_CLASS_TEMPORAL_ZONED);
    if (!z)
        return false;
    *out = z->instant;
    return true;
}

static bool zoned_get_local(JSValueConst value, ISOPlain *local)
{
    FixedZoned *z = JS_GetOpaque(value, JS_CLASS_TEMPORAL_ZONED);
    if (!z)
        return false;
    *local = zoned_local(z);
    return true;
}

static void js_zoned_finalizer(JSRuntime *rt, JSValueConst value)
{
    js_free_rt(rt, JS_GetOpaque(value, JS_CLASS_TEMPORAL_ZONED));
}

static JSValue zoned_new(JSContext *ctx, JSValueConst target, const FixedZoned *z)
{
    if (!instant_in_range(z->instant))
        return JS_ThrowRangeError(ctx, "zoned instant outside supported range");
    JSValue obj = js_create_from_ctor(ctx, target, JS_CLASS_TEMPORAL_ZONED);
    if (JS_IsException(obj))
        return obj;
    FixedZoned *data = js_malloc(ctx, sizeof(*data));
    if (!data) {
        JS_FreeValue(ctx, obj);
        return JS_EXCEPTION;
    }
    *data = *z;
    JS_SetOpaqueInternal(obj, data);
    return obj;
}

static int zoned_disambiguation(JSContext *ctx, JSValueConst opts)
{
    static const char *const values[] = {"compatible", "earlier", "later", "reject"};
    return instant_option(ctx, opts, "disambiguation", values, countof(values), false);
}

static int zoned_offset_option(JSContext *ctx, JSValueConst opts)
{
    static const char *const values[] = {"reject", "use", "ignore", "prefer"};
    return instant_option(ctx, opts, "offset", values, countof(values), false);
}

static int zoned_parse_offset(JSContext *ctx, const char *text, size_t len, int64_t *ns)
{
    if (!len || (*text != '+' && *text != '-'))
        goto invalid;
    const char *end = instant_clock(text + 1, true, ns);
    if (!end || end - text != len)
        goto invalid;
    if (*text == '-')
        *ns = -*ns;
    return 0;
invalid:
    JS_ThrowRangeError(ctx, "invalid ISO offset");
    return -1;
}

/* Offset fields accept a string or an object that converts to a string. */
static int zoned_read_offset(JSContext *ctx, JSValue value, int64_t *out)
{
    value = JS_ToPrimitiveFree(ctx, value, HINT_STRING);
    if (JS_IsException(value))
        return -1;
    if (!JS_IsString(value)) {
        JS_FreeValue(ctx, value);
        JS_ThrowTypeError(ctx, "expected an offset string");
        return -1;
    }
    size_t len;
    const char *text = JS_ToCStringLen(ctx, &len, value);
    JS_FreeValue(ctx, value);
    if (!text)
        return -1;
    int status = zoned_parse_offset(ctx, text, len, out);
    JS_FreeCString(ctx, text);
    return status;
}

static int zoned_apply_offset(JSContext *ctx, FixedZoned *z, const ISOPlain *local,
                               bool zulu, bool has_offset, int64_t offset, int policy)
{
    if (!plain_valid(local, P_DATETIME)) {
        JS_ThrowRangeError(ctx, "invalid zoned ISO fields");
        return -1;
    }
    int64_t zone_offset = (int64_t)z->offset_minutes * 60 * INSTANT_NS_PER_SECOND;
    if (!zulu && has_offset && (policy <= 0 || policy == 3) &&
        zoned_from_local(local, 0).seconds < -INSTANT_LIMIT_SECONDS) {
        JS_ThrowRangeError(ctx, "local wall clock outside offset matching range");
        return -1;
    }
    if (zulu || (has_offset && policy == 1)) {
        z->instant = instant_normalize(iso_day(local) * 86400, local->time - offset);
    } else {
        if (has_offset && policy <= 0 && offset != zone_offset) {
            JS_ThrowRangeError(ctx, "offset does not match the time zone");
            return -1;
        }
        z->instant = zoned_from_local(local, z->offset_minutes);
    }
    if (!instant_in_range(z->instant)) {
        JS_ThrowRangeError(ctx, "zoned instant outside supported range");
        return -1;
    }
    return 0;
}

static int zoned_read(JSContext *ctx, JSValueConst value, JSValueConst opts, FixedZoned *z)
{
    FixedZoned *other = JS_GetOpaque(value, JS_CLASS_TEMPORAL_ZONED);
    ISOPlain local;
    bool has_offset = false, zulu = false;
    int64_t offset = 0;
    if (other) {
        *z = *other;
    } else if (JS_IsString(value)) {
        size_t len;
        const char *text = JS_ToCStringLen(ctx, &len, value);
        if (!text)
            return -1;
        ZonedSuffix parts;
        bool valid = strlen(text) == len && zoned_suffix(text, &parts) && parts.zone &&
                     fixed_zone_parse_id(parts.zone, parts.zone_length, &z->offset_minutes, &z->utc) &&
                     iso_annotations(parts.annotations, false);
        if (valid) {
            zulu = parts.zulu;
            has_offset = parts.offset != NULL;
            if (has_offset && zoned_parse_offset(ctx, parts.offset, parts.offset_length, &offset)) {
                JS_FreeCString(ctx, text);
                return -1;
            }
            if (zulu) {
                JSTemporalInstant x;
                valid = instant_parse(text, &x);
                if (valid) {
                    int64_t day = floor_div_int64(x.seconds, 86400);
                    local = iso_from_day(day, (x.seconds - day * 86400) * INSTANT_NS_PER_SECOND + x.nanos);
                }
            } else {
                valid = iso_parse_plain(text, P_DATETIME, &local);
            }
        }
        JS_FreeCString(ctx, text);
        if (!valid) {
            JS_ThrowRangeError(ctx, "expected an ISO zoned string with UTC or a fixed offset");
            return -1;
        }
    } else if (!JS_IsObject(value)) {
        JS_ThrowTypeError(ctx, "expected a zoned date-time string or object");
        return -1;
    }
    if (!JS_IsUndefined(opts) && !JS_IsObject(opts)) {
        JS_ThrowTypeError(ctx, "expected zoned date-time options");
        return -1;
    }
    int policy = -1;
    if (JS_IsObject(opts)) {
        if (zoned_disambiguation(ctx, opts) == -2)
            return -1;
        policy = zoned_offset_option(ctx, opts);
        if (policy == -2)
            return -1;
    }
    if (other)
        return iso_overflow(ctx, opts) < 0 ? -1 : 0;
    if (JS_IsObject(value)) {
        JSValue zone = JS_GetPropertyStr(ctx, value, "timeZone");
        if (JS_IsException(zone))
            return -1;
        int status = fixed_zone_read(ctx, zone, true, &z->offset_minutes, &z->utc);
        JS_FreeValue(ctx, zone);
        if (status < 0)
            return -1;
        JSValue off = JS_GetPropertyStr(ctx, value, "offset");
        if (JS_IsException(off))
            return -1;
        has_offset = !JS_IsUndefined(off);
        if (has_offset && zoned_read_offset(ctx, off, &offset))
            return -1;
        if (plain_read(ctx, value, P_DATETIME, opts, &local))
            return -1;
    } else if (iso_overflow(ctx, opts) < 0) {
        return -1;
    }
    return zoned_apply_offset(ctx, z, &local, zulu, has_offset, offset, policy);
}

static int zoned_relative_read(JSContext *ctx, JSValueConst value, ISOPlain *local)
{
    FixedZoned z;
    if (zoned_read(ctx, value, JS_UNDEFINED, &z))
        return -1;
    /* A fixed zone has no transitions. Relative arithmetic on its local
       timeline has the same differences as its epoch timeline. */
    *local = zoned_local(&z);
    return 1;
}

static JSValue js_zoned_constructor(JSContext *ctx, JSValueConst target, int argc, JSValueConst *argv)
{
    FixedZoned z;
    if (instant_read_ns(ctx, argv[0], &z.instant) ||
        fixed_zone_read(ctx, argv[1], false, &z.offset_minutes, &z.utc))
        return JS_EXCEPTION;
    if (argc > 2 && !JS_IsUndefined(argv[2])) {
        if (!JS_IsString(argv[2]))
            return JS_ThrowTypeError(ctx, "expected a calendar identifier");
        size_t length;
        const char *id = JS_ToCStringLen(ctx, &length, argv[2]);
        if (!id)
            return JS_EXCEPTION;
        bool valid = iso_id(id, length);
        JS_FreeCString(ctx, id);
        if (!valid)
            return JS_ThrowRangeError(ctx, "only the ISO 8601 calendar is available");
    }
    return zoned_new(ctx, target, &z);
}

static JSValue js_zoned_from(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    FixedZoned z;
    if (zoned_read(ctx, argv[0], argc > 1 ? argv[1] : JS_UNDEFINED, &z))
        return JS_EXCEPTION;
    return zoned_new(ctx, JS_UNDEFINED, &z);
}

static JSValue js_zoned_compare(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    FixedZoned a, b;
    if (zoned_read(ctx, argv[0], JS_UNDEFINED, &a) || zoned_read(ctx, argv[1], JS_UNDEFINED, &b))
        return JS_EXCEPTION;
    return js_int32(instant_compare(a.instant, b.instant));
}

static JSValue js_zoned_equals(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    FixedZoned *a = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED), b;
    if (!a || zoned_read(ctx, argv[0], JS_UNDEFINED, &b))
        return JS_EXCEPTION;
    return js_bool(!instant_compare(a->instant, b.instant) &&
                   a->offset_minutes == b.offset_minutes && a->utc == b.utc);
}

static JSValue js_instant_to_zoned(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    JSTemporalInstant *instant = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_INSTANT);
    if (!instant)
        return JS_EXCEPTION;
    FixedZoned z = { .instant = *instant };
    if (fixed_zone_read(ctx, argv[0], true, &z.offset_minutes, &z.utc))
        return JS_EXCEPTION;
    return zoned_new(ctx, JS_UNDEFINED, &z);
}

static JSValue js_plain_to_zoned(JSContext *ctx, JSValueConst self, int argc,
                                 JSValueConst *argv, int type)
{
    ISOPlain *data = plain_receiver(ctx, self, type);
    if (!data)
        return JS_EXCEPTION;
    ISOPlain local = *data, clock;
    FixedZoned z;
    JSValue zone;
    if (type == P_DATE && JS_IsObject(argv[0])) {
        zone = JS_GetPropertyStr(ctx, argv[0], "timeZone");
        if (JS_IsException(zone))
            return JS_EXCEPTION;
        if (JS_IsUndefined(zone))
            return JS_ThrowTypeError(ctx, "timeZone is required");
        JSValue time = JS_GetPropertyStr(ctx, argv[0], "plainTime");
        if (JS_IsException(time)) {
            JS_FreeValue(ctx, zone);
            return JS_EXCEPTION;
        }
        if (!JS_IsUndefined(time)) {
            int result = plain_read(ctx, time, P_TIME, JS_UNDEFINED, &clock);
            JS_FreeValue(ctx, time);
            if (result < 0) {
                JS_FreeValue(ctx, zone);
                return JS_EXCEPTION;
            }
            local.time = clock.time;
        }
    } else {
        zone = JS_DupValue(ctx, argv[0]);
    }
    int result = fixed_zone_read(ctx, zone, true, &z.offset_minutes, &z.utc);
    JS_FreeValue(ctx, zone);
    if (result < 0)
        return JS_EXCEPTION;
    if (type == P_DATETIME && argc > 1 && !JS_IsUndefined(argv[1])) {
        if (!JS_IsObject(argv[1]))
            return JS_ThrowTypeError(ctx, "expected zoned conversion options");
        if (zoned_disambiguation(ctx, argv[1]) == -2)
            return JS_EXCEPTION;
    }
    if (zoned_apply_offset(ctx, &z, &local, false, false, 0, -1))
        return JS_EXCEPTION;
    return zoned_new(ctx, JS_UNDEFINED, &z);
}

static JSValue js_zoned_get(JSContext *ctx, JSValueConst self, int field)
{
    FixedZoned *z = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED);
    if (!z)
        return JS_EXCEPTION;
    if (field == Z_EPOCH_MS || field == Z_EPOCH_NS)
        return instant_epoch_value(ctx, &z->instant, field == Z_EPOCH_NS);
    if (field == Z_OFFSET_NS)
        return JS_NewInt64(ctx, (int64_t)z->offset_minutes * 60 * INSTANT_NS_PER_SECOND);
    if (field == Z_ZONE || field == Z_OFFSET) {
        char text[8];
        fixed_zone_text(z->offset_minutes, field == Z_ZONE && z->utc, text);
        return JS_NewString(ctx, text);
    }
    ISOPlain local = zoned_local(z);
    if (field == Z_HOURS_IN_DAY) {
        local.time = 0;
        JSTemporalInstant start = zoned_from_local(&local, z->offset_minutes);
        JSTemporalInstant end = {start.seconds + 86400, 0};
        if (!instant_in_range(start) || !instant_in_range(end))
            return JS_ThrowRangeError(ctx, "day boundary outside instant range");
        return js_int32(24);
    }
    return iso_get(ctx, &local, field);
}

static JSValue js_zoned_convert(JSContext *ctx, JSValueConst self, int argc,
                                 JSValueConst *argv, int dest)
{
    FixedZoned *z = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED);
    if (!z)
        return JS_EXCEPTION;
    if (dest == Z_INSTANT)
        return instant_new(ctx, JS_UNDEFINED, z->instant);
    ISOPlain local = zoned_local(z);
    if (dest == Z_START_OF_DAY) {
        FixedZoned copy = *z;
        local.time = 0;
        copy.instant = zoned_from_local(&local, copy.offset_minutes);
        return zoned_new(ctx, JS_UNDEFINED, &copy);
    }
    if (dest == Z_DATE)
        local.time = 0;
    return plain_new(ctx, JS_UNDEFINED, dest == Z_DATE ? P_DATE : dest == Z_TIME ? P_TIME : P_DATETIME, &local);
}

static JSValue js_zoned_with(JSContext *ctx, JSValueConst self, int argc,
                              JSValueConst *argv, int operation)
{
    FixedZoned *data = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED);
    if (!data)
        return JS_EXCEPTION;
    FixedZoned z = *data;
    if (operation == 1) {
        if (fixed_zone_read(ctx, argv[0], true, &z.offset_minutes, &z.utc))
            return JS_EXCEPTION;
    } else if (operation == 2) {
        if (JS_IsUndefined(argv[0]))
            return JS_ThrowTypeError(ctx, "calendar is required");
        if (iso_calendar(ctx, argv[0]))
            return JS_EXCEPTION;
    } else {
        ISOPlain local = zoned_local(data), clock;
        if (operation == 3) {
            if (!argc || JS_IsUndefined(argv[0])) {
                local.time = 0;
            } else {
                if (plain_read(ctx, argv[0], P_TIME, JS_UNDEFINED, &clock))
                    return JS_EXCEPTION;
                local.time = clock.time;
            }
        } else {
            JSValueConst opts = argc > 1 ? argv[1] : JS_UNDEFINED;
            if (!JS_IsObject(argv[0]) || plain_opaque(argv[0], NULL) ||
                JS_GetClassID(argv[0]) == JS_CLASS_TEMPORAL_ZONED)
                return JS_ThrowTypeError(ctx, "expected partial zoned date-time fields");
            if (!JS_IsUndefined(opts) && !JS_IsObject(opts))
                return JS_ThrowTypeError(ctx, "expected zoned date-time options");
            int policy = 3;
            if (JS_IsObject(opts)) {
                if (zoned_disambiguation(ctx, opts) == -2)
                    return JS_EXCEPTION;
                int offset_option = zoned_offset_option(ctx, opts);
                if (offset_option == -2)
                    return JS_EXCEPTION;
                if (offset_option != -1)
                    policy = offset_option;
            }
            JSValue offset = JS_GetPropertyStr(ctx, argv[0], "offset");
            if (JS_IsException(offset))
                return JS_EXCEPTION;
            bool has_offset = !JS_IsUndefined(offset);
            int64_t stated_offset = 0;
            if (has_offset && zoned_read_offset(ctx, offset, &stated_offset))
                return JS_EXCEPTION;
            if (plain_fields(ctx, argv[0], P_DATETIME, &local, true, has_offset, opts) ||
                zoned_apply_offset(ctx, &z, &local, false, has_offset, stated_offset, policy))
                return JS_EXCEPTION;
            return zoned_new(ctx, JS_UNDEFINED, &z);
        }
        z.instant = zoned_from_local(&local, z.offset_minutes);
    }
    return zoned_new(ctx, JS_UNDEFINED, &z);
}

static JSValue js_zoned_add(JSContext *ctx, JSValueConst self, int argc,
                             JSValueConst *argv, int subtract)
{
    FixedZoned *data = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED);
    JSTemporalDuration d;
    if (!data || duration_read(ctx, argv[0], &d))
        return JS_EXCEPTION;
    int reject = iso_overflow(ctx, argc > 1 ? argv[1] : JS_UNDEFINED);
    if (reject < 0)
        return JS_EXCEPTION;
    if (subtract)
        for (int i = 0; i < DUR_FIELDS; i++)
            d.field[i] = -d.field[i];
    FixedZoned z = *data;
    if (duration_largest(&d) >= DUR_HOUR) {
        JSTemporalInstant span = duration_fixed(&d);
        z.instant = instant_normalize(z.instant.seconds + span.seconds, z.instant.nanos + span.nanos);
    } else {
        ISOPlain local = zoned_local(data);
        if (iso_add_duration(ctx, &local, &d, P_DATETIME, reject))
            return JS_EXCEPTION;
        z.instant = zoned_from_local(&local, z.offset_minutes);
    }
    return zoned_new(ctx, JS_UNDEFINED, &z);
}

static JSValue js_zoned_difference(JSContext *ctx, JSValueConst self, int argc,
                                    JSValueConst *argv, int since)
{
    FixedZoned *data = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED), other;
    if (!data || zoned_read(ctx, argv[0], JS_UNDEFINED, &other))
        return JS_EXCEPTION;
    const FixedZoned *a = since ? &other : data, *b = since ? data : &other;
    int largest = -1, smallest = DUR_NANO, increment = 1, mode = TEMP_TRUNC;
    if (argc > 1 && !JS_IsUndefined(argv[1])) {
        JSValueConst opts = argv[1];
        if (!JS_IsObject(opts))
            return JS_ThrowTypeError(ctx, "expected zoned difference options");
        largest = temporal_unit(ctx, opts, "largestUnit", false);
        if (largest == -2)
            return JS_EXCEPTION;
        increment = temporal_increment(ctx, opts);
        if (increment < 0)
            return JS_EXCEPTION;
        int m = instant_option(ctx, opts, "roundingMode", temporal_modes, countof(temporal_modes), false);
        if (m == -2)
            return JS_EXCEPTION;
        if (m >= 0)
            mode = m;
        int s = temporal_unit(ctx, opts, "smallestUnit", false);
        if (s == -2)
            return JS_EXCEPTION;
        if (s >= 0)
            smallest = s;
    }
    if (largest < 0 || largest == DUR_FIELDS)
        largest = min_int(DUR_HOUR, smallest);
    if (largest > smallest || smallest > DUR_NANO)
        return JS_ThrowRangeError(ctx, "invalid zoned difference units");
    if (smallest >= DUR_HOUR) {
        int radix = smallest == DUR_HOUR ? 24 : smallest <= DUR_SECOND ? 60 : 1000;
        if (increment >= radix || radix % increment)
            return JS_ThrowRangeError(ctx, "invalid difference increment");
    } else if (increment != 1 && largest != smallest) {
        return JS_ThrowRangeError(ctx, "calendar increments require matching units");
    }
    if (largest < DUR_HOUR) {
        if (a->offset_minutes != b->offset_minutes || a->utc != b->utc)
            return JS_ThrowRangeError(ctx, "calendar differences require the same time zone");
        ISOPlain x = zoned_local(data), y = zoned_local(&other);
        JSValue out = iso_difference(ctx, &x, &y, largest, smallest, increment,
                                     since ? temporal_negate_mode(mode) : mode);
        if (since && !JS_IsException(out)) {
            JSTemporalDuration *d = JS_GetOpaque(out, JS_CLASS_TEMPORAL_DURATION);
            for (int i = 0; i < DUR_FIELDS; i++)
                if (d->field[i])
                    d->field[i] = -d->field[i];
        }
        return out;
    }
    JSTemporalInstant span = instant_normalize(b->instant.seconds - a->instant.seconds,
                                                b->instant.nanos - a->instant.nanos);
    return temporal_duration_result(ctx, temporal_round(span, duration_unit_ns[smallest] * increment, mode),
                                    largest);
}

static JSValue js_zoned_round(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    FixedZoned *data = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED);
    if (!data)
        return JS_EXCEPTION;
    FixedZoned z = *data;
    ISOPlain local = zoned_local(data), rounded;
    if (iso_round_record(ctx, &local, P_DATETIME, argv[0], &z.offset_minutes, &rounded))
        return JS_EXCEPTION;
    z.instant = zoned_from_local(&rounded, z.offset_minutes);
    return zoned_new(ctx, JS_UNDEFINED, &z);
}

static JSValue js_zoned_transition(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    if (!JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED))
        return JS_EXCEPTION;
    static const char *const values[] = {"next", "previous"};
    int direction;
    if (JS_IsString(argv[0])) {
        JSValue obj = JS_NewObjectProto(ctx, JS_NULL);
        if (JS_IsException(obj))
            return obj;
        if (JS_DefinePropertyValueStr(ctx, obj, "direction", JS_DupValue(ctx, argv[0]), JS_PROP_C_W_E) < 0) {
            JS_FreeValue(ctx, obj);
            return JS_EXCEPTION;
        }
        direction = instant_option(ctx, obj, "direction", values, countof(values), false);
        JS_FreeValue(ctx, obj);
    } else {
        if (!JS_IsObject(argv[0]))
            return JS_ThrowTypeError(ctx, "expected a transition direction");
        direction = instant_option(ctx, argv[0], "direction", values, countof(values), false);
    }
    if (direction == -2)
        return JS_EXCEPTION;
    if (direction < 0)
        return JS_ThrowRangeError(ctx, "transition direction is required");
    return JS_NULL;
}

static JSValue js_zoned_string(JSContext *ctx, JSValueConst self, int argc,
                                JSValueConst *argv, int basic)
{
    FixedZoned *data = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED);
    if (!data)
        return JS_EXCEPTION;
    char offset[8], zone[8];
    fixed_zone_text(data->offset_minutes, false, offset);
    fixed_zone_text(data->offset_minutes, data->utc, zone);
    ISOZoneText suffix = {offset, zone};
    return iso_format(ctx, zoned_local(data), P_DATETIME, !basic && argc ? argv[0] : JS_UNDEFINED, &suffix);
}

#define ZGET(name, field) JS_CGETSET_MAGIC_DEF(name, js_zoned_get, NULL, field)
#define ZCONVERT(name, field) JS_CFUNC_MAGIC_DEF(name, 0, js_zoned_convert, field)
static const JSCFunctionListEntry zoned_static[] = {
    JS_CFUNC_DEF("from", 1, js_zoned_from),
    JS_CFUNC_DEF("compare", 2, js_zoned_compare),
};
static const JSCFunctionListEntry zoned_proto[] = {
    ZGET("epochMilliseconds", Z_EPOCH_MS), ZGET("epochNanoseconds", Z_EPOCH_NS),
    ZGET("calendarId", F_CALENDAR), ZGET("timeZoneId", Z_ZONE),
    ZGET("offset", Z_OFFSET), ZGET("offsetNanoseconds", Z_OFFSET_NS), ZGET("hoursInDay", Z_HOURS_IN_DAY),
    ZGET("year", F_YEAR), ZGET("month", F_MONTH), ZGET("monthCode", F_MONTHCODE), ZGET("day", F_DAY),
    ZGET("hour", F_HOUR), ZGET("minute", F_MINUTE), ZGET("second", F_SECOND),
    ZGET("millisecond", F_MILLI), ZGET("microsecond", F_MICRO), ZGET("nanosecond", F_NANO),
    ZGET("dayOfWeek", F_DOW), ZGET("dayOfYear", F_DOY), ZGET("weekOfYear", F_WEEK),
    ZGET("yearOfWeek", F_WEEK_YEAR), ZGET("daysInMonth", F_DIM), ZGET("daysInYear", F_DIY),
    ZGET("daysInWeek", F_DIW), ZGET("monthsInYear", F_MIY), ZGET("inLeapYear", F_LEAP),
    ZGET("era", F_ERA), ZGET("eraYear", F_ERA_YEAR),
    ZCONVERT("toInstant", Z_INSTANT), ZCONVERT("toPlainDate", Z_DATE), ZCONVERT("toPlainTime", Z_TIME),
    ZCONVERT("toPlainDateTime", Z_DATETIME), ZCONVERT("startOfDay", Z_START_OF_DAY),
    JS_CFUNC_DEF("equals", 1, js_zoned_equals),
    JS_CFUNC_MAGIC_DEF("with", 1, js_zoned_with, 0),
    JS_CFUNC_MAGIC_DEF("withTimeZone", 1, js_zoned_with, 1),
    JS_CFUNC_MAGIC_DEF("withCalendar", 1, js_zoned_with, 2),
    JS_CFUNC_MAGIC_DEF("withPlainTime", 0, js_zoned_with, 3),
    JS_CFUNC_MAGIC_DEF("add", 1, js_zoned_add, 0),
    JS_CFUNC_MAGIC_DEF("subtract", 1, js_zoned_add, 1),
    JS_CFUNC_MAGIC_DEF("until", 1, js_zoned_difference, 0),
    JS_CFUNC_MAGIC_DEF("since", 1, js_zoned_difference, 1),
    JS_CFUNC_DEF("round", 1, js_zoned_round),
    JS_CFUNC_DEF("getTimeZoneTransition", 1, js_zoned_transition),
    JS_CFUNC_MAGIC_DEF("toString", 0, js_zoned_string, 0),
    JS_CFUNC_MAGIC_DEF("toJSON", 0, js_zoned_string, 1),
    JS_CFUNC_DEF("valueOf", 0, js_instant_value_of),
    JS_PROP_STRING_DEF("[Symbol.toStringTag]", "Temporal.ZonedDateTime", JS_PROP_CONFIGURABLE),
};
#undef ZGET
#undef ZCONVERT

static int js_add_temporal_zoned(JSContext *ctx, JSValueConst ns)
{
    static const JSClassShortDef def = { JS_ATOM_Object, js_zoned_finalizer, NULL };
    if (!JS_IsRegisteredClass(ctx->rt, JS_CLASS_TEMPORAL_ZONED) &&
        init_class_range(ctx->rt, &def, JS_CLASS_TEMPORAL_ZONED, 1))
        return -1;
    JSValue ctor = JS_NewCConstructor(ctx, JS_CLASS_TEMPORAL_ZONED, "ZonedDateTime",
                                     js_zoned_constructor, 2, JS_CFUNC_constructor, 0,
                                     JS_UNDEFINED, zoned_static, countof(zoned_static),
                                     zoned_proto, countof(zoned_proto), JS_NEW_CTOR_NO_GLOBAL);
    if (JS_IsException(ctor))
        return -1;
    return JS_DefinePropertyValueStr(ctx, ns, "ZonedDateTime", ctor, JS_PROP_WRITABLE | JS_PROP_CONFIGURABLE);
}

static JSValue js_temporal_now(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv, int dest)
{
    if (dest == Z_ZONE)
        return JS_NewString(ctx, "UTC");
    FixedZoned z = { .utc = true };
    if (dest != Z_INSTANT && argc && !JS_IsUndefined(argv[0]) &&
        fixed_zone_read(ctx, argv[0], true, &z.offset_minutes, &z.utc))
        return JS_EXCEPTION;
    int64_t micros = js__gettimeofday_us();
    z.instant = instant_normalize(micros / 1000000, (micros % 1000000) * 1000);
    if (dest == Z_INSTANT)
        return instant_new(ctx, JS_UNDEFINED, z.instant);
    if (dest == Z_EPOCH_NS)
        return zoned_new(ctx, JS_UNDEFINED, &z);
    ISOPlain local = zoned_local(&z);
    if (dest == P_DATE)
        local.time = 0;
    return plain_new(ctx, JS_UNDEFINED, dest, &local);
}

static int js_add_temporal_now(JSContext *ctx, JSValueConst ns)
{
    static const JSCFunctionListEntry methods[] = {
        JS_CFUNC_MAGIC_DEF("timeZoneId", 0, js_temporal_now, Z_ZONE),
        JS_CFUNC_MAGIC_DEF("instant", 0, js_temporal_now, Z_INSTANT),
        JS_CFUNC_MAGIC_DEF("zonedDateTimeISO", 0, js_temporal_now, Z_EPOCH_NS),
        JS_CFUNC_MAGIC_DEF("plainDateTimeISO", 0, js_temporal_now, P_DATETIME),
        JS_CFUNC_MAGIC_DEF("plainDateISO", 0, js_temporal_now, P_DATE),
        JS_CFUNC_MAGIC_DEF("plainTimeISO", 0, js_temporal_now, P_TIME),
        JS_PROP_STRING_DEF("[Symbol.toStringTag]", "Temporal.Now", JS_PROP_CONFIGURABLE),
    };
    JSValue obj = JS_NewObject(ctx);
    if (JS_IsException(obj))
        return -1;
    if (JS_SetPropertyFunctionList(ctx, obj, methods, countof(methods)) < 0) {
        JS_FreeValue(ctx, obj);
        return -1;
    }
    return JS_DefinePropertyValueStr(ctx, ns, "Now", obj, JS_PROP_WRITABLE | JS_PROP_CONFIGURABLE);
}
