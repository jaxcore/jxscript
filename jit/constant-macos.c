#include "constant.h"
#include <libkern/OSCacheControl.h>
#include <pthread.h>
#include <string.h>
#include <sys/mman.h>

#if !defined(__APPLE__) || !defined(__aarch64__) || defined(__arm64e__)
#error "The experimental desktop JIT requires macOS arm64"
#endif

bool jx_jit_emit_constant(int8_t value, JXConstantCode *out)
{
    uint32_t instructions[] = {
        value < 0 ? 0x12800000u | ((uint32_t)~value << 5)
                  : 0x52800000u | ((uint32_t)value << 5),
        0xd65f03c0u, /* ret */
    };
    void *code = mmap(NULL, sizeof(instructions), PROT_READ | PROT_WRITE | PROT_EXEC,
                      MAP_PRIVATE | MAP_ANON | MAP_JIT, -1, 0);
    if (code == MAP_FAILED)
        return false;
    pthread_jit_write_protect_np(0);
    memcpy(code, instructions, sizeof(instructions));
    pthread_jit_write_protect_np(1);
    sys_icache_invalidate(code, sizeof(instructions));
    out->entry = (int32_t (*)(void))code;
    return true;
}

void jx_jit_release_constant(JXConstantCode *code)
{
    munmap((void *)code->entry, 2 * sizeof(uint32_t));
}
