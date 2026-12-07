# JXScript

**JXScript** (pronounced *jax-script*) is a lightweight, embeddable ECMAScript engine based on [QuickJS-NG](https://github.com/quickjs-ng/quickjs). The same engine runs on microcontrollers, including **ESP32-S31 and NRF54**, and in native desktop applications.

[Jaxcore Platform Foundations](../jaxcore-platform-journal/PLATFORM_FOUNDATIONS.md)

The fork adds embedded build profiles, compact international formatting, a lazy global `Buffer`, and ECMAScript fixes verified against Test262. For the original engine overview, see the [QuickJS-NG v0.14.0 README](QUICKJS-README.md).

## ECMAScript and Test262

Against Test262 main on December 4, 2026, the all-enabled macOS desktop build passed **53,823 of 53,828 files (99.991%)**, with five failing and zero skipped. [December results and comparison with March](compatibility/reports/test262-2026-12-04.md)

The earlier desktop survey of the March 17, 2026 revision passed **53,121 of 53,125 files** and **102,033 of 102,037 executions** in the pinned Test262 suite, with zero skips or exclusions. One Annex B file expects an implicit `arguments` binding to retain its original value after a block function declaration. Three files explicitly test the `nonextensible-applies-to-private` proposal. The raw totals include all four failures. [Whole-suite results and build settings](compatibility/reports/test262-desktop-overview.md) · [Suggested revisions for Test262 maintainers](docs/test262-suggested-revisions.md)

On the optional-Atomics branch, the default portable profile includes Atomics, `waitAsync`, the six Uint8Array Base64 and hex methods, and explicit resource management. This profile passes 82,146 Test262 executions. Set `-DJAXCORE_JS_EXPLICIT_RESOURCE_MANAGEMENT=OFF` to omit `using`, `await using` and the disposal builtins on smaller targets. [Atomics configuration](docs/optional-atomics.md) · [Uint8Array codecs](docs/uint8array-codecs.md) · [Explicit resource management measurements and reproduction](docs/explicit-resource-management.md)

Set `-DJAXCORE_JS_LEGACY_REGEXP=ON` to enable legacy RegExp match properties such as `RegExp.$1`, `input` and `lastMatch`, plus realm and subclass checks for `RegExp.prototype.compile()`. The flag defaults to OFF in standalone and S31 builds. Source escaping and `RegExp.escape()` work in both configurations.

Set `-DJAXCORE_JS_LEGACY_FUNCTION_REFLECTION=ON` for legacy code that reads `fn.caller` or `fn.arguments` on ordinary non-strict functions. The flag defaults to OFF on desktop and S31. Strict callers remain hidden. This option is independent of Annex B block functions named `arguments`. [Behavior, Test262 results and S31 size](compatibility/reports/test262-desktop-overview.md#legacy-function-reflection)

Enable Temporal on desktop with `-DJAXCORE_JS_TEMPORAL=ON`. The default desktop preset keeps it disabled. [Temporal implementation and Test262 profiles](docs/temporal-instant.md)

Set `-DJAXCORE_JS_PROMISE_KEYED=ON` to enable `Promise.allKeyed()` and `Promise.allSettledKeyed()` on desktop or S31. Both default off. The methods accept an object and preserve its enumerable own string and symbol keys in a null-prototype result. [Test262 coverage and S31 size](compatibility/reports/test262-desktop-overview.md#keyed-promise-combinators)

Set `-DJAXCORE_JS_SHADOW_REALM=ON` to enable `ShadowRealm`, including `evaluate(source)` and asynchronous `importValue(specifier, exportName)`. The flag defaults to OFF on desktop and S31. The shell supports file modules. Embedders can register a realm-aware loader with `JS_SetShadowRealmModuleLoader` after configuring their regular loader. It receives the importing realm’s context and must create modules in that context. [Coverage and S31 measurements](compatibility/reports/test262-desktop-overview.md#shadowrealm-module-imports)

Source-phase imports and deferred imports have independent, default-off build flags. Both are implemented on the desktop and can be enabled independently on S31. [Build settings, usage and test coverage](docs/import-phases.md)

On December 4, 2026, JXScript passed **80,422 of 80,422 executions** in its pinned portable core Test262 profile. The run skipped 6,033 files and excluded 4,943. It includes proper tail calls, fixes to assignment evaluation order, and the ES2025 RegExp additions for inline modifiers and duplicate named capture groups. The separate ECMA-402 survey measures [international formatting](#international-formatting). [Test262 profile, runner output and reproduction commands](compatibility/STATUS.md#core-ecmascript-test262-baseline)

## DOM and web standards

[JXDOM](../jaxcore-browse/native/jxdom/README.md) is maintained in Jaxcore Browse and supplies the DOM when JXScript runs inside JXWebView. The following desktop results exercise that combination using selected suites from the upstream jsdom project and Web Platform Tests (WPT). The standalone script shell runs without a document.

| Coverage | Recorded desktop result |
| --- | --- |
| [DOM Level 1](compatibility/STATUS.md#jxwebview-dom-level-1) | 179 of 185 jsdom HTML cases passed. Four differed on attribute order and two had empty test bodies. |
| [DOM Level 2](compatibility/STATUS.md#html-links-element-properties-and-ui-events) | All 25 selected HTML cases passed, covering links and reflected element properties. The full suite remains unmeasured. |
| [DOM Level 3](compatibility/STATUS.md#html-implementation-follow-up) | The HTML profile recorded 92 passes, three unsupported XML cases and seven blocked namespace cases. It covers node equality, document URIs and namespace-aware operations. |
| [DOM Level 4](compatibility/STATUS.md#jxwebview-dom-level-4-html-review) | All 45 traversal, 49 range and 130 mutation-observer cases passed in their respective profiles. Selector validation and edits to the live document still have known gaps. |
| [WHATWG DOM Living Standard](compatibility/STATUS.md#jxwebview-modern-dom-review) | Modern DOM coverage includes 35 passing abort-signal cases, 14 static-range cases and 10 atomic-move cases. The profile focuses on HTML and leaves Shadow DOM outside its scope. |

The [WPT setup](compatibility/README.md#focused-dom-web-platform-tests) describes how to reproduce the profiles. The [CSS layout results](compatibility/STATUS.md#css-layout-wpt-starter-profile) and [framework results](#framework-compatibility) cover additional behavior supplied by the rendering host.

## Build profiles

**JXScript builds directly with CMake.** The desktop engine needs a native C toolchain, and S31 firmware also needs an activated ESP-IDF 6.1 environment. Select a build profile with CMake’s `--preset` option.

| Profile | CMake preset | Locale behavior |
| --- | --- | --- |
| S31 English/French (default) | `s31-english-french` | Embeds English, Canadian English, French and Canadian French. |
| S31 English-Only | `s31-english-only` | Embeds English and Canadian English. The S31 host can load French and Canadian French independently from the [SD locale pack](../jaxcore-browse/assets/jaxcore-sd-locales.zip). |
| Desktop | `desktop` | Builds the native Release shell with the existing desktop defaults. On macOS this includes platform time-zone support. |

The S31 presets build the JXScript smoke firmware. In an activated ESP-IDF 6.1 environment, run these commands from `s31/`. Use `s31-english-only` in both commands for the English-only build. Each preset writes its image and SDK configuration under its own `build/<preset>/` directory at the repository root.

```sh
cmake --preset s31-english-french
cmake --build --preset s31-english-french --parallel
```

For a Control OS Browse firmware image, the corresponding build settings are `JAXCORE_INTL_PROFILE=en-fr` (default) and `JAXCORE_INTL_PROFILE=en` on the [S31 firmware build command](../jaxcore-control-os/scripts/build-display-s31.sh). See the [locale configuration](intl/README.md) for individual French selections and SD installation.

The experimental JIT is included in the source tree and defaults to OFF. On Apple silicon, configure the desktop preset with `cmake --preset desktop -DJXSCRIPT_ENABLE_JIT=ON`. ESP32-S31 has a dedicated smoke firmware preset. [S31 JIT smoke build](s31/README.md#constant-return-jit-smoke-test) · [JIT benchmarks](benchmarks/README.md)

## Build the standalone engine on macOS

From the root of this repository, use CMake and the Xcode Command Line Tools to build the engine and its script shell:

```sh
cmake --preset desktop
cmake --build --preset desktop --parallel
./build/desktop/jxscript -e 'console.log(Buffer.from("Jaxcore").toString("hex"))'
```

The last command prints `4a6178636f7265`. This build uses only the JXScript checkout. **jxnode** is an optional consumer that adds a Node-API host. The [framework compatibility suites](#framework-compatibility) use additional repositories. The NRF54 engine smoke test also builds from this checkout alone:

```sh
python3 nrf54/build.py host
python3 nrf54/build.py firmware
```

The host test uses a C compiler. The firmware build targets the XIAO nRF54LM20B and requires Arduino CLI with the nrf54l15clean 1.0.17 board package. Pass `--with-io` only for the optional Jaxcore Libraries GPIO integration. See [NRF54 build notes](NOTES.md#nrf54lm20b-engine-port).

### Launch the interactive JXScript shell

After building the desktop preset, run this command from the JXScript repository root.

```sh
./build/desktop/jxscript
```

At the `jxscript >` prompt, enter a JavaScript expression such as `6 * 7` and press Return to see `42`. Type `.help` to list shell commands or `.quit` to exit. The desktop build also provides `qjs` for compatibility with existing scripts.

## What JXScript adds to QuickJS-NG

- **International formatting and comparison.** Apps can format prices, dates, times and ranges, and compare strings through standard ECMA-402 APIs. Mac JXWebView and S31 share the formatter implementation and can supply their own language and clock preferences. See [International formatting](#international-formatting).
- **UTF-8 encoding and object cloning.** Standard contexts expose a lazy `TextEncoder` with `encode` and `encodeInto`. The lazy `structuredClone` function copies primitives, arrays and plain object graphs, including cycles and shared references. Nonempty transfer lists and specialized objects such as dates and maps raise `DataCloneError`.
- **A lazy global `Buffer`.** Full script contexts can allocate byte buffers, share an `ArrayBuffer` range, and convert UTF-8, Latin-1, hex and Base64. The supported Node-style methods load on first use and buffer storage counts toward the runtime heap limit.
- **Lower memory use for built-in scripts.** Hosts can discard retained source text for trusted bootstrap libraries after compilation. Ordinary app scripts retain their source by default.
- **Diagnostics and platform maintenance.** Stack traces qualify public class method names, and call errors identify the type of the value being called. The Mac and S31 builds share engine fixes, including the upstream fix for context cleanup after an allocation failure. See [engine changes and platform notes](NOTES.md).

## Where JXScript fits

| Project | Role |
| --- | --- |
| [JXScript](https://github.com/jaxcore/jxscript) | Provides the ECMAScript engine and platform adapters. |
| [Jaxcore Control OS](https://github.com/jaxcore/jaxcore-control-os) | A ECMAScript runtime host environment for microcontrollers. It hosts applications and supplies lifecycle management, permissions, system capabilities, and optional hardware services. |
| [Jaxcore Interface](https://github.com/jaxcore/jaxcore-interface) | Manifest-defined web application containers that can run on Control OS, Browse, or Desktop. Interfaces can be headless, use JXDraw, or use a WebView, depending on the host's capabilities. |
| [Jaxcore Browse](https://github.com/jaxcore/jaxcore-browse) | A native macOS browser using JXScript, JXHTML, JXDOM, and JXWebView. |
| [JXWebView](../jxwebview/README.md) | The embeddable WebView component and headless test runner used by desktop hosts and compatibility tests. |
| [Jaxcore Neutrino](https://github.com/jaxcore/jaxcore-neutrino) | The native application host for packaged Interfaces, including desktop windows and backend integration. |
| [Jaxcore CLI](https://github.com/jaxcore/jaxcore-cli) | Application compilation, desktop packaging, and automated test tooling, exposed through the `jaxcore` command. |

JXScript executes scripts. The host supplies services such as networking, storage, hardware access, and application lifecycle. JXDOM supplies DOM APIs in JXWebView and Browse. Headless and Draw Interfaces do not require a DOM. Shared host bindings and services live in [Jaxcore Libraries](https://github.com/jaxcore/jaxcore-shared-components).

On microcontrollers, **[Jaxcore Control OS](https://github.com/jaxcore/jaxcore-control-os) is the runtime host**. Its modular configuration determines which services an Interface can use. A device can run scripts without a display, network connection, or SD card. Application portability means sharing the language and Interface model while checking the capabilities of each host.

## Framework compatibility

The recorded runs used headless JXWebView on macOS with a 64 MiB engine heap. Each row links to its report. Case counts describe the indicated test profile. A blocked file produced no complete case results.

| Framework | Test profile | Passed | Failed | Skipped or excluded | Blocked files |
| --- | --- | ---: | ---: | ---: | ---: |
| [React 19.3.0](compatibility/reports/2026-11-26/react.json) | Client tests, 325 files attempted | 2,210 | 655 | 882 | 83 |
| [Vue 3.5.46](compatibility/reports/2026-11-26/vue.json) | Package tests, 198 files attempted | 1,645 | 412 | 0 | 68 |
| [Preact 11.1.1](compatibility/reports/2026-11-26/preact-fixes.json) | Browser and shared suites, 105 files | 1,395 | 9 | 12 | 0 |
| [Angular 20.3.0](compatibility/reports/angular-20.3.0-full-acceptance.json) | All 71 core acceptance files | 2,442 | 130 | 3 | 0 |
| [Mantine 9.5.1](compatibility/reports/mantine-9.5.1-beep-studio-browser.json) | Studio component profile, 98 files | 2,825 | 188 | 742 | 0 |

Mantine’s 742 exclusions were executed CSS assertions that also failed in Chrome. The table preserves the Studio-wide run. Later component reruns are recorded individually. Angular’s separate counter smoke test also passed.

These suites exercise JXScript, JXWebView and the test adapter together. Device memory and hardware behavior require separate measurements. See the [compatibility status](compatibility/STATUS.md) for remaining failures and the [setup guide](compatibility/README.md) for optional framework checkouts and reproduction commands.

## International formatting

The macOS Test262 Intl survey covers NumberFormat, DateTimeFormat, Collator,
DisplayNames and the locale methods on String, Number, BigInt and Date. The
built-in locale data passed **585 of 598** executed tests. With the Browse
locale packs, **588 of 598** passed. Both runs skipped 65
`Intl.DateTimeFormat` tests because the profile disables `Temporal`. These
tests require `Temporal` support and its integration with `Intl.DateTimeFormat`.
[Survey and reproduction commands](compatibility/STATUS.md#international-formatting-survey)

`Intl.DateTimeFormat` supports Gregorian and ISO 8601 calendars. The ten
remaining failures with Browse locale packs are deferred. They cover additional
calendar identifiers and aliases, historical era labels, Chinese and Korean
lunisolar dates and ranges, leap months, and the `relatedYear` and `yearName`
format parts.

Bundling ICU 78.3 for additional calendar support would add about **36.5 MiB**
to the macOS build. ICU support is deferred and may be offered as a separate
optional package in a later release.

English and French ship with Canadian variants (`en-CA`, `fr-CA`). US English (`en-US`) resolves to `en`. For example, formatting CAD in US English gives `CA$1,234.50`, while Canadian English gives `$1,234.50`. Several other locales already supply selected number patterns. Mac can use the system database for named time zones and daylight saving. S31 supports UTC and fixed offsets. [Locale coverage and examples](intl/README.md)

### Before release

- [ ] Complete and test everyday `Intl.NumberFormat` and Gregorian `Intl.DateTimeFormat` support across all 16 Jaxcore languages. Use German and Japanese as the first two locales and verify their hour-cycle behavior against Test262.
  The 16 entries in the current Browse language catalog are English, Spanish, French, German, Italian, Portuguese, Indonesian, Korean, Simplified Chinese, Traditional Chinese, Japanese, Thai, Hindi, Arabic, Bengali, and Urdu. Turkish and Vietnamese also have language test Interfaces and are additional formatting targets. Each locale needs verified number and date patterns alongside suitable glyph coverage.
- [ ] Evaluate one optional locale data pack shared by both formatters. The proposed S31 layout keeps English and French in firmware and loads additional locales from SD. Mac Browse can bundle all 16. Measure the loader’s firmware size, each pack’s storage size, and peak RAM with one and two locales active before finalizing the layout.

## Builds, testing, and CI

[Jaxcore CLI](https://github.com/jaxcore/jaxcore-cli) provides the `jaxcore` tooling used to compile Interface applications, package desktop apps, and run automated tests. It bundles ECMAScript/TypeScript and JSX/TSX, builds the headless JXWebView runner through CMake, and runs application and framework tests in QuickJS. The `desktop` command packages Interfaces and also supports the native shell builds for [Jaxcore Browse](https://github.com/jaxcore/jaxcore-browse) and [Jaxcore Command](https://github.com/jaxcore/jaxcore-command).

For CI, the framework commands produce JSON reports and return a nonzero exit status for failed tests or blocked files. From a workspace containing the sibling repositories and the configured framework checkouts:

```sh
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-react jxscript/compatibility/react react-results.json
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-vue jxscript/compatibility/vue vue-results.json
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-preact jxscript/compatibility/preact preact-results.json
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-angular jxscript/compatibility/angular angular-results.json
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-mantine jxscript/compatibility/mantine mantine-results.json

node jaxcore-cli/bin/jaxcore.mjs desktop jaxcore-browse
node jaxcore-cli/bin/jaxcore.mjs desktop jaxcore-command
```

Cross-platform verification also uses the native builders: CMake/CTest for [JXWebView](../jxwebview/README.md), ESP-IDF profiles in [Jaxcore Control OS](https://github.com/jaxcore/jaxcore-control-os) for S31 firmware, and the NRF54 engine builder described in [NOTES.md](NOTES.md). These are separate build/test steps that can be composed in CI; the CLI does not replace the microcontroller toolchains. Firmware compilation and physical hardware verification are recorded separately.

See the [Build CLI documentation](https://github.com/jaxcore/jaxcore-cli#readme) for dependencies, application scaffolding, packaging options, and test-runner limitations.

## Repository layout and development notes

- Root: the JXScript engine and its common tests.
- `esp-idf/espressif__quickjs-ng/`: ESP-IDF adapter using the root engine sources.
- `s31/`: S31 engine smoke project.
- `nrf54/`: NRF54 adapter and engine smoke builder.
- `compatibility/`: framework test setup, reports, and optional upstream checkouts.

[NOTES.md](NOTES.md) documents the upstream base, platform integration, global `Buffer` subset, engine changes, and NRF54 build instructions. Host-specific services and hardware support should be checked in the corresponding host repository rather than inferred from engine support alone.

## Upstream and acknowledgements

JXScript builds on [QuickJS-NG](https://github.com/quickjs-ng/quickjs), itself a fork of [QuickJS](https://bellard.org/quickjs/) by Fabrice Bellard and Charlie Gordon. QuickJS is a small, embeddable engine targeting modern [ECMAScript](https://tc39.es/ecma262/). The Jaxcore tree also incorporates Espressif's ESP32-S31 port; its provenance is recorded in [NOTES.md](NOTES.md).

Thanks to QuickJS-NG maintainers [Ben Noordhuis](https://github.com/bnoordhuis), [Saúl Ibarra Corretgé](https://github.com/saghul), and the [upstream contributors](https://github.com/quickjs-ng/quickjs/graphs/contributors). The [QuickJS-NG documentation](https://quickjs-ng.github.io/quickjs/) covers the upstream engine. See [LICENSE](LICENSE) for this repository's license terms.

Copyright (c) 2026 Jaxcore Technologies Inc.
