# Build and check

`make` lists every target; `make check` is what CI runs, all of it, `make avr` among it. Beyond
the template's targets:

```bash
make avr                      # every example for the Uno, in simavr, against simulator/Expected/
make boards                   # every example for the Uno R4, the Pico and the ESP32; BOARDS="esp32"
build/host/DocuPictures --write docs/wiring   # draws docs/wiring/ again after a change that moves a dot
tools/wokwi.py EXAMPLE        # an example for Wokwi, see wokwi.toml
```

Compile every example after a change to the library, not just the one that uses the change:
the examples are the only code that instantiates the class with the real AVR toolchain.
`make examples` compiles each in the four variants of `tools/project.sh`, bit banging, SPI,
with `MAXMATRIX_DEV_ERROR_DETECT` and `portable`, through `digitalWrite()`, and fails on a warning in this repository; warnings from the
Arduino core are ignored.
## Tests

`make tests` configures into `build/host`, builds the library four times, with bit banging,
with SPI, with `MAXMATRIX_DEV_ERROR_DETECT` on and `portable`, bit banging through
`digitalWrite()`, and runs the same tests on each through `ctest`, each test under a `bitbang/unit/`,
`spi/unit/`, `det/unit/` or `portable/unit/` prefix; the simulators are built for the first two only.
The tests of a variant are one program per level, built by `add_host_tests()`, which finds a new test
file by itself; `make unit` runs those labelled `unit` alone. `VARIANT/unit/shuffled` runs the whole
program twice in a random order, which shows a test that passes only after another. What runs a whole
program from outside, the simulators and `wiring/pictures`, is labelled `component`, and the coverage
leaves it out: what the library does has to be reached by a unit test. In `det/`,
`MaxMatrixTestSupport.cpp` defines `ReportError()` itself and records into `reports`, which stays
empty in the other three, so that a test expects reports in every variant. The library's own report is
tested by `MaxMatrixErrorReportTest` in a program of its own without that support, the only one that
defines `MAXMATRIX_TEST_DEFAULT_REPORT`, without which the file is empty. Its tests lie under `det/report/`,
not `det/unit/`: the sanitizers leave out a single test under a level's prefix, as they run the
program of the level as a whole, which this one has not. The library and the mock are built as `gnu++11`, like `avr-gcc` builds a sketch;
only the tests are C++17, which GoogleTest needs. A test that loops over the orientations and
module types is a `TEST_P` instead. The mock follows the pins as the chain sees them, given by `mock::Reset()`:
a falling chip select starts a frame, a rising clock takes the level of data in as a bit, and a
rising chip select latches the frame, as SimulatorAvr does for the real binary. It records every
frame in `mock::last_frame` and counts in `mock::errors` a bit or an SPI byte outside a frame or
an SPI transaction, a frame that ends within a byte, and a port written with the interrupts on;
every library test ends by checking that there are none and that the interrupts are on again.

Every bit and every rising chip select also drive `mock::chain`, a model of the MAX7219 chain
(`test/model/Max7219.h`): it shifts like the hardware and each chip latches its register on the
rising edge, so a frame that is too short or a wrong address shows on the model's LEDs.
`Display()` in the tests reads them back laid out like `matrix_buffer_`, and every library test
ends by checking that they agree with the buffer, which the fixture owns and hands to its
`Matrix`, as a sketch may. A test of what is lit asks the model, not the buffer. The
model has its own tests against the datasheet, `Max7219Test`, which run in every variant.

`mock::chain.IsLit()` goes one step further, to the LEDs as the viewer sees them: given one of
the eight module wirings MD_MAX72XX names (`DR0CR0RR0` to `DR1CR1RR1`, `FC16`, `GENERIC`, …)
and whether the board is mounted upside down. `PanelModuleTest` pins that every module
type shows the picture upright on the wiring of its name, and the named four on the wirings
MD_MAX72XX gives those names; the README's table says the same and changes with it.

The mock has a `Serial` that reads `mock::serial_input` and appends what the sketch prints to
`mock::serial_output`, so that `SerialControl` builds into a simulator as well; `F()`, `PSTR()`,
`strcmp_P()` and `pgm_read_ptr()` take strings in RAM there, as the host has no separate flash, but
`F()` keeps the type `__FlashStringHelper const*` of the core. What avr-libc declares lies in
`test/mock/avr/` and `test/mock/util/`, as on the board, so that a file includes the same header for both.
The mock also has `millis()`, `micros()` and `delay()` on the host clock, for the simulator;
`delay()` really waits. A test that times something holds the clock with `mock::SetMillis()`
instead, until the next `mock::Reset()`; `delay()` then moves it on without waiting. Every
`ShiftStep()` is a step, so the library tests need no clock; `IntervalTest` tests the timing on its
own. `mock::tick`, called after every frame and every millisecond of `delay()`, is how the simulator draws while a sketch blocks. The tests leave it unset. The tests
`simulator/run/<example>` run every example for two seconds, which fails if a frame reaches the
chain broken; what they draw depends on the host's clock, so it is not compared. The test
`simulator/Basics` runs the `Basics` example for a second and compares the panel with
`simulator/Expected/Basics.txt`: the whole way from a sketch to the LEDs of an FC-16 board. The test
`simulator/web` runs it with `--web` on port 18080 and stands in for the browser with `curl` and
a WebSocket over bash's `/dev/tcp`: the page, the handshake, the panel after `hello`, and a
change of wiring. It connects while `Basics` shows "Hi!" and sends nothing, so that only an answer
to the page can bring a panel; a new example in its place needs such a pause as well. The test
`simulator/control` runs `SerialControl` on port 18082 and sends it `serial` lines as the page
does, expecting `ok` and `error` back in the JSON; `simulator/tcp` sends the same lines over
`--tcp` on port 18084, as the control program does, and reads the answers as lines. `simulator/page` runs `PageTest.js` under
Node, once; CMake leaves it out where there is no `node`, as the dev container's `Dockerfile`
installs none. A fake port there refuses to close while a stream is locked, as Chrome does.
`SimulatorWebSocketTest` checks the rest of the protocol a browser may use, against the examples
of the RFCs, `SimulatorWebHostTest` that a client which connects and says nothing cannot stop
the host (on port 18081, so it needs no lock with `simulator/web`), and the binary
`SimulatorTest` the command line, the panel, the status line and the JSON of the page against the
model, all once under the `simulator/` prefix: 
all of the simulator but `main.cpp` is one library, built once, because it reads the model and 
never the library.
`SimulatorSerialHostTest` checks what a client of `--tcp` may do that the sketch never sees,
connect a second time and come back, on port 18087.
`SimulatorAvrTest` checks the simulated time `SimulatorAvr` runs the AVR to, past the 71.6
minutes where simavr's own conversion wrapped; it is built wherever simavr is, as `SimulatorAvr`.

The control program's classes without a window are tested once under the `control/` prefix:
`ControlCommandTest` the lines, `ControlLinkTest` the waiting for `ready` and the cutting into
lines against a port that is a string each way, and `ControlSerialPortTest` the serial port
against a pseudo terminal from `openpty()`, and `ControlTcpPortTest` the TCP port against
`SimulatorSerialHost`, on port 18086.
Each test binary that opens a port holds a `RESOURCE_LOCK` of its own name, as ctest runs every
test of it as a process of its own. The window is checked by hand: under Xvfb with
`GDK_BACKEND=x11`, as GTK otherwise opens it on WSLg's Wayland desktop.

The tests under `avr/` run what the Uno runs: CMake builds every example with `arduino-cli`, with
bit banging and with SPI, into `build/avr/`, and `SimulatorAvr` runs each `.elf` for a simulated
time and compares the panel with `simulator/Expected/EXAMPLE.txt`, the same file for both transfer paths.
The time is simulated, so a moving example ends with the same panel every run, which the
simulator on the host clock cannot promise. `avr/*/control` is `simulator/control` against the
`.elf` of `SerialControl`, on port 18083, and `avr/*/tcp` is `simulator/tcp`, on port 18085; with
`--web` or `--tcp`, `SimulatorAvr` keeps to the host's clock, as the page and the program do. CMake builds them only with `MAXMATRIX_AVR_TESTS`, which `make avr` sets in
`build/avr-tests/`, and `avr.yml` runs them in CI. A new example gets a line in
`AvrRuns` in `CMakeLists.txt` and its `.txt`, written from a run of `SimulatorAvr` whose panel
has been looked at.

**A bug fix comes with a test that fails without the fix.** Put the bug back and run the
tests before committing; a test that stays green then does not test the bug. The comment above
the test names the bug it guards against.

A test reaches the library through its API only, as TS-8 of `docs/testing.md` asks, never
through a private member: the fixture's buffer is its own, as a sketch's may be, and a step of a
shift shows on the panel. What only a part below the facade can show is tested on that part
itself, made in the test, as `WiredTest` stores a bit with `internal::Wired::StoreBit()`, so that
it names the buffer column rather than reaching it through an orientation.

## Hardware

Nothing here reaches real hardware. The tests under `avr/` run the transfer code as the Uno
runs it, but against the model, not against a MAX7219 and its timing on a real wire. A change
to the transfer code (chip select, SPI, bit banging) is untested until it has run on a matrix,
and the pull request says so; `docs/hardware-check.md` lists what to run there.

## Delivering a change

What the pull request body has to carry is what the commits already argue: what moved, why
that way rather than the obvious alternative, and what was measured. A body that repeats the
diff is worth nothing to a reviewer; the numbers — flash and RAM of the examples on the Uno,
which examples were compiled, whether it ran on hardware — are the part nobody can
reconstruct from the code. `make examples` prints flash and RAM of every
example, and CI writes them into its job summary.
