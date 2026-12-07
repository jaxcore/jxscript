# Chinese and Dangi Temporal arithmetic

Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`.
Release arm64 macOS with the Browse locale packs.

| Suite | Pass | Fail | Skip |
| --- | ---: | ---: | ---: |
| Chinese-focused | 130 | 0 | 0 |
| Dangi-focused | 124 | 0 | 0 |
| Core Temporal | 4,577 | 0 | 0 |
| Intl Temporal | 1,975 | 27 | 2 |

Four shared files run in both focused lists. Core Temporal ran in both
strictness modes, for 9,154 executions. Intl Temporal gained 283 passing
files over the Umm al-Qura baseline, with zero new failures. The remaining
failures are in PlainMonthDay (12), ZonedDateTime (8), PlainDate (4), and
PlainDateTime (3). No remaining diagnostic reports an unsupported calendar.
Both skips require `Intl.DurationFormat`.

Verified Gregorian round trips on every day of lunar years 1899–2101
against the source tables, covering 74,151 dates for each calendar.
The check rebuilt each date by ordinal month and by month code, and
tested month arithmetic at every month boundary. The engine uses a
mean-lunation approximation outside the table. Integration work for
locale-specific `Intl.DateTimeFormat` rendering is tracked separately.

The ESP-IDF component default and the existing S31 build cache both show
`JAXCORE_JS_TEMPORAL=OFF`. A default-off host build confirmed that
`Temporal` is absent. The host calendar tests also pass with Temporal on
and `JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS=OFF`.

## Rerun

Use a Temporal-enabled build and set `JAXCORE_TEST_LOCALE_DIR` to the
Browse locale pack directory. Run the commands from the engine checkout.

```sh
runner=build/temporal/run-test262
focused=$(mktemp -d)
mkdir "$focused/empty"
for calendar in chinese dangi; do
  find "$PWD/test262/test/intl402/Temporal" -name "*$calendar*.js" |
    sort > "$focused/$calendar.list"
  "$runner" -t 1 -c test262-intl.conf -c test262-temporal.conf \
    -d "$focused/empty" "$focused/$calendar.list"
done

"$runner" -t 1 -c test262.conf -c test262-temporal.conf -a \
  -d test262/test/built-ins/Temporal

"$runner" -t 1 -c test262-intl.conf -c test262-temporal.conf \
  -d test262/test/intl402/Temporal
```
