# JXScript JIT benchmark

From the repository root on Apple silicon, run the paired Release builds and save a baseline.

```sh
python3 benchmarks/jit.py --save build/jit-baseline
```

Run the same command after a JIT change, choosing a new output directory and supplying the original baseline. The report shows same-revision JIT on/off throughput and JIT-on throughput relative to the saved run. A ratio above 1 means higher throughput. Use the same machine, compiler, power settings, and workload revision for historical comparisons.

```sh
python3 benchmarks/jit.py --baseline build/jit-baseline --save build/jit-candidate
```

| Workload | One operation | Result checked |
| --- | --- | ---: |
| `constant-call` | Call a JavaScript function returning a signed-byte constant | 42 |
| `sum-64` | Call a function that sums integers 0 through 63 | 2,016 |
| `property-read` | Read two properties of a captured object and add them | 42 |
| `method-call` | Call `point.total()`, which returns `this.x + this.y` | 42 |
| `latin1-encode` | Encode the Hello World HTTP response header into an array, copy it into a fresh Uint8Array, and check the next byte | 1 |

Each executable times the first batch of one call, warms up with a full batch, then times five full batches with a monotonic clock. Every batch verifies its checksum outside the timed interval. Desktop runs use four fresh processes per mode, reversing the order of the binaries on alternate rounds. Throughput is the median of the 20 warmed samples. First-call time includes entry through the JavaScript batch wrapper and any compilation triggered by that call. At microsecond resolution this value can be zero.

`native/batch` counts successful native entries during a timed batch. The constant-return implementation should enter native code once per operation in `constant-call`. The summation JIT executes up to 64 iterations per native entry. Interrupt polling can split a batch into additional entries. The property-read workload enters native code once per call to load and add two signed integer data fields on an ordinary object. The runner checks native-entry coverage for every timed JIT workload. These are in-process operations per second. HTTP throughput would require a server workload.

## ESP32-S31

Use the [S31 build environment](../s31/README.md#build-on-this-mac). From `s31/`, build both images with the same locale profile and LP RAM reservation.

```sh
cmake --preset s31-benchmark-off
cmake --build --preset s31-benchmark-off --parallel
cmake --preset s31-benchmark-on
cmake --build --preset s31-benchmark-on --parallel
```

From the same directory, set `PORT` to the board’s serial port. Flash and capture the interpreter run, exit the monitor with Ctrl+], then repeat for the JIT build.

```sh
IDF_COMPONENT_MANAGER=0 idf.py -B ../build/s31-benchmark-off -p "$PORT" flash monitor | tee ../build/s31-benchmark-off/serial.log
IDF_COMPONENT_MANAGER=0 idf.py -B ../build/s31-benchmark-on -p "$PORT" flash monitor | tee ../build/s31-benchmark-on/serial.log
```

Each boot prints five `JXBENCH` samples for each workload. Use the same number of complete boots for each mode. From the repository root, summarize the two captures with:

```sh
python3 benchmarks/jit.py --logs build/s31-benchmark-off/serial.log build/s31-benchmark-on/serial.log
```

On S31, each warmed method-call batch makes 32,000 calls, checks a sum of 1,344,000, and expects 32,000 native entries with the JIT enabled. Each warmed `latin1-encode` batch performs 2,000 encodes and checks a rotating byte against the input. It uses the same header and encoding loop as JXNode’s public Buffer benchmark. The firmware supplies its own Uint8Array allocation and copy because it runs the standalone engine. The RV32 loop processes up to 64 code units per native entry. Compare the on/off ratio within each target.

## Mac Latin-1 encoder and HTTP server

Use Release JXNode executables linked against the baseline and candidate JXScript revisions, with the JIT enabled in both. From the adjacent JXNode checkout, run the encoder with each executable and run the HTTP driver with both paths.

```sh
"$before" bench/latin1.cjs
"$after" bench/latin1.cjs
python3 bench/latin1-http.py "$before" "$after"
```

The encoder measures public `Buffer.from(header, 'latin1')` calls per second, including allocation, copying and a sampled output byte per call. The HTTP driver runs a plaintext Hello World handler on loopback. It verifies the response, warms up with 500 requests, then measures 5,000 fresh connections at concurrency 16 using ApacheBench. It reports medians across seven runs per binary and alternates their order.

## S31 HTTP server over Wi-Fi

The `s31-http-off` and `s31-http-on` presets run the same Hello World handler on an ESP32-S31. They use JXNode’s llhttp 9.4.3 callbacks, JavaScript request and response adapter, and Buffer implementation. The listener uses ESP-IDF Wi-Fi and lwIP sockets and accepts up to 16 simultaneous clients. HTTP/1.1 connections persist by default, with a five-second idle timeout. The benchmark explicitly selects close or reuse for each run. These presets use a factory app partition of 1,984 KiB on a 2 MiB flash layout.

Build with the [S31 toolchain](../s31/README.md#build-on-this-mac) and the accompanying JXNode checkout next to JXScript. To use a different checkout, pass `-DJXNODE_SOURCE_DIR=/path/to/jxnode` when configuring. CMake can reuse JXNode’s cached llhttp release or download the pinned archive. For a separate offline copy, pass `-DFETCHCONTENT_SOURCE_DIR_LLHTTP=/path/to/llhttp-release`.

With ESP-IDF activated, run these commands from the `s31/` directory in your JXScript checkout.

```sh
cmake --preset s31-http-off
cmake --build --preset s31-http-off --parallel
cmake --preset s31-http-on
cmake --build --preset s31-http-on --parallel
```

1. Set `PORT` to the board’s serial port. Flash the complete interpreter profile, including its partition table, and open the monitor.

   ```sh
   IDF_COMPONENT_MANAGER=0 idf.py -B ../build/s31-http-off -p "$PORT" flash monitor
   ```

2. Look for `HTTP startup check passed`. Each boot checks the exact response bytes and reuse decision for both close and persistent requests. The JIT build also checks that a warmed request enters native code. Join the board’s `JXScript-S31` Wi-Fi network using the password printed on serial. The password changes after each reset.

3. In another terminal, run the Mac load generator with the URL printed on serial. From the JXNode checkout:

   ```sh
   python3 bench/http1-compare.py --url http://192.168.4.1:8080/ | tee s31-http-off.log
   ```

4. Exit the monitor with Ctrl+], flash `../build/s31-http-on` using the same command, reconnect to Wi-Fi with the new password, and repeat with output saved to `s31-http-on.log`.

The Mac driver compiles the same libcurl HTTP/1.1 client used for the desktop comparison. It runs eight rounds per mode, changing the order of close and reuse. Each sample warms up with 500 requests, then measures 5,000 with 16 concurrent transfers and one outstanding request per socket. It checks every response and requires exactly 5,000 measured TCP connections for close and 16 for reuse. Compare reuse/close medians within each firmware, then JIT-on/JIT-off medians within each connection mode. Keep the Mac and board in the same positions for both runs.
