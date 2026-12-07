# Standalone Intl.DurationFormat

## Test262 and formatting comparison

Pinned Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`,
arm64 macOS Release, UTC, extracted Browse locale pack. Both matched desktop
builds kept ListFormat, Segmenter, RelativeTimeFormat, PluralRules, Locale,
getCanonicalLocales, Islamic civil and Chinese/Dangi formatting on, with
Temporal off.

| Test selection | Passed | Failed | Skipped |
| --- | ---: | ---: | ---: |
| DurationFormat OFF, focused | 0 | 111 | 0 |
| DurationFormat ON, focused | 107 | 4 | 0 |
| DurationFormat OFF, full Intl | 1,125 | 2,197 | 0 |
| DurationFormat ON, full Intl | 1,232 | 2,090 | 0 |
| Full Temporal control, focused | 111 | 0 | 0 |

The two full-suite failure lists differ by exactly 107 paths, all in
intl402/DurationFormat. Each of the four remaining focused failures reads
the disabled Temporal namespace. Both `prototype/format` and
`prototype/formatToParts` contain a `temporal-duration-object-arg.js`
test and a `taint-temporal-duration-prototype.js` test. The ISO duration
string cases passed with Temporal off.

Against the pre-change Temporal build, 720 comparisons covered 20 locale
profiles, four styles and nine inputs per combination, including negative
durations, large integers and fractional seconds. The resolved options,
formatted text and ordered parts matched byte for byte.

## Rerun on desktop

From the engine checkout, with Test262 present:

```sh
cmake -S . -B build/duration -DCMAKE_BUILD_TYPE=Release \
  -DJAXCORE_JS_TEMPORAL=OFF -DJAXCORE_JS_INTL_LIST_FORMAT=ON \
  -DJAXCORE_JS_INTL_CANONICAL_LOCALES=ON -DJAXCORE_JS_INTL_LOCALE=ON \
  -DJAXCORE_JS_INTL_PLURAL_RULES=ON -DJAXCORE_JS_INTL_RELATIVE_TIME_FORMAT=ON \
  -DJAXCORE_JS_INTL_SEGMENTER=ON -DJAXCORE_JS_INTL_LUNISOLAR=ON \
  -DJAXCORE_JS_INTL_ISLAMIC_CIVIL=ON -DJAXCORE_JS_INTL_DURATION_FORMAT=ON
cmake --build build/duration --target run-test262 --parallel
unzip -oq ../jaxcore-browse/assets/jaxcore-sd-locales.zip -d build/duration/pack
export TZ=UTC JAXCORE_TEST_LOCALE_DIR="$PWD/build/duration/pack/jaxcore/locales"
build/duration/run-test262 -t 1 -c test262-intl-full.conf -d test262/test/intl402/DurationFormat
build/duration/run-test262 -t 1 -c test262-intl-full.conf
```

## S31 application flash

Control OS minimal preview, ESP-IDF 6.1.1, en-fr Intl profile, 1,048,576-byte
factory partition. Both comparisons enabled ListFormat and disabled Temporal.
In the minimal pair, the other optional Intl and JavaScript features were off.
The cumulative pair used the previous ListFormat measurement's flags, including
both standalone calendar features, Segmenter, RelativeTimeFormat, PluralRules,
Locale, getCanonicalLocales and the older optional JavaScript features.

| S31 application bytes | DurationFormat OFF | DurationFormat ON | Increase | Partition fit with DurationFormat |
| --- | ---: | ---: | ---: | --- |
| Minimal | 845,040 | 853,168 | 8,128 | 195,408 bytes free |
| Cumulative | 1,055,872 | 1,063,968 | 8,096 | 15,392 bytes over |

ESP-IDF emitted both cumulative binaries and rejected them at its fit check.
The cumulative baseline was already 7,296 bytes over. The minimal pair passed
the fit check. Within each pair the SDK configurations were identical and
the only CMake cache difference was JAXCORE_JS_INTL_DURATION_FORMAT.
The final ListFormat and DurationFormat bytecode was checked in each image.
These are application binary sizes. No firmware was flashed.

The minimal profile disables explicit resource management, so it needs the
v28 bytecode supported by that engine. Both standalone formatter profiles now
use v28 bytecode. A desktop host with the minimal flags passed the same 107
focused tests. In its full Intl run, passes went from 716 to 823 of 3,322,
with the same 107 gained files and zero regressions.
