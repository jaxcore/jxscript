#include "libgrapheme/grapheme.h"
#include "segmenter.h"

/* libgrapheme consumes code points. JS segment offsets count UTF-16 units,
   including one for each unpaired surrogate. Only retain the end offsets. */
static JSValue js_segment_boundaries(JSContext *ctx, JSValueConst self,
                                     int argc, JSValueConst *argv)
{
    if (argc < 2 || JS_VALUE_GET_TAG(argv[1]) != JS_TAG_INT ||
        (unsigned)JS_VALUE_GET_INT(argv[1]) > 2)
        return JS_ThrowTypeError(ctx, "invalid segmentation mode");
    JSValue flat = JS_ToString(ctx, argv[0]);
    if (JS_IsException(flat))
        return flat;
    JSString *s = JS_VALUE_GET_STRING(flat);
    JSValue ends = JS_NewArray(ctx);
    if (s->len && !JS_IsException(ends)) {
        uint_least32_t *points = js_malloc(ctx, (size_t)s->len * sizeof(*points));
        if (!points) {
            JS_FreeValue(ctx, ends);
            ends = JS_EXCEPTION;
        } else {
            size_t length = 0;
            for (int pos = 0; pos < s->len;)
                points[length++] = string_getc(s, &pos);
            static size_t (*const next[])(const uint_least32_t *, size_t) = {
                grapheme_next_character_break, grapheme_next_word_break, grapheme_next_sentence_break
            };
            const int mode = JS_VALUE_GET_INT(argv[1]);
            size_t start = 0;
            uint32_t offset = 0, count = 0;
            while (start < length) {
                size_t end = start + next[mode](points + start, length - start);
                while (start < end)
                    offset += points[start++] > 0xffff ? 2 : 1;
                if (JS_DefinePropertyValueUint32(ctx, ends, count++, JS_NewUint32(ctx, offset),
                                                 JS_PROP_C_W_E) < 0) {
                    JS_FreeValue(ctx, ends);
                    ends = JS_EXCEPTION;
                    break;
                }
            }
            js_free(ctx, points);
        }
    }
    JS_FreeValue(ctx, flat);
    return ends;
}

static JSValue js_segmenter_constructor(JSContext *ctx)
{
    if (!JS_IsUndefined(ctx->segmenter_ctor))
        return JS_DupValue(ctx, ctx->segmenter_ctor);
    JSValue script = JS_ReadObject(ctx, qjsc_segmenter, sizeof(qjsc_segmenter), JX_READ_INTL_BYTECODE);
    if (JS_IsException(script))
        return script;
    JSValue factory = JS_EvalFunction(ctx, script);
    if (JS_IsException(factory))
        return factory;
    JSValueConst id = JS_NewInt32(ctx, 0);
    JSValue number = js_call_number_formatter(ctx, 1, &id);
    JSValue args[] = {
        JS_IsException(number) ? JS_EXCEPTION : JS_GetPropertyStr(ctx, number, "supportedLocalesOf"),
        JS_NewCFunction(ctx, js_number_locale, "lookup", 1),
        JS_NewCFunction(ctx, js_intl_create_instance, "createInstance", 2),
        JS_NewCFunction(ctx, js_segment_boundaries, "boundaries", 2)
    };
    JS_FreeValue(ctx, number);
    JSValue ctor = JS_EXCEPTION;
    bool failed = false;
    for (size_t i = 0; i < countof(args); ++i)
        failed |= JS_IsException(args[i]);
    if (!failed)
        ctor = JS_Call(ctx, factory, JS_UNDEFINED, countof(args), args);
    for (size_t i = 0; i < countof(args); ++i)
        JS_FreeValue(ctx, args[i]);
    JS_FreeValue(ctx, factory);
    if (!JS_IsException(ctor))
        ctx->segmenter_ctor = JS_DupValue(ctx, ctor);
    return ctor;
}
