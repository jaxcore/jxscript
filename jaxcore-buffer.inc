// Native codecs for builtin-jaxcore-buffer.js. Its private callbacks receive
// normalized encoding names. ArrayBuffers and strings use the runtime allocator.
static int jx_base64_digit(int c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+' || c == '-') return 62;
    if (c == '/' || c == '_') return 63;
    return -1;
}

static int jx_hex_digit(int c)
{
    if (c >= '0' && c <= '9') return c - '0';
    c |= 32;
    return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

static JSValue jx_buffer_parse(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    // utf8, latin1, hex, base64 each start with a distinct ASCII byte.
    int mode = string_get(JS_VALUE_GET_STRING(argv[1]), 0);
    bool length_only = JS_ToBool(ctx, argv[2]);
    if (mode == 'u') {
        size_t len;
        const char *src = JS_ToCStringLen(ctx, &len, argv[0]);
        if (!src) return JS_EXCEPTION;
        JSValue result = length_only ? JS_NewInt64(ctx, len)
                                     : JS_NewArrayBufferCopy(ctx, (const uint8_t *)src, len);
        JS_FreeCString(ctx, src);
        return result;
    }
    JSValue flat = JS_ToString(ctx, argv[0]);
    if (JS_IsException(flat)) return JS_EXCEPTION;
    JSString *src = JS_VALUE_GET_STRING(flat);
    size_t len = src->len, end = len;
    if (mode == 'h') {
        end = 0;
        while (end < len && jx_hex_digit(string_get(src, end)) >= 0) end++;
        len = end / 2;
    } else if (mode == 'b') {
        size_t digits = 0;
        for (end = 0; end < src->len; end++) {
            int c = string_get(src, end);
            if (c == '=') break;
            digits += jx_base64_digit(c) >= 0;
        }
        len = digits * 3 / 4;
    }
    JSValue result = length_only ? JS_NewInt64(ctx, len)
                                 : js_array_buffer_constructor1(ctx, JS_UNDEFINED, len, NULL);
    if (!length_only && !JS_IsException(result) && len) {
        uint8_t *dest = JS_VALUE_GET_OBJ(result)->u.array_buffer->data;
        if (mode == 'h') {
            for (size_t i = 0; i < len; i++)
                dest[i] = jx_hex_digit(string_get(src, 2*i)) * 16 + jx_hex_digit(string_get(src, 2*i+1));
        } else if (mode == 'b') {
            unsigned bits = 0, pending = 0;
            for (size_t i = 0; i < end; i++) {
                int value = jx_base64_digit(string_get(src, i));
                if (value < 0) continue;
                bits = (bits << 6) | value;
                pending += 6;
                if (pending >= 8) { pending -= 8; *dest++ = bits >> pending; }
            }
        } else {
            for (size_t i = 0; i < len; i++) dest[i] = string_get(src, i);
        }
    }
    JS_FreeValue(ctx, flat);
    return result;
}

static JSValue jx_buffer_format(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
    int mode = string_get(JS_VALUE_GET_STRING(argv[1]), 0);
    size_t len;
    uint8_t *src = JS_GetUint8Array(ctx, &len, argv[0]);
    if (!src && JS_HasException(ctx)) return JS_EXCEPTION;
    if (!len) return js_empty_string(ctx->rt);
    uint64_t size = len;
    if (mode == 'h') size *= 2;
    if (mode == 'b') size = (size + 2) / 3 * 4;
    if (size > JS_STRING_LEN_MAX) return JS_ThrowRangeError(ctx, "invalid string length");
    if (mode == 'l') return js_new_string8_len(ctx, (const char *)src, len);
    if (mode == 'u') {
        StringBuffer text;
        string_buffer_init(ctx, &text, len);
        for (size_t i = 0; i < len;) {
            unsigned first = src[i++], c = first;
            if (first >= 128) {
                int count = first < 224 ? 1 : first < 240 ? 2 : 3;
                int low = first == 224 ? 160 : first == 240 ? 144 : 128;
                int high = first == 237 ? 159 : first == 244 ? 143 : 191;
                c = first & (127 >> (count + 1));
                if (first >= 194 && first <= 244) {
                    while (count && i < len && src[i] >= low && src[i] <= high) {
                        c = (c << 6) | (src[i++] & 63);
                        count--; low = 128; high = 191;
                    }
                }
                if (count) c = 0xfffd;
            }
            if (string_buffer_putc(&text, c)) break;
        }
        return string_buffer_end(&text);
    }
    JSString *str = js_alloc_string(ctx, size, 0);
    if (!str) return JS_EXCEPTION;
    uint8_t *out = str8(str);
    if (mode == 'h') {
        static const char hex[] = "0123456789abcdef";
        for (size_t i = 0; i < len; i++) {
            *out++ = hex[src[i] >> 4];
            *out++ = hex[src[i] & 15];
        }
    } else {
        static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        for (size_t i = 0; i < len; i += 3) {
            unsigned bits = src[i] << 16;
            if (i+1 < len) bits |= src[i+1] << 8;
            if (i+2 < len) bits |= src[i+2];
            *out++ = alphabet[bits >> 18];
            *out++ = alphabet[(bits >> 12) & 63];
            *out++ = i+1 < len ? alphabet[(bits >> 6) & 63] : '=';
            *out++ = i+2 < len ? alphabet[bits & 63] : '=';
        }
    }
    *out = 0;
    return JS_MKPTR(JS_TAG_STRING, str);
}
