"""Extract the compact Emoji 17.0 tables from the pinned QuickJS-NG header."""

import hashlib
from pathlib import Path
import re
import sys

EXPECTED = "5840a921ac11664b505ee37b1219f518fff2a04972fe848b4bdf1e85c5a0bd83"


def main():
    source = Path(sys.argv[1]).read_bytes()
    if hashlib.sha256(source).hexdigest() != EXPECTED:
        raise SystemExit("Expected libunicode-table.h from QuickJS-NG d06a85c")
    text = source.decode()
    properties = [
        "Basic_Emoji1",
        "Basic_Emoji2",
        "RGI_Emoji_Flag_Sequence",
        "Emoji_Keycap_Sequence",
    ]
    tables = [
        re.search(r"static const uint8_t unicode_prop_" + prop
                  + r"_table\[\d+\] = \{.*?\n\};", text, re.S)[0]
        for prop in properties
    ]
    index = text.index("typedef enum {\n    UNICODE_SEQUENCE_PROP_Basic_Emoji,")
    tables.append(text[index:].rstrip())
    header = (
        "/* Unicode Emoji 17.0 sequence data from QuickJS-NG d06a85c.\n"
        " * Reproduce with gen/emoji-sequence-tables.py.\n"
        " * Unicode data terms are in LICENSE.unicode.\n */\n\n"
    )
    Path(sys.argv[2]).write_text(header + "\n\n".join(tables) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
