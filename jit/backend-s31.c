#include "backend.h"
#include "freertos/FreeRTOS.h"
#include "soc/soc.h"
#include "sdkconfig.h"

#if !CONFIG_IDF_TARGET_ESP32S31 || __riscv_xlen != 32
#error "The S31 JIT requires the ESP32-S31 RV32 target"
#endif
#if !CONFIG_ULP_COPROC_ENABLED || !CONFIG_ESP_SYSTEM_MEMPROT_PMP_LP_CORE_RESERVE_MEM_EXEC
#error "The S31 JIT requires dedicated LP RAM reserved for HP execution"
#endif

/* The host dedicates the LP reservation to JXScript and runs no LP program.
   IDF reserves this range below .rtc.text. Constants use one slot and loops use two adjacent slots. */
enum { SLOT_COUNT = 14, WORDS_PER_SLOT = 2 };
_Static_assert(CONFIG_ULP_COPROC_RESERVE_MEM >= CONFIG_ULP_SHARED_MEM +
               SLOT_COUNT * WORDS_PER_SLOT * sizeof(uint32_t),
               "LP RAM reservation too small");
static portMUX_TYPE slot_lock = portMUX_INITIALIZER_UNLOCKED;
static bool in_use[SLOT_COUNT];

static volatile uint32_t *slot_address(unsigned slot)
{
    return (volatile uint32_t *)SOC_RTC_IRAM_LOW + slot * WORDS_PER_SLOT;
}

bool jx_jit_emit(JXJitCode *out)
{
    uint32_t immediate = (uint32_t)(int32_t)out->literal & 0xfffu;
    const uint32_t constant[] = {(immediate << 20) | 0x513u, 0x00008067};
    static const uint32_t loop[] = {
        0x00b50533, 0x00158593, 0xfec5cce3, 0x00008067 /* add; increment; blt; ret */
    };
    static const uint32_t field[] = {
        0x00052503, 0x41f55593, 0x00008067 /* lw a0,0(a0); sign-extend into a1; ret */
    };
    static const uint32_t fields_add[] = {
        0x00052283, 0x0005a303, /* load the two signed words into t0 and t1 */
        0x00628533, 0x005535b3, /* add into a0; unsigned carry into a1 */
        0x41f2d293, 0x41f35313, /* sign words for t0 and t1 */
        0x005585b3, 0x006585b3, /* add sign words to carry for the high result */
        0x00008067,             /* ret with int64 result in a1:a0 */
    };
    static const uint32_t latin1[] = {
        0x00054283, 0x00d50533, /* lbu t0,0(a0); add a0,a0,a3 (input stride) */
        0x0055a023, 0x0005a223, /* sw t0,0(a1); sw zero,4(a1) (integer tag) */
        0x00858593, 0xfff60613, /* addi a1,a1,8; addi a2,a2,-1 */
        0xfe0614e3, 0x00008067, /* bnez a2,loop; ret */
    };
    const uint32_t *instructions = loop;
    size_t size = sizeof(loop);
    switch (out->kind) {
    case JX_JIT_CONSTANT: instructions = constant; size = sizeof(constant); break;
    case JX_JIT_FIELD: instructions = field; size = sizeof(field); break;
    case JX_JIT_METHOD:
    case JX_JIT_FIELD_ADD: instructions = fields_add; size = sizeof(fields_add); break;
    case JX_JIT_LATIN1: instructions = latin1; size = sizeof(latin1); break;
    case JX_JIT_SUM_ARG:
    case JX_JIT_SUM_LITERAL: break;
    default: return false;
    }
    unsigned slots = (size + 7) / 8;
    portENTER_CRITICAL(&slot_lock);
    unsigned available = 0;
    for (unsigned i = 0; i < SLOT_COUNT; i++) {
        available = in_use[i] ? 0 : available + 1;
        if (available != slots)
            continue;
        unsigned first = i + 1 - slots;
        volatile uint32_t *words = slot_address(first);
        for (unsigned j = 0; j < size / sizeof(*words); j++)
            words[j] = instructions[j];
        __asm__ volatile ("fence rw,rw" ::: "memory");
        for (unsigned j = first; j <= i; j++)
            in_use[j] = true;
        out->entry = (void *)words;
        out->size = size;
        break;
    }
    portEXIT_CRITICAL(&slot_lock);
    return out->entry != NULL;
}

int32_t jx_jit_call(const JXJitCode *code, int32_t sum, int32_t index, int32_t end)
{
    /* fence.i is local to one hart. Keep the task on that hart until the
       bounded leaf returns (at most 64 iterations), including after a slot has been reused. */
    portENTER_CRITICAL(&slot_lock);
    __asm__ volatile ("fence.i" ::: "memory");
    int32_t value = ((JXIntEntry)code->entry)(sum, index, end);
    portEXIT_CRITICAL(&slot_lock);
    return value;
}

int64_t jx_jit_read(const JXJitCode *code, const void *first, const void *second)
{
    portENTER_CRITICAL(&slot_lock);
    __asm__ volatile ("fence.i" ::: "memory");
    int64_t value = ((JXFieldEntry)code->entry)(first, second);
    portEXIT_CRITICAL(&slot_lock);
    return value;
}

void jx_jit_encode(const JXJitCode *code, const void *src, void *dst, uint32_t count, uintptr_t stride)
{
    portENTER_CRITICAL(&slot_lock);
    __asm__ volatile ("fence.i" ::: "memory");
    ((JXEncodeEntry)code->entry)(src, dst, count, stride);
    portEXIT_CRITICAL(&slot_lock);
}

void jx_jit_release(JXJitCode *code)
{
    unsigned slot = ((uintptr_t)code->entry - SOC_RTC_IRAM_LOW) /
                    (WORDS_PER_SLOT * sizeof(uint32_t));
    portENTER_CRITICAL(&slot_lock);
    unsigned slots = (code->size + 7u) / 8u;
    for (unsigned i = 0; i < slots; i++)
        in_use[slot + i] = false;
    portEXIT_CRITICAL(&slot_lock);
}
