"""Run a paired desktop benchmark, or summarize two S31 serial captures."""
import argparse
import hashlib
import json
import platform
from datetime import datetime, timezone
from pathlib import Path
from statistics import median
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
CASES = ("constant-call", "sum-64", "property-read", "method-call", "latin1-encode")


def build(mode):
    directory = ROOT / "build" / ("benchmark-jit-" + mode)
    subprocess.run(["cmake", "-S", str(ROOT), "-B", str(directory),
                    "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_OSX_ARCHITECTURES=arm64",
                    "-DJXSCRIPT_ENABLE_JIT=" + mode.upper()], check=True)
    subprocess.run(["cmake", "--build", str(directory), "--config", "Release",
                    "--target", "jit-benchmark", "--parallel"], check=True)
    return directory / "jit-benchmark"


def samples(log, expected_mode, historical=False):
    rows = {name: [] for name in CASES}
    target = None
    for line in log.splitlines():
        if "JXBENCH " not in line:
            continue
        device, mode, case, trial, count, elapsed, first, entries = line.split("JXBENCH ", 1)[1].split()
        trial, count, elapsed, first, entries = map(int, (trial, count, elapsed, first, entries))
        if (mode != expected_mode or case not in rows or device not in ("s31", "desktop")
                or target not in (None, device) or count <= 0 or elapsed <= 0
                or trial != len(rows[case]) % 5 or first < 0 or entries < 0
                or (mode == "off" and entries) or (mode == "on" and case == "constant-call" and entries < count)):
            raise ValueError("unexpected benchmark sample: " + line)
        target = device
        rows[case].append((count, elapsed, first, entries))
    if historical:
        for case in ("latin1-encode", "method-call"):
            if rows[case]:
                break
            rows.pop(case)
    lengths = {len(group) for group in rows.values()}
    if len(lengths) != 1 or not rows[CASES[0]] or len(rows[CASES[0]]) % 5:
        raise ValueError("incomplete benchmark capture")
    return target, rows


def throughput(group):
    return median(count * 1e6 / elapsed for count, elapsed, _, _ in group)


def report(logs, baseline=None, historical=False):
    device, off = samples(logs["off"], "off", historical)
    other, on = samples(logs["on"], "on", historical)
    if device != other:
        raise ValueError("captures must come from the same target")
    if off.keys() != on.keys():
        raise ValueError("captures must contain the same workloads")
    previous = None
    if baseline:
        old_device, previous = samples((baseline / "on.log").read_text(), "on", historical=True)
        if old_device != device:
            raise ValueError("baseline comes from a different target")
    print(f"\n{device} | median warmed operations/sec | {len(off[CASES[0]])} samples per mode")
    history = "  on/previous-on" if previous else ""
    print(f"{'workload':16} {'JIT off':>12} {'JIT on':>12} {'on/off':>8} {'native/batch':>13} {'first us off/on':>17}{history}")
    for case in on:
        a, b = off[case], on[case]
        if [r[0] for r in a] != [r[0] for r in b]:
            raise ValueError("batch sizes or sample counts differ: " + case)
        rates = [throughput(group) for group in (a, b)]
        comparison = ""
        if previous and case in previous:
            if {r[0] for r in previous[case]} != {r[0] for r in b}:
                raise ValueError("baseline batch size differs: " + case)
            comparison = f" {rates[1] / throughput(previous[case]):15.3f}x"
        cold = [median(row[2] for row in group[::5]) for group in (a, b)]
        print(f"{case:16} {rates[0]:12,.0f} {rates[1]:12,.0f} {rates[1]/rates[0]:7.3f}x"
              f" {median(r[3] for r in b):13,.0f} {cold[0]:8g}/{cold[1]:g}{comparison}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--logs", nargs=2, type=Path, metavar=("OFF", "ON"))
    parser.add_argument("--save", type=Path, help="directory for raw desktop samples")
    parser.add_argument("--baseline", type=Path, help="compare JIT throughput with a previous --save directory")
    args = parser.parse_args()
    if args.save and args.baseline and args.save.resolve() == args.baseline.resolve():
        parser.error("--save needs a separate directory from --baseline")
    modes = ("off", "on")
    if args.logs:
        report({mode: path.read_text() for mode, path in zip(modes, args.logs)}, args.baseline, historical=True)
        return
    binaries = {mode: build(mode) for mode in modes}
    logs = dict.fromkeys(modes, "")
    for round_index in range(4):
        for mode in (modes if round_index % 2 == 0 else reversed(modes)):
            logs[mode] += subprocess.check_output([binaries[mode]], text=True)
    if args.save:
        args.save.mkdir(parents=True, exist_ok=True)
        for mode in modes:
            (args.save / (mode + ".log")).write_text(logs[mode])
        metadata = {
            "utc": datetime.now(timezone.utc).isoformat(),
            "platform": platform.platform(),
            "machine": platform.machine(),
            "revision": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
            "working_tree": subprocess.check_output(["git", "status", "--short"], cwd=ROOT, text=True).splitlines(),
            "binary_sha256": {mode: hashlib.sha256(path.read_bytes()).hexdigest() for mode, path in binaries.items()},
        }
        (args.save / "metadata.json").write_text(json.dumps(metadata, indent=2) + "\n")
    report(logs, args.baseline)


if __name__ == "__main__":
    try:
        main()
    except ValueError as exc:
        sys.exit(str(exc))
