# QuickJS-NG smoke test for ESP32-S31

This ESP-IDF project uses Espressif's `espressif/quickjs-ng` component at version 0.14.0. The firmware creates a QuickJS runtime, registers a C function called `nativeAdd`, and evaluates `nativeAdd(20, 21) + 1`. A successful run prints `QuickJS-NG smoke test PASS: expected 42, got 42`.

## Verification

- **Mac arm64:** the smoke test ran and printed the expected PASS line. See [host output](build-host.log).
- **ESP32-S31:** the stock component compiled and linked with ESP-IDF 6.1. The [application image](build/quickjs_s31.bin) is 648,416 bytes (633.2 KiB), with 38% of the 1 MiB app partition free. See the [build log](build-cross.log) and [dependency lock](dependencies.lock).
- **Hardware:** no S31 serial port was visible. Boot, on-device evaluation, runtime heap use, and PSRAM behavior await a board test. The smoke firmware uses the SDK's default 2 MB flash layout.

Use Espressif's package as-is for the first board test.

## Build on this Mac

Run these commands from the project directory. The adjacent `toolchains` directory contains the existing ESP-IDF 6.1 checkout at commit `9a97f6c54ec638111ce55cd36581b3c192f15207` and Espressif's GCC 15.2.0 RISC-V toolchain. The first build needs network access to the ESP Component Registry. The dependency lock records the package version and archive hash.

```bash
export IDF_TOOLS_PATH="$(cd ../../toolchains/idf-tools-s31 && pwd)"
export PATH="$IDF_TOOLS_PATH/python_env/idf6.1_py3.13_env/bin:/opt/homebrew/bin:$PATH"
source ../../toolchains/esp-idf-s31-6.1.1/export.sh
idf.py -G 'Unix Makefiles' build
sh smoke-host.sh
```

The host command compiles the same JavaScript engine core and C smoke test into `build-host/quickjs-smoke`. The firmware uses a 16 KiB main task stack and sets QuickJS's stack limit to 8 KiB.

## Run on an S31

Connect an ESP32-S31 development board and identify its serial port. From the activated ESP-IDF shell, replace the port below with the board's port.

```bash
idf.py -p /dev/cu.usbmodemXXXX flash monitor
```

Look for the smoke test's PASS line. Exit the serial monitor with Ctrl+].

[Espressif QuickJS-NG component](https://components.espressif.com/components/espressif/quickjs-ng/versions/0.14.0/readme) · [ESP32-S31 ESP-IDF guide](https://docs.espressif.com/projects/esp-idf/en/release-v6.1/esp32s31/get-started/)
