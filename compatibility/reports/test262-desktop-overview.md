# Whole Test262 desktop survey

The macOS arm64 Release build ran **102,037 executions across 53,125
distinct files** at Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`.
The runner exercised both strict and non-strict mode wherever the metadata
permits. Each file passed only if every applicable execution passed.

| Count | Passed | Failed | Skipped or excluded |
| --- | ---: | ---: | ---: |
| Files | 52,975 | 150 | 0 |
| Executions | 101,776 | 261 | 0 |

| Directory | Passed files | Failed files |
| --- | ---: | ---: |
| annexB | 1,086 | 0 |
| built-ins | 23,404 | 76 |
| harness | 116 | 0 |
| intl402 | 3,322 | 0 |
| language | 23,613 | 24 |
| staging | 1,434 | 50 |

## TypedArray sorting with a comparator

The custom comparator reads the original element values throughout the sort.
Write-back uses the sorted snapshot and the destination’s current bounds.
A comparator exception propagates before any sorted values are written back.

The sort and toSorted suites and the staging regression passed all 96 executions
across 48 files on each of two host builds. Only the staging regression changed
outcome in the unrestricted run.

## TypedArray constructor and with() validation order

The buffer constructor reads the new target’s prototype before coercing the byte
offset. It checks alignment, converts the supplied length, then checks detachment
and bounds using the buffer’s current size. The with() method validates its
receiver before invoking user code, converts the replacement to Number or
BigInt, and reports RangeError when conversion has invalidated the index.

The two staging files passed in strict and non-strict mode on each of three
host builds. Including the related built-in tests, all 506 executions across
253 files passed on each build. Only the two staging files changed outcome in
the unrestricted run.

## TypedArray extensibility, sealing and freezing

The shared extensibility check rejects views on resizable ArrayBuffers and
length-tracking views on growable SharedArrayBuffers. Fixed-length views on
growable SharedArrayBuffers can become non-extensible. Sealing and freezing
then apply the ordinary property checks, including on detached views.

The four staging files went from eight failing executions to eight passes.
Together with the related Object and Reflect suites, all 672 executions passed
on each of three host builds. Only those four files changed outcome in the
unrestricted comparison.

## TypedArray set after detachment

When an array-like source detaches the target buffer, `TypedArray.prototype.set()`
continues to read and convert each source element. The indexed setter propagates
conversion errors and checks the current bounds before writing. Both staging files
and the built-in set suite passed all 222 executions across 111 files on each of
three host builds. Only the two staging files changed outcome in the whole suite.

## Object property ordering

`Object.defineProperties()` and `Object.create(proto, descriptors)` collect the
own keys once, then check each key’s current enumerability immediately before
reading its descriptor. They convert all selected descriptors before defining
properties on the target. `propertyIsEnumerable()` converts the key before the
receiver, preserving exceptions thrown during key conversion.

The two staging files passed in strict and non-strict mode. Both files and the
three related built-in suites passed all 1,940 executions across 970 files on
each of three host builds. Only those two staging files changed outcome in the
unrestricted survey.

## Iterator lookup in Array.from and TypedArray.from

Both methods read `Symbol.iterator` once. A null or undefined method selects
the array-like path. A callable method is retained and invoked with the input
as its receiver. The three staging files passed in both modes. The 73-file
focused run covered both built-in `from()` suites and the prior iterator-closing
regressions, with 142 passing executions in each of three host builds. The full
survey gained three passing files with no regressions.

## Iterator closing in Array.from and collection constructors

`Array.from()` and the Map, Set, WeakMap and WeakSet constructors propagate
errors from an iterator step without calling its `return()` method. Errors
processing a yielded item still trigger iterator closing and preserve the
original exception. The two staging files passed all four executions. The
focused set of 144 files passed all 284 executions on three host builds.
Only those two staging files changed outcome in the whole-suite comparison.

## Set operations

`union()` and `symmetricDifference()` copy the receiver after retrieving the
other operand’s keys iterator and its `next` method. `difference()` copies
the receiver’s internal entries before calling the other operand’s `keys()`
or `has()`. These shared engine fixes preserve insertion order when callbacks
mutate the receiver.

The three staging files passed in strict and non-strict mode. Together with
the built-in suites for all three methods, all 88 files passed across 176
executions. Only the three staging files changed outcome in the full survey.

## Bound function stringification

Bound functions render as anonymous native functions in all builds. Their
`.name` property still carries the bound name. The two native-syntax staging
files passed all three applicable executions. Separately,
`function-toString-builtin-name.js` passed both modes, including its
SpiderMonkey-specific naming expectations. These three files were the only
outcomes to change in the unrestricted desktop survey.

## Test262 host garbage collection

Both runners expose the existing runtime garbage collector as `$262.gc()` in
each test realm. All 12 previously failing GC-dependent files passed on both
runners (22 executions per runner). They were the only files whose outcomes
changed in the unrestricted desktop survey. All 15 files tagged
`host-gc-required` passed in that survey. The portable profile still excludes
their staging directory.

After the host GC fix, of the 172 failures at that point, 64 cover ShadowRealm, 24 cover decorators and
auto-accessors, and 12 cover the keyed Promise combinators. The remaining 72
span language semantics, built-ins, and staging compatibility cases.

## Date argument coercion

Multi-argument `new Date(...)` and `Date.UTC(...)` convert the supplied year
through millisecond fields from left to right. A non-finite field makes the
date invalid, but a later conversion can still throw. The two staging files
passed in strict and non-strict mode in both engine checkouts. All 97 files in
the focused Date constructor and UTC run passed (194 executions). Only the
two targeted files changed outcome in the whole-suite rerun.

## Array methods through a Proxy

All three staging files for `concat`, `pop`, and `shift` passed in strict and
non-strict mode. A forwarding `defineProperty` trap can now update an array’s
writable, non-configurable `length` with a value-only descriptor. The invariant
check still rejects a trap that explicitly reports `writable: false` while the
target property remains writable. This behavior applies in every build.

The 139-file focused run included the three staging files and the built-in
suites for the three array methods and the Proxy `defineProperty` trap. All
277 executions passed. Only the three staging files changed outcome in the
unrestricted survey.

## RegExp escaping and legacy match properties

The four staging files for pattern source, stringification and Unicode escaping
passed all eight executions with the legacy flag OFF and ON. With the flag ON,
all 26 Annex B legacy files passed all 52 executions. A staging test for
`RegExp.lastMatch` after a loop also passed. Across the unrestricted suite,
31 additional files passed and every previously passing execution passed again.

All 2,404 files with `regexp` in their path now pass (4,787 executions).
The two final staging cases passed in strict and non-strict mode in both
engine checkouts, and on a desktop build with legacy RegExp off. The RegExp
constructor now reads the target prototype before converting the pattern or
flags to strings. Unicode case-insensitive word classes include long s (ſ)
and the Kelvin sign (K) before taking the complement for `\W`.
These two files were the only outcomes to change in the whole-suite rerun.

The optional legacy feature adds per-realm match properties and receiver checks
for `RegExp.prototype.compile`. The local regression test exercises successful
captures, failed matches, cross-realm execution, subclass invalidation, global
replacement, and matches inside user callbacks invoked by Intl. The three
ECMA-402 tests for preserving RegExp match history also passed.

## Iterator helpers

All 567 files tagged `iterator-helpers` passed in both modes (1,134 executions).
The 21 previously failing staging files cover `Iterator.from` wrapping and
observable iterator closing. Every previously passing execution passed again.
The desktop build and the host build of the default S31 engine checkout both
passed the focused suite. The shared fixes require no build flag.

## Import phases

With deferred imports enabled, all 225 focused files passed across 342 executions.
The same focused set passed on a desktop build with source-phase imports and
Temporal off. With both import features enabled, all 228 source-phase files also
passed across 430 executions. Compared with the source-only desktop survey,
151 additional files passed and no previously passing execution failed.

| Desktop profile treatment | Passed when run | Failed when run |
| --- | ---: | ---: |
| Selected | 51,540 | 0 |
| Feature skips | 3 | 100 |
| Path exclusions | 1,432 | 50 |

The configured portable profile passed all 83,241 executions with legacy RegExp and both import
features enabled. It reported 4,688 feature skips and 4,806 exclusions. The
unrestricted survey included all of those files.

## S31 size

The TypedArray sort comparison used the survey worktree and identical CMake and SDK
configurations. Temporal and legacy RegExp were off in both minimal en-fr builds.

| Engine checkout | Before | After | Change | Free in 1 MiB partition |
| --- | ---: | ---: | ---: | ---: |
| Desktop survey branch (`jxscript-temporal`) | 857,664 B | 857,632 B | -32 B | 190,944 B |

### Earlier TypedArray constructor and with() comparison

The TypedArray constructor and with() changes were measured on minimal en-fr firmware with
Temporal and legacy RegExp off. Each pair used identical CMake caches and SDK configurations.

| Engine checkout | Before | After | Change | Free in 1 MiB partition |
| --- | ---: | ---: | ---: | ---: |
| Control OS default (`jxscript`) | 844,128 B | 844,032 B | -96 B | 204,544 B |
| Desktop survey branch (`jxscript-temporal`) | 857,776 B | 857,664 B | -112 B | 190,912 B |

### Earlier TypedArray extensibility comparison

The TypedArray extensibility changes were measured on minimal en-fr firmware with
Temporal and legacy RegExp off. Each pair used identical CMake caches and SDK configurations.

| Engine checkout | Before | After | Change | Free in 1 MiB partition |
| --- | ---: | ---: | ---: | ---: |
| Control OS default (`jxscript`) | 844,192 B | 844,128 B | -64 B | 204,448 B |
| Desktop survey branch (`jxscript-temporal`) | 857,840 B | 857,776 B | -64 B | 190,800 B |

### Earlier TypedArray set comparison

The TypedArray fix used identical CMake caches and SDK configurations within each
pair of minimal en-fr builds. Temporal and legacy RegExp were off.

| Engine checkout | Before | After | Change | Free in 1 MiB partition |
| --- | ---: | ---: | ---: | ---: |
| Control OS default (`jxscript`) | 844,224 B | 844,192 B | -32 B | 204,384 B |
| Desktop survey branch (`jxscript-temporal`) | 857,872 B | 857,840 B | -32 B | 190,736 B |

### Earlier Object property-ordering comparison

The Object property-ordering fixes were measured on minimal en-fr firmware with Temporal
and legacy RegExp off. Each pair used identical CMake caches and generated SDK
configurations.

| Engine checkout | Before | After | Change | Free in 1 MiB partition |
| --- | ---: | ---: | ---: | ---: |
| Control OS default (`jxscript`) | 844,064 B | 844,224 B | +160 B | 204,352 B |
| Desktop survey branch (`jxscript-temporal`) | 857,712 B | 857,872 B | +160 B | 190,704 B |

### Earlier iterator-lookup comparison

The iterator lookup fixes were measured on minimal en-fr firmware with Temporal
and legacy RegExp off. Each pair used identical CMake caches and generated SDK
configurations.

| Engine checkout | Before | After | Change | Free in 1 MiB partition |
| --- | ---: | ---: | ---: | ---: |
| Control OS default (`jxscript`) | 843,984 B | 844,064 B | +80 B | 204,512 B |
| Desktop survey branch (`jxscript-temporal`) | 857,632 B | 857,712 B | +80 B | 190,864 B |

### Earlier iterator-closing comparison

With the iterator-closing fix, the minimal en-fr flashable firmware measured
843,984 bytes in the Control OS default checkout and 857,632 bytes in the
desktop survey branch. Both deltas were zero bytes. Each before-and-after
pair used identical CMake caches and generated SDK configurations, with
Temporal and legacy RegExp off.

### Earlier Set-method comparison

The Set fixes apply to all builds. The minimal en-fr S31 firmware comparisons
used Temporal and legacy RegExp off, with identical CMake caches and generated
SDK configurations within each pair.

| Engine checkout | Before | After | Change | Free in 1 MiB partition |
| --- | ---: | ---: | ---: | ---: |
| Control OS default (`jxscript`) | 844,224 B | 843,984 B | -240 B | 204,592 B |
| Desktop survey branch (`jxscript-temporal`) | 857,872 B | 857,632 B | -240 B | 190,944 B |

### Earlier bound-function comparison

The bound-function change was measured on minimal en-fr S31 firmware with
Temporal and legacy RegExp off. Each pair used identical CMake caches and
generated SDK configurations.

| Engine checkout | Before | After | Change | Free in 1 MiB partition |
| --- | ---: | ---: | ---: | ---: |
| Control OS default (`jxscript`) | 844,160 B | 844,224 B | +64 B | 204,352 B |
| Desktop survey branch (`jxscript-temporal`) | 857,808 B | 857,872 B | +64 B | 190,704 B |

### Earlier Date coercion comparison

The shared Date coercion fix uses the same code on desktop and S31. Both
minimal en-fr firmware comparisons used identical before-and-after CMake
caches and generated SDK configurations, with Temporal and legacy RegExp off.

| Engine checkout | Before | After | Change | Free in 1 MiB partition |
| --- | ---: | ---: | ---: | ---: |
| Control OS default (`jxscript`) | 844,368 B | 844,160 B | -208 B | 204,416 B |
| Desktop survey branch (`jxscript-temporal`) | 858,016 B | 857,808 B | -208 B | 190,768 B |

### Earlier Array and Proxy comparison

With Temporal and legacy RegExp off, the shared Proxy fix reduced each
flashable image by 16 bytes. The default Control OS engine went from 844,384
to 844,368 bytes and the survey branch went from 858,032 to 858,016 bytes.
Each before-and-after pair used identical CMake caches and generated SDK
configurations. ESP-IDF reported a 12-byte unpadded reduction in both builds.

### Earlier RegExp constructor and case-folding comparison

Both RegExp fixes are included in the minimal en-fr firmware. The before and
after builds used identical CMake caches and generated SDK configurations for
each checkout, with legacy RegExp and Temporal off.

| Engine checkout | Before | After | Change | Free in 1 MiB partition |
| --- | ---: | ---: | ---: | ---: |
| Control OS default (`jxscript`) | 844,160 B | 844,384 B | +224 B | 204,192 B |
| Desktop survey branch (`jxscript-temporal`) | 857,856 B | 858,032 B | +176 B | 190,544 B |

ESP-IDF reported unpadded increases of 212 bytes for the default checkout
and 170 bytes for the survey branch.

### Earlier legacy RegExp flag comparison

The legacy flag defaults to OFF. These are minimal en-fr S31 builds with
Temporal off. Each row compares the same engine checkout with only
`JAXCORE_JS_LEGACY_REGEXP` changed. Both pairs had identical generated SDK
configurations. The app partition is 1,048,576 bytes.

| Engine checkout | Flashable OFF | Flashable ON | Added | Free with ON |
| --- | ---: | ---: | ---: | ---: |
| Control OS default (`jxscript`) | 844,160 B | 845,408 B | +1,248 B | 203,168 B |
| Desktop survey branch (`jxscript-temporal`) | 857,856 B | 859,104 B | +1,248 B | 189,472 B |

The ESP-IDF unpadded sizes were 843,822 → 845,066 bytes and
857,514 → 858,758 bytes respectively (+1,244 bytes in each pair).
Relative to the previous iterator builds, the flag-off binaries grew by
576 bytes and 144 bytes respectively. That comparison includes the common
escaping and native-function source fixes. The flag-only comparison above
isolates the cost of enabling the legacy feature.

### Earlier iterator comparison

With Temporal and both import phases OFF, the minimal en-fr firmware image
decreased from 858,352 to 857,712 bytes after the iterator fixes (−640 bytes).
The unpadded size decreased from 858,010 to 857,370 bytes. The generated SDK
configuration and CMake cache matched the previous build. The updated image
leaves 190,864 bytes free in the 1 MiB app partition.

The same iterator fixes also built through Control OS with its default
`jxscript` checkout, producing an 843,584-byte firmware image. The 640-byte
comparison above uses the `jxscript-temporal` checkout on both sides.

### Earlier deferred-import comparison

| Minimal en-fr S31 image | Deferred OFF | Deferred ON | Change |
| --- | ---: | ---: | ---: |
| Flashable binary | 858,352 B | 861,376 B | +3,024 B |
| ESP-IDF unpadded image | 858,010 B | 861,032 B | +3,022 B |
| Free in 1 MiB app partition | 190,224 B | 187,200 B | −3,024 B |

Both builds used source-phase imports OFF, Temporal OFF, and ListFormat and
DurationFormat ON. Only the deferred-import flag differed in the CMake caches.
The generated SDK configurations were byte-identical.

The earlier source-only comparison on the phase 1 revision measured 858,352 B
with both features off and 859,360 B with only source imports on (+1,008 B).
Both import features default to OFF.

## Run conditions

The whole-suite desktop build enabled legacy RegExp, both import phases, Temporal, and every optional Intl feature. The runner
used the Browse locale pack and set the timezone to America/Los_Angeles.
The unrestricted run enabled every pinned feature tag and used `-a` after the
configuration argument. Isolated file lists included staging and the configured
profile's exclusions. Smaller batches separated filenames the runner considers
equal when they differ only in leading zeros. Twelve staging Date stress files
ran in separate host processes using the same runner and settings.

[Per-file failures and observed errors](test262-whole-desktop-failures.tsv) ·
[All-enabled build flags and locale pack setup](test262-intl-all-enabled.md)
