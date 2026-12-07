# Framework compatibility verification

## Next.js on jxnode

Next.js is the first application framework in this compatibility record tested directly on jxnode. The macOS arm64 baseline for Next.js 16.5.0 selects 41 upstream files across four unit-test directories. The six roots in the upstream Jest configuration contain 2,422 tracked filenames matching its test extensions before Jest exclusions. Node and jxnode each passed all 381 cases that ran across 37 files, covering 1.53% of that file inventory. Four selected files were blocked during preparation.

| Runtime | Passed cases | Failed cases | Passed files | Failed files | Blocked files |
| --- | ---: | ---: | ---: | ---: | ---: |
| Node 24.19.0 | 381 | 0 | 37 | 0 | 4 |
| jxnode with desktop preload, before engine globals | 337 | 43 | 34 | 2 | 5 |
| jxnode with desktop preload, with engine globals | 381 | 0 | 37 | 0 | 4 |

JXScript now installs both globals lazily when creating a standard context. The portable `structuredClone` profile copies primitives, plain objects and arrays, preserving cycles, repeated references and sparse slots. It rejects nonempty transfer lists and specialized objects such as maps and dates. `TextEncoder` provides UTF-8 `encode` and `encodeInto`. The rebuilt jxnode passes the 43 previously failing route-regex and metadata cases and the one previously blocked client cache-key case. Four suites on both runtimes still require imports the esbuild profile cannot prepare. The separate stock Jest configuration and production-server fixture previously stopped during configuration at `os.availableParallelism()`.

[Updated per-case report](reports/nextjs-16.5.0-core-globals.json) · [Original baseline](reports/nextjs-16.5.0.json) · [Reproduction commands](README.md#nextjs-on-jxnode)

## Core ECMAScript Test262 baseline

**The December 4, 2026 run passed all 80,422 executions (100%).** The
pinned portable core profile reports zero failures, 6,033 skipped files,
and 4,943 excluded files. ECMA-402 coverage has a separate survey.
[December 4 runner output](reports/test262-core-2026-12-04-assignment-references.txt) · [Intl survey](#international-formatting-survey)

Assignment targets now retain their original binding when the right-hand
side introduces a new binding through direct eval or creates a previously
unresolvable global in strict mode. All 14 previously excluded tests passed
and were restored to the portable profile. The full S31 image with Browse
and Beep grew by 112 bytes to 6,719,088 bytes with the other firmware inputs
held fixed.
[Evaluation-order regression](../tests/test_evaluation_order.js)

Proper tail calls added 35 passing executions to the portable profile.
The macOS regression ran 100,000-call chains with a 16 KiB stack limit,
including mutual recursion with different frame sizes. The full S31 image
with Browse and Beep grew from 6,717,504 to 6,718,976 bytes (+1,472 bytes)
with the other firmware inputs held fixed. This engine writes bytecode
version 28 and also reads versions 25 through 27.
[Tail-call runner output](reports/test262-core-2026-12-04-proper-tail-calls.txt) · [Tail-call regression](../tests/test_tail_calls.js)

Duplicate named captures added 32 executions to the portable profile. A
focused run also included three staging files, for 38 passing executions.
The S31 full Control OS image with Browse and Beep is 6,717,504 bytes.
Relinking with the previous engine and the same remaining inputs produced
6,717,168 bytes, isolating a 336-byte increase for this change. The engine
wrote bytecode version 27 and read versions 25 and 26 at that revision.
[Duplicate capture runner output](reports/test262-core-2026-12-04-duplicate-named-captures.txt)

Inline RegExp modifiers brought 230 files into the portable profile. All
460 strict and non-strict executions passed on arm64 macOS. The same S31
Control OS full display build, including Browse and Beep, grew from 6,716,576
to 6,717,136 bytes (+560 bytes) and fits in the 8 MiB factory partition.
That engine revision wrote bytecode version 26 and also read version 25.
[Inline modifiers runner output](reports/test262-core-2026-12-04-regexp-modifiers.txt)

The current engine defers `Atomics.waitAsync()`. Its cases remain skipped in
the portable Test262 profile. Include this limitation in the next Jaxcore
Browse README update.

### Initial run and fixes

On December 1, 2026, the initial JXScript working tree at `80e0f1c`
was built in Release mode on arm64 macOS 26.1. The run used the portable
`test262.conf` profile and upstream Test262 revision
`a6f387de323eb9ae56448bdb71c5d315df631ce4`. [Test262 upstream](https://github.com/tc39/test262) · [Runner output](reports/test262-core-2026-12-01.txt)

| Result | Count |
| --- | ---: |
| Passing executions | 79,769 |
| Failing executions | 104 |
| Skipped files | 6,314 |
| Excluded files | 4,961 |

**99.87% of executed cases passed.** The 79,873 executions count strict
and non-strict variants separately where applicable. Skips and exclusions
are counted by file. The portable profile excludes ECMA-402 internationalization
tests, which have their own survey.

Of the 104 failures, 96 matched the known-error baseline. The eight new
failures come from four RegExp Unicode property-escape files for Bengali
and Makasar, each failing in both modes with `SyntaxError: unknown unicode script`.

Correcting the Bengali (`Beng`) and Makasar (`Maka`) entries in the
generated script-name table moved all eight executions to passing. The
same core profile now passes **79,777 of 79,873 executions (99.88%)** with
96 known failures, 6,314 skipped files, and 4,961 excluded files. The rerun
reported no new or changed failures. [Alias correction rerun](reports/test262-core-2026-12-01-alias-fix.txt)

Adding `Unknown` and its alias `Zzzz` to script lookup fixed the six
remaining executions in the first batch. All seven Unicode script files
in that batch pass in both modes. The full profile now passes **79,783
of 79,873 executions (99.89%)**, with 90 known failures and no new or
changed failures. The USB-host-enabled S31 Browse binary grew by 64 bytes
to 6,539,968 bytes. [Unicode script lookup rerun](reports/test262-core-2026-12-01-unicode-script.txt)

The TypedArray `subarray()` fix moved six executions to passing. A
length-tracking view omits the length argument for its species constructor,
and a custom constructor receives the view's stored byte offset even if
converting an argument detached the buffer. All 134 `subarray()`
executions passed. The full core profile now passes **79,789 of 79,873
executions (99.89%)**, with 84 known failures and zero new or changed
failures. [TypedArray subarray rerun](reports/test262-core-2026-12-01-subarray.txt)

`lastIndexOf()` now searches the surviving indices after argument conversion
shrinks a length-tracking view. `slice()` copies forward when a species
constructor returns an overlapping destination that starts later in the
source range. All **2,776 TypedArray prototype executions** passed. The full
core profile now passes **79,793 of 79,873 executions (99.90%)**, with
80 known failures and zero new or changed failures.
[TypedArray methods rerun](reports/test262-core-2026-12-01-typedarray-methods.txt)

An invalid TypedArray index now returns success without coercing the value
when the receiver differs from the TypedArray reached during lookup. The
same-receiver path still performs the required conversion. All **106
TypedArray setter executions** passed. The full core profile now passes
**79,805 of 79,873 executions (99.91%)**, with 68 known failures and zero new
or changed failures. [TypedArray setter rerun](reports/test262-core-2026-12-01-typedarray-set.txt)

Async-from-sync iterators now close an unfinished synchronous iterator when
`next()` or `throw()` yields a value whose promise resolution throws or
rejects. The caller receives the original error even if cleanup throws.
`for await…of` propagates errors from the next step without closing the
iterator a second time. All **76 wrapper executions** and **2,427
for-await-of executions** passed, with two for-await-of files skipped.
The full core profile now passes **79,817 of 79,873 executions (99.93%)**,
with 56 known failures and zero new or changed failures.
[Async-from-sync rerun](reports/test262-core-2026-12-01-async-from-sync.txt)

The RegExp `v` flag now enables Unicode code-point matching and character
property escapes. String operations also advance empty matches by code
point under `v`. All 12 flagged RegExp and String executions now pass.
The full core profile passes **79,829 of 79,873 executions (99.94%)**,
with 44 known failures. Four retained `RGI_Emoji` failures now report
an unsupported Unicode property during compilation. Emoji string
properties and the excluded Unicode Sets coverage remain open.
[Unicode v rerun](reports/test262-core-2026-12-01-unicode-v.txt)

Standalone `\p{RGI_Emoji}` atoms under the `v` flag now match complete
sequences from Unicode Emoji 17.0. All six Test262 release fixtures from
Emoji 13.1 through 17.0 pass in both modes. Re-enabling four fixtures
added eight executions. The core run now passes **79,841 of 79,881
executions (99.95%)**, with 40 known failures and zero new or changed
failures. The local test also covers lookbehind and backtracking.
The S31 Browse application binary is 6,546,736 bytes. Its linked RGI
emoji data occupies 6,295 bytes.
[Emoji rerun](reports/test262-core-2026-12-01-rgi-emoji.txt) · [Generation instructions](README.md#regexp-emoji-data)

The ECMAScript module batch cleared all nine tracked failures. Star exports now
compare the originating binding, including namespace re-exports. Top-level
await clears completed dependency state and rejects promises in dependency-first
order. The default text-module cache keeps a file's source text separate from
its executable module, and the file loader honors explicit text imports of
`.json` files. The full core profile passes **79,850 of 79,881 executions
(99.96%)**, with 31 known failures and zero new or changed failures.
[Module rerun](reports/test262-core-2026-12-01-modules.txt) · [Mixed import regression](../tests/module-import-text.js)

The evaluation-order batch cleared all 12 tracked failures. Computed object
literal keys are coerced before their values are evaluated. Simple and
destructuring assignments coerce computed target keys at the write, after
evaluating the value and any default. Keyed `var` destructuring inside `with`
resolves the target binding before reading the source property. The full core
profile passes **79,862 of 79,881 executions (99.98%)**, with 19 known failures
and zero new or changed failures.
[Evaluation-order rerun](reports/test262-core-2026-12-01-evaluation-order.txt) · [Local regression](../tests/test_evaluation_order.js)

The parser batch cleared all 13 tracked failures. A line break can separate a
class field named `get` or `set` from a generator method. Destructuring is
recognized at assignment precedence, so `#name in object` is rejected as an
assignment target. Eligible non-strict call targets follow Annex B and throw
`ReferenceError` during execution. The full core profile passes **79,875 of
79,881 executions (99.99%)**, with six known failures and zero new or changed
failures.
[Parser rerun](reports/test262-core-2026-12-01-parser-edges.txt) · [Local regression](../tests/test_parser_edges.js) · [ECMAScript Annex B](https://tc39.es/ecma262/multipage/additional-ecmascript-features-for-web-browsers.html#sec-runtime-errors-for-function-call-assignment-targets)

The legacy `with` batch cleared the last six failures in the core profile.
Reads, calls, and writes check that a resolved object binding still exists.
Reads of a vanished binding yield `undefined` in non-strict code. Strict
reads and writes throw `ReferenceError`. TypedArrays recognize `"NaN"` as a
canonical numeric index string, including writes through the prototype chain.
[With-scope rerun](reports/test262-core-2026-12-01-with-scope.txt) · [Local regression](../tests/test_with_scope.js)

With the pinned Test262 submodule checked out, run from the JXScript root:

```sh
test262_build=$(mktemp -d)
cmake -S . -B "$test262_build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$test262_build" --target run-test262 --parallel
"$test262_build/run-test262" -m -c test262.conf -a
```

### Test262 failure batches

All nine tracked batches are complete. Counts show the remaining failures
in the portable core profile.

| Suggested order | Batch | Executions | Files | What to investigate |
| ---: | --- | ---: | ---: | --- |
| 1 | Unicode script lookup | 0 | 0 | Complete. All Bengali, Makasar, and `Unknown` / `Zzzz` cases passed. |
| 2 | TypedArray methods | 0 | 0 | Complete. The `lastIndexOf`, `slice`, and `subarray` cases pass. |
| 3 | TypedArray indexed writes | 0 | 0 | Complete. Invalid-index receiver and coercion cases pass for Number and BigInt typed arrays. |
| 4 | Async-from-sync iterators | 0 | 0 | Complete. Both promise rejection paths close the iterator once and preserve the original error. |
| 5 | RegExp Unicode sets and String methods | 0 | 0 | Complete for the tracked failures. The `v` matching and String cases pass, along with all six standalone `RGI_Emoji` fixtures. The profile still excludes additional Unicode Sets grammar and string-property cases. |
| 6 | ECMAScript modules | 0 | 0 | Complete. Export-binding resolution, top-level await, and text import attributes pass. |
| 7 | Evaluation order | 0 | 0 | Complete. Computed property keys and destructuring targets are evaluated in the required order. |
| 8 | Parser edge cases | 0 | 0 | Complete. Class field ASI, private-name `in` expressions, and Annex B call targets pass. |
| 9 | Legacy `with` scope | 0 | 0 | Complete. Proxy trap order, `Symbol.unscopables`, and binding lookup after deletion pass. |
| | **Total** | **0** | **0** | |

## CSS layout WPT starter profile

**CSS handling and page layout are a primary area of improvement for JXWebView.**
Web Platform Tests (WPT) provide the regression suite for this work. The
starter profile compares each Flexbox and Grid test with its reference page.
Next coverage priorities are intrinsic sizing and overflow, CSS cascade and
media queries, and reflow and repaint after resizing or script-driven style
changes. When a real site exposes a layout problem, capture it as a focused
regression case so the fix can be verified across pages.
[Web Platform Tests](https://github.com/web-platform-tests/wpt) · [Checkout and run instructions](README.md#web-platform-tests-for-css-layout)

The pinned December 1, 2026 checkout produced **5 passes and 1 mismatch** in
JXWebView and **6 passes** in WebKit at 800 × 600. Both engines rendered all
six test and reference pairs. In the JXWebView mismatch,
`css/css-flexbox/align-items-005.htm`, the green rectangle has the expected
dimensions and no red is visible, but the rectangle starts 27 pixels lower
than in the reference. [JXWebView baseline](reports/css-layout-wpt-jxwebview.json) · [WebKit report](reports/css-layout-wpt-webkit.json)

After jxhtml `3500112c`, JXWebView passes **all six** reftests. The UTF-8
fast path previously passed the leading byte-order mark through to the HTML
parser, which opened the body before the doctype and entered quirks mode.
The desktop parser regression now checks that the same input stays in
standards mode and that a head script runs before the body exists.
[JXWebView follow-up](reports/css-layout-wpt-jxwebview-utf8-bom.json)

Reviewed: **2026-11-26**. Preact was rerun after the harness and DOM fixes
described below. React and Vue retain their earlier full runs from the same day;
they have not been fully rerun against these subsequent shared-host changes.

## Mantine 9.5.1 first component profile

Studio integration is deferred while Mantine compatibility is investigated. The initial profile covers Button, TextInput, Checkbox and Modal, including their upstream shared component checks. At a 64 MiB desktop test heap, JXWebView passed **333 of 459** cases, failed 126, and skipped none. The matching jsdom 26.1.0 reference passed all 459. These are four selected component files. [Per-case report](reports/mantine-9.5.1-style.json)

JXWebView initially passed 49 cases and failed 410. Allowing creation of HTML style elements moved 284 cases to passing. Dynamic stylesheet application and visual fidelity need separate checks. CSS modules use class-name mappings, matching upstream's identity mapping. The component suite does not establish rendered layout fidelity. [Before style-element creation](reports/mantine-9.5.1-before-style.json)

The accessibility engine is imported when its test runs so a missing browser facility does not prevent collection of the other component cases. The runner preserves these accessibility failures. Initial Chrome runs also exposed expected style-readback differences from jsdom; use the pinned jsdom reference to interpret the upstream assertions.

### Button fixes, November 29, 2026

The subsequent native desktop run passed **346 of 459**, failed 113 and skipped none; jsdom still passed all 459. Button improved from **42/55 to 44/55**, TextInput from 49/62 to 51/62, Checkbox from 47/63 to 48/63, and Modal from 195/279 to 203/279. [Updated four-file report](reports/mantine-9.5.1-button-fixes.json)

Fixes cover inline hex-color serialization (preserving custom property tokens), empty MessageChannel notifications, direct CharacterData mutation observation with optional old values, NamedNodeMap identity, Element.hasAttributes(), and HTMLHtmlElement/HTMLBodyElement interfaces. Desktop's pending timeout cap increased from 64 to 1024 so the accessibility engine can schedule its checks. S31 retains its cap of 64. The selected components' accessibility cases now pass; this does not establish complete accessibility or computed-style support. Subtree mutation observation remains unsupported.

With identical Button bundles, both native JXWebView and Chrome passed **44/55**, while jsdom passed 55/55. The same 11 CSS assertion names failed in both browser engines: background serialization, margins, padding, colors/opacity, font properties, dimensions, background properties, position, and two theme-function style checks. These upstream assertions expect jsdom's unresolved strings such as `1rem` and `var(...)`; Chrome returns resolved values. At the user's direction, these cases are now classified **won't fix: fails in Chrome also**, retaining their observed failures and errors as annotated skips. JXWebView's computed-style API also remains incomplete, so matching failure names does not establish equivalent CSS behavior. [Raw browser comparison](reports/mantine-9.5.1-button-browser.json)

### TextInput review and Chrome exclusions, November 29, 2026

TextInput passed **51/62** in both JXWebView and Chrome, with the same 11 shared CSS assertion names failing. The jsdom reference passed all 62. Accessibility, shared input properties and defaults pass in this selected file. This suite does not establish complete text editing, IME behavior or visual fidelity. [Raw TextInput comparison](reports/mantine-9.5.1-textinput-browser.json)

The [explicit exclusion list](../../jaxcore-build-cli/tests/mantine/wont-fix.json) initially covered these 22 verified cases in the pinned Button and TextInput files (Checkbox was subsequently reviewed below). Tests still run; a listed failure becomes an annotated skip with `disposition: "wont-fix"`, `observedStatus: "fail"`, the original error, reason and evidence. A future pass remains a pass. Other component files are not excluded automatically. After classification, Button has **44 passed, 0 unresolved failures, 11 won't-fix** and TextInput has **51 passed, 0 unresolved failures, 11 won't-fix**. Historical reports above retain the original failures. [Classified four-file report](reports/mantine-9.5.1-wont-fix.json)

The classified four-file rerun records **346 passed, 91 failed, 22 won't-fix skips**, and no blocked files. All 459 reference jsdom cases still pass.

### Checkbox review, November 29, 2026

The same Checkbox bundle passed **48/63** in JXWebView and **52/63** in Chrome; jsdom passed all 63. The 11 shared CSS assertions failed in both browser engines and were added to the explicit won't-fix list with comparison evidence. The scoped classified rerun records **48 passed, 4 failed, 11 won't-fix**, with no blocked files. [Raw browser comparison](reports/mantine-9.5.1-checkbox-browser.json) · [Classified Checkbox report](reports/mantine-9.5.1-checkbox-wont-fix.json)

The four unresolved cases exercise read-only controlled and uncontrolled checkbox clicks, external controlled-value updates after clicks, and Checkbox.Group clicks. Chrome passes all four. An isolated vanilla checkbox `userEvent.click()` probe reproduces `TypeError` in Testing Library's `updateSelectionOnFocus()`: it unconditionally calls the missing `document.getSelection()`. These cases fail before they establish whether read-only checkbox behavior is correct. Implementing the document Selection API is the next useful compatibility step; a fake null-returning test stub would conceal that gap. The four failures remain in scope. No renderer or DOM implementation changes were made during this review.

### Document Selection implementation, November 29, 2026

Adding the programmatic document Selection API resolves all four Checkbox interaction failures. The Checkbox rerun records **52 passed, 0 failed, 11 won't-fix**. The full selected Mantine profile records **350 passed, 76 failed, 33 won't-fix**, with no blocked files; jsdom still passes all 459. No new exclusions were added. [Checkbox rerun](reports/mantine-9.5.1-checkbox-selection.json) · [Four-component rerun](reports/mantine-9.5.1-selection.json)

`document.getSelection()` and `window.getSelection()` share a singleton Selection with one live Range. Supported operations include add/remove/get range, collapse/setPosition, collapseToStart/End, extend, setBaseAndExtent, selectAllChildren, containsNode, deleteFromDocument and stringification. Anchor/focus offsets use UTF-16, backward direction is preserved, and Range endpoints follow existing text-edit, split, normalize, insertion and removal rules. Inert documents return null. Changes queue a coalesced document `selectionchange` event, including through `onselectionchange` and direct edits to the selected Range.

Eight focused regressions pass in native JXWebView and Chrome, covering identity, live ranges, direction, content deletion, mutation tracking, invalid/foreign boundaries and events. All **45 desktop CTest targets** pass, including the article-resource HTTP fixture. [Regression source](../../jxwebview/tests/document-selection.mjs) · [Chrome comparison](reports/selection-api-chrome.json) · [Selection API specification](https://www.w3.org/TR/selection-api/)

This is programmatic HTML Selection support, shared by Mac and S31 source. Native drag highlighting, clipboard integration, layout-driven `Selection.modify()`, Shadow DOM/composed ranges, and synchronization with input/textarea selections are not implemented by this change. `containsNode()` uses DOM boundary comparisons rather than visual-equivalence calculations; browser behavior at visually equivalent boundaries can differ. Validation used the desktop headless runner; no packaged Mac app or S31 firmware was rebuilt.

Regression validation: all 44 desktop CTest targets passed (the article-resource fixture needs permission to bind localhost), plus all 24 shared-runtime tests, including four MessageChannel tests. These changes were tested in the desktop headless runner; the packaged Mac app and S31 firmware were not rebuilt in this batch.

### Beep Studio component profile, November 29, 2026

**Latest full run.** JXWebView passed 2,992 of 3,755 cases, with 760 existing exclusions and three failures deferred for Beep Studio integration. The upstream cases continue to run. [Full comparison](reports/mantine-9.5.1-beep-studio-recheck.json)

| Deferred case | Usability evidence and follow-up |
| --- | --- |
| Select — has no accessibility violations | The check flags the dropdown’s ScrollArea viewport only in JXWebView. The report truncates the axe rule. Capture the rule and check keyboard and assistive-technology access before closing this issue. |
| MultiSelect — flips bare arrow navigation in RTL layouts | The fixture fails in both engines. Arrow-key focus movement passed in JXWebView and Chrome with a real RTL document. |
| MultiSelect — flips horizontal direction in RTL layouts | The fixture fails in both engines. Alt+arrow pill reordering passed in both with a real RTL document. [RTL comparison](reports/mantine-9.5.1-multiselect-rtl-browser.json) |


Studio locks Mantine to 9.5.1 and directly imports 36 runtime components from `@mantine/core`. The `beep-studio` scope ran 98 files covering those component directories, nested subcomponents and MantineProvider utilities. The separate `useIsomorphicEffect` import has no dedicated upstream spec. [Studio component inventory](../../jaxcore-build-cli/tests/mantine/beep-studio.json) · [Reproduction command](README.md#mantine-component-tests)

| Engine | Passed | Remaining failures | Won't fix | Blocked files |
| --- | ---: | ---: | ---: | ---: |
| JXWebView, 64 MiB test heap | 2,825 | 188 | 742 | 0 |
| Chrome 156.0.8078.81 | 2,959 | 54 | 742 | 0 |
| jsdom 26.1.0 | 3,739 | 16 | 0 | 0 |

The comparison adds 709 named exclusions to the 33 previously verified cases. Each matched the same shared CSS assertion in JXWebView and Chrome and passed in jsdom. The exclusions include all 76 Modal cases previously left unresolved. The report retains each original error and the counts before classification. [Full per-case comparison](reports/mantine-9.5.1-beep-studio-browser.json) · [Exclusion list](../../jaxcore-build-cli/tests/mantine/wont-fix.json)

Seven JXWebView files initially aborted. Retries in smaller groups returned results for all seven files. Ten cases still aborted individually and count as failures. Select (86), SegmentedControl (40) and Menu (22) account for most of the 188 remaining JXWebView failures. SegmentedControl's observation errors remain failures even when Chrome fails a CSS assertion with the same test name. The 16 jsdom failures in Menu and Popover require Jest fake timers. The jsdom harness also lacks Mantine's upstream scrollIntoView mock. The profile uses CSS-module class mappings and measures style assertions and interactions. Visual layout in Studio, S31 firmware and hardware behavior were outside this run.

A subsequent run of Mantine Select 9.5.1 passed 80 of 91 cases in both native JXWebView and Chrome. The other 11 are shared CSS assertion exclusions. All 91 passed in jsdom. The DOM now exposes the Document and ShadowRoot types for root checks, puts text-selection members on input and textarea prototypes, and reads hidden input values from their current attribute. The original Studio-wide counts above describe the earlier run. [Select comparison](reports/mantine-9.5.1-select-browser.json)

SegmentedControl now passes 34 of 45 cases in JXWebView and Chrome. Both engines have the same 11 CSS assertion exclusions. All 45 pass in jsdom. Mantine's floating indicator observes changes to the root element’s `dir` attribute. JXWebView now supports direct attribute observation with a per-observer `attributeFilter`. [SegmentedControl comparison](reports/mantine-9.5.1-segmentedcontrol-browser.json)

Menu passes 86 of 97 upstream cases in both JXWebView and Chrome, and all 97 in jsdom. The 11 shared failures supply plain objects where the browser TouchEvent constructor expects Touch instances. A separate run using browser-valid touch points passed all 97 cases in JXWebView. It exercises synthetic long-press events. Physical input delivery remains unverified. The runner uses the existing legacy test clock for Mantine’s Jest timer calls. JXWebView provides repeating timers and computed z-index and user-select values. [Upstream comparison](reports/mantine-9.5.1-menu-browser.json) · [Touch fixture diff](reports/mantine-9.5.1-menu-touch-fixture.patch) · [Adjusted fixture results](reports/mantine-9.5.1-menu-touch-fixture.json)

MultiSelect’s unmodified 97-case suite gives identical JXWebView and Chrome results: 84 passes, two RTL fixture failures and 11 shared CSS exclusions. Both RTL tests redefine a property on the computed style object. With the fixture setting the document’s `dir="rtl"` instead, arrow-key focus and Alt+arrow reordering both pass in JXWebView and Chrome. The separate fixture run reports the same 11 CSS failures without the original file’s exclusions. JXWebView now exposes inherited CSS `direction` and resolves explicit HTML `dir="ltr"` and `dir="rtl"`. [Unmodified results](reports/mantine-9.5.1-multiselect-browser.json) · [RTL fixture diff](reports/mantine-9.5.1-multiselect-rtl-fixture.patch) · [RTL results](reports/mantine-9.5.1-multiselect-rtl-browser.json)

A rerun of the Slider directory cleared all 12 previously unresolved JXWebView failures. Slider passed 56 component cases and RangeSlider passed 47, each with 11 existing CSS exclusions. All 16 slider utility cases passed. Across all 141 cases, JXWebView passed 119 with 22 exclusions, jsdom passed 141, and Chrome passed 111 with eight Slider failures and the same 22 exclusions. This run used the existing rebuilt native runner. [Slider and RangeSlider results](reports/mantine-9.5.1-sliders-browser.json)

ScrollArea’s 86-case directory passes 66 cases in JXWebView and Chrome, with the same 20 existing CSS exclusions. All 86 pass in jsdom. The six earlier viewport lookup failures now pass with computed overflow-x and overflow-y. A separate native test verifies that setting scrollTop moves the content of a viewport with independent overflow declarations. [ScrollArea results](reports/mantine-9.5.1-scrollarea-browser.json)

**Ten-component follow-up.** PasswordInput, NumberInput, Popover, Radio, AccordionPanel, Loader, TabsPanel and VisuallyHidden covered the outstanding suites from the Studio inventory. RadioGroup and Switch added related control regressions. Across 542 unmodified cases, JXWebView passed 446, with 92 existing CSS exclusions and four failures. Chrome passed 440 with the same exclusions and ten failures. jsdom passed all 542. All nine cases that initially failed only in JXWebView now pass. The fixes cover a standalone EventTarget, page-defined navigator properties alongside read-only host fields, selectors up to 1,024 bytes for the accessibility scan, and computed physical and logical padding in horizontal layouts.

The four shared failures are Popover long-press fixtures that construct TouchEvent with plain objects. All four interactions passed in both browser engines using Touch instances. The original fixtures remain in the main report. Chrome’s six additional failures were in NumberInput. [Ten-suite comparison](reports/mantine-9.5.1-studio-ten-browser.json) · [Popover fixture diff](reports/mantine-9.5.1-popover-touch-fixture.patch) · [Popover browser comparison](reports/mantine-9.5.1-popover-touch-browser.json)

**Popover follow-up.** The regular Mantine adapter now converts fixture touch-point dictionaries into native Touch objects when the test window provides the constructor. All four upstream Popover touch interactions pass in JXWebView and Chrome, including short-tap cancellation, the disabled trigger and custom long-press timing. Both engines pass 37 of 39 cases with two existing CSS exclusions. jsdom passes all 39. [Regular Popover comparison](reports/mantine-9.5.1-popover-browser.json)









## Angular 20.3.0 first run

At a 64 MiB diagnostic heap, desktop JXWebView passed 101 of 104 upstream cases. Chrome passed all 104 with the same bundles. The separate counter smoke test passed in both. All 31 property-binding, 25 listener and 39 list control-flow cases passed. The attributes suite passed 6 of 9. Two failures exercise HTML title property/attribute reflection in opposite directions. The third uses an XLink namespaced attribute. A direct probe confirmed that `setAttributeNS` is missing. [Per-case report](reports/angular-20.3.0.json)

After adding HTML title reflection, the 64 MiB JXWebView rerun passed **103 of 104** upstream cases and the separate counter smoke test. The only remaining failure exercises XLink namespaced attributes. [Title reflection rerun](reports/angular-20.3.0-title.json)

The namespace implementation cleared the remaining XLink assertion. The 64 MiB desktop rerun passed **all 104 upstream cases** and the counter smoke test. [Namespace rerun](reports/angular-20.3.0-namespaces.json)

At the 8 MiB desktop test limit, the counter and all four upstream test bundles exited before returning cases. The native runner printed `null`. The test workload includes the JIT compiler and TestBed. Production app footprint and physical S31 execution remain unmeasured. [8 MiB report](reports/angular-20.3.0-8mib.json)

The expanded nine-file profile adds conditional and switch control flow, text and property interpolation, and template references. At 64 MiB, JXWebView matched Chrome on all 172 upstream cases (171 passed and one upstream-disabled ICU container case skipped). Both passed the separate counter smoke test. The Angular test bundler preserves declared function names in source so text bindings can stringify functions faithfully. [Expanded profile report](reports/angular-20.3.0-templates.json)

The fourteen-file profile adds 70 cases covering embedded views, view insertion, outputs, DestroyRef, and @let. JXWebView and Chrome each passed all 70, bringing the totals to 241 passes, one upstream skip and zero blocked files. Loading Angular’s localization initializer in the test harness resolved the shared ICU view-insertion failure. The measured macOS Release browse-test executable stayed byte-identical at 5,254,680 bytes. [Per-case comparison](reports/angular-20.3.0-views.json)

The directive and host-binding suites exercise selector matching, HTML attribute and property reflection, classes, inline styles, and rendered markup. All 98 additional cases passed on both engines (339 passes overall, one upstream skip, zero blocked files). The test adapter uses the pinned Angular core sanitization helpers and maps Jasmine object matching to the existing asymmetric matcher. The macOS Release browse-test executable was byte-identical before and after at 5,254,680 bytes. [DOM binding report](reports/angular-20.3.0-dom-bindings.json)

The view-container and content-projection files add 78 and 63 cases. Initially Chrome passed all 141 and JXWebView passed 140. Attaching directives to a dynamically created component exposed alphabetical ordering of ordinary attributes in JXWebView’s HTML serialization. Preserving their insertion order fixed that case. All eighteen suites now match Chrome (480 passes, one upstream skip, zero blocked files). Using the same macOS Release build directory and toolchain, the headless browse-test executable went from 5,254,680 to 5,253,048 bytes (−1,632). Its Mach-O __text section went from 2,397,144 to 2,395,828 bytes (−1,316). [View-container and projection comparison](reports/angular-20.3.0-projection.json)

The styling suite adds 118 cases, including its browser-only stylesheet checks. Chrome passed all 118 initially, and JXWebView passed 98. Live inline declaration enumeration, computed width, and rebuilding author styles in document order after style-element mutations brought JXWebView to 118/118. All nineteen suites matched case by case (598 passes, one upstream skip, zero blocked files). The macOS Release browse-test executable grew from 5,253,048 to 5,273,240 bytes (+20,192), and its Mach-O __text section grew from 2,395,828 to 2,400,396 bytes (+4,568). [Styling baseline](reports/angular-20.3.0-styling-before.json) · [Full comparison](reports/angular-20.3.0-styling.json)

### Full Angular core acceptance suite

The default runner discovers all 71 upstream spec files. Both engines registered 2,575 cases using Jasmine 5.9.0, including three upstream-disabled cases. Chrome 156 passed all 2,572 enabled cases. Desktop JXWebView at 64 MiB passed 2,442 and failed 130 across 14 files. Both passed the separate counter smoke test. Of the 71 files, 55 passed every case, 14 had a failure, and two had only passes and upstream skips. All 41 previously blocked files returned case results, and the six cases that previously failed in the Jasmine adapter passed on both engines.

The largest differences were the 74 security-suite cases exercising DOM property reads and the 25 animation-suite cases. Another 18 failures in change detection and after-render hooks read `innerText`. [All differing cases and errors](reports/angular-20.3.0-full-acceptance.md) · [Per-case results](reports/angular-20.3.0-full-acceptance.json) · [Rerun instructions](README.md#angular-acceptance-tests)

## JXWebView DOM Level 1

On 2026-11-27 the desktop JXWebView runner passed **179 of 185** cases in jsdom 31.0.1’s Level 1 HTML suite with an 8 MiB QuickJS heap. Four cases failed, two empty upstream test bodies were skipped, and zero cases were blocked. All four failures enumerate the same two attributes. JXWebView returns `class, title` where the fixture expects `title, class`, including on a cloned element. Both attributes survive the clone. Attribute ordering remains a known difference. S31 hardware execution was outside this run. [HTML results](reports/2026-11-27/jsdom-level1-batch2.json) · [Baseline and implementation history](reports/2026-11-27/jsdom.md)

### Level 1 Core review

The separate Core file contains 372 cases using XML fixtures. Of these, 174 share an exact name with the HTML suite. Of the remaining **198**, another **173** have a corresponding HTML case named with an `hc_` prefix. Some pairs exercise different methods despite their matching names. The final **25** include 11 processing-instruction cases outside JXWebView’s HTML scope and 14 candidates with HTML equivalents. The full Core suite has no JXWebView pass/fail count. [Pinned Core source](https://github.com/jsdom/jsdom/blob/a9029cfca4672f5d8e910b5b33938839a4b326ed/test/to-port-to-wpts/level1/core.js)

Eleven focused checks using HTML nodes passed on desktop JXWebView. They are separate from the 185 upstream HTML cases.

| Behavior reviewed | Coverage decision |
| --- | --- |
| `createTextNode` with `0`, `false`, `null`, `NaN`, explicit `undefined`, and the empty string | A permanent test checks the resulting string for each of the six inputs. |
| `parent.insertBefore(child, child)` | A permanent test checks the returned node, sibling identity, order, and child count. |
| CharacterData counts and offsets | Negative counts on `deleteData` and `replaceData` consumed the rest of the text. Invalid offsets on `insertData` and `replaceData` raised `IndexSizeError` and preserved the original text. A permanent test covers both edits and checks the text after each rejected offset. Negative-count `substringData` already has HTML assertions. |
| Attribute nodes, text splits, and empty collections | An attached attribute had null parent and siblings. Removal returned its value. Splitting text placed the tail before the existing element sibling, and a new element had zero children. Existing HTML and native tests already cover much of this behavior. |
| Doctype and XML-specific fixtures | Existing native tests exercise the parsed HTML doctype. Skip XML document-type names and processing-instruction fixtures for this profile. |

**DOM Level 1 HTML pass closed on 2026-11-27.** All nine cases in JXWebView’s native `dom-level1` suite passed on desktop, including the three permanent regressions above. The four upstream attribute-order failures remain recorded in the HTML profile.

## JXWebView DOM Level 3 HTML

**Complete for the agreed Browse HTML scope.** JXWebView supports structural node equality, document URI, namespace-aware DOM operations, dynamic doctypes and inert HTML parsing. XPath and XML processing are deferred. The focused WPT results below retain three unsupported cases and seven blocked cases.

### November 30, 2026 baseline

The HTML scope covers selected Level 3 Core behavior still exposed by modern browsers. Web Platform Tests (WPT) provide the behavioral baseline, and jsdom provides a second implementation. The historical W3C Core recommendation also covers XML facilities. Test262 covers ECMAScript, including the language and built-ins under QuickDOM. [WHATWG DOM](https://dom.spec.whatwg.org/) · [W3C Level 3 Core](https://www.w3.org/TR/DOM-Level-3-Core/core.html) · [Test262 scope](https://github.com/tc39/test262/blob/a6f387de323eb9ae56448bdb71c5d315df631ce4/README.md)

The pinned jsdom 31.0.1 checkout (`a9029cfca4672f5d8e910b5b33938839a4b326ed`) contains Level 3 Core XML fixtures and an XPath suite, with no runnable Level 3 Core suite in that directory. All **162 XPath tests passed in jsdom**, including tests of its internal tokenizer and evaluator. JXWebView has no public XPath API. Use public XPath WPT fixtures for a future comparison. [jsdom XPath suite](https://github.com/jsdom/jsdom/blob/a9029cfca4672f5d8e910b5b33938839a4b326ed/test/to-port-to-wpts/level3/xpath.js) · [XPath WPT](https://github.com/web-platform-tests/wpt/tree/f4d3f2eba09697ebcb2f338b8f2d709a3ce85217/domxpath)

On macOS arm64 at an 8 MiB test heap, JXWebView passed **51 of 53** cases in the existing `import-traversal` WPT profile. The adapter reports 50 passes, two failures and one jsdom reference failure that JXWebView passes (`getElementsByName` namespace filtering). The two JXWebView failures cover importing a namespaced `Attr` and importing a newly created `DocumentType`. Importing the page’s parsed doctype and the upstream `wholeText` case passed. Focused probes also passed HTML element import and adoption with descendant ownership, identity and document position in a simple tree, text normalization, `baseURI` exposure, and creation of SVG and MathML elements. [Pinned WPT import tests](https://github.com/web-platform-tests/wpt/blob/f4d3f2eba09697ebcb2f338b8f2d709a3ce85217/dom/nodes/Document-importNode.html) · [Runner reproduction](README.md#focused-dom-web-platform-tests)

| Original priority | Work identified | Baseline evidence |
| --- | --- | --- |
| 1 | Add `Node.isEqualNode()` and `Document.documentURI` for live and detached documents. Cover deep comparison, attribute order independence, and document URI versus base URI. | Both APIs are absent in JXWebView and present in jsdom. |
| 2 | Add namespace-aware element and attribute identity. Support qualified names, `Attr` namespace/prefix/local name, the `*AttributeNS` methods and namespace lookup. Preserve this data through clone, import, adoption and serialization. | Arbitrary `createElementNS()` namespaces are rejected. XLink attribute round-trip and default namespace lookup fail. The Angular namespace rerun subsequently passed its XLink assertion. |
| 3 | Add inert document creation and parsing where needed. Start with `createDocumentType()` for the failing import case. Assess `createDocument()` and `XMLDocument`, CDATA, processing instructions, `DOMParser` and `XMLSerializer` together for XML support. | The parsed HTML doctype already imports. Dynamic doctype creation and the listed XML interfaces are absent. `DOMParser` is also absent for `text/html`. |
| 4 | Evaluate XPath as its own public API, including `evaluate`, compiled expressions, namespace resolution and result types. | jsdom passes its XPath suite. JXWebView lacks `document.evaluate()` and the XPath interfaces. |

The attached-`Attr` adoption probe diverged between the two hosts. Both returned the same attribute and changed its `ownerDocument`. JXWebView detached it from its element, while jsdom left it attached. Check this against the living standard and browser behavior before changing it. [DOM adoption algorithm](https://dom.spec.whatwg.org/#concept-node-adopt)

A historical Core conformance claim would also require reviewing `DOMConfiguration` and `normalizeDocument()`, node renaming and user data, XML Base and legacy XML metadata, ID typing, and schema and entity behavior. Neither tested host exposes `normalizeDocument()`, `renameNode()`, node user data, or the legacy `LSParser` and `LSSerializer` factories. Load and Save is its own recommendation. Use the modern DOM and UI Events WPT suites for event compatibility. This review measured a focused desktop profile and probes. It leaves full Level 3 conformance and hardware behavior unmeasured. [W3C Level 3 Core](https://www.w3.org/TR/DOM-Level-3-Core/core.html) · [W3C Load and Save](https://www.w3.org/TR/DOM-Level-3-LS/) · [UI Events](https://w3c.github.io/uievents/)

### HTML implementation follow-up

JXWebView now exposes structural node equality and document URI on live and detached HTML documents. Namespace-aware element and attribute operations preserve qualified names and attribute identity through parsing, mutation, cloning, import and adoption. Inert HTML parsing uses `DOMParser.parseFromString(markup, "text/html")` and the existing 16 KiB parser limit. It preserves the doctype, document-level comments and quirks mode. `createDocumentType()` can also create a detached doctype for insertion or import. [Native regressions](../../jxwebview/tests/dom-level3-html.mjs)

The desktop `dom-level3-html` WPT profile at 8 MiB records **92 passed, 0 failed, 3 unsupported and 7 blocked**. The three unsupported callbacks require XML creation or processing instructions. Seven namespace cases could not register after the fixture reached `new Document()`. All 102 callbacks passed in jsdom. The `import-traversal` rerun passes **all 53** cases in JXWebView, including both earlier import failures. The adapter records 52 passes and one jsdom reference failure that JXWebView passes. [HTML WPT results](reports/dom-level3-html-wpt.json) · [Import and traversal rerun](reports/dom-level3-import-traversal.json) · [Reproduction command](README.md#focused-dom-web-platform-tests)

All seven new native cases passed. The initial desktop run passed 45 of 46 targets, including the loopback article fixture with permission to bind localhost. After restoring `navigator.platform` to `Mac` on macOS, the navigator fixture passed along with all 45 targets in the rerun excluding the loopback fixture. Hardware behavior remains unverified.

## JXWebView DOM Level 4 HTML review

The 2015 W3C DOM4 recommendation consolidates Core, selectors, traversal, ranges and event dispatch. It adds `MutationObserver` and DOM tree convenience methods. The proposed Browse HTML profile uses the living DOM algorithms and pinned WPT cases for current behavior. The agreed XPath and XML deferrals still apply. [W3C DOM4](https://www.w3.org/TR/2015/REC-dom-20151119/) · [WHATWG DOM](https://dom.spec.whatwg.org/)

On macOS arm64 with an 8 MiB test heap, the existing profiles produced these JXWebView outcomes. The passed totals include cases that JXWebView passed where jsdom 31.0.1 failed. [Reproduction command](README.md#focused-dom-web-platform-tests)

| Pinned WPT profile | Passed | Failed | Unsupported | jsdom reference failures |
| --- | ---: | ---: | ---: | ---: |
| `convenience` | 1,638 | 2 | 0 | 5 |
| `html-traversal` | 45 | 0 | 0 | 0 |
| `html-ranges` | 49 | 0 | 0 | 1 |
| `event-dispatch` | 14 | 0 | 4 | 0 |
| `html-event-listeners` | 19 | 0 | 0 | 0 |

The two convenience failures cover the `:invalid` selector and appending a comment directly to the renderer-managed page document. A separate probe found that malformed selectors such as `[` and `:not(` return null from `querySelector()` in JXWebView. jsdom throws `SyntaxError`. The four unsupported event cases require cloning the live page document or constructing a document with `new Document()`. [Selectors and DOM APIs](https://dom.spec.whatwg.org/#scope-match-a-selectors-string)

### MutationObserver implementation

JXWebView supports subtree observation, namespaced attribute and character-data old values, and `MutationRecord` with static node lists. Overlapping registrations produce one record per observer, with the old value when any matching registration requested it. Removed subtrees remain observed through the next delivery checkpoint, and callbacks run in observer creation order. Markup replacement through `innerHTML` and `outerHTML` emits child-list records. [Observer source](../../jaxcore-browse/native/browse-mutations.js) · [DOM mutation observers](https://dom.spec.whatwg.org/#mutation-observers)

At an 8 MiB test heap, JXWebView passed **all 130 cases** across 11 pinned HTML and JavaScript WPT files. The adapter reports 115 passes plus 15 jsdom reference failures that passed in JXWebView. Eleven reference failures concern callback order or removed subtrees. Four concern cross-realm `TypeError` checks in the jsdom harness. Chrome 156.0.8078.81 passed all 18 callback-order and removed-subtree cases. All five new native cases and all 47 desktop CTest targets passed. On hardware, observer behavior and memory usage remain unverified. [WPT report](reports/mutation-observers-wpt.json) · [Native regressions](../../jxwebview/tests/mutation-observers.mjs)

The remaining review items are selector validation and document-level comment operations. This is a focused baseline. A full DOM4 WPT sweep and hardware validation remain open.

## JXWebView modern DOM review

After DOM4, the standards track continues as the WHATWG DOM Living Standard. There is no formal DOM Level 5 recommendation. Use focused modern HTML profiles to track JXWebView coverage. XPath and XML processing remain deferred. [W3C DOM index](https://www.w3.org/DOM/DOMTR) · [WHATWG DOM](https://dom.spec.whatwg.org/)

Focused desktop probes at an 8 MiB test heap compared JXWebView with jsdom 31.0.1. They produced the following baseline before implementation.

| Area | JXWebView observation | Proposed scope |
| --- | --- | --- |
| Abort APIs | Abort removes listeners registered with `{ signal }`. `AbortSignal` lacks `EventTarget` inheritance, `onabort`, `timeout()` and `any()`. Its default reason is an `AbortError`-named `Error`. jsdom supplies the tested APIs and uses a `DOMException` for the default reason. | Bring signal events, reason, timeout and composition into line with the standard. Retest fetch cancellation and abortable listeners. [Abort algorithms](https://dom.spec.whatwg.org/#aborting-ongoing-activities) |
| Range snapshots | Live Range and programmatic Selection are already covered. `StaticRange` and `AbstractRange` are absent in JXWebView and present in jsdom. The two engines lack `InputEvent.getTargetRanges()` in the tested profiles. | Add static boundary snapshots and validate constructor and mutation behavior. Evaluate editing target ranges with the input pipeline. [Pinned StaticRange tests](https://github.com/web-platform-tests/wpt/blob/f4d3f2eba09697ebcb2f338b8f2d709a3ce85217/dom/ranges/StaticRange-constructor.html) |
| State-preserving moves | `moveBefore()` reparented a node and preserved input focus in the probes. It fired `disconnectedCallback()` and `connectedCallback()` for a custom element that defined `connectedMoveCallback()`. The pinned jsdom has no `moveBefore()`. | Use browser WPT coverage for observer records, ranges, focus, and custom element move reactions. [Pinned move tests](https://github.com/web-platform-tests/wpt/tree/f4d3f2eba09697ebcb2f338b8f2d709a3ce85217/dom/nodes/moveBefore) |
| Shadow DOM | Autonomous custom elements are supported. JXWebView lacks `attachShadow()` and slot assignment. Both are present in jsdom. | Scope shadow trees, slot assignment, event retargeting, focus, and style/rendering together if a Browse application needs them. [DOM shadow trees](https://dom.spec.whatwg.org/#shadow-trees) |

### Abort signals, static ranges and atomic moves

- `AbortSignal` now inherits from `EventTarget`, fires trusted abort events, supports `onabort`, and defaults to an `AbortError` DOMException. `timeout()` uses the host timer and yields a `TimeoutError` DOMException. `any()` preserves the source reason and sets dependent reasons before dispatching events. Fetch cancellation runs through the internal abort steps; a mock transport check verified cancellation of an existing host request and rejection with the composed reason. [Abort signal WPT report](reports/abort-signals-wpt.json)
- `Range` and `StaticRange` share the `AbstractRange` getters. A `StaticRange` retains its original boundary nodes and offsets through edits and accepts inverted or disconnected endpoints. `InputEvent.getTargetRanges()` remains a separate editing API. [Static range WPT report](reports/static-range-wpt.json)
- `moveBefore()` preserves input focus and text selection when the input remains focusable. It calls `connectedMoveCallback()` for registered custom elements, falling back to disconnect and connect callbacks when needed. It runs the Range and NodeIterator pre-remove steps and reports removal and insertion to mutation observers, including when moving a node before itself. Detached HTML documents can move comments. The live page document still restricts renderer-managed child edits. [Atomic move WPT report](reports/atomic-move-wpt.json)

At 8 MiB on macOS arm64, JXWebView passed **35 AbortSignal, 14 StaticRange and 10 atomic move cases**. Three StaticRange cases use XML fixtures and one move case uses Shadow DOM. The StaticRange adapter omits processing-instruction setup and preserves the HTML assertions. The move adapter supplies the test page's three named element globals. jsdom 31.0.1 passed the selected abort and range cases and lacks `moveBefore()`. All eight focused regressions passed in JXWebView and Chrome 156.0.8078.81. All 48 desktop CTest targets passed, along with all 49 selected live Range and all 130 MutationObserver cases in JXWebView. Hardware validation remains open. [Focused regressions](../../jxwebview/tests/modern-dom.mjs) · [Reproduction commands](README.md#focused-dom-web-platform-tests)

The DOM4 selector and live-document gaps remain open. Shadow DOM stays outside this implementation profile.

## JXWebView HTML event dispatch

On 2026-11-27 the desktop runner recorded **14 passed, 4 unsupported, 0 failed, and 0 blocked** in the focused upstream event-dispatch profile. All 18 cases passed in reference jsdom. JXWebView runs the bubbling and non-bubbling checks on the live HTML document and on a detached document made with `document.implementation.createHTMLDocument()`. [Event dispatch report](reports/2026-11-27/event-dispatch.json)

| Unsupported fixture | Cases | Reason |
| --- | ---: | --- |
| `In window.document.cloneNode(true)` | 2 | Both fixtures require a deep clone of the live page document before they can dispatch an event. JXWebView supports cloning element subtrees. |
| `In new Document()` | 2 | Both fixtures construct an XML document. The JXWebView profile covers HTML documents. |

These exclusions apply to the two named fixtures in `Event-dispatch-bubbles-true.html` and `Event-dispatch-bubbles-false.html`. Other cases using those files or APIs retain their normal outcomes.

## JXWebView HTML event and layout APIs

JXWebView exposes the current HTML dispatch path through `event.composedPath()`. Listeners registered with `{signal}` are removed when the signal aborts. Focus transitions expose the opposite element through `FocusEvent.relatedTarget`.

`Element.getBoundingClientRect()` returns a viewport-relative snapshot of the rendered border boxes. `getComputedStyle(element)` returns a live, read-only view of seven renderer properties: `display`, `position`, `visibility`, `text-align`, `box-sizing`, `font-size`, and `color`. Queries for other properties through `getPropertyValue()`, detached elements, and pseudo-elements return an empty string. [Native regression tests](../../jxwebview/tests/event-layout.mjs)

The JXWebView HTML profile intentionally omits JavaScript APIs for inspecting and editing stylesheet rules, including `document.styleSheets`, `CSSStyleSheet.cssRules`, `insertRule()`, and `deleteRule()`. Treat upstream cases that require these APIs as unsupported. Tests for applying CSS rules, changing classes or inline styles, and reading supported computed properties remain in scope.

HTML elements expose integer border-box dimensions through `offsetWidth` and `offsetHeight`. Elements also expose `clientWidth`, `clientHeight`, `clientLeft`, and `clientTop`. The root element reports viewport client dimensions in standards mode, and the body does so in quirks mode. `getClientRects()` returns an indexed, iterable snapshot of rendered fragments in viewport coordinates. `document.elementFromPoint(x, y)` uses the same renderer hit test as native pointer input, including stacking order and scroll offsets. The renderer currently has no CSS `pointer-events: none` filtering. [Layout regression tests](../../jxwebview/tests/layout-metrics.mjs)

JXWebView also supports instant document scrolling through `scrollIntoView()`, including block and inline alignment. `matchMedia()` evaluates the renderer’s media queries and delivers `change` when a resize changes the result. The primary pointer is coarse on the S31 touchscreen and fine on macOS. Attaching a USB mouse to S31 also delivers mouse pointer events.

Text controls dispatch `beforeinput` and `input` for host edits. The desktop text editor forwards marked-text composition start, update, and end; the S31 keyboard retains its printable ASCII editing model. Mouse input delivers pointer events alongside compatibility mouse events. S31 touch contacts have separate pointer IDs and keep their original target through movement, release, or cancellation. The `scrollIntoView()` profile covers instant document scrolling.

### Scrolling, capture and text selection

HTML apps can read `scrollWidth` and `scrollHeight`, set `scrollLeft` and `scrollTop` on overflow panels, and use `document.scrollingElement` for the viewport. Native tests exercise nested scroll clamping, hit testing after scrolling, and offset preservation when layout changes. Active mouse and touch pointers support `setPointerCapture()`, `releasePointerCapture()`, and `hasPointerCapture()`. The native input test covers event ordering through a mouse drag outside the target and automatic release.

Inputs and textareas support `select()`, `setRangeText()`, `selectionDirection`, and the direction argument to `setSelectionRange()`. The upstream text-selection profile passes all 137 cases. A native regression also awaits a detached control’s `onselect` handler, checks that the queued event is trusted, and verifies that public redispatch clears trust. The scrolling and pointer-capture checks are JXWebView native tests. [Upstream text-selection results](reports/2026-11-27/text-selection.json)

### HTML traversal, ranges and resize observation

`TreeWalker`, `NodeFilter`, and `NodeIterator` support filtered HTML tree walks. The traversal WPT profile passes all 45 cases, including removal during an active iterator filter. Listener tests cover the capture option, listener objects, and cancellation. The additional listener profile passes all 19 cases in the normal batch. Listener exceptions reach the window as cancelable `ErrorEvent` objects carrying the thrown value. Later listeners continue to run. [Traversal results](reports/2026-11-27/html-traversal.json) · [Listener results](reports/2026-11-27/html-event-listeners.json)

`document.createRange()` and `new Range()` expose live boundaries, comparisons, text conversion and HTML content operations. JXWebView passed all 49 selected Range cases. The reference jsdom runtime failed one text-normalization assertion that JXWebView passed. Text selection across the page and pixel geometry for a text range are separate APIs outside this profile. [Range results](reports/2026-11-27/html-ranges.json)

`ResizeObserver` delivers HTML content-box and border-box changes after animation callbacks. The native frame test exercises initial sizing, duplicate registration, a size change, idle observation and disconnect. Upstream's non-element rejection test passed on JXWebView; the reference jsdom runtime lacks the constructor. [Resize WPT result](reports/2026-11-27/html-resize.json) · [Native frame test](../../jxwebview/tests/resize-observer.cpp)

### HTML links, element properties and UI events

Anchor URL components follow the owning document’s current base URL. Setting a component updates the anchor’s `href`. Anchors also reflect `target`, `rel`, `download`, `hreflang`, and `type`. HTML elements reflect `accessKey`, and images reflect `alt`, `useMap`, and the boolean `isMap`. A focused desktop check passed 25 selected jsdom Level 2 HTML cases using detached HTML fixtures with their original file base URLs. The full Level 2 HTML suite has no baseline yet. [Native URL and property regressions](../../jxwebview/tests/base-uri.mjs)

`UIEvent` supplies `view` and `detail` to mouse, pointer, wheel, keyboard, input, composition, and focus events. Mouse events expose `screenX` and `screenY` separately from viewport coordinates. Event construction records `timeStamp` on the same clock as `performance.now()`. JXWebView passed all nine cases in the focused `ui-events` WPT profile. Reference jsdom passed the five input-constructor tests and failed the four timestamp comparisons. [Upstream UI event results](reports/2026-11-27/ui-events.json) · [Native mouse test](../../jxwebview/tests/mouse.cpp)

## Preact Material browser suite, November 30, 2026

The macOS Browse integration suite passed **7 of 9 scenarios** with Preact 10.26.9 and `preact-material-components` 1.6.1. The fixture exercises 32 catalog entries. The preset-editor workflow checks state and markup for 30 components, and the native input phase checks Button and Checkbox. [Fixture and test command](../../jaxcore-interface/examples/web-examples/preact-material-test/README.md) · [Browser runner](../../jaxcore-browse/tests/macos/material-browser.mjs)

| Scenario | Result | Coverage |
| --- | --- | --- |
| Local HTML drop in Desktop (1024 × 768) | Pass | Field sizing, native waveform selection, text editing and checkbox focus transfer. |
| Local HTML drop in Control (480 × 480) | Pass | Same local form checks. |
| Local manifest launch in Control (480 × 480) | Pass | Same local form checks. |
| Control URL, mouse (480 × 480) | Execution limit | The preset-editor workflow stopped during Tab, step 26 of 30. |
| Control URL, emulated touch (480 × 480) | Execution limit | The preset-editor workflow stopped during Tab, step 26 of 30. |
| Isolated JXWebView Desktop (1024 × 768) | Pass | 30/30 editor checks. Native click, checkbox label toggle and Space activation passed. |
| WebKit Desktop (1024 × 768) | Pass | 30/30 editor checks. Native click, checkbox label toggle and Space activation passed. |
| Covered button | Pass | The driver identified the covering element before sending input. |
| Isolated renderer stop | Pass | Browse detected the stopped renderer. |

Both Control URL scenarios reported `JavaScript execution time limit reached` before returning component results or reaching native input. The run records two interrupted scenarios and leaves the Control URL mouse and emulated-touch checks unverified. The suite ran on macOS 26.1 on arm64. Physical device behavior remains unverified. [Preset-editor assertions](../../jaxcore-browse/tests/macos/material-editor-flow.js) · [Native driver assertions](../../jaxcore-browse/tests/macos/material-driver.h)

## Fresh full-suite results

These are macOS host tests using Jaxcore QuickJS and the headless JXWebView,
with a **64 MiB JavaScript heap limit**. They measure the framework, engine, DOM
implementation and test adapter together. They are not S31/NRF54 hardware
results or evidence that these suites fit in a microcontroller's memory.

| Framework | Version | Passed cases | Failed cases | Skipped cases | Files attempted | Files with results | Blocked files: bundle / execution |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| React | 19.3.0 | 2,210 | 655 | 882 | 325 | 242 | 70 / 13 |
| Vue | 3.5.46 | 1,645 | 412 | 0 | 198 | 130 | 42 / 26 |
| Preact | 11.1.1 | 1,395 | 9 | 12 | 105 | 105 | 0 / 0 |

Sources for this run:

- [React full report](reports/2026-11-26/react.json): source Jest discovery with the published development client and checkout test helpers.
- [Vue full report](reports/2026-11-26/vue.json): complete configured discovery under the checkout's packages, with source aliases and Vue setup hooks.
- [Preact post-fix full report](reports/2026-11-26/preact-fixes.json): all configured browser/shared suites, with upstream's private-property mapping applied to source and white-box tests. Node-only and TypeScript suites are excluded by this profile.
- [Run provenance](reports/2026-11-26/provenance.json): host, Node version, framework commits/local changes, engine HEAD/local changes, binary and source hashes, and exact commands. The engine had local changes; its HEAD alone does not identify the tested code.

For the earlier baseline, all suites initially ran concurrently. Preact encountered an additional render
registration timeout, so its complete suite was rerun alone. React was also
rerun alone after an additional event-suite timeout. The table uses those
isolated React/Preact runs and the completed Vue run. The `*-concurrent.json`
reports are retained as diagnostics, not added to the baseline totals.
The Preact row now supersedes that earlier run with the post-fix report and
[post-fix provenance](reports/2026-11-26/preact-fixes-provenance.json). Execution
limits are unchanged. The interrupted core render file is recovered case by
case in fresh pages: its stress case fails explicitly instead of hiding the
rest of the file. The report retains the initial file error and recovery mode.
This mode does not establish shared-page lifecycle equivalence for that file.

Counts were checked against the individual case rows in each report. A blocked
file produces no complete set of case results; its unknown cases are **not**
counted as failed or skipped. Interruption may hide cases that ran before the
file stopped. Skips include upstream skips and feature gates; they are not
automatically intentional Jaxcore API exclusions. The suites differ in scope,
so these totals should not be used as comparative framework scores.

Earlier focused checks (not rerun or added to the full-suite totals above):

- Preact shared core: **26 passed, 0 failed, 0 skipped**, across four files; these cases are included in the full Preact baseline, not additional passes.
- React timer/`act` integration: two cases passed through the relocated checkout. This is a focused check, not a replacement full React run.
- Vue `reactivity/effect`: **69 passed, 1 failed, 0 skipped**. Deep effect recursion exceeded the stack limit. The fresh full report above now supersedes this one-file check as the baseline.

### Change from the preceding full-suite baseline

| Framework | Passed delta | Failed delta | Skipped delta | Blocked-file delta |
| --- | ---: | ---: | ---: | ---: |
| React | 0 | 0 | 0 | 0 |
| Vue | 0 | 0 | 0 | 0 |
| Preact | +162 | -33 | +2 | -2 |

These are differences in reported totals, not a count of individually fixed
bugs. When a file stops before returning results, all of its case totals may
disappear. Historical reports remain in `jaxcore-build-cli` and `reports/2026-11-26`.
The two additional skips are upstream-declared cases newly visible from the
previously blocked file, not new Jaxcore exclusions.

## What is incompatible, and why

### Intentional exclusions or explicitly limited features

| Feature | Current boundary | Reason / implication |
| --- | --- | --- |
| `Intl` | Run tests for built-in number/date formatting in English, French and their Canadian variants. | React, Vue and Preact example component tests exercise this subset. See the [Test262 Intl survey](#international-formatting-survey). |
| `DisposableStack`, `Atomics.waitAsync()` | Excluded from the documented React profile. | They are not supported contracts for these tests. The policy says to identify and skip individual cases requiring them, while retaining feature-detection/fallback tests. Do not infer that the engine lacks every related primitive. |
| MathML | **DOM nodes and namespaces are supported on Mac/S31; equation typesetting is outside scope.** | Creating/querying a `MathMLElement` is different from laying out a mathematical equation. A blanket “MathML unsupported” label would be incorrect. |
| Nested iframe documents | Element/type checks exist; `contentWindow` and `contentDocument` are null. | A second browsing context is outside the supported Browse subset. Upstream iframe-rendering tests can legitimately fail. |
| Full SVG rendering | Draw's shape subset is supported; filters, masks and declarative animation are outside that subset. | DOM namespace support does not imply a full browser graphics/compositing engine. |
| Attribute serialization order | Attribute values are retained, but browser insertion order is not promised. | Some upstream string comparisons fail even when attributes are present and correct. |
| Node/server/build infrastructure inside WebView | Node filesystem/stream/process infrastructure and framework compiler/build tooling are not provided by the client test host. | Node-dependent SSR, React Flight/Fizz and Vue SFC/compiler suites can fail to bundle. Their tooling belongs on the desktop/build server unless a specific embedded use is deliberately added. This does not mean every SSR helper is unsupported. |

The React 19.3.0 reconciler fixtures named `Intl` exercise a locally defined context component. The runner audit found no individual Intl skip to remove in the React, Vue or Preact adapters. The historical framework totals above retain their original scope.

### International formatting survey

The December 2 arm64 macOS rerun tested eight groups, including DisplayNames,
under `TZ=UTC`. The four cross-realm constructor tests now pass. With the
Browse locale packs loaded, all three previously failing hour-cycle files pass
as well.

| Profile | Passed | Failed | Skipped |
| --- | ---: | ---: | ---: |
| Built-in locale data | 585 | 13 | 65 |
| Browse locale packs | 588 | 10 | 65 |

The named-time-zone fixture now passes with `Intl.supportedValuesOf("timeZone")`.
In a separate run, 24 of 25 `Intl.supportedValuesOf` files passed. The remaining
enumeration file requires the full era/month-code calendar set. The ten
remaining failures in the pack-enabled survey cover additional calendar IDs
and aliases, historical era boundaries, lunisolar dates and leap months,
`relatedYear` and `yearName` parts, and range part attribution. The 65
Temporal-dependent files remain skipped. To repeat the pack-enabled run
with an existing directory of compiled `.jxl` files:

```sh
JAXCORE_TEST_LOCALE_DIR=/absolute/path/to/locales make test262-intl
```

The same ten calendar fixtures passed nine on Node 24.19.0 with ICU 78.3.
The era fixture still fails there because dates before and after the Islamic
epoch both produce the same era label in the Islamic civil calendar. A desktop
ICU adapter would need calendar selection, localized field extraction for
`formatToParts`, and date-interval field positions for range parts. Locale packs
currently carry Gregorian patterns and labels. Embedded support would also
need calendar arithmetic and data sized for the device's flash and heap.

The earlier survey below records the historical baseline and implementation
progress.


On November 29, 2026, all three example apps passed their new formatting component test on Mac JXWebView. React used react-i18next interpolation, Vue used the vue-i18n composer's `n()` and `d()`, and Preact rendered native locale-method output. Each asserted the rendered Canadian French CAD amount and leap-day UTC date. From the workspace root, run `npm test --prefix jaxcore-interface/examples/jaxcore-react-counter` and repeat for `jaxcore-vue-counter` and `jaxcore-counter` (Preact).

The bilingual macOS JXScript build ran seven Test262 Intl groups at revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`. The survey counts upstream test files in the runner's default mode.

| Test262 group | Passed | Failed | Skipped |
| --- | ---: | ---: | ---: |
| Collator | 64 | 1 | 0 |
| String localeCompare | 10 | 0 | 0 |
| NumberFormat | 252 | 1 | 0 |
| DateTimeFormat | 168 | 15 | 65 |
| Number locale method | 7 | 0 | 0 |
| BigInt locale method | 11 | 0 | 0 |
| Date locale methods | 12 | 0 | 0 |
| **Total** | **524** | **17** | **65** |

Mac regional-zone support moved two alias files to passing. All 595 zone and link names in the case-insensitivity fixture resolve in three casings on the tested Mac. The upstream file also calls the unimplemented `Intl.supportedValuesOf("timeZone")`. The embedded formatter retains its previous zone coverage.

All 65 skips require Temporal. The survey exercises advanced Intl features even where support is pending. Of the failing files, 5 are in the DateTimeFormat `formatToParts` group and 2 exercise range methods. All five DateTimeFormat `supportedLocalesOf` files pass. The default-options fix moved seven files from failing to passing, including all five omitted-options tests and two date-field prototype tests. All five NumberFormat `supportedLocalesOf` files pass, along with the NumberFormat prototype descriptor, format getter name and resolvedOptions built-in tests. NumberFormat parts support moved 13 more files to passing. Rounding and significant-digit support moved 39 NumberFormat files and one BigInt file to passing. Compact, scientific and engineering notation moved 15 more files to passing. Unit formatting moved 10 more files to passing, including the English unit and percent parts tests. NumberFormat range methods moved 16 files to passing. The Portuguese (Portugal) range file now also passes. Accounting currency moved eight files to passing. In the accounting comparison with Node, all 3,840 outputs matched on text and part types. In 128 English currency-code range cases, the reference assigned different source labels to some parts. Localized currency names also pass the currencyDisplay option test. Grouping profiles moved four more NumberFormat files to passing. The regional compact-pattern batch moved four files to passing, including both extended grouping tests and the German compact format and parts tests. NumberFormat passes the numbering-system option and locale-extension precedence test. The all-systems digit test now passes for all 78 positional digit sets. The Japanese, Korean and Traditional Chinese compact profiles moved another 12 files to passing. All six compact format and parts tests pass, along with six Traditional Chinese files that require its localized NaN spelling. Regional currency formatting moved 13 files to passing. A comparison with Node matched all 2,040 combinations of locale, currency, display style, accounting setting and amount for formatted text and parts. Regional unit patterns passed all eight German, Japanese, Korean and Traditional Chinese unit files, plus the German BigInt percent-spacing test. The new Collator also passes the NumberFormat and DateTimeFormat constructor receiver tests. German collation and Thai punctuation defaults pass their three upstream files. The deferred cross-realm prototype test is the sole remaining failure in each of NumberFormat and Collator. All 10 String localeCompare files pass. Gregorian DateTimeFormat parts, locale discovery and descriptor fixes moved 18 files to passing, including ten parts files. Fractional seconds and flexible day periods moved another 14 files to passing, including four parts files. Gregorian era support and component option ordering moved nine files to passing, including the main parts test and the proleptic Gregorian calendar test. All four targeted fixed-offset and zone-label files pass. Both DateTimeFormat numbering-system files pass with the positional digit sets shared by NumberFormat. Gregorian date ranges moved 28 files to passing. Hour-cycle selection moved three files to passing, including English date/time styles and both resolved locale extension tests. Three hour-cycle files still require German or Japanese date locale support. Calendar selection for gregory and iso8601 moved three files to passing, including both calendar-specific pattern tests. The five remaining single-date parts files and two remaining range parts files exercise additional calendars. Each file's diagnostic reports the first failing assertion.

From the jxscript root on a bilingual desktop build, run:

```sh
git submodule update --init --checkout --depth 1 -- test262
make test262-intl
```

The survey exits nonzero while failures remain. The portable Test262 baseline keeps its original scope for engine profiles with Intl disabled.

### Test-adapter gaps and unresolved compatibility work

These are investigation candidates, not newly approved implementation scope.
Raw errors do not always identify whether the cause is the framework adapter,
DOM, engine, or a test's assumptions.

| Area | Evidence in the fresh reports | Classification / next step |
| --- | --- | --- |
| Snapshot assertions | Vue has 215 `toMatchSnapshot` and 132 `toMatchInlineSnapshot` failures; React also reports missing snapshot matchers. | Test-tooling gap, not proof that the application's rendering failed. Implement or deliberately exclude snapshot infrastructure, retaining separate counts. |
| Framework test configuration and renderer shims | React reports renderer-shim errors, mock/setup failures and attempts to replace read-only properties. Vue reports missing compile-time flags. | Adapter/configuration work reproduced in the fresh sweep. Reduce to a focused test before changing the engine. |
| DOM events, node behavior and serialization | Reports include event/property assertions, node identity/markup mismatches and unavailable methods. The fresh Vue report still records eight `CustomEvent is not defined` failures. | Potential DOM or test-environment gaps. Review the execution context and reduce each failure to a standalone regression. |
| Preact remaining failures | Nine named cases remain, listed below; no files are blocked. | Raw failures are retained, including unsupported features and the stress-budget failure. |
| Editable-content caret/selection | Browse documentation defers `contenteditable` caret behavior, `createRange()` and `getSelection()` for future desktop consideration. | Explicitly deferred. Text input/textarea selection support is a separate, already documented capability. |

### Preact fixes and remaining cases

Implemented and verified:

- Harness mock clearing/reset/restoration and `vi.waitFor()` assertion retries.
- `Event.cancelBubble`, direct native `remove()`, reflected input/textarea length properties, and `lastElementChild`.
- Contiguous parsed/assigned DOM text, with render-only word/space tokens retaining line wrapping; this fixes hydration's split-text assumptions.
- Element position selectors that exclude comments and text.
- Case-by-case recovery for execution-aborted Preact files, preserving raw failures and upstream skips without raising budgets.

Verification: the complete Preact sweep above; all **13 WebView CTest targets**;
focused mock/waitFor/recovery-selection checks; and the React timer/`act`
regression. The new DOM regression includes a pixel check for wrapped text.
The S31 Browse profile subsequently compiled successfully on 2026-11-26 with
these fixes: [build evidence](../../jaxcore-control-os/build/s31-display-browse/latest-compatibility-build.json).
The app binary is 4,649,920 bytes and fits its 8 MiB app partition. No firmware
was flashed and no physical hardware testing was performed.

| Remaining Preact case(s) | Count | Reason / status |
| --- | ---: | --- |
| `compat render > should not transform imageSrcSet` | 1 | Dynamic `<link>` creation is rejected by the current host. Supporting an inert link/preload element would require an explicit extension of that boundary. |
| `debug > nesting across portals > should skip table validation for containers without a localName` | 1 | Calls `attachShadow()`. Shadow DOM is outside the supported subset. |
| `event handling > event name casing > should listen for camelCase custom events on custom elements` | 1 | Requires `customElements.define()` and custom-element construction; a registry/upgrade lifecycle is not implemented. Future capability decision, not repaired by changing event casing. |
| Core render image width/height tests (percent and px) | 2 | Only serialized attribute order differs; insertion-order serialization is intentionally not promised. |
| Core render contenteditable cursor test | 1 | Requires `createRange()`/`getSelection()` caret behavior, explicitly deferred. |
| `render() > handle shuffled (stress test)` | 1 | 10,000 shuffle/render iterations exceed the current execution budget. Still fails when isolated; no timeout increase or skip was used. |
| `render() > should work with document` | 1 | Attempts whole-document rendering with dynamically created head/body nodes, outside the current creation API. Applications render into supported containers. |
| `render() > Alternative document > Renders in an iframe` | 1 | The immediate error is spying on a non-configurable document method; even resolving that harness detail would not provide the iframe's intentionally absent `contentDocument`. |

### Resource limits and microcontroller suitability

The 64 MiB diagnostic profile is intended to expose assertions that smaller
heaps cannot reach. It is **not** a firmware memory target. The older React
8 MiB report recorded 105 files blocked by QuickJS out-of-memory errors; a
larger heap changed which cases were observable. Framework development builds,
test fixtures, mocks and assertion libraries also consume memory, so these
figures do not establish the size of a production application.

Deep recursion, large fixture trees, retained DOM handles and long-running
registration can encounter stack, heap or execution limits. Increasing those
limits on a desktop is useful diagnostically, but does not prove the same
workload is appropriate for S31 or NRF54. The Vue deep-recursion failure is a
concrete example. Preact's 10,000-shuffle stress case still triggers an
execution interruption when run alone; this is an execution-budget result, not
a measurement of maximum production application size.

Full equation layout, locale databases, nested browsing contexts and complete
browser graphics are plausible substantial code/data/memory costs. Their exact
cost has **not** been measured here. Keep the explicit exclusions above distinct
from this architectural rationale; do not call an unmeasured feature impossible
on all Jaxcore targets. Desktop-only or optional implementations remain design
decisions. Headless/Draw Interfaces also have no DOM; these WebView results do
not promise DOM facilities in those environments.

## Maintaining this record

Use the commands in [README.md](README.md) and write new report filenames rather
than overwriting historical snapshots. Record framework commit/version, host,
heap setting, runner/engine revision, test scope and run date with each new
baseline. Refresh the table from report rows, including blocked-file phases.
Do not silently turn unresolved failures into skips. Hardware validation should
be recorded separately, with peak memory and representative application timing.

Supporting implementation/policy documentation:

- [CLI adapters, profile exclusions and heap settings](../../jaxcore-build-cli/README.md)
- [QuickDOM, graphics subset and resource limits](../../jaxcore-browse/README.md)
- [JXScript platform notes](../NOTES.md)

The older JSON reports do not embed all of the recommended provenance fields.
File modification times may reflect directory consolidation rather than test
execution, so they are not used here to invent run dates.
