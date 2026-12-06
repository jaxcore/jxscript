# Optional Uint8Array Base64 and hex methods

Configure with `-DJAXCORE_JS_UINT8ARRAY_BASE64=ON` to enable `Uint8Array.fromBase64`, `Uint8Array.fromHex`, and the prototype methods `setFromBase64`, `setFromHex`, `toBase64`, and `toHex`. Fresh desktop CMake and ESP-IDF builds default to ON. Set `-DJAXCORE_JS_UINT8ARRAY_BASE64=OFF` to omit the methods. The switch is independent of Atomics.

## Portable Test262

Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`, on arm64 macOS with Atomics and waitAsync enabled.

| Run | Passed executions | Failed | Skipped files | Excluded files |
| --- | ---: | ---: | ---: | ---: |
| [Six methods, enabled](../compatibility/reports/test262-uint8-codecs-focused.txt) | 136 | 0 | 0 | 0 |
| [Full suite, OFF](../compatibility/reports/test262-uint8-codecs-off.txt) | 81,174 | 0 | 5,657 | 4,943 |
| [Full suite, ON](../compatibility/reports/test262-uint8-codecs-on.txt) | 81,310 | 0 | 5,589 | 4,943 |

Each of the 68 focused files ran in strict and non-strict mode. The runner skips the `uint8array-base64` feature tag when the flag is OFF. From the engine checkout:

```sh
cmake -S . -B build/codecs -DCMAKE_BUILD_TYPE=Release -DJAXCORE_JS_UINT8ARRAY_BASE64=ON
cmake --build build/codecs --target run-test262 --parallel
suite=test262/test/built-ins/Uint8Array
build/codecs/run-test262 -c test262.conf -a \
  -d "$suite/fromBase64" -d "$suite/fromHex" \
  -d "$suite/prototype/setFromBase64" -d "$suite/prototype/setFromHex" \
  -d "$suite/prototype/toBase64" -d "$suite/prototype/toHex"
build/codecs/run-test262 -c tests.conf -f tests/test_builtin.js
build/codecs/run-test262 -m -c test262.conf -a
```

## S31 firmware

Control OS minimal, ESP32-S31 preview, ESP-IDF 6.1.1. Both images used the same build directory, generated SDK configuration and engine source. These are linked firmware measurements. Test262 ran on desktop.

| Measure (bytes) | OFF | ON | Change |
| --- | ---: | ---: | ---: |
| Application firmware (.bin) | 842,768 | 845,232 | +2,464 |
| Linked image before padding | 842,420 | 844,892 | +2,472 |
| Static DIRAM | 61,702 | 61,702 | 0 |

From the workspace containing the engine and Control OS checkouts:

```sh
build_dir=$(mktemp -d)
component="$PWD/jaxcore-js-optional-atomics/esp-idf/espressif__quickjs-ng"
for mode in OFF ON; do
  bash jaxcore-control-os/scripts/build-minimal-s31.sh --preview -B "$build_dir" \
    -D IDF_TARGET=esp32s31 -D "JAXCORE_QUICKJS_COMPONENT=$component" \
    -D JAXCORE_JS_ATOMICS=ON -D JAXCORE_JS_ATOMICS_WAIT_ASYNC=ON \
    -D "JAXCORE_JS_UINT8ARRAY_BASE64=$mode" build size || exit 1
  cp "$build_dir/jaxcore_control_os_minimal.bin" "$build_dir/codecs-$mode.bin"
  wc -c "$build_dir/codecs-$mode.bin"
done
```
