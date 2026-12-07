# Optional module import phases

Desktop CMake and the ESP-IDF engine component accept the following independent options.
Both features are implemented. Each can be enabled on its own.

| Build option | Default | Syntax |
| --- | --- | --- |
| `JAXCORE_JS_SOURCE_PHASE_IMPORTS` | OFF | `import source binding from "./module"` and `import.source(specifier)` |
| `JAXCORE_JS_DEFERRED_IMPORTS` | OFF | `import defer * as ns from "./module.js"` and `import.defer(specifier)` |

For a source-only desktop build, configure with
`cmake -S . -B build/source-imports -DJAXCORE_JS_SOURCE_PHASE_IMPORTS=ON`.
For deferred-only development, use a separate build directory and
`-DJAXCORE_JS_DEFERRED_IMPORTS=ON`. The same option names apply to S31.
Keep Temporal OFF for the S31 comparisons.

## Phase 1 — Source-phase imports

With `JAXCORE_JS_SOURCE_PHASE_IMPORTS=ON`, both import forms request a host module's source object. Static imports bind it during linking. Dynamic imports return it through a promise. Ordinary JavaScript modules have no source representation and produce a `SyntaxError`. The source request leaves the target unevaluated. A later ordinary import uses the same module record and evaluates it.

A native loader can call `JS_NewModuleSource(ctx, module, "FixtureModule")` once after creating its C module. The module retains the object. The caller owns the returned reference and can attach host data or properties before releasing it. The supplied class name appears through `Symbol.toStringTag`. Embedders can retrieve the per-realm intrinsic through `JS_GetAbstractModuleSource(ctx)`. The Test262 host exposes it as `$262.AbstractModuleSource`.

The `api-test` target exercises successful static and dynamic retrieval, identity, branding, bytecode serialization, and the later evaluation of the target. Ordinary bytecode remains readable with source imports enabled. Bytecode containing source imports requires a source-enabled reader.

The [whole-suite report](../compatibility/reports/test262-desktop-overview.md) records the focused results, remaining failures and paired S31 sizes.

## Phase 2 — Deferred imports

With `JAXCORE_JS_DEFERRED_IMPORTS=ON`, a static deferred import loads and links a module before its synchronous body runs.

```js
import defer * as editor from "./editor.js";

// Reading this export runs editor.js and its ordinary dependencies.
editor.open();
```

The dynamic form, `await import.defer("./editor.js")`, yields the same deferred namespace. An ordinary import of the same module gets a separate namespace and shares the module's execution and cached errors. Reading a string property (even a missing one) or enumerating keys triggers evaluation. The deferred namespace omits `then`, so returning it from a promise doesn't accidentally run the module. Reading `Symbol.toStringTag` returns `"Deferred Module"` without evaluating it.

Dependencies with top-level `await` start as part of importing the graph. The dynamic import waits for those asynchronous dependencies. If a namespace access would require synchronous evaluation of a module that is still evaluating asynchronously, it throws `TypeError`.

All 225 deferred-import Test262 files passed with only deferred imports enabled and again with both import phases enabled. The native `api-test` also serializes and reloads a module containing both deferred forms and verifies exactly-once evaluation. The S31 comparison used source-phase imports OFF and Temporal OFF in both builds.

[Whole-suite results and S31 measurements](../compatibility/reports/test262-desktop-overview.md) · [Source-phase imports proposal](https://tc39.es/proposal-source-phase-imports/) · [Deferred imports proposal](https://tc39.es/proposal-defer-import-eval/)
