# Experimental Temporal.Instant

`JAXCORE_JS_TEMPORAL` defaults to OFF in desktop CMake and ESP-IDF builds. Turn it ON to expose the experimental Temporal profile. Milestone 1 covers the constructor, epoch factories and getters, ISO timestamp parsing, comparison, equality, UTC and fixed-offset formatting, and JSON serialization. The engine stores seconds and a nonnegative nanosecond remainder and uses BigInt at the JavaScript boundary.

Milestone 1 covers precise timestamps. Milestone 2 adds Duration and instant arithmetic below. The portable runner skips the full Temporal feature tag in both builds.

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

## Milestone 2. Duration and fixed-unit arithmetic

The same default-off flag now enables `Temporal.Duration` construction from fields, objects, and ISO strings, plus sign, field access, `with`, `abs`, `negated`, serialization and arithmetic for fixed-length units. `Instant.add`, `subtract`, `since`, `until` and `round` operate on hours through nanoseconds. Duration operations can also use fixed 24-hour days where the API permits them. `relativeTo` calendar and zone handling, locale formatting, and the remaining Temporal types are deferred.

| Focused Test262 directory | Files passed | Files failed | Executions passed | Executions failed |
| --- | ---: | ---: | ---: | ---: |
| [Instant](../compatibility/reports/test262-temporal-m2-instant.txt) | 437 | 28 | 874 | 56 |
| [Duration](../compatibility/reports/test262-temporal-m2-duration.txt) | 394 | 139 | 788 | 278 |

This is a gain of 229 passing Instant files over milestone 1. All focused `Instant.add`, `subtract`, and `round` tests pass. The two remaining `since` and `until` tests require `ZonedDateTime`. Duration failures cluster in calendar-relative rounding, totals, and comparison. The reports include one diagnostic for every failing file.

Both portable profiles passed 82,146 executions, with 5,165 skipped files and 4,943 exclusions. The portable profile still skips the full Temporal feature tag. [ON](../compatibility/reports/test262-temporal-m2-portable-on.txt) · [OFF](../compatibility/reports/test262-temporal-m2-portable-off.txt)

Use the commands above with `-d test262/test/built-ins/Temporal/Duration` to reproduce the second focused run. The same S31 build commands measure the new profile. The SDK settings and compiler commands matched the milestone 1 build, with the Temporal flag as the only difference within each matched OFF/ON pair.

| S31 measurement | Temporal OFF | Milestone 1 ON | Milestone 2 ON | Milestone 2 increment |
| --- | ---: | ---: | ---: | ---: |
| Application `.bin` | 855,056 B | 861,536 B | 871,392 B | +9,856 B |
| Linked image before padding | 854,710 B | 861,194 B | 871,054 B | +9,860 B |
| Static DIRAM | 61,702 B | 61,702 B | 61,702 B | 0 B |

The milestone 2 application image is 16,336 bytes larger than the Temporal-off image. These are cross-compiled measurements. Runtime heap and on-device execution have yet to be measured.
