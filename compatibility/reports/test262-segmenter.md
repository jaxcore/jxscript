# Intl.Segmenter

The Segmenter flag defaults to OFF. Both desktop test builds and both S31
firmware builds enabled RelativeTimeFormat, PluralRules, Locale and
getCanonicalLocales, with Temporal OFF.

## Test262

Pinned revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`, macOS arm64,
same extracted Browse locale pack in both runs.

| Selection | Passed | Failed | Skipped |
| --- | ---: | ---: | ---: |
| Segmenter enabled, focused | 79 | 0 | 0 |
| Segmenter disabled, full Intl | 960 | 2,362 | 0 |
| Segmenter enabled, full Intl | 1,037 | 2,285 | 0 |

Comparing failing paths shows 77 gains, all under intl402/Segmenter, and
zero regressions. Two constructor tests expecting TypeError already passed
in the disabled build. The largest remaining failing directories are
Temporal (2,004), DurationFormat (111), ListFormat (80) and DateTimeFormat
(75). The first three are gated by Temporal in this configuration.

Unicode 15.0 default break tests independently verified 602 grapheme, 1,823
word and 502 sentence cases. These checks compare exact text and UTF-16
offsets through iteration and `containing()`. The implementation uses
portable default boundaries, with no dictionary-based word splitting or
locale-specific abbreviation tables.

## Control OS minimal S31

ESP-IDF 6.1.1, en-fr Intl profile. Both builds used the same build directory.
The generated SDK configurations were byte-identical. The only CMake cache
difference was JAXCORE_JS_INTL_SEGMENTER. The enabled image contained the
Segmenter binding bytecode. The disabled image omitted it.

| Artifact | OFF (bytes) | ON (bytes) | Increase (bytes) |
| --- | ---: | ---: | ---: |
| Flashable application binary | 982,864 | 1,024,640 | 41,776 |
| ESP-IDF image before padding | 982,512 | 1,024,296 | 41,784 |

The enabled image leaves 23,936 bytes in the existing 1 MiB application
partition. The firmware was built and size-checked. Functional tests ran on
the desktop engine.

## Rerun

From the engine checkout with Test262 available, run the following. To
repeat the baseline, configure a second build directory with Segmenter OFF.

```sh
cmake -S . -B build/segmenter -DCMAKE_BUILD_TYPE=Release \
  -DJAXCORE_JS_TEMPORAL=OFF -DJAXCORE_JS_INTL_CANONICAL_LOCALES=ON \
  -DJAXCORE_JS_INTL_LOCALE=ON -DJAXCORE_JS_INTL_PLURAL_RULES=ON \
  -DJAXCORE_JS_INTL_RELATIVE_TIME_FORMAT=ON -DJAXCORE_JS_INTL_SEGMENTER=ON
cmake --build build/segmenter --target run-test262 qjs_exe --parallel
unzip -oq ../jaxcore-browse/assets/jaxcore-sd-locales.zip -d build/segmenter/pack
export JAXCORE_TEST_LOCALE_DIR="$PWD/build/segmenter/pack/jaxcore/locales"
build/segmenter/run-test262 -t 1 -c test262-intl-full.conf -d test262/test/intl402/Segmenter
build/segmenter/run-test262 -t 1 -c test262-intl-full.conf
build/segmenter/qjs -m tests/segmenter-breaks.js /path/to/libgrapheme-2.0.2/data
```
