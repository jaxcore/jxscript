#if (defined(JAXCORE_JS_INTL_LUNISOLAR) || defined(JAXCORE_JS_INTL_ISLAMIC_CIVIL)) && !(defined(JAXCORE_JS_TEMPORAL) && defined(JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS))
#define JX_INTL_STANDALONE_CALENDARS
static JSValue js_standalone_calendar_intl(JSContext *, JSValueConst, int, JSValueConst *);
#endif
/* Private CLDR and host time-zone access for the DateTimeFormat factory. */
#ifdef JAXCORE_JS_TEMPORAL
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
#ifdef JX_INTL_MAC_ZONES
#include "date-format-temporal-hebrew-mac.h"
#else
#include "date-format-temporal-hebrew.h"
#endif
#else
#ifdef JX_INTL_MAC_ZONES
#include "date-format-temporal-mac.h"
#else
#include "date-format-temporal.h"
#endif
#endif
static JSValue js_temporal_intl(JSContext *, JSValueConst, int, JSValueConst *);
#endif
#ifdef JX_INTL_MAC_ZONES
#ifndef JAXCORE_JS_TEMPORAL
#if defined(JAXCORE_JS_INTL_LUNISOLAR) && defined(JAXCORE_JS_INTL_ISLAMIC_CIVIL)
#include "date-format-lunisolar-civil-mac.h"
#elif defined(JAXCORE_JS_INTL_ISLAMIC_CIVIL)
#include "date-format-civil-mac.h"
#elif defined(JAXCORE_JS_INTL_LUNISOLAR)
#include "date-format-lunisolar-mac.h"
#else
#include "date-format-mac.h"
#endif
#endif
extern const char *jx_mac_hour_cycle(void);
extern JSValue jx_mac_time_zone(JSContext *, JSValueConst, int, JSValueConst *);
#elif !defined(JAXCORE_JS_TEMPORAL)
#if defined(JAXCORE_JS_INTL_LUNISOLAR) && defined(JAXCORE_JS_INTL_ISLAMIC_CIVIL)
#include "date-format-lunisolar-civil.h"
#elif defined(JAXCORE_JS_INTL_ISLAMIC_CIVIL)
#include "date-format-civil.h"
#elif defined(JAXCORE_JS_INTL_LUNISOLAR)
#include "date-format-lunisolar.h"
#else
#include "date-format.h"
#endif
#endif
#if (defined(__APPLE__) || defined(__linux__)) && !defined(ESP_PLATFORM)
#include <unistd.h>
#endif

static JSValue js_default_zone(JSContext *ctx) {
    const char *zone = getenv("TZ");
#if (defined(__APPLE__) || defined(__linux__)) && !defined(ESP_PLATFORM)
    char path[1024];
    if (!zone) {
        ssize_t n = readlink("/etc/localtime", path, sizeof(path) - 1);
        if (n > 0 && (size_t)n < sizeof(path) - 1) {
            path[n] = 0;
            const char *part = strstr(path, "/zoneinfo/");
            if (part) zone = part + strlen("/zoneinfo/");
        }
    }
#endif
    if (zone && *zone == ':') zone++;
    if (!zone || !*zone || !strcmp(zone,"UTC0") || !strcmp(zone,"GMT0") ||
        !strcmp(zone,"Etc/UTC") || !strcmp(zone,"Etc/GMT") || !strcmp(zone,"GMT"))
        zone = "UTC";
    return JS_NewString(ctx, zone);
}

static JSValue js_date_field(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    if (argc == 0) return js_default_zone(ctx);
    if (argc == 1) {
#ifdef JX_INTL_MAC_ZONES
        const char *cycle = jx_mac_hour_cycle();
#elif defined(ESP_PLATFORM)
        extern const char *jx_platform_hour_cycle(void) __attribute__((weak));
        const char *cycle = jx_platform_hour_cycle ? jx_platform_hour_cycle() : NULL;
#else
        const char *cycle = NULL;
#endif
        return cycle ? JS_NewString(ctx,cycle) : JS_UNDEFINED;
    }
    const char *tag = JS_ToCString(ctx, argv[0]);
    if (!tag) return JS_EXCEPTION;
    const JSFormatLocale *locale;
    int found = lookup_locale(ctx, tag, &locale, false);
    JS_FreeCString(ctx, tag);
    int32_t group, item;
    if (JS_ToInt32(ctx,&group,argv[1]) || JS_ToInt32(ctx,&item,argv[2]))
        return JS_EXCEPTION;
    static const struct { int start, count; } groups[] = {
        {JS_LOCALE_skeletons,1}, {JS_LOCALE_dateFull,4}, {JS_LOCALE_timeFull,4},
        {JS_LOCALE_joinFull,4}, {JS_LOCALE_monthsWide0,36}, {JS_LOCALE_daysWide0,21},
        {JS_LOCALE_am,2}, {JS_LOCALE_periodHours,1}, {JS_LOCALE_periodnarrow0,15},
        {JS_LOCALE_eraNarrow0,6}, {JS_LOCALE_dateRangeSeparator,1},
        {JS_LOCALE_rangeBh, JS_LOCALE_FIELD_COUNT - JS_LOCALE_rangeBh},
        {JS_LOCALE_hourCycle, JS_LOCALE_EXTERNAL_FIELD_COUNT - JS_LOCALE_hourCycle},
        {JS_LOCALE_defaultDigits, 1}, {JS_LOCALE_decimal, 1}
    };
    if (found <= 0 || (unsigned)group >= countof(groups) || (unsigned)item >= (unsigned)groups[group].count)
        return JS_ThrowRangeError(ctx,"Invalid date locale field");
    const char *value = JS_FormatLocaleField(locale, groups[group].start + item);
    return value ? JS_NewString(ctx, value) : JS_UNDEFINED;
}

static JSValue js_create_date_format(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    JSValue code = JS_ReadObject(ctx,qjsc_date_format,sizeof(qjsc_date_format),JX_READ_INTL_BYTECODE);
    if (JS_IsException(code)) return code;
    JSValue factory = JS_EvalFunction(ctx,code);
    if (JS_IsException(factory)) return factory;
    JSValue field = JS_NewCFunction(ctx,js_date_field,"dateField",3);
    JSValue regional = JS_UNDEFINED;
#ifdef JX_INTL_MAC_ZONES
    regional = JS_NewCFunction(ctx, jx_mac_time_zone, "regionalTimeZone", 1);
#endif
    JSValue temporal = JS_UNDEFINED;
#ifdef JX_INTL_STANDALONE_CALENDARS
    temporal = JS_NewCFunction(ctx, js_standalone_calendar_intl, "calendarDateField", 2);
#elif defined(JAXCORE_JS_TEMPORAL)
    temporal = JS_NewCFunction(ctx, js_temporal_intl, "temporalDateField", 2);
#endif
    JSValueConst args[] = {argv[0],argv[1],field,argv[2],argv[3],argv[4],argv[5],argv[6],argv[7],regional,temporal};
    JSValue result = JS_EXCEPTION;
    if (!JS_IsException(field) && !JS_IsException(regional) && !JS_IsException(temporal))
        result = JS_Call(ctx,factory,JS_UNDEFINED,countof(args),args);
    JS_FreeValue(ctx,temporal);
    JS_FreeValue(ctx,regional);
    JS_FreeValue(ctx,field);
    JS_FreeValue(ctx,factory);
    return result;
}
