# Intl.ListFormat and DurationFormat

## Standalone ListFormat

Enable `JAXCORE_JS_INTL_LIST_FORMAT` to use the same constructor, list
patterns and iterator handling as the Temporal profile. The standalone flag
defaults to OFF on desktop and S31. Temporal builds continue to include
ListFormat for DurationFormat.

On arm64 macOS, both runs used UTC, the same Browse locale pack and Test262
revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`. Temporal was OFF.

| Run | Passed | Failed | Skipped |
| --- | ---: | ---: | ---: |
| ListFormat OFF, focused | 1 | 80 | 0 |
| ListFormat ON, focused | 81 | 0 | 0 |
| ListFormat OFF, full Intl | 1,045 | 2,277 | 0 |
| ListFormat ON, full Intl | 1,125 | 2,197 | 0 |

The only file already passing in the focused directory was
`constructor/constructor/options-getoptionsobject.js`. All 80 new passes
were in ListFormat. No previously passing file failed. All 81 focused files
also passed with Locale, PluralRules and RelativeTimeFormat disabled.

A separate comparison against the pre-change Temporal binary exercised all
20 CLDR list profiles, three types, three styles and 11 inputs per combination.
The 1,980 rows matched exactly for resolved options, formatted text and ordered
parts. Cases included empty strings, multilingual elements, and contextual
Spanish conjunctions and disjunctions.

### S31 application and partition

Control OS minimal preview, ESP-IDF 6.1.1, en-fr profile. Islamic civil,
lunisolar formatting, Segmenter, RelativeTimeFormat, PluralRules, Locale and
getCanonicalLocales were ON. The paired builds used the same directory.
Only JAXCORE_JS_INTL_LIST_FORMAT changed in the CMake caches. The generated
SDK configs were identical, and the expected formatter bytecode was verified
in each application image.

| ListFormat | Application bytes | Fit in 1,048,576-byte factory partition |
| --- | ---: | --- |
| OFF | 1,047,408 | 1,168 bytes free |
| ON | 1,055,872 | 7,296 bytes over |

The measured increase was 8,464 bytes. ESP-IDF linked and emitted the ON
binary, then rejected it at the partition-size check. No firmware was flashed.

### Repeat the standalone runs

```sh
cmake -S . -B build/list -DCMAKE_BUILD_TYPE=Release \
  -DJAXCORE_JS_TEMPORAL=OFF -DJAXCORE_JS_INTL_CANONICAL_LOCALES=ON \
  -DJAXCORE_JS_INTL_LOCALE=ON -DJAXCORE_JS_INTL_PLURAL_RULES=ON \
  -DJAXCORE_JS_INTL_RELATIVE_TIME_FORMAT=ON -DJAXCORE_JS_INTL_SEGMENTER=ON \
  -DJAXCORE_JS_INTL_LUNISOLAR=ON -DJAXCORE_JS_INTL_ISLAMIC_CIVIL=ON \
  -DJAXCORE_JS_INTL_LIST_FORMAT=ON
cmake --build build/list --target run-test262 --parallel
unzip -oq ../jaxcore-browse/assets/jaxcore-sd-locales.zip -d build/list/pack
export TZ=UTC JAXCORE_TEST_LOCALE_DIR="$PWD/build/list/pack/jaxcore/locales"
build/list/run-test262 -t 1 -c test262-intl-full.conf -d test262/test/intl402/ListFormat
build/list/run-test262 -t 1 -c test262-intl-full.conf
```

## Earlier Temporal integration

Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`.
Release arm64 macOS with the Browse CLDR 47 locale packs.

| Suite | Pass | Fail | Skip |
| --- | ---: | ---: | ---: |
| ListFormat | 81 | 0 | 0 |
| DurationFormat | 111 | 0 | 0 |
| Core Temporal | 4,577 | 0 | 0 |
| Intl Temporal | 2,004 | 0 | 0 |

All 111 DurationFormat files ran with the built-in Intl functions and
the pinned harness. The 38 files that previously needed the ListFormat
reference helper now pass directly. The Browse locale pack now provides
Serbian (`sr`) from CLDR 47. The locale-specific test passes for both the
bare tag and lookup of `["sr-Thai-RS", "de", "zh-CN"]`. The locale smoke
test also checks Serbian unit plurals, digital separators, and lists.

ListFormat is bundled with the desktop Intl-enabled Temporal profile.
The S31 component default and existing build cache show
`JAXCORE_JS_TEMPORAL=OFF`. The default-off host build excluded Temporal
and ListFormat.

## Rerun

Set `JAXCORE_TEST_LOCALE_DIR` to the Browse locale pack directory and run
from the engine checkout with a Temporal-enabled build.

```sh
runner=build/temporal/run-test262
"$runner" -t 1 -c test262-intl.conf -c test262-temporal.conf \
  -d test262/test/intl402/ListFormat
"$runner" -t 1 -c test262-intl.conf -c test262-temporal.conf \
  -d test262/test/intl402/DurationFormat
```
