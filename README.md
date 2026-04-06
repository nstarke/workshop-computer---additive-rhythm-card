# Additive Rhythm Generator

A Music Thing Modular Workshop Computer program card that generates polyrhythmic drum trigger patterns from an external clock.

Plug in a beat clock and a bar clock. The module counts how many beats fall between bar pulses to detect the time signature, then decomposes that count into additive sub-groups of 2 or 3 beats (Aksak style — e.g. 7 = [2+2+3], 5 = [2+3], 6 = [3+3]). Four drum voices are derived from the shape of those groups and output as trigger pulses.

Every four bars the pattern mutates: triggers are flipped, dropped, or added at random. The Main knob controls how aggressive the mutation is. The X knob thins the pattern by silencing a number of hits each bar.

---

## Connections

| Jack | Direction | Function |
|------|-----------|----------|
| Pulse In 1 | Input | Beat clock — one trigger per beat |
| Pulse In 2 | Input | Bar clock — one trigger per downbeat |
| Pulse Out 1 | Output | Bass drum |
| Pulse Out 2 | Output | Snare |
| CV Out 1 | Output | Hi-hat trigger (+6 V gate) |
| CV Out 2 | Output | Extra percussion trigger (+6 V gate) |
| CV In 1 | Input | Adds to Main knob (bipolar ±6 V) |
| CV In 2 | Input | Adds to X knob (bipolar ±6 V) |

## Controls

| Control | Function |
|---------|----------|
| Main knob | Mutation amount — how many triggers are randomly altered every 4 bars (CCW = none, CW ≈ 7 mutations) |
| X knob | Skip count — how many hits are silenced per bar (CCW = 0, CW = up to 15 hits dropped, heaviest voices first) |

## LED display

```
| ● ● |   Bass drum  |  Snare
| ● ● |   Hi-hat     |  Extra perc
| ● ● |   Beat input |  Bar input
```

LEDs in the top four positions light when the corresponding voice is firing. Bottom LEDs mirror the raw pulse inputs.

---

## Pattern logic

Beats per bar are detected automatically by counting beat pulses between bar pulses. The count is decomposed into sub-groups of 2 or 3 using Aksak rules:

- `n % 3 == 0` → all 3s &nbsp;&nbsp;&nbsp;(6 → [3,3], 9 → [3,3,3])
- `n % 3 == 2` → one 2, rest 3s &nbsp;&nbsp;&nbsp;(5 → [2,3], 8 → [2,3,3])
- `n % 3 == 1` → two 2s, rest 3s &nbsp;&nbsp;&nbsp;(4 → [2,2], 7 → [2,2,3])

From those groups, voices are placed as follows:

| Voice | Rule |
|-------|------|
| Bass drum | First beat of every sub-group |
| Snare | Last beat of every sub-group (not beat 0) |
| Hi-hat | Every beat |
| Extra perc | Middle beat of 3-beat sub-groups only |

---

## Building

### Prerequisites

- [Raspberry Pi Pico SDK](https://github.com/raspberrypi/pico-sdk) (v1.5 or later)
- CMake 3.13+
- ARM GCC toolchain (`arm-none-eabi-gcc`)
- `curl` (for fetching dependencies)

Set the `PICO_SDK_PATH` environment variable to your SDK location before building.

### Build

```bash
make
```

This will:
1. Download `ComputerCard.h` and `pico_sdk_import.cmake` from the [Workshop Computer repo](https://github.com/TomWhitwell/Workshop_Computer) (once only — skipped if already present)
2. Configure and compile the firmware

The output is `build/AdditiveRhythm.uf2`.

Other targets:

```bash
make deps       # download dependencies only
make test       # build and run the host-side unit tests
make clean      # remove build artefacts
make distclean  # remove build artefacts and downloaded dep files
```

---

## Deploying to the Workshop Computer

1. Remove the program card from the Workshop Computer.
2. Hold the **BOOTSEL** button on the card while connecting it to your computer over USB-C. It will appear as a USB mass storage device named `RPI-RP2`.
3. Drag and drop `build/AdditiveRhythm.uf2` onto the `RPI-RP2` drive. The card will reboot automatically.
4. Re-insert the card into the Workshop Computer and press the **Reset** button.

---

## Tests

The rhythm algorithm is extracted into `rhythm_engine.h` — a header-only struct with no hardware dependencies — and covered by a host-side test suite in `tests/`.

```bash
cd tests

make        # configure, build, and run tests
make test   # same as above
make clean  # remove the build directory
```

No Pico SDK or cross-compiler needed; the tests build with a standard C++ compiler.

---

## Project structure

```
additive_rhythm/
├── main.cpp            # ComputerCard wrapper — hardware I/O only
├── rhythm_engine.h     # Pure algorithm — decomposition, patterns, mutation
├── CMakeLists.txt      # Pico SDK build
├── info.yaml           # Card metadata
└── tests/
    ├── test_rhythm.cpp # Unit tests (373 checks)
    ├── CMakeLists.txt  # Host build for tests
    └── Makefile        # make / make test / make clean
```
