#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
cc -O1 -g -DJAXCORE_QJS_EMBEDDED=1 -DQUICKJS_NG_BUILD -Isrc \
 tests/host.c src/quickjs_nrf54.c src/vendor/quickjs.c src/vendor/dtoa.c \
 src/vendor/libregexp.c src/vendor/libunicode.c -lm -o build/host-plain
./build/host-plain
# Instrumentation increases native stack use; keep its limit separate from firmware.
cc -O1 -g -DTEST_STACK_LIMIT=131072 -fsanitize=address,undefined -fno-omit-frame-pointer \
 -DJAXCORE_QJS_EMBEDDED=1 -DQUICKJS_NG_BUILD -Isrc \
 tests/host.c src/quickjs_nrf54.c src/vendor/quickjs.c src/vendor/dtoa.c \
 src/vendor/libregexp.c src/vendor/libunicode.c -lm -o build/host-test
./build/host-test
