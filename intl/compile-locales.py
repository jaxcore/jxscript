"""Compile the verified Browse CLDR JSON ZIP into JXScript locale tables."""
import argparse
import hashlib
import json
import re
import struct
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from relative_time import relative_patterns
from generate import EXTERNAL_FIELDS, STYLES, UNITS, currency_map, currency_names
from generate import currency_symbols, fields, table

ROOT = "jaxcore/locales/"
HERE = Path(__file__).resolve().parent
BUILTIN = {"en", "en-CA"}
SKELETONS = "Gy GyMd GyMMM GyMMMd GyMMMEd Bh Bhm Bhms d E Ed h H hm Hm hms Hms M Md MEd MMM MMMd MMMEd MMMMd ms y yM yMd yMEd yMMM yMMMd yMMMEd yMMMM".split()


def compact(value):
    return json.dumps(value, ensure_ascii=False, separators=(",", ":"))


def pattern(value):
    return re.sub(r"'(?:[^']|'')*'|[bv]+", lambda m: m[0] if m[0][0] == "'" else
                  m[0].replace("b", "a").replace("v", "z"), value)


def clock_cycle(calendar):
    tokens = re.sub(r"'(?:[^']|'')*'", "", calendar["timeFormats"]["short"])
    return {"h": "h12", "K": "h11", "H": "h23", "k": "h24"}[re.search("[hKHk]", tokens)[0]]


def minute(value):
    hour, minutes = map(int, value.split(":"))
    return hour * 60 + minutes


def day_periods(calendar, shared, tag):
    periods = calendar["dayPeriods"]["format"]

    def labels(key):
        return [periods[width].get(key, periods["wide"].get(key, ""))
                for width in ("narrow", "abbreviated", "wide")]

    rules = shared.get(tag, shared.get(tag.split("-")[0], {}))
    exact, ranges = [], []
    for key, rule in rules.items():
        names = labels(key)
        if not names[-1]:
            continue
        if "_at" in rule:
            exact.append([minute(rule["_at"]), names])
        elif "_from" in rule and "_before" in rule:
            ranges.append([minute(rule["_from"]), minute(rule["_before"]), names])
    return {"exact": exact, "ranges": ranges, "ampm": [labels("am"), labels("pm")]}


def number_symbols(numbers):
    system_data = {}
    for key, entry in numbers.items():
        if not key.startswith("symbols-numberSystem-") or "decimal" not in entry:
            continue
        system = key.removeprefix("symbols-numberSystem-")
        result = {name: entry[name] for name in ("decimal", "group", "plusSign", "minusSign",
                  "percentSign", "nan", "infinity", "exponential") if name in entry}
        for kind in ("decimal", "percent", "currency"):
            formats = numbers.get(f"{kind}Formats-numberSystem-{system}", {})
            if "standard" in formats:
                result[kind + "Pattern"] = formats["standard"].split(";")[0]
        formats = numbers.get(f"currencyFormats-numberSystem-{system}", {})
        if "standard" in formats and "accounting" in formats:
            standard = result["currencyPattern"]
            result["accountingParens"] = "1" if formats["accounting"] == f"{standard};({standard})" else ""
        system_data[system] = result
    latin = system_data["latn"]
    return {system: latin | data for system, data in system_data.items()}


def compact_rules(numbers, width):
    formats = numbers["decimalFormats-numberSystem-latn"][width]["decimalFormat"]
    rules = {}
    for key, template in formats.items():
        if not key.endswith("-count-other"):
            continue
        match = re.fullmatch(r"(0+)([^0]+)", template.replace("'.'", "."))
        if not match:
            continue
        zeroes, suffix = match.groups()
        power = len(key.split("-")[0]) - len(zeroes)
        if power < 1 or power in rules:
            continue
        row = [power, suffix]
        singular = formats.get(key.replace("-other", "-one"), template).replace("'.'", ".")
        if singular != template and singular.startswith(zeroes):
            row.append(singular[len(zeroes):])
        rules[power] = row
    return compact([rules[power] for power in sorted(rules)]) if rules else ""


def unit_rows(units, tag):
    keys = {key.partition("-")[2]: key for key in units["long"] if "-" in key}
    names = UNITS + [name for name in ("kilometer-per-hour", "liter-per-kilometer",
        "mile-per-gallon", "meter-per-second", "milliliter-per-second")
        if name in keys]
    data = {"unitNames": "|".join(names)}
    for index, name in enumerate(names):
        rows = []
        few_rows = []
        for width in ("short", "narrow", "long"):
            group = units[width]
            unit = group.get(keys.get(name), {})
            other = unit.get("unitPattern-count-other", "{0} " + name)
            one = unit.get("unitPattern-count-one", other)
            if any(s.count("{0}") != 1 or "|" in s for s in (one, other)) or (
                one.split("{0}")[0] != other.split("{0}")[0]
            ):
                one = other = "{0} " + unit.get("displayName", name).replace("|", " ")
            per = unit.get("perUnitPattern") or group["per"]["compoundUnitPattern"].replace(
                "{1}", one.replace("{0}", "").strip())
            if per.count("{0}") != 1 or "|" in per:
                per = "{0}/" + one.replace("{0}", "").strip()
            rows.extend(s.removeprefix("{0}") for s in (one, other if one != other else "", per))
            if tag == "sr":
                few = unit.get("unitPattern-count-few", other)
                valid = (few.count("{0}") == 1 and "|" not in few and
                         few.split("{0}")[0] == one.split("{0}")[0])
                few_rows.append(few.removeprefix("{0}") if valid and few != other else "")
        data[f"unit{index}"] = "|".join(rows + few_rows)
    return data


def compile_record(locale, supplemental, tag, schema):
    numbers = locale["numbers"]["numbers"]
    calendar = locale["ca-gregorian"]["dates"]["calendars"]["gregorian"]
    currencies = locale["currencies"]["numbers"]["currencies"]
    zones = locale["timeZoneNames"]["dates"]["timeZoneNames"]
    out = fields(numbers, calendar)
    for kind in ("date", "time", "dateTime"):
        for style in STYLES:
            key = kind + style.title()
            out[key] = pattern(out[key])
    joins = calendar.get("dateTimeFormats-atTime", {}).get("standard", {})
    for style in STYLES:
        out["join" + style.title()] = joins.get(style, calendar["dateTimeFormats"][style])
    available = calendar["dateTimeFormats"]["availableFormats"]
    out["skeletons"] = compact({key: pattern(available[key]) for key in SKELETONS if key in available})
    intervals = calendar["dateTimeFormats"]["intervalFormats"]
    out["dateRangeSeparator"] = intervals["intervalFormatFallback"].removeprefix("{0}").removesuffix("{1}")
    for key in schema[schema.index("rangeBh"):schema.index("hourCycle")]:
        variants = {}
        for difference, value in intervals.get(key[5:], {}).items():
            if len(difference) == 1:
                value = pattern(value)
                variants[value] = variants.get(value, "") + difference
        out[key] = compact(variants)
    for width in ("eraNarrow", "eraAbbr", "eraNames"):
        for era in ("0", "1"):
            out[width + era] = calendar["eras"][width][era]

    symbols = number_symbols(numbers)
    latin = symbols["latn"]
    default = numbers["defaultNumberingSystem"]
    groups = latin["decimalPattern"].split(".")[0].split(",")
    primary = len(groups[-1]) if len(groups) > 1 else 3
    secondary = len(groups[-2]) if len(groups) > 2 else primary
    approx = numbers["symbols-numberSystem-latn"]["approximatelySign"]
    number_range = numbers["miscPatterns-numberSystem-latn"]["range"]
    currency_format = numbers["currencyFormats-numberSystem-latn"]
    name_pattern = currency_format["unitPattern-count-other"]
    out.update(latin, defaultDigits=default, numberSymbols=compact(symbols),
               grouping=f'{primary}{secondary}{numbers["minimumGroupingDigits"]}',
               rangeSeparator=number_range.removeprefix("{0}").removesuffix("{1}"),
               approximately=approx, currencyNameSpace=name_pattern.removeprefix("{0}").removesuffix("{1}"),
               compactShort=compact_rules(numbers, "short"), compactLong=compact_rules(numbers, "long"),
               compactCurrency=latin["currencyPattern"])
    out.update(currency_symbols(currencies))
    out["currencyNames"] = currency_map(currency_names({
        code: entry for code, entry in currencies.items() if "displayName" in entry
    }))
    out["currencyNameOverrides"] = "|"
    fractions = supplemental["currencyData"]["currencyData"]["fractions"]
    out["currencyDigits"] = currency_map({code: data["_digits"] for code, data in fractions.items()
                                          if data["_digits"] != "2"})
    out.update(unit_rows(locale["units"]["units"], tag))
    out.update(hourCycle=clock_cycle(calendar), gmtFormat=zones["gmtFormat"],
               gmtZeroFormat=zones["gmtZeroFormat"],
               utcLong=zones["zone"].get("Etc", {}).get("UTC", {}).get("long", {}).get("standard", ""),
               dayPeriodRules=compact(day_periods(calendar, supplemental["dayPeriods"]["dayPeriodRuleSet"], tag)))
    # External records select flexible periods from the full rule set above.
    for key in schema:
        if key.startswith("period") or re.fullmatch(r"unit\d+", key):
            out.setdefault(key, "")
    values = [out[key] for key in schema]
    if tag in ("fr", "fr-CA"):
        # Each French locale is independently installable on the SD card.
        values.append((HERE / "display-names-fr.json").read_text(encoding="utf-8").strip())
    payload = table(values)
    if len(payload) - 1 - 2 * len(values) > 65535:
        raise ValueError(f"Locale string pool exceeds the JXL offset range: {tag}")
    checksum = 2166136261
    for byte in payload:
        checksum = ((checksum ^ byte) * 16777619) & 0xffffffff
    return b"JXL1" + struct.pack("<I", checksum) + payload


def write_member(archive, path, data):
    entry = ZipInfo(ROOT + path)
    entry.create_system = 3
    entry.external_attr = 0o100644 << 16
    archive.writestr(entry, data, compress_type=ZIP_DEFLATED, compresslevel=9)


def build(source, output):
    schema = re.findall(r"^    JS_LOCALE_([a-z][A-Za-z0-9]*)", (HERE / "fields.h").read_text(), re.MULTILINE)
    if tuple(schema[-len(EXTERNAL_FIELDS):]) != EXTERNAL_FIELDS:
        raise ValueError("External locale schema does not match the runtime")
    output.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(source) as inputs, TemporaryDirectory(dir=output.parent) as scratch:
        manifest = json.loads(inputs.read(ROOT + "manifest.json"))
        if (manifest["format"], manifest["version"], manifest["cldrVersion"]) != ("jaxcore-intl-cldr-json", 1, "47.0.0"):
            raise ValueError("Expected the CLDR 47 Browse JSON pack")

        def get(name):
            raw = inputs.read(ROOT + name)
            if hashlib.sha256(raw).hexdigest() != manifest["members"][name]["sha256"]:
                raise ValueError(f"Invalid locale source record: {name}")
            return raw

        temp = Path(scratch) / output.name
        shared = {key: json.loads(get(manifest["shared"][key]))["supplemental"]
                  for key in ("currencyData", "dayPeriods")}
        count = 0
        with ZipFile(temp, "w") as archive:
            for tag, profile in sorted(manifest["locales"].items()):
                if not re.fullmatch("[a-z]{2,8}(?:-[A-Z][a-z]{3})?(?:-[A-Z]{2}|-[0-9]{3})?", tag):
                    raise ValueError(f"Invalid locale tag: {tag}")
                if tag not in ("en", "fr"):
                    fields = json.loads(get(profile["files"]["dateFields"]))["main"][tag]["dates"]["fields"]
                    patterns = compact(relative_patterns(fields)).encode("utf-8")
                    write_member(archive, f"{tag}.jxr", patterns)
                if tag in BUILTIN:
                    continue
                data = {key: json.loads(get(name))["main"][tag] for key, name in profile["files"].items()}
                write_member(archive, f"{tag}.jxl", compile_record(data, shared, tag, schema))
                count += 1
            write_member(archive, "LICENSE-UNICODE.txt", get("LICENSE-UNICODE.txt"))
        temp.replace(output)
    return count


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Browse CLDR 47 JSON pack")
    parser.add_argument("output", type=Path, help="destination ZIP")
    args = parser.parse_args()
    print(f"{args.output}: {build(args.source, args.output)} runtime locale files")
