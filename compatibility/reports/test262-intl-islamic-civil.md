# Standalone Islamic civil date formatting

Both matched builds used Temporal OFF, with canonical locales, Locale,
PluralRules, RelativeTimeFormat, Segmenter and Chinese/Dangi formatting
enabled. The only feature changed was JAXCORE_JS_INTL_ISLAMIC_CIVIL.

## DateTimeFormat

All 248 files at Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`
ran on macOS arm64 in UTC with the same Browse locale pack.

| Build | Passed | Failed | Skipped |
| --- | ---: | ---: | ---: |
| Islamic civil OFF | 180 | 68 | 0 |
| Islamic civil ON | 181 | 67 | 0 |
| Full Temporal arithmetic-calendar control | 248 | 0 | 0 |

The newly passing file was `canonicalize-calendar.js`. No previously
passing file failed. Of the 67 remaining failures, 65 use Temporal. The
remaining two are `prototype/resolvedOptions/calendar.js` and
`prototype/formatToParts/era.js`, which require several further calendars.

Independent checks compared the standalone formatter with the pre-change
Temporal binary. The calendar option and locale extension both resolved
the alias to islamic-civil. Numeric output matched for 21,262 consecutive
days spanning the BH/AH epoch. English and French formatted text, parts,
ranges and range parts also matched in 234 comparisons covering month
widths, date styles, month and year transitions, modern dates and dates
near the JavaScript Date limits. Running with the lunisolar flag OFF
produced the same Islamic civil results.

## Minimal S31 firmware

ESP-IDF 6.1.1, en-fr profile, same build directory and partition layout.
The generated SDK configurations were byte-identical, and only the new
flag differed in the CMake caches. Both images contained their expected
DateTimeFormat bytecode.

| Bytes | OFF | ON | Change |
| --- | ---: | ---: | ---: |
| Flashable application | 1,045,824 | 1,047,408 | +1,584 |
| ESP-IDF image before padding | 1,045,482 | 1,047,068 | +1,586 |
| Free in 1 MiB application partition | 2,752 | 1,168 | −1,584 |

The firmware was built and size-checked. Functional verification ran on desktop.

## Rerun

From the engine checkout with Test262 installed:

```sh
cmake -S . -B build/civil -DCMAKE_BUILD_TYPE=Release \
  -DJAXCORE_JS_TEMPORAL=OFF -DJAXCORE_JS_INTL_CANONICAL_LOCALES=ON \
  -DJAXCORE_JS_INTL_LOCALE=ON -DJAXCORE_JS_INTL_PLURAL_RULES=ON \
  -DJAXCORE_JS_INTL_RELATIVE_TIME_FORMAT=ON -DJAXCORE_JS_INTL_SEGMENTER=ON \
  -DJAXCORE_JS_INTL_LUNISOLAR=ON -DJAXCORE_JS_INTL_ISLAMIC_CIVIL=ON
cmake --build build/civil --target run-test262 qjs_exe --parallel
build/civil/qjs tests/intl-islamic-civil.js
unzip -oq ../jaxcore-browse/assets/jaxcore-sd-locales.zip -d build/civil/pack
TZ=UTC JAXCORE_TEST_LOCALE_DIR="$PWD/build/civil/pack/jaxcore/locales" \
  build/civil/run-test262 -t 1 -c test262-intl-full.conf -d test262/test/intl402/DateTimeFormat
```
