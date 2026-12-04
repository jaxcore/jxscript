"""Build the engine smoke test for the host or XIAO nRF54LM20B."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess

port = Path(__file__).resolve().parent
root = port.parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("target", choices=["host", "firmware"])
parser.add_argument("--cli", default="arduino-cli")
parser.add_argument("--config", type=Path)
parser.add_argument("--with-io", action="store_true",
                    help="also exercise the sibling Jaxcore Libraries GPIO binding")
args = parser.parse_args()
out = root / "build" / "nrf54" / args.target
if args.with_io:
    out = out / "with-io"
library = out / "JaxcoreJS"
src = library / "src"
# Recreate the generated source tree so Arduino never compiles stale bindings.
if src.exists():
    shutil.rmtree(src)
src.mkdir(parents=True)

# Stage only the engine. Arduino would otherwise compile desktop CLI tools.
engine = ["quickjs.c", "dtoa.c", "libregexp.c", "libunicode.c"]
for path in [*(root / f for f in engine), *root.glob("*.h"),
             *root.glob("*.inc"), port / "smoke.c", port / "jaxcore_smoke.h"]:
    shutil.copyfile(path, src / path.name)

intl = src / "intl"
intl.mkdir()
for path in [*(root / "intl").glob("*.h"), *(root / "intl").glob("*.inc")]:
    shutil.copyfile(path, intl / path.name)
for name in ("console.c", "console.h"):
    shutil.copyfile(port / name, src / name)

io_sources = []
if args.with_io:
    patch = root.parent / "jaxcore-libraries/io/native"
    for name in ("patch-browser.c", "patch-browser.h"):
        shutil.copyfile(patch / name, src / name)
    globals_dir = src.parent.parent.parent / "jaxcore-libraries/runtime/native"
    globals_dir.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(root.parent / "jaxcore-libraries/runtime/native/globals.h", globals_dir / "globals.h")
    if args.target == "firmware":
        shutil.copyfile(port / "io-arduino.cpp", src / "io-arduino.cpp")
    else:
        for name in ("patch-simulator.h", "patch-simulator.c"):
            shutil.copyfile(patch / name, src / name)
        io_sources = [src / "patch-browser.c", src / "patch-simulator.c"]
(src / "smoke_config.h").write_text(f"#define JX_SMOKE_IO {int(args.with_io)}\n")

tests = [root / "tests" / f"test_jaxcore_{name}.js"
         for name in ("buffer", "call_diagnostic", "class_stack")]
tests.append(port / "interface-smoke.js")
with (src / "smoke_sources.h").open("w") as header:
    header.write("static const struct { const char *name, *source; } scripts[] = {\n")
    for test in tests:
        header.write('    {"' + test.name + '",\n')
        for line in test.read_text().splitlines(keepends=True):
            header.write("        " + json.dumps(line, ensure_ascii=False) + "\n")
        header.write("    },\n")
    header.write("};\n")

if args.target == "host":
    exe = out / "host-smoke"
    subprocess.run(["cc", "-O1", "-DJAXCORE_NRF54", "-I", src, port / "host.c",
                    src / "smoke.c", src / "console.c", *io_sources, *(src / f for f in engine), "-lm", "-o", exe],
                   check=True)
    subprocess.run([exe], check=True)
else:
    cli = [args.cli]
    if args.config:
        cli.extend(["--config-file", args.config])
    config = json.loads(subprocess.check_output([*cli, "config", "dump", "--json"]))
    data = Path(config["config"]["directories"]["data"])
    package = data / "packages/nrf54l15clean/hardware/nrf54l15clean/1.0.17"
    original = package / "cores/nrf54lm20b/nrf54lm20b_linker_script.ld"
    linker = out / "nrf54lm20b.ld"
    template = original.read_text()
    if template.count("__stack_size__ = 4K;") != 1:
        raise SystemExit(f"Unrecognized stack reservation in {original}")
    linker.write_text(template.replace("__stack_size__ = 4K;", "__stack_size__ = 32K;"))
    (library / "library.properties").write_text(
        "name=JaxcoreJS\nversion=0.1.0\nauthor=Jaxcore\nmaintainer=Jaxcore\n"
        "sentence=Jaxcore JS engine smoke build.\nparagraph=Local board test.\n"
        "category=Other\narchitectures=nrf54l15clean\nincludes=jaxcore_smoke.h\n")
    subprocess.run([*cli, "compile", "--fqbn",
                    "nrf54l15clean:nrf54l15clean:xiao_nrf54lm20b:clean_ble=off,cpu_freq=128m",
                    "--library", library, "--build-path", out / "image",
                    "--build-property", f'compiler.ldflags=-T "{linker}" --specs=nano.specs --specs=nosys.specs',
                    port / "JaxcoreJsSmoke"], check=True)
