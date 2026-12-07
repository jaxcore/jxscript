# JXScript 0.0.1

JXScript is an embeddable JavaScript engine based on QuickJS-NG and its
Espressif port. This first source release includes the `jxscript` shell,
the C embedding API, and build integrations for ESP32-S31 and nRF54.

- The experimental baseline JIT ships in 0.0.1 for macOS on Apple silicon and
  ESP32-S31. It defaults to off. Use `-DJXSCRIPT_ENABLE_JIT=ON` on Apple silicon
  or the `s31-jit` smoke preset on ESP32-S31. [Build and benchmark instructions](../benchmarks/README.md)
- The all-enabled macOS arm64 build passed 53,824 of 53,828 files on the
  December 4, 2026 Test262 revision. The four remaining outcomes are
  documented individually. [Test262 results](../compatibility/STATUS.md#whole-suite-test262-result-for-001)
- Stock S31 Control OS produced an 873,664-byte application image with Temporal
  and JIT disabled. The all-enabled desktop profile with JIT exceeds the
  stock S31 factory partition. [S31 profiles and measurements](../compatibility/STATUS.md#esp32-s31-application-image-size)
- The standalone shell and C embedding API build with CMake. The optional
  jxnode and Jaxcore Browse hosts provide their own Node APIs and DOM,
  respectively. [Build instructions](../README.md#build-the-standalone-engine-on-macos)

## Release scope

The release candidate is source-first. The desktop smoke checks, default
regression suite, and optional Intl and Temporal regressions were verified on macOS arm64. The S31 measurements verify cross-compilation and image size. Device
execution, device memory use, and a cross-platform binary release matrix
remain outside those checks.

The source archive includes the [engine license](../LICENSE), [Unicode
license](../LICENSE.unicode), [Apache 2.0 license for the Espressif port](../esp-idf/espressif__quickjs-ng/LICENSE), and [third-party notices in the international formatting sources](../intl/README.md). Test262 and the optional compatibility
checkouts can be obtained separately.

## Publishing

Publish from `master` with `jxscript-v0.0.1` as the first source release tag. The inherited
QuickJS-NG binary workflow uses `v*.*.*` tags and checks the upstream Meson
version. Verify the destination repository, review the source archive and
checksum, and publish the release notes with the source. Enable binary
publishing once the JXScript packaging and platform matrix have been verified.
