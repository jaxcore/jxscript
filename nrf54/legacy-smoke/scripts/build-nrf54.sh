#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
port_root="$PWD"
prior_work="$port_root/../../../2026-08-20/c/work"
core="$prior_work/arduino-data/packages/nrf54l15clean/hardware/nrf54l15clean/1.0.17/cores/nrf54lm20b"
mkdir -p build
# The installed core reserves only 4 KiB stack. Make a local copy with 32 KiB;
# do not modify the installed toolchain or previous projects.
sed 's/__stack_size__ = 4K;/__stack_size__ = 32K;/' "$core/nrf54lm20b_linker_script.ld" > build/nrf54lm20b.ld
"$prior_work/arduino-cli-1.5.1/arduino-cli" compile \
 --config-file "$prior_work/arduino-config/arduino-cli.yaml" \
 --fqbn nrf54l15clean:nrf54l15clean:xiao_nrf54lm20b:clean_ble=off,cpu_freq=128m \
 --library "$port_root" --build-path "$port_root/build/nrf54" \
 --build-property "compiler.ldflags=-T$port_root/build/nrf54lm20b.ld --specs=nano.specs --specs=nosys.specs" \
 "$port_root/examples/Nrf54Smoke" > build/compile.log 2>&1
cat build/compile.log
