/* One operation is one JavaScript kernel call. Both targets execute the same
   batch in JavaScript to keep host calls and console I/O out of the hot loop. */
#include "quickjs.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#ifdef ESP_PLATFORM
#include "esp_timer.h"
#define TARGET "s31"
#define BATCH_SCALE 1
static int64_t now_us(void) { return esp_timer_get_time(); }
#else
#include <time.h>
#define TARGET "desktop"
#define BATCH_SCALE 32
static int64_t now_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}
#endif

static const struct workload {
    const char *name, *source;
    int count, expected;
} cases[] = {
    {"constant-call", "(function kernel() { return 42; })", 32000, 42},
    {"sum-64", "(function kernel() { let s = 0; for (let i = 0; i < 64; ++i) s += i; return s; })", 2000, 2016},
    {"property-read", "(() => { const point = {x:17, y:25}; return function kernel() { return point.x + point.y; }; })()", 32000, 42},
    {"method-call", "(() => { const point = {x:17, y:25, total() { return this.x + this.y; }}; return function kernel() { return point.total(); }; })()", 32000, 42},
    {"latin1-encode",
     "(() => { const header = 'HTTP/1.1 200 OK\\r\\ncontent-type: text/plain\\r\\n"
     "content-length: 12\\r\\nconnection: close\\r\\n\\r\\n';"
     "function encode(str, out) { for (let i=0; i<str.length; i++) out[i]=str.charCodeAt(i)&255; return out; }"
     "const expected = Array.from(header, c => c.charCodeAt(0)); let index=0;"
     "return function kernel() { const out=encode(header,new Array(header.length));"
     "const bytes=new Uint8Array(out.length); bytes.set(out);"
     "const ok=bytes[index]===expected[index]; index=(index+1)%header.length; return +ok; }; })()",
     2000, 1},
};

static JSValue eval(JSContext *ctx, const char *source)
{
    return JS_Eval(ctx, source, strlen(source), "jit-benchmark.js", JS_EVAL_TYPE_GLOBAL);
}

static int batch(JSContext *ctx, JSValue batch_fn, JSValue kernel, int count,
                 int expected, int64_t *elapsed)
{
    JSValue args[] = {kernel, JS_NewInt32(ctx, count)};
    int64_t start = now_us();
    JSValue result = JS_Call(ctx, batch_fn, JS_UNDEFINED, 2, args);
    *elapsed = now_us() - start;
    int32_t checksum;
    int ok = !JS_IsException(result) && JS_ToInt32(ctx, &checksum, result) == 0 &&
             checksum == count * expected;
    JS_FreeValue(ctx, result);
    JS_FreeValue(ctx, args[1]);
    return ok;
}

static int measure(JSContext *ctx, const struct workload *w)
{
    JSValue kernel = eval(ctx, w->source);
    JSValue loop = eval(ctx, "(function batch(fn, n) { let s = 0; for (let i = 0; i < n; ++i) s += fn(); return s; })");
    int64_t first, elapsed;
    int n = BATCH_SCALE * w->count;
    int ok = !JS_IsException(kernel) && !JS_IsException(loop) &&
             batch(ctx, loop, kernel, 1, w->expected, &first) &&
             batch(ctx, loop, kernel, n, w->expected, &elapsed);
    for (int trial = 0; ok && trial < 5; ++trial) {
#ifdef JXSCRIPT_ENABLE_JIT
        JSJITStats before = JS_GetJITStats(JS_GetRuntime(ctx));
#endif
        ok = batch(ctx, loop, kernel, n, w->expected, &elapsed) && elapsed > 0;
        if (!ok)
            break;
#ifdef JXSCRIPT_ENABLE_JIT
        const char *mode = "on";
        uint64_t entries = JS_GetJITStats(JS_GetRuntime(ctx)).native_entries - before.native_entries;
        /* Require native execution in the workloads whose speedups we report. */
        if (entries < (uint64_t)n) {
            printf("JXBENCH ERROR: %s native entry count below operation count\n", w->name);
            ok = 0;
            break;
        }
#else
        const char *mode = "off";
        uint64_t entries = 0;
#endif
        printf("JXBENCH %s %s %s %d %d %" PRId64 " %" PRId64 " %" PRIu64 "\n",
               TARGET, mode, w->name, trial, n, elapsed, first, entries);
    }
    JS_FreeValue(ctx, loop);
    JS_FreeValue(ctx, kernel);
    return ok;
}

static int run_benchmark(void)
{
    JSRuntime *rt = JS_NewRuntime();
    if (!rt)
        return 1;
    JSContext *ctx = JS_NewContext(rt);
    int ok = ctx != NULL;
    for (size_t i = 0; ok && i < sizeof(cases)/sizeof(cases[0]); ++i)
        ok = measure(ctx, &cases[i]);
    if (!ok)
        puts("JXBENCH ERROR: initialization, timer or workload check failed");
    if (ctx)
        JS_FreeContext(ctx);
    JS_FreeRuntime(rt);
    return !ok;
}

#ifdef ESP_PLATFORM
void app_main(void) { run_benchmark(); }
#else
int main(void) { return run_benchmark(); }
#endif
