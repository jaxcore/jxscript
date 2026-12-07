#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct jx_vm jx_vm;
typedef void (*jx_log_fn)(const char *message);
jx_vm *jx_vm_create(size_t heap_limit,size_t stack_limit,jx_log_fn log);
int jx_vm_eval(jx_vm *,const char *source);
int jx_vm_jobs(jx_vm *,unsigned max_jobs);
size_t jx_vm_peak(jx_vm *);
void jx_vm_destroy(jx_vm *);
// Implemented by the host; monotonic time, not wall-clock time.
uint64_t jx_qjs_clock_us(void);
#ifdef __cplusplus
}
#endif
