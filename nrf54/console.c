#include "console.h"
#include <string.h>

/* Per-context callback data allows independent consoles in different VMs. */
static JSValue write_line(JSContext *ctx, JSValueConst self, int argc,
                          JSValueConst *argv, int magic, void *opaque) {
    const jx_console_sink *sink = opaque;
    char message[256];
    size_t used = 0;
    for (int i = 0; i < argc && used < sizeof(message) - 1; ++i) {
        const char *text = JS_ToCString(ctx, argv[i]);
        if (!text) return JS_EXCEPTION;
        if (i) message[used++] = ' ';
        size_t count = strlen(text);
        if (count > sizeof(message) - 1 - used) count = sizeof(message) - 1 - used;
        memcpy(message + used, text, count);
        used += count;
        JS_FreeCString(ctx, text);
    }
    message[used] = 0;
    sink->line(message);
    return JS_UNDEFINED;
}

int jx_console_install(JSContext *ctx, jx_console_sink *sink) {
    if (!sink || !sink->line) return -1;
    JSValue global = JS_GetGlobalObject(ctx);
    JSValue jaxcore = JS_GetPropertyStr(ctx, global, "jaxcore");
    if (JS_IsUndefined(jaxcore)) jaxcore = JS_NewObject(ctx);
    JSValue console = JS_NewObject(ctx);
    int rc = -1;
    if (JS_IsObject(jaxcore) && JS_IsObject(console)) {
        JSValue log = JS_NewCClosure(ctx, write_line, "log", NULL, 1, 0, sink);
        if (!JS_IsException(log) && JS_SetPropertyStr(ctx, console, "log", log) >= 0 &&
            JS_SetPropertyStr(ctx, jaxcore, "console", JS_DupValue(ctx, console)) >= 0 &&
            JS_SetPropertyStr(ctx, global, "jaxcore", JS_DupValue(ctx, jaxcore)) >= 0)
            rc = JS_SetPropertyStr(ctx, global, "console", JS_DupValue(ctx, console));
    }
    JS_FreeValue(ctx, console);
    JS_FreeValue(ctx, jaxcore);
    JS_FreeValue(ctx, global);
    return rc < 0 ? -1 : 0;
}
