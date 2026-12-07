#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
    echo 'Usage: scripts/package-release-macos.sh OUTPUT_DIRECTORY' >&2
    exit 2
fi
if [[ "$(uname -s)/$(uname -m)" != Darwin/arm64 ]]; then
    echo 'This release package requires macOS on Apple silicon.' >&2
    exit 1
fi

mkdir -p "$1"
output=$(cd "$1" && pwd)
root=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)
version=$(git -C "$root" show HEAD:quickjs.h |
    sed -n 's/^#define JXSCRIPT_VERSION "\([^"]*\)"$/\1/p')
if [[ ! "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo 'Unable to read the JXScript version from quickjs.h.' >&2
    exit 1
fi
if [[ -n "${GITHUB_REF_NAME:-}" && "${GITHUB_REF_TYPE:-}" == tag &&
      "$GITHUB_REF_NAME" != "jxscript-v$version" ]]; then
    echo "Release tag must match JXScript version $version." >&2
    exit 1
fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
source_name="jxscript-$version"
binary_name="$source_name-macos-arm64"
git -C "$root" archive --format=tar.gz --prefix="$source_name/" \
    -o "$work/$source_name.tar.gz" HEAD
tar -xzf "$work/$source_name.tar.gz" -C "$work"

cd "$work/$source_name"
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release -DQJS_BUILD_EXAMPLES=ON
cmake --build build/release --target qjs_exe run-test262 api-test fib point --parallel
build/release/run-test262 -c tests.conf
build/release/api-test
for cycle in h11 h12 h23 h24; do
    build/release/jxscript tests/mac-hour-cycle.js -AppleLocale "en_US@hours=$cycle"
done

shell=build/release/jxscript
"$shell" --help > "$work/help.txt"
grep -F "JXScript $version" "$work/help.txt"
[[ "$("$shell" examples/hello.js)" == 'Hello World' ]]
[[ "$("$shell" examples/hello_module.js)" == $'Hello World\nfib(10)= 55' ]]
[[ "$("$shell" -m -e 'import { fib } from "./examples/fib_module.js"; console.log(fib(10));')" == 55 ]]
[[ "$("$shell" examples/pi_bigint.js 20)" == '3.14159265358979323846' ]]
[[ "$("$shell" examples/cad-formatting.js)" == $'en-CA: $1,234.50\nfr-CA: 1\302\240234,50\302\240$' ]]
cp examples/test_fib.js examples/test_point.js build/release/
[[ "$("$shell" build/release/test_fib.js)" == $'Hello World\nfib(10)= 55' ]]
"$shell" build/release/test_point.js

mkdir "$work/$binary_name"
cp "$shell" LICENSE LICENSE.unicode "$work/$binary_name/"
cat > "$work/$binary_name/README.txt" <<'README'
JXScript standalone shell for macOS on Apple silicon

From this directory, run ./jxscript --help.
The experimental JIT is disabled in this binary.
Source, documentation, and examples are available at https://github.com/jaxcore/jxscript.
README
tar -czf "$work/$binary_name.tar.gz" -C "$work" "$binary_name"
cd "$work"
shasum -a 256 "$source_name.tar.gz" "$binary_name.tar.gz" > SHA256SUMS
shasum -a 256 -c SHA256SUMS
cp "$source_name.tar.gz" "$binary_name.tar.gz" SHA256SUMS "$output/"
