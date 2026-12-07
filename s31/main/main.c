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

static int stop_after_native_entry(JSRuntime *rt, void *opaque)
{
    return JS_GetJITStats(rt).native_entries > *(uint64_t *)opaque;
}

static int run_sum_jit_test(JSContext *ctx)
{
    static const char cases[] =
        "(() => {"
        "function sumTo(n) { let s=0; for(let i=0;i<n;i++) s+=i; return s; }"
        "function fixed() { let s=0; for(let i=0;i<64;++i) s+=i; return s; }"
        "let calls=0; const bound={valueOf(){calls++;return 3;}};"
        "return sumTo(100)===4950 && fixed()===2016 && sumTo(65536)===2147450880"
        " && sumTo(65537)===2147516416 && sumTo(100000)===4999950000"
        " && sumTo(bound)===3 && calls===4 && sumTo('10')===45"
        " && sumTo(-1)===0 && sumTo()===0 && sumTo(3.5)===6; })()";
    static const char interrupt_case[] =
        "(function sumTo(n){let s=0;for(let i=0;i<n;i++)s+=i;return s;})(65536)";
    JSRuntime *rt = JS_GetRuntime(ctx);
    JSJITStats before = JS_GetJITStats(rt);
    JSValue result = JS_Eval(ctx, cases, sizeof(cases) - 1, "sum-tests.js", JS_EVAL_TYPE_GLOBAL);
    if (JS_IsException(result))
        return -1;
    bool correct = JS_ToBool(ctx, result) == 1;
    JS_FreeValue(ctx, result);
    JSJITStats after = JS_GetJITStats(rt);
    if (!correct || after.compilations - before.compilations != 2 ||
        after.native_entries == before.native_entries)
        goto fail;

    JS_SetInterruptHandler(rt, stop_after_native_entry, &after.native_entries);
    result = JS_Eval(ctx, interrupt_case, sizeof(interrupt_case) - 1,
                     "sum-interrupt.js", JS_EVAL_TYPE_GLOBAL);
    JS_SetInterruptHandler(rt, NULL, NULL);
    bool interrupted = JS_IsException(result);
    if (interrupted) {
        JSValue error = JS_GetException(ctx);
        interrupted = JS_IsUncatchableError(error);
        JS_FreeValue(ctx, error);
    }
    JS_FreeValue(ctx, result);
    JS_RunGC(rt);
    JSJITStats final = JS_GetJITStats(rt);
    if (interrupted && final.native_entries > after.native_entries &&
        final.live_mappings == before.live_mappings) {
        puts("sumTo JIT PASS: bounds, overflow, coercion, interrupt and cleanup");
        return 0;
    }
fail:
    JS_ThrowInternalError(ctx, "sumTo JIT smoke test failed");
    return -1;
}

static int run_property_jit_test(JSContext *ctx)
{
    static const char script[] =
        "(() => {"
        "const point={x:17,y:25};"
        "function read(o){return o.x;} function pair(){return point.x+point.y;}"
        "if(read(point)!==17 || pair()!==42) return false;"
        "point.x=-7; if(pair()!==18 || read({other:1,x:-9})!==-9) return false;"
        "point.x=point.y=2147483647; if(pair()!==4294967294) return false;"
        "point.x=point.y=(-2147483648|0); if(pair()!==-4294967296) return false;"
        "delete point.x; if(read(point)!==undefined) return false;"
        "point.x='a'; point.y=3; return pair()==='a3';"
        "})()";
    JSRuntime *rt = JS_GetRuntime(ctx);
    JSJITStats before = JS_GetJITStats(rt);
    JSValue result = JS_Eval(ctx, script, sizeof(script) - 1, "jit-properties.js", JS_EVAL_TYPE_GLOBAL);
    if (JS_IsException(result))
        return -1;
    bool correct = JS_ToBool(ctx, result) == 1;
    JS_FreeValue(ctx, result);
    JS_RunGC(rt);
    JSJITStats after = JS_GetJITStats(rt);
    if (!correct || after.native_entries - before.native_entries != 6 ||
        after.live_mappings != before.live_mappings) {
        JS_ThrowInternalError(ctx, "property JIT correct=%d entries=%" PRIu64 " live=%u/%u",
                              correct, after.native_entries - before.native_entries,
                              after.live_mappings, before.live_mappings);
        return -1;
    }
    puts("property JIT PASS: own fields, mutation, overflow and interpreter fallback");
    return 0;
}

static int run_method_jit_test(JSContext *ctx)
{
    static const char script[] =
        "{ let p={x:17,y:25,total(){return this.x+this.y;}};"
        "const call=()=>p.total(); let ok=call()===42;"
        "p.x=p.y=2147483647; ok=ok && call()===4294967294;"
        "p.total=function(){return this.x-this.y;}; ok=ok && call()===0;"
        "let reads=0; const sum=function(){return this.x+this.y;};"
        "p={x:7,y:9,get total(){reads++; return sum;}};"
        "ok && call()===16 && reads===1; }";
    JSRuntime *rt = JS_GetRuntime(ctx);
    JSJITStats before = JS_GetJITStats(rt);
    JSValue result = JS_Eval(ctx, script, sizeof(script) - 1, "jit-methods.js", JS_EVAL_TYPE_GLOBAL);
    if (JS_IsException(result))
        return -1;
    bool correct = JS_ToBool(ctx, result) == 1;
    JS_FreeValue(ctx, result);
    JS_RunGC(rt);
    JSJITStats after = JS_GetJITStats(rt);
    if (!correct || after.compilations - before.compilations != 1 ||
        after.native_entries - before.native_entries != 2 ||
        after.live_mappings != before.live_mappings) {
        JS_ThrowInternalError(ctx, "method JIT correct=%d entries=%" PRIu64 " live=%u/%u",
                              correct, after.native_entries - before.native_entries,
                              after.live_mappings, before.live_mappings);
        return -1;
    }
    puts("method JIT PASS: wide sum, replacement, getter and cleanup");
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
        if (status == 0)
            status = run_sum_jit_test(ctx);
        if (status == 0)
            status = run_property_jit_test(ctx);
        if (status == 0)
            status = run_method_jit_test(ctx);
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
