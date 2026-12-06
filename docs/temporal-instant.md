# Experimental Temporal.Instant

`JAXCORE_JS_TEMPORAL` defaults to OFF in desktop CMake and ESP-IDF builds. Turn it ON to expose the milestone 1 `Temporal.Instant` API. This profile covers the constructor, epoch factories and getters, ISO timestamp parsing, comparison, equality, UTC and fixed-offset formatting, and JSON serialization. The engine stores seconds and a nonnegative nanosecond remainder and uses BigInt at the JavaScript boundary.

Duration and instant arithmetic, `ZonedDateTime`, named time zones, locale formatting, `Temporal.Now`, and calendar types remain outside this profile. The portable runner keeps its existing skip for the full Temporal feature tag in both builds.

## Test262 on arm64 macOS

Pinned suite revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`.

| Run | Files passed | Files failed | Executions passed | Executions failed |
| --- | ---: | ---: | ---: | ---: |
| [Instant directory, ON](../compatibility/reports/test262-temporal-instant.txt) | 208 | 257 | 416 | 514 |
| [Portable, ON](../compatibility/reports/test262-temporal-portable-on.txt) | | | 82,146 | 0 |
| [Portable, OFF](../compatibility/reports/test262-temporal-portable-off.txt) | | | 82,146 | 0 |

Both portable runs skipped 5,165 files and excluded 4,943. All 465 focused files ran both variants. The focused report lists each file and the first diagnostic for each failure. Missing arithmetic methods account for 230 failed files. ZonedDateTime and related conversions account for 20. Locale formatting accounts for two. The five remaining files are under `toString`, covering full date-time strings used as time zone options and cases that also depend on unimplemented Temporal types.

```sh
cmake -S . -B build/temporal -DCMAKE_BUILD_TYPE=Release -DJAXCORE_JS_TEMPORAL=ON
cmake --build build/temporal --target run-test262 --parallel
focus=$(mktemp)
printf '[features]\nTemporal\n' > "$focus"
build/temporal/run-test262 -t 1 -c test262.conf -c "$focus" -a -d test262/test/built-ins/Temporal/Instant
build/temporal/run-test262 -m -c test262.conf -a
```

The focused command reports failures while the implementation is partial. A separate smoke test confirmed exact round trips at both supported limits, at one nanosecond on either side of the epoch, and for a numeric offset that crosses midnight.

## Control OS minimal on ESP32-S31

| Measure | OFF | ON | Change |
| --- | ---: | ---: | ---: |
| Firmware application `.bin` | 855,056 B | 861,536 B | +6,480 B |
| Linked image before padding | 854,710 B | 861,194 B | +6,484 B |
| Static DIRAM | 61,702 B | 61,702 B | 0 B |

Both builds used the same source, ESP-IDF 6.1.1 toolchain, build directory and byte-identical SDK configuration. Atomics, waitAsync, the Uint8Array codecs, and explicit resource management were enabled in both. S31 verification covered cross-compilation and size.

From the workspace containing the engine and Control OS checkouts:

```sh
build_dir=$(mktemp -d)
component="$PWD/jaxcore-js-optional-atomics/esp-idf/espressif__quickjs-ng"
for mode in OFF ON; do
  bash jaxcore-control-os/scripts/build-minimal-s31.sh --preview -B "$build_dir" \
    -D IDF_TARGET=esp32s31 -D "JAXCORE_QUICKJS_COMPONENT=$component" \
    -D JAXCORE_JS_ATOMICS=ON -D JAXCORE_JS_ATOMICS_WAIT_ASYNC=ON \
    -D JAXCORE_JS_UINT8ARRAY_BASE64=ON -D JAXCORE_JS_EXPLICIT_RESOURCE_MANAGEMENT=ON \
    -D "JAXCORE_JS_TEMPORAL=$mode" build size || exit 1
  cp "$build_dir/jaxcore_control_os_minimal.bin" "$build_dir/temporal-$mode.bin"
  wc -c "$build_dir/temporal-$mode.bin"
done
```
