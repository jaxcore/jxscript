# Full Intl survey with all optional features enabled

Desktop arm64 macOS, Release build, UTC, pinned Test262 revision
`a6f387de323eb9ae56448bdb71c5d315df631ce4`. The runner executed all
3,322 intl402 files once. **3,322 passed, 0 failed and zero were skipped.**
The locale files matched the Browse runtime archive. This run includes all
2,004 intl402/Temporal files, 248 DateTimeFormat files, 111 DurationFormat
files and 81 ListFormat files. All four directories passed in full.

## Final three supportedLocalesOf files

All three previously failing files passed on the all-enabled desktop build
and the Temporal-off host build. The two Array prototype tests exercise
duplicate locale requests after replacing Array methods and installing an
inherited setter at index zero. The locale parser now builds canonical tags
without those methods, and global RegExp matching defines its result entries
as own properties. All 53 RegExp.prototype[Symbol.match] files passed.

Chinese locale lookup now keeps the matched locale separate from the locale
data used for formatting. With the Browse locale pack, a request for `zh`
resolves as `zh` while using `zh-Hans` data.

The S31 flashable image grew from 854,048 to 854,816 bytes (+768), leaving
193,760 bytes free in its 1 MiB app partition. Both builds used the en-fr
profile with Temporal off and ListFormat and DurationFormat on. Their CMake
caches and generated SDK configurations matched byte for byte.

## Rerun from the engine checkout

```sh
cmake -S . -B build/intl-all -DCMAKE_BUILD_TYPE=Release \
  -DJAXCORE_JS_INTL_CANONICAL_LOCALES=ON \
  -DJAXCORE_JS_INTL_DURATION_FORMAT=ON \
  -DJAXCORE_JS_INTL_ISLAMIC_CIVIL=ON \
  -DJAXCORE_JS_INTL_LIST_FORMAT=ON \
  -DJAXCORE_JS_INTL_LOCALE=ON \
  -DJAXCORE_JS_INTL_LUNISOLAR=ON \
  -DJAXCORE_JS_INTL_PLURAL_RULES=ON \
  -DJAXCORE_JS_INTL_RELATIVE_TIME_FORMAT=ON \
  -DJAXCORE_JS_INTL_SEGMENTER=ON \
  -DJAXCORE_JS_TEMPORAL=ON \
  -DJAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS=ON \
  -DJAXCORE_JS_TEMPORAL_HEBREW=ON \
  -DJAXCORE_JS_TEMPORAL_NAMED_ZONES=ON
cmake --build build/intl-all --target run-test262 --parallel
unzip -oq ../jaxcore-browse/assets/jaxcore-sd-locales.zip -d build/intl-all/pack
TZ=UTC JAXCORE_TEST_LOCALE_DIR="$PWD/build/intl-all/pack/jaxcore/locales" \
  build/intl-all/run-test262 -t 1 -c test262-intl-full.conf
```
