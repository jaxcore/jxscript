#ifndef JXSCRIPT_JIT_CONSTANT_H
#define JXSCRIPT_JIT_CONSTANT_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t (*entry)(void);
} JXConstantCode;

bool jx_jit_emit_constant(int8_t value, JXConstantCode *out);
#ifdef ESP_PLATFORM
int32_t jx_jit_call_constant(const JXConstantCode *code);
#else
static inline int32_t jx_jit_call_constant(const JXConstantCode *code)
{
    return code->entry();
}
#endif
void jx_jit_release_constant(JXConstantCode *code);

#endif
