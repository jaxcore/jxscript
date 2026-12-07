# Optional JavaScript Atomics

`JAXCORE_JS_ATOMICS` selects the whole JavaScript `Atomics` object at compile time. Supported desktop and ESP-IDF builds, including S31, default to ON. For a smaller firmware image, configure with `-DJAXCORE_JS_ATOMICS=OFF`. Hosts that compile `quickjs.c` directly can define `JAXCORE_DISABLE_ATOMICS` to omit it. Existing platform restrictions still apply. Both configurations retain `SharedArrayBuffer`. Test feature availability with `typeof globalThis.Atomics`.

## Original S31 Atomics baseline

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
    -D "JAXCORE_JS_ATOMICS=$mode" -D JAXCORE_JS_ATOMICS_WAIT_ASYNC=OFF build size || exit 1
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

The [focused enabled run](../compatibility/reports/test262-atomics-enabled-focused.txt) passed 562 executions under `test/built-ins/Atomics` and skipped 101 files. The previous configuration had an inline comment after `Atomics=!tcc`. The parser treated the comment as part of the value and skipped that tag even on Clang. Restoring coverage exposed ten failing executions across five files. The fixes capture the typed-array length before index conversion and implement the ordinary-buffer return path in `Atomics.notify`. These baseline runs predate `Atomics.waitAsync`.

From the engine checkout, with the pinned Test262 submodule initialized:

```sh
for mode in OFF ON; do
  cmake -S . -B "build/atomics-$mode" -DCMAKE_BUILD_TYPE=Release -DJAXCORE_JS_ATOMICS="$mode" -DJAXCORE_JS_ATOMICS_WAIT_ASYNC=OFF &&
  cmake --build "build/atomics-$mode" --target run-test262 --parallel &&
  "build/atomics-$mode/run-test262" -m -c test262.conf -a || exit 1
done
build/atomics-ON/run-test262 -c test262.conf -a -d test262/test/built-ins/Atomics
```

## Incremental cost of Atomics.waitAsync

With Atomics enabled, the CMake option `JAXCORE_JS_ATOMICS_WAIT_ASYNC` defaults to ON. Set it to OFF to reproduce the original method set. Disabling the parent Atomics option removes both. Embedders compiling the engine directly can opt in with `JAXCORE_ENABLE_WAIT_ASYNC`.

The two Control OS minimal builds below used the same ESP32-S31 preview target, compiler, build directory and identical generated SDK configuration. Both include the rest of Atomics.

| Measure (bytes) | Atomics | Atomics with waitAsync | Difference |
| --- | ---: | ---: | ---: |
| Firmware application .bin | 841,616 | 842,768 | +1,152 |
| Linked image before padding | 841,278 | 842,420 | +1,142 |
| Linked DIRAM usage | 61,702 | 61,702 | 0 |

The application image grew by 1.125 KiB (0.137%). These are cross-compiled image sizes. Each pending wait allocates a waiter and promise at runtime. The DIRAM figure measures static usage only.

To repeat the firmware comparison, use the S31 reproduction command above, hold `JAXCORE_JS_ATOMICS=ON` constant and vary only `JAXCORE_JS_ATOMICS_WAIT_ASYNC` between OFF and ON.

On desktop arm64 macOS at the same Test262 revision, the [waitAsync directory](../compatibility/reports/test262-waitasync.txt) passed all 202 strict and non-strict executions across 101 files. The [full Atomics directory](../compatibility/reports/test262-waitasync-atomics.txt) passed all 764 executions. The [portable suite](../compatibility/reports/test262-waitasync-core.txt) passed 81,174 executions with zero failures, 4,943 excluded files and 5,657 skipped files.

```sh
cmake -S . -B build/waitasync -DCMAKE_BUILD_TYPE=Release \
  -DJAXCORE_JS_ATOMICS=ON -DJAXCORE_JS_ATOMICS_WAIT_ASYNC=ON
cmake --build build/waitasync --target run-test262 api-test --parallel
build/waitasync/api-test
build/waitasync/run-test262 -c test262.conf -a -d test262/test/built-ins/Atomics/waitAsync
build/waitasync/run-test262 -c test262.conf -a -d test262/test/built-ins/Atomics
build/waitasync/run-test262 -m -c test262.conf -a
```

Immediate results return a string. Pending waits share the same notification queue as synchronous waits and settle their promise when the owning runtime pumps jobs. A custom event loop can check `JS_HasAsyncWaiters(rt)` to keep polling `JS_ExecutePendingJob` while a notification or timeout is outstanding. The standard event loop polls at up to 1 ms intervals during such waits. Runtime teardown cancels remaining waiters.
