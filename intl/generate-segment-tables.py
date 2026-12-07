"""Pack libgrapheme 2.0.2's generated Unicode 15 property tables for flash."""
import argparse
import re
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("upstream", type=Path, help="release tree with generated gen/*.h")
args = parser.parse_args()
dest = Path(__file__).resolve().parent / "libgrapheme/gen"

for kind in ("character", "word", "sentence"):
    name = "char" if kind == "character" else kind
    header = (args.upstream / "gen" / (kind + ".h")).read_text()

    def table(level):
        match = re.search(name + r"_break_" + level + r"\[\] = \{([^}]+)", header)
        return [int(x) for x in re.findall(r"\d+", match[1])]

    major, minor = table("major"), table("minor")
    ranges, previous = [], None
    for cp in range(0x110000):
        prop = minor[major[cp >> 8] + (cp & 255)]
        if prop != previous:
            assert prop < 32
            ranges.append((cp << 5) | prop)
            previous = prop
    prefix = header[:header.index("static const")]
    with (dest / (kind + ".h")).open("w") as out:
        out.write("/* Packed by generate-segment-tables.py. */\n" + prefix)
        out.write(f"static const uint32_t {name}_break_ranges[] = {{\n")
        for offset in range(0, len(ranges), 8):
            out.write("    " + ", ".join(hex(x) for x in ranges[offset:offset+8]) + ",\n")
        out.write("};\n")
