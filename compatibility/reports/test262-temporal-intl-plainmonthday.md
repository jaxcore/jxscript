# Intl Temporal PlainMonthDay

Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`.
Release arm64 macOS with the Browse locale packs.

| Suite | Pass | Fail | Skip |
| --- | ---: | ---: | ---: |
| Previously failing PlainMonthDay files | 12 | 0 | 0 |
| Intl PlainMonthDay | 87 | 0 | 0 |
| Core Temporal | 4,577 | 0 | 0 |
| Intl Temporal | 1,987 | 15 | 2 |

Field validation fixed six failures. Leap-day constraints and reference
date selection fixed the other six. Intl Temporal gained 12 passing
files with zero new failures. Core Temporal passed in both strictness
modes, for 9,154 executions.

An independent search over the ISO 1900–1972 reference window checked
4,749 month-code and day combinations across the 13 non-ISO calendars
that use this search. Regression checks also cover converting a date,
date-time, zoned date-time, and calendar-annotated string to the same
month-day reference.

The 15 remaining Intl Temporal failures cover Gregorian week-number
fields (7), DST and time-zone aliases (5), and calendar annotations in
time-only strings (3). The two skipped files require
`Intl.DurationFormat`.

The ESP-IDF component default and the existing S31 build cache show
`JAXCORE_JS_TEMPORAL=OFF`. A default-off host build confirmed that
`Temporal` is absent. Calendar smoke tests also passed on the
Temporal-enabled host build with arithmetic calendars disabled.

## Rerun

Set `JAXCORE_TEST_LOCALE_DIR` to the Browse locale pack directory and
run these commands from the engine checkout with a Temporal-enabled build.

```sh
runner=build/temporal/run-test262
"$runner" -t 1 -c test262-intl.conf -c test262-temporal.conf \
  -d test262/test/intl402/Temporal/PlainMonthDay

"$runner" -t 1 -c test262.conf -c test262-temporal.conf -a \
  -d test262/test/built-ins/Temporal

"$runner" -t 1 -c test262-intl.conf -c test262-temporal.conf \
  -d test262/test/intl402/Temporal
```
