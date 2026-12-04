# jaxcore-js/nrf54/legacy-smoke

QuickJS-NG 0.14.0 now cross-compiles and links for the nRF54LM20B using the already-installed `nrf54l15clean` 1.0.17 board package and ARM GCC 7.2.1. This is a local-only runtime investigation, not a completed Jaxcore Control OS port. No Wi-Fi, HTTP, WebSocket, display, audio or radio is needed by the smoke test. No hardware was flashed or tested.

## Results

The current linked image uses 423,980 bytes of program/data sections and 7,816 bytes of static RAM (ARM ELF size totals; Arduino reports slightly smaller totals using its section filters). These static RAM figures **exclude** the dynamic JavaScript heap and reserved stack. The VM allocation cap is 192 KiB; the linker reserves 32 KiB of CPU stack, of which QuickJS is permitted 16 KiB. The 512 KiB device budget appears sufficient for this small runtime; that is not a measurement of a complete OS with Bluetooth, display, audio and other drivers.

Desktop tests execute the exact local Interface-style script embedded in the firmware example and additionally check JSON, typed arrays, regular expressions, numeric conversion, promise job draining, interruption of an infinite loop, rejection of an oversized allocation, stack overflow and recovery after those exceptions. The plain desktop run peaks at 94,004 bytes in the tracked allocator. **Desktop heap size and timing are not nRF54 measurements.** Sanitizer tests use a larger host-only stack limit because instrumentation increases stack use.

See `build-evidence.json` for ELF size, hash, linked symbols and stack verification. Firmware code logs `LOCAL INTERFACE PASS`, result and peak tracked heap if the smoke test succeeds on hardware. Those messages have been observed on desktop only.

## Port design

- `src/quickjs_nrf54.c`: small OS-independent runtime wrapper, custom accounted allocator, stack limit, execution deadline and bounded promise-job pump.
- `examples/Nrf54Smoke`: Arduino host adapter supplies monotonic `millis()` time and serial logging. It runs from firmware without a filesystem or network.
- `src/vendor`: copied QuickJS-NG engine sources from the same existing 0.14.0 managed component used by S31. `upstream.json` records original hashes. `vendor.patch` records all vendor edits. S31 sources and the installed board package are unchanged.
- Vendor changes disable desktop pthread/Atomics dependencies under `JAXCORE_QJS_EMBEDDED`, provide a monotonic-clock hook, and fix four local integer declarations for this older Newlib toolchain's `int32_t` typedef. No fake platform macro or dummy successful thread implementation is used.
- The embedded profile initializes base objects, eval/compiler, JSON, RegExp, Map/Set, typed arrays and Promise. It omits Date, Proxy, WeakRef, DOMException and the desktop `quickjs-libc` helper module. No RTC/wall-clock time is claimed, and no filesystem/process APIs or workers are exposed. This is a deliberately selected intrinsic profile, not full standard-library parity with S31.
- `jaxcore.interface.definition` in the example is a **smoke-test harness**, not the production Interface SDK. The complete SDK currently initializes display/network adapters and needs a separate local/headless bootstrap before it can be used here.

All VM operations run on a single execution thread. Native event handlers must enqueue events for the owning loop, not call QuickJS from an interrupt. The interrupt handler provides a 250 ms cooperative deadline plus a fallback interrupt-count cap; it is not a hard real-time watchdog and cannot preempt arbitrary blocking native code. The clock adapter uses `millis()` and will need rollover handling for a persistent production runtime. Allocation accounting includes requested block size and our headers, but not every libc heap bookkeeping byte.

## Reproduce

From this directory:

```sh
bash scripts/test-host.sh
bash scripts/build-nrf54.sh
python3 scripts/verify-build.py
```

The build script uses the existing toolchain under `../../../2026-08-20/c/work`. It makes a local copy of the nRF54LM20B linker script with 32 KiB stack reservation; the installed core's 4 KiB default is insufficient for this profile. It builds a XIAO nRF54LM20B target with BLE disabled. That is a CPU/linker feasibility result, **not** validation of the Jaxcore carrier's GPIOs, USB, boot configuration or a Nordic nRF Connect SDK/Zephyr port.

The next useful milestone is an authorized hardware smoke test to measure actual heap, stack high-water mark, execution latency and repeated VM lifetime behavior. Then extract the production Interface bootstrap from the display/network requirements, connect a board-owned system manifest (including orientation), and add local input/display services individually. A Zephyr host adapter can reuse the runtime wrapper, but has not been implemented or built here.

QuickJS vendor code retains its MIT license in `src/vendor/LICENSE`. No private Jaxcore Beep code is included.
