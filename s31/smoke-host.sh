#!/bin/sh
set -eu
cd "$(dirname "$0")"
source_dir=..
if [ ! -f "$source_dir/quickjs.h" ]; then
    printf '%s\n' 'Build the ESP-IDF project first to download QuickJS-NG.' >&2
    exit 1
fi
mkdir -p build-host
cc -std=gnu11 -O2 -DQUICKJS_NG_BUILD -I "$source_dir" \
    main/main.c host-main.c "$source_dir/quickjs.c" "$source_dir/dtoa.c" \
    "$source_dir/libregexp.c" "$source_dir/libunicode.c" \
    -lm -o build-host/quickjs-smoke
result=$(./build-host/quickjs-smoke)
printf '%s\n' "$result"
test "$result" = 'QuickJS-NG smoke test PASS: expected 42, got 42'
