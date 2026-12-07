"""Generate ListFormat and digital duration patterns from the CLDR 47 Browse data."""
import argparse
import json
import re
from pathlib import Path
from zipfile import ZipFile

ROOT = "jaxcore/locales/"


def generate(misc, locale_zip):
    package = json.loads((misc / "package.json").read_text())
    if (package["name"], package["version"]) != ("cldr-misc-full", "47.0.0"):
        raise ValueError("Expected cldr-misc-full 47.0.0")
    yield "// CLDR 47 list and digital duration patterns. See LICENSE-UNICODE.txt."
    yield "const listLocalePatterns = {__proto__: null,"
    with ZipFile(locale_zip) as archive:
        manifest = json.loads(archive.read(ROOT + "manifest.json"))
        if manifest["cldrVersion"] != "47.0.0":
            raise ValueError("Expected the CLDR 47 Browse locale pack")
        for locale in sorted(manifest["locales"]):
            data = json.loads((misc / "main" / locale / "listPatterns.json").read_text())
            lists = data["main"][locale]["listPatterns"]
            units = json.loads(archive.read(f"{ROOT}{locale}/units.json"))["main"][locale]["units"]
            clock = units["durationUnit-type-hms"]["durationUnitPattern"]
            match = re.fullmatch(r"(hh?)([^hms]+)mm([^hms]+)ss", clock)
            if not match:
                raise ValueError(f"Unsupported digital duration pattern for {locale}")
            hours, hm, ms = match.groups()
            row = {"clock": [len(hours), hm, ms]}
            for style, key in (("conjunction", "standard"), ("disjunction", "or"), ("unit", "unit")):
                row[style] = []
                for suffix in ("", "-short", "-narrow"):
                    patterns = lists[f"listPattern-type-{key}{suffix}"]
                    separators = []
                    for kind in ("2", "start", "middle", "end"):
                        match = re.fullmatch(r"\{0\}([^{}]*)\{1\}", patterns[kind])
                        if not match:
                            raise ValueError(f"Unsupported list pattern for {locale}: {key}{suffix}.{kind}")
                        separators.append(match[1])
                    row[style].append(separators)
            yield f"    {json.dumps(locale)}: {json.dumps(row, ensure_ascii=False)},"
    yield "};"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("misc", type=Path, help="extracted CLDR misc package")
    parser.add_argument("locale_zip", type=Path, help="Browse CLDR JSON pack")
    args = parser.parse_args()
    print("\n".join(generate(args.misc, args.locale_zip)))
