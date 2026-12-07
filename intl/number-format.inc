/* Private bridge used by the lazy Intl factory. */
#if defined(JAXCORE_JS_INTL_DURATION_FORMAT) && !defined(JAXCORE_JS_TEMPORAL)
#ifdef JAXCORE_JS_INTL_LOCALE
#if defined(JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT)
#include "number-format-locale-relative-duration.h"
#elif defined(JAXCORE_JS_INTL_PLURAL_RULES)
#include "number-format-locale-plural-duration.h"
#else
#include "number-format-locale-duration.h"
#endif
#else
#if defined(JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT)
#include "number-format-relative-duration.h"
#elif defined(JAXCORE_JS_INTL_PLURAL_RULES)
#include "number-format-plural-duration.h"
#else
#include "number-format-duration.h"
#endif
#endif
#elif defined(JAXCORE_JS_INTL_LIST_FORMAT) && !defined(JAXCORE_JS_TEMPORAL)
#ifdef JAXCORE_JS_INTL_LOCALE
#if defined(JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT)
#include "number-format-locale-relative-list.h"
#elif defined(JAXCORE_JS_INTL_PLURAL_RULES)
#include "number-format-locale-plural-list.h"
#else
#include "number-format-locale-list.h"
#endif
#else
#if defined(JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT)
#include "number-format-relative-list.h"
#elif defined(JAXCORE_JS_INTL_PLURAL_RULES)
#include "number-format-plural-list.h"
#else
#include "number-format-list.h"
#endif
#endif
#elif defined(JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT)
#if defined(JAXCORE_JS_TEMPORAL) && defined(JAXCORE_JS_INTL_LOCALE)
#include "number-format-temporal-locale-relative.h"
#elif defined(JAXCORE_JS_TEMPORAL)
#include "number-format-temporal-relative.h"
#elif defined(JAXCORE_JS_INTL_LOCALE)
#include "number-format-locale-relative.h"
#else
#include "number-format-relative.h"
#endif
#else
#ifdef JAXCORE_JS_TEMPORAL
#ifdef JAXCORE_JS_INTL_LOCALE
#ifdef JAXCORE_JS_INTL_PLURAL_RULES
#include "number-format-temporal-locale-plural.h"
#else
#include "number-format-temporal-locale.h"
#endif
#else
#ifdef JAXCORE_JS_INTL_PLURAL_RULES
#include "number-format-temporal-plural.h"
#else
#include "number-format-temporal.h"
#endif
#endif
#else
#ifdef JAXCORE_JS_INTL_LOCALE
#ifdef JAXCORE_JS_INTL_PLURAL_RULES
#include "number-format-locale-plural.h"
#else
#include "number-format-locale.h"
#endif
#else
#ifdef JAXCORE_JS_INTL_PLURAL_RULES
#include "number-format-plural.h"
#else
#include "number-format.h"
#endif
#endif
#endif
#endif
#ifdef JAXCORE_JS_TEMPORAL
static JSValue js_temporal_calendar_ids(JSContext *ctx);
#endif
#if defined(JAXCORE_JS_TEMPORAL) || defined(JAXCORE_JS_INTL_DURATION_FORMAT)
static JSValue js_intl_duration_record(JSContext *ctx, JSValueConst self,
                                      int argc, JSValueConst *argv);
#endif
#include "date-format.inc"

#ifdef JAXCORE_JS_INTL_LOCALE
static JSValue js_locale_slots(JSContext *, JSValueConst, int, JSValueConst *);
#endif

static JSValue js_currency_field(JSContext *ctx, const JSFormatLocale *locale,
                                 JSLocaleField field, const char *code) {
    char key[] = "|XXX=";
    memcpy(key + 1, code, 3);
    const char *value = strstr(JS_FormatLocaleField(locale, field), key);
    if (!value)
        return JS_UNDEFINED;
    value += sizeof(key) - 1;
    const char *end = strchr(value, '|');
    return end ? JS_NewStringLen(ctx, value, end - value) : JS_UNDEFINED;
}

static JSValue js_number_locale(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    bool date_lookup = argc == 2 && JS_IsBool(argv[1]);
    const JSFormatLocale *locale = default_format_locale(ctx, !date_lookup);
    if (date_lookup && JS_IsUndefined(argv[0]) && JS_VALUE_GET_BOOL(argv[1])) {
        if (ctx->regional_collation)
            return JS_NewString(ctx,ctx->regional_collation == 1 ? "de" : "th");
        if (locale->base[0] >= JS_LOCALE_EXTERNAL_FIELD_COUNT &&
            strcmp(locale->tag, "fr") && strcmp(locale->tag, "fr-CA"))
            locale = &format_locales[0];
    }
    if (!JS_IsUndefined(argv[0])) {
        size_t length;
        const char *tag = JS_ToCStringLen(ctx, &length, argv[0]);
        if (!tag)
            return JS_EXCEPTION;
        int found = strlen(tag) == length ? lookup_locale(ctx, tag, &locale, !date_lookup) : -1;
        JS_FreeCString(ctx, tag);
        if (found < 0)
            return JS_ThrowRangeError(ctx, "invalid locale");
        if (!found)
            return JS_UNDEFINED;
    }
    if (argc < 2 || date_lookup)
        return JS_NewString(ctx, locale->tag);

    // The optional trailing JXL field holds the SD locale's display-name dictionary.
    if (argc == 2 && JS_IsNull(argv[1])) {
        const char *labels = JS_FormatLocaleField(locale, JS_LOCALE_EXTERNAL_FIELD_COUNT);
        return labels ? JS_NewString(ctx, labels) : JS_UNDEFINED;
    }

    // Only materialize the selected compact table for a compact formatter.
    if (argc == 2 && JS_IsNumber(argv[1])) {
        JSLocaleField field = JS_VALUE_GET_INT(argv[1]) ? JS_LOCALE_compactLong : JS_LOCALE_compactShort;
        const char *rules = JS_FormatLocaleField(locale, field);
        return *rules ? JS_NewString(ctx, rules) : JS_UNDEFINED;
    }

    // Only copy the requested unit's patterns out of the flash locale table.
    if (argc == 3 && JS_IsNull(argv[1])) {
        size_t length;
        const char *unit = JS_ToCStringLen(ctx, &length, argv[2]);
        if (!unit)
            return JS_EXCEPTION;
        const char *name = JS_FormatLocaleField(locale, JS_LOCALE_unitNames);
        JSValue patterns = JS_UNDEFINED;
        for (unsigned field = JS_LOCALE_unit0; *name && field < JS_LOCALE_currencyNames; field++) {
            size_t size = strcspn(name, "|");
            if (size == length && !memcmp(name, unit, size)) {
                const char *rows = JS_FormatLocaleField(locale, (JSLocaleField)field);
                if (rows && *rows)
                    patterns = JS_NewString(ctx, rows);
                break;
            }
            name += size;
            if (*name) name++;
        }
        JS_FreeCString(ctx, unit);
        return patterns;
    }

    const char *currency = JS_ToCString(ctx, argv[1]);
    if (!currency)
        return JS_EXCEPTION;
    JSValue data = JS_NewObjectProto(ctx, JS_NULL);
#define LOCALE_FIELD(name) {#name, JS_LOCALE_##name}
    static const struct { const char *name; JSLocaleField field; } fields[] = {
        LOCALE_FIELD(decimal), LOCALE_FIELD(group), LOCALE_FIELD(grouping), LOCALE_FIELD(defaultDigits),
        LOCALE_FIELD(rangeSeparator), LOCALE_FIELD(approximately), LOCALE_FIELD(currencyPattern), LOCALE_FIELD(compactCurrency),
        LOCALE_FIELD(currencyLetterEndings), LOCALE_FIELD(accountingParens), LOCALE_FIELD(currencyNameSpace),
        LOCALE_FIELD(percentPattern), LOCALE_FIELD(nan), LOCALE_FIELD(infinity),
        LOCALE_FIELD(percentSign), LOCALE_FIELD(minusSign), LOCALE_FIELD(plusSign)
    }, currencies[] = {
        LOCALE_FIELD(currencyDigits), LOCALE_FIELD(currencySymbols), LOCALE_FIELD(currencyNarrow)
    };
#undef LOCALE_FIELD
    if (JS_IsException(data))
        goto done;
    if (locale->base[0] >= JS_LOCALE_EXTERNAL_FIELD_COUNT &&
        JS_SetPropertyStr(ctx, data, "numberSymbols",
                          JS_NewString(ctx, JS_FormatLocaleField(locale, JS_LOCALE_numberSymbols))) < 0)
        goto fail;
    for (size_t i = 0; i < countof(fields); i++) {
        JSValue v = JS_NewString(ctx, JS_FormatLocaleField(locale, fields[i].field));
        if (JS_IsException(v) || JS_SetPropertyStr(ctx, data, fields[i].name, v) < 0)
            goto fail;
    }
    if (strlen(currency) == 3) {
        for (size_t i = 0; i < countof(currencies); i++) {
            JSValue v = js_currency_field(ctx, locale, currencies[i].field, currency);
            if (JS_IsException(v) || JS_SetPropertyStr(ctx, data, currencies[i].name, v) < 0)
                goto fail;
        }
    }
    if (argc == 3 && strlen(currency) == 3) {
        JSValue name = js_currency_field(ctx, locale, JS_LOCALE_currencyNameOverrides, currency);
        if (JS_IsUndefined(name))
            name = js_currency_field(ctx, locale, JS_LOCALE_currencyNames, currency);
        if (JS_IsException(name) || JS_SetPropertyStr(ctx, data, "currencyName", name) < 0)
            goto fail;
    }
    goto done;
fail:
    JS_FreeValue(ctx, data);
    data = JS_EXCEPTION;
done:
    JS_FreeCString(ctx, currency);
    return data;
}

static JSValue js_canonical_region(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    char key[6] = "|";
    size_t length;
    const char *region = JS_ToCStringLen(ctx, &length, argv[0]);
    if (!region)
        return JS_EXCEPTION;
    const char *entry = NULL;
    if ((length == 2 && locale_alpha(region[0]) && locale_alpha(region[1])) ||
        (length == 3 && locale_digit(region[0]) && locale_digit(region[1]) && locale_digit(region[2]))) {
        memcpy(key + 1, region, length);
        key[length + 1] = ':';
        entry = strstr(jx_region_aliases, key);
    }
    JS_FreeCString(ctx, region);
    if (!entry)
        return JS_DupValue(ctx, argv[0]);
    const char *value = entry + length + 2;
    return JS_NewStringLen(ctx, value, strchr(value, '|') - value);
}

#include "collator.h"
#include "collation-data.inc"

static JSValue js_collation_elements(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    uint32_t cp;
    if (JS_ToUint32(ctx, &cp, argv[0])) return JS_EXCEPTION;
    unsigned offset = 0;
    if ((unsigned)cp < countof(jx_collation_latin))
        offset = jx_collation_latin[cp];
    else if ((unsigned)(cp - 0x300) < countof(jx_collation_marks))
        offset = jx_collation_marks[cp - 0x300];
    else if ((unsigned)(cp - 0x2000) < countof(jx_collation_punct))
        offset = jx_collation_punct[cp - 0x2000];
    if (cp >= 0xe00 && cp < 0xe80)
        offset = jx_collation_thai[cp - 0xe00];
    static const struct { const uint16_t *pairs; unsigned count; } profiles[] = {
        {NULL,0},
#define COLLATION_PROFILE(name) {jx_collation_##name, countof(jx_collation_##name)/2}
        COLLATION_PROFILE(phonebk), COLLATION_PROFILE(search), COLLATION_PROFILE(eor),
        COLLATION_PROFILE(thai_sort)
#undef COLLATION_PROFILE
    };
    uint32_t profile = 0;
    if (argc > 1 && JS_ToUint32(ctx,&profile,argv[1])) return JS_EXCEPTION;
    if (profile && profile < countof(profiles)) {
        const uint16_t *pairs = profiles[profile].pairs;
        unsigned low = 0, high = profiles[profile].count;
        while (low < high) {
            unsigned mid = low + (high-low)/2;
            if (pairs[mid*2] < cp) low = mid+1;
            else high = mid;
        }
        if (low < profiles[profile].count && pairs[low*2] == cp)
            offset = pairs[low*2+1];
    }
    if (!offset)
        return JS_UNDEFINED;
    return JS_NewStringUTF16(ctx, jx_collation_weights + offset + 1, jx_collation_weights[offset]);
}

static JSValue js_create_collator(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    JSValue code = JS_ReadObject(ctx,qjsc_collator,sizeof(qjsc_collator),JX_READ_INTL_BYTECODE);
    if (JS_IsException(code)) return code;
    JSValue factory = JS_EvalFunction(ctx,code);
    if (JS_IsException(factory)) return factory;
    JSValue elements = JS_NewCFunction(ctx, js_collation_elements, "collationElements", 1);
    JSValueConst args[] = {argv[0],argv[1],argv[2],argv[3],elements};
    JSValue result = JS_IsException(elements) ? JS_EXCEPTION : JS_Call(ctx,factory,JS_UNDEFINED,countof(args),args);
    JS_FreeValue(ctx,elements);
    JS_FreeValue(ctx,factory);
    return result;
}

#include "display-names.inc"

static JSValue js_display_label(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    const char *key = JS_ToCString(ctx, argv[0]);
    if (!key) return JS_EXCEPTION;
    size_t lo = 0, hi = countof(display_offsets);
    JSValue result = JS_UNDEFINED;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        const char *entry = display_labels + display_offsets[mid];
        int order = strcmp(key, entry);
        if (order == 0) {
            result = JS_NewString(ctx, entry + strlen(entry) + 1);
            break;
        }
        if (order < 0) hi = mid;
        else lo = mid + 1;
    }
    JS_FreeCString(ctx, key);
    return result;
}

static JSValue js_call_number_formatter(JSContext *ctx, int argc, JSValueConst *argv);
static JSContext *JS_GetFunctionRealm(JSContext *ctx, JSValueConst func_obj);

/* GetPrototypeFromConstructor uses the new target's realm for a non-object prototype. */
#ifdef JAXCORE_JS_INTL_SEGMENTER
static JSValue js_segmenter_constructor(JSContext *ctx);
#endif

static JSValue js_intl_create_instance(JSContext *ctx, JSValueConst self,
                                      int argc, JSValueConst *argv)
{
    JSValue proto = JS_GetProperty(ctx, argv[0], JS_ATOM_prototype);
    if (JS_IsException(proto))
        return proto;
    if (!JS_IsObject(proto)) {
        JS_FreeValue(ctx, proto);
        JSContext *realm = JS_GetFunctionRealm(ctx, argv[0]);
        if (!realm)
            return JS_EXCEPTION;
        JSValue ctor =
#ifdef JAXCORE_JS_INTL_SEGMENTER
            JS_VALUE_GET_INT(argv[1]) == 6 ? js_segmenter_constructor(realm) :
#endif
            js_call_number_formatter(realm, 1, argv + 1);
        if (JS_IsException(ctor))
            return ctor;
        proto = JS_GetProperty(ctx, ctor, JS_ATOM_prototype);
        JS_FreeValue(ctx, ctor);
        if (JS_IsException(proto))
            return proto;
    }
    JSValue instance = JS_NewObjectProto(ctx, proto);
    JS_FreeValue(ctx, proto);
    return instance;
}

static JSValue js_intl_currency_codes(JSContext *ctx)
{
    static const char prefix[] = "currency/en/";
    JSValue result = JS_NewArray(ctx);
    if (JS_IsException(result))
        return result;
    uint32_t index = 0;
    for (size_t i = 0; i < countof(display_offsets); i++) {
        const char *entry = display_labels + display_offsets[i];
        if (strncmp(entry, prefix, sizeof(prefix) - 1))
            continue;
        JSValue code = JS_NewString(ctx, entry + sizeof(prefix) - 1);
        if (JS_IsException(code) ||
            JS_DefinePropertyValueUint32(ctx, result, index++, code, JS_PROP_C_W_E) < 0) {
            JS_FreeValue(ctx, result);
            return JS_EXCEPTION;
        }
    }
    return result;
}

static JSValue js_intl_enumeration_data(JSContext *ctx, JSValueConst self,
                                        int argc, JSValueConst *argv)
{
    int32_t key;
    if (JS_ToInt32(ctx, &key, argv[0]))
        return JS_EXCEPTION;
#ifdef JX_INTL_MAC_ZONES
    extern JSValue jx_mac_primary_time_zones(JSContext *, JSValueConst,
                                             int, JSValueConst *);
    if (key == 2)
        return jx_mac_primary_time_zones(ctx, self, argc, argv);
#endif
    if (key == 2)
        return JS_NewArray(ctx);
#ifdef JX_INTL_STANDALONE_CALENDARS
    if (key == 3) return js_standalone_calendar_intl(ctx, self, 0, NULL);
#elif defined(JAXCORE_JS_TEMPORAL)
    if (key == 3)
        return js_temporal_calendar_ids(ctx);
#else
    if (key == 3) return JS_UNDEFINED;
#endif
    if (key == 0)
        return js_intl_currency_codes(ctx);
    return JS_NewString(ctx, JS_FormatLocaleField(&format_locales[0], JS_LOCALE_unitNames));
}

#ifdef JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT
static JSValue js_relative_patterns(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    if (!ctx->format_locale_directory)
        return JS_UNDEFINED;
    size_t n;
    const char *tag = JS_ToCStringLen(ctx, &n, argv[0]);
    if (!tag)
        return JS_EXCEPTION;
    char path[1024];
    bool valid = n > 0 && n < 32;
    for (size_t i = 0; valid && i < n; ++i)
        valid = locale_alpha(tag[i]) || locale_digit(tag[i]) || tag[i] == '-';
    int length = valid ? snprintf(path, sizeof(path), "%s/%s.jxr", ctx->format_locale_directory, tag) : -1;
    JS_FreeCString(ctx, tag);
    if (length < 0 || (size_t)length >= sizeof(path))
        return JS_UNDEFINED;
    FILE *file = open_format_record(path);
    if (!file)
        return JS_UNDEFINED;
    JSValue result = JS_UNDEFINED;
    long size = fseek(file, 0, SEEK_END) == 0 ? ftell(file) : -1;
    if (size > 0 && size <= 65536 && fseek(file, 0, SEEK_SET) == 0) {
        char *buf = js_malloc(ctx, size);
        if (!buf)
            result = JS_EXCEPTION;
        else {
            if (fread(buf, 1, size, file) == (size_t)size)
                result = JS_NewStringLen(ctx, buf, size);
            js_free(ctx, buf);
        }
    }
    fclose(file);
    return result;
}
#endif

static JSValue js_load_number_formatter(JSContext *ctx) {
    JSValue script = JS_ReadObject(ctx, qjsc_number_format, sizeof(qjsc_number_format), JX_READ_INTL_BYTECODE);
    if (JS_IsException(script))
        return script;
    JSValue factory = JS_EvalFunction(ctx, script);
    if (JS_IsException(factory))
        return factory;
    JSValue lookup = JS_NewCFunction(ctx, js_number_locale, "lookup", 1);
    JSValue dates = JS_NewCFunction(ctx, js_create_date_format, "createDateFormat", 8);
    JSValue region = JS_NewCFunction(ctx, js_canonical_region, "canonicalRegion", 1);
    JSValue collator = JS_NewCFunction(ctx, js_create_collator, "createCollator", 4);
    JSValue labels = JS_NewCFunction(ctx, js_display_label, "displayLabel", 1);
    JSValue instance = JS_NewCFunction(ctx, js_intl_create_instance, "createInstance", 2);
    JSValue data = JS_NewCFunction(ctx, js_intl_enumeration_data, "enumerationData", 1);
#if defined(JAXCORE_JS_TEMPORAL) || defined(JAXCORE_JS_INTL_DURATION_FORMAT)
    JSValue duration = JS_NewCFunction(ctx, js_intl_duration_record, "durationRecord", 1);
#endif
#ifdef JAXCORE_JS_INTL_LOCALE
    JSValue slots = JS_NewCFunction(ctx, js_locale_slots, "localeSlots", 1);
#endif
#ifdef JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT
    JSValue relative = JS_NewCFunction(ctx, js_relative_patterns, "relativePatterns", 1);
#endif
    JSValueConst args[] = {lookup, dates, region, collator, labels, instance, data,
#if defined(JAXCORE_JS_TEMPORAL) || defined(JAXCORE_JS_INTL_DURATION_FORMAT)
                          duration,
#endif
#if defined(JAXCORE_JS_INTL_DURATION_FORMAT) && !defined(JAXCORE_JS_TEMPORAL)
#ifdef JAXCORE_JS_INTL_LIST_FORMAT
                          JS_TRUE,
#else
                          JS_FALSE,
#endif
#endif
#ifdef JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT
                          relative,
#ifdef JAXCORE_JS_INTL_PLURAL_RULES
                          JS_TRUE,
#else
                          JS_FALSE,
#endif
#endif
#ifdef JAXCORE_JS_INTL_LOCALE
                          slots,
#endif
    };
    bool failed = false;
    for (int i = 0; i < countof(args); i++)
        failed |= JS_IsException(args[i]);
    JSValue result = failed ? JS_EXCEPTION : JS_Call(ctx, factory, JS_UNDEFINED, countof(args), args);
#if defined(JAXCORE_JS_TEMPORAL) || defined(JAXCORE_JS_INTL_DURATION_FORMAT)
    JS_FreeValue(ctx, duration);
#endif
#ifdef JAXCORE_JS_INTL_LOCALE
    JS_FreeValue(ctx, slots);
#endif
#ifdef JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT
    JS_FreeValue(ctx, relative);
#endif
    JS_FreeValue(ctx,data);
    JS_FreeValue(ctx,instance);
    JS_FreeValue(ctx,labels);
    JS_FreeValue(ctx,collator);
    JS_FreeValue(ctx,region);
    JS_FreeValue(ctx,dates);
    JS_FreeValue(ctx, lookup);
    JS_FreeValue(ctx, factory);
    return result;
}

static JSValue js_call_number_formatter(JSContext *ctx, int argc, JSValueConst *argv) {
    if (JS_IsUndefined(ctx->number_format_dispatch)) {
        JSValue dispatch = js_load_number_formatter(ctx);
        if (JS_IsException(dispatch))
            return dispatch;
        JS_FreeValue(ctx, ctx->number_format_dispatch);
        ctx->number_format_dispatch = dispatch;
    }
    return JS_Call(ctx, ctx->number_format_dispatch, JS_UNDEFINED, argc, argv);
}
