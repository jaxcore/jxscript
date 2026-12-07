# Compatibility testing

For the release Test262 totals and pinned revisions, see the [whole-suite report](reports/test262-2026-12-04.md).

See [STATUS.md](STATUS.md) for recorded pass/fail/skip counts, blocked files,
intentional exclusions, unresolved gaps and microcontroller resource caveats.

`react/`, `vue/`, `angular/`, `mantine/`, `nextjs/` and `preact/` contain optional upstream framework checkouts used to test
JXScript, WebView DOM behavior, and the Jaxcore test adapters together. A failing
framework test does not necessarily indicate a JXScript engine defect.

The checkouts retain their own Git histories, local changes, and installed
dependencies. They are ignored by the parent JXScript repository and are not
included in firmware builds or normal application builds. The test runners
remain in `jaxcore-cli`.

Jaxcore CLI is a separate, unreleased project. Its executable is `jaxcore`.
The framework commands below run the CLI directly from its source checkout
using Node.js. They also require the host and test fixtures specified in each
profile. Standalone JXScript engine tests use the tools built from this
repository.

## Standalone engine tests

From the JXScript root, build and run the default local regression suite:

```sh
cmake --preset desktop
cmake --build build/desktop --target run-test262 api-test --parallel
./build/desktop/run-test262 -c tests.conf
./build/desktop/api-test
```

On macOS, build the optional Intl and Temporal features and invoke their local
regressions using the shell:

```sh
cmake -S . -B build/optional-tests -DCMAKE_BUILD_TYPE=Release \
  -DJAXCORE_JS_TEMPORAL=ON -DJAXCORE_JS_INTL_PLURAL_RULES=ON \
  -DJAXCORE_JS_INTL_SEGMENTER=ON -DJAXCORE_JS_INTL_ISLAMIC_CIVIL=ON
cmake --build build/optional-tests --target qjs_exe --parallel
for test in intl-islamic-civil plural-rules temporal-calendars temporal-hebrew temporal-named-zones; do
  ./build/optional-tests/jxscript "tests/$test.js" || exit 1
done
./build/optional-tests/jxscript tests/segmenter-breaks.js /path/to/libgrapheme-2.0.2/data
```

Use the `data` directory from the libgrapheme 2.0.2 source distribution. The
last command reads the Unicode break-test files from that directory using the
shell's script arguments.

## Next.js on jxnode

The `test-nextjs` command pins Next.js v16.5.0 at `62f94d4a9a8fc30e79a6295413cfeba462ab75ac`.
From the workspace root, with the macOS jxnode executable built at
`jxnode/build-command/jxnode`, prepare the target and run it:

```sh
git clone --depth 1 --branch v16.5.0 https://github.com/vercel/next.js.git jxscript/compatibility/nextjs
npm ci --prefix jaxcore-cli
npm ci --prefix jxnode/test/compat/jest --install-links --ignore-scripts
npm ci --prefix jxnode/test/compat/next --ignore-scripts
node jaxcore-cli/bin/jaxcore.mjs test-nextjs jxscript/compatibility/nextjs nextjs-results.json
```

The command discovers every tracked Jest test file under `packages/next/src/{shared/lib,client,server/normalizers,lib/metadata}`.
It bundles the upstream TypeScript implementation and tests with esbuild and resolves published dependencies from the locked Next.js fixture.
Node and jxnode with the desktop preload run the same bundles through Jest 30.4.2 in band.
The JSON records case names, outcomes, and per-file preparation or load errors.
Failures and blocked files produce a nonzero exit after the report is written.
The upstream Jest configuration, Next.js compiler, browser, and server integration suites have separate runtime requirements.
[Recorded results](STATUS.md#nextjs-on-jxnode) · [Production server fixture](https://github.com/jaxcore/jxnode/blob/HEAD/test/compat/next/README.md)

## RegExp emoji data

The RegExp `v` flag supports all seven Unicode Emoji 17.0 properties of
strings, both as standalone atoms and inside class-set operations. The six
component properties and their union, `RGI_Emoji`, share one generated table.
It factors sequences into reusable code-point ranges and orders alternatives
by length for forward matching and lookbehind. To regenerate the table,
download the two pinned data files and run the following from the engine root.

```sh
python3 gen/rgi-emoji.py /path/to/emoji-sequences.txt /path/to/emoji-zwj-sequences.txt libregexp-rgi-emoji.h
```

[Emoji sequences](https://www.unicode.org/Public/17.0.0/emoji/emoji-sequences.txt) · [Emoji ZWJ sequences](https://www.unicode.org/Public/17.0.0/emoji/emoji-zwj-sequences.txt) · [Unicode data license](../LICENSE.unicode)

## Web Platform Tests for CSS layout

The `wpt/` checkout sits alongside the framework checkouts and retains its
upstream Git history. The sparse checkout includes CSS, HTML semantics, and
shared test resources. To recreate the tested revision from the workspace root:

```sh
git clone --depth=1 --filter=blob:none --sparse https://github.com/web-platform-tests/wpt.git jxscript/compatibility/wpt
git -C jxscript/compatibility/wpt fetch --depth=1 origin b6236071138fb49388597e12e1cbe5352bcd3e0e
git -C jxscript/compatibility/wpt checkout --detach b6236071138fb49388597e12e1cbe5352bcd3e0e
git -C jxscript/compatibility/wpt sparse-checkout set css common fonts resources images html/semantics
```

With Mac Browse built and Pillow available to Python, run the starter Flexbox
and Grid reftests:

```sh
python3 jaxcore-cli/tests/wpt-layout.py jxscript/compatibility/wpt /tmp/jx-wpt-css-jxwebview
python3 jaxcore-cli/tests/wpt-layout.py --engine webkit jxscript/compatibility/wpt /tmp/jx-wpt-css-webkit
```

Append WPT-relative test paths to select cases. Use a separate output directory
for each engine or run. The runner serves the checkout on loopback, captures
each test and its references at 800 × 600 in Desktop render mode, and applies
the test's `rel=match` and `rel=mismatch` conditions within the selected engine.
It saves the PNGs and a `results.json` report with the WPT revision and returns
a nonzero status for failures or capture errors.

This profile uses exact pixel matching for self-contained reftests that are
ready by the first captured frame. Tests that depend on `reftest-wait`, fuzzy
matching, print rendering, or the WPT server's dynamic endpoints need a separate
runner. [Upstream reftest documentation](https://web-platform-tests.org/writing-tests/reftests.html)

## Recreate the checkouts

From the workspace root, only for checkouts that are not already present:

```sh
mkdir -p jxscript/compatibility
git clone --depth 1 --branch v19.3.0 https://github.com/facebook/react.git jxscript/compatibility/react
git clone --depth 1 --branch v3.5.46 https://github.com/vuejs/core.git jxscript/compatibility/vue
git clone --depth 1 --branch 11.1.1 https://github.com/preactjs/preact.git jxscript/compatibility/preact
(cd jxscript/compatibility/react && npx --yes yarn@1.22.22 install --frozen-lockfile --ignore-scripts --ignore-engines)
(cd jxscript/compatibility/vue && pnpm install --frozen-lockfile --ignore-scripts)
(cd jaxcore-browse/scripts/react && npm ci)
(cd jaxcore-cli && npm ci)
```

At relocation, React HEAD was `1d34f91dfde6bba84d08b683aaba164c7194dacb`
and Vue HEAD was `7de9e41b61b2d890fd4be408068da75cbeb05709`.
Preact HEAD was `cad3d26f92c266f22d8d8877f53c7350d9718eee` (version 11.1.1).
The Preact CLI adapter uses the CLI's installed test tools; running upstream's
own Playwright or Node test setup is a separate workflow.

## Mantine component tests

The first profile pins Mantine 9.5.1 at `0f57eaf5ae90c9e870fbb2a4cdd61a1d58c4c01d` and runs Button, TextInput, Checkbox and Modal against native JXWebView and the upstream lockfile's jsdom 26.1.0. Run these commands from the workspace root:

```sh
git clone --depth 1 --branch 9.5.1 --filter=blob:none --sparse https://github.com/mantinedev/mantine.git jxscript/compatibility/mantine
git -C jxscript/compatibility/mantine sparse-checkout set packages/@mantine/core/src packages/@mantine/hooks/src packages/@mantine-tests/core/src
npm ci --prefix jaxcore-cli/tests/mantine --ignore-scripts
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-mantine jxscript/compatibility/mantine mantine-results.json
```

The published hooks package and React versions are pinned in the dedicated test package. CSS module imports expose class-name mappings. The jsdom reference receives Node's MessageChannel for asynchronous React act, and missing browser facilities supplied by Mantine's upstream test setup. Set `JAXCORE_CHROME` to a Chrome executable for an additional browser comparison. CSS assertions written for jsdom can differ in Chrome.

The optional third argument selects an upstream file or directory, following the Vue and Preact commands. The default remains the four-component baseline. For example:

```sh
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-mantine jxscript/compatibility/mantine mantine-button.json packages/@mantine/core/src/components/Button/Button.test.tsx
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-mantine jxscript/compatibility/mantine mantine-core.json packages/@mantine/core/src
```

The `beep-studio` scope selects the upstream suites for Studio's direct runtime Mantine component imports. It includes tests nested under those component directories and MantineProvider. RangeSlider's suite lives under Slider and is included there. The separately imported `useIsomorphicEffect` hook has no dedicated upstream spec in this checkout. [Studio component inventory](https://github.com/jaxcore/jaxcore-cli/blob/HEAD/tests/mantine/beep-studio.json)

```sh
JAXCORE_TEST_HEAP_MIB=64 JAXCORE_CHROME='/Applications/Google Chrome.app/Contents/MacOS/Google Chrome' node jaxcore-cli/bin/jaxcore.mjs test-mantine jxscript/compatibility/mantine mantine-studio.json beep-studio
```

The directory form discovers `.test.ts` and `.test.tsx` files recursively. Reports identify the version, revision, selected scope and heap limit, then record each case or a file's bundle/setup blocker. Failed cases and blocked files produce a nonzero exit status.

The explicit [won't-fix list](https://github.com/jaxcore/jaxcore-cli/blob/HEAD/tests/mantine/wont-fix.json) records the CSS assertions verified to fail in Chrome, including 742 cases in the Studio profile. These tests still execute. A listed style failure is reported as `skip` with `disposition: "wont-fix"`, its original error and `observedStatus: "fail"`, plus the reason and comparison evidence. When Chrome is enabled, the current Chrome run must also report a style failure for that case. A passing case remains a pass. The jsdom reference keeps its observed status.

If a JXWebView file aborts, the runner collects its cases and retries them in fresh pages in groups of up to 20, splitting any group that aborts. The report keeps the original file error under `jxwebviewRecovery` and records an unresolved failure for any case that still aborts on its own. Recovered results use a different page lifecycle from the initial run.

## Angular acceptance tests

Angular 20.3.0’s full core acceptance run covered all 71 files and 2,575 cases with zero blocked files. Desktop JXWebView passed 2,442, failed 130 and skipped three upstream-disabled cases at a 64 MiB heap. Chrome 156 passed all 2,572 enabled cases and skipped the same three. [Case differences](reports/angular-20.3.0-full-acceptance.md) · [Full JSON report](reports/angular-20.3.0-full-acceptance.json)

To test your own application with Jasmine on JXDOM, use the [Interface testing guide](https://github.com/jaxcore/jaxcore-interface/blob/HEAD/docs/TESTING.md). The checkout below supplies the upstream Angular acceptance suite.

From the workspace root, install the dedicated Angular 20.3.0 test dependencies and fetch the matching upstream specs:

```sh
git clone --depth 1 --filter=blob:none --sparse --branch 20.3.0 https://github.com/angular/angular.git jxscript/compatibility/angular
git -C jxscript/compatibility/angular sparse-checkout set packages/core/test/acceptance packages/core/test/render3 packages/core/testing/src packages/core/src packages/core/primitives packages/core/rxjs-interop packages/private/testing
npm ci --prefix jaxcore-cli/tests/angular --ignore-scripts
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-angular jxscript/compatibility/angular angular-results.json
```

Set `JAXCORE_CHROME` to a Chrome executable to run the same bundles on both engines. The runner discovers every tracked `_spec.ts` and `.spec.ts` file under `packages/core/test/acceptance`, including subdirectories. It runs the separate counter smoke test first and excludes it from the acceptance totals.

The harness uses Jasmine, Zone.js testing, Angular TestBed and the JIT compiler. Both public and internal core imports resolve to the pinned Angular checkout so they share the same injection tokens and render state. TypeScript emits decorator metadata, and Angular’s JIT transform handles signal authoring and forward references.

The JSON report records each Jasmine case and its outcome. If a file cannot bundle or finish, the report records the error and counts the file as blocked. A failed case, blocked file or failed smoke test gives the command a nonzero exit status after it writes the report.

## Run through the CLI

From the workspace root:

```sh
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-react jxscript/compatibility/react react-results.json
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-vue jxscript/compatibility/vue vue-results.json
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-preact jxscript/compatibility/preact preact-results.json
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-mantine jxscript/compatibility/mantine mantine-results.json
```

The checkout argument is explicit, so alternate upstream versions can still be
tested. To check one Vue spec and the React timer/act integration:

```sh
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-vue jxscript/compatibility/vue vue-effect.json packages/reactivity/__tests__/effect.spec.ts
node jaxcore-cli/tests/react-clock.mjs
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-cli/bin/jaxcore.mjs test-preact jxscript/compatibility/preact preact-shared.json test/shared
```

Reports may contain known compatibility failures. Historical reports retain
their original paths as evidence of the run that produced them. See the
[CLI documentation](https://github.com/jaxcore/jaxcore-cli/blob/HEAD/README.md) for runner limitations
and baseline results.

Preact tests source-mode browser/shared suites in a fresh JXScript WebView per
file. Node-only and TypeScript suites are excluded. The older Browse harness
remains available for testing the shipped npm module through the module loader;
its results are not directly comparable to this source-mode run.

The initial Preact source baseline (2026-11-26, 64 MiB heap) attempted 105 files:
1,233 cases passed, 42 failed, 10 were skipped, and two files were blocked during
JXScript execution. No files failed to bundle. The focused shared-core run passed
all 26 cases. The CLI writes per-file failures and blocked-file diagnostics to its JSON output.

## jsdom DOM Level 1

The first pass runs jsdom's DOM Level 1 suite for HTML documents against native JXWebView. The checkout is a test dependency. From the workspace root, recreate the pinned source and prepare jsdom's generated bindings with Node 24:

```sh
git clone https://github.com/jsdom/jsdom.git jxscript/compatibility/jsdom
git -C jxscript/compatibility/jsdom checkout --detach a9029cfca4672f5d8e910b5b33938839a4b326ed
(cd jxscript/compatibility/jsdom && npm ci --ignore-scripts && npm run prepare)
node jaxcore-cli/bin/jaxcore.mjs test-jsdom jxscript/compatibility/jsdom jsdom-level1.json
```

The command writes its JSON report and exits with status 1 when it finds failures. See the [Level 1 baseline and implementation priorities](reports/2026-11-27/jsdom.md).

## Focused DOM Web Platform Tests

From the workspace root, initialize jsdom's pinned WPT submodule and run the synchronous HTML cases selected for class lists, element selectors, traversal, and tree editing.

```sh
git -C jxscript/compatibility/jsdom submodule update --init --depth 1 test/web-platform-tests/tests
node jaxcore-cli/bin/jaxcore.mjs test-dom-wpt jxscript/compatibility/jsdom dom-wpt.json
```

For the Level 3 HTML follow-up, append the `dom-level3-html` profile. It exercises node equality, namespace lookup, namespaced attribute removal, import and inert HTML parsing.

```sh
JAXCORE_TEST_HEAP_MIB=8 node jaxcore-cli/bin/jaxcore.mjs test-dom-wpt jxscript/compatibility/jsdom dom-level3-html.json dom-level3-html
```

The `mutation-observers` profile covers child-list and attribute records, overlapping and transient registrations, callback order, and markup edits.

```sh
JAXCORE_TEST_HEAP_MIB=8 node jaxcore-cli/bin/jaxcore.mjs test-dom-wpt jxscript/compatibility/jsdom mutation-observers.json mutation-observers
```

The modern HTML profiles cover abort events and composition, static range construction, and state-preserving moves. Three XML cases and one shadow-root case are outside the runner’s HTML scope.

```sh
for profile in abort-signals static-range atomic-move; do
  JAXCORE_TEST_HEAP_MIB=8 node jaxcore-cli/bin/jaxcore.mjs test-dom-wpt jxscript/compatibility/jsdom "$profile.json" "$profile"
done
```

The adapter runs the upstream test callbacks immediately in registration order with the assertion functions needed by these 14 files. It checks names and compares outcomes against jsdom. Long lists of callbacks are exercised in batches of 48 on fresh JXWebView pages. The command writes a JSON report and exits with status 1 when cases fail or cannot run.

Async fixtures run with the pinned upstream `testharness.js` in both realms. The runner waits for callback completion, promise settlement, and cleanup. Each async case has ten seconds from the start of its callback. If JXWebView exits while running a file, the runner retries its named async cases separately and records the original batch error. Pass `text-selection` or `html-event-listeners` after the output filename to run those profiles.

The November 27 batch moved 1,056 cases from failing to passing. All 11 previously passing cases stayed green. The remaining two JXWebView failures involve an unsupported `:invalid` selector and inserting a comment directly under the renderer-managed page document. In the class-list fixture, 566 cases could not run after setup requested an unsupported XML namespace. Five `supports()` exception checks failed in reference jsdom. The Level 1 profile retained its prior 179 passes, four attribute-order failures and two empty upstream tests. [Before](reports/2026-11-27/dom-wpt-before.json) · [After](reports/2026-11-27/dom-wpt-after.json)
