# Intl.RelativeTimeFormat

Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`, macOS arm64.
Both runs used the same Browse locale pack, with PluralRules, Locale and
getCanonicalLocales enabled and Temporal disabled.

| Run | Passed | Failed | Skipped |
| --- | ---: | ---: | ---: |
| RelativeTimeFormat enabled, focused | 80 | 0 | 0 |
| RelativeTimeFormat disabled, full Intl | 879 | 2,443 | 0 |
| RelativeTimeFormat enabled, full Intl | 960 | 2,362 | 0 |

All 80 focused files and the numberingSystems-accepted-by-RelativeTimeFormat
file changed from fail to pass. Every previously passing file continued to pass.
With public PluralRules disabled, the 80 focused files passed again. Separate
checks exercised all 20 packaged relative-time locale profiles and verified
that the public PluralRules constructor follows its own flag.

The largest remaining failing directories in this configuration are Temporal
(2,004), DurationFormat (111), ListFormat (80), Segmenter (77), and
DateTimeFormat (75). The first three features are disabled in this build.
Fifteen other files fail across the remainder of intl402.

## S31 application flash

Control OS minimal preview, ESP-IDF 6.1.1, en-fr profile. Both images were
built in the same build directory. Only JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT
changed in the CMake cache. The generated SDK configurations matched byte for
byte, and each image contained the expected formatter bytecode.

| Artifact | OFF (bytes) | ON (bytes) | Increase (bytes) |
| --- | ---: | ---: | ---: |
| Flashable application binary | 972,880 | 982,864 | 9,984 |
| ESP-IDF image before padding | 972,528 | 982,514 | 9,986 |

External locale files reside on SD storage and are excluded from the firmware
measurement. These figures measure build size. Runtime RAM was not measured.

## Rerun

From the engine checkout with the pinned Test262 checkout available, run the
following for an enabled build. Set the flag to OFF in a second build directory
to reproduce the full-suite baseline.

```sh
cmake -S . -B build/relative -DCMAKE_BUILD_TYPE=Release \
  -DJAXCORE_JS_TEMPORAL=OFF -DJAXCORE_JS_INTL_CANONICAL_LOCALES=ON \
  -DJAXCORE_JS_INTL_LOCALE=ON -DJAXCORE_JS_INTL_PLURAL_RULES=ON \
  -DJAXCORE_JS_INTL_RELATIVE_TIME_FORMAT=ON
cmake --build build/relative --target run-test262 --parallel
unzip -oq ../jaxcore-browse/assets/jaxcore-sd-locales.zip -d build/relative/pack
export JAXCORE_TEST_LOCALE_DIR="$PWD/build/relative/pack/jaxcore/locales"
build/relative/run-test262 -t 1 -c test262-intl-full.conf -d test262/test/intl402/RelativeTimeFormat
build/relative/run-test262 -t 1 -c test262-intl-full.conf
```
