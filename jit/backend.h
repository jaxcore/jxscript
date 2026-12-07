#ifndef JXSCRIPT_JIT_BACKEND_H
#define JXSCRIPT_JIT_BACKEND_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { JX_JIT_CONSTANT, JX_JIT_SUM_ARG, JX_JIT_SUM_LITERAL, JX_JIT_FIELD, JX_JIT_FIELD_ADD, JX_JIT_METHOD, JX_JIT_LATIN1 } JXJitKind;
typedef struct {
    void *entry;
    uint8_t size;
    JXJitKind kind;
    int8_t literal;
} JXJitCode;

/* A sum entry executes [index, end), with index < end and no int32 overflow. */
typedef int32_t (*JXIntEntry)(int32_t, int32_t, int32_t);
typedef int64_t (*JXFieldEntry)(const void *, const void *);

typedef void (*JXEncodeEntry)(const void *, void *, uint32_t, uintptr_t);

bool jx_jit_emit(JXJitCode *code);
#ifdef ESP_PLATFORM
int32_t jx_jit_call(const JXJitCode *code, int32_t sum, int32_t index, int32_t end);
int64_t jx_jit_read(const JXJitCode *code, const void *first, const void *second);
void jx_jit_encode(const JXJitCode *code, const void *src, void *dst, uint32_t count, uintptr_t stride);
#else
static inline void jx_jit_encode(const JXJitCode *code, const void *src, void *dst,
                                 uint32_t count, uintptr_t stride)
{
    ((JXEncodeEntry)code->entry)(src, dst, count, stride);
}
static inline int32_t jx_jit_call(const JXJitCode *code, int32_t sum, int32_t index, int32_t end)
{
    return ((JXIntEntry)code->entry)(sum, index, end);
}
static inline int64_t jx_jit_read(const JXJitCode *code, const void *first, const void *second)
{
    return ((JXFieldEntry)code->entry)(first, second);
}
#endif
void jx_jit_release(JXJitCode *code);

#endif
