/* Bounded read-only rendering for a suspended debugger. Never dispatch JS. */
typedef struct {
    char *out;
    size_t used, capacity;
    JSObject *ancestors[4];
} JSDebugWriter;

static void preview_text(JSDebugWriter *w, const char *text)
{
    size_t n = strlen(text);
    if (n >= w->capacity - w->used) n = w->capacity - w->used - 1;
    memcpy(w->out + w->used, text, n);
    w->out[w->used += n] = 0;
}

static void preview_value(JSContext *ctx, JSDebugWriter *w, JSValueConst v, unsigned depth)
{
    char buf[64];
    if (JS_IsString(v)) {
        unsigned length = string_rope_get_len(v);
        preview_text(w, "\"");
        for (unsigned i = 0; i < length && i < 96 && w->used + 1 < w->capacity; i++) {
            unsigned c = string_rope_get(v, i);
            if (c < 32 || c >= 127 || c == '"' || c == '\\')
                snprintf(buf, sizeof(buf), "\\u%04x", c);
            else { buf[0] = c; buf[1] = 0; }
            preview_text(w, buf);
        }
        preview_text(w, length > 96 ? "...\"" : "\"");
    } else if (JS_IsObject(v)) {
        JSObject *p = JS_VALUE_GET_OBJ(v);
        int id = p->class_id;
        if (id == JS_CLASS_PROXY) { preview_text(w, "[Proxy]"); return; }
        if (id != JS_CLASS_ARRAY && id != JS_CLASS_OBJECT) {
            const char *name = JS_AtomGetStrRT(ctx->rt, buf, sizeof(buf), ctx->rt->class_array[id].class_name);
            preview_text(w, "["); preview_text(w, name);
            int bytes = -1;
            if (id == JS_CLASS_ARRAY_BUFFER || id == JS_CLASS_SHARED_ARRAY_BUFFER)
                bytes = p->u.array_buffer->byte_length;
            else if (id >= JS_CLASS_UINT8C_ARRAY && id <= JS_CLASS_FLOAT64_ARRAY)
                bytes = p->u.array.count << typed_array_size_log2(id);
            else if (id == JS_CLASS_DATAVIEW && p->u.typed_array) {
                JSTypedArray *view = p->u.typed_array;
                bytes = dataview_is_oob(p) ? 0 : view->track_rab ?
                    view->buffer->u.array_buffer->byte_length - view->offset : view->length;
            }
            if (bytes >= 0) { snprintf(buf, sizeof(buf), " %d bytes", bytes); preview_text(w, buf); }
            preview_text(w, "]");
            return;
        }
        for (unsigned i = 0; i < depth; i++) {
            if (w->ancestors[i] == p) { preview_text(w, "[Circular]"); return; }
        }
        if (depth == 4) { preview_text(w, "..."); return; }
        w->ancestors[depth] = p;
        bool dense = id == JS_CLASS_ARRAY && p->fast_array;
        unsigned count = dense ? p->u.array.count : (unsigned)p->shape->prop_count;
        preview_text(w, dense ? "[" : "{");
        unsigned shown = 0;
        for (unsigned i = 0; i < count && i < 16 && w->used + 1 < w->capacity; i++) {
            JSShapeProperty *prop = dense ? NULL : &p->shape->prop[i];
            if (prop && (!prop->atom || !(prop->flags & JS_PROP_ENUMERABLE))) continue;
            if (prop && !__JS_AtomIsTaggedInt(prop->atom) &&
                ctx->rt->atom_array[prop->atom]->atom_type != JS_ATOM_TYPE_STRING) continue;
            if (shown++) preview_text(w, ", ");
            if (prop) {
                if (__JS_AtomIsTaggedInt(prop->atom)) {
                    snprintf(buf, sizeof(buf), "%u", __JS_AtomToUInt32(prop->atom));
                    preview_text(w, buf);
                } else {
                    JSValue key = JS_MKPTR(JS_TAG_STRING, ctx->rt->atom_array[prop->atom]);
                    preview_value(ctx, w, key, depth + 1);
                }
                preview_text(w, ": ");
            }
            if (prop && (prop->flags & JS_PROP_TMASK)) preview_text(w, "[Accessor]");
            else preview_value(ctx, w, dense ? p->u.array.u.values[i] : p->prop[i].u.value, depth + 1);
        }
        uint32_t length = count;
        if (dense) JS_ToUint32(ctx, &length, p->prop[0].u.value);
        if (count > 16 || length > count)
            preview_text(w, shown ? ", ..." : "...");
        preview_text(w, dense ? "]" : "}");
    } else if (JS_IsNumber(v)) {
        double n;
        JS_ToFloat64(ctx, &n, v);
        snprintf(buf, sizeof(buf), "%.17g", n); preview_text(w, buf);
    } else {
        preview_text(w, JS_IsNull(v) ? "null" : JS_IsUndefined(v) ? "undefined" :
            JS_IsBool(v) ? (JS_VALUE_GET_BOOL(v) ? "true" : "false") :
            JS_IsBigInt(v) ? "[BigInt]" : "[Symbol]");
    }
}

void JS_DebugPreview(JSContext *ctx, JSValueConst value, char *out, size_t capacity)
{
    if (!capacity) return;
    JSDebugWriter writer = {.out = out, .capacity = capacity};
    out[0] = 0;
    preview_value(ctx, &writer, value, 0);
    if (capacity >= 4 && writer.used == capacity - 1) memcpy(out + capacity - 4, "...", 4);
}
