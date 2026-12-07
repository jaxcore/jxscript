"""Regenerate the Intl.Locale and getCanonicalLocales bytecode using the repository qjsc."""
import argparse
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent


def compile_profile(qjsc, scratch, source, name, symbol, defines):
    script = scratch / (name + ".js")
    subprocess.run(["cc", "-Wno-trigraphs", "-E", "-P", "-x", "assembler-with-cpp",
                    *defines, HERE / source, "-o", script], check=True)
    header = scratch / (name + ".h")
    subprocess.run([qjsc, "-C", "-ss", "-N", symbol, "-o", header, script], check=True)
    data = header.read_bytes()
    if symbol == "qjsc_number_format":
        data = data.rstrip() + b"\n"
    if name.endswith(("-list", "-duration")):
        bytecode = data.split(b" = {", 1)[1].lstrip()
        if not bytecode.startswith(b"0x1c,"):
            raise ValueError("List and duration profiles need bytecode v28. Pass --standalone-qjsc "
                             "built with JAXCORE_JS_EXPLICIT_RESOURCE_MANAGEMENT=OFF.")
    (HERE / header.name).write_bytes(data)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("qjsc", help="path to the host qjsc executable")
    parser.add_argument("--standalone-qjsc", help="qjsc built with explicit resource management OFF for portable list and duration profiles")
    args = parser.parse_args()
    standalone_qjsc = args.standalone_qjsc or args.qjsc
    with TemporaryDirectory() as temp:
        scratch = Path(temp)
        compile_profile(args.qjsc, scratch, "canonical-locales.js", "canonical-locales",
                        "qjsc_canonical_locales", [])
        compile_profile(args.qjsc, scratch, "canonical-locales.js", "locale-object",
                        "qjsc_locale_object", ["-DJX_INTL_LOCALE"])
        
        for temporal in (False, True):
            for locale in (False, True):
                name = "number-format" + ("-temporal" if temporal else "") + ("-locale" if locale else "")
                flags = []
                if temporal:
                    flags.append("-DJX_INTL_TEMPORAL")
                if locale:
                    flags.append("-DJX_INTL_LOCALE")
                for suffix, features in (
                    ("", []),
                    ("-plural", ["-DJX_INTL_PLURAL_RULES"]),
                    ("-relative", ["-DJX_INTL_PLURAL_RULES", "-DJX_INTL_RELATIVE_TIME_FORMAT"]),
                ):
                    profile_flags = [*flags, *features]
                    compile_profile(args.qjsc, scratch, "number-format.js", name + suffix,
                                    "qjsc_number_format", profile_flags)
                    # Temporal already includes ListFormat for its duration formatter.
                    if not temporal:
                        compile_profile(standalone_qjsc, scratch, "number-format.js", name + suffix + "-list",
                                        "qjsc_number_format", [*profile_flags, "-DJX_INTL_LIST_FORMAT"])
                        compile_profile(standalone_qjsc, scratch, "number-format.js", name + suffix + "-duration",
                                        "qjsc_number_format", [*profile_flags, "-DJX_INTL_DURATION_FORMAT"])
