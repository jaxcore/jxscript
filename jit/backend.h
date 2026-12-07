#ifndef JXSCRIPT_JIT_BACKEND_H
#define JXSCRIPT_JIT_BACKEND_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { JX_JIT_CONSTANT, JX_JIT_SUM_ARG, JX_JIT_SUM_LITERAL } JXJitKind;
typedef struct {
    int32_t (*entry)(int32_t sum, int32_t index, int32_t end);
    JXJitKind kind;
    int8_t literal;
} JXJitCode;

/* A sum entry executes [index, end), with index < end and no int32 overflow. */
bool jx_jit_emit(JXJitCode *code);
#ifdef ESP_PLATFORM
int32_t jx_jit_call(const JXJitCode *code, int32_t sum, int32_t index, int32_t end);
#else
static inline int32_t jx_jit_call(const JXJitCode *code, int32_t sum, int32_t index, int32_t end)
{
    return code->entry(sum, index, end);
}
#endif
void jx_jit_release(JXJitCode *code);

#endif
