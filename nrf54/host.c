#include "jaxcore_smoke.h"
#include <stdint.h>
#include <stdio.h>
#include <time.h>

uint64_t nrf54lm20b_core_monotonic_time_us(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint64_t)now.tv_sec * 1000000 + now.tv_nsec / 1000;
}

static void report(const char *line) { puts(line); }
int main(void) {
    int result = jaxcore_smoke(report);
    puts(result ? "JAXCORE JS FAIL" : "JAXCORE JS PASS");
    return result;
}
