/* Private bridge used by the lazy Intl factory. */
#include "number-format.h"
#include "date-format.inc"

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
        JSValue ctor = js_call_number_formatter(realm, 1, argv + 1);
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
    if (key == 0)
        return js_intl_currency_codes(ctx);
    return JS_NewString(ctx, JS_FormatLocaleField(&format_locales[0], JS_LOCALE_unitNames));
}

static JSValue js_load_number_formatter(JSContext *ctx) {
    JSValue script = JS_ReadObject(ctx, qjsc_number_format, sizeof(qjsc_number_format), JX_READ_INTL_BYTECODE);
    if (JS_IsException(script))
        return script;
    JSValue factory = JS_EvalFunction(ctx, script);
    if (JS_IsException(factory))
        return factory;
    JSValue lookup = JS_NewCFunction(ctx, js_number_locale, "lookup", 1);
    JSValue dates = JS_NewCFunction(ctx, js_create_date_format, "createDateFormat", 7);
    JSValue region = JS_NewCFunction(ctx, js_canonical_region, "canonicalRegion", 1);
    JSValue collator = JS_NewCFunction(ctx, js_create_collator, "createCollator", 4);
    JSValue labels = JS_NewCFunction(ctx, js_display_label, "displayLabel", 1);
    JSValue instance = JS_NewCFunction(ctx, js_intl_create_instance, "createInstance", 2);
    JSValue data = JS_NewCFunction(ctx, js_intl_enumeration_data, "enumerationData", 1);
    JSValueConst args[] = {lookup,dates,region,collator,labels,instance,data,
                           JS_NewBool(ctx, JX_INTL_FR || JX_INTL_FR_CA)};
    JSValue result = JS_IsException(lookup) || JS_IsException(dates) || JS_IsException(region) || JS_IsException(collator) || JS_IsException(labels) || JS_IsException(instance) || JS_IsException(data) ? JS_EXCEPTION :
                     JS_Call(ctx, factory, JS_UNDEFINED, countof(args), args);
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
