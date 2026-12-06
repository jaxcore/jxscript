# Optional explicit resource management

Set `-DJAXCORE_JS_EXPLICIT_RESOURCE_MANAGEMENT=ON` for `using`, `await using`, `Symbol.dispose`, `Symbol.asyncDispose`, iterator disposal, `DisposableStack`, `AsyncDisposableStack` and `SuppressedError`. Fresh desktop and ESP-IDF CMake builds default to ON. Set `-DJAXCORE_JS_EXPLICIT_RESOURCE_MANAGEMENT=OFF` to omit the feature. The Uint8Array codec and Atomics flags are independent and default to ON on these targets.

The port adapts the [QuickJS-NG implementation](https://github.com/quickjs-ng/quickjs/commit/440883bda568394be2c3313ab91b7b38c36288aa) and upstream fixes `d0c2272`, `05b2db9` and `010d0fb`. Enabled builds accept existing Jaxcore bytecode, including the bundled Buffer and iterator implementations. They emit version 29 for serialized bytecode. Use a compiler with the feature disabled when producing bytecode for a runtime built with the feature disabled.

## Desktop Test262

The arm64 macOS runs used Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`.

| Run | Passed executions | Failed | Skipped files | Excluded files |
| --- | ---: | ---: | ---: | ---: |
| [Focused, ON](../compatibility/reports/test262-erm-focused.txt) | 836 | 0 | 0 | 0 |
| [Full portable, OFF](../compatibility/reports/test262-erm-off.txt) | 81,310 | 0 | 5,589 | 4,943 |
| [Full portable, default ON](../compatibility/reports/test262-erm-on.txt) | 82,146 | 0 | 5,165 | 4,943 |

The focused run covers all 424 portable files tagged `explicit-resource-management`. It runs each applicable strict and non-strict variant. The disabled build skips all 424. The full runs retain the portable profile's existing Intl and staging exclusions.

From the engine checkout, select only the tagged files for the focused run. An empty directory passed to `-d` overrides the configuration's default discovery of the entire suite, and the positional list supplies the test paths.

```sh
cmake -S . -B build/erm -DCMAKE_BUILD_TYPE=Release -DJAXCORE_JS_EXPLICIT_RESOURCE_MANAGEMENT=ON
cmake --build build/erm --target run-test262 --parallel
scratch=$(mktemp -d)
mkdir "$scratch/empty"
rg -l '^features:.*explicit-resource-management' "$PWD/test262/test" \
  -g '*.js' -g '!*_FIXTURE.js' -g '!**/staging/**' -g '!**/intl402/**' | sort > "$scratch/files"
wc -l "$scratch/files"
build/erm/run-test262 -c test262.conf -a -d "$scratch/empty" "$scratch/files"
build/erm/run-test262 -m -c test262.conf -a
```

## Control OS minimal on ESP32-S31

Both builds used the same source, build directory, ESP-IDF 6.1.1 toolchain and generated SDK configuration. All 555 compiler commands matched after accounting for the single feature definition. Atomics, waitAsync and the Uint8Array codecs were enabled in both.

| Measure (bytes) | OFF | Default ON | Change |
| --- | ---: | ---: | ---: |
| Application firmware (.bin) | 845,248 | 855,056 | +9,808 |
| Linked image before padding | 844,898 | 854,706 | +9,808 |
| Static DIRAM | 61,702 | 61,702 | 0 |

This comparison measures compiled firmware. The feature allocates disposal records and other objects at runtime. The tests ran on desktop and the images were cross-compiled for S31.

From the sibling workspace:

```sh
build_dir=$(mktemp -d)
component="$PWD/jaxcore-js-optional-atomics/esp-idf/espressif__quickjs-ng"
for mode in OFF ON; do
  bash jaxcore-control-os/scripts/build-minimal-s31.sh --preview -B "$build_dir" \
    -D IDF_TARGET=esp32s31 -D "JAXCORE_QUICKJS_COMPONENT=$component" \
    -D JAXCORE_JS_ATOMICS=ON -D JAXCORE_JS_ATOMICS_WAIT_ASYNC=ON \
    -D JAXCORE_JS_UINT8ARRAY_BASE64=ON \
    -D "JAXCORE_JS_EXPLICIT_RESOURCE_MANAGEMENT=$mode" build size || exit 1
  cp "$build_dir/jaxcore_control_os_minimal.bin" "$build_dir/erm-$mode.bin"
  wc -c "$build_dir/erm-$mode.bin"
done
```
