# Intl.PluralRules

## Batch 2 — selectRange

With the same Test262 revision and Temporal OFF, all 9 range files and
all 52 PluralRules files passed. The full Intl run passed 879 of 3,322
files, with 2,443 failures and zero skips. All seven newly passing files
were previous range failures. No new failing paths appeared. An additional
check covered 437 explicit CLDR 47 range entries using distinct endpoints.

The S31 application grew from 971,616 to 972,880 bytes, an incremental
1,264 bytes for range support. Both builds had PluralRules, Locale and
getCanonicalLocales ON and Temporal OFF. The CMake caches and generated
SDK configurations matched byte for byte. The measurement covers flash.

## Batch 1 — cardinal and ordinal selection

The desktop and S31 builds kept Temporal OFF, Intl.Locale ON, and
Intl.getCanonicalLocales ON. Test262 revision
`a6f387de323eb9ae56448bdb71c5d315df631ce4` ran on arm64 macOS with the
Browse locale pack containing Egyptian Arabic. Both suites ran every file
once in the full Intl profile.

| Selection | Passed | Failed | Skipped |
| --- | ---: | ---: | ---: |
| PluralRules enabled, focused | 45 | 7 | 0 |
| PluralRules disabled, full Intl | 829 | 2,493 | 0 |
| PluralRules enabled, full Intl | 872 | 2,450 | 0 |

The enabled build fixed 43 files and introduced zero new failing paths.
All seven remaining focused failures exercise selectRange. Nine files cover
that method. Two expect TypeError and already pass when the method is
absent. The implementation also matched 6,911 CLDR 47 standard-notation
example values, using the number of visible fraction digits in each example.

The full profile includes 2,004 intl402/Temporal tests. All fail with Temporal
OFF. This build also gates DurationFormat and ListFormat with Temporal,
accounting for 111 and 80 failing files in their directories. Other failures
include 80 RelativeTimeFormat, 77 Segmenter, and 75 DateTimeFormat files.

## S31 size

ESP-IDF 6.1.1, Control OS minimal manifest, en-fr Intl profile. Both
builds used the same directory. The generated SDK configs matched byte
for byte. Only JAXCORE_JS_INTL_PLURAL_RULES differed in the CMake caches.
The corresponding formatter bytecode was verified inside each image.

| Bytes | OFF | ON | Increase |
| --- | ---: | ---: | ---: |
| Application .bin | 958,736 | 971,616 | 12,880 |
| ESP-IDF image before padding | 958,384 | 971,264 | 12,880 |

## Rerun

Set JAXCORE_TEST_LOCALE_DIR to the extracted Browse .jxl directory, then
run from the engine checkout.

```sh
cmake -S . -B build/plural -DCMAKE_BUILD_TYPE=Release \
  -DJAXCORE_JS_TEMPORAL=OFF -DJAXCORE_JS_INTL_CANONICAL_LOCALES=ON \
  -DJAXCORE_JS_INTL_LOCALE=ON -DJAXCORE_JS_INTL_PLURAL_RULES=ON
cmake --build build/plural --target run-test262 qjs_exe --parallel
build/plural/qjs tests/plural-rules.js
build/plural/run-test262 -t 1 -c test262-intl-full.conf -d test262/test/intl402/PluralRules
build/plural/run-test262 -t 1 -c test262-intl-full.conf
```
