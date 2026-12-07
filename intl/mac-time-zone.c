// macOS regional rules are owned by CoreFoundation. Only system catalog names
// reach CFTimeZoneCreateWithName; page strings are never used as file paths.
#include "../quickjs.h"
#include <CoreFoundation/CoreFoundation.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

static pthread_once_t catalog_once = PTHREAD_ONCE_INIT;
static CFMutableDictionaryRef catalog;
static CFMutableSetRef primary_names;

#ifdef JAXCORE_JS_TEMPORAL_NAMED_ZONES
static CFStringRef temporal_primary_override(const char *id)
{
    static const struct {
        const char *alias;
        CFStringRef primary;
    } mappings[] = {
        /* Preserve territorial primaries when the system tzdb merges rules.
           Sources: IANA backzone, CLDR timezone.xml, and ECMA-402 for Jan Mayen. */
        {"Africa/Asmera", CFSTR("Africa/Asmara")},
        {"Africa/Timbuktu", CFSTR("Africa/Bamako")},
        {"America/Coral_Harbour", CFSTR("America/Atikokan")},
        {"America/Virgin", CFSTR("America/St_Thomas")},
        {"Antarctica/South_Pole", CFSTR("Antarctica/McMurdo")},
        {"Atlantic/Jan_Mayen", CFSTR("Arctic/Longyearbyen")},
        {"Iceland", CFSTR("Atlantic/Reykjavik")},
        {"Pacific/Ponape", CFSTR("Pacific/Pohnpei")},
        {"Pacific/Truk", CFSTR("Pacific/Chuuk")},
        {"Pacific/Yap", CFSTR("Pacific/Chuuk")},
        /* Keep the IANA 2025b backward links used by the desktop profile.
           Some later system databases expose these names as separate Zones. */
        {"CST6CDT", CFSTR("America/Chicago")},
        {"EST5EDT", CFSTR("America/New_York")},
        {"MST7MDT", CFSTR("America/Denver")},
        {"PST8PDT", CFSTR("America/Los_Angeles")},
    };
    for (size_t i = 0; i < sizeof(mappings) / sizeof(mappings[0]); i++) {
        if (!strcmp(id, mappings[i].alias))
            return mappings[i].primary;
    }
    return NULL;
}
#endif

static void add_name(CFStringRef name) {
    CFMutableStringRef lower = CFStringCreateMutableCopy(NULL, 0, name);
    if (lower) {
        CFStringLowercase(lower, NULL);
        CFDictionarySetValue(catalog, lower, name);
        CFRelease(lower);
    }
}

static void add_system_name(const char *id, bool primary) {
    CFStringRef name = CFStringCreateWithCString(NULL, id, kCFStringEncodingASCII);
    if (!name) return;
    add_name(name);
#ifdef JAXCORE_JS_TEMPORAL_NAMED_ZONES
    if (primary && temporal_primary_override(id))
        primary = false;
#endif
    if (primary && primary_names &&
        strcmp(id, "Etc/GMT") && strcmp(id, "Etc/UTC") && strcmp(id, "GMT"))
        CFSetAddValue(primary_names, name);
    CFRelease(name);
}

static void load_catalog(void) {
    catalog = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks,
                                        &kCFTypeDictionaryValueCallBacks);
    if (!catalog) return;
    primary_names = CFSetCreateMutable(NULL, 0, &kCFTypeSetCallBacks);

    CFArrayRef names = CFTimeZoneCopyKnownNames();
    if (names) {
        for (CFIndex i = 0; i < CFArrayGetCount(names); i++)
            add_name(CFArrayGetValueAtIndex(names, i));
        CFRelease(names);
    }

    // Use the same IANA index for enumeration and case-insensitive lookup.
    char line[1024], id[256];
    FILE *file = fopen("/usr/share/zoneinfo/tzdata.zi", "r");
    if (file) {
        while (fgets(line, sizeof(line), file)) {
            if (sscanf(line, "Z %255s", id) == 1)
                add_system_name(id, true);
            else if (sscanf(line, "L %*s %255s", id) == 1)
                add_system_name(id, false);
        }
        fclose(file);
    }

    // IANA country entries can be primary even when the index marks them as links.
    file = fopen("/usr/share/zoneinfo/zone.tab", "r");
    if (file) {
        while (fgets(line, sizeof(line), file)) {
            if (line[0] != '#' && sscanf(line, "%*s %*s %255s", id) == 1)
                add_system_name(id, true);
        }
        fclose(file);
    }
}

typedef struct {
    JSContext *ctx;
    JSValue array;
    uint32_t index;
    bool failed;
} TimeZoneList;

static void append_primary_name(const void *value, void *opaque) {
    TimeZoneList *list = opaque;
    if (list->failed) return;
    char id[256];
    if (!CFStringGetCString(value, id, sizeof(id), kCFStringEncodingASCII)) return;
    CFTimeZoneRef zone = CFTimeZoneCreateWithName(NULL, value, false);
    if (!zone) return;
    CFRelease(zone);
    JSValue name = JS_NewString(list->ctx, id);
    if (JS_IsException(name) ||
        JS_DefinePropertyValueUint32(list->ctx, list->array, list->index++, name, JS_PROP_C_W_E) < 0)
        list->failed = true;
}

JSValue jx_mac_primary_time_zones(JSContext *ctx, JSValueConst self,
                                  int argc, JSValueConst *argv) {
    pthread_once(&catalog_once, load_catalog);
    JSValue array = JS_NewArray(ctx);
    if (JS_IsException(array)) return array;
    TimeZoneList list = {ctx, array, 0, false};
    if (primary_names)
        CFSetApplyFunction(primary_names, append_primary_name, &list);
    if (!list.failed) return array;
    JS_FreeValue(ctx, array);
    return JS_EXCEPTION;
}

static void release_zone(void *zone) {
    CFRelease(zone);
}

static JSValue offset_seconds(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv,
                              int magic, void *zone) {
    double ms;
    if (JS_ToFloat64(ctx, &ms, argv[0])) return JS_EXCEPTION;
    CFAbsoluteTime time = ms / 1000 - kCFAbsoluteTimeIntervalSince1970;
    return JS_NewFloat64(ctx, CFTimeZoneGetSecondsFromGMT(zone, time));
}

#ifdef JAXCORE_JS_TEMPORAL
static JSValue localized_zone_name(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv,
                                   int magic, void *zone) {
    double ms;
    if (JS_ToFloat64(ctx, &ms, argv[0])) return JS_EXCEPTION;
    const char *id = JS_ToCString(ctx, argv[1]);
    if (!id) return JS_EXCEPTION;
    CFStringRef locale_id = CFStringCreateWithCString(NULL, id, kCFStringEncodingUTF8);
    JS_FreeCString(ctx, id);
    if (!locale_id) return JS_UNDEFINED;
    CFLocaleRef locale = CFLocaleCreate(NULL, locale_id);
    CFRelease(locale_id);
    if (!locale) return JS_UNDEFINED;

    bool long_name = JS_ToBool(ctx, argv[2]);
    bool generic = JS_ToBool(ctx, argv[3]);
    CFAbsoluteTime time = ms / 1000 - kCFAbsoluteTimeIntervalSince1970;
    CFTimeZoneNameStyle style;
    if (generic)
        style = long_name ? kCFTimeZoneNameStyleGeneric : kCFTimeZoneNameStyleShortGeneric;
    else if (CFTimeZoneIsDaylightSavingTime(zone, time))
        style = long_name ? kCFTimeZoneNameStyleDaylightSaving : kCFTimeZoneNameStyleShortDaylightSaving;
    else
        style = long_name ? kCFTimeZoneNameStyleStandard : kCFTimeZoneNameStyleShortStandard;

    CFStringRef name = CFTimeZoneCopyLocalizedName(zone, style, locale);
    CFRelease(locale);
    if (!name) return JS_UNDEFINED;
    char text[256];
    bool converted = CFStringGetCString(name, text, sizeof(text), kCFStringEncodingUTF8);
    CFRelease(name);
    return converted ? JS_NewString(ctx, text) : JS_UNDEFINED;
}
#endif

JSValue jx_mac_time_zone(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    size_t length;
    const char *bytes = JS_ToCStringLen(ctx, &length, argv[0]);
    if (!bytes) return JS_EXCEPTION;
    CFStringRef key = length <= 255 ? CFStringCreateWithBytes(NULL, (const UInt8 *)bytes,
                                  length, kCFStringEncodingASCII, false) : NULL;
    JS_FreeCString(ctx, bytes);
    if (!key) return JS_UNDEFINED;
    pthread_once(&catalog_once, load_catalog);
    CFStringRef name = catalog ? CFDictionaryGetValue(catalog, key) : NULL;
    CFRelease(key);
    if (!name) return JS_UNDEFINED;
    char id[256];
    if (!CFStringGetCString(name, id, sizeof(id), kCFStringEncodingASCII))
        return JS_UNDEFINED;
#ifdef JAXCORE_JS_TEMPORAL_NAMED_ZONES
    CFStringRef primary = temporal_primary_override(id);
    if (primary)
        name = primary;
#endif
    CFTimeZoneRef zone = CFTimeZoneCreateWithName(NULL, name, false);
    if (!zone) return JS_UNDEFINED;

    // Keep the immutable native zone with this formatter for repeated calls.
    JSValue seconds_at = JS_NewCClosure(ctx, offset_seconds, NULL, release_zone, 1, 0, (void *)zone);
    if (JS_IsException(seconds_at)) {
        CFRelease(zone);
        return JS_EXCEPTION;
    }
    JSValue result = JS_NewObjectProto(ctx, JS_NULL);
    if (JS_IsException(result)) {
        JS_FreeValue(ctx, seconds_at);
        return result;
    }
    if (JS_DefinePropertyValueStr(ctx, result, "secondsAt", seconds_at, 0) < 0) goto fail;
    JSValue identifier = JS_NewString(ctx, id);
    if (JS_IsException(identifier) || JS_DefinePropertyValueStr(ctx, result, "id", identifier, 0) < 0) goto fail;
#ifdef JAXCORE_JS_TEMPORAL
    CFRetain(zone);
    JSValue name_at = JS_NewCClosure(ctx, localized_zone_name, NULL, release_zone, 4, 0, (void *)zone);
    if (JS_IsException(name_at)) {
        CFRelease(zone);
        goto fail;
    }
    if (JS_DefinePropertyValueStr(ctx, result, "nameAt", name_at, 0) < 0) goto fail;
#endif
    return result;
fail:
    JS_FreeValue(ctx, result);
    return JS_EXCEPTION;
}

#ifdef JAXCORE_JS_TEMPORAL_NAMED_ZONES
#include <math.h>
#include <stdlib.h>

typedef struct JXTemporalMacZone {
    CFTimeZoneRef provider;
    CFStringRef primary;
    CFDataRef data;
    size_t table, count, width;
    char id[256];
    struct JXTemporalMacZone *next;
} JXTemporalMacZone;

static pthread_mutex_t temporal_zone_mutex = PTHREAD_MUTEX_INITIALIZER;
static JXTemporalMacZone *temporal_zones;
static CFMutableDictionaryRef temporal_links;
static pthread_once_t temporal_links_once = PTHREAD_ONCE_INIT;

static void temporal_load_links(void)
{
    temporal_links = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks,
                                                &kCFTypeDictionaryValueCallBacks);
    if (!temporal_links)
        return;
    FILE *f = fopen("/usr/share/zoneinfo/tzdata.zi", "r");
    if (!f)
        return;
    char line[1024], alias[256], target[256];
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "L %255s %255s", target, alias) != 2)
            continue;
        CFStringRef key = CFStringCreateWithCString(NULL, alias, kCFStringEncodingASCII);
        CFStringRef value = CFStringCreateWithCString(NULL, target, kCFStringEncodingASCII);
        if (key && value)
            CFDictionarySetValue(temporal_links, key, value);
        if (key)
            CFRelease(key);
        if (value)
            CFRelease(value);
    }
    fclose(f);
}

static uint64_t temporal_read_be(const uint8_t *p, size_t length)
{
    uint64_t n = 0;
    for (size_t i = 0; i < length; i++)
        n = (n << 8) | p[i];
    return n;
}

static bool temporal_tzif_block(const uint8_t *data, size_t length, size_t header,
                                 size_t width, size_t *count, size_t *end)
{
    if (header > length || length - header < 44 || memcmp(data + header, "TZif", 4))
        return false;
    const uint8_t *p = data + header + 20;
    uint64_t utc = temporal_read_be(p, 4), standard = temporal_read_be(p + 4, 4);
    uint64_t leap = temporal_read_be(p + 8, 4), time = temporal_read_be(p + 12, 4);
    uint64_t type = temporal_read_be(p + 16, 4), chars = temporal_read_be(p + 20, 4);
    uint64_t size = time * (width + 1) + type * 6 + chars + leap * (width + 4) + standard + utc;
    if (size > length - header - 44)
        return false;
    *count = time;
    *end = header + 44 + size;
    return true;
}

static void temporal_tzif_init(JXTemporalMacZone *zone)
{
    if (!zone->data)
        return;
    const uint8_t *bytes = CFDataGetBytePtr(zone->data);
    size_t length = CFDataGetLength(zone->data), end, count;
    if (!temporal_tzif_block(bytes, length, 0, 4, &count, &end))
        return;
    zone->width = 4;
    zone->table = 44;
    zone->count = count;
    size_t second_end;
    if (bytes[4] >= '2' && temporal_tzif_block(bytes, length, end, 8, &count, &second_end)) {
        zone->width = 8;
        zone->table = end + 44;
        zone->count = count;
    }
}

JXTemporalMacZone *jx_temporal_mac_zone(const char *id, size_t length)
{
    if (!length || length > 255)
        return NULL;
    pthread_once(&catalog_once, load_catalog);
    pthread_once(&temporal_links_once, temporal_load_links);
    CFStringRef key = CFStringCreateWithBytes(NULL, (const UInt8 *)id, length,
                                               kCFStringEncodingASCII, false);
    if (!key)
        return NULL;
    CFMutableStringRef lower = CFStringCreateMutableCopy(NULL, 0, key);
    CFRelease(key);
    if (!lower)
        return NULL;
    CFStringLowercase(lower, NULL);
    CFStringRef name = catalog ? CFDictionaryGetValue(catalog, lower) : NULL;
    CFRelease(lower);
    if (!name)
        return NULL;
    char display[256];
    if (!CFStringGetCString(name, display, sizeof(display), kCFStringEncodingASCII))
        return NULL;
    CFStringRef primary = temporal_primary_override(display);
    if (primary) {
        name = primary;
    } else {
        /* Territory primaries stay distinct even if the host data shares rules. */
        for (int i = 0; i < 8 && temporal_links && !(primary_names && CFSetContainsValue(primary_names, name)); i++) {
            CFStringRef target = CFDictionaryGetValue(temporal_links, name);
            if (!target)
                break;
            name = target;
        }
    }
    pthread_mutex_lock(&temporal_zone_mutex);
    JXTemporalMacZone *zone;
    for (zone = temporal_zones; zone; zone = zone->next) {
        if (!strcmp(zone->id, display))
            break;
    }
    if (!zone) {
        CFTimeZoneRef provider = CFTimeZoneCreateWithName(NULL, name, false);
        if (provider) {
            zone = calloc(1, sizeof(*zone));
            if (zone) {
                zone->provider = provider;
                zone->primary = name;
                zone->data = CFTimeZoneGetData(provider);
                strcpy(zone->id, display);
                temporal_tzif_init(zone);
                zone->next = temporal_zones;
                temporal_zones = zone;
            } else {
                CFRelease(provider);
            }
        }
    }
    pthread_mutex_unlock(&temporal_zone_mutex);
    return zone;
}

const char *jx_temporal_mac_zone_id(const JXTemporalMacZone *zone)
{
    return zone->id;
}

bool jx_temporal_mac_same_zone(const JXTemporalMacZone *a, const JXTemporalMacZone *b)
{
    return a == b || CFEqual(a->primary, b->primary);
}

bool jx_temporal_mac_is_utc(const JXTemporalMacZone *zone)
{
    return CFEqual(zone->primary, CFSTR("Etc/UTC")) ||
           CFEqual(zone->primary, CFSTR("Etc/GMT")) ||
           CFEqual(zone->primary, CFSTR("UTC")) ||
           CFEqual(zone->primary, CFSTR("GMT"));
}

JXTemporalMacZone *jx_temporal_mac_default_zone(void)
{
    CFTimeZoneRef system = CFTimeZoneCopyDefault();
    if (!system)
        return NULL;
    char id[256];
    bool valid = CFStringGetCString(CFTimeZoneGetName(system), id, sizeof(id), kCFStringEncodingASCII);
    CFRelease(system);
    return valid ? jx_temporal_mac_zone(id, strlen(id)) : NULL;
}

int jx_temporal_mac_offset(const JXTemporalMacZone *zone, int64_t second)
{
    CFAbsoluteTime time = (double)second - kCFAbsoluteTimeIntervalSince1970;
    return (int)CFTimeZoneGetSecondsFromGMT(zone->provider, time);
}

static int64_t temporal_tzif_time(const JXTemporalMacZone *zone, size_t index)
{
    const uint8_t *start = CFDataGetBytePtr(zone->data) + zone->table;
    uint64_t n = temporal_read_be(start + index * zone->width, zone->width);
    return zone->width == 4 ? (int32_t)n : (int64_t)n;
}

static bool temporal_future_transition(const JXTemporalMacZone *zone, double cursor, int64_t *result)
{
    CFAbsoluteTime next = CFTimeZoneGetNextDaylightSavingTimeTransition(
        zone->provider, cursor - kCFAbsoluteTimeIntervalSince1970);
    double seconds = next + kCFAbsoluteTimeIntervalSince1970;
    if (!next || !(seconds > cursor) || seconds > 8640000000000.0)
        return false;
    *result = (int64_t)llround(seconds);
    return true;
}

bool jx_temporal_mac_transition(const JXTemporalMacZone *zone, int64_t second, int32_t nanos,
                                bool previous, int64_t *result)
{
    size_t low = 0, high = zone->count;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        int64_t at = temporal_tzif_time(zone, mid);
        if (at < second || (at == second && (!previous || nanos)))
            low = mid + 1;
        else
            high = mid;
    }
    if (previous && (!zone->count || second > temporal_tzif_time(zone, zone->count - 1))) {
        /* CF supplies extrapolated DST rules beyond explicit TZif records. */
        int64_t recent, candidate = INT64_MIN;
        double earliest = (double)second - 370 * 86400;
        if (zone->count && earliest < (double)temporal_tzif_time(zone, zone->count - 1))
            earliest = temporal_tzif_time(zone, zone->count - 1);
        while (temporal_future_transition(zone, earliest, &recent) &&
               (recent < second || (recent == second && nanos))) {
            if (jx_temporal_mac_offset(zone, recent - 1) != jx_temporal_mac_offset(zone, recent))
                candidate = recent;
            earliest = recent;
        }
        if (candidate != INT64_MIN) {
            *result = candidate;
            return true;
        }
    }
    while (previous ? low != 0 : low < zone->count) {
        int64_t at = temporal_tzif_time(zone, previous ? --low : low++);
        if (at >= -INT64_C(8640000000000) && at <= INT64_C(8640000000000) &&
            jx_temporal_mac_offset(zone, at - 1) != jx_temporal_mac_offset(zone, at)) {
            *result = at;
            return true;
        }
    }
    if (!previous) {
        int64_t next;
        double cursor = second;
        while (temporal_future_transition(zone, cursor, &next)) {
            if (jx_temporal_mac_offset(zone, next - 1) != jx_temporal_mac_offset(zone, next)) {
                *result = next;
                return true;
            }
            cursor = next;
        }
    }
    return false;
}
#endif
