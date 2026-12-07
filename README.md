# Serial Frame Pipeline

![CI](https://github.com/Cetyon/serial-frame-pipeline/actions/workflows/ci.yml/badge.svg)

> Personal learning project featuring a serial binary protocol frame `0xAA | LEN | payload | CHK` pipeline with threads and communication between processes.

**Status:** `under development`  
**Author:** Jorge Rodríguez Rubio

---

## 1. Requirements

| Component | Version |
| --------- | ------- |
| Ubuntu | 24.04 |
| g++ | 13.3 |
| CMake | >=3.28 |
| C++   | >=20 |

## 2. Installation & build

### 2.1 Repository cloning

```bash
git clone https://github.com/Cetyon/serial-frame-pipeline.git
cd serial-frame-pipeline
```
### 2.2 Repository building

Debug with AddressSanitizer:

```bash
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DSFP_ENABLE_ASAN=ON
cmake --build build-asan
```
Standard Release build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```


## 3. Tests

Tests currently cover:
- Frame parser:
    - Checksum computation.
    - Valid frame.
    - Wrong checksum.
    - Invalid length + parser recovery.
    - Heartbeat (valid and wrong checksum).
    - Two consecutive frames.
    - Split frame.
    - Noise.
- Ring buffer:
    - Buffer empty on creation.
    - Full after `N` pushes.
    - `push()` returns `false` after being full.
    - `pop()` returns `std::nullopt` when the buffer is empty.
    - FIFO order.
    - Buffer order stays after wraparound.

Debug with AddressSanitizer testing:
```bash
ctest --test-dir build-asan --output-on-failure
```

Release testing:
```bash
ctest --test-dir build --output-on-failure
```

## 4. Usage

```bash
./build/frame_app
```

## 5. Protocol

Frames have the following structure:  
- `0xAA`: start byte.
- `LEN`: payload length.
- `payload`: data.
- `CHK`: XOR of LEN and payload.

See the [protocol specification](docs/protocol.md) for the parser state machine and known limitations.

## 6. Ring buffer

`RingBuffer` is a header-only class template implementing a circular buffer with a fixed capacity to store elements pushed by a producer until a consumer uses them. To use it you need to include `serial_frame_pipeline/ring_buffer.hpp` and link `sfp_ring_buffer` in CMake.

See the [ring buffer documentation](docs/ring_buffer.md) for more details.

## 7. Current status & next steps

**Working (Dec 7, 2026)**
- Protocol and state machine are documented.
- FrameParser class to read binary protocol frames `0xAA | LEN | payload | CHK` implemented as a state machine with tests.
- RingBuffer class to store bytes until the parser processes them. It was implemented as a header-only library.
- CI with GitHub Actions: CI builds and tests Release and Debug + AddressSanitizer on every push.
- Stage 1 complete (v0.1.0): frame parser with unit tests and CI.
- Stage 2 complete (v0.2.0): ring buffer with unit tests and CI.

**Future steps**

- Thread-safe queue between two threads (producer/consumer).
- Latency measurement.
- Inter-process communication (IPC) with sockets. 
- Documentation and polish (README with diagram, results). 

