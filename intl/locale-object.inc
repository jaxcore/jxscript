/* Private bridge shared by Locale and getCanonicalLocales in this realm. */
#include "locale-object.h"
#include "locale-likely-data.h"

static JSValue js_locale_binding(JSContext *ctx, uint32_t index);

/* Rank within a 32-language block selects the packed result offset. */
static JSValue js_locale_likely(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    size_t len;
    const char *key = JS_ToCStringLen(ctx, &len, argv[0]);
    if (!key)
        return JS_EXCEPTION;
    const char *result = NULL;
    if ((len == 2 || len == 3) && strspn(key, "abcdefghijklmnopqrstuvwxyz") == len) {
        unsigned code = ((key[0] - 'a') * 26 + key[1] - 'a') * 27 +
                        (len == 3 ? key[2] - 'a' + 1 : 0);
        uint32_t mask = locale_likely_mask[code / 32], bit = 1u << (code % 32);
        if (mask & bit) {
            unsigned rank = locale_likely_start[code / 32];
            for (uint32_t lower = mask & (bit - 1); lower; lower &= lower - 1)
                rank++;
            result = locale_likely_results + locale_likely_result[rank];
        }
    } else {
        size_t lo = 0, hi = countof(locale_likely_key_offset);
        while (lo < hi) {
            size_t mid = lo + (hi - lo) / 2;
            int cmp = strcmp(key, locale_likely_keys + locale_likely_key_offset[mid]);
            if (!cmp) {
                result = locale_likely_results + locale_likely_key_result[mid];
                break;
            }
            if (cmp < 0) hi = mid;
            else lo = mid + 1;
        }
    }
    JS_FreeCString(ctx, key);
    return result ? JS_NewString(ctx, result) : JS_UNDEFINED;
}

static JSValue js_locale_slots(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    if (JS_GetClassID(argv[0]) != JS_CLASS_INTL_LOCALE)
        return JS_UNDEFINED;
    return js_dup(JS_VALUE_GET_OBJ(argv[0])->u.object_data);
}

static JSValue js_locale_instance(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    JSValue proto = JS_GetProperty(ctx, argv[0], JS_ATOM_prototype);
    if (JS_IsException(proto))
        return proto;
    if (!JS_IsObject(proto)) {
        JS_FreeValue(ctx, proto);
        JSContext *realm = JS_GetFunctionRealm(ctx, argv[0]);
        if (!realm)
            return JS_EXCEPTION;
        JSValue ctor = js_locale_binding(realm, 0);
        if (JS_IsException(ctor))
            return ctor;
        proto = JS_GetProperty(ctx, ctor, JS_ATOM_prototype);
        JS_FreeValue(ctx, ctor);
        if (JS_IsException(proto))
            return proto;
    }
    JSValue obj = JS_NewObjectProtoClass(ctx, proto, JS_CLASS_INTL_LOCALE);
    JS_FreeValue(ctx, proto);
    if (!JS_IsException(obj))
        JS_VALUE_GET_OBJ(obj)->u.object_data = js_dup(argv[1]);
    return obj;
}

static JSValue js_locale_binding(JSContext *ctx, uint32_t index)
{
    if (JS_IsUndefined(ctx->locale_bindings)) {
        JSValue script = JS_ReadObject(ctx, qjsc_locale_object, sizeof(qjsc_locale_object), JX_READ_INTL_BYTECODE);
        if (JS_IsException(script))
            return script;
        JSValue factory = JS_EvalFunction(ctx, script);
        if (JS_IsException(factory))
            return factory;
        JSValue args[] = {
            JS_NewCFunction(ctx, js_locale_instance, "createLocale", 2),
            JS_NewCFunction(ctx, js_locale_slots, "localeSlots", 1),
            JS_NewCFunction(ctx, js_locale_likely, "likelySubtag", 1)
        };
        JSValue bindings = JS_IsException(args[0]) || JS_IsException(args[1]) || JS_IsException(args[2]) ? JS_EXCEPTION :
            JS_Call(ctx, factory, JS_UNDEFINED, countof(args), args);
        JS_FreeValue(ctx, args[0]);
        JS_FreeValue(ctx, args[1]);
        JS_FreeValue(ctx, args[2]);
        JS_FreeValue(ctx, factory);
        if (JS_IsException(bindings))
            return bindings;
        ctx->locale_bindings = bindings;
    }
    return JS_GetPropertyUint32(ctx, ctx->locale_bindings, index);
}
