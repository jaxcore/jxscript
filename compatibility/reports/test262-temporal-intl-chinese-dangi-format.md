# Chinese and Dangi Intl.DateTimeFormat

Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`.
Release arm64 macOS with the Browse CLDR 47 runtime locale packs.

| Suite | Pass | Fail | Skip |
| --- | ---: | ---: | ---: |
| Core Temporal | 4,577 | 0 | 0 |
| Intl Temporal | 1,975 | 27 | 2 |
| DateTimeFormat | 247 | 1 | 0 |
| Intl survey, including DateTimeFormat | 662 | 1 | 0 |

Core Temporal ran in both strictness modes, for 9,154 executions. The
Intl Temporal failure list is unchanged from Chinese and Dangi arithmetic.
The survey gained 11 passing files from the Umm al-Qura baseline, with
zero new failures.

The DateTimeFormat tests cover both calendars' snapshot dates and range
parts, cyclic year names, and leap-month labels. The lunisolar consistency
test checks formatted month codes and days against Temporal from 1950
through 2050. Local checks exercised date and time styles across all 19
locale profiles and verified leap labels in English, French, Simplified
and Traditional Chinese, Korean, and Japanese.

## Remaining failures

- Twelve Intl Temporal files cover PlainMonthDay reference dates, leap-day
  constraints, and field validation.
- Seven cover Gregorian week-number fields.
- Five cover skipped-midnight DST handling and time-zone aliases.
- Three cover calendar annotations on time-only strings.
- Two Intl Temporal skips require `Intl.DurationFormat`.
- The DateTimeFormat and survey failure is the same file,
  `temporal-objects-no-time-clip-non-latin-numerals.js`. Its extreme
  ISO Temporal date is formatted with Latin digits instead of Arabic-Indic
  digits in the Arabic locale.

The ESP-IDF component default and the existing S31 build cache show
`JAXCORE_JS_TEMPORAL=OFF`. Host DateTimeFormat tests pass with that flag off.

## Rerun

Use a Temporal-enabled build and set `JAXCORE_TEST_LOCALE_DIR` to the
Browse locale pack directory. Run the commands from the engine checkout.

```sh
runner=build/temporal/run-test262
"$runner" -t 1 -c test262.conf -c test262-temporal.conf -a \
  -d test262/test/built-ins/Temporal

"$runner" -t 1 -c test262-intl.conf -c test262-temporal.conf \
  -d test262/test/intl402/Temporal

"$runner" -t 1 -c test262-intl.conf -c test262-temporal.conf \
  -d test262/test/intl402/DateTimeFormat

"$runner" -t 1 -c test262-intl.conf -c test262-temporal.conf
```
