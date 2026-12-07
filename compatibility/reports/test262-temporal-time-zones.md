# Temporal time-zone compatibility

Test262 revision `a6f387de323eb9ae56448bdb71c5d315df631ce4`.
Release arm64 macOS with the Browse locale packs and host tzdb
`2026f-rearguard`.

| Suite | Pass | Fail | Skip |
| --- | ---: | ---: | ---: |
| Previously failing time-zone files | 5 | 0 | 0 |
| Core Temporal | 4,577 | 0 | 0 |
| Intl Temporal | 2,002 | 0 | 2 |
| Separate Intl survey | 662 | 1 | 0 |

Core Temporal ran in both strictness modes, for 9,154 executions. Intl
Temporal gained five passing files with zero new failures. The two
skips both require `Intl.DurationFormat`. The separate Intl survey
still has its existing failure for Arabic-Indic digits at the ISO date
limit.

## Behavior verified

- In Toronto on March 31, 1919, a date-only zoned string, a
  `PlainDate.toZonedDateTime()` call with an omitted time, and
  `ZonedDateTime.withPlainTime()` with an omitted argument all start the
  day at 00:30. Explicit midnight, including a property bag whose clock
  fields default to midnight, resolves to 01:00.
- Territorial aliases such as `Africa/Asmera` and
  `Atlantic/Jan_Mayen` resolve to `Africa/Asmara` and
  `Arctic/Longyearbyen`. The alias and its primary use the same host
  offset and transition rules.
- The pinned desktop alias profile uses the IANA 2025b link targets for
  `CST6CDT`, `EST5EDT`, `MST7MDT`, and `PST8PDT`. The test host
  exposes these names as separate Zones. The engine accepts them as
  aliases and omits them from primary-zone enumeration.
- The ESP-IDF component default and the existing S31 build cache both
  show `JAXCORE_JS_TEMPORAL=OFF`. A default-off host build confirmed
  that `Temporal` is absent.

[Temporal start-of-day rules](https://tc39.es/proposal-temporal/#sec-getstartofday)
[ECMA-402 time-zone identifiers](https://tc39.es/ecma402/#sec-use-of-iana-time-zone-database)
[IANA 2025b alias data](https://github.com/eggert/tz/blob/2025b/backward)

## Rerun

Set `JAXCORE_TEST_LOCALE_DIR` to the Browse locale pack directory and
run from the engine checkout with a Temporal-enabled build.

```sh
runner=build/temporal/run-test262
"$runner" -t 1 -c test262.conf -c test262-temporal.conf -a \
  -d test262/test/built-ins/Temporal

"$runner" -t 1 -c test262-intl.conf -c test262-temporal.conf \
  -d test262/test/intl402/Temporal

"$runner" -t 1 -c test262-intl.conf -c test262-temporal.conf
```
