# JXScript 0.0.1

JXScript is an embeddable JavaScript engine based on QuickJS-NG and its
Espressif port. This first source release includes the `jxscript` shell,
the C embedding API, and build integrations for ESP32-S31 and nRF54. Browse,
JXDOM, JXWebView, jxnode, and Jaxcore CLI are separate projects outside this
source release.

- The experimental baseline JIT ships in 0.0.1 for macOS on Apple silicon and
  ESP32-S31. It defaults to off. Use `-DJXSCRIPT_ENABLE_JIT=ON` on Apple silicon
  or the `s31-jit` smoke preset on ESP32-S31. [Build and benchmark instructions](../benchmarks/README.md)
- The all-enabled macOS arm64 build passed 53,824 of 53,828 files on the
  December 4, 2026 Test262 revision. The four remaining outcomes are
  documented individually. [Test262 results](../compatibility/STATUS.md#whole-suite-test262-result-for-001)
- Stock S31 Control OS produced an 873,632-byte English/French application image with Temporal
  and JIT disabled. The all-enabled desktop profile with JIT exceeds the
  stock S31 factory partition. [S31 profiles and measurements](../compatibility/STATUS.md#esp32-s31-application-image-size)
- The standalone shell and C embedding API build with CMake. The included
  compatibility reports describe integrations tested in the development
  workspace. [Build instructions](../README.md#build-the-standalone-engine-on-macos)

## Release scope

The release candidate is source-first. The desktop smoke checks, default
regression suite, and optional Intl and Temporal regressions were verified on macOS arm64. The S31 measurements verify cross-compilation and image size. Device
execution, device memory use, and a cross-platform binary release matrix
remain outside those checks.

The source archive includes the [engine license](../LICENSE), [Unicode
license](../LICENSE.unicode), [Apache 2.0 license for the Espressif port](../esp-idf/espressif__quickjs-ng/LICENSE), and [third-party notices in the international formatting sources](../intl/README.md). Test262 and the optional compatibility
checkouts can be obtained separately.

## Build and publish

The [JXScript release workflow](../.github/workflows/jxscript-release.yml)
runs on `master`, through **Run workflow** in GitHub Actions, or when a
`jxscript-v*.*.*` tag is pushed. It builds and tests a clean source extraction
on macOS arm64, then uploads the source archive, the standalone macOS arm64
shell archive, and `SHA256SUMS` as the `jxscript-release` artifact. The shell
uses the default interpreter profile. Linux, Windows, and firmware binaries
are outside this workflow’s verification scope.

To run the same packaging checks locally on Apple silicon:

```sh
scripts/package-release-macos.sh build/release-artifacts
```

Use `jxscript-v0.0.1` for the first release. A tag build creates a draft
GitHub release after the build and checksum checks pass. Review the assets
and release notes in GitHub before publishing. The inherited QuickJS-NG
binary workflow uses `v*.*.*` tags and checks the upstream Meson version.
