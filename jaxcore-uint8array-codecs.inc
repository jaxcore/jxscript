// ECMAScript Uint8Array Base64 and hex conversions.
enum { CODEC_BASE64, CODEC_HEX, CODEC_SET_BASE64, CODEC_SET_HEX };
enum { CHUNK_LOOSE, CHUNK_STRICT, CHUNK_STOP };

static int codec_option(JSContext *ctx, JSValueConst options, const char *key,
                        const char *const *choices, size_t count)
{
    JSValue value = JS_GetPropertyStr(ctx, options, key);
    if (JS_IsException(value)) return -1;
    if (JS_IsUndefined(value)) return 0;
    if (JS_IsString(value)) {
        size_t len;
        const char *text = JS_ToCStringLen(ctx, &len, value);
        JS_FreeValue(ctx, value);
        if (!text) return -1;
        for (size_t i = 0; i < count; i++) {
            if (len == strlen(choices[i]) && !memcmp(text, choices[i], len)) {
                JS_FreeCString(ctx, text);
                return i;
            }
        }
        JS_FreeCString(ctx, text);
    } else {
        JS_FreeValue(ctx, value);
    }
    JS_ThrowTypeError(ctx, "invalid %s", key);
    return -1;
}

static int codec_alphabet(JSContext *ctx, JSValueConst options)
{
    static const char *const names[] = { "base64", "base64url" };
    if (!JS_IsObject(options)) {
        JS_ThrowTypeError(ctx, "expected options object");
        return -1;
    }
    return codec_option(ctx, options, "alphabet", names, countof(names));
}

// Use byte-wide unordered accesses for shared buffers, including builds that
// disable the JavaScript Atomics object.
static uint8_t codec_load(const uint8_t *ptr)
{
#if defined(__GNUC__) || defined(__clang__)
    return __atomic_load_n(ptr, __ATOMIC_RELAXED);
#elif defined(_MSC_VER)
    return (uint8_t)_InterlockedCompareExchange8((volatile char *)ptr, 0, 0);
#else
    return *ptr;
#endif
}

static void codec_store(uint8_t *ptr, uint8_t value)
{
#if defined(__GNUC__) || defined(__clang__)
    __atomic_store_n(ptr, value, __ATOMIC_RELAXED);
#elif defined(_MSC_VER)
    _InterlockedExchange8((volatile char *)ptr, (char)value);
#else
    *ptr = value;
#endif
}

static int next_base64_char(JSString *str, size_t *pos)
{
    while (*pos < str->len) {
        int c = string_get(str, (*pos)++);
        if (c != ' ' && c != '\t' && c != '\n' && c != '\f' && c != '\r')
            return c;
    }
    return -1;
}

typedef struct {
    uint8_t *dest; // NULL in the sizing pass
    size_t capacity, read, written;
} CodecOutput;

static void codec_put(CodecOutput *out, unsigned byte)
{
    if (out->dest)
        codec_store(out->dest + out->written, byte);
    out->written++;
}

static bool decode_base64(JSString *str, CodecOutput *out, bool url, int mode)
{
    size_t pos = 0;
    unsigned bits = 0, digits = 0;
    while (out->written < out->capacity) {
        int c = next_base64_char(str, &pos);
        if (c == '=' || c < 0) {
            if (c == '=') {
                if (digits < 2) return false;
                int next = next_base64_char(str, &pos);
                if (digits == 2) {
                    if (next < 0 && mode == CHUNK_STOP) return true;
                    if (next != '=') return false;
                    next = next_base64_char(str, &pos);
                }
                if (next >= 0) return false;
                if (mode == CHUNK_STRICT && (bits & (digits == 2 ? 15 : 3)))
                    return false;
            } else if (digits) {
                if (mode == CHUNK_STOP) return true;
                if (digits == 1 || mode == CHUNK_STRICT) return false;
            }
            if (digits >= 2) {
                if (digits == 3) codec_put(out, bits >> 10);
                codec_put(out, bits >> (digits == 2 ? 4 : 2));
            }
            out->read = pos;
            return true;
        }
        int digit = jx_base64_digit(c);
        if (digit < 0 || (digit >= 62 && url != (c == '-' || c == '_')))
            return false;
        if (digits >= 2 && out->capacity - out->written < digits)
            return true;
        bits = (bits << 6) | digit;
        if (++digits == 4) {
            codec_put(out, bits >> 16);
            codec_put(out, bits >> 8);
            codec_put(out, bits);
            bits = digits = 0;
            out->read = pos;
        }
    }
    return true;
}

static bool decode_hex(JSString *str, CodecOutput *out)
{
    if (str->len & 1) return false;
    while (out->read < str->len && out->written < out->capacity) {
        int hi = jx_hex_digit(string_get(str, out->read));
        int lo = jx_hex_digit(string_get(str, out->read + 1));
        if (hi < 0 || lo < 0) return false;
        codec_put(out, hi * 16 + lo);
        out->read += 2;
    }
    return true;
}

static JSValue uint8_decode(JSContext *ctx, JSValueConst self, int argc,
                            JSValueConst *argv, int op)
{
    bool set = op == CODEC_SET_HEX || op == CODEC_SET_BASE64;
    bool hex = op == CODEC_HEX || op == CODEC_SET_HEX;
    if (set && JS_GetClassID(self) != JS_CLASS_UINT8_ARRAY)
        return JS_ThrowTypeError(ctx, "expected Uint8Array");
    if (set && typed_array_is_immutable(JS_VALUE_GET_OBJ(self)))
        return JS_ThrowTypeErrorImmutableArrayBuffer(ctx);
    if (!JS_IsString(argv[0]))
        return JS_ThrowTypeError(ctx, "expected string");
    int url = 0, mode = CHUNK_LOOSE;
    if (!hex && argc > 1 && !JS_IsUndefined(argv[1])) {
        static const char *const modes[] = { "loose", "strict", "stop-before-partial" };
        url = codec_alphabet(ctx, argv[1]);
        if (url < 0) return JS_EXCEPTION;
        mode = codec_option(ctx, argv[1], "lastChunkHandling", modes, countof(modes));
        if (mode < 0) return JS_EXCEPTION;
    }
    JSValue flat = JS_ToString(ctx, argv[0]);
    if (JS_IsException(flat)) return JS_EXCEPTION;
    JSString *str = JS_VALUE_GET_STRING(flat);
    CodecOutput out = { .capacity = SIZE_MAX };
    JSValue result = JS_EXCEPTION;
    if (set) {
        if (validate_typed_array(ctx, self) < 0) goto done;
        JSObject *view = JS_VALUE_GET_OBJ(self);
        out.capacity = view->u.array.count;
        out.dest = view->u.array.u.uint8_ptr;
    }
    if (!(hex ? decode_hex(str, &out) : decode_base64(str, &out, url, mode))) {
        JS_ThrowSyntaxError(ctx, "invalid %s string", hex ? "hex" : "base64");
        goto done;
    }
    if (set) {
        result = JS_NewObject(ctx);
        if (JS_IsException(result)) goto done;
        if (JS_DefinePropertyValueStr(ctx, result, "read", JS_NewUint32(ctx, out.read), JS_PROP_C_W_E) < 0 ||
            JS_DefinePropertyValueStr(ctx, result, "written", JS_NewUint32(ctx, out.written), JS_PROP_C_W_E) < 0) {
            JS_FreeValue(ctx, result);
            result = JS_EXCEPTION;
        }
    } else {
        JSValue buf = js_array_buffer_constructor1(ctx, JS_UNDEFINED, out.written, NULL);
        if (JS_IsException(buf)) goto done;
        out.dest = JS_VALUE_GET_OBJ(buf)->u.array_buffer->data;
        out.written = out.read = 0;
        if (hex) decode_hex(str, &out);
        else decode_base64(str, &out, url, mode);
        result = js_new_uint8array(ctx, buf);
    }
done:
    JS_FreeValue(ctx, flat);
    return result;
}

static JSValue uint8_encode(JSContext *ctx, JSValueConst self, int argc,
                            JSValueConst *argv, int op)
{
    static const char hex[] = "0123456789abcdef";
    static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    if (JS_GetClassID(self) != JS_CLASS_UINT8_ARRAY)
        return JS_ThrowTypeError(ctx, "expected Uint8Array");
    int url = 0;
    bool omit = false;
    if (op == CODEC_BASE64 && argc && !JS_IsUndefined(argv[0])) {
        url = codec_alphabet(ctx, argv[0]);
        if (url < 0) return JS_EXCEPTION;
        JSValue value = JS_GetPropertyStr(ctx, argv[0], "omitPadding");
        if (JS_IsException(value)) return JS_EXCEPTION;
        omit = JS_ToBoolFree(ctx, value);
    }
    if (validate_typed_array(ctx, self) < 0) return JS_EXCEPTION;
    JSObject *view = JS_VALUE_GET_OBJ(self);
    size_t len = view->u.array.count;
    uint8_t *src = view->u.array.u.uint8_ptr;
    uint64_t size = (uint64_t)len * 2;
    if (op == CODEC_BASE64) {
        size = ((uint64_t)len + 2) / 3 * 4;
        if (omit && len % 3) size -= 3 - len % 3;
    }
    if (size > JS_STRING_LEN_MAX) return JS_ThrowRangeError(ctx, "invalid string length");
    JSString *str = js_alloc_string(ctx, size, 0);
    if (!str) return JS_EXCEPTION;
    uint8_t *dst = str8(str);
    if (op == CODEC_HEX) {
        for (size_t i = 0; i < len; i++) {
            unsigned v = codec_load(src + i);
            *dst++ = hex[v >> 4];
            *dst++ = hex[v & 15];
        }
    } else {
        for (size_t i = 0; i < len; i += 3) {
            unsigned bits = codec_load(src + i) << 16;
            size_t n = len - i < 3 ? len - i : 3;
            if (n > 1) bits |= codec_load(src + i + 1) << 8;
            if (n > 2) bits |= codec_load(src + i + 2);
            for (size_t j = 0; j <= n; j++) {
                int digit = (bits >> (18 - 6 * j)) & 63;
                *dst++ = url && digit >= 62 ? "-_"[digit - 62] : alphabet[digit];
            }
            if (!omit) for (size_t j = n; j < 3; j++) *dst++ = '=';
        }
    }
    *dst = 0;
    return JS_MKPTR(JS_TAG_STRING, str);
}

static const JSCFunctionListEntry uint8_codec_static[] = {
    JS_CFUNC_MAGIC_DEF("fromBase64", 1, uint8_decode, CODEC_BASE64),
    JS_CFUNC_MAGIC_DEF("fromHex", 1, uint8_decode, CODEC_HEX),
};
static const JSCFunctionListEntry uint8_codec_proto[] = {
    JS_CFUNC_MAGIC_DEF("setFromBase64", 1, uint8_decode, CODEC_SET_BASE64),
    JS_CFUNC_MAGIC_DEF("setFromHex", 1, uint8_decode, CODEC_SET_HEX),
    JS_CFUNC_MAGIC_DEF("toBase64", 0, uint8_encode, CODEC_BASE64),
    JS_CFUNC_MAGIC_DEF("toHex", 0, uint8_encode, CODEC_HEX),
};
