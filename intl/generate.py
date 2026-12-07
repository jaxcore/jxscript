"""Generate built-in Gregorian/Latin-digit data from cldr-json 47.0.0."""
import argparse
import hashlib
import json
import re
import struct
from pathlib import Path
from urllib.request import urlopen

HERE = Path(__file__).resolve().parent
RELEASE = "47.0.0"
STYLES = ("full", "long", "medium", "short")
EXTERNAL_FIELDS = ("hourCycle", "gmtFormat", "gmtZeroFormat", "utcLong", "numberSymbols", "dayPeriodRules")


def compact_patterns(numbers, width):
    decimal = numbers["decimalFormats-numberSystem-latn"][width]["decimalFormat"]
    # For these locales each new divisor starts with a single zero. Subsequent
    # orders reuse it with a wider coefficient. A bare "0" disables scaling.
    rules = []
    for magnitude in sorted(int(k.split("-")[0]) for k in decimal if k.endswith("-count-other")):
        order = len(str(magnitude)) - 1
        key = str(magnitude) + "-count-"
        other = decimal[key + "other"].replace("'.'", ".")
        if other == "0":
            continue
        zeros, label = re.fullmatch(r"(0+)(.+)", other).groups()
        divisor = order - len(zeros) + 1
        if len(zeros) > 1:
            assert rules[-1][:2] == [divisor, label]
            continue
        rule = [divisor, label]
        one = decimal.get(key + "one", decimal[key + "other"]).replace("'.'", ".")
        if one != other:
            assert one.startswith("0")
            rule.append(one[1:])
        rules.append(rule)
    return json.dumps(rules, ensure_ascii=False, separators=(",", ":"))


def grouping_fields(numbers):
    symbols = numbers["symbols-numberSystem-latn"]
    pattern = numbers["decimalFormats-numberSystem-latn"]["standard"]
    groups = pattern.split(".")[0].split(",")
    primary = len(groups[-1])
    secondary = len(groups[-2]) if len(groups) > 2 else primary
    minimum = int(numbers["minimumGroupingDigits"])
    assert len(groups) >= 2 and all(1 <= n <= 9 for n in (primary, secondary, minimum))
    range_pattern = numbers["miscPatterns-numberSystem-latn"]["range"]
    assert range_pattern.startswith("{0}") and range_pattern.endswith("{1}")
    return {"rangeSeparator": range_pattern[3:-3], "approximately": symbols["approximatelySign"],
            "defaultDigits": numbers["defaultNumberingSystem"], "group": symbols["group"], "decimal": symbols["decimal"],
            "grouping": f"{primary}{secondary}{minimum}"}


def fields(numbers, calendar):
    out = {}
    for key in ("decimal", "group", "percentSign", "plusSign", "minusSign", "nan", "infinity"):
        out[key] = numbers["symbols-numberSystem-latn"][key]
    for kind in ("decimal", "percent", "currency"):
        out[kind + "Pattern"] = numbers[kind + "Formats-numberSystem-latn"]["standard"]
    for kind in ("date", "time", "dateTime"):
        for style in STYLES:
            out[kind + style.title()] = calendar[kind + "Formats"][style]
    for kind, keys in (("months", list(map(str, range(1, 13)))), ("days", "sun mon tue wed thu fri sat".split())):
        for width in ("wide", "abbreviated", "narrow"):
            for i, key in enumerate(keys):
                out[kind + width.title() + str(i)] = calendar[kind]["format"][width][key]
    for key in ("am", "pm"):
        out[key] = calendar["dayPeriods"]["format"]["wide"][key]
    return out


# ECMA-402 sanctioned simple units. Dedicated CLDR compound patterns take
# precedence over the language's general "per" pattern.
UNITS = """acre bit byte celsius centimeter day degree fahrenheit fluid-ounce foot
gallon gigabit gigabyte gram hectare hour inch kilobit kilobyte kilogram kilometer
liter megabit megabyte meter microsecond mile mile-scandinavian milliliter millimeter
millisecond minute month nanosecond ounce percent petabyte pound second stone terabit
terabyte week yard year""".split()


def unit_fields(units):
    keys = {k.partition("-")[2]: k for k in units["long"] if "-" in k}
    compounds = sorted(name for name in keys if "-per-" in name and
                       all(part in UNITS for part in name.split("-per-")))
    names = UNITS + compounds
    out = {"unitNames": "|".join(names)}
    for index, name in enumerate(names):
        widths = []
        for width in ("short", "narrow", "long"):
            group = units[width]
            entry = group[keys[name]]
            other = entry["unitPattern-count-other"]
            one = entry.get("unitPattern-count-one", other)
            assert one.partition("{0}")[0] == other.partition("{0}")[0]
            per = entry.get("perUnitPattern")
            if per is None:
                denominator = one.replace("{0}", "").strip()
                per = group["per"]["compoundUnitPattern"].replace("{1}", denominator)
            # Omit a leading placeholder in the common suffix-only case.
            for pattern in (one, other, per):
                assert pattern.count("{0}") == 1 and "|" not in pattern
            widths.extend(pattern.removeprefix("{0}") for pattern in (one, other if other != one else "", per))
        out["unit" + str(index)] = "|".join(widths)
    return out


def currency_names(currencies):
    # Store the common prefix and suffix once (e.g. dollar[s] des États-Unis).
    result = {}
    for code, entry in currencies.items():
        other = entry.get("displayName-count-other", entry["displayName"])
        one = entry.get("displayName-count-one", other)
        assert not any(c in one + other for c in "|^")
        if one == other:
            result[code] = one
            continue
        start = 0
        while start < min(len(one), len(other)) and one[start] == other[start]:
            start += 1
        end = 0
        while end < min(len(one), len(other)) - start and one[-1-end] == other[-1-end]:
            end += 1
        result[code] = "^".join((one[:start], one[start:len(one)-end],
                                 other[start:len(other)-end], one[len(one)-end:]))
    return result


def currency_map(entries):
    return "|" + "".join(code + "=" + value + "|" for code, value in sorted(entries.items()))


def currency_symbols(currencies):
    # Currency codes are ASCII. Only four additional letter endings occur in the
    # current CLDR symbols, so avoid embedding a Unicode regexp in the bytecode.
    endings = {s[-1] for entry in currencies.values() for key, s in entry.items()
               if key in ("symbol", "symbol-alt-narrow") and s[-1].isalpha() and not s[-1].isascii()}
    return {
        "currencyLetterEndings": "".join(sorted(endings)),
        "currencySymbols": currency_map({c: e["symbol"] for c, e in currencies.items()
                                         if e.get("symbol", c) != c}),
        "currencyNarrow": currency_map({c: e["symbol-alt-narrow"] for c, e in currencies.items()
                                        if "symbol-alt-narrow" in e and e["symbol-alt-narrow"] != e.get("symbol", c)})
    }


def currency_patterns(numbers):
    formats = numbers["currencyFormats-numberSystem-latn"]
    standard = formats["standard"]
    assert formats["accounting"] in (standard, standard + ";(" + standard + ")")
    name = formats["unitPattern-count-other"]
    assert name in ("{0}{1}", "{0} {1}") and formats.get("unitPattern-count-one", name) == name
    return {"currencyPattern": standard, "accountingParens": "1" if ";" in formats["accounting"] else "",
            "currencyNameSpace": name[3:-3]}


def table(values, parent=None):
    # Base records have 16-bit little-endian string offsets. Regional records
    # contain a field number and offset for each difference from the parent.
    keys = [i for i, v in enumerate(values) if parent is None or v != parent[i]]
    pool, offsets, index = bytearray(), {}, bytearray()
    for i in keys:
        value = values[i]
        if value not in offsets:
            offsets[value] = len(pool)
            pool += value.encode("utf-8") + b'\0'
        if parent is not None:
            index.append(i)
        index += struct.pack("<H", offsets[value])
    return bytes([len(keys)]) + index + pool


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, required=True)
    args = parser.parse_args()
    args.cache.mkdir(parents=True, exist_ok=True)
    checksums = json.loads((HERE / "inputs.json").read_text())
    root = f"https://raw.githubusercontent.com/unicode-org/cldr-json/{RELEASE}/cldr-json"

    def load(name, url):
        path = args.cache / name
        if path.exists():
            data = path.read_bytes()
        else:
            with urlopen(url, timeout=60) as response:
                data = response.read()
        if hashlib.sha256(data).hexdigest() != checksums[name]:
            raise ValueError("Unexpected CLDR input: " + name)
        if not path.exists():
            path.write_bytes(data)
        return json.loads(data)

    periods = load("dayPeriods.json", root + "/cldr-core/supplemental/dayPeriods.json")
    period_rules = periods["supplemental"]["dayPeriodRuleSet"]
    fractions = load("currencyData.json", root + "/cldr-core/supplemental/currencyData.json")["supplemental"]["currencyData"]["fractions"]
    header = ["/* Generated by intl/generate.py from CLDR " + RELEASE + ". */"]
    aliases = load("aliases.json", root + "/cldr-core/supplemental/aliases.json")
    territories = aliases["supplemental"]["metadata"]["alias"]["territoryAlias"]
    # English and French use the default successor for split territories.
    regions = ["|" + code + ":" + info["_replacement"].split()[0]
               for code, info in sorted(territories.items()) if len(code) == 2 or code.isdigit()]
    header.extend(["#if JX_INTL_LEVEL", "static const char jx_region_aliases[] =",
                   *['    "' + "".join(regions[i:i+12]) + '"' for i in range(0,len(regions),12)],
                   '    "|";', "#endif"])
    schema = None
    for lang in ("en", "fr"):
        header.append("#if JX_INTL_LEVEL >= 1" if lang == "en" else "#if JX_INTL_FR || JX_INTL_FR_CA")
        parent = None
        for tag in (lang, lang + "-CA"):
            parts = []
            for pkg, file in (("numbers", "numbers"), ("dates", "ca-gregorian"), ("numbers", "currencies")):
                url = f"{root}/cldr-{pkg}-full/main/{tag}/{file}.json"
                parts.append(load(tag + "-" + file + ".json", url)["main"][tag])
            record = fields(parts[0]["numbers"], parts[1]["dates"]["calendars"]["gregorian"])
            currencies = parts[2]["numbers"]["currencies"]
            record.update(currency_symbols(currencies))
            record["currencyDigits"] = "|" + "".join(code + "=" + data["_digits"] + "|"
                for code, data in sorted(fractions.items()) if data["_digits"] != "2")
            calendar = parts[1]["dates"]["calendars"]["gregorian"]
            formats = calendar["dateTimeFormats"]["availableFormats"]
            skeletons = "Gy GyMd GyMMM GyMMMd GyMMMEd Bh Bhm Bhms d E Ed h H hm Hm hms Hms M Md MEd MMM MMMd MMMEd MMMMd ms y yM yMd yMEd yMMM yMMMd yMMMEd yMMMM"
            record["skeletons"] = json.dumps({k: formats[k] for k in skeletons.split()}, ensure_ascii=False, separators=(",", ":"))
            for style in STYLES:
                record["join" + style.title()] = calendar["dateTimeFormats-atTime"]["standard"][style]
            units = load(tag + "-units.json", f"{root}/cldr-units-full/main/{tag}/units.json")
            record.update(unit_fields(units["main"][tag]["units"]))
            names = currency_names(currencies)
            if tag == lang:
                base_names = names
            record["currencyNames"] = currency_map(base_names)
            record["currencyNameOverrides"] = currency_map({k: v for k, v in names.items()
                                                            if base_names.get(k) != v})
            assert set(base_names) <= set(names)
            name_pattern = parts[0]["numbers"]["currencyFormats-numberSystem-latn"]
            for form in ("one", "other"):
                assert name_pattern.get("unitPattern-count-" + form, "{0} {1}") == "{0} {1}"
            record.update(grouping_fields(parts[0]["numbers"]))
            record.update(compactShort="", compactLong="", compactCurrency="")
            record.update(currency_patterns(parts[0]["numbers"]))
            rules = period_rules.get(tag, period_rules[lang])
            keys = ("morning1", "afternoon1", "evening1", "night1", "noon")
            hours = [""] * 24
            for i, key in enumerate(keys[:-1]):
                start, end = (rules[key][k] for k in ("_from", "_before"))
                assert start.endswith(":00") and end.endswith(":00")
                for hour in range(int(start[:2]), int(end[:2])):
                    hours[hour] = str(i)
            assert all(hours) and rules["noon"]["_at"] == "12:00"
            record["periodHours"] = "".join(hours)
            for width in ("narrow", "abbreviated", "wide"):
                for i,key in enumerate(keys):
                    record[f"period{width}{i}"] = calendar["dayPeriods"]["format"][width][key]
            for width in ("eraNarrow", "eraAbbr", "eraNames"):
                for side in ("0", "1"):
                    record[width + side] = calendar["eras"][width][side]
            intervals = calendar["dateTimeFormats"]["intervalFormats"]
            record["dateRangeSeparator"] = intervals["intervalFormatFallback"].removeprefix("{0}").removesuffix("{1}")
            for skeleton in sorted(intervals.keys() - {"intervalFormatFallback"}):
                # Several differing fields often select exactly the same pattern.
                by_pattern = {}
                for diff, pattern in intervals[skeleton].items():
                    if len(diff) == 1:
                        by_pattern[pattern] = by_pattern.get(pattern, "") + diff
                record["range" + skeleton] = json.dumps(
                    {v: k for k, v in by_pattern.items()}, ensure_ascii=False, separators=(",", ":"))
            if tag == "en":
                english = record
            if schema is None:
                schema = list(record)
            assert list(record) == schema
            values = list(record.values())
            packed = table(values, parent)
            if tag == "fr-CA":
                header.extend(["#endif", "#if JX_INTL_FR_CA"])
            header.append("static const uint8_t jx_data_" + tag.replace("-", "_") + "[] = {")
            for start in range(0, len(packed), 16):
                header.append("    " + ", ".join(map(str, packed[start:start+16])) + ",")
            header.append("};")
            parent = values
        header.append("#endif")
    # Grouping-only NumberFormat profiles inherit the English record. Group
    # identical overrides so related locales share a single flash record.
    header.append("#if JX_INTL_LEVEL")
    overrides = {}
    for tag in ("en-IN", "hi", "bn", "de", "tr", "vi", "es", "pt-PT", "ja", "ko", "zh-Hant"):
        name = tag.replace("-", "_")
        numbers = load(tag + "-numbers.json", f"{root}/cldr-numbers-full/main/{tag}/numbers.json")
        numbers = numbers["main"][tag]["numbers"]
        values = english | grouping_fields(numbers)
        if tag in ("en-IN", "de", "ja", "ko", "zh-Hant"):
            values.update(nan=numbers["symbols-numberSystem-latn"]["nan"],
                          compactShort=compact_patterns(numbers, "short"),
                          compactLong=compact_patterns(numbers, "long"),
                          compactCurrency=numbers["currencyFormats-numberSystem-latn"]["standard"])
        if tag in ("de", "ja", "ko", "zh-Hant", "pt-PT"):
            path = f"{root}/cldr-numbers-full/main/{tag}/currencies.json"
            currencies = load(tag + "-currencies.json", path)["main"][tag]["numbers"]["currencies"]
            values.update(currency_patterns(numbers), **currency_symbols(currencies))
            # Keep the regional names in flash for local and commonly compared currencies.
            codes = "EUR CHF USD JPY KRW KPW TWD HKD MOP CNY BRL AOA MZN CVE STN XOF XAF".split()
            values["currencyNameOverrides"] = currency_map(currency_names({c: currencies[c] for c in codes}))
        if tag in ("de", "ja", "ko", "zh-Hant"):
            units = load(tag + "-units.json", f"{root}/cldr-units-full/main/{tag}/units.json")
            patterns = unit_fields(units["main"][tag]["units"])
            assert patterns["unitNames"] == english["unitNames"]
            values.update(patterns, percentPattern=numbers["percentFormats-numberSystem-latn"]["standard"])
        packed = table(list(values.values()), list(english.values()))
        if packed in overrides:
            header.append(f"#define jx_group_{name} jx_group_{overrides[packed]}")
        else:
            header.append(f"static const uint8_t jx_group_{name}[] = {{" + ", ".join(map(str, packed)) + "};")
            overrides[packed] = name
    header.append("#endif")
    (HERE / "data.inc").write_text("\n".join(header) + "\n")
    (HERE / "fields.h").write_text("/* Generated field order for version 1 locale records. */\n#pragma once\ntypedef enum {\n"
        + "".join("    JS_LOCALE_" + key + ",\n" for key in schema)
        + "    JS_LOCALE_FIELD_COUNT,\n    JS_LOCALE_" + EXTERNAL_FIELDS[0] + " = JS_LOCALE_FIELD_COUNT,\n"
        + "".join("    JS_LOCALE_" + key + ",\n" for key in EXTERNAL_FIELDS[1:])
        + "    JS_LOCALE_EXTERNAL_FIELD_COUNT\n} JSLocaleField;\n")


if __name__ == "__main__":
    main()
