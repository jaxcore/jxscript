# JXScript build flags

Pass CMake options at configure time as `-DNAME=ON` or `-DNAME=OFF`. For
example, from the repository root:

```sh
cmake --preset desktop -DJAXCORE_JS_LEGACY_REGEXP=ON
cmake --build --preset desktop --parallel
```

These defaults apply to the desktop build and the ESP32-S31 engine component.
`JAXCORE_JS_TEMPORAL_NAMED_ZONES` applies to macOS. The remaining Temporal
options only take effect when Temporal is enabled. Individual firmware
presets can override the defaults.

| Option | Default | Effect |
| --- | --- | --- |
| `JAXCORE_JS_ATOMICS` | ON | Include the ECMAScript Atomics object on supported targets |
| `JAXCORE_JS_ATOMICS_WAIT_ASYNC` | ON | Include waitAsync when Atomics is enabled |
| `JAXCORE_JS_DEFERRED_IMPORTS` | OFF | Build deferred import evaluation support |
| `JAXCORE_JS_EXPLICIT_RESOURCE_MANAGEMENT` | ON | Include explicit resource management |
| `JAXCORE_JS_INTL_CANONICAL_LOCALES` | OFF | Include Intl.getCanonicalLocales in Intl-enabled builds |
| `JAXCORE_JS_INTL_DURATION_FORMAT` | OFF | Include Intl.DurationFormat in Intl-enabled builds without Temporal |
| `JAXCORE_JS_INTL_ISLAMIC_CIVIL` | OFF | Include Islamic civil DateTimeFormat calendar in Intl-enabled builds |
| `JAXCORE_JS_INTL_LIST_FORMAT` | OFF | Include Intl.ListFormat in Intl-enabled builds without Temporal |
| `JAXCORE_JS_INTL_LOCALE` | OFF | Include Intl.Locale in Intl-enabled builds |
| `JAXCORE_JS_INTL_LUNISOLAR` | OFF | Include Chinese and Dangi DateTimeFormat calendars in Intl-enabled builds |
| `JAXCORE_JS_INTL_PLURAL_RULES` | OFF | Include cardinal and ordinal Intl.PluralRules in Intl-enabled builds |
| `JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT` | OFF | Include Intl.RelativeTimeFormat in Intl-enabled builds |
| `JAXCORE_JS_INTL_SEGMENTER` | OFF | Include Intl.Segmenter in Intl-enabled builds |
| `JAXCORE_JS_LEGACY_FUNCTION_REFLECTION` | OFF | Expose caller and arguments on ordinary non-strict functions |
| `JAXCORE_JS_LEGACY_REGEXP` | OFF | Enable legacy RegExp match accessors and compile receiver checks |
| `JAXCORE_JS_PROMISE_KEYED` | OFF | Include Promise.allKeyed and Promise.allSettledKeyed |
| `JAXCORE_JS_SHADOW_REALM` | OFF | Include ShadowRealm construction and evaluation |
| `JAXCORE_JS_SOURCE_PHASE_IMPORTS` | OFF | Build source-phase import support |
| `JAXCORE_JS_TEMPORAL` | OFF | Enable Temporal and its Intl integration |
| `JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS` | ON | Include Islamic, Coptic, Ethiopic, Chinese, and Dangi calendar variants |
| `JAXCORE_JS_TEMPORAL_HEBREW` | ON | Include the Hebrew calendar when Temporal is enabled |
| `JAXCORE_JS_TEMPORAL_NAMED_ZONES` | ON | Use the macOS time zone provider for Temporal |
| `JAXCORE_JS_UINT8ARRAY_BASE64` | ON | Include Uint8Array Base64 and hex conversion methods |
| `JXSCRIPT_ENABLE_JIT` | OFF | Include the experimental baseline JIT on macOS arm64 or ESP32-S31 |

## Feature notes

The default portable build includes Atomics, `waitAsync`, Uint8Array Base64 and hex methods, and explicit resource management. Set `-DJAXCORE_JS_EXPLICIT_RESOURCE_MANAGEMENT=OFF` to omit `using`, `await using` and the disposal builtins on smaller targets. [Atomics configuration](optional-atomics.md) · [Uint8Array codecs](uint8array-codecs.md) · [Explicit resource management](explicit-resource-management.md)

Set `-DJAXCORE_JS_LEGACY_REGEXP=ON` to enable legacy RegExp match properties such as `RegExp.$1`, `input` and `lastMatch`, plus realm and subclass checks for `RegExp.prototype.compile()`. The flag defaults to OFF in standalone and S31 builds. Source escaping and `RegExp.escape()` work in both configurations.

Set `-DJAXCORE_JS_LEGACY_FUNCTION_REFLECTION=ON` for legacy code that reads `fn.caller` or `fn.arguments` on ordinary non-strict functions. The flag defaults to OFF on desktop and S31. Strict callers remain hidden. This option is independent of Annex B block functions named `arguments`. [Behavior, Test262 results and S31 size](../compatibility/reports/test262-desktop-overview.md#legacy-function-reflection)

Enable Temporal on desktop with `-DJAXCORE_JS_TEMPORAL=ON`. The default desktop preset keeps it disabled. [Temporal implementation and Test262 profiles](temporal-instant.md)

Set `-DJAXCORE_JS_PROMISE_KEYED=ON` to enable `Promise.allKeyed()` and `Promise.allSettledKeyed()` on desktop or S31. Both default off. The methods accept an object and preserve its enumerable own string and symbol keys in a null-prototype result. [Test262 coverage and S31 size](../compatibility/reports/test262-desktop-overview.md#keyed-promise-combinators)

Set `-DJAXCORE_JS_SHADOW_REALM=ON` to enable `ShadowRealm`, including `evaluate(source)` and asynchronous `importValue(specifier, exportName)`. The flag defaults to OFF on desktop and S31. The shell supports file modules. Embedders can register a realm-aware loader with `JS_SetShadowRealmModuleLoader` after configuring their regular loader. It receives the importing realm’s context and must create modules in that context. [Coverage and S31 measurements](../compatibility/reports/test262-desktop-overview.md#shadowrealm-module-imports)

Source-phase imports and deferred imports have independent, default-off build flags. Both are implemented on the desktop and can be enabled independently on S31. [Build settings, usage and test coverage](import-phases.md)

## Platform build options

For a Control OS Browse firmware image, the corresponding build settings are `JAXCORE_INTL_PROFILE=en-fr` (default) and `JAXCORE_INTL_PROFILE=en` on the S31 firmware build command in Jaxcore Control OS. See the [locale configuration](../intl/README.md) for individual French selections and SD installation.

The experimental JIT is included in the source tree and defaults to OFF. On Apple silicon, configure the desktop preset with `cmake --preset desktop -DJXSCRIPT_ENABLE_JIT=ON`. ESP32-S31 has a dedicated smoke firmware preset. [S31 JIT smoke build](../s31/README.md#constant-return-jit-smoke-test) · [JIT benchmarks](../benchmarks/README.md)

For the nRF54 firmware builder, pass `--with-io` to include the optional
Jaxcore Libraries GPIO integration. [nRF54 build notes](../NOTES.md#nrf54lm20b-engine-port)
