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
    CFTimeZoneRef zone = CFTimeZoneCreateWithName(NULL, name, false);
    if (!zone) return JS_UNDEFINED;
    char id[256];
    if (!CFStringGetCString(name, id, sizeof(id), kCFStringEncodingASCII)) {
        CFRelease(zone);
        return JS_UNDEFINED;
    }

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
    return result;
fail:
    JS_FreeValue(ctx, result);
    return JS_EXCEPTION;
}
