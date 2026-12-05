# Optional JavaScript Atomics

`JAXCORE_JS_ATOMICS` selects the whole JavaScript `Atomics` object at compile time. The engine CMake build defaults to ON on supported hosts. The ESP-IDF component defaults to OFF. Hosts that compile `quickjs.c` directly can define `JAXCORE_DISABLE_ATOMICS` to omit it. Existing platform restrictions still apply. Both configurations retain `SharedArrayBuffer`. Test feature availability with `typeof globalThis.Atomics`.

## S31 image size

Control OS minimal, ESP32-S31, ESP-IDF 6.1.1, GCC 15.2.0, size optimization, PSRAM disabled. Both builds used the same project directory, engine sources, compiler and byte-identical sdkconfig.

| Measure | OFF | ON | ON minus OFF |
| --- | ---: | ---: | ---: |
| Firmware application .bin (bytes) | 836,528 | 841,616 | +5,088 |
| ESP-IDF total image size before binary padding (bytes) | 836,176 | 841,264 | +5,088 |
| Linked DIRAM usage (bytes) | 61,192 | 61,702 | +510 |

The enabled ELF contains the Atomics operation, wait and notify implementations. The disabled ELF omits these symbols. This comparison measures compiled firmware. On-device execution and runtime heap use were outside the measurement.

To reproduce from the sibling workspace with this branch checked out in `jaxcore-js-optional-atomics`:

```sh
build_dir=$(mktemp -d)
component="$PWD/jaxcore-js-optional-atomics/esp-idf/espressif__quickjs-ng"
for mode in OFF ON; do
  bash jaxcore-control-os/scripts/build-minimal-s31.sh --preview -B "$build_dir" \
    -D IDF_TARGET=esp32s31 -D "JAXCORE_QUICKJS_COMPONENT=$component" \
    -D "JAXCORE_JS_ATOMICS=$mode" build size || exit 1
  cp "$build_dir/jaxcore_control_os_minimal.bin" "$build_dir/atomics-$mode.bin"
  wc -c "$build_dir/atomics-$mode.bin"
done
```

## Test262

On desktop arm64 macOS, both builds used Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4` and the same portable configuration. Counts of executions include strict and non-strict variants. The runner skips features tagged `Atomics` and `Atomics.*` when built with the object disabled.

| Portable profile | Passed executions | Failed | Skipped files | Excluded files |
| --- | ---: | ---: | ---: | ---: |
| [Atomics ON](../compatibility/reports/test262-atomics-enabled-core.txt) | 80,972 | 0 | 5,758 | 4,943 |
| [Atomics OFF](../compatibility/reports/test262-atomics-disabled-core.txt) | 80,410 | 0 | 6,039 | 4,943 |

The [focused enabled run](../compatibility/reports/test262-atomics-enabled-focused.txt) passed 562 executions under `test/built-ins/Atomics` and skipped 101 files. The previous configuration had an inline comment after `Atomics=!tcc`. The parser treated the comment as part of the value and skipped that tag even on Clang. Restoring coverage exposed ten failing executions across five files. The fixes capture the typed-array length before index conversion and implement the ordinary-buffer return path in `Atomics.notify`. Both profiles defer `Atomics.waitAsync`.

From the engine checkout, with the pinned Test262 submodule initialized:

```sh
for mode in OFF ON; do
  cmake -S . -B "build/atomics-$mode" -DCMAKE_BUILD_TYPE=Release -DJAXCORE_JS_ATOMICS="$mode" &&
  cmake --build "build/atomics-$mode" --target run-test262 --parallel &&
  "build/atomics-$mode/run-test262" -m -c test262.conf -a || exit 1
done
build/atomics-ON/run-test262 -c test262.conf -a -d test262/test/built-ins/Atomics
```
