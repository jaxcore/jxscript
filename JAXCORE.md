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
