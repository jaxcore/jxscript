# JXScript compatibility status

This page summarizes the latest recorded result for each test profile. The
[compatibility setup guide](README.md) describes how to reproduce them.
JXScript, JXNode, and JXWebView are tested at different layers:

| Component | What the tests measure | Reference |
| --- | --- | --- |
| JXScript | ECMAScript, Intl, and Temporal behavior in the standalone engine | Test262 and targeted engine regressions |
| JXNode | Node.js APIs, module loading, native addons, and desktop tooling on JXScript | Node.js using V8 |
| JXWebView | HTML, DOM, events, rendering, and framework behavior on JXScript and JXDOM | Chrome using V8, WebKit using JavaScriptCore, or jsdom, depending on the profile |

## Whole-suite Test262 result for 0.0.1

Both profiles below ran on macOS arm64 on December 7, 2026 against Test262
revision `b0f0d0972a66d8d35665c16edba725889faef15b`.

| Profile | Passed | Failed | Skipped files | Excluded files |
| --- | ---: | ---: | ---: | ---: |
| All-enabled desktop, with JIT and locale pack | 53,824 / 53,828 files (99.993%) and 103,410 / 103,414 executions | 4 files | 0 | 0 |
| Default desktop, portable core | 83,275 / 83,276 executions | 1 file | 5,342 | 4,896 |

The remaining Annex B test expects a block function named `arguments` to
leave the original binding value intact. JXScript follows our reading of the
specification and assigns the function to that binding. The three other
failures in the all-enabled run cover the unimplemented
`nonextensible-applies-to-private` proposal. The portable profile excludes
staging and Intl tests and skips cases by feature tag and build configuration.
[Full survey](reports/test262-2026-12-04.md) · [Remaining expectations](../docs/test262-suggested-revisions.md)

### Core ECMAScript Test262 baseline

From the JXScript root, use the pinned Test262 checkout and a default Release
build:

```sh
git submodule update --init --checkout test262
test262_build=$(mktemp -d)
cmake -S . -B "$test262_build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$test262_build" --target run-test262 --parallel
"$test262_build/run-test262" -m -c test262.conf -a
```

The runner exits nonzero for the documented Annex B failure.
[Portable-core runner output](reports/test262-core-2026-12-07-december.txt) · [Build flags](../docs/build-flags.md)

### International formatting survey

The all-enabled desktop build with the locale pack passed all **3,409 Intl
files** on the December revision. The same profile passed all **4,626 Core
Temporal files** across 9,252 executions. The default standalone build ships
English and French data with Canadian variants. Optional Intl APIs, additional
calendars, named time zones, and locale data depend on the build and host.
Temporal defaults to off. [December Intl result](reports/test262-2026-12-04.md#locale-collations-and-numbering-systems) · [Core Temporal result](reports/test262-2026-12-04.md#iso-month-day-reference-year) · [Locale data](../intl/README.md) · [Build flags](../docs/build-flags.md)

### ESP32-S31 application image size

The English-only and English/French minimal Control OS images fit in the
1 MiB factory application partition. The all-enabled desktop feature build
with JIT requires a larger partition. The measurements cover cross-compilation
and image size. Boot and peak RAM use on hardware remain unverified.
[Firmware sizes and RAM budget](../README.md#esp32-s31-firmware-sizes)

## Framework and toolchain compatibility

The framework adapters are being adapted to run upstream test sources through
JXWebView and JXNode. For headless browser suites they bundle test code and
supply runner fixtures. For desktop tooling they exercise the JXNode host
APIs, loader, and addon support. Reports record the pinned source and the
reference used for each profile. These suites require the separate Jaxcore
development workspace. [Setup and commands](README.md)

| Suite | Profile | Passed | Failed | Skipped or excluded | Blocked files |
| --- | --- | ---: | ---: | ---: | ---: |
| [React 19.3.0](reports/2026-11-26/react.json) | JXWebView, selected React client suites, 325 files attempted | 2,210 | 655 | 882 | 83 |
| [Vue 3.5.46](reports/2026-11-26/vue.json) | JXWebView, package tests, 198 files attempted | 1,645 | 412 | 0 | 68 |
| [Preact 11.1.1](reports/2026-11-26/preact-fixes.json) | JXWebView, browser and shared suites, 105 files | 1,395 | 9 | 12 | 0 |
| [Angular 20.3.0](reports/angular-20.3.0-full-acceptance.md) | JXWebView, all 71 Angular core acceptance files | 2,442 | 130 | 3 | 0 |
| [Mantine 9.5.1](reports/mantine-9.5.1-beep-studio-recheck.json) | JXWebView, selected component suites, 98 files | 2,992 | 3 | 760 | 0 |

These are the latest recorded results for the listed profiles, collected on
macOS with a 64 MiB engine heap. A blocked file produced no complete case
results. The selected files, skips, and test adapters differ across suites.

- **React and Vue.** Recorded gaps include snapshot matchers, mocks, test
  setup, renderer shims, and framework build-time flags. Bundling and adapter
  issues account for many blocked files. DOM and event discrepancies require
  focused reproduction before assigning them to the framework host or engine.
  [React and Vue setup](README.md#run-through-the-cli)
- **Preact.** Remaining cases in the recorded run cover Shadow DOM, iframe
  rendering, editable caret behavior, DOM serialization, dynamic document
  elements, and an execution-budget failure in a stress case.
  [Per-case results](reports/2026-11-26/preact-fixes.json)
- **Angular.** The Jasmine adapter registered the same 2,575 cases on
  JXWebView and Chrome. Chrome passed 2,572 and skipped three. The 130
  differences include iframe-dependent security cases, animations, and
  zone-sensitive change detection. The separate counter smoke test passed
  on both. [Per-spec comparison](reports/angular-20.3.0-full-acceptance.md)
- **Mantine.** The recheck compares JXWebView with Chrome and jsdom. Its three
  JXWebView failures involve MultiSelect RTL keyboard reordering and a Select
  accessibility assertion. The profile applies CSS assertion dispositions
  using the browser comparison. [Recheck](reports/mantine-9.5.1-beep-studio-recheck.json)

### Next.js on JXNode

The Next.js 16.5.0 profile selects 41 upstream unit-test files. JXNode with
the desktop preload and Node.js 24.19.0 each passed **381 cases across 37
files**. Four files were blocked during test preparation on both runtimes.
The stock Jest setup and production-server fixture require additional host
coverage, including `os.availableParallelism()`. The checkpoint tests a
small portion of the upstream suite. [Per-case comparison](reports/nextjs-16.5.0-core-globals.json) · [Reproduction](README.md#nextjs-on-jxnode)

JXNode also exercises a serial Jest 30.4.2 fixture with a native resolver and
Vite 8.3.8 production builds on macOS using the desktop preload. The
reported Vite comparison uses a fresh output directory because rebuilding
into an existing directory needs `fs.rmSync` coverage. Node.js APIs vary by
module and method. Native addons that depend on V8-specific interfaces require
a Node-API build to use the JXNode addon path.
[JXNode compatibility documentation](https://github.com/jaxcore/jxnode#compatibility-and-test-coverage)

## JXWebView DOM and layout

The headless runner uses pinned jsdom and Web Platform Tests (WPT) fixtures
to compare HTML behavior. Native Browse tests separately drive both embedded
WKWebView and JXWebView with Playwright. They cover the Material toggle,
preset editor, and shared Angular, React, Vue, and Preact counter flow.
The framework counter examples also exercise headless JXDOM with Jasmine
and TestBed for Angular and Vitest for React, Vue, and Preact.
[WPT setup](README.md#focused-dom-web-platform-tests) · [Browse Playwright suite](https://github.com/jaxcore/jaxcore-browse/tree/HEAD/tests/playwright) · [Interface testing guide](https://github.com/jaxcore/jaxcore-interface/blob/HEAD/docs/TESTING.md)

| Area | Recorded result |
| --- | --- |
| DOM Level 1 HTML | 179 of 185 cases passed. Four differed in attribute serialization order and two had empty test bodies. [jsdom report](reports/2026-11-27/jsdom-level1-batch2.json) |
| DOM Level 2 HTML and UI events | All 25 selected cases passed, covering links, reflected properties, and UI events. [UI event report](reports/2026-11-27/ui-events.json) |
| DOM Level 3 HTML | 92 passed, three XML cases unsupported, and seven namespace cases blocked during setup. The separate import/traversal profile passed all 53. [HTML WPT](reports/dom-level3-html-wpt.json) · [Import/traversal](reports/dom-level3-import-traversal.json) |
| DOM Level 4 HTML | All 45 traversal, 49 live Range, and 130 MutationObserver cases passed in their selected profiles. [Traversal](reports/2026-11-27/html-traversal.json) · [Range](reports/2026-11-27/html-ranges.json) · [MutationObserver](reports/mutation-observers-wpt.json) |
| Modern DOM | The selected HTML profiles passed 35 abort-signal, 14 static-range, and 10 atomic-move cases. [Abort signals](reports/abort-signals-wpt.json) · [Static ranges](reports/static-range-wpt.json) · [Atomic moves](reports/atomic-move-wpt.json) |
| CSS layout | Both JXWebView and WebKit passed the six selected Flexbox and Grid reftests at 800 × 600. [JXWebView](reports/css-layout-wpt-jxwebview-utf8-bom.json) · [WebKit](reports/css-layout-wpt-webkit.json) |

### Known host and test boundaries

| Area | Exception and reason |
| --- | --- |
| Nested browsing contexts | The host exposes iframe elements, with `contentDocument` and `contentWindow` returning `null`. Tests that render into or inspect a nested document require a second browsing context. |
| XML, XPath, and Shadow DOM | The recorded browser profiles focus on HTML. XML processing, XPath, and Shadow DOM fixtures require capabilities beyond those profiles. |
| Editing and rendering | HTML inputs and textareas support selection, and the DOM exposes live Range APIs. Rich `contenteditable` caret behavior and range geometry involve separate editing and layout support. MathML element support covers DOM and namespaces. Full equation layout and browser-grade SVG effects require separate rendering support. |
| Test tooling and reference differences | Missing snapshots, mocks, compile-time flags, or preparation dependencies can block a test before it reaches an engine assertion. CSS and DOM serialization can also differ between Chrome, WebKit, and jsdom. |
| Embedded memory and timing | The 64 MiB framework profiles are desktop test configurations. Firmware heap, stack, and execution budgets are tracked separately. Desktop integration runs do not establish device performance or memory requirements. [ESP32-S31 RAM budget](../README.md#esp32-s31-ram-budget) |
