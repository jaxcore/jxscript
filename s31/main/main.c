#include <stdint.h>
#include <stdio.h>

#include "quickjs.h"

static JSValue native_add(JSContext *ctx, JSValueConst this_val,
                          int argc, JSValueConst *argv)
{
    (void)this_val;
    int32_t left, right;
    if (argc != 2) {
        return JS_ThrowTypeError(ctx, "nativeAdd expects two arguments");
    }
    if (JS_ToInt32(ctx, &left, argv[0]) || JS_ToInt32(ctx, &right, argv[1])) {
        return JS_EXCEPTION;
    }
    return JS_NewInt64(ctx, (int64_t)left + right);
}

static int run_smoke_test(JSContext *ctx)
{
    JSValue global = JS_GetGlobalObject(ctx);
    int installed = JS_SetPropertyStr(ctx, global, "nativeAdd",
                                      JS_NewCFunction(ctx, native_add, "nativeAdd", 2));
    JS_FreeValue(ctx, global);
    if (installed < 0) {
        return -1;
    }

    static const char script[] = "nativeAdd(20, 21) + 1";
    JSValue value = JS_Eval(ctx, script, sizeof(script) - 1, "smoke.js", JS_EVAL_TYPE_GLOBAL);
    int32_t result;
    int status = JS_IsException(value) ? -1 : JS_ToInt32(ctx, &result, value);
    JS_FreeValue(ctx, value);
    if (status == 0) {
        printf("QuickJS-NG smoke test %s: expected 42, got %ld\n",
               result == 42 ? "PASS" : "FAIL", (long)result);
    }
    return status;
}

void app_main(void)
{
    JSRuntime *runtime = JS_NewRuntime();
    if (!runtime) {
        puts("QuickJS-NG smoke test FAIL: runtime allocation");
        return;
    }

    JS_SetMaxStackSize(runtime, 8 * 1024);
    JSContext *ctx = JS_NewContext(runtime);
    if (ctx) {
        if (run_smoke_test(ctx) < 0) {
            JSValue exception = JS_GetException(ctx);
            const char *message = JS_ToCString(ctx, exception);
            printf("QuickJS-NG smoke test FAIL: %s\n", message ? message : "JavaScript exception");
            if (message) {
                JS_FreeCString(ctx, message);
            }
            JS_FreeValue(ctx, exception);
        }
        JS_FreeContext(ctx);
    } else {
        puts("QuickJS-NG smoke test FAIL: context allocation");
    }
    JS_FreeRuntime(runtime);
}
