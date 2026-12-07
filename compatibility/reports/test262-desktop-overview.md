# Whole Test262 desktop survey

The macOS arm64 Release build ran **102,037 executions across 53,125
distinct files** at Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`.
The runner exercised both strict and non-strict mode wherever the metadata
permits. Each file passed only if every applicable execution passed.

| Count | Passed | Failed | Skipped or excluded |
| --- | ---: | ---: | ---: |
| Files | 53,121 | 4 | 0 |
| Executions | 102,033 | 4 | 0 |

| Directory | Passed files | Failed files |
| --- | ---: | ---: |
| annexB | 1,085 | 1 |
| built-ins | 23,480 | 0 |
| harness | 116 | 0 |
| intl402 | 3,322 | 0 |
| language | 23,635 | 2 |
| staging | 1,483 | 1 |

## Reflect argument-list lengths

`Reflect.apply`, `Reflect.construct` and `Function.prototype.apply` convert
array-like lengths with `ToLength` before enforcing the 65,535-argument limit.
Negative lengths supply zero arguments. A length of 2³² exceeds the limit.
All 68 focused files passed across 128 executions on both the default and
all-enabled desktop builds. Only the two executions of the staging Reflect
argument-list test changed outcome in the whole survey.

## Legacy function reflection

With `JAXCORE_JS_LEGACY_FUNCTION_REFLECTION=ON`, an active ordinary non-strict
function exposes its eligible caller and a fresh snapshot of its arguments.
Both properties return `null` on an inactive function. A strict caller is
hidden. The enabled build retains the throwing accessors on `Function.prototype`.
The default build preserves its previous behavior for non-strict receivers.

All 12 targeted SpiderMonkey staging files (13 executions) passed with the
flag enabled. A broader selection covering Function, ShadowRealm and restricted
properties passed all 1,216 executions across 751 files. Both focused runs
passed in the JIT-enabled build and the interpreter build. The full desktop
control run with reflection off matched the previous outcome for every file
(53,108 passed, 17 failed). Only the 12 targeted files changed outcome when enabled.

| Minimal en-fr S31 image | Flag OFF | Flag ON | Change |
| --- | ---: | ---: | ---: |
| Flashable binary | 868,960 B | 869,616 B | +656 B |
| ESP-IDF unpadded image | 868,614 B | 869,274 B | +660 B |
| Free in 1 MiB app partition | 179,616 B | 178,960 B | −656 B |

Both S31 builds used Temporal, legacy RegExp, ShadowRealm and JIT off. The
generated SDK configurations matched byte for byte. The CMake caches differed
only in the reflection flag. [ECMAScript restrictions on legacy function properties](https://tc39.es/ecma262/multipage/error-handling-and-language-extensions.html#sec-forbidden-extensions)

## Legacy Date parsing

An offset attached to a space-separated time now adjusts the instant, including
when the clock omits seconds. Multiple numeric year fields make the legacy
date invalid. Both targeted files passed in strict and non-strict mode on the
default and all-enabled builds. All 660 Date files passed across 1,320
executions in the desktop survey. Only the two targeted files changed outcome.

## Grouping keys and destructuring shorthand

`Object.groupBy` converts each callback result to a property key once and
reuses it to look up or create the group. Object patterns require a colon
after quoted, numeric, and computed property names. The two staging files
passed in strict and non-strict mode on the portable and all-enabled builds.
All 7,723 focused files passed across 15,276 executions. Only the four
targeted executions changed outcome in the whole desktop suite.

## Annex B block functions named arguments

JXScript implements the Annex B block-function algorithm in all builds.
In a non-strict function with an implicit `arguments` binding, evaluating
the block declaration assigns the function to that existing binding. An
explicit parameter named `arguments` prevents this assignment. The pinned
2017 test `block-decl-func-skip-arguments.js` expects the implicit arguments
object to survive and remains visible as a known discrepancy in the raw
totals. The two SpiderMonkey staging tests agree with the current algorithm.
[FunctionDeclarationInstantiation](https://tc39.es/ecma262/multipage/ordinary-and-exotic-objects-behaviours.html#sec-functiondeclarationinstantiation)

## ShadowRealm module imports

All 64 ShadowRealm files passed across 124 executions. Compared with step 2,
the 12 `importValue()` files account for all 20 newly passing executions.
The shell also exercised top-level await, callable and undefined exports,
per-realm module caching, and rejection of missing and non-callable object exports.

## ShadowRealm callable wrappers

With `JAXCORE_JS_SHADOW_REALM=ON`, all 52 constructor, evaluation and
wrapped-function files passed at step 2. The 12 `importValue()` files still failed then.
Across the 64 focused files, 104 executions passed and 20 failed. Only the
23 previously failing callable files changed outcome in the whole suite.

Functions can cross as receivers, arguments and return values. Each crossing
creates a fresh callable in the receiving realm. Runtime checks also cover
argument-before-receiver order, wrapper lifetime and non-constructibility.
The feature defaults to OFF on desktop and S31.

## ShadowRealm construction and evaluation

The unrestricted desktop survey enabled `JAXCORE_JS_SHADOW_REALM`. Of the
64 focused files, 29 passed and 35 failed (58 passing and 66 failing executions).
Only those 29 files improved across the whole suite. Each instance has its
own persistent global object. Evaluations accept strings, return primitives
and recreate parse and execution errors in the evaluating method’s realm.
The standard portable profile keeps the feature disabled.

At milestone 1, 23 callable files and 12 module-import files still failed.

## Public class member decorators

All four public member-decorator files passed across eight executions. All 20
class and member decorator files passed across 34 executions in both the
desktop build and a portable host build with explicit resource management,
Atomics and Temporal off. Only the four member files changed outcome in the
whole suite. Additional source and compiled-bytecode checks exercise method
replacement, computed keys, initializer ordering and decorated auto-accessors.
Decorating private members remains unsupported.

## Class decorators

All 16 class-decorator files passed across 26 executions. In that run, the four files
that decorate class elements failed at the member declaration across eight
executions. Only the 16 class-decorator files changed outcome in the whole
suite. Runtime regression checks cover member receivers, decorator order,
class replacement, static private access, inferred names and initializer
registration. The same checks passed from compiled bytecode.

## Class auto-accessors

All four auto-accessor files passed in strict and non-strict mode. The
declaration and expression grammar files exercise class element names. The
two staging files cover public and private accessors, static access, inheritance
and overrides. Only these four files changed outcome in the whole suite.
At that point, 20 files covering decorator syntax still failed.

## Literal star exports and for-in initializer names

A quoted `"*"` import or re-export resolves the corresponding named binding.
Namespace imports retain namespace identity. The local string-export test
verifies that a later assignment is visible through both import paths, in
source and compiled bytecode. Sloppy-mode `for (var … in …)` initializers
infer names for anonymous functions and classes and preserve explicit names.

Both targeted Test262 files passed. Across 988 focused files, 1,168 of
1,188 executions passed. The 20 remaining failures all cover ShadowRealm
importValue. Only the two targeted files changed outcome in the whole suite.

## Class strict mode and computed super properties

Computed class member names and heritage expressions execute in strict mode
even when the enclosing script is sloppy. Computed super references evaluate
the key expression before looking up the base, and accessors receive the
original receiver. The local regression tests also cover generator cleanup
and a class defined inside a with statement.

Both targeted files passed in both modes. Across 9,331 class and super files,
18,397 of 18,437 executions passed, up from 18,394 before this batch. All
40 remaining failures were present before the fixes. Relative to the last
whole survey, four files changed outcome. Two were the class regressions and
two were the preceding frozen-array sort and bound-function fixes.

## Function scope and call receivers

A default-parameter closure keeps its own `arguments` binding when the
body declares `var arguments`. A bare call to a strict function found in an
eval variable environment receives `undefined` as its receiver. Dynamic
function constructors preserve the generated name `anonymous` without
introducing a binding for it inside the function.

All four executions of the three targeted files passed. Across 6,110
related files, 10,148 of 10,230 executions passed. The remaining 82
failures also occurred before this change. Only the three targeted files
changed outcome in the unrestricted suite.

## JSON reviver source text for duplicate keys

When an object member appears more than once, the reviver receives the source
text of its last value. For example, parsing `{"x":4,"x":4.00}` supplies
`"4.00"` as the source for `x`. All 408 executions across 204 focused JSON
files passed. Only the staging JSON source regression changed outcome in the
unrestricted survey, passing in both modes.

## Catch completion values

When a thrown exception enters a catch clause, the handler starts with an
undefined completion value. An empty handler therefore discards the last
expression evaluated in the try block. The staging regression passed in
both modes. Across 251 files covering try, break, and continue statements,
all 488 executions passed. Only the staging regression changed outcome in
the unrestricted suite.

## Dynamic functions, optional chaining, and arrow functions

Dynamic function constructors check the generated parameter and body boundaries.
The parser rejects an optional chain directly in a constructor operand and
propagates the surrounding restriction on `in` into concise arrow bodies.
All three staging files now pass (five executions). Across 13,438 related
files, 26,062 of 26,108 executions passed. The 46 remaining failures also
occurred before the change. Only the three targeted files changed outcome
in the unrestricted suite.

## Proxy invariants

Only the two targeted staging files changed outcome in the full survey.
Both passed in strict and non-strict mode. A proxy reporting
a frozen data property must preserve its value under SameValue, and a proxy
reporting a non-configurable accessor must preserve its getter and setter.
Nested proxies now compare null prototypes correctly and consult the target’s
isExtensible trap when validating property descriptors.

Across 508 Proxy and Reflect files, 993 of 995 executions passed. The two
failures both came from the existing 65,535-argument limit in
`staging/sm/Reflect/argumentsList.js`.

## Function and property syntax

The parser now checks accessor rest parameters, computed property names, and
arrow bodies against their respective grammar productions. Async arrow parameters
and generator expression names also honor the keyword restrictions of their
grammar context. The six staging files passed all 11 executions. Across 12,367
related parser files, 24,084 of 24,124 executions passed. The 40 remaining
failures also occurred before this batch. Only the six targeted files changed
outcome in the unrestricted run.

## Keyed Promise combinators

The desktop survey enables `JAXCORE_JS_PROMISE_KEYED`. All 12 pinned
await-dictionary files passed both executions. The built-in and staging Promise
directories passed all 1,313 executions across 660 files. These 12 files were
the only changed outcomes in the unrestricted suite. The configured portable
run at that milestone still reported the older Annex B arguments test.

The local behavioral test covers own enumerable string and symbol keys, input
mutation during enumeration, settlement order, subclass resolve hooks, and
shared callback guards. Run it on an enabled build with
`qjs --module tests/promise-keyed.js`. Default desktop and S31 builds omit
both methods. [Proposal](https://tc39.es/proposal-await-dictionary/)

## Sloppy-mode function declarations and direct eval

All seven targeted staging files passed. Block functions now copy the active lexical
binding at the declaration, after checking enclosing declarations for conflicts.
Direct eval updates the caller’s variable environment, including when a catch
parameter or with-object intervenes. An explicit parameter named arguments still
blocks the legacy copy.

At that milestone, the pinned 2017 Annex B file block-decl-func-skip-arguments.js failed.
It expects the implicit arguments object to survive the copy. Current ECMAScript
copies into that binding, and Node 24.19.0 reproduces the same older-test failure.
The combined Annex B and focused run passed 1,416 of 1,417 executions.
[FunctionDeclarationInstantiation](https://tc39.es/ecma262/multipage/ordinary-and-exotic-objects-behaviours.html#sec-functiondeclarationinstantiation)

## Atomics validation after argument conversion

Atomics load, store, and read-modify-write operations report TypeError if
argument conversion detaches the buffer or leaves the view out of bounds.
An invalid index in an otherwise valid view still produces RangeError.
The fix uses the existing Atomics flag. With it disabled, the host build
has no Atomics global. The 384 focused files passed all 768 executions.
Only the staging detached-buffers file changed outcome in the full survey.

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
| Selected | 51,551 | 1 |
| Feature skips | 89 | 2 |
| Path exclusions | 1,481 | 1 |

The earlier configured portable run passed 83,264 of 83,265 executions (the older arguments test failed) with legacy RegExp and both import
features enabled. It reported 4,676 feature skips and 4,806 exclusions. The
unrestricted survey included all of those files.

## S31 size

| Minimal en-fr S31 firmware, Temporal off | Before grouping and parser fixes | After | Change | Free in 1 MiB |
| --- | ---: | ---: | ---: | ---: |
| ShadowRealm OFF | 865,728 B | 865,728 B | 0 B | 182,848 B |
| ShadowRealm ON | 868,640 B | 868,624 B | −16 B | 179,952 B |

The flashable images used identical before-and-after CMake and SDK settings for each configuration.

### Earlier Annex B comparison

| Minimal en-fr S31 firmware, Temporal off | Pinned-test behavior | Specification behavior | Change | Free in 1 MiB |
| --- | ---: | ---: | ---: | ---: |
| ShadowRealm OFF | 865,760 B | 865,728 B | −32 B | 182,848 B |
| ShadowRealm ON | 868,672 B | 868,640 B | −32 B | 179,936 B |

The CMake caches and generated SDK configurations matched the step 3 baseline
for each setting. Sizes are the flashable firmware images.

### Earlier ShadowRealm module import comparison

| Minimal en-fr S31 firmware, Temporal off | Step 2 | Step 3 | Change | Free in 1 MiB |
| --- | ---: | ---: | ---: | ---: |
| ShadowRealm OFF | 865,728 B | 865,728 B | 0 B | 182,848 B |
| ShadowRealm ON | 867,616 B | 868,640 B | +1,024 B | 179,936 B |

The step 2 and step 3 CMake caches and generated SDK configurations matched for each flag setting. Sizes are the flashable firmware images.

### Earlier ShadowRealm callable wrapper comparison

| Minimal en-fr S31 firmware, Temporal off | Step 1 | Step 2 | Change |
| --- | ---: | ---: | ---: |
| ShadowRealm on | 866,688 B | 867,616 B | +928 B |
| ShadowRealm off (default) | 865,712 B | 865,728 B | +16 B |

The enabled image leaves 180,960 bytes free in the 1 MiB partition. On/off
settings matched the corresponding step 1 caches and SDK configurations.
The shared function-name and length code is used by `bind()` in both builds.
Unpadded images grew by 942 bytes enabled and 6 bytes disabled.

### Earlier ShadowRealm construction comparison

With Temporal off, the minimal en-fr image measured 865,712 bytes with
ShadowRealm off and 866,688 bytes with it on (+976 bytes). The enabled image
leaves 181,888 bytes free in the 1 MiB partition. The generated SDK settings
matched byte for byte. Only `JAXCORE_JS_SHADOW_REALM` differed in the CMake
caches. Both images were built without flashing the device.

### Earlier public member decorator comparison

Public member decorators increased the minimal en-fr flashable image from
861,904 to 865,712 bytes (+3,808 bytes), leaving 182,864 bytes in the 1 MiB
partition. The CMake caches and generated SDK settings matched byte for byte.
Temporal, legacy RegExp, Atomics and keyed Promises were off in both builds.

### Earlier class decorator comparison

Class decorators increased the minimal en-fr flashable image from 860,288 to
861,904 bytes (+1,616 bytes), leaving 186,672 bytes in the 1 MiB partition.
CMake caches and generated SDK settings matched byte for byte. Temporal,
legacy RegExp, Atomics and keyed Promises were off in both builds.

### Earlier class auto-accessor comparison

Class auto-accessors increased the minimal en-fr flashable image from 859,280
to 860,288 bytes (+1,008 bytes). The 1 MiB app partition has 188,288 bytes
free. The before-and-after CMake caches and SDK configurations matched byte
for byte. Both builds had Temporal, legacy RegExp, Atomics and keyed Promises
off.

### Earlier literal star and for-in comparison

The literal star and for-in fixes increased the minimal en-fr S31 image
from 859,248 to 859,280 bytes (+32 bytes), leaving 189,296 bytes in the
1 MiB app partition. The CMake caches and generated SDK settings matched
byte for byte. Temporal, legacy RegExp, Atomics, and keyed Promises were off.

### Earlier class comparison

The class fixes added 464 bytes to the minimal en-fr S31 image, from
858,784 to 859,248 bytes. The 1 MiB app partition has 189,328 bytes free.
Both images include the preceding Array and Function fixes. CMake caches
and generated SDK settings matched byte for byte, with Temporal, legacy
RegExp, Atomics, and keyed Promises off.

### Earlier function scope comparison

The function-scope fixes increased the minimal en-fr S31 image from
858,624 to 858,784 bytes (+160 bytes), leaving 189,792 bytes in the 1 MiB
app partition. The CMake caches and generated SDK settings matched byte
for byte. Temporal, legacy RegExp, Atomics, and keyed Promises were off.

### Earlier JSON reviver comparison

The JSON source fix increased the minimal en-fr S31 image from 858,592 to
858,624 bytes (+32 bytes), leaving 189,952 bytes in the 1 MiB app partition.
CMake caches and generated SDK settings matched byte for byte. Temporal,
legacy RegExp, Atomics, and keyed Promises were off.

### Earlier catch completion comparison

The catch completion fix added 0 bytes to the minimal en-fr S31 firmware
image. Both builds measured 858,592 bytes, leaving 189,984 bytes in the
1 MiB app partition. Their CMake caches and generated SDK settings matched.
Temporal, legacy RegExp, Atomics, and keyed Promises were off.

### Earlier dynamic function and parser comparison

The parser fixes increased the minimal en-fr image from 858,336 to 858,592
bytes (+256 bytes), leaving 189,984 bytes in the 1 MiB app partition.
The CMake caches and generated SDK settings matched byte for byte. Temporal,
legacy RegExp, Atomics, and keyed Promises were off in both builds.

### Earlier Proxy comparison

The Proxy fixes increased the minimal en-fr S31 image from 858,224 to
858,336 bytes (+112 bytes), leaving 190,240 bytes in the 1 MiB app partition.
The CMake caches and generated SDK settings matched byte for byte. Temporal,
legacy RegExp, Atomics, and keyed Promises were off in both builds.

### Earlier parser comparison

The minimal en-fr S31 image from the regular worktree grew from 858,064 to
858,224 bytes (+160 bytes), leaving 190,352 bytes in the 1 MiB partition.
An isolated before-and-after rebuild independently measured the same delta
(858,016 to 858,176 bytes). The before-and-after builds used identical CMake and generated SDK
settings with Temporal, legacy RegExp, Atomics, and keyed Promises off.

### Earlier keyed Promise comparison

| Minimal en-fr S31 | Keyed Promises off | Keyed Promises on | Change |
| --- | ---: | ---: | ---: |
| Flashable image | 858,064 B | 859,280 B | +1,216 B |
| Free in 1 MiB partition | 190,512 B | 189,296 B | −1,216 B |

The generated SDK configurations matched byte for byte. Only
`JAXCORE_JS_PROMISE_KEYED` differed between CMake caches. Temporal, Atomics,
and legacy RegExp were off.

### Earlier sloppy-mode binding comparison

The sloppy-mode binding fixes changed the minimal en-fr survey-worktree image
from 857,632 to 858,080 bytes (+448 bytes), leaving 190,496 bytes in the
1 MiB partition. CMake and SDK configurations matched. Atomics, legacy RegExp,
and Temporal were off.

### Earlier Atomics validation comparison

The Atomics validation change was measured on minimal en-fr firmware built from the
survey worktree. Each before-and-after pair used identical CMake caches and SDK
configurations, with waitAsync, Temporal, and legacy RegExp off.

| Atomics | Before | After | Change | Free in 1 MiB partition |
| --- | ---: | ---: | ---: | ---: |
| On | 862,736 B | 862,752 B | +16 B | 185,824 B |
| Off | 857,632 B | 857,632 B | +0 B | 190,944 B |

### Earlier TypedArray sort comparison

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

The whole-suite desktop build enabled legacy function reflection, ShadowRealm, keyed Promise combinators, legacy RegExp, both import phases, Temporal, and every optional Intl feature. The runner
used the Browse locale pack and set the timezone to America/Los_Angeles.
The unrestricted run enabled every pinned feature tag and used `-a` after the
configuration argument. Isolated file lists included staging and the configured
profile's exclusions. Smaller batches separated filenames the runner considers
equal when they differ only in leading zeros. Twelve staging Date stress files
ran in separate host processes using the same runner and settings.

[Per-file failures and observed errors](test262-whole-desktop-failures.tsv) ·
[All-enabled build flags and locale pack setup](test262-intl-all-enabled.md)
