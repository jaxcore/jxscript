#include <Arduino.h>
#include "patch-browser.h"
#include <string.h>

// The integrator supplies the logical-pin to Arduino variant mapping.
// Only the firmware-bundled bring-up Interface has access to this profile.
extern "C" __attribute__((weak)) int jx_nrf54_board_io(int logical) {
    return -1;
}

static int authorize(const char *origin, int logical, int *pin) {
    if (strcmp(origin, "firmware:bringup") != 0) return 0;
    *pin = jx_nrf54_board_io(logical);
    return *pin >= 0 && *pin < NUM_DIGITAL_PINS;
}

static int configure(int pin, int mode) {
    switch (mode) {
    case JX_IO_OUTPUT:
        digitalWrite(pin, LOW);
        pinMode(pin, OUTPUT);
        break;
    case JX_IO_INPUT: pinMode(pin, INPUT); break;
    case JX_IO_INPUT_PULLUP: pinMode(pin, INPUT_PULLUP); break;
    case JX_IO_INPUT_PULLDOWN: pinMode(pin, INPUT_PULLDOWN); break;
    default: return -1;
    }
    return 0;
}
static int open_output(int pin) { return configure(pin, JX_IO_OUTPUT); }
static int write_output(int pin, int value) { digitalWrite(pin, value); return 0; }
static int read_input(int pin, int *value) { *value = digitalRead(pin); return 0; }
static int release_pin(int pin) { digitalWrite(pin, LOW); pinMode(pin, INPUT); return 0; }

extern "C" const jx_patch_gpio_backend *jx_nrf54_io_backend(void) {
    static const jx_patch_gpio_backend backend = {
        authorize, open_output, write_output, release_pin, 0, configure, read_input,
        nullptr, nullptr, nullptr
    };
    return &backend;
}
