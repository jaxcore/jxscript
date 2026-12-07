# Experimental Temporal.Instant

`JAXCORE_JS_TEMPORAL` defaults to OFF in standalone engine CMake and ESP-IDF builds. Turn it ON to expose the experimental Temporal profile. Browse and jxnode select desktop defaults when built against this engine branch, as described in milestone 6. Milestone 1 covers the constructor, epoch factories and getters, ISO timestamp parsing, comparison, equality, UTC and fixed-offset formatting, and JSON serialization. The engine stores seconds and a nonnegative nanosecond remainder and uses BigInt at the JavaScript boundary.

Milestone 1 covers precise timestamps. Milestone 2 adds Duration and instant arithmetic below. The portable runner skips the full Temporal feature tag in both builds.

## Test262 on arm64 macOS

Pinned suite revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`.

| Run | Files passed | Files failed | Executions passed | Executions failed |
| --- | ---: | ---: | ---: | ---: |
| [Instant directory, ON](../compatibility/reports/test262-temporal-instant.txt) | 208 | 257 | 416 | 514 |
| [Portable, ON](../compatibility/reports/test262-temporal-portable-on.txt) | | | 82,146 | 0 |
| [Portable, OFF](../compatibility/reports/test262-temporal-portable-off.txt) | | | 82,146 | 0 |

Both portable runs skipped 5,165 files and excluded 4,943. All 465 focused files ran both variants. The focused report lists each file and the first diagnostic for each failure. Missing arithmetic methods account for 230 failed files. ZonedDateTime and related conversions account for 20. Locale formatting accounts for two. The five remaining files are under `toString`, covering full date-time strings used as time zone options and cases that also depend on unimplemented Temporal types.

```sh
cmake -S . -B build/temporal -DCMAKE_BUILD_TYPE=Release -DJAXCORE_JS_TEMPORAL=ON
cmake --build build/temporal --target run-test262 --parallel
build/temporal/run-test262 -t 1 -c test262.conf -c test262-temporal.conf -a \
  -d test262/test/built-ins/Temporal
build/temporal/run-test262 -m -c test262.conf -a
```

The focused command runs the full Core Temporal directory. The milestone counts above describe the original Instant-only run. A separate smoke test confirmed exact round trips at both supported limits, at one nanosecond on either side of the epoch, and for a numeric offset that crosses midnight.

## Control OS minimal on ESP32-S31

| Measure | OFF | ON | Change |
| --- | ---: | ---: | ---: |
| Firmware application `.bin` | 855,056 B | 861,536 B | +6,480 B |
| Linked image before padding | 854,710 B | 861,194 B | +6,484 B |
| Static DIRAM | 61,702 B | 61,702 B | 0 B |

Both builds used the same source, ESP-IDF 6.1.1 toolchain, build directory and byte-identical SDK configuration. Atomics, waitAsync, the Uint8Array codecs, and explicit resource management were enabled in both. S31 verification covered cross-compilation and size.

From the workspace containing the engine and Control OS checkouts:

```sh
build_dir=$(mktemp -d)
component="$PWD/jaxcore-js-optional-atomics/esp-idf/espressif__quickjs-ng"
for mode in OFF ON; do
  bash jaxcore-control-os/scripts/build-minimal-s31.sh --preview -B "$build_dir" \
    -D IDF_TARGET=esp32s31 -D "JAXCORE_QUICKJS_COMPONENT=$component" \
    -D JAXCORE_JS_ATOMICS=ON -D JAXCORE_JS_ATOMICS_WAIT_ASYNC=ON \
    -D JAXCORE_JS_UINT8ARRAY_BASE64=ON -D JAXCORE_JS_EXPLICIT_RESOURCE_MANAGEMENT=ON \
    -D "JAXCORE_JS_TEMPORAL=$mode" build size || exit 1
  cp "$build_dir/jaxcore_control_os_minimal.bin" "$build_dir/temporal-$mode.bin"
  wc -c "$build_dir/temporal-$mode.bin"
done
```

## Milestone 2. Duration and fixed-unit arithmetic

The same default-off flag now enables `Temporal.Duration` construction from fields, objects, and ISO strings, plus sign, field access, `with`, `abs`, `negated`, serialization and arithmetic for fixed-length units. `Instant.add`, `subtract`, `since`, `until` and `round` operate on hours through nanoseconds. Duration operations can also use fixed 24-hour days where the API permits them. `relativeTo` calendar and zone handling, locale formatting, and the remaining Temporal types are deferred.

| Focused Test262 directory | Files passed | Files failed | Executions passed | Executions failed |
| --- | ---: | ---: | ---: | ---: |
| [Instant](../compatibility/reports/test262-temporal-m2-instant.txt) | 437 | 28 | 874 | 56 |
| [Duration](../compatibility/reports/test262-temporal-m2-duration.txt) | 394 | 139 | 788 | 278 |

This is a gain of 229 passing Instant files over milestone 1. All focused `Instant.add`, `subtract`, and `round` tests pass. The two remaining `since` and `until` tests require `ZonedDateTime`. Duration failures cluster in calendar-relative rounding, totals, and comparison. The reports include one diagnostic for every failing file.

Both portable profiles passed 82,146 executions, with 5,165 skipped files and 4,943 exclusions. The portable profile still skips the full Temporal feature tag. [ON](../compatibility/reports/test262-temporal-m2-portable-on.txt) · [OFF](../compatibility/reports/test262-temporal-m2-portable-off.txt)

Use the commands above with `-d test262/test/built-ins/Temporal/Duration` to reproduce the second focused run. The same S31 build commands measure the new profile. The SDK settings and compiler commands matched the milestone 1 build, with the Temporal flag as the only difference within each matched OFF/ON pair.

| S31 measurement | Temporal OFF | Milestone 1 ON | Milestone 2 ON | Milestone 2 increment |
| --- | ---: | ---: | ---: | ---: |
| Application `.bin` | 855,056 B | 861,536 B | 871,392 B | +9,856 B |
| Linked image before padding | 854,710 B | 861,194 B | 871,054 B | +9,860 B |
| Static DIRAM | 61,702 B | 61,702 B | 61,702 B | 0 B |

The milestone 2 application image is 16,336 bytes larger than the Temporal-off image. These are cross-compiled measurements. Runtime heap and on-device execution have yet to be measured.

## Milestone 3. ISO Plain types and calendar-relative durations

The same default-off flag now exposes `PlainDate`, `PlainTime`, `PlainDateTime`, `PlainYearMonth`, and `PlainMonthDay`. The implementation shares ISO calendar calculations across field access, parsing, formatting, conversions, comparison, and date and time arithmetic. `Duration.compare`, `total`, and `round` accept an ISO `relativeTo` date. Zoned relative references and non-ISO calendars depend on later milestones. [Temporal specification](https://tc39.es/proposal-temporal/)

| Focused Test262 directory | Files passed | Files failed | Files skipped |
| --- | ---: | ---: | ---: |
| [PlainDate](../compatibility/reports/test262-temporal-m3-plaindate.txt) | 556 | 86 | 4 |
| [PlainTime](../compatibility/reports/test262-temporal-m3-plaintime.txt) | 474 | 19 | 0 |
| [PlainDateTime](../compatibility/reports/test262-temporal-m3-plaindatetime.txt) | 693 | 71 | 3 |
| [PlainYearMonth](../compatibility/reports/test262-temporal-m3-plainyearmonth.txt) | 473 | 32 | 0 |
| [PlainMonthDay](../compatibility/reports/test262-temporal-m3-plainmonthday.txt) | 186 | 13 | 0 |
| **Plain subtotal** | **2,382** | **221** | **7** |
| [Instant](../compatibility/reports/test262-temporal-m3-instant.txt) | 437 | 28 | 0 |
| [Duration](../compatibility/reports/test262-temporal-m3-duration.txt) | 455 | 78 | 0 |

The Plain subtotal covers 2,610 source files. Each of the 2,603 executed files ran strict and non-strict variants. The seven skips also carry the disabled `Intl.Era-monthcode` tag. The reports retain the real failures, including both missing zone or locale support and ISO edge cases in parsing, option validation and difference rounding. Duration gained 61 passing files over milestone 2. Smoke tests covered a leap-year month end, midnight carry and wrap, ISO year-month and month-day conversions, calendar-relative totals, comparison and rounding, and borrowed-method brand checks.

Both portable runs passed 82,146 executions, with 5,165 skipped and 4,943 excluded files. The portable configuration still skips the full Temporal tag. Use the focused commands above with `-d test262/test/built-ins/Temporal/<type>` for each row. [Portable ON report](../compatibility/reports/test262-temporal-m3-portable-on.txt) · [Portable OFF report](../compatibility/reports/test262-temporal-m3-portable-off.txt)

| S31 measurement | Temporal OFF | Milestone 2 ON | Milestone 3 ON | Milestone 3 increment |
| --- | ---: | ---: | ---: | ---: |
| Application `.bin` | 855,056 B | 871,392 B | 886,624 B | +15,232 B |
| Linked image before padding | 854,710 B | 871,054 B | 886,280 B | +15,226 B |
| Static DIRAM | 61,702 B | 61,702 B | 61,702 B | 0 B |

Milestone 3 costs 31,568 bytes in total with Temporal enabled. The build commands above reproduce the matched comparison. All 555 compile commands and the SDK configuration were checked against both the OFF build and the milestone 2 ON build. Test262 ran on macOS. S31 verification covered cross-compilation and linked size.

## Milestone 4. UTC and fixed-offset ZonedDateTime and Now

`JAXCORE_JS_TEMPORAL` remains OFF by default. The enabled profile adds ISO `ZonedDateTime` construction, field access, conversions, arithmetic, rounding and serialization with UTC or numeric offsets. `Instant.toZonedDateTimeISO()`, the Plain date conversions and fixed-offset `relativeTo` connect the types. A fixed-offset zone has no transitions. Named zones and locale formatting remain deferred. The profile uses UTC as the default zone for `Temporal.Now`. Its values come from the engine's host wall clock. [Temporal specification](https://tc39.es/proposal-temporal/)

| Focused Test262 directory | Files passed | Files failed | Files skipped |
| --- | ---: | ---: | ---: |
| [ZonedDateTime](../compatibility/reports/test262-temporal-m4-zoneddatetime.txt) | 860 | 35 | 3 |
| [Now](../compatibility/reports/test262-temporal-m4-now.txt) | 66 | 0 | 0 |
| [Instant](../compatibility/reports/test262-temporal-m4-instant.txt) | 463 | 2 | 0 |
| [Duration](../compatibility/reports/test262-temporal-m4-duration.txt) | 516 | 17 | 0 |
| Plain types | 2,539 | 64 | 7 |

The seven Plain skips and three ZonedDateTime skips also require the disabled `Intl.Era-monthcode` tag. Remaining failures include named zones and daylight-saving transitions, locale formatting, property and option evaluation order, and calendar rounding edge cases. Per-file reports for the Plain types are available for [PlainDate](../compatibility/reports/test262-temporal-m4-plaindate.txt), [PlainTime](../compatibility/reports/test262-temporal-m4-plaintime.txt), [PlainDateTime](../compatibility/reports/test262-temporal-m4-plaindatetime.txt), [PlainYearMonth](../compatibility/reports/test262-temporal-m4-plainyearmonth.txt), and [PlainMonthDay](../compatibility/reports/test262-temporal-m4-plainmonthday.txt).

A macOS smoke test froze the host clock at `2024-03-01T00:00:00.123456Z`. It checked the exact epoch nanoseconds, the leap-day crossing at `-01:30`, each `Now` return type, month-end arithmetic, and instant preservation when changing offsets. Overriding JavaScript `Date.now` did not affect the results.

Both portable profiles passed 82,146 executions with 5,165 skipped and 4,943 excluded files. That profile still skips the full Temporal tag. To reproduce the focused runs, use the commands above with `-d test262/test/built-ins/Temporal/<type>`. [Portable ON report](../compatibility/reports/test262-temporal-m4-portable-on.txt) · [Portable OFF report](../compatibility/reports/test262-temporal-m4-portable-off.txt)

| S31 measurement | Temporal OFF | Milestone 3 ON | Milestone 4 ON | Milestone 4 increment |
| --- | ---: | ---: | ---: | ---: |
| Application `.bin` | 855,056 B | 886,624 B | 895,392 B | +8,768 B |
| Linked image before padding | 854,710 B | 886,280 B | 895,050 B | +8,770 B |
| Static DIRAM | 61,702 B | 61,702 B | 61,702 B | 0 B |

Temporal now adds 40,336 bytes to the application image in this profile. The build commands above reproduce the pair. The SDK configurations and all 555 compiler commands match across the three builds after accounting for the Temporal flag. S31 verification covered cross-compilation and image size, and execution tests ran on macOS.

## Milestone 5. Named time zones on macOS

`JAXCORE_JS_TEMPORAL` remains OFF by default. When Temporal is enabled in a native macOS CMake build, `JAXCORE_JS_TEMPORAL_NAMED_ZONES` defaults to ON. Set the second option to OFF for the UTC and fixed-offset profile. The provider uses the existing macOS catalog and CoreFoundation time-zone rules. Lookup is case-insensitive, display preserves the catalog spelling of recognized aliases, and equality compares their primary identifiers. `Temporal.Now` uses the host default zone when available. The test machine reported time-zone data version 2026f. S31 retains UTC and fixed offsets. The build ships zero bytes of named-zone data. [Temporal time-zone specification](https://tc39.es/proposal-temporal/#sec-time-zones)

Named zones support DST gap and overlap disambiguation, forward and backward offset transitions, variable-length civil days, and calendar addition across offset changes. `Duration.compare`, `total`, and `round` use zoned relative references. The focused runs still expose gaps in evaluation order, locale formatting, and calendar difference and rounding edge cases. Month and year differences with smaller time-unit remainders still have cases that use the local ISO calculation.

| Focused Test262 directory | Files passed | Files failed | Files skipped |
| --- | ---: | ---: | ---: |
| [ZonedDateTime](../compatibility/reports/test262-temporal-m5-zoneddatetime.txt) | 866 | 29 | 3 |
| [Now](../compatibility/reports/test262-temporal-m5-now.txt) | 66 | 0 | 0 |
| [Duration](../compatibility/reports/test262-temporal-m5-duration.txt) | 519 | 14 | 0 |
| [Instant](../compatibility/reports/test262-temporal-m5-instant.txt) | 463 | 2 | 0 |
| Five Plain types | 2,539 | 64 | 7 |

The ten skips also require `Intl.Era-monthcode`. Both portable profiles passed 82,146 executions with 5,165 skipped and 4,943 excluded. The full Temporal tag remains gated in the portable profile. [Portable ON report](../compatibility/reports/test262-temporal-m5-portable-on.txt) · [Portable OFF report](../compatibility/reports/test262-temporal-m5-portable-off.txt)

Run `build/temporal/qjs tests/temporal-named-zones.js` after building the `qjs_exe` target with Temporal enabled on macOS. The test covers New York's spring gap and autumn overlap, day versus hour arithmetic, zoned relative duration totals, historical Paris offsets, Samoa's date-line jump, alias identity, and future rules. The focused Test262 reproduction commands above still apply.

| Measurement | Without provider | With provider | Difference |
| --- | ---: | ---: | ---: |
| Release arm64 macOS `qjs` executable | 1,533,232 B | 1,550,768 B | +17,536 B |
| Zone data bundled by Jaxcore | 0 B | 0 B | 0 B |

| S31 measurement | Temporal OFF | Milestone 4 ON | Milestone 5 ON | Milestone 5 increment |
| --- | ---: | ---: | ---: | ---: |
| Application `.bin` | 855,056 B | 895,392 B | 898,592 B | +3,200 B |
| Linked image before padding | 854,710 B | 895,050 B | 898,250 B | +3,200 B |
| Static DIRAM | 61,702 B | 61,702 B | 61,702 B | 0 B |

The S31 increase comes from shared Temporal logic. The macOS provider was excluded from compilation. The matched ESP-IDF builds used identical SDK settings and 555 matching compiler commands after accounting for the Temporal flag. S31 validation measured cross-compiled images. Runtime memory and on-device execution remain unmeasured.

## Milestone 6. Calendars and Intl

The first batch adds `gregory`, `buddhist`, and `roc` alongside `iso8601`. It connects Temporal to `Intl.DateTimeFormat` formatting, parts, and ranges, and adds calendar-aware `toLocaleString` for Instant, the Plain types, and ZonedDateTime. ZonedDateTime formats in its own zone through `toLocaleString`. `Intl.supportedValuesOf("calendar")` reflects the compiled calendar set.

The second batch adds `islamic-civil`, `islamic-tbla`, `coptic`, `ethiopic`, and `ethioaa`. It includes calendar field projection, month and year arithmetic, and compact English and French month labels. Set `JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS=OFF` to omit that batch. This option defaults to ON when the master feature is enabled. The Hebrew follow-up is below. Chinese, Dangi, Japanese, Persian, Indian, and observational Islamic calendars are outstanding. Duration locale formatting currently falls back to ISO duration text. `Intl.DurationFormat` is outstanding.

### Desktop builds

Browse's JXWebView renderer and jxnode enable Temporal by default when built against a checkout containing the feature. Use `-DQUICKJS_SOURCE=/absolute/path/to/jaxcore-js-optional-atomics` when configuring `jaxcore-browse/macos`, or `-DQJSNAPI_QUICKJS_DIR=/absolute/path/to/jaxcore-js-optional-atomics` when configuring jxnode. `-DJAXCORE_JS_TEMPORAL=OFF` overrides either desktop default. Browse's WKWebView uses the system WebKit engine. Control OS on S31 keeps Temporal OFF by default.

### Test262 and Intl results

Both enabled batches passed 4,471 focused Temporal files, with 91 failures and 10 skips. The ten skipped files also require `Intl.Era-monthcode`. The matching portable runs with Temporal OFF and with each enabled batch passed 82,146 executions with zero failures, 5,165 skips and 4,943 exclusions. The full portable profile still gates Temporal.

| Focused Test262 directory | Files passed | Files failed | Files skipped |
| --- | ---: | ---: | ---: |
| Instant | 465 | 0 | 0 |
| Duration | 521 | 12 | 0 |
| PlainDate | 633 | 9 | 4 |
| PlainTime | 487 | 6 | 0 |
| PlainDateTime | 754 | 10 | 3 |
| PlainYearMonth | 487 | 18 | 0 |
| PlainMonthDay | 190 | 9 | 0 |
| ZonedDateTime | 868 | 27 | 3 |
| Now | 66 | 0 | 0 |

| Intl survey with Temporal cases selected | Passed | Failed |
| --- | ---: | ---: |
| Milestone 5 | 597 | 66 |
| Era calendars and Intl | 648 | 15 |
| Arithmetic calendars | 649 | 14 |

The standard Intl survey selection on milestone 5 passed 588 of 598 cases and skipped the 65 Temporal cases. The comparable 663-case selection above enables that tag on all three builds. Remaining failures include Chinese and Dangi calendar parts, era formatting, and Arabic-Indic numerals. The same Test262 revision and Browse locale packs were used across the survey. [Test262 diagnostics and measurements](../compatibility/reports/test262-temporal-m6.txt)

The separate Test262 `intl402/Temporal` directory exercises non-ISO calendars directly. It passed 562 of 2,001 executions after the first batch and 819 of 2,001 after the second, with three additional skips in each run. Unsupported calendars and gaps in the implemented calendars both contribute to the remaining failures.

Use the focused Test262 command above to run all nine directories and the Temporal namespace tests. Run the Intl selection with `TZ=UTC JAXCORE_TEST_LOCALE_DIR=/path/to/browse/locales build/temporal/run-test262 -t 1 -c test262-intl.conf -c test262-temporal.conf`. Append `-d test262/test/intl402/Temporal` for the separate calendar run. Run `build/temporal/qjs tests/temporal-calendars.js` against each batch to check calendar projection, month arithmetic, era rollover, and formatter dispatch.

### Control OS minimal on ESP32-S31

| Measurement | Temporal OFF | Era calendars and Intl | Arithmetic calendars |
| --- | ---: | ---: | ---: |
| Application `.bin` | 855,088 B | 905,344 B | 909,200 B |
| Linked image before padding | 854,738 B | 904,998 B | 908,858 B |
| Static DIRAM | 61,702 B | 61,702 B | 61,702 B |

The first batch adds 6,752 B to the milestone 5 application image of 898,592 B. The second adds another 3,856 B. The fully enabled image is 54,112 B larger than the matched OFF build. The current OFF image is 32 B larger than the historical milestone 5 OFF image. All three milestone 6 builds used byte-identical SDK settings and 555 compiler commands that match after accounting for the two flags. Reproduce with the S31 commands above, using an ON build with `-D JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS=OFF` for the first batch and ON for the second. S31 verification covered cross-compilation and image size.

## Hebrew calendar and Intl follow-up

`JAXCORE_JS_TEMPORAL_HEBREW` defaults to ON when Temporal is enabled. It is independent of the earlier arithmetic calendar switch. Temporal remains OFF by default in standalone builds and on S31. The Hebrew calendar supports ISO conversion, the 12- and 13-month year cycle, Adar I (`M05L`) and Adar II (`M06`), calendar-relative arithmetic, and native `PlainMonthDay` reference dates. `Intl.DateTimeFormat` can select `hebrew` and formats it with the existing English and French locale profiles. The `he-IL` locale bundle is a separate batch.

The focused run passed all 129 files whose names contain `hebrew` in `intl402/Temporal`. The same selection passed five files before this change. Coverage of the full non-ISO calendar directory rose from 819 to 952 of 2,001 executions, with three additional skips. The nine focused Temporal directories rose from 4,471 to 4,485 passing files, with 77 failures and ten skips. Both full portable runs passed 82,146 executions, with zero failures, 5,165 skips and 4,943 exclusions. The 663-case Intl survey with Temporal selected still passes 649 cases. [Full counts and S31 measurements](../compatibility/reports/test262-temporal-hebrew.txt)

Run `build/temporal/qjs tests/temporal-hebrew.js` to check calendar arithmetic, conversions, Date and Temporal formatting, and range parts. The manual cross-check in this batch matched ICU 78 for 4,002 Hebrew calendar dates and English month labels. The existing `intl402/Temporal` Test262 command uses the same feature overrides and locale pack directory as milestone 6.

| S31 measurement | Temporal OFF | Temporal ON, Hebrew OFF | Temporal ON, Hebrew ON |
| --- | ---: | ---: | ---: |
| Application `.bin` | 855,088 B | 909,600 B | 914,048 B |
| Linked image before padding | 854,738 B | 909,262 B | 913,702 B |
| Static DIRAM | 61,702 B | 61,702 B | 61,702 B |

With only the Hebrew switch changed, the firmware application increases by 4,448 B and its linked image increases by 4,440 B. The complete change since the preceding 909,200 B milestone 6 image is 4,848 B, including 400 B of shared changes present with Hebrew disabled. The Temporal OFF image matches the preceding 855,088 B measurement. SDK settings and 555 compiler commands match after accounting for the feature defines. Use `-D JAXCORE_JS_TEMPORAL_HEBREW=OFF` and `ON` with the S31 commands above to reproduce the Hebrew comparison. S31 verification covered cross-compilation and image size.

## Core Temporal property-bag conformance

The desktop Test262 profile enables both `Temporal` and `Intl.Era-monthcode`.
The ten Gregorian round-trip and day-constraining files previously gated by
`Intl.Era-monthcode` pass in both strict and non-strict mode.

The shared field reader now separates field coercion from calendar validation.
ZonedDateTime conversion and Duration relative references read the zoned fields
in lexical order. The `with()` methods reject incompatible Temporal instances
before reading their properties.

On macOS arm64 with named time zones enabled, the complete
`test/built-ins/Temporal` directory passes 4,543 of 4,577 files in both strict
and non-strict mode, with 34 failures and zero skips. The remaining failures
cover string parsing (11 files) and calendar-relative bounds, rounding, and
precision (23 files). The desktop profile does not change the portable Test262
selection or the S31 build defaults. [Full failure list](../compatibility/reports/test262-temporal-core-validation.txt)

## Core Temporal string parsing

A time without a `T` designator is rejected if its time and numeric offset
also form a valid ISO month-day or year-month. Bracketed annotations do not
resolve this ambiguity. ISO `PlainMonthDay` validates the input month and day,
then uses the reference year 1972, so valid ISO strings can use extended years
beyond the representable date range. Non-ISO month-days still validate the
input date against the representable range.

The desktop profile now passes 4,554 of 4,577 Core Temporal files in both
strict and non-strict mode, with 23 failures and zero skips. The parsing batch
cleared all 11 targeted files. The remaining failures cover calendar-relative
range limits, rounding, and precision. [Full failure list](../compatibility/reports/test262-temporal-core-parsing.txt)

## Core Temporal range limits, rounding, and precision

Duration comparisons now distinguish fixed-length units from calendar units and
check the range after balancing. Duration totals preserve the exact calendar
fraction until the final Number conversion. PlainYearMonth arithmetic validates
the first day of the calendar month and the boundaries used for rounding.
Date-time differences rebalance rounded results across calendar units and
check the adjacent zoned boundary where rounding requires it.

The desktop profile passes all 4,577 Core Temporal files in both strict and
non-strict mode, with zero failures and zero skips. The portable suite passed
82,146 executions with Temporal enabled and with the default-off build. S31
still defaults to Temporal OFF. The separate `intl402/Temporal` directory
still has outstanding failures.
[Batch 3 Test262 report](../compatibility/reports/test262-temporal-core-range-rounding.txt)

## Intl era fields for supported calendars

Temporal projects and resolves Buddhist `be`, Coptic `am`, Ethiopic
Amete Alem `aa`, and Islamic civil and tabular `ah` and `bh`. The shared
era-field validation also applies when `PlainMonthDay.toPlainDate()` receives
an era and era year. Temporal locale formatting now uses the default date and
time fields for Instant when an era is requested on its own.

The Intl Temporal suite passes 1,197 files, with 805 failures and two
`Intl.DurationFormat` skips. The Intl profile enables `exponentiation`, and the
previously skipped offset test passes. All 4,577 Core Temporal files pass, with
zero skips. S31 still defaults to Temporal OFF.
[Report and rerun commands](../compatibility/reports/test262-temporal-intl-eras.txt)

## Non-ISO calendar differences

Forward month and year differences now compare the original day against the
target month before applying calendar overflow. The constrained date still
anchors the remainder. Rounding and totals recognize an exact landing at the
constrained boundary.

The Intl Temporal suite passes 1,263 files, with 739 failures and two skips.
All 66 targeted month-end and leap-year files pass. Six `ZonedDateTime`
difference files still cover DST gaps, overlaps, and rounding. All 4,577 Core
Temporal files pass, with zero skips. S31 still defaults to Temporal OFF.
[Report and rerun commands](../compatibility/reports/test262-temporal-intl-calendar-differences.txt)

## Temporal locale formatting

ISO PlainDate and PlainDateTime use the resolved locale's calendar and
formatting defaults. PlainYearMonth and PlainMonthDay require a matching
formatter calendar, and Temporal date-only and time-only methods reject
incompatible style options. The formatter retains the requested hour cycle
when it adds default fields. On macOS, the Temporal profile gets localized
regional time-zone names from CoreFoundation for the date being formatted.

All 25 targeted `toLocaleString()` failures pass. Intl Temporal passes 1,288
files, with 714 failures and two `Intl.DurationFormat` skips. All 4,577 Core
Temporal files pass in both modes. S31 still defaults to Temporal OFF.
[Report and rerun commands](../compatibility/reports/test262-temporal-intl-localization.txt)

## Zoned differences across time-zone transitions

Zoned differences match the starting wall time in the destination zone to
find a calendar-day anchor. They measure the time remainder between actual
instants, including when the local clock goes backward during an overlap.
Rounding uses the adjacent zoned day boundary, and the anchor search accounts
for gaps that skip an entire civil day.

All six targeted `ZonedDateTime.since()` and `until()` files pass, along with
three `Duration.round()` files that share the calculation. Intl Temporal
passes 1,297 files, with 705 failures and two `Intl.DurationFormat` skips.
All 4,577 Core Temporal files pass in both modes. S31 still defaults to
Temporal OFF.
[Report and rerun commands](../compatibility/reports/test262-temporal-intl-zoned-differences.txt)

## Japanese calendar

The Temporal-enabled build supports the Japanese calendar and its Meiji,
Taishō, Shōwa, Heisei, and Reiwa era boundaries. Era property bags resolve
through the era's year numbering and project back to the era of the resolved
date. Dates before adoption of the Gregorian calendar on 1873-01-01 use
CE or BCE. The Japanese calendar uses Gregorian months and leap years.

`Intl.DateTimeFormat` accepts `calendar: "japanese"` and the
`u-ca-japanese` locale extension. It formats era years and preserves each
era's label in range parts that cross a transition.

All 127 Japanese-named Test262 files pass. Intl Temporal passes 1,442 files,
with 560 failures and two `Intl.DurationFormat` skips. All 4,577 Core Temporal
files pass in both modes. S31 still defaults to Temporal OFF.
[Report and rerun commands](../compatibility/reports/test262-temporal-intl-japanese.txt)

## Indian (Saka) calendar

The Temporal-enabled build supports the Indian national calendar, including
the `shaka` era and Gregorian date conversion. Chaitra 1 falls on March 22
in common years and March 21 in Gregorian leap years. The leap day extends
Chaitra to 31 days. PlainMonthDay reference dates are chosen on or before
1972-12-31.

`Intl.DateTimeFormat` accepts `calendar: "indian"` and the `u-ca-indian`
locale extension. The formatter includes Saka era years and English, French,
and Hindi month labels.

All 74 Indian-named Test262 files pass. Intl Temporal passes 1,515 files,
with 487 failures and two `Intl.DurationFormat` skips. All 4,577 Core Temporal
files pass in both modes. S31 still defaults to Temporal OFF.
[Report and rerun commands](../compatibility/reports/test262-temporal-intl-indian.txt)

## Persian (Solar Hijri) calendar

The Temporal-enabled build supports the Persian calendar with the `ap` era,
Gregorian conversion, and Esfand leap days. The 33-year cycle matches the
293 published Nowruz dates in the pinned Test262 data. ICU 78 leap-day
adjustments cover later years where the unadjusted cycle diverges. Outside
those adjustments the engine uses the arithmetic cycle.

`Intl.DateTimeFormat` accepts `calendar: "persian"` and the
`u-ca-persian` locale extension. The desktop verification used the existing
Browse locale packs.

All 84 Persian-named Test262 files pass. Intl Temporal passes 1,602 files,
with 400 failures and two `Intl.DurationFormat` skips. All 4,577 Core Temporal
files pass in both modes. S31 still defaults to Temporal OFF.
[Report and rerun commands](../compatibility/reports/test262-temporal-intl-persian.txt)

## Islamic Umm al-Qura calendar

The Temporal arithmetic-calendar profile includes `islamic-umalqura`.
The ICU 78 month table covers 1300–1600 AH, with an Islamic civil fallback
outside that range. The calendar supports the `ah` and `bh` eras and searches
the month table for PlainMonthDay reference dates, including the 30th day
of months that vary in length.

`Intl.DateTimeFormat` accepts `calendar: "islamic-umalqura"` and the
`u-ca-islamic-umalqura` locale extension. Formatting checks with the Browse
locale packs covered English, French, and Arabic.

All 83 Umm al-Qura-named Test262 files pass. Intl Temporal passes 1,692
files, with 310 failures and two `Intl.DurationFormat` skips. All 4,577 Core
Temporal files pass in both modes. S31 still defaults to Temporal OFF.
[Report and rerun commands](../compatibility/reports/test262-temporal-intl-umalqura.txt)

## Chinese and Dangi calendar arithmetic

The Temporal arithmetic-calendar profile converts Gregorian dates to and from
the Chinese and Dangi calendars. It tracks ordinal months separately from
month codes such as `M06L`. Addition, subtraction, differences, and
PlainMonthDay reference dates account for leap months.

The packed data covers lunar years 1899–2101, including the published Chinese
range of 1900–2100 and Dangi range of 1900–2050. The engine uses a continuous
mean-lunation approximation outside the table. The formatter uses the same projection for its calendar fields.

All 130 Chinese-named and 124 Dangi-named Test262 files pass. Core Temporal
passes all 4,577 files in both modes. Intl Temporal passes 1,975 files, with
27 failures and two `Intl.DurationFormat` skips. S31 still defaults to
Temporal OFF.
[Report and rerun commands](../compatibility/reports/test262-temporal-intl-chinese-dangi.md)


## Chinese and Dangi date formatting

Use `calendar: "chinese"` or `calendar: "dangi"` with
`Intl.DateTimeFormat`, or select the calendar through the locale's
`-u-ca-` extension. The formatter uses CLDR 47 locale patterns, month
names and leap-month markers. For example, English long format gives
`Fourth Monthbis 1, 2020(geng-zi)` for May 23, 2020. The matching
`formatToParts()` includes the leap label as a single `month` part,
with separate `relatedYear` and `yearName` parts.

`formatRange()` and `formatRangeToParts()` preserve leap-month labels
and identify which endpoint supplied each part. When a compact interval
pattern drops a field selected by the formatter, the locale's fallback
range pattern shows both endpoints in full.

Core Temporal passes 4,577 files in both modes. Intl Temporal passes
1,975 files, with 27 failures and two `Intl.DurationFormat` skips.
The focused DateTimeFormat suite passes 247 of 248 files. S31 still
defaults to Temporal OFF.
[Report and rerun commands](../compatibility/reports/test262-temporal-intl-chinese-dangi-format.md)

## PlainMonthDay field validation and reference dates

Non-ISO `PlainMonthDay.from()` and `with()` require a year or an era
and era year when the input specifies an ordinal month. An explicit
non-ISO year must overlap the representable ISO date range. A month code
alone can select a month without a year.

When no year is supplied, overflow constrains to the largest day that
occurs in the month, including leap days. Reference dates use the latest
matching occurrence through 1972 for the supported non-ISO calendars.
Chinese and Dangi use their specified month-code reference tables.

All 87 Intl PlainMonthDay files now pass. Core Temporal passes all
4,577 files in both modes. Intl Temporal passes 1,987 files, with 15
failures and two `Intl.DurationFormat` skips. S31 still defaults to
Temporal OFF.
[Report and rerun commands](../compatibility/reports/test262-temporal-intl-plainmonthday.md)

## Start of day and time-zone aliases

On a date where an offset change skips midnight, an omitted time selects
the first valid local time. An explicit midnight still goes through
Temporal's normal wall-time disambiguation. For Toronto on March 31,
1919, the results are 00:30 and 01:00, respectively.

The desktop named-zone profile preserves territorial aliases and uses
the IANA 2025b link targets for the four legacy U.S. names `CST6CDT`,
`EST5EDT`, `MST7MDT`, and `PST8PDT`. Alias parsing, offset lookup, and
primary-zone enumeration use these choices consistently.

Core Temporal passes all 4,577 files in both modes. Intl Temporal passes
all 2,002 executed files. The two remaining skips require
`Intl.DurationFormat`. S31 still defaults to Temporal OFF.
[Report and rerun commands](../compatibility/reports/test262-temporal-time-zones.md)

## Intl.DurationFormat

The Intl-enabled Temporal build supports `Intl.DurationFormat` and uses
it for `Temporal.Duration.prototype.toLocaleString()`. It accepts
duration objects, duration-like property bags, and ISO duration strings.
The formatter supports long, short, narrow, and digital styles, including
fractional seconds and `formatToParts()`. It reads Temporal duration
values from internal slots, so replacing their prototype getters does
not affect formatting.

Both previously skipped Intl Temporal files now pass. Core Temporal
passes all 4,577 files in both modes, and Intl Temporal passes all
2,004 files with no skips. S31 still defaults to Temporal OFF.
[Report and rerun commands](../compatibility/reports/test262-temporal-duration-format.md)

## Intl.ListFormat

The desktop Intl-enabled Temporal profile includes `Intl.ListFormat`
with conjunction, disjunction, and unit patterns in long, short, and
narrow styles. Its `format()` and `formatToParts()` methods accept
iterables of strings. DurationFormat shares its CLDR unit-list
formatting logic.

All 81 ListFormat and 111 DurationFormat Test262 files pass with the
Browse locale pack, which now includes Serbian (`sr`). Core and Intl
Temporal also pass all 4,577 and 2,004 files, respectively. Temporal
remains OFF by default on S31.
[Report and rerun commands](../compatibility/reports/test262-intl-list-format.md)
