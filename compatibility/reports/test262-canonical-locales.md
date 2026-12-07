# Optional Intl.getCanonicalLocales

On arm64 macOS, Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`
ran with desktop Temporal, the Egyptian Arabic Browse locale pack, and
`JAXCORE_JS_INTL_CANONICAL_LOCALES=ON`.

| Selection | Passed files | Failed files | Skipped |
| --- | ---: | ---: | ---: |
| Intl.getCanonicalLocales | 37 | 1 | 0 |
| All intl402 | 2,944 | 378 | 0 |

The remaining focused file, `Locale-object.js`, requires `new Intl.Locale()`.
The full suite gained the same 37 files with no new failing paths. The
remaining failures comprise 152 Locale, 80 RelativeTimeFormat, 77 Segmenter,
50 PluralRules, 1 getCanonicalLocales, 4 supportedValuesOf, and 14 other
locale-method and shared negotiation tests. A separate desktop build using
the default flag verified the property is absent.

Run from the engine root with the updated Browse locale directory in
`JAXCORE_TEST_LOCALE_DIR`:

```sh
cmake -S . -B build/canonical -DCMAKE_BUILD_TYPE=Release \
  -DJAXCORE_JS_TEMPORAL=ON -DJAXCORE_JS_INTL_CANONICAL_LOCALES=ON
cmake --build build/canonical --target run-test262 --parallel
build/canonical/run-test262 -t 1 -c test262-intl-full.conf \
  -d test262/test/intl402/Intl/getCanonicalLocales
build/canonical/run-test262 -t 1 -c test262-intl-full.conf
```

## S31 minimal firmware

The paired ESP-IDF 6.1.1 builds used the S31 minimal Control OS manifest,
the en-fr Intl profile, and Temporal OFF. Both used the same build directory
and engine checkout. The generated SDK configurations matched byte for byte.
The only CMake cache difference was the canonical locales flag.

| Size in bytes | Flag OFF | Flag ON | Increase |
| --- | ---: | ---: | ---: |
| Application .bin | 855,024 | 892,336 | 37,312 |
| ESP-IDF image before padding | 854,684 | 891,990 | 37,306 |

The compiled canonicalizer and alias data account for 37,213 bytes of
embedded bytecode. This comparison measures flash image size. Runtime heap
usage and on-device execution were not measured.
