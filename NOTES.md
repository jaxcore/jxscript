# Jaxcore JS

Mac JXQuickDraw and the S31 Browse firmware use the same engine source
from the root of this checkout. The ESP-IDF adapter is in
`esp-idf/espressif__quickjs-ng`. Keep this repository alongside
`jxquickdraw`, `jaxcore-control-os` and `jaxcore-libraries`.

Optional upstream React, Vue and Preact test checkouts live in `compatibility/react`,
`compatibility/vue` and `compatibility/preact`. See [compatibility/README.md](compatibility/README.md)
for setup and CLI commands. These test the engine together with the WebView and
test adapters; they are not firmware dependencies.

The `jaxcore` branch starts at QuickJS-NG v0.14.0, with the engine files and
IDF port from Espressif component 0.14.0 (esp-iot-solution commit
`0d0b99456ce9112f4ac4838927ba837949359f9b`). Keep those platform changes
when updating the upstream base.

The shared engine includes the context cleanup fix from [QuickJS-NG commit
8e14a39](https://github.com/quickjs-ng/quickjs/commit/8e14a39fc5a043f44cf86394ea2b07151aed3670),
first released in v0.18.0.

The local `upstream-pr-1382` branch records QuickJS-NG PR 1382 at
`5f6d8ab99d14ccac21cd6c9fe231fb9cb9cc1e18`. Its last-variable tracking
retains a generic fallback for several call paths, including React effect
cleanup. The Jaxcore branch formats the actual callee's type on the error
path. This also works with stripped bytecode and objects with custom
conversion methods. The upstream PR and the type-based implementation can
be tested independently.

### Trusted bootstrap source retention

`JS_EVAL_FLAG_STRIP_SOURCE` is a Jaxcore opt-in evaluation flag for built-in host libraries. It prevents allocating retained function/class source-text copies during parsing, including nested functions. Executable bytecode, lexical environments, names, and line/column information remain available. It does not remove the parser, precompile the library, or change the default behavior of `JS_Eval`.

Use `jaxcore-libraries/runtime/native/bootstrap-eval.h` for built-in QuickDOM/Draw library evaluations. Ordinary application scripts, modules, and dynamic `eval` remain source-retaining. Functions compiled with this flag return a native-style placeholder from `Function.prototype.toString()`; consumers must not depend on recovering their implementation text. Define `JAXCORE_BOOTSTRAP_KEEP_SOURCE` when inspecting host-library source is required. JXQuickDraw exposes this as a CMake option; older upstream engines without the new flag fall back to retaining source.

The regression in `jxquickdraw/tests/bootstrap-source.cpp` covers nested closures, expression arrows, class constructors and inheritance, generators, async functions, direct eval, dynamic source preservation, application source preservation, stack locations, and bytecode serialization. See [bootstrap memory measurements](../jxquickdraw/reports/BOOTSTRAP-MEMORY.md) for the desktop impact and embedded limitations.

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

### nRF54LM20B engine port

Build from this checkout with Python 3. The firmware target uses Arduino CLI and
the nrf54l15clean 1.0.17 board package. The build stages the working tree's
engine sources, including the generated Buffer bytecode, under `build/nrf54`.
Run these commands from the repository root:

```sh
python3 nrf54/build.py host
python3 nrf54/build.py firmware
```

For the toolchain already installed in the Codex workspace:

```sh
work=../2026-08-20/c/work
python3 nrf54/build.py firmware --cli "$work/arduino-cli-1.5.1/arduino-cli" \
    --config "$work/arduino-config/arduino-cli.yaml"
```

The firmware build produces `build/nrf54/firmware/image/JaxcoreJsSmoke.ino.elf`
and board-specific flash images. It uses the XIAO LM20B boot and serial
configuration with BLE off. Verify the bootloader, memory map, and console
wiring for a custom carrier before loading that image.

Both targets run the fork's Buffer, call diagnostic, and class stack regression
scripts, then register and invoke an async Interface using a minimal test host.
The firmware reports `JAXCORE JS PASS` on the 115200 baud console after reset.
The example uses a full single-threaded JS context with a 192 KiB engine heap
limit, a 16 KiB JS stack limit and a 32 KiB linker stack reservation. Newlib
provides allocation sizes for engine heap accounting. The board's monotonic
clock supplies elapsed time. Date values are relative to boot until a future
host supplies calendar time. Interface lifecycle services, board IO, BLE, and
audio belong to the host integration.

The nRF54 smoke build now exposes `console.log` and `jaxcore.console.log`
through its host log sink. The standalone smoke test runs without GPIO. Pass `--with-io` to either build command to include digital IO using the sibling `jaxcore-libraries/io` QuickJS
binding and `jaxcore-libraries/runtime` globals. The desktop target tests claims, writes,
reads and release with the Patch simulator. The Arduino backend implements
digital input, pull-up, pull-down and output. The bundled test Interface reports
the board profile and feature availability at startup. The default hardware
profile grants no pins. After checking the carrier revision, supply a native
`jx_nrf54_board_io(logical)` mapping to accessible Arduino variant pins and
update the profile report. Interrupt delivery requires a separate board backend.

The November 25 Control 40 handoff describes the expansion headers as J1/J2.
J1.16 is the output of the onboard pixel chain. J1.17 is a proposed shared
open-drain interrupt line. Neither belongs in a general push-pull output grant.
J1.19 and J1.20 have older revisions wired to supply rails. J2 logical numbers
are provisional. The current bring-up image drives none of these signals.

## Consolidated platform projects

- Root: active shared QuickJS engine and common tests.
- `esp-idf/espressif__quickjs-ng`: production S31 adapter, using root engine sources.
- `s31/`: former quickjs-ng-s31 smoke project, now also using the root engine.
- `nrf54/`: active NRF54 adapter and smoke builder for the root engine.
- `nrf54/legacy-smoke/`: former quickjs-nrf54 feasibility experiment. Its vendor
  snapshot and patch record are preserved for reproducibility; production
  Control OS does not use that snapshot.

The old S31 CMake cache was retained under `build/archive-s31-smoke`; regenerate
`s31/build` to build from its new source path. Shared Interface lifecycle and
call/spawn code lives in `../jaxcore-libraries/runtime`, not this engine.
