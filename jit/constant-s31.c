#include "constant.h"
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
   IDF reserves this range below .rtc.text. Each entry is two RV32I words. */
enum { SLOT_COUNT = 8, WORDS_PER_SLOT = 2 };
_Static_assert(CONFIG_ULP_COPROC_RESERVE_MEM >= CONFIG_ULP_SHARED_MEM +
               SLOT_COUNT * WORDS_PER_SLOT * sizeof(uint32_t),
               "LP RAM reservation too small");
static portMUX_TYPE slot_lock = portMUX_INITIALIZER_UNLOCKED;
static bool in_use[SLOT_COUNT];

static volatile uint32_t *slot_address(unsigned slot)
{
    return (volatile uint32_t *)SOC_RTC_IRAM_LOW + slot * WORDS_PER_SLOT;
}

bool jx_jit_emit_constant(int8_t value, JXConstantCode *out)
{
    portENTER_CRITICAL(&slot_lock);
    for (unsigned i = 0; i < SLOT_COUNT; i++) {
        if (in_use[i])
            continue;
        volatile uint32_t *words = slot_address(i);
        uint32_t immediate = (uint32_t)(int32_t)value & 0xfffu;
        words[0] = (immediate << 20) | 0x513u; /* addi a0,zero,imm */
        words[1] = 0x00008067u;                /* jalr zero,0(ra) */
        __asm__ volatile ("fence rw,rw" ::: "memory");
        in_use[i] = true;
        out->entry = (int32_t (*)(void))words;
        break;
    }
    portEXIT_CRITICAL(&slot_lock);
    return out->entry != NULL;
}

int32_t jx_jit_call_constant(const JXConstantCode *code)
{
    /* fence.i is local to one hart. Keep the task on that hart until the
       two-instruction leaf returns, including after a slot has been reused. */
    portENTER_CRITICAL(&slot_lock);
    __asm__ volatile ("fence.i" ::: "memory");
    int32_t value = code->entry();
    portEXIT_CRITICAL(&slot_lock);
    return value;
}

void jx_jit_release_constant(JXConstantCode *code)
{
    unsigned slot = ((uintptr_t)code->entry - SOC_RTC_IRAM_LOW) /
                    (WORDS_PER_SLOT * sizeof(uint32_t));
    portENTER_CRITICAL(&slot_lock);
    in_use[slot] = false;
    portEXIT_CRITICAL(&slot_lock);
}
