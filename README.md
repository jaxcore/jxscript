# JXScript

**JXScript** (pronounced *jack-script*) is a lightweight, embeddable ECMAScript engine based on [QuickJS-NG](https://github.com/quickjs-ng/quickjs). The same engine source targets native desktop applications, **ESP32-S31**, and **nRF54**.

[Official upstream QuickJS-NG project site](https://quickjs-ng.github.io/quickjs/)

**Version 0.0.1** is the first source release candidate. [Standalone build](#build-the-standalone-engine-on-macos) · [Release notes](docs/release-0.0.1.md) · [Compatibility status](compatibility/STATUS.md)

The fork adds embedded build profiles, compact international formatting, a lazy global `Buffer`, runtime performance improvements, and experimental JIT compilation. It also includes ECMAScript fixes verified against Test262. For the original engine overview, see the [QuickJS-NG v0.14.0 README](QUICKJS-README.md).

## What ships in 0.0.1

The source release includes the JXScript engine, the `jxscript` shell, the C
embedding API, examples, engine tests, ESP32-S31 and nRF54 adapters and smoke
projects, and the experimental JIT backends.

Jaxcore Browse, JXWebView, JXDOM, jxnode, and Jaxcore CLI are separate projects
outside this release. The compatibility reports describe tests that ran with
those projects in the Jaxcore development workspace. [Release notes](docs/release-0.0.1.md)

## What JXScript adds to QuickJS-NG

- **Experimental baseline JIT.** The 0.0.1 source release includes opt-in backends for Apple silicon and ESP32-S31. The JIT compiles selected functions and loops, with other workloads handled by the interpreter. [Build flags](docs/build-flags.md#platform-build-options) · [Benchmarks](benchmarks/README.md)
- **International formatting and comparison.** Apps can format prices, dates, times and ranges, and compare strings through standard ECMA-402 APIs. Mac JXWebView and S31 share the formatter implementation and can supply their own language and clock preferences. See [International formatting](#international-formatting).
- **UTF-8 encoding and object cloning.** Standard contexts expose a lazy `TextEncoder` with `encode` and `encodeInto`. The lazy `structuredClone` function copies primitives, arrays and plain object graphs, including cycles and shared references. Nonempty transfer lists and specialized objects such as dates and maps raise `DataCloneError`.
- **A lazy global `Buffer`.** Full script contexts can allocate byte buffers, share an `ArrayBuffer` range, and convert UTF-8, Latin-1, hex and Base64. The supported Node-style methods load on first use and buffer storage counts toward the runtime heap limit.
- **Lower memory use for built-in scripts.** Hosts can discard retained source text for trusted bootstrap libraries after compilation. Ordinary app scripts retain their source by default.
- **Diagnostics and platform maintenance.** Stack traces qualify public class method names, and call errors identify the type of the value being called. The Mac and S31 builds share engine fixes, including the upstream fix for context cleanup after an allocation failure. See [engine changes and platform notes](NOTES.md).

## Embedded targets

**ESP32-S31 is the primary target for JXScript.** Jaxcore is developing
microcontroller development boards and Jaxcore Control OS, a lightweight
operating system that uses JXScript to run applications. The desktop build
also provides a standalone shell for development and testing.
[Jaxcore Control OS](https://github.com/jaxcore/jaxcore-control-os)

**Nordic nRF54 is a secondary microcontroller target.** The included smoke
project targets the XIAO nRF54LM20B. RAM varies across the nRF54 family, and
smaller parts need a lighter build. Use JXScript’s build flags to omit features
such as Temporal and optional Intl APIs, then size the engine heap for the
application and board. [nRF54 build notes](NOTES.md#nrf54lm20b-engine-port) · [Build flags](docs/build-flags.md) · [Nordic memory specifications](https://academy.nordicsemi.com/courses/nrf54l-series-express-course/lessons/lesson-1-architecture-overview/topic/nrf54l-series-socs/)

### ESP32-S31 firmware sizes

These are application binaries built with ESP-IDF 6.1.1 and the minimal
Jaxcore Control OS host. All three builds disable PSRAM. The desktop feature
profile is cross-compiled for ESP32-S31 and includes Temporal, the optional
Intl features, and the experimental JIT.

| Profile on ESP32-S31 | Application binary | 1 MiB factory partition |
| --- | ---: | ---: |
| S31 English and French, including Canadian variants | 873,632 B (853.2 KiB) | 174,944 B free |
| S31 English only, including Canadian English | 817,456 B (798.3 KiB) | 231,120 B free |
| All-enabled desktop features with JIT | 1,174,672 B (1.175 MB) | 126,096 B over |

Both S31 profiles leave Temporal and JIT off. The English-only profile saves
56,176 bytes of flash. The all-enabled image requires a larger application
partition. [S31 build flags](docs/build-flags.md#platform-build-options)

### ESP32-S31 RAM budget

The ESP32-S31 has **512 KiB of high-performance SRAM** and **32 KiB of
low-power SRAM**. In-package PSRAM capacity depends on the chip variant.
[Espressif datasheet](https://documentation.espressif.com/esp32-s31_datasheet_en.pdf)

The minimal Control OS profile budgets **160 KiB of JavaScript heap per
Interface**. The English-only and English/French builds each use about
**60.3 KiB of high-performance SRAM** for statically linked code and data.
Budget additional RAM for FreeRTOS tasks, native stacks, drivers, and buffers.
These figures come from the profile settings and linker maps. Boot and peak
RAM use on hardware remain unverified. [Minimal Control OS profile](https://github.com/jaxcore/jaxcore-control-os/blob/HEAD/config/jaxcore-system.s31-minimal.json)

## JXNode brings Node.js API support to JXScript

JXNode is an experimental desktop runtime that uses **JXScript as its
JavaScript engine in place of V8**. It builds on
[quickjs-napi](https://github.com/napi-bindings/quickjs-napi) for Node-API
bindings and native addon loading, uses libuv for asynchronous I/O, and
implements a subset of Node.js built-in modules. It can run supported
Node.js applications and packages.

Other runtimes take a similar approach to Node.js compatibility. Bun uses
JavaScriptCore, and AWS LLRT uses QuickJS for lightweight serverless workloads.
[Bun compatibility](https://bun.com/docs/runtime/nodejs-compat) · [AWS LLRT](https://github.com/awslabs/llrt)

In a December 7, 2026 Apple silicon benchmark, JXNode with the experimental
JIT enabled served a plain-text Hello World response over HTTP/1.1 loopback
at a median of **30,499 requests/s**. Node.js 24.19.0 (V8) served **28,857
requests/s** on the same workload, a **5.7%** difference in JXNode’s favor.
Each median used seven runs of 5,000 fresh connections at concurrency 16.
[HTTP benchmark setup](benchmarks/README.md#mac-latin-1-encoder-and-http-server)

JXNode is unreleased. Its first release is planned soon, separately from
JXScript 0.0.1.

## ECMAScript and Test262

On December 7, 2026, the all-enabled macOS arm64 build passed **53,824 of 53,828 files (99.993%)** and **103,410 of 103,414 executions**, with zero skips, on the December 4, 2026 revision of Test262 main (`b0f0d0972a66d8d35665c16edba725889faef15b`). The raw totals include all four remaining failures. [Whole-suite results](compatibility/reports/test262-2026-12-04.md)

One Annex B test expects the implicit `arguments` binding to retain its value where the block function assignment replaces it under our reading of the specification. The other three tests cover the `nonextensible-applies-to-private` proposal, which JXScript does not implement. [Per-file analysis and proposed Test262 revisions](docs/test262-suggested-revisions.md)

See the [build flags guide](docs/build-flags.md) for feature defaults and optional configurations.

On December 7, 2026, the default macOS arm64 build passed **83,275 of 83,276 executions** in the portable-core profile on the same December Test262 revision. The runner reported **5,342 files skipped** and **4,896 excluded**. The sole failure was the documented Annex B `arguments` case. [Portable-core results and reproduction](compatibility/STATUS.md#core-ecmascript-test262-baseline)

## DOM and web standards

[JXDOM](https://github.com/jaxcore/jaxcore-browse/tree/main/native/jxdom) is the companion DOM implementation for the Jaxcore platform. It has not yet been released. JXDOM supplies the DOM when JXScript runs inside JXWebView. The following desktop results exercise JXScript together with the separate JXWebView host using selected upstream jsdom and Web Platform Tests (WPT). The standalone script shell runs without a document.

| Coverage | Recorded desktop result |
| --- | --- |
| [DOM Level 1](compatibility/STATUS.md#jxwebview-dom-and-layout) | 179 of 185 jsdom HTML cases passed. Four differed on attribute order and two had empty test bodies. |
| [DOM Level 2](compatibility/STATUS.md#jxwebview-dom-and-layout) | All 25 selected HTML cases passed, covering links and reflected element properties. The full suite remains unmeasured. |
| [DOM Level 3](compatibility/STATUS.md#jxwebview-dom-and-layout) | The HTML profile recorded 92 passes, three unsupported XML cases and seven blocked namespace cases. It covers node equality, document URIs and namespace-aware operations. |
| [DOM Level 4](compatibility/STATUS.md#jxwebview-dom-and-layout) | All 45 traversal, 49 range and 130 mutation-observer cases passed in their respective profiles. Selector validation and edits to the live document still have known gaps. |
| [WHATWG DOM Living Standard](compatibility/STATUS.md#jxwebview-dom-and-layout) | Modern DOM coverage includes 35 passing abort-signal cases, 14 static-range cases and 10 atomic-move cases. The profile focuses on HTML and leaves Shadow DOM outside its scope. |

The [WPT setup](compatibility/README.md#focused-dom-web-platform-tests) describes how to reproduce the profiles. The [CSS layout results](compatibility/STATUS.md#jxwebview-dom-and-layout) and [framework results](#framework-compatibility) cover additional behavior supplied by the rendering host.

## Build profiles

**JXScript builds directly with CMake.** The desktop engine needs a native C toolchain, and S31 firmware also needs an activated ESP-IDF 6.1 environment. Select a build profile with CMake’s `--preset` option.

| Profile | CMake preset | Locale behavior |
| --- | --- | --- |
| S31 English/French (default) | `s31-english-french` | Embeds English, Canadian English, French and Canadian French. |
| S31 English-Only | `s31-english-only` | Embeds English and Canadian English. The S31 host can load French and Canadian French from a separate SD locale pack. |
| Desktop | `desktop` | Builds the native Release shell with the existing desktop defaults. On macOS this includes platform time-zone support. |

The S31 presets build the JXScript smoke firmware. In an activated ESP-IDF 6.1 environment, run these commands from `s31/`. Use `s31-english-only` in both commands for the English-only build. Each preset writes its image and SDK configuration under its own `build/<preset>/` directory at the repository root.

```sh
cmake --preset s31-english-french
cmake --build --preset s31-english-french --parallel
```

See [build flags](docs/build-flags.md) for optional features, firmware locale settings, and JIT configuration.

## Build the standalone engine on macOS

JXScript has yet to be verified on Linux or Windows. Support for both platforms is planned for a later release.

From the root of this repository, use CMake and the Xcode Command Line Tools to build the engine and its script shell:

```sh
cmake --preset desktop
cmake --build --preset desktop --parallel
./build/desktop/jxscript -e 'console.log(Buffer.from("Jaxcore").toString("hex"))'
```

The last command prints `4a6178636f7265`. The standalone build and engine tests use this checkout. [Run the standalone engine tests](compatibility/README.md#standalone-engine-tests)

The nRF54 host test and firmware smoke project also use this checkout:

```sh
python3 nrf54/build.py host
python3 nrf54/build.py firmware
```

The host test uses a C compiler. The firmware build targets the XIAO nRF54LM20B and requires Arduino CLI with the nrf54l15clean 1.0.17 board package. See [NRF54 build notes](NOTES.md#nrf54lm20b-engine-port).

Jaxcore Control OS will host JXScript on microcontrollers when Jaxcore releases its Control S31 and Control NRF54 hardware development modules.

### Launch the interactive JXScript shell

After building the desktop preset, run this command from the JXScript repository root.

```sh
./build/desktop/jxscript
```

At the `jxscript >` prompt, enter a JavaScript expression such as `6 * 7` and press Return to see `42`. Type `.help` to list shell commands or `.quit` to exit. The desktop build also provides `qjs` for compatibility with existing scripts.

## Where JXScript fits

| Project | Role |
| --- | --- |
| [JXScript](https://github.com/jaxcore/jxscript) | Provides the ECMAScript engine and platform adapters. |
| [JXNode](#jxnode-brings-nodejs-api-support-to-jxscript) | A separate desktop runtime with partial Node.js compatibility, built on JXScript. |
| [Jaxcore Control OS](https://github.com/jaxcore/jaxcore-control-os) | An ECMAScript runtime host environment for microcontrollers. It hosts applications and supplies lifecycle management, permissions, system capabilities, and optional hardware services. |
| [Jaxcore Interface](https://github.com/jaxcore/jaxcore-interface) | Manifest-defined web application containers that can run on Control OS, Browse, or Desktop. Interfaces can be headless, use JXDraw, or use a WebView, depending on the host's capabilities. |
| [Jaxcore Browse](https://github.com/jaxcore/jaxcore-browse) | A native macOS browser using JXScript, JXHTML, JXDOM, and JXWebView. |
| [JXWebView](https://github.com/jaxcore/jxwebview) | The embeddable WebView component and headless test runner used by desktop hosts and compatibility tests. |
| [Jaxcore Neutrino](https://github.com/jaxcore/jaxcore-neutrino) | The native application host for packaged Interfaces, including desktop windows and backend integration. |
| Jaxcore CLI | Unreleased development tooling for application builds, desktop packaging, and integration tests. It provides the `jaxcore` command. |

JXScript executes scripts. The host supplies services such as networking, storage, hardware access, and application lifecycle. JXDOM supplies DOM APIs in JXWebView and Browse. Headless and Draw Interfaces do not require a DOM. Shared host bindings and services live in [Jaxcore Libraries](https://github.com/jaxcore/jaxcore-shared-components).

On microcontrollers, **[Jaxcore Control OS](https://github.com/jaxcore/jaxcore-control-os) is the runtime host**. Its modular configuration determines which services an Interface can use. A device can run scripts without a display, network connection, or SD card. Application portability means sharing the language and Interface model while checking the capabilities of each host.

## Framework compatibility

The recorded runs used Jaxcore CLI test adapters and the headless JXWebView runner on macOS with a 64 MiB engine heap. Each row links to its report. Case counts describe the indicated test profile. A blocked file produced no complete case results.

| Framework | Test profile | Passed | Failed | Skipped or excluded | Blocked files |
| --- | --- | ---: | ---: | ---: | ---: |
| [React 19.3.0](compatibility/reports/2026-11-26/react.json) | Client tests, 325 files attempted | 2,210 | 655 | 882 | 83 |
| [Vue 3.5.46](compatibility/reports/2026-11-26/vue.json) | Package tests, 198 files attempted | 1,645 | 412 | 0 | 68 |
| [Preact 11.1.1](compatibility/reports/2026-11-26/preact-fixes.json) | Browser and shared suites, 105 files | 1,395 | 9 | 12 | 0 |
| [Angular 20.3.0](compatibility/reports/angular-20.3.0-full-acceptance.json) | All 71 core acceptance files | 2,442 | 130 | 3 | 0 |
| [Mantine 9.5.1](compatibility/reports/mantine-9.5.1-beep-studio-recheck.json) | Selected component suites, 98 files | 2,992 | 3 | 760 | 0 |

The Mantine profile uses Chrome and jsdom references to interpret CSS assertions. Angular’s separate counter smoke test passed on JXWebView and Chrome.

The reports are included as integration results. Reproducing them requires the development workspace described below. [Compatibility status](compatibility/STATUS.md) · [Development workspace setup](compatibility/README.md)

## International formatting

The all-enabled macOS arm64 build with the locale pack passed all **3,409
Intl files** on the December 2026 Test262 revision. The default build
includes Gregorian and ISO 8601 formatting. Additional calendars, Intl APIs,
and locale data depend on the build flags and host. [Intl test results](compatibility/STATUS.md#international-formatting-survey) · [Build flags](docs/build-flags.md) · [Locale data](intl/README.md)

English and French ship with Canadian variants (`en-CA`, `fr-CA`). US English (`en-US`) resolves to `en`. For example, formatting CAD in US English gives `CA$1,234.50`, while Canadian English gives `$1,234.50`. Several other locales already supply selected number patterns. Mac can use the system database for named time zones and daylight saving. S31 supports UTC and fixed offsets. [Locale coverage and examples](intl/README.md)

The [CAD formatting example](examples/cad-formatting.js) formats the same
amount in both Canadian locales. Run it with the default desktop build:

```sh
./build/desktop/jxscript examples/cad-formatting.js
```

```text
en-CA: $1,234.50
fr-CA: 1 234,50 $
```

## Builds, testing, and CI

Build the standalone engine with CMake. The checkout includes the local
regression runner, C API tests, and Test262 runner. Test262 runs additionally
require a checkout of the upstream test suite. [Standalone engine tests](compatibility/README.md#standalone-engine-tests) · [Test262 results](compatibility/reports/test262-2026-12-04.md)

The `test-react`, `test-vue`, `test-preact`, `test-angular`, and
`test-mantine` commands belong to **Jaxcore CLI**. The project is named
`jaxcore-cli` and its executable is `jaxcore`. It has not yet been released.
To reproduce the recorded framework runs, developers need the CLI source
checkout, Node.js, the upstream framework test sources, and the headless
JXWebView runner. Some profiles also use Jaxcore Browse test fixtures. The
`test-nextjs` profile uses the separate jxnode runtime. [Development workspace setup and commands](compatibility/README.md)

## Repository layout and development notes

- Root: the JXScript engine and its common tests.
- `esp-idf/espressif__quickjs-ng/`: ESP-IDF adapter using the root engine sources.
- `s31/`: S31 engine smoke project.
- `nrf54/`: NRF54 adapter and engine smoke builder.
- `compatibility/`: framework test setup, reports, and optional upstream checkouts.

[NOTES.md](NOTES.md) documents the upstream base, platform integration, global `Buffer` subset, engine changes, and NRF54 build instructions. Host-specific services and hardware support should be checked in the corresponding host repository rather than inferred from engine support alone.

## Upstream and acknowledgements

JXScript builds on [QuickJS-NG](https://github.com/quickjs-ng/quickjs), itself a fork of [QuickJS](https://bellard.org/quickjs/) by Fabrice Bellard and Charlie Gordon. QuickJS is a small, embeddable engine targeting modern [ECMAScript](https://tc39.es/ecma262/). The Jaxcore tree also incorporates Espressif's ESP32-S31 port; its provenance is recorded in [NOTES.md](NOTES.md).

Thanks to QuickJS-NG maintainers [Ben Noordhuis](https://github.com/bnoordhuis), [Saúl Ibarra Corretgé](https://github.com/saghul), and the [upstream contributors](https://github.com/quickjs-ng/quickjs/graphs/contributors). The [QuickJS-NG documentation](https://quickjs-ng.github.io/quickjs/) covers the upstream engine.

## License

JXScript is released under the MIT License. [Full license and copyright notices](LICENSE)

Bundled Unicode data and Espressif port files carry their own license notices. [Unicode data license](LICENSE.unicode) · [Espressif port license](esp-idf/espressif__quickjs-ng/LICENSE)

Copyright © 2026 Jaxcore Technologies Inc.
