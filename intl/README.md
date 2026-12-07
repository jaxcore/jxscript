# Built-in format locales

The S31 default profile embeds English and French locale records in flash. The native engine resolves the selected language independently for each script context. Browse pages, Control OS Interfaces and their spawned runtimes can therefore have independent defaults. A host calls `JS_SetDefaultFormatLocale` when it creates a context. A fresh context defaults to English. Existing contexts retain their selection until the host sets it again.

The ESP-IDF build defaults to `JAXCORE_INTL_PROFILE=en-fr` with both `JAXCORE_INTL_FR=ON` and `JAXCORE_INTL_FR_CA=ON`. Within this profile, either switch can be turned off independently. Selecting only `fr-CA` retains the French parent data needed for Canadian French, while locale lookup exposes only the selected French locale. Selecting only `fr` lets a request for `fr-CA` fall back to `fr`. Both use the same French DisplayNames labels. The `en` profile omits those labels and their lookup index. English names for French-language entities remain available. On an Intl-enabled build, either omitted locale can load from the SD card. Each of `fr.jxl` and `fr-CA.jxl` is self-contained and includes the shared French DisplayNames labels. An exact built-in record takes precedence over its SD copy.

The native resolver takes ordered Unicode base locale names. It tries the requested region and language, then subsequent choices, then the context default. Complete number and date records are available for en, en-CA, fr and fr-CA. NumberFormat also accepts the grouping profiles below. JavaScript code can call the constructor with a locale, an ordered list of locales, or no locale to use the host selection. An existing formatter retains the locale it resolved at construction.

## Number formatting

```js
const cad = new Intl.NumberFormat("fr-CA", {style: "currency", currency: "CAD"});
cad.format(1234.5);                 // "1\u00a0234,50\u00a0$"
(1234.5).toLocaleString("fr-CA", {style: "currency", currency: "CAD"}); // same output
(9007199254740993n).toLocaleString("en"); // "9,007,199,254,740,993"
cad.formatToParts(1234.5).find(part => part.type === "currency").value; // "$"
cad.resolvedOptions().locale;       // "fr-CA"
new Intl.NumberFormat("en", {style: "percent"}).format(0.125); // "13%"
```

The built-in subset provides the constructor, bound `format` getter, `formatToParts()` and `resolvedOptions()`. It supports standard, compact, scientific and engineering notation with selectable digits, decimal, percent, currency and unit styles, grouping, integer padding, fraction-digit limits (0–100), sign display and significant-digit limits (1–21). All nine rounding modes and all 15 standard rounding increments are supported. For example, a CAD currency formatter with `roundingIncrement: 5` and `roundingMode: "halfEven"` rounds to the nearest five cents, taking an exact tie to the even multiple. Use `roundingPriority` to select between fraction and significant precision when both are specified. Use `trailingZeroDisplay: "stripIfInteger"` to omit the fractional zeros when the rounded result is an integer. Currency codes select CLDR minor units and locale-specific standard or narrow symbols. Code display is also available. Inputs include Number, BigInt and decimal strings. The engine loads the formatter bytecode when a context first accesses `Intl` or calls a numeric locale method.

`Number.prototype.toLocaleString(locales, options)` and `BigInt.prototype.toLocaleString(locales, options)` use the same formatting rules and pick up the current host language when the locale is omitted. A saved `Intl.NumberFormat` is useful when formatting many values with the same options. `Intl.NumberFormat.supportedLocalesOf(["fr-FR", "zxx", "en-CA"])` returns `["fr-FR", "en-CA"]` on a bilingual build. A regional request can match its base language. An unmatched request is omitted even when the host has a default locale. The embedded parser normalizes tag casing, region aliases, variants and extension order; its deprecated language and extension alias coverage is limited. `formatToParts()` returns ordered `{type, value}` records, including separate entries for grouping separators and literal spaces. Concatenating the values reproduces `format()`. Ordinary `format()` emits text directly.

Compact notation supports short and long display in English, Canadian English, Indian English, French, Canadian French, German, Japanese, Korean and Traditional Chinese. In short form Indian English uses `1L` for 100,000 and `1Cr` for ten million. The pinned CLDR 47 long forms give `100 thousand` and `10 million` for those values. German short form keeps `1000` and uses `1 Mio.` for one million. Its long forms include `1 Million` and `2 Millionen`. The default precision gives `1.2K` for 1,234 in English. Scientific notation gives `1.234E3` for the same value. Engineering notation uses exponents divisible by three, so 12,345 becomes `12.345E3`. The numeric locale methods accept the same options. Parts include `compact`, `exponentSeparator`, `exponentMinusSign` and `exponentInteger` where applicable.

Japanese (`ja-JP`), Korean (`ko-KR`) and Traditional Chinese (`zh-TW` or `zh-Hant`) display 10,000 as `1万`, `1만` and `1萬` respectively. Korean also abbreviates 1,000 as `1천`. Both display widths use the locale’s CLDR 47 patterns. NumberFormat emits the suffix as a `compact` part. On S31, request the corresponding Japanese, Korean or Traditional Chinese SD font pack to display these glyphs.

### Numbering systems

NumberFormat maps digits for all 78 positional numbering systems in CLDR 48, including supplementary-plane digits such as Adlam and the nonconsecutive Chinese decimal digits (`hanidec`). Displaying the resulting text on S31 also requires glyph coverage in the active fonts. Bengali defaults to Bengali digits. Use `numberingSystem: "latn"` to request Latin digits there. The grouping examples below use Latin digits explicitly.

```js
(1234567n).toLocaleString("bn-BD"); // "১২,৩৪,৫৬৭"
new Intl.NumberFormat("en-u-nu-thai").formatRange(1, 2); // "๑–๒"
new Intl.NumberFormat("fr", {numberingSystem: "arab"}).format(1234.5); // "١٬٢٣٤٫٥"
```

A supported option overrides a different Unicode locale extension. A well-formed unsupported option preserves a supported extension. The selected system applies to integer, fraction and exponent parts, including ranges. On S31, use the Bengali, Hindi, Arabic or Thai font pack for the corresponding script.

### Regional digit grouping

NumberFormat reads group widths, minimum grouping digits, and decimal and grouping separators from the pinned CLDR 47 Latin-digit data. The same grouping applies to numeric locale methods, explicit formatter calls, and their parts.

| Grouping profile | 1234 | 12345678.9 |
| --- | --- | --- |
| en-IN, hi-IN, bn-BD | 1,234 | 1,23,45,678.9 |
| de-DE, tr-TR, vi-VN | 1.234 | 12.345.678,9 |
| es-ES | 1234 | 12.345.678,9 |
| pt-PT | 1234 | 12 345 678,9 |

With `useGrouping: "auto"` the locale sets the threshold. The `"always"` setting groups four-digit integers in these profiles, `"min2"` starts at five digits, and `false` omits grouping. German, Japanese, Korean and Traditional Chinese have localized unit patterns. The other grouping profiles inherit English unit names. Currency coverage is described below. Indian English, German, Japanese, Korean and Traditional Chinese provide their own compact patterns. The other grouping profiles inherit English compact patterns. Date formatting resolves independently against the complete locale records.

### Currency names

Use `currencyDisplay: "name"` to spell out the currency. For example, a USD formatter with `maximumFractionDigits: 0` gives `1 US dollar` or `2 US dollars` in English and `1 dollar des États-Unis` or `2 dollars des États-Unis` in French. English counts visible decimal places, so the default two-place format gives `1.00 US dollars`. Ranges share a currency name when appropriate. The name appears as a `currency` part.

The embedded CLDR 47 tables contain 307 currency identifiers for English and 283 for French, including historical currencies. Canadian variants store only the name differences from their base language. A code without a localized name displays as its three-letter identifier.

German, Japanese, Korean, Traditional Chinese (Taiwan) and Portuguese (Portugal) have CLDR 47 currency symbols, narrow symbols, placement and accounting patterns. German uses a minus sign for negative accounting amounts. Japanese displays yen without fractional digits and writes the currency name directly after the amount, as in `1円`.

These five profiles include localized names for EUR, CHF, USD, JPY, KRW, KPW, TWD, HKD, MOP, CNY, BRL, AOA, MZN, CVE, STN, XOF and XAF. Other currency names fall back to English when available. Pass the currency code explicitly. For example, a Portuguese-language app can use the Portugal profile to format Brazilian reais with `new Intl.NumberFormat("pt-PT", {style: "currency", currency: "BRL"})`. This profile uses Portugal’s conventions.

### Accounting currency

Pass `{style: "currency", currency: "USD", currencySign: "accounting"}` to an English formatter to display −123.45 as `($123.45)`. The built-in English and French locales use parentheses when the formatter shows a negative sign. With `signDisplay: "negative"`, an amount rounded to zero displays without parentheses. Scaled compact amounts such as `-$1K` use their compact pattern. Accounting also applies to numeric locale methods and ranges.

### Number ranges

Use `formatRange(start, end)` on the same formatter used for individual values. For example, an English formatter with `{style: "unit", unit: "celsius"}` displays `-5 – 10°C` for the range from −5 to 10. If both endpoints round to the same displayed value, the formatter can show an approximation such as `~3` in English or `≃3` in French. Descending ranges retain their original endpoint order.

`formatRangeToParts(start, end)` adds a `source` to each part. It identifies the start value (`startRange`), end value (`endRange`), and shared text (`shared`), including the separator and any shared unit. Both methods accept BigInts and decimal strings.

### Units

Set `style: "unit"` and supply a standard unit identifier. The English and French locales and the German, Japanese, Korean and Traditional Chinese number profiles support all 45 simple identifiers and compounds formed with `-per-`. Choose `short` (default), `narrow` or `long` display. Labels use the rounded value for singular and plural selection. The percent unit displays the input directly, while percent style multiplies it by 100.

```js
(60).toLocaleString("en", {style: "unit", unit: "kilometer-per-hour", unitDisplay: "long"});
// "60 kilometers per hour"
new Intl.NumberFormat("fr", {style: "unit", unit: "celsius"}).formatToParts(23);
// integer "23", literal narrow no-break space, unit "°C"
```

Japanese long speed formatting places unit text on both sides of the signed number, for example `時速 -2 キロメートル`. The two words produce separate `unit` parts, and a range can share both words across its endpoints.

Unit records come from the pinned CLDR 47 release. For compounds the formatter uses a dedicated pattern when available, then falls back to combining the numerator and denominator. This preserves the denominator even for abbreviated percent compounds.

## String collation

Use `Intl.Collator` to sort labels in English, French, German and Thai, including the Canadian English and Canadian French profiles. Reuse its bound `compare` function when sorting a list. `String.prototype.localeCompare()` uses the same intrinsic service. Collator bytecode loads on first use.

```js
["File 10", "File 2"].sort(new Intl.Collator("en", {numeric: true}).compare);
// ["File 2", "File 10"]
new Intl.Collator("fr", {sensitivity: "base"}).compare("cœur", "coeur"); // 0
```

German supports standard sort, search, phonebook (`co-phonebk`) and European ordering rules (`co-eor`). A phonebook comparison at base sensitivity treats `Müller` and `Mueller` as equal. Thai ignores punctuation by default, including ฯ and ๆ. Set `ignorePunctuation: false` to include it. The default locale is selected per script context.

The compact implementation uses ICU 77.1 collation elements for U+0000–036F, Thai U+0E00–0E7F and punctuation U+2000–206F. It normalizes input, handles German umlauts and Thai leading vowels, and uses a deterministic lowercase code-point fallback outside its embedded repertoire. Canadian French compares secondary accent weights backwards. Numeric comparisons recognize Unicode decimal digits and preserve integer precision. These profiles cover a subset of ICU’s contractions and locale tailoring.

Run `qjs tests/collator.js` on the bilingual profile. Regenerate the checked-in table with `python3 intl/generate-collation.py /path/to/libicui18n.77.dylib` (or the ICU 77.1 shared library on Linux), then regenerate bytecode with `qjsc -C -ss -N qjsc_collator -o intl/collator.h intl/collator.js`. The generator checks the ICU version. Firmware reads the generated table directly from flash. [ICU 77.1](https://github.com/unicode-org/icu/releases/tag/release-77-1) · [CLDR 48 digit mappings](https://github.com/unicode-org/cldr-json/blob/48.0.0/cldr-json/cldr-core/supplemental/numberingSystems.json) · [Unicode License V3](LICENSE-UNICODE.txt).

## Date and time formatting

The English, Canadian English, French and Canadian French profiles support `Intl.DateTimeFormat`, its bound `format` getter, `formatToParts()`, `resolvedOptions()`, `supportedLocalesOf()`, and the three locale-aware `Date` methods.

```js
const leapDay = new Date("2024-02-29T12:05:06Z");
const date = new Intl.DateTimeFormat("fr", {dateStyle: "full", timeZone: "UTC"});
date.format(leapDay); // "jeudi 29 février 2024"
leapDay.toLocaleString("fr-CA", {timeZone: "UTC"}); // "2024-02-29 12 h 05 min 06 s"
```

Choose short, medium, long or full date and time styles, or select weekday, year, month, day, hour, minute, second and zone name individually. The defaults are the Gregorian calendar and Latin digits. It supports 12- and 24-hour clocks, including the `hour12` and `hourCycle` options. Use a saved formatter for repeated formatting. Date formatter bytecode loads on first use.

Use the `calendar` option or the Unicode locale key `ca` to select `gregory` or `iso8601`. For example, `new Intl.DateTimeFormat("fr-u-ca-iso8601", {dateStyle:"short", timeZone:"UTC"}).format(leapDay)` returns `2024-02-29`. Both calendars use proleptic Gregorian day arithmetic. ISO formatting orders numeric dates year–month–day, including in ranges, and supports localized month names, era labels and digits. A supported explicit option overrides a conflicting locale extension. A well-formed unsupported option falls back to a supported locale extension or the default Gregorian calendar.

With the time zone omitted, Browse uses the host’s configured zone when the runtime can identify it. S31 defaults to UTC with no zone configured. Explicit UTC, fixed numeric offsets such as `+05:30`, and IANA fixed-offset identifiers from `Etc/GMT+12` through `Etc/GMT-14` work across hosts. The IANA sign is reversed, so `Etc/GMT-3` means UTC+03:00. Numeric negative zero resolves to `+00:00`. Explicit UTC aliases (`UTC`, `GMT`, `Etc/UTC`, `Etc/GMT`) retain their identifier in standard casing. All six `timeZoneName` styles are accepted. Generic labels can use a localized offset, such as `UTC−03:30` with French `longGeneric`. The active host zone uses the host’s date-specific daylight-saving rules. On macOS, native JXWebView and the JXScript CMake build use the system zone database for named regions and links. Each formatter keeps its own zone and looks up the offset at each timestamp, including each end of a range. For example, `America/Toronto` and `Europe/Paris` can appear on the same page. Identifiers accept ASCII case variants and preserve the system spelling of accepted aliases. The embedded profile continues to reject unavailable named zones with `RangeError`. For local and fixed zones the formatter uses offset labels when a display name is requested. English and French long UTC display names are built in.

Use `Intl.supportedValuesOf("timeZone")` to build a time-zone picker. macOS
enumerates primary names from the system IANA catalog. UTC and the supported
`Etc/GMT±N` identifiers are available on all builds with Intl enabled. Each
call returns a new, sorted array. The formatter also accepts zone aliases and
numeric offsets.

In S31 Control OS, the Clock row in Control Panel sets the default 12/24-hour preference. Language default uses the selected formatting locale’s hour cycle. The firmware host supplies its saved preference when an app creates a default-locale formatter. In Mac Browse, a formatter that uses the default locale follows the macOS 12/24-hour preference, including calls to `Date.toLocaleTimeString()`. Each new formatter reads the current preference. Existing formatters keep their resolved cycle. An explicit English or Canadian English locale defaults to a 12-hour clock, and an explicit French or Canadian French locale defaults to a 24-hour clock. Use `fr-CA-u-hc-h12` for Canadian French with a 12-hour clock. A supported `hc` extension selects `h11`, `h12`, `h23` or `h24`. An explicit `hourCycle` overrides a conflicting extension. An explicit `hour12` takes precedence over both and selects the locale’s 12-hour or 24-hour default. At midnight the four cycles show hour values of 0, 12, 0 and 24 respectively. `formatToParts()` returns ordered field and literal records for supported Gregorian patterns, including AM/PM and time-zone labels. Joining their values reproduces `format()`. Use `fractionalSecondDigits` to display one to three decimal places. A timestamp ending in 567 milliseconds produces a `fractionalSecond` part of `"56"` at two places. Use `dayPeriod` with `"short"`, `"long"` or `"narrow"` for a label on its own or with a 12-hour clock. For example, `new Intl.DateTimeFormat("fr", {timeZone:"UTC", dayPeriod:"long"}).format(13 * 3600000)` returns `"de l’après-midi"`. Labels and hour boundaries come from CLDR 47. The Gregorian calendar supports long, short and narrow era labels. Astronomical year 0 displays as 1 BC in English, and the selected time zone determines the year at the boundary. Sparse field combinations can differ from Node’s best-fit layout. Additional calendars remain open.

All four date locales default to Latin digits and support the 78 positional digit sets available in NumberFormat. For example, `new Intl.DateTimeFormat("en-u-nu-arab", {timeZone:"UTC", second:"numeric", fractionalSecondDigits:3}).format(6789)` produces `٦٫٧٨٩`. Set `numberingSystem` to override the locale preference. Numeric date fields, fractional seconds and numeric zone labels use the selected digits in both individual dates and ranges. Glyph display depends on the active font.

Gregorian `formatRange(start, end)` and `formatRangeToParts(start, end)` use CLDR interval patterns for English, Canadian English, French and Canadian French. For example, the French long date range for June 3 through June 5, 2024 is `3–5 juin 2024`. The day parts identify the start and end, while the month and year are shared. Both endpoints are required. Dates that are equal at the displayed precision can produce a single shared value. In a 264-case comparison with Node, 254 matched in both text and parts. Six English cases differed only in the space before AM/PM in shared parts, and four fractional-second cases collapsed to one value where Node repeated it.

## Data and reproduction

Browse configures a locale directory for each script context. Mac Browse
supplies the bundled `Resources/locales/`; S31 uses `/sdcard/jaxcore/locales/`.
The resolver loads a compiled `.jxl` record when first requested, accounts for it
in the runtime heap limit, and releases it on context teardown. The built-in
default records also work with an empty or missing directory.

The runtime pack compiler, `intl/compile-locales.py`, takes the Browse CLDR 47
JSON ZIP. Each record has a `JXL1` header, a little-endian 32-bit FNV-1a checksum
of the payload, and the packed strings and offsets in `fields.h` order. The
checksum detects accidental corruption. The loader also checks table size,
field count and string boundaries before making a record available. French records have one optional trailing field containing the DisplayNames dictionary. Earlier records retain their existing layout.

The records contain Latin-digit number, currency and percent patterns, Gregorian date and time patterns, month and weekday names, and AM/PM strings. Canadian records store only differences from the parent language. Static strings can be read directly from flash.

Regenerate the checked-in files from the JXScript repository root with `python3 intl/generate.py --cache /tmp/jaxcore-cldr-47`. The generator checks the pinned SHA-256 hashes and reuses verified cached inputs. The upstream data is [CLDR JSON 47.0.0](https://github.com/unicode-org/cldr-json/tree/47.0.0). Redistribute its [Unicode License V3](LICENSE-UNICODE.txt) with the data.

From the JXScript repository root, run the native regression against the three profiles with:

```sh
for profile in off en en-fr; do
    case "$profile" in off) level=0;; en) level=1;; en-fr) level=2;; esac
    dir="/tmp/jaxcore-format-$profile"
    cmake -S . -B "$dir" "-DCMAKE_C_FLAGS=-DJX_INTL_LEVEL=$level" &&
    cmake --build "$dir" --target format-locale-test &&
    "$dir/format-locale-test" "$profile" || exit 1
done
```

To run the bilingual JavaScript cases, build `qjs_exe` in the en-fr directory above, then run `/tmp/jaxcore-format-en-fr/qjs tests/number-format.js`. After editing the formatter, regenerate its checked-in bytecode with the repository's `qjsc -C -ss -N qjsc_number_format -o intl/number-format.h intl/number-format.js` from the engine root.

Run the date regressions with `TZ=America/Toronto /tmp/jaxcore-format-en-fr/qjs tests/date-time-format.js` and again with `TZ=UTC`. On macOS, also run `tests/mac-time-zones.js` under UTC and Asia/Tokyo. Regenerate the portable and macOS date bytecode together with `make date-codegen BUILD_DIR=/path/to/qjsc-build` from the engine root.

The [framework and upstream Test262 survey](../compatibility/STATUS.md#international-formatting-survey) records current results and reproduction commands.

### Display names

The embedded English and French profile supplies region, language, script, currency, calendar and date/time field labels. Region coverage includes Studio's ISO country selector. Language coverage includes two-letter languages and selected voice locale tags. Other well-formed codes outside the bundled table follow the requested fallback. The runtime reads individual labels from flash. Regenerate the table with `node intl/generate-display-names.mjs` using Node with CLDR 48.0. The data uses the [Unicode License V3](LICENSE-UNICODE.txt).

### Canonical locale lists

Set `-DJAXCORE_JS_INTL_CANONICAL_LOCALES=ON` to include
`Intl.getCanonicalLocales` in an Intl-enabled desktop or ESP-IDF build.
The flag defaults to OFF and is independent of Temporal. Canonicalization
uses bundled alias data and works without an installed locale pack.
For example, `Intl.getCanonicalLocales(["iw", "he"])` returns `["he"]`.

The engine loads the implementation on first access. The source in
`intl/canonical-locales.js` is adapted from FormatJS 4.0.0 with its MIT
license included. The likely-region table retains the mappings needed to
resolve ambiguous territory aliases. Regenerate the embedded bytecode from
the engine root with the repository compiler:

```sh
cmake -S . -B build/portable-qjsc -DJAXCORE_JS_EXPLICIT_RESOURCE_MANAGEMENT=OFF
cmake --build build/portable-qjsc --target qjsc --parallel
python3 intl/generate-locale-bytecode.py /path/to/qjsc --standalone-qjsc build/portable-qjsc/qjsc
```

[Focused and full Intl results and S31 size comparison](../compatibility/reports/test262-canonical-locales.md)

### Locale objects

Set `-DJAXCORE_JS_INTL_LOCALE=ON` to expose `Intl.Locale`. This flag defaults
to OFF independently of Temporal and the public `Intl.getCanonicalLocales`
flag. When both locale features are enabled, they share one parser and one
set of alias tables. Locale objects carry private slots recognized across
realms and by the existing Intl formatters.

The implementation adapts FormatJS intl-locale 5.5.3. The packed likely-subtag
tables are read from flash and support maximization and minimization. To regenerate
them from the extracted FormatJS intl-getcanonicallocales 4.0.0 package, run
`python3 intl/generate-locale-likely.py /path/to/package > intl/locale-likely-data.h`.
Use the bytecode generation command above after editing the JavaScript.

[Locale Test262 results and S31 measurement](../compatibility/reports/test262-intl-locale.md)

### Cardinal and ordinal plural rules

Enable `JAXCORE_JS_INTL_PLURAL_RULES` to use `Intl.PluralRules` in an
Intl-enabled build. It defaults to OFF and works independently of Temporal.
For example, `new Intl.PluralRules("en", {type:"ordinal"}).select(22)`
returns `"two"`. The implementation uses CLDR 47 cardinal and ordinal
predicates and the existing number formatter for rounding. Its `selectRange(start, end)` method uses CLDR range patterns after
rounding both endpoints.

Regenerate the predicates with
`python3 intl/generate-plural-rules.py /path/to/cldr-core-47.0.0.tgz > intl/plural-rule-data.js`,
then run the locale bytecode generator above.

[Test262 results, rerun commands, and paired S31 firmware sizes](../compatibility/reports/test262-plural-rules.md)

### Relative time formatting

Enable `JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT` to expose
`Intl.RelativeTimeFormat`. The flag defaults to OFF on desktop and S31.
It works with Temporal and the public PluralRules constructor disabled.
For example, `new Intl.RelativeTimeFormat("en", {numeric:"auto"}).format(-1,"day")`
returns `"yesterday"`. Both `format` and `formatToParts` support all eight
relative time units and all three styles.

The formatter includes English and French CLDR 47 phrases. For additional
locales, install the Browse locale pack in the configured locale directory.
The engine loads relative phrases from `.jxr` files on demand and uses the
existing number profiles for digits and grouping. To regenerate the built-in
phrases, run `python3 intl/relative_time.py /path/to/cldr-json-pack.zip > intl/relative-time-data.js`
and regenerate the locale bytecode. The runtime pack compiler writes the
matching external records from the same source archive.

[Test262 results, S31 size, and rerun commands](../compatibility/reports/test262-relative-time-format.md)

### Text segmentation

Enable `JAXCORE_JS_INTL_SEGMENTER` to expose `Intl.Segmenter` in an Intl
build. It defaults to OFF on desktop and S31 and works independently of
Temporal. For example, `new Intl.Segmenter("en").segment("a\u0301").containing(1)`
returns the complete grapheme at UTF-16 index 0. Word segments also expose
`isWordLike`.

Both targets use the Unicode 15.0 default grapheme, word and sentence rules.
Locale matching uses the installed locale profiles. Dictionary-based word
segmentation for languages such as Thai and locale-specific sentence
abbreviation rules are outside this implementation. The first iterator step
or in-range `containing()` call builds a shared index of UTF-16 boundaries
for that input, using temporary storage proportional to its length.

[Segmenter tests and S31 firmware size](../compatibility/reports/test262-segmenter.md)

### Chinese and Dangi calendars without Temporal

Enable `JAXCORE_JS_INTL_LUNISOLAR` to format ordinary JavaScript dates with
`calendar: "chinese"` or `calendar: "dangi"`. The option defaults to OFF
on desktop and S31. It supports calendar selection through Unicode locale
extensions, localized year and month names, leap months, and date ranges.
For example, `new Intl.DateTimeFormat("en-u-ca-chinese", {year:"numeric"}).formatToParts(new Date())`
returns the related Gregorian year and the cyclic year name. The full Temporal
arithmetic-calendar build already provides these calendars.

The standalone formatter uses the existing lunar-year projection and loads
packed CLDR 47 patterns on first use. Lunar years 1899–2101 are tabulated.
Dates beyond that table use the same mean-lunation approximation as Temporal.

[DateTimeFormat test results, S31 sizes, and rerun commands](../compatibility/reports/test262-intl-lunisolar.md)

### Islamic civil calendar without Temporal

Enable `JAXCORE_JS_INTL_ISLAMIC_CIVIL` to format ordinary dates in the
tabular Islamic civil calendar. It defaults to OFF on desktop and S31 and
works independently of the Chinese/Dangi flag. Both the `islamicc` calendar
option and the `en-u-ca-islamicc` locale resolve to `islamic-civil`. The
calendar shares its year and month arithmetic and English/French month
labels with the Temporal arithmetic-calendar build.

[Test262 results, comparison with Temporal, and S31 partition fit](../compatibility/reports/test262-intl-islamic-civil.md)

### List formatting without Temporal

Enable `JAXCORE_JS_INTL_LIST_FORMAT` for conjunction, disjunction and unit
lists through `Intl.ListFormat`. The flag defaults to OFF in desktop and
S31 builds. The Temporal profile already includes the same formatter.
For example, `new Intl.ListFormat("en").format(["red", "green", "blue"])`
returns `"red, green, and blue"`. Use `formatToParts()` to obtain each
element and its localized separators.

[Test262 results, formatting comparison and S31 partition fit](../compatibility/reports/test262-intl-list-format.md)

### Duration formatting without Temporal

Enable `JAXCORE_JS_INTL_DURATION_FORMAT` to expose `Intl.DurationFormat`.
The standalone flag defaults to OFF on desktop and S31. It accepts duration
field objects and ISO duration strings, and supports long, short, narrow
and digital output through `format()` and `formatToParts()`. For example,
`new Intl.DurationFormat("en", {style:"digital"}).format("PT1H2M3S")`
returns `"1:02:03"`. Enable `JAXCORE_JS_INTL_LIST_FORMAT` to expose the
public list formatter alongside it. The full Temporal profile already includes
both formatters and also accepts native `Temporal.Duration` objects.

[Test262 results, S31 firmware sizes, and rerun commands](../compatibility/reports/test262-standalone-duration-format.md)
