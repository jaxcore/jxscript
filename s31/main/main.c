#include <inttypes.h>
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

#ifdef JXSCRIPT_ENABLE_JIT
static int run_constant_jit_test(JSContext *ctx)
{
    static const char script[] =
        "(() => {"
        "function answer() { return 42; }"
        "function lower() { return -128; }"
        "function upper() { return 127; }"
        "function increment(n) { return n + 1; }"
        "return answer() === 42 && answer() === 42 && lower() === -128"
        " && upper() === 127 && increment(41) === 42;"
        "})()";
    JSRuntime *rt = JS_GetRuntime(ctx);
    JSJITStats before = JS_GetJITStats(rt);
    JSValue value = JS_Eval(ctx, script, sizeof(script) - 1, "jit-smoke.js", JS_EVAL_TYPE_GLOBAL);
    if (JS_IsException(value))
        return -1;
    bool correct = JS_ToBool(ctx, value) == 1;
    JS_FreeValue(ctx, value);
    JS_RunGC(rt);
    JSJITStats after = JS_GetJITStats(rt);
    uint64_t compiled = after.compilations - before.compilations;
    uint64_t entries = after.native_entries - before.native_entries;
    if (!correct || compiled != 3 || entries != 4 || after.live_mappings != before.live_mappings) {
        JS_ThrowInternalError(ctx, "S31 constant JIT: correct=%d compiled=%" PRIu64
                              " native_entries=%" PRIu64 " live_mappings=%u",
                              correct, compiled, entries, after.live_mappings);
        return -1;
    }
    printf("S31 constant JIT PASS: compiled=3 native_entries=4 live_mappings=%u\n",
           after.live_mappings);
    return 0;
}
#endif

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
        int status = run_smoke_test(ctx);
#ifdef JXSCRIPT_ENABLE_JIT
        /* The second run reuses slots released by the first. */
        for (int pass = 0; status == 0 && pass < 2; pass++)
            status = run_constant_jit_test(ctx);
#endif
        if (status < 0) {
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
