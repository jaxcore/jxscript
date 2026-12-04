# JXQuickDraw DOM Level 1 baseline

On November 27, 2026, the native desktop JXQuickDraw test runner passed 59 cases and failed 124 in jsdom's DOM Level 1 HTML suite. The remaining two cases contain only comments upstream. All 183 substantive cases passed on the reference jsdom. The runner encountered zero blocked cases. The [machine-readable report](jsdom.json) contains each case name, outcome, assertion count where executed, and first error.

The baseline uses jsdom 31.0.1 at commit `a9029cfca4672f5d8e910b5b33938839a4b326ed`. Each case runs with its original fixture HTML in a fresh native JXQuickDraw process with an 8 MiB QuickJS test heap. The adapter supplies the upstream fixture loaders and assertion functions. The separate Level 1 XML suite requires XML parsing and DTD fixtures and is outside this HTML profile. The results measure the shared DOM on the desktop test host. S31 hardware execution and device memory use remain unmeasured. [Upstream test source](https://github.com/jsdom/jsdom/blob/a9029cfca4672f5d8e910b5b33938839a4b326ed/test/to-port-to-wpts/level1/html.js)

## Implementation order

| Order | Shared DOM work | Evidence and value |
| --- | --- | --- |
| 1 | Expose the root element and complete child traversal | In a parsed HTML page JXQuickDraw returned `undefined` for `document.documentElement` and `element.hasChildNodes`. A retained `childNodes` list stayed at length 1 after appending a second child and lacked `item()`. jsdom returned the HTML element, exposed the method, and updated the list length to 2. Five of seven specifically named NodeList tests failed. Several append, insert and clone tests also use `childNodes.item()` to inspect results. Rerun those after this change. |
| 2 | Implement text editing through CharacterData and Text | 27 of 30 CharacterData cases and seven of eight Text cases failed. A text node exposed string `data` but lacked `length`, `appendData`, `insertData`, `deleteData`, `replaceData`, `substringData` and `splitText`. These allow editing part of a text node while keeping references to the node valid. Exercise UTF-16 offsets, out-of-range exceptions, and sibling order after splitting. |
| 3 | Return the expected DOM exceptions for invalid tree edits | Removing a non-child, replacing a non-child, or inserting before a foreign reference child threw `TypeError`. jsdom threw `NotFoundError` with code 8 in all three cases. These failures can be fixed and tested independently of collection liveness. |
| 4 | Complete attribute-node access if apps need it | `document.createAttribute` and `element.getAttributeNode` were both absent. Several NamedNodeMap tests depend on them. Ordinary string attribute reads, writes and removals already pass representative cases, so attribute-node editing has lower priority. |

The family counts above describe the upstream test names. One missing method can stop multiple tests before their final assertion. Four failures expect a particular order for `title` and `class`. Attribute order is already an intentional JXQuickDraw omission and those cases are a low implementation priority. For S31, a live child list can read from its owning node on access, avoiding a duplicate child array that needs refreshing on each mutation. Device heap cost should be measured when implementing this.

The two upstream placeholders are `hc_entitiesremovenameditem1` and `hc_entitiessetnameditem1`. The test-only fixture switch lets native JXQuickDraw initialize JavaScript without injecting an extra script node into pages. A separate run of the 20 existing JXQuickDraw CTest checks passed 19. The navigator test still expects `typeof document.cookie` to be `undefined` and observes `string`.

## Results after the four DOM changes

| Checkpoint | Pass | Fail | Skipped |
| --- | ---: | ---: | ---: |
| Original baseline | 59 | 124 | 2 |
| Root and child traversal | 89 | 94 | 2 |
| CharacterData and splitText | 122 | 61 | 2 |
| Tree edits and exceptions | 131 | 52 | 2 |
| Attribute nodes and final validation | 169 | 14 | 2 |

Comparing by upstream case name, 110 failures became passes and all 59 original passes stayed green. Zero cases were blocked. The remaining failures cover attribute order (4), the legacy implementation feature query (4), page doctype access (3), element creation or its exception type (2), and text normalization (1). [Full results after the batch](jsdom-level1-after.json)

The desktop build completed and the new focused native regression tests passed. The pre-existing navigator cookie expectation accounts for the single failure across 21 native CTest checks. The S31 Browse application occupies 5,360,928 bytes and Control OS with the mono MAX98360A profile occupies 6,242,240 bytes. Each grew by 10,912 bytes versus its previous release image. Both firmware packages were checked for archive integrity and binary hashes. Hardware execution and runtime heap use remain unverified.

## Second DOM Level 1 batch

| Checkpoint | Pass | Fail | Skipped |
| --- | ---: | ---: | ---: |
| Previous batch | 169 | 14 | 2 |
| Normalize adjacent text | 170 | 13 | 2 |
| Element name validation and detached HTML elements | 172 | 11 | 2 |
| Parsed document type and traversal | 175 | 8 | 2 |
| Legacy implementation feature query | 179 | 4 | 2 |

Comparing the 185 cases by name at each checkpoint confirmed ten newly passing cases and zero regressions. All four remaining failures depend on attribute order. The two skipped cases still have empty upstream bodies. [Per-case results](jsdom-level1-batch2.json)

The final desktop native run passed all 21 checks. An earlier concurrent build and test run hit the time limit in the detached-lifetime test. That test passed on its own and again in the full rerun. The verified S31 packages contain a 5,365,408-byte standalone Browse application and a 6,246,720-byte full Control OS application. They grew by 3,600 and 3,616 bytes respectively versus the cookie-settings builds. Hardware execution and runtime heap use were not measured.
