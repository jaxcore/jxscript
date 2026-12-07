#include "backend.h"
#include <libkern/OSCacheControl.h>
#include <pthread.h>
#include <string.h>
#include <sys/mman.h>

#if !defined(__APPLE__) || !defined(__aarch64__) || defined(__arm64e__)
#error "The experimental desktop JIT requires macOS arm64"
#endif

static const uint32_t sum_loop[] = {
    0x0b010000, /* add w0,w0,w1 */
    0x11000421, /* add w1,w1,#1 */
    0x6b02003f, /* cmp w1,w2 */
    0x54ffffab, /* b.lt back to add */
    0xd65f03c0, /* ret */
};

bool jx_jit_emit(JXJitCode *out)
{
    int value = out->literal;
    uint32_t constant[] = {
        value < 0 ? 0x12800000u | ((uint32_t)~value << 5)
                  : 0x52800000u | ((uint32_t)value << 5),
        0xd65f03c0u, /* ret */
    };
    static const uint32_t field[] = {0xb9800000, 0xd65f03c0}; /* ldrsw x0,[x0]; ret */
    static const uint32_t fields_add[] = {
        0xb9800000, 0xb9800021, /* sign-extend each int32 field */
        0x8b010000, 0xd65f03c0, /* add x0,x0,x1; ret */
    };
    /* x0 = little-endian code units, x1 = uninitialized JSValue slots,
       w2 = positive length, x3 = input stride (1 or 2). */
    static const uint32_t latin1[] = {
        0x39400004, /* ldrb w4, [x0] */
        0x8b030000, /* add x0, x0, x3 */
        0xa8817c24, /* stp x4, xzr, [x1], #16 */
        0x71000442, /* subs w2, w2, #1 */
        0x54ffff81, /* b.ne loop */
        0xd65f03c0, /* ret */
    };
    const uint32_t *instructions = sum_loop;
    size_t size = sizeof(sum_loop);
    switch (out->kind) {
    case JX_JIT_CONSTANT: instructions = constant; size = sizeof(constant); break;
    case JX_JIT_FIELD: instructions = field; size = sizeof(field); break;
    case JX_JIT_LATIN1: instructions = latin1; size = sizeof(latin1); break;
    case JX_JIT_METHOD:
    case JX_JIT_FIELD_ADD: instructions = fields_add; size = sizeof(fields_add); break;
    default: break;
    }
    void *code = mmap(NULL, size, PROT_READ | PROT_WRITE | PROT_EXEC,
                      MAP_PRIVATE | MAP_ANON | MAP_JIT, -1, 0);
    if (code == MAP_FAILED)
        return false;
    pthread_jit_write_protect_np(0);
    memcpy(code, instructions, size);
    pthread_jit_write_protect_np(1);
    sys_icache_invalidate(code, size);
    out->entry = code;
    out->size = size;
    return true;
}

void jx_jit_release(JXJitCode *code)
{
    munmap(code->entry, code->size);
}
