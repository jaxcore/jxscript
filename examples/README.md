# JXScript examples

Run these commands from the repository root on macOS. You need CMake and the
Xcode Command Line Tools. See the [standalone build instructions](../README.md#build-the-standalone-engine-on-macos).

## JavaScript examples

Build the default shell:

```sh
cmake --preset desktop
cmake --build --preset desktop --parallel
```

| Example | Command | Expected result |
| --- | --- | --- |
| [Hello World](hello.js) | `./build/desktop/jxscript examples/hello.js` | Prints `Hello World`. |
| [ES module import](hello_module.js) | `./build/desktop/jxscript examples/hello_module.js` | Prints `Hello World` and `fib(10)= 55`. |
| [BigInt π](pi_bigint.js) | `./build/desktop/jxscript examples/pi_bigint.js 20` | Prints `3.14159265358979323846`. The argument sets the number of digits after the decimal point. |
| [Canadian currency formatting](cad-formatting.js) | `./build/desktop/jxscript examples/cad-formatting.js` | Prints `en-CA: $1,234.50` and `fr-CA: 1 234,50 $`. The French result uses non-breaking spaces. |

[`fib_module.js`](fib_module.js) exports the function used by
`hello_module.js`. To call it directly, evaluate an ES module with the shell:

```sh
./build/desktop/jxscript -m -e 'import { fib } from "./examples/fib_module.js"; console.log(fib(10));'
```

## Native C module tests

Build the shell and the two native modules in a separate build directory.
Copy the JavaScript drivers alongside their modules so their relative imports
resolve within the build directory.

```sh
cmake -S . -B build/examples -DCMAKE_BUILD_TYPE=Release -DQJS_BUILD_EXAMPLES=ON
cmake --build build/examples --target qjs_exe fib point --parallel
cp examples/test_fib.js examples/test_point.js build/examples/

./build/examples/jxscript build/examples/test_fib.js
./build/examples/jxscript build/examples/test_point.js
```

- [`test_fib.js`](test_fib.js) loads the native module built from [`fib.c`](fib.c). It prints `Hello World` and `fib(10)= 55`.
- [`test_point.js`](test_point.js) loads the native module built from [`point.c`](point.c). It checks properties, a method, and subclassing. A successful run exits with status 0 and prints nothing.
