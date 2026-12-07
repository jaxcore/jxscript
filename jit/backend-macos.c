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
    bool is_constant = out->kind == JX_JIT_CONSTANT;
    const uint32_t *instructions = is_constant ? constant : sum_loop;
    size_t size = is_constant ? sizeof(constant) : sizeof(sum_loop);
    void *code = mmap(NULL, size, PROT_READ | PROT_WRITE | PROT_EXEC,
                      MAP_PRIVATE | MAP_ANON | MAP_JIT, -1, 0);
    if (code == MAP_FAILED)
        return false;
    pthread_jit_write_protect_np(0);
    memcpy(code, instructions, size);
    pthread_jit_write_protect_np(1);
    sys_icache_invalidate(code, size);
    out->entry = (int32_t (*)(int32_t, int32_t, int32_t))code;
    return true;
}

void jx_jit_release(JXJitCode *code)
{
    munmap((void *)code->entry, code->kind == JX_JIT_CONSTANT ? 2 * sizeof(uint32_t) : sizeof(sum_loop));
}
