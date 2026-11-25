# QuickJS-Jaxcore

Mac Jaxcore WebView and the S31 Browse firmware use the same engine source
from the root of this checkout. The ESP-IDF adapter is in
`esp-idf/espressif__quickjs-ng`. Keep this repository alongside
`jaxcore-webview` and `jaxcore-amoled-2p14`.

The `jaxcore` branch starts at QuickJS-NG v0.14.0, with the engine files and
IDF port from Espressif component 0.14.0 (esp-iot-solution commit
`0d0b99456ce9112f4ac4838927ba837949359f9b`). Keep those platform changes
when updating the upstream base.

The local `upstream-pr-1382` branch records QuickJS-NG PR 1382 at
`5f6d8ab99d14ccac21cd6c9fe231fb9cb9cc1e18`. Its last-variable tracking
retains a generic fallback for several call paths, including React effect
cleanup. The Jaxcore branch formats the actual callee's type on the error
path. This also works with stripped bytecode and objects with custom
conversion methods. The upstream PR and the type-based implementation can
be tested independently.

### Global Buffer

Full contexts created by `JS_NewContext` expose the same lazy `Buffer` class in
headless Interfaces, spawned children, Draw, and WebView. The constructor and
methods load from embedded bytecode on first access. Instances use the engine's
native `Uint8Array` storage and count against the runtime heap limit.

Use `Buffer.from` with strings, arrays, typed arrays or an ArrayBuffer view
range. ArrayBuffer ranges share storage, while typed-array inputs are copied.
`Buffer.alloc(size[, numericFill])`, `isBuffer`, `byteLength`, `concat`,
`toString`, `slice` and `subarray` are supported. String encodings are UTF-8,
Latin-1 (binary), hex, and Base64. This is a subset of Node's global API.
Use the global directly. Node module resolution and other Node APIs are separate.

After editing the built-in, regenerate its header from this directory with the
fork's host compiler:
```sh
build/qjsc -C -ss -o builtin-jaxcore-buffer.h builtin-jaxcore-buffer.js
```
