# Optional Intl.Locale

Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`, arm64 macOS,
desktop Temporal enabled, Browse CLDR 47 locale pack including Egyptian Arabic.
Both locale API flags were enabled for these tests. Each file ran once with
the full Intl profile.

| Selection | Passed | Failed | Skipped |
| --- | ---: | ---: | ---: |
| Intl.Locale | 152 | 0 | 0 |
| Intl.getCanonicalLocales | 38 | 0 | 0 |
| All intl402 | 3,100 | 222 | 0 |

Compared with canonicalization alone, 156 formerly failing files passed
and no new files failed. The four fixes outside the Locale directory cover
Locale objects passed to getCanonicalLocales and three supportedValuesOf
tests for calendars, collations, and numbering systems.

Remaining failures comprise 80 RelativeTimeFormat, 77 Segmenter, 50
PluralRules, eight String locale methods, three shared negotiation tests,
two Array locale methods, one TypedArray locale method, and one
supportedValuesOf test that uses RelativeTimeFormat.

## S31 incremental flash cost

Control OS minimal application, ESP-IDF 6.1.1, en-fr Intl profile. Both
builds used the same directory and engine source, with getCanonicalLocales
ON and Temporal OFF. The SDK configurations matched byte for byte and the
only CMake cache difference was JAXCORE_JS_INTL_LOCALE.

| Bytes | Locale OFF | Locale ON | Increase |
| --- | ---: | ---: | ---: |
| Application .bin | 892,336 | 958,736 | 66,400 |
| Image before padding | 891,988 | 958,384 | 66,396 |

The flash measurement excludes runtime heap usage. The S31 binaries were
built without flashing hardware. Separate desktop runs verified both
Locale-only and canonicalization-only configurations.

## Rerun

From the engine checkout, set JAXCORE_TEST_LOCALE_DIR to the extracted
Browse directory containing the .jxl files.

```sh
cmake -S . -B build/locale -DCMAKE_BUILD_TYPE=Release \
  -DJAXCORE_JS_TEMPORAL=ON -DJAXCORE_JS_INTL_LOCALE=ON \
  -DJAXCORE_JS_INTL_CANONICAL_LOCALES=ON
cmake --build build/locale --target run-test262 --parallel
runner=build/locale/run-test262
"$runner" -t 1 -c test262-intl-full.conf -d test262/test/intl402/Locale
"$runner" -t 1 -c test262-intl-full.conf -d test262/test/intl402/Intl/getCanonicalLocales
"$runner" -t 1 -c test262-intl-full.conf
```
