# Standalone Chinese and Dangi DateTimeFormat

Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`. Matched
macOS Release builds used UTC, the same Browse locale pack and Temporal OFF.
Segmenter, RelativeTimeFormat, PluralRules, Locale and getCanonicalLocales were ON.

| Run | Passed | Failed | Skipped |
| --- | ---: | ---: | ---: |
| Six target files, standalone flag ON | 6 | 0 | 0 |
| All DateTimeFormat, standalone flag OFF | 173 | 75 | 0 |
| All DateTimeFormat, standalone flag ON | 180 | 68 | 0 |
| Full Temporal arithmetic-calendar profile, DateTimeFormat control | 248 | 0 | 0 |

Seven files changed from fail to pass. Zero files regressed. The six targets
under intl402/DateTimeFormat/prototype were:

- `format/related-year-zh.js`
- `formatToParts/related-year.js`
- `formatToParts/related-year-zh.js`
- `formatToParts/chinese-calendar-dates.js`
- `formatRangeToParts/chinese-calendar-dates.js`
- `formatRangeToParts/dangi-calendar-dates.js`

The seventh was `formatToParts/lunisolar-leap-months.js`. Its Hebrew cases
check that year and month parts exist and that the parts reconstruct the
formatted string. The new flag enables only Chinese and Dangi. Of the 68
remaining failures, 65 files use the Temporal API. The three other files
are `canonicalize-calendar.js`, `prototype/resolvedOptions/calendar.js`,
and `prototype/formatToParts/era.js`.

The standalone build reported `typeof Temporal === "undefined"` and listed
chinese, dangi, gregory and iso8601 in Intl.supportedValuesOf("calendar").
All 40 packed CLDR calendar/locale records matched the full formatter's data.

## S31 firmware

Control OS minimal preview, en-fr locale profile, ESP-IDF 6.1.1. Both builds
used the same build directory and feature settings as the desktop comparison.
The CMake caches differed only in JAXCORE_JS_INTL_LUNISOLAR. Generated SDK
configurations were byte-identical. The expected DateTimeFormat bytecode
was verified inside each binary.

| Bytes | OFF | ON | Increase |
| --- | ---: | ---: | ---: |
| Flashable application | 1,024,672 | 1,045,824 | 21,152 |
| ESP-IDF image before padding | 1,024,330 | 1,045,482 | 21,152 |

The ON image leaves 2,752 bytes in the existing 1 MiB application partition.
The OFF image is 32 bytes larger than the previous Segmenter-enabled baseline.
Tests ran on the desktop engine. The S31 measurement covers firmware flash.

## Rerun

From the engine checkout, with the pinned Test262 sources installed:

```sh
cmake -S . -B build/lunisolar -DCMAKE_BUILD_TYPE=Release \
  -DJAXCORE_JS_TEMPORAL=OFF -DJAXCORE_JS_INTL_CANONICAL_LOCALES=ON \
  -DJAXCORE_JS_INTL_LOCALE=ON -DJAXCORE_JS_INTL_PLURAL_RULES=ON \
  -DJAXCORE_JS_INTL_RELATIVE_TIME_FORMAT=ON -DJAXCORE_JS_INTL_SEGMENTER=ON \
  -DJAXCORE_JS_INTL_LUNISOLAR=ON
cmake --build build/lunisolar --target run-test262 --parallel
unzip -oq ../jaxcore-browse/assets/jaxcore-sd-locales.zip -d build/lunisolar/pack
TZ=UTC JAXCORE_TEST_LOCALE_DIR="$PWD/build/lunisolar/pack/jaxcore/locales" \
  build/lunisolar/run-test262 -t 1 -c test262-intl-full.conf -d test262/test/intl402/DateTimeFormat
```
