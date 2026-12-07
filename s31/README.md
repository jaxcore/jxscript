# JXScript smoke firmware for ESP32-S31

The [S31 English/French and S31 English-Only build profiles](../README.md#build-profiles) use the local JXScript ESP-IDF component. The original stock-component measurements below used Espressif QuickJS-NG 0.14.0. The firmware creates a QuickJS runtime, registers a C function called `nativeAdd`, and evaluates `nativeAdd(20, 21) + 1`. A successful run prints `QuickJS-NG smoke test PASS: expected 42, got 42`.

## Verification

- **Mac arm64:** the smoke test ran and printed the expected PASS line. See [host output](build-host.log).
- **ESP32-S31:** the stock component compiled and linked with ESP-IDF 6.1. The [application image](build/quickjs_s31.bin) is 648,416 bytes (633.2 KiB), with 38% of the 1 MiB app partition free. See the [build log](build-cross.log) and [dependency lock](dependencies.lock).
- **Hardware:** no S31 serial port was visible. Boot, on-device evaluation, runtime heap use, and PSRAM behavior await a board test. The smoke firmware uses the SDK's default 2 MB flash layout.

## Build on this Mac

Run these commands from the project directory. The adjacent `toolchains` directory contains the existing ESP-IDF 6.1 checkout at commit `9a97f6c54ec638111ce55cd36581b3c192f15207` and Espressif's GCC 15.2.0 RISC-V toolchain. The presets use the JXScript sources in the parent directory.

```bash
export IDF_TOOLS_PATH="$(cd ../../toolchains/idf-tools-s31 && pwd)"
export PATH="$IDF_TOOLS_PATH/python_env/idf6.1_py3.13_env/bin:/opt/homebrew/bin:$PATH"
source ../../toolchains/esp-idf-s31-6.1.1/export.sh
profile=s31-english-french  # or s31-english-only
cmake --preset "$profile"
cmake --build --preset "$profile" --parallel
sh smoke-host.sh
```

The host command compiles the same JavaScript engine core and C smoke test into `build-host/quickjs-smoke`. The firmware uses a 16 KiB main task stack and sets QuickJS's stack limit to 8 KiB.

## Constant-return JIT smoke test

This profile also exercises the integer summation loop.

With ESP-IDF activated, open the `s31/` directory in your JXScript checkout and build the opt-in RISC-V firmware with the `s31-jit` CMake preset.

```sh
profile=s31-jit
cmake --preset "$profile"
cmake --build --preset "$profile" --parallel
```

This preset dedicates 128 bytes of low-power RAM to the smoke firmware. ESP-IDF enables main-CPU execution for this reservation while retaining PMP protection for the rest of internal RAM. The JIT uses fourteen 8-byte slots (one per constant function, two per summation loop or single field read, four per Latin-1 encoder, five per field pair or inlined field-sum method) and releases each slot with its bytecode function. The reservation must be exclusive to this backend while it runs. This profile does not run a low-power coprocessor program.

The board test calls functions returning `42`, `-128`, and `127`, calls an interpreted increment function, and checks native-entry counters and slot cleanup. It repeats the test to exercise slot reuse. After running the firmware, expect this line twice on the serial monitor:

```text
S31 constant JIT PASS: compiled=3 native_entries=4 live_mappings=0
```

The loop check prints `sumTo JIT PASS: bounds, overflow, coercion, interrupt and cleanup` after exercising the native loop and interpreter exits.

The property check covers live field updates, slot changes, wide sums, missing and nonnumeric fields, and cleanup. The method check verifies two native calls, a wide integer sum, interpreter fallback after replacing the method or installing a getter, and slot cleanup.

## Run on an S31

Connect an ESP32-S31 development board and identify its serial port. From the activated ESP-IDF shell, replace the port below with the board's port.

```bash
IDF_COMPONENT_MANAGER=0 idf.py -B "../build/$profile" -p /dev/cu.usbmodemXXXX flash monitor
```

Look for the smoke test's PASS line. Exit the serial monitor with Ctrl+].

[Espressif QuickJS-NG component](https://components.espressif.com/components/espressif/quickjs-ng/versions/0.14.0/readme) · [ESP32-S31 ESP-IDF guide](https://docs.espressif.com/projects/esp-idf/en/release-v6.1/esp32s31/get-started/)
