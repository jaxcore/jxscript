# Framework and web platform compatibility tests

See [STATUS.md](STATUS.md) for recorded pass/fail/skip counts, blocked files,
intentional exclusions, unresolved gaps and microcontroller resource caveats.

`react/`, `vue/`, `angular/`, `mantine/` and `preact/` contain optional upstream framework checkouts used to test
Jaxcore JS, WebView DOM behavior, and the Jaxcore test adapters together. A failing
framework test does not necessarily indicate a QuickJS engine defect.

The checkouts retain their own Git histories, local changes, and installed
dependencies. They are ignored by the parent Jaxcore JS repository and are not
included in firmware builds or normal application builds. The test runners
remain in `jaxcore-build-cli`.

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
git clone --depth=1 --filter=blob:none --sparse https://github.com/web-platform-tests/wpt.git jaxcore-js/compatibility/wpt
git -C jaxcore-js/compatibility/wpt fetch --depth=1 origin b6236071138fb49388597e12e1cbe5352bcd3e0e
git -C jaxcore-js/compatibility/wpt checkout --detach b6236071138fb49388597e12e1cbe5352bcd3e0e
git -C jaxcore-js/compatibility/wpt sparse-checkout set css common fonts resources images html/semantics
```

With Mac Browse built and Pillow available to Python, run the starter Flexbox
and Grid reftests:

```sh
python3 jaxcore-build-cli/tests/wpt-layout.py jaxcore-js/compatibility/wpt /tmp/jx-wpt-css-jxwebview
python3 jaxcore-build-cli/tests/wpt-layout.py --engine webkit jaxcore-js/compatibility/wpt /tmp/jx-wpt-css-webkit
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
mkdir -p jaxcore-js/compatibility
git clone --depth 1 --branch v19.3.0 https://github.com/facebook/react.git jaxcore-js/compatibility/react
git clone --depth 1 --branch v3.5.46 https://github.com/vuejs/core.git jaxcore-js/compatibility/vue
git clone --depth 1 --branch 11.1.1 https://github.com/preactjs/preact.git jaxcore-js/compatibility/preact
(cd jaxcore-js/compatibility/react && npx --yes yarn@1.22.22 install --frozen-lockfile --ignore-scripts --ignore-engines)
(cd jaxcore-js/compatibility/vue && pnpm install --frozen-lockfile --ignore-scripts)
(cd jaxcore-browse/scripts/react && npm ci)
(cd jaxcore-build-cli && npm ci)
```

At relocation, React HEAD was `1d34f91dfde6bba84d08b683aaba164c7194dacb`
and Vue HEAD was `7de9e41b61b2d890fd4be408068da75cbeb05709`.
Preact HEAD was `cad3d26f92c266f22d8d8877f53c7350d9718eee` (version 11.1.1).
The Preact CLI adapter uses the CLI's installed test tools; running upstream's
own Playwright or Node test setup is a separate workflow.

## Mantine component tests

The first profile pins Mantine 9.5.1 at `0f57eaf5ae90c9e870fbb2a4cdd61a1d58c4c01d` and runs Button, TextInput, Checkbox and Modal against native JXWebView and the upstream lockfile's jsdom 26.1.0. Run these commands from the workspace root:

```sh
git clone --depth 1 --branch 9.5.1 --filter=blob:none --sparse https://github.com/mantinedev/mantine.git jaxcore-js/compatibility/mantine
git -C jaxcore-js/compatibility/mantine sparse-checkout set packages/@mantine/core/src packages/@mantine/hooks/src packages/@mantine-tests/core/src
npm ci --prefix jaxcore-build-cli/tests/mantine --ignore-scripts
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-build-cli/bin/jaxcore-build.mjs test-mantine jaxcore-js/compatibility/mantine mantine-results.json
```

The published hooks package and React versions are pinned in the dedicated test package. CSS module imports expose class-name mappings. The jsdom reference receives Node's MessageChannel for asynchronous React act, and missing browser facilities supplied by Mantine's upstream test setup. Set `JAXCORE_CHROME` to a Chrome executable for an additional browser comparison. CSS assertions written for jsdom can differ in Chrome.

The optional third argument selects an upstream file or directory, following the Vue and Preact commands. The default remains the four-component baseline. For example:

```sh
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-build-cli/bin/jaxcore-build.mjs test-mantine jaxcore-js/compatibility/mantine mantine-button.json packages/@mantine/core/src/components/Button/Button.test.tsx
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-build-cli/bin/jaxcore-build.mjs test-mantine jaxcore-js/compatibility/mantine mantine-core.json packages/@mantine/core/src
```

The `beep-studio` scope selects the upstream suites for Studio's direct runtime Mantine component imports. It includes tests nested under those component directories and MantineProvider. RangeSlider's suite lives under Slider and is included there. The separately imported `useIsomorphicEffect` hook has no dedicated upstream spec in this checkout. [Studio component inventory](../../jaxcore-build-cli/tests/mantine/beep-studio.json)

```sh
JAXCORE_TEST_HEAP_MIB=64 JAXCORE_CHROME='/Applications/Google Chrome.app/Contents/MacOS/Google Chrome' node jaxcore-build-cli/bin/jaxcore-build.mjs test-mantine jaxcore-js/compatibility/mantine mantine-studio.json beep-studio
```

The directory form discovers `.test.ts` and `.test.tsx` files recursively. Reports identify the version, revision, selected scope and heap limit, then record each case or a file's bundle/setup blocker. Failed cases and blocked files produce a nonzero exit status.

The explicit [won't-fix list](../../jaxcore-build-cli/tests/mantine/wont-fix.json) records the CSS assertions verified to fail in Chrome, including 742 cases in the Studio profile. These tests still execute. A listed style failure is reported as `skip` with `disposition: "wont-fix"`, its original error and `observedStatus: "fail"`, plus the reason and comparison evidence. When Chrome is enabled, the current Chrome run must also report a style failure for that case. A passing case remains a pass. The jsdom reference keeps its observed status.

If a JXWebView file aborts, the runner collects its cases and retries them in fresh pages in groups of up to 20, splitting any group that aborts. The report keeps the original file error under `jxwebviewRecovery` and records an unresolved failure for any case that still aborts on its own. Recovered results use a different page lifecycle from the initial run.

## Angular acceptance tests

From the workspace root, install the dedicated Angular 20.3.0 test dependencies and fetch the matching upstream specs:

```sh
git clone --depth 1 --filter=blob:none --sparse --branch 20.3.0 https://github.com/angular/angular.git jaxcore-js/compatibility/angular
git -C jaxcore-js/compatibility/angular sparse-checkout set packages/core/test/acceptance
npm ci --prefix jaxcore-build-cli/tests/angular --ignore-scripts
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-build-cli/bin/jaxcore-build.mjs test-angular jaxcore-js/compatibility/angular angular-results.json
```

Set `JAXCORE_CHROME` to a Chrome executable to include the same test bundles in the browser comparison. The runner uses Angular TestBed, its JIT compiler, Zone.js and TypeScript decorator metadata. It resolves Angular’s internal source imports to the matching published packages. A separate counter smoke test checks mounting, clicking, updating and destroying a component. Upstream totals cover attributes, property bindings, listeners and list control flow. A failure or blocked suite gives the command a nonzero exit status after writing the JSON report.

## Run through the CLI

From the workspace root:

```sh
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-build-cli/bin/jaxcore-build.mjs test-react jaxcore-js/compatibility/react react-results.json
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-build-cli/bin/jaxcore-build.mjs test-vue jaxcore-js/compatibility/vue vue-results.json
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-build-cli/bin/jaxcore-build.mjs test-preact jaxcore-js/compatibility/preact preact-results.json
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-build-cli/bin/jaxcore-build.mjs test-mantine jaxcore-js/compatibility/mantine mantine-results.json
```

The checkout argument is explicit, so alternate upstream versions can still be
tested. To check one Vue spec and the React timer/act integration:

```sh
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-build-cli/bin/jaxcore-build.mjs test-vue jaxcore-js/compatibility/vue vue-effect.json packages/reactivity/__tests__/effect.spec.ts
node jaxcore-build-cli/tests/react-clock.mjs
JAXCORE_TEST_HEAP_MIB=64 node jaxcore-build-cli/bin/jaxcore-build.mjs test-preact jaxcore-js/compatibility/preact preact-shared.json test/shared
```

Reports may contain known compatibility failures. Historical reports retain
their original paths as evidence of the run that produced them. See the
[CLI documentation](../../jaxcore-build-cli/README.md) for runner limitations
and baseline results.

Preact tests source-mode browser/shared suites in a fresh QuickJS WebView per
file. Node-only and TypeScript suites are excluded. The older Browse harness
remains available for testing the shipped npm module through the module loader;
its results are not directly comparable to this source-mode run.

The initial Preact source baseline (2026-11-26, 64 MiB heap) attempted 105 files:
1,233 cases passed, 42 failed, 10 were skipped, and two files were blocked during
QuickJS execution. No files failed to bundle. The focused shared-core run passed
all 26 cases. See the [full report](../../jaxcore-build-cli/preact-upstream-results-64mib.json)
for failures and blocked-file diagnostics.

## jsdom DOM Level 1

The first pass runs jsdom's DOM Level 1 suite for HTML documents against native JXWebView. The checkout is a test dependency. From the workspace root, recreate the pinned source and prepare jsdom's generated bindings with Node 24:

```sh
git clone https://github.com/jsdom/jsdom.git jaxcore-js/compatibility/jsdom
git -C jaxcore-js/compatibility/jsdom checkout --detach a9029cfca4672f5d8e910b5b33938839a4b326ed
(cd jaxcore-js/compatibility/jsdom && npm ci --ignore-scripts && npm run prepare)
node jaxcore-build-cli/bin/jaxcore-build.mjs test-jsdom jaxcore-js/compatibility/jsdom jsdom-level1.json
```

The command writes its JSON report and exits with status 1 when it finds failures. See the [Level 1 baseline and implementation priorities](reports/2026-11-27/jsdom.md).

## Focused DOM Web Platform Tests

From the workspace root, initialize jsdom's pinned WPT submodule and run the synchronous HTML cases selected for class lists, element selectors, traversal, and tree editing.

```sh
git -C jaxcore-js/compatibility/jsdom submodule update --init --depth 1 test/web-platform-tests/tests
node jaxcore-build-cli/bin/jaxcore-build.mjs test-dom-wpt jaxcore-js/compatibility/jsdom dom-wpt.json
```

For the Level 3 HTML follow-up, append the `dom-level3-html` profile. It exercises node equality, namespace lookup, namespaced attribute removal, import and inert HTML parsing.

```sh
JAXCORE_TEST_HEAP_MIB=8 node jaxcore-build-cli/bin/jaxcore-build.mjs test-dom-wpt jaxcore-js/compatibility/jsdom dom-level3-html.json dom-level3-html
```

The `mutation-observers` profile covers child-list and attribute records, overlapping and transient registrations, callback order, and markup edits.

```sh
JAXCORE_TEST_HEAP_MIB=8 node jaxcore-build-cli/bin/jaxcore-build.mjs test-dom-wpt jaxcore-js/compatibility/jsdom mutation-observers.json mutation-observers
```

The modern HTML profiles cover abort events and composition, static range construction, and state-preserving moves. Three XML cases and one shadow-root case are outside the runner’s HTML scope.

```sh
for profile in abort-signals static-range atomic-move; do
  JAXCORE_TEST_HEAP_MIB=8 node jaxcore-build-cli/bin/jaxcore-build.mjs test-dom-wpt jaxcore-js/compatibility/jsdom "$profile.json" "$profile"
done
```

The adapter runs the upstream test callbacks immediately in registration order with the assertion functions needed by these 14 files. It checks names and compares outcomes against jsdom. Long lists of callbacks are exercised in batches of 48 on fresh JXWebView pages. The command writes a JSON report and exits with status 1 when cases fail or cannot run.

Async fixtures run with the pinned upstream `testharness.js` in both realms. The runner waits for callback completion, promise settlement, and cleanup. Each async case has ten seconds from the start of its callback. If JXWebView exits while running a file, the runner retries its named async cases separately and records the original batch error. Pass `text-selection` or `html-event-listeners` after the output filename to run those profiles.

The November 27 batch moved 1,056 cases from failing to passing. All 11 previously passing cases stayed green. The remaining two JXWebView failures involve an unsupported `:invalid` selector and inserting a comment directly under the renderer-managed page document. In the class-list fixture, 566 cases could not run after setup requested an unsupported XML namespace. Five `supports()` exception checks failed in reference jsdom. The Level 1 profile retained its prior 179 passes, four attribute-order failures and two empty upstream tests. [Before](reports/2026-11-27/dom-wpt-before.json) · [After](reports/2026-11-27/dom-wpt-after.json)
