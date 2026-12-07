#include "quickjs.h"
#include "jaxcore_smoke.h"
#include "smoke_sources.h"
#include "console.h"
#include "smoke_config.h"
#if JX_SMOKE_IO
#include "patch-browser.h"
#ifdef ARDUINO
extern const jx_patch_gpio_backend *jx_nrf54_io_backend(void);
#else
#include "patch-simulator.h"
#endif
#endif
#include <string.h>

static int eval(JSContext *ctx, const char *source, const char *name) {
    JSValue result = JS_Eval(ctx, source, strlen(source), name, JS_EVAL_TYPE_GLOBAL);
    int failed = JS_IsException(result);
    JS_FreeValue(ctx, result);
    return failed;
}

int jaxcore_smoke(void (*report)(const char *)) {
    JSRuntime *rt = JS_NewRuntime();
    if (!rt) return 1;
    JS_SetMemoryLimit(rt, 192 * 1024);
    JS_SetMaxStackSize(rt, 16 * 1024);
    JSContext *ctx = JS_NewContext(rt);
    if (!ctx) {
        JS_FreeRuntime(rt);
        return 1;
    }
#if JX_SMOKE_IO
#ifdef ARDUINO
    const jx_patch_gpio_backend *io = jx_nrf54_io_backend();
#else
    jx_patch_simulator_enable(1);
    const jx_patch_gpio_backend *io = jx_patch_simulator_backend();
#endif
#endif
    jx_console_sink sink = {report};
    int failed = jx_console_install(ctx, &sink) < 0;
#if JX_SMOKE_IO
    if (!failed) failed = jx_patch_browser_install(ctx, "firmware:bringup", io) < 0;
#endif
    for (size_t i = 0; !failed && i < sizeof(scripts) / sizeof(scripts[0]); ++i) {
        failed = eval(ctx, scripts[i].source, scripts[i].name);
        if (failed) {
            report(scripts[i].name);
            break;
        }
    }
    for (int i = 0; !failed && i < 16 && JS_IsJobPending(rt); ++i) {
        JSContext *job_ctx;
        failed = JS_ExecutePendingJob(rt, &job_ctx) < 0;
    }
    if (!failed)
        failed = eval(ctx, "if (answer !== 42) throw Error('async Interface result');",
                      "check-result.js") || JS_IsJobPending(rt);
    if (failed && JS_HasException(ctx)) {
        JSValue exception = JS_GetException(ctx);
        const char *message = JS_ToCString(ctx, exception);
        if (message) report(message);
        JS_FreeCString(ctx, message);
        JS_FreeValue(ctx, exception);
    }
#if JX_SMOKE_IO
    jx_patch_browser_disconnect(ctx);
#endif
    JS_FreeContext(ctx);
    JS_FreeRuntime(rt);
    return failed;
}
