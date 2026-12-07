/* Keep UTC, named zones and fixed offsets distinct. Named zone handles
   refer to immutable process-wide entries in the macOS catalog. */
#ifdef JAXCORE_JS_TEMPORAL_NAMED_ZONES
typedef struct JXTemporalMacZone JXTemporalMacZone;
extern JXTemporalMacZone *jx_temporal_mac_zone(const char *id, size_t length);
extern JXTemporalMacZone *jx_temporal_mac_default_zone(void);
extern const char *jx_temporal_mac_zone_id(const JXTemporalMacZone *zone);
extern bool jx_temporal_mac_same_zone(const JXTemporalMacZone *a, const JXTemporalMacZone *b);
extern bool jx_temporal_mac_is_utc(const JXTemporalMacZone *zone);
extern int jx_temporal_mac_offset(const JXTemporalMacZone *zone, int64_t second);
extern bool jx_temporal_mac_transition(const JXTemporalMacZone *zone, int64_t second,
                                       int32_t nanos, bool previous, int64_t *result);
#endif
enum { Z_EPOCH_MS = 32, Z_EPOCH_NS, Z_ZONE, Z_OFFSET, Z_OFFSET_NS, Z_HOURS_IN_DAY,
       Z_INSTANT, Z_DATE, Z_TIME, Z_DATETIME, Z_START_OF_DAY };

typedef struct {
    const char *offset;
    size_t offset_length;
    const char *zone;
    size_t zone_length;
    bool has_time, zulu;
    const char *annotations;
} ZonedSuffix;

static bool temporal_zone_parse_id(const char *s, size_t len, TemporalZone *zone)
{
    *zone = (TemporalZone){0};
    if (len == 3 && (s[0] | 32) == 'u' && (s[1] | 32) == 't' && (s[2] | 32) == 'c') {
        zone->utc = true;
        return true;
    }
    if (!len)
        return false;
    if (*s != '+' && *s != '-') {
#ifdef JAXCORE_JS_TEMPORAL_NAMED_ZONES
        zone->named = jx_temporal_mac_zone(s, len);
        if (zone->named)
            return true;
#endif
        return false;
    }
    if (len != 3 && len != 5 && len != 6)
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
    zone->seconds = (*s == '-' ? -1 : 1) * (hours * 3600 + mins * 60);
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
    p->has_time = *date == 'T' || *date == 't' || *date == ' ';
    if (p->has_time) {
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

static int temporal_zone_read(JSContext *ctx, JSValueConst value, bool allow_iso, TemporalZone *zone)
{
    const TemporalZoned *zoned = JS_GetOpaque(value, JS_CLASS_TEMPORAL_ZONED);
    if (allow_iso && zoned) {
        *zone = zoned->zone;
        return 0;
    }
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
        valid = temporal_zone_parse_id(s, len, zone);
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
                    valid = temporal_zone_parse_id(parts.zone, parts.zone_length, zone);
                else if (parts.offset)
                    valid = temporal_zone_parse_id(parts.offset, parts.offset_length, zone);
                else {
                    *zone = (TemporalZone){.utc = true};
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

static void temporal_offset_text(int seconds, bool round_minute, char out[12])
{
    unsigned n = abs(seconds);
    if (round_minute)
        n = (n + 30) / 60 * 60;
    char sign = seconds < 0 ? '-' : '+';
    if (n % 60)
        snprintf(out, 12, "%c%02u:%02u:%02u", sign, n / 3600, n % 3600 / 60, n % 60);
    else
        snprintf(out, 12, "%c%02u:%02u", sign, n / 3600, n % 3600 / 60);
}

static const char *temporal_zone_id(const TemporalZone *zone, char buffer[12])
{
#ifdef JAXCORE_JS_TEMPORAL_NAMED_ZONES
    if (zone->named)
        return jx_temporal_mac_zone_id(zone->named);
#endif
    if (zone->utc)
        return "UTC";
    temporal_offset_text(zone->seconds, false, buffer);
    return buffer;
}

static bool temporal_zone_equals(const TemporalZone *a, const TemporalZone *b)
{
#ifdef JAXCORE_JS_TEMPORAL_NAMED_ZONES
    if (a->named && b->named)
        return jx_temporal_mac_same_zone(a->named, b->named);
    if (a->named)
        return b->utc && jx_temporal_mac_is_utc(a->named);
    if (b->named)
        return a->utc && jx_temporal_mac_is_utc(b->named);
#endif
    return a->seconds == b->seconds && a->utc == b->utc;
}

static int temporal_zone_offset(const TemporalZone *zone, int64_t second)
{
#ifdef JAXCORE_JS_TEMPORAL_NAMED_ZONES
    if (zone->named)
        return jx_temporal_mac_offset(zone->named, second);
#endif
    return zone->seconds;
}

static ISOPlain zoned_local(const TemporalZoned *z)
{
    int64_t seconds = z->instant.seconds + temporal_zone_offset(&z->zone, z->instant.seconds);
    int64_t day = floor_div_int64(seconds, 86400);
    ISOPlain local = iso_from_day(day, (seconds - day * 86400) * INSTANT_NS_PER_SECOND + z->instant.nanos);
    local.calendar = z->calendar;
    return local;
}

static JSTemporalInstant zoned_from_wall(const ISOPlain *p, int offset_seconds)
{
    return instant_normalize(iso_day(p) * 86400 - offset_seconds, p->time);
}

static bool temporal_zone_transition(const TemporalZone *zone, JSTemporalInstant at,
                                      bool previous, int64_t *out)
{
#ifdef JAXCORE_JS_TEMPORAL_NAMED_ZONES
    return zone->named && jx_temporal_mac_transition(zone->named, at.seconds, at.nanos, previous, out);
#else
    return false;
#endif
}

static int zoned_resolve_local(JSContext *ctx, const TemporalZone *zone, const ISOPlain *p,
                               int disambiguation, JSTemporalInstant *out)
{
    JSTemporalInstant wall = zoned_from_wall(p, 0);
    int before = temporal_zone_offset(zone, wall.seconds - 86400);
    int after = temporal_zone_offset(zone, wall.seconds + 86400);
    JSTemporalInstant a = {wall.seconds - before, wall.nanos};
    if (before == after) {
        *out = a;
        return 0;
    }
    JSTemporalInstant b = {wall.seconds - after, wall.nanos};
    bool a_matches = temporal_zone_offset(zone, a.seconds) == before;
    bool b_matches = temporal_zone_offset(zone, b.seconds) == after;
    if (a_matches != b_matches) {
        *out = a_matches ? a : b;
        return 0;
    }
    if (disambiguation == 3) {
        JS_ThrowRangeError(ctx, "local time is ambiguous or does not exist");
        return -1;
    }
    bool want_later = disambiguation == 2 || (disambiguation <= 0 && !a_matches);
    *out = (a.seconds > b.seconds) == want_later ? a : b;
    return 0;
}

static int zoned_start(JSContext *ctx, const TemporalZone *zone, ISOPlain local,
                        JSTemporalInstant *out)
{
    local.time = 0;
    if (zoned_resolve_local(ctx, zone, &local, 0, out))
        return -1;
    /* A midnight gap may begin the previous day. The transition, rather
       than midnight plus the full offset change, is then the day's start. */
    int64_t transition;
    int64_t wall = iso_day(&local) * 86400;
    JSTemporalInstant probe = {out->seconds, out->nanos + 1};
    if (temporal_zone_transition(zone, probe, true, &transition)) {
        int before = temporal_zone_offset(zone, transition - 1);
        int after = temporal_zone_offset(zone, transition);
        if (transition + before <= wall && transition + after > wall)
            *out = (JSTemporalInstant){transition, 0};
    }
    if (!instant_in_range(*out)) {
        JS_ThrowRangeError(ctx, "day boundary outside instant range");
        return -1;
    }
    return 0;
}

static bool zoned_get_instant(JSValueConst value, JSTemporalInstant *out)
{
    TemporalZoned *z = JS_GetOpaque(value, JS_CLASS_TEMPORAL_ZONED);
    if (!z)
        return false;
    *out = z->instant;
    return true;
}

static bool zoned_get_local(JSValueConst value, ISOPlain *local)
{
    TemporalZoned *z = JS_GetOpaque(value, JS_CLASS_TEMPORAL_ZONED);
    if (!z)
        return false;
    *local = zoned_local(z);
    return true;
}

static void js_zoned_finalizer(JSRuntime *rt, JSValueConst value)
{
    js_free_rt(rt, JS_GetOpaque(value, JS_CLASS_TEMPORAL_ZONED));
}

static JSValue zoned_new(JSContext *ctx, JSValueConst target, const TemporalZoned *z)
{
    if (!instant_in_range(z->instant))
        return JS_ThrowRangeError(ctx, "zoned instant outside supported range");
    JSValue obj = js_create_from_ctor(ctx, target, JS_CLASS_TEMPORAL_ZONED);
    if (JS_IsException(obj))
        return obj;
    TemporalZoned *data = js_malloc(ctx, sizeof(*data));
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

static int zoned_read_options(JSContext *ctx, JSValueConst opts, ZonedFields *fields)
{
    if (JS_IsUndefined(opts))
        return 0;
    if (!JS_IsObject(opts)) {
        JS_ThrowTypeError(ctx, "expected zoned date-time options");
        return -1;
    }
    int disambiguation = zoned_disambiguation(ctx, opts);
    if (disambiguation == -2)
        return -1;
    fields->disambiguation = disambiguation < 0 ? 0 : disambiguation;
    int policy = zoned_offset_option(ctx, opts);
    if (policy == -2)
        return -1;
    if (policy >= 0)
        fields->policy = policy;
    return iso_overflow(ctx, opts);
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

static int zoned_apply_offset(JSContext *ctx, TemporalZoned *z, const ISOPlain *local,
                               bool zulu, bool has_offset, int64_t offset, int policy,
                               int disambiguation, bool match_minute)
{
    if (!plain_valid(local, P_DATETIME)) {
        JS_ThrowRangeError(ctx, "invalid zoned ISO fields");
        return -1;
    }
    JSTemporalInstant wall = zoned_from_wall(local, 0);
    if (!zulu && has_offset && (policy <= 0 || policy == 3) && wall.seconds < -INSTANT_LIMIT_SECONDS) {
        JS_ThrowRangeError(ctx, "local wall clock outside offset matching range");
        return -1;
    }
    bool resolved = false;
    if (zulu || (has_offset && policy == 1)) {
        z->instant = instant_normalize(wall.seconds, wall.nanos - offset);
        resolved = true;
    } else if (has_offset && policy != 2) {
        int candidates[] = {
            temporal_zone_offset(&z->zone, wall.seconds - 86400),
            temporal_zone_offset(&z->zone, wall.seconds + 86400)
        };
        for (int i = 0; i < countof(candidates); i++) {
            int seconds = candidates[i];
            JSTemporalInstant at = {wall.seconds - seconds, wall.nanos};
            int rounded = (abs(seconds) + 30) / 60 * (seconds < 0 ? -60 : 60);
            if (temporal_zone_offset(&z->zone, at.seconds) == seconds &&
                (offset == (int64_t)seconds * INSTANT_NS_PER_SECOND ||
                 (match_minute && offset == (int64_t)rounded * INSTANT_NS_PER_SECOND))) {
                z->instant = at;
                resolved = true;
                break;
            }
        }
        if (!resolved && policy <= 0) {
            JS_ThrowRangeError(ctx, "offset does not match the time zone");
            return -1;
        }
    }
    if (!resolved && zoned_resolve_local(ctx, &z->zone, local, disambiguation, &z->instant))
        return -1;
    if (!instant_in_range(z->instant)) {
        JS_ThrowRangeError(ctx, "zoned instant outside supported range");
        return -1;
    }
    return 0;
}

static int zoned_read(JSContext *ctx, JSValueConst value, JSValueConst opts, TemporalZoned *z)
{
    TemporalZoned *other = JS_GetOpaque(value, JS_CLASS_TEMPORAL_ZONED);
    ISOPlain local;
    bool start_of_day = false, zulu = false, match_minute = false;
    ZonedFields fields = {.policy = -1};
    if (other) {
        *z = *other;
        return zoned_read_options(ctx, opts, &fields) < 0 ? -1 : 0;
    }
    if (JS_IsObject(value)) {
        local = (ISOPlain){1972, 1, 1, 0};
        if (plain_fields(ctx, value, P_DATETIME, &local, false, &fields, opts))
            return -1;
        z->zone = fields.zone;
    } else if (JS_IsString(value)) {
        size_t len;
        const char *text = JS_ToCStringLen(ctx, &len, value);
        if (!text)
            return -1;
        ZonedSuffix parts;
        bool valid = strlen(text) == len && zoned_suffix(text, &parts) && parts.zone &&
                     temporal_zone_parse_id(parts.zone, parts.zone_length, &z->zone) &&
                     iso_annotations(parts.annotations, false, &z->calendar);
        if (valid) {
            start_of_day = !parts.has_time;
            zulu = parts.zulu;
            fields.has_offset = parts.offset != NULL;
            match_minute = fields.has_offset && parts.offset_length <= 6 &&
                           (parts.offset_length != 6 || parts.offset[3] == ':');
            if (fields.has_offset && zoned_parse_offset(ctx, parts.offset, parts.offset_length, &fields.offset)) {
                JS_FreeCString(ctx, text);
                return -1;
            }
            if (zulu) {
                JSTemporalInstant x;
                valid = instant_parse(text, &x);
                if (valid) {
                    int64_t day = floor_div_int64(x.seconds, 86400);
                    local = iso_from_day(day, (x.seconds - day * 86400) * INSTANT_NS_PER_SECOND + x.nanos);
                    local.calendar = z->calendar;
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
        if (zoned_read_options(ctx, opts, &fields) < 0)
            return -1;
    } else {
        JS_ThrowTypeError(ctx, "expected a zoned date-time string or object");
        return -1;
    }
    z->calendar = local.calendar;
    if (start_of_day)
        return zoned_start(ctx, &z->zone, local, &z->instant);
    return zoned_apply_offset(ctx, z, &local, zulu, fields.has_offset, fields.offset,
                              fields.policy, fields.disambiguation, match_minute);
}

static int zoned_relative_read(JSContext *ctx, JSValueConst value, TemporalRelative *ref)
{
    if (JS_IsObject(value) && !JS_GetOpaque(value, JS_CLASS_TEMPORAL_ZONED)) {
        ISOPlain local = {1972, 1, 1, 0};
        ZonedFields fields = {.policy = -1, .zone_optional = true};
        if (plain_fields(ctx, value, P_DATETIME, &local, false, &fields, JS_UNDEFINED))
            return -1;
        if (!fields.has_zone) {
            local.time = 0;
            if (!plain_valid(&local, P_DATE)) {
                JS_ThrowRangeError(ctx, "invalid relative ISO date");
                return -1;
            }
            ref->local = local;
            ref->has_zone = false;
            return 1;
        }
        ref->zoned = (TemporalZoned){.zone = fields.zone, .calendar = local.calendar};
        if (zoned_apply_offset(ctx, &ref->zoned, &local, false, fields.has_offset,
                               fields.offset, fields.policy, fields.disambiguation, false))
            return -1;
    } else if (zoned_read(ctx, value, JS_UNDEFINED, &ref->zoned)) {
        return -1;
    }
    ref->local = zoned_local(&ref->zoned);
    ref->has_zone = true;
    return 1;
}

static JSValue js_zoned_constructor(JSContext *ctx, JSValueConst target, int argc, JSValueConst *argv)
{
    TemporalZoned z;
    if (instant_read_ns(ctx, argv[0], &z.instant) ||
        temporal_zone_read(ctx, argv[1], false, &z.zone))
        return JS_EXCEPTION;
    z.calendar = CAL_ISO;
    if (argc > 2 && temporal_calendar_read(ctx, argv[2], true, &z.calendar))
        return JS_EXCEPTION;
    return zoned_new(ctx, target, &z);
}

static JSValue js_zoned_from(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    TemporalZoned z;
    if (zoned_read(ctx, argv[0], argc > 1 ? argv[1] : JS_UNDEFINED, &z))
        return JS_EXCEPTION;
    return zoned_new(ctx, JS_UNDEFINED, &z);
}

static JSValue js_zoned_compare(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    TemporalZoned a, b;
    if (zoned_read(ctx, argv[0], JS_UNDEFINED, &a) || zoned_read(ctx, argv[1], JS_UNDEFINED, &b))
        return JS_EXCEPTION;
    return js_int32(instant_compare(a.instant, b.instant));
}

static JSValue js_zoned_equals(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    TemporalZoned *a = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED), b;
    if (!a || zoned_read(ctx, argv[0], JS_UNDEFINED, &b))
        return JS_EXCEPTION;
    return js_bool(!instant_compare(a->instant, b.instant) &&
                   temporal_zone_equals(&a->zone, &b.zone) && a->calendar == b.calendar);
}

static JSValue js_instant_to_zoned(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    JSTemporalInstant *instant = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_INSTANT);
    if (!instant)
        return JS_EXCEPTION;
    TemporalZoned z = { .instant = *instant };
    if (temporal_zone_read(ctx, argv[0], true, &z.zone))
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
    TemporalZoned z;
    JSValue zone;
    bool start_of_day = type == P_DATE;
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
            start_of_day = false;
        }
    } else {
        zone = JS_DupValue(ctx, argv[0]);
    }
    int result = temporal_zone_read(ctx, zone, true, &z.zone);
    JS_FreeValue(ctx, zone);
    if (result < 0)
        return JS_EXCEPTION;
    z.calendar = local.calendar;
    int disambiguation = 0;
    if (type == P_DATETIME && argc > 1 && !JS_IsUndefined(argv[1])) {
        if (!JS_IsObject(argv[1]))
            return JS_ThrowTypeError(ctx, "expected zoned conversion options");
        disambiguation = zoned_disambiguation(ctx, argv[1]);
        if (disambiguation == -2)
            return JS_EXCEPTION;
    }
    if (start_of_day) {
        if (zoned_start(ctx, &z.zone, local, &z.instant))
            return JS_EXCEPTION;
    } else if (zoned_apply_offset(ctx, &z, &local, false, false, 0, -1, disambiguation, false)) {
        return JS_EXCEPTION;
    }
    return zoned_new(ctx, JS_UNDEFINED, &z);
}

static JSValue js_zoned_get(JSContext *ctx, JSValueConst self, int field)
{
    TemporalZoned *z = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED);
    if (!z)
        return JS_EXCEPTION;
    if (field == Z_EPOCH_MS || field == Z_EPOCH_NS)
        return instant_epoch_value(ctx, &z->instant, field == Z_EPOCH_NS);
    if (field == Z_OFFSET_NS)
        return JS_NewInt64(ctx, (int64_t)temporal_zone_offset(&z->zone, z->instant.seconds) * INSTANT_NS_PER_SECOND);
    if (field == Z_ZONE) {
        char text[12];
        return JS_NewString(ctx, temporal_zone_id(&z->zone, text));
    }
    if (field == Z_OFFSET) {
        char text[12];
        temporal_offset_text(temporal_zone_offset(&z->zone, z->instant.seconds), false, text);
        return JS_NewString(ctx, text);
    }
    ISOPlain local = zoned_local(z);
    if (field == Z_HOURS_IN_DAY) {
        JSTemporalInstant start, end;
        ISOPlain tomorrow = iso_from_day(iso_day(&local) + 1, 0);
        if (zoned_start(ctx, &z->zone, local, &start) || zoned_start(ctx, &z->zone, tomorrow, &end))
            return JS_EXCEPTION;
        return js_float64((end.seconds - start.seconds) / 3600.0);
    }
    return iso_get(ctx, &local, field);
}

static JSValue js_zoned_convert(JSContext *ctx, JSValueConst self, int argc,
                                 JSValueConst *argv, int dest)
{
    TemporalZoned *z = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED);
    if (!z)
        return JS_EXCEPTION;
    if (dest == Z_INSTANT)
        return instant_new(ctx, JS_UNDEFINED, z->instant);
    ISOPlain local = zoned_local(z);
    if (dest == Z_START_OF_DAY) {
        TemporalZoned copy = *z;
        if (zoned_start(ctx, &copy.zone, local, &copy.instant))
            return JS_EXCEPTION;
        return zoned_new(ctx, JS_UNDEFINED, &copy);
    }
    if (dest == Z_DATE)
        local.time = 0;
    return plain_new(ctx, JS_UNDEFINED, dest == Z_DATE ? P_DATE : dest == Z_TIME ? P_TIME : P_DATETIME, &local);
}

static JSValue js_zoned_with(JSContext *ctx, JSValueConst self, int argc,
                              JSValueConst *argv, int operation)
{
    TemporalZoned *data = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED);
    if (!data)
        return JS_EXCEPTION;
    TemporalZoned z = *data;
    if (operation == 1) {
        if (temporal_zone_read(ctx, argv[0], true, &z.zone))
            return JS_EXCEPTION;
    } else if (operation == 2) {
        if (JS_IsUndefined(argv[0]))
            return JS_ThrowTypeError(ctx, "calendar is required");
        if (temporal_calendar_read(ctx, argv[0], false, &z.calendar))
            return JS_EXCEPTION;
    } else {
        ISOPlain local = zoned_local(data), clock;
        if (operation == 3) {
            if (!argc || JS_IsUndefined(argv[0])) {
                if (zoned_start(ctx, &z.zone, local, &z.instant))
                    return JS_EXCEPTION;
                return zoned_new(ctx, JS_UNDEFINED, &z);
            }
            if (plain_read(ctx, argv[0], P_TIME, JS_UNDEFINED, &clock))
                return JS_EXCEPTION;
            local.time = clock.time;
        } else {
            JSValueConst opts = argc > 1 ? argv[1] : JS_UNDEFINED;
            if (!plain_is_partial_object(argv[0]))
                return JS_ThrowTypeError(ctx, "expected partial zoned date-time fields");
            ZonedFields fields = {
                .policy = 3,
                .offset = (int64_t)temporal_zone_offset(&z.zone, z.instant.seconds) * INSTANT_NS_PER_SECOND,
            };
            if (plain_fields(ctx, argv[0], P_DATETIME, &local, true, &fields, opts) ||
                zoned_apply_offset(ctx, &z, &local, false, true, fields.offset,
                                   fields.policy, fields.disambiguation, false))
                return JS_EXCEPTION;
            return zoned_new(ctx, JS_UNDEFINED, &z);
        }
        if (zoned_resolve_local(ctx, &z.zone, &local, 0, &z.instant))
            return JS_EXCEPTION;
    }
    return zoned_new(ctx, JS_UNDEFINED, &z);
}

static JSTemporalInstant zoned_span(JSTemporalInstant a, JSTemporalInstant b)
{
    return instant_normalize(b.seconds - a.seconds, b.nanos - a.nanos);
}

static int zoned_add_record(JSContext *ctx, TemporalZoned *z, const JSTemporalDuration *d, bool reject)
{
    JSTemporalDuration clock = *d;
    if (duration_largest(d) < DUR_HOUR) {
        ISOPlain local = zoned_local(z);
        JSTemporalDuration date = *d;
        for (int i = DUR_HOUR; i < DUR_FIELDS; i++)
            date.field[i] = 0;
        for (int i = 0; i < DUR_HOUR; i++)
            clock.field[i] = 0;
        if (iso_add_duration(ctx, &local, &date, P_DATETIME, reject) ||
            zoned_resolve_local(ctx, &z->zone, &local, 0, &z->instant))
            return -1;
    }
    JSTemporalInstant span = duration_fixed(&clock);
    z->instant = instant_normalize(z->instant.seconds + span.seconds, z->instant.nanos + span.nanos);
    if (!instant_in_range(z->instant)) {
        JS_ThrowRangeError(ctx, "zoned instant outside supported range");
        return -1;
    }
    return 0;
}

static int zoned_relative_add(JSContext *ctx, const TemporalZoned *ref,
                              const JSTemporalDuration *d, ISOPlain *end, JSTemporalInstant *span)
{
    TemporalZoned z = *ref;
    if (zoned_add_record(ctx, &z, d, false))
        return -1;
    *end = zoned_local(&z);
    *span = zoned_span(ref->instant, z.instant);
    return 0;
}

static JSValue js_zoned_add(JSContext *ctx, JSValueConst self, int argc,
                             JSValueConst *argv, int subtract)
{
    TemporalZoned *data = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED);
    JSTemporalDuration d;
    if (!data || duration_read(ctx, argv[0], &d))
        return JS_EXCEPTION;
    int reject = iso_overflow(ctx, argc > 1 ? argv[1] : JS_UNDEFINED);
    if (reject < 0)
        return JS_EXCEPTION;
    if (subtract)
        for (int i = 0; i < DUR_FIELDS; i++)
            d.field[i] = -d.field[i];
    TemporalZoned z = *data;
    if (zoned_add_record(ctx, &z, &d, reject))
        return JS_EXCEPTION;
    return zoned_new(ctx, JS_UNDEFINED, &z);
}

/* Resolve the calendar grid in the zone before calculating its fractional
   part: a civil day around a transition can have a non-24-hour length. */
static int zoned_anchor(JSContext *ctx, const TemporalZoned *a, ISOPlain local, int unit,
                         int64_t count, JSTemporalInstant *instant)
{
    if (unit <= DUR_MONTH) {
        if (iso_add_calendar(ctx, &local, unit == DUR_YEAR ? count : 0, unit == DUR_MONTH ? count : 0, false))
            return -1;
    } else {
        int64_t day = iso_day(&local) + count * (unit == DUR_WEEK ? 7 : 1);
        if (day < -100000002 || day > 100000001) {
            JS_ThrowRangeError(ctx, "calendar anchor outside supported range");
            return -1;
        }
        int cal = local.calendar;
        local = iso_from_day(day, local.time);
        local.calendar = cal;
    }
    if (!count) {
        *instant = a->instant;
        return 0;
    }
    return zoned_resolve_local(ctx, &a->zone, &local, 0, instant);
}

static int zoned_checked_anchor(JSContext *ctx, const TemporalZoned *a, int unit,
                                int64_t count, JSTemporalInstant *instant)
{
    if (zoned_anchor(ctx, a, zoned_local(a), unit, count, instant))
        return -1;
    if (!instant_in_range(*instant)) {
        JS_ThrowRangeError(ctx, "calendar anchor outside instant range");
        return -1;
    }
    return 0;
}

static int zoned_count(JSContext *ctx, const TemporalZoned *a, JSTemporalInstant b,
                        int unit, int increment, int64_t *count, JSTemporalInstant *near)
{
    TemporalZoned end = {.instant = b, .zone = a->zone, .calendar = a->calendar};
    ISOPlain x = zoned_local(a), y = zoned_local(&end);
    if (unit <= DUR_MONTH) {
        CalendarFields first = calendar_project(x), last = calendar_project(y);
        *count = unit == DUR_YEAR ? last.year - first.year :
            calendar_month_index(x.calendar, last.year, last.month) - calendar_month_index(x.calendar, first.year, first.month);
    } else {
        *count = (iso_day(&y) - iso_day(&x)) / (unit == DUR_WEEK ? 7 : 1);
    }
    *count = *count / increment * increment;
    if (zoned_anchor(ctx, a, x, unit, *count, near))
        return -1;
    int sign = instant_compare(a->instant, b) > 0 ? -1 : 1;
    if (sign * instant_compare(*near, b) > 0) {
        *count -= sign * increment;
        return zoned_checked_anchor(ctx, a, unit, *count, near);
    }
    return 0;
}

static JSValue zoned_calendar_total(JSContext *ctx, const TemporalZoned *a, JSTemporalInstant b, int unit)
{
    int64_t count;
    JSTemporalInstant near, far;
    if (zoned_count(ctx, a, b, unit, 1, &count, &near))
        return JS_EXCEPTION;
    int direction = instant_compare(a->instant, b) > 0 ? -1 : 1;
    if (zoned_checked_anchor(ctx, a, unit, count + direction, &far))
        return JS_EXCEPTION;
    if (!instant_compare(near, b))
        return JS_NewInt64(ctx, count);
    /* A skipped civil day can put adjacent calendar anchors at one instant. */
    if (!instant_compare(near, far)) {
        count += direction;
        if (zoned_checked_anchor(ctx, a, unit, count + direction, &far))
            return JS_EXCEPTION;
    }
    return duration_calendar_total(ctx, count, zoned_span(near, b), zoned_span(near, far));
}

/* Match the starting wall time on a date that does not pass the target
   instant. A gap can shift the candidate forward by an entire civil day. */
static int zoned_difference_day(JSContext *ctx, const TemporalZoned *a, JSTemporalInstant b,
                                const ISOPlain *start, const ISOPlain *end, int sign,
                                int64_t *days, JSTemporalInstant *anchor)
{
    int64_t start_day = iso_day(start), end_day = iso_day(end);
    if (start_day == end_day) {
        *days = 0;
        *anchor = a->instant;
        return 0;
    }

    int correction = sign * (end->time - start->time) < 0;
    int max_correction = sign > 0 ? 2 : 1;
    for (; correction <= max_correction; correction++) {
        *days = end_day - start_day - sign * correction;
        if (zoned_checked_anchor(ctx, a, DUR_DAY, *days, anchor))
            return -1;
        if (sign * instant_compare(*anchor, b) <= 0)
            return 0;
    }
    JS_ThrowRangeError(ctx, "cannot resolve zoned difference day");
    return -1;
}

static JSValue zoned_difference_time(JSContext *ctx, const TemporalZoned *a,
                                     JSTemporalInstant b, int largest, int smallest,
                                     int increment, int mode)
{
    TemporalZoned target = {.instant = b, .zone = a->zone, .calendar = a->calendar};
    ISOPlain start = zoned_local(a), end = zoned_local(&target);
    int sign = instant_compare(a->instant, b) > 0 ? -1 : 1;
    int64_t days;
    JSTemporalInstant near;
    if (zoned_difference_day(ctx, a, b, &start, &end, sign, &days, &near))
        return JS_EXCEPTION;

    JSTemporalInstant rest = zoned_span(near, b);
    if (smallest != DUR_NANO || increment != 1) {
        int64_t step = duration_unit_ns[smallest] * increment;
        rest = temporal_round(rest, step, mode);
        JSTemporalInstant next;
        if (zoned_checked_anchor(ctx, a, DUR_DAY, days + sign, &next))
            return JS_EXCEPTION;
        JSTemporalInstant day_span = zoned_span(near, next);
        if (sign * instant_compare(rest, day_span) >= 0) {
            days += sign;
            rest = temporal_round(zoned_span(day_span, rest), step, mode);
        }
    }

    JSValue result = temporal_duration_result(ctx, rest, DUR_HOUR);
    if (JS_IsException(result))
        return result;
    JSTemporalDuration *duration = JS_GetOpaque(result, JS_CLASS_TEMPORAL_DURATION);
    if (largest <= DUR_MONTH && days) {
        end = iso_from_day(iso_day(&start) + days, start.time);
        end.calendar = a->calendar;
        JSValue date = iso_difference(ctx, &start, &end, largest, DUR_DAY, 1, TEMP_TRUNC);
        if (JS_IsException(date)) {
            JS_FreeValue(ctx, result);
            return JS_EXCEPTION;
        }
        const JSTemporalDuration *fields = JS_GetOpaque(date, JS_CLASS_TEMPORAL_DURATION);
        for (int i = DUR_YEAR; i < DUR_HOUR; i++)
            duration->field[i] = fields->field[i];
        JS_FreeValue(ctx, date);
    } else if (largest == DUR_WEEK) {
        duration->field[DUR_WEEK] = days / 7;
        duration->field[DUR_DAY] = days % 7;
    } else {
        duration->field[DUR_DAY] = days;
    }
    return result;
}

static JSValue zoned_calendar_difference(JSContext *ctx, const TemporalZoned *a,
                                         JSTemporalInstant b, int largest, int smallest,
                                         int increment, int mode)
{
    if (smallest <= DUR_DAY && (largest > DUR_MONTH || smallest <= DUR_MONTH)) {
        if (calendar_variable_months(a->calendar) && largest == DUR_YEAR && smallest == DUR_MONTH) {
            TemporalZoned target = {.instant = b, .zone = a->zone, .calendar = a->calendar};
            ISOPlain x = zoned_local(a), y = zoned_local(&target);
            return iso_difference(ctx, &x, &y, largest, smallest, increment, mode);
        }
        int64_t count;
        JSTemporalInstant near, far;
        if (zoned_count(ctx, a, b, smallest, increment, &count, &near))
            return JS_EXCEPTION;
        int direction = instant_compare(near, b);
        if (direction) {
            int sign = -direction;
            if (zoned_checked_anchor(ctx, a, smallest, count + sign * increment, &far))
                return JS_EXCEPTION;
            int half = sign * instant_compare(zoned_span(near, b), zoned_span(b, far));
            if (temporal_round_up(sign < 0 ? temporal_negate_mode(mode) : mode, false,
                                  half, (count / increment) % 2 != 0))
                count += sign * increment;
        }
        JSTemporalDuration d = {0};
        if (smallest == DUR_MONTH && largest == DUR_YEAR) {
            int months = calendar_month_count(a->calendar, 0);
            d.field[DUR_YEAR] = count / months;
            count %= months;
        } else if (smallest == DUR_DAY && largest == DUR_WEEK) {
            d.field[DUR_WEEK] = count / 7;
            count %= 7;
        }
        d.field[smallest] = count;
        return duration_new(ctx, JS_UNDEFINED, &d);
    }
    if (smallest > DUR_DAY)
        return zoned_difference_time(ctx, a, b, largest, smallest, increment, mode);
    TemporalZoned end = {.instant = b, .zone = a->zone, .calendar = a->calendar};
    ISOPlain x = zoned_local(a), y = zoned_local(&end);
    return iso_difference(ctx, &x, &y, largest, smallest, increment, mode);
}

static JSValue js_zoned_difference(JSContext *ctx, JSValueConst self, int argc,
                                    JSValueConst *argv, int since)
{
    TemporalZoned *data = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED), other;
    if (!data || zoned_read(ctx, argv[0], JS_UNDEFINED, &other))
        return JS_EXCEPTION;
    const TemporalZoned *a = since ? &other : data, *b = since ? data : &other;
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
    if (data->calendar != other.calendar)
        return JS_ThrowRangeError(ctx, "dates use different calendars");
    if (largest < DUR_HOUR) {
        if (!temporal_zone_equals(&a->zone, &b->zone))
            return JS_ThrowRangeError(ctx, "calendar differences require the same time zone");
        JSValue out = zoned_calendar_difference(ctx, data, other.instant, largest, smallest, increment,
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
    TemporalZoned *data = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED);
    if (!data)
        return JS_EXCEPTION;
    TemporalZoned z = *data;
    ISOPlain local = zoned_local(data);
    ISORound options;
    if (iso_round_options(ctx, P_DATETIME, argv[0], &options))
        return JS_EXCEPTION;
    if (options.unit == DUR_DAY) {
        JSTemporalInstant start, end;
        ISOPlain tomorrow = iso_from_day(iso_day(&local) + 1, 0);
        if (zoned_start(ctx, &z.zone, local, &start) || zoned_start(ctx, &z.zone, tomorrow, &end))
            return JS_EXCEPTION;
        int64_t length = (end.seconds - start.seconds) * INSTANT_NS_PER_SECOND;
        int64_t elapsed = (data->instant.seconds - start.seconds) * INSTANT_NS_PER_SECOND +
                          data->instant.nanos;
        int half = (elapsed > length - elapsed) - (elapsed < length - elapsed);
        z.instant = elapsed && temporal_round_up(options.mode, false, half, false) ? end : start;
    } else {
        int offset = temporal_zone_offset(&z.zone, z.instant.seconds);
        ISOPlain rounded = iso_round_record(&local, P_DATETIME, options);
        if (zoned_apply_offset(ctx, &z, &rounded, false, true,
                               (int64_t)offset * INSTANT_NS_PER_SECOND, 3, 0, false))
            return JS_EXCEPTION;
    }
    return zoned_new(ctx, JS_UNDEFINED, &z);
}

static JSValue js_zoned_transition(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    const TemporalZoned *data = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED);
    if (!data)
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
    int64_t transition;
    if (!temporal_zone_transition(&data->zone, data->instant, direction == 1, &transition))
        return JS_NULL;
    TemporalZoned z = {.instant = {transition, 0}, .zone = data->zone, .calendar = data->calendar};
    return zoned_new(ctx, JS_UNDEFINED, &z);
}

static JSValue js_zoned_string(JSContext *ctx, JSValueConst self, int argc,
                                JSValueConst *argv, int basic)
{
    TemporalZoned *data = JS_GetOpaque2(ctx, self, JS_CLASS_TEMPORAL_ZONED);
    if (!data)
        return JS_EXCEPTION;
    char id[12];
    ISOZoneText suffix = {data->instant, &data->zone, temporal_zone_id(&data->zone, id)};
    return iso_format(ctx, zoned_local(data), P_DATETIME, !basic && argc ? argv[0] : JS_UNDEFINED, &suffix);
}

#define ZGET(name, field) JS_CGETSET_MAGIC_DEF(name, js_zoned_get, NULL, field)
#define ZCONVERT(name, field) JS_CFUNC_MAGIC_DEF(name, 0, js_zoned_convert, field)
static const JSCFunctionListEntry zoned_static[] = {
    JS_CFUNC_DEF("from", 1, js_zoned_from),
    JS_CFUNC_DEF("compare", 2, js_zoned_compare),
};
static const JSCFunctionListEntry zoned_proto[] = {
    TEMPORAL_LOCALE(JS_CLASS_TEMPORAL_ZONED)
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
    TemporalZoned z = { .zone = { .utc = true } };
    if (dest != Z_INSTANT) {
        if (dest != Z_ZONE && argc && !JS_IsUndefined(argv[0])) {
            if (temporal_zone_read(ctx, argv[0], true, &z.zone))
                return JS_EXCEPTION;
        } else {
#ifdef JAXCORE_JS_TEMPORAL_NAMED_ZONES
            z.zone.named = jx_temporal_mac_default_zone();
            if (z.zone.named) {
                const char *id = jx_temporal_mac_zone_id(z.zone.named);
                temporal_zone_parse_id(id, strlen(id), &z.zone);
            }
#endif
        }
    }
    if (dest == Z_ZONE) {
        char text[12];
        return JS_NewString(ctx, temporal_zone_id(&z.zone, text));
    }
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
