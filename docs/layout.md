# Layout

- `src/` — the library, in the Arduino library format 1.5, one part per folder. Everything
  lies in the namespace `max_matrix`, the parts below the facade in `max_matrix::internal`;
  the names below are as the code in the namespace writes them.
  - `MaxMatrix.h` / `MaxMatrix.cpp` — the class `Matrix`, the facade a sketch includes:
    the public API, the state of the library and `Init()`; the rest it passes on. `MatrixOf`
    and its `internal::Buffer` stay beside it, a Matrix with its buffer, as `MatrixOf` derives
    from it and a header of its own would make an include cycle with the one that exports it.
  - `MaxMatrixBatch.h` / `.cpp` — `Batch`, which holds the sending back for a block.
  - `MaxMatrixConfig.h` — the configuration macros and the size of a module; the length of the
    chain is the sketch's, `MatrixOf<N>` or a buffer handed to `Matrix`.
  - `Max7219/` — `internal::Chain`, the transfer to the chain, and the register macros.
  - `Matrix/` — `internal::Wired`, the buffer as wired, and `internal::Panel` on top of it, the
    coordinates as the viewer sees them.
  - `Font/` — `font`, the font format of MD_MAX72XX, `kDefaultFont`, the
    lookup of a char's glyph and `DecodeChar()`.
  - `Text/` — `internal::Text`, text that stands or shifts in.
  - `Command/` — `Command`, the lines of text a control page or program sends
    (`text=`, `setDot=`, …), carried out on a `Matrix`.
  - `Interval/` — `Interval`, when the next step of something that moves is due, from the clock
    a sketch hands it; a shifting text takes one step per `Matrix::ShiftStep()`.
  - `MaxMatrixError.h` / `.cpp` — `Error`, and `Status` / `Result<T>`,
    what a function that can fail returns, with `GetErrorText()`; `MaxMatrixErrorReport.cpp`, the
    report of `MAXMATRIX_DEV_ERROR_DETECT`, in a file of its own (see
    "Return values" in code-conventions.md).
  - `MaxMatrixStandardTypes.h` — `internal::kNullCharacter`, the end of a text.
  - `MaxMatrixAttributes.h` — `MAXMATRIX_NODISCARD` and `Discard()` of FN-10, which the host
    code uses as well.
  - `Utility/` — what neither the core nor a library gives (M-3): `Byte`, a byte of raw data
    as `std::byte`; `array` and `make_array()`, an array that knows its size as T-20 asks, and
    its size taken from its values; `internal::reference_wrapper`, a member that refers to
    an object another owns, as FN-15 asks; and `Bit`, the one class whose functions use the
    bitwise operators, as H-9 asks, in `Utility/Bit.h` rather than the `max_matrix/Bit.h` the
    rule names, beside the others. avr-gcc lacks all four.
- `examples/` — one sketch per folder, compiled by `arduino-cli` and checked by `arduino-lint`.
- `docs/` — beside the template's rules, `error-handling.md`, which records what was weighed,
  and measured, for the errors of roadmap.md item 27, and `hardware-check.md`, what to run on a
  real matrix before a release or after a change to the transfer code.
- `docs/wiring/` — the coordinates a sketch uses (`coordinates.svg`, shown in the README) and how the
  bytes of `matrix_buffer_` lie on a module of each module type (`wiring-*.svg`). None is
  drawn by hand: `DocuPictures.cpp` draws them from the library and the model, and the test
  `wiring/pictures` fails until `build/host/DocuPictures --write docs/wiring` has drawn them again after a
  change that moves a dot.
- `simulator/` — runs an example sketch unchanged on the host, against the mock and the model,
  and draws the panel as a module of the chosen wiring would light it: in the terminal, or with
  `--web` on `localhost:8080`. One class or family of functions per job, as in `src/`, and a
  folder per CMake target where the folder's classes are one:
  - `main.cpp` — `setup()` once, `loop()` over and over, and `Tick()`, which `mock::tick` calls.
  - `SimulatorOptions` — the command line.
  - `SimulatorFrontEnd` — the ends both simulators share: the terminal or the page, and the
    serial host; it takes what the sketch printed from the mock once per tick, for all of them.
  - `SimulatorPanel` — the model's LEDs for a wiring and mounting, and whether to draw again.
  - `simulator_terminal` — the panel redrawn in place, or printed once at the end of `--for`.
  - `simulator_run` — how a run of either simulator starts, from the command line with the chain
    every example has, and ends, with its exit code; `main.cpp` and `mainAvr.cpp` share it.
  - `Web/` — `SimulatorWeb`, the JSON for `index.html` beside it (read at run time) and its
    commands; `serial LINE` from the page reaches the sketch's `Serial`, and what the sketch
    prints goes back in the JSON.
  - `Host/` — the library `SimulatorHosts`, the network alone, which the control program's tests
    use as well:
    - `SimulatorWebHost` / `SimulatorWebSocket` — HTTP on loopback and the WebSocket protocol,
      ported from Wordclock; the protocol works on strings only, so it is tested without a
      network.
    - `SimulatorSerialHost` — `--tcp PORT`: the sketch's `Serial` as a plain TCP port on
      loopback, one client at a time, for the control program, which has no WebSocket.
    - `simulator_socket` — what both hosts do with a socket: listen on loopback, never wait, send
      all, and tell a connection that is gone.
    - `simulator_file` — a whole file read into a string, the page the web host serves, the
      panel `--expect` names and the pictures `DocuPictures --check` compares.
  - `Avr/` — `mainAvr.cpp` and `SimulatorAvr`, the executable `SimulatorAvr`: the same simulator
    for the `.elf` `avr-gcc` makes of an example (`--elf`). simavr runs it on an ATmega328P, its
    pins 10, 11 and 13 and its SPI output drive the model, its UART is `Serial`. It writes the
    `mock::` variables the Arduino stand-in writes, so panel, terminal and page work unchanged.
  - `Expected/` — `EXAMPLE.txt`, the panel a test expects of an example at a time CMake names,
    `Basics.txt` one second into `Basics` on an FC-16 board.
  - `test/` — the simulator's tests, in folders of their own as those of `test/` are
    (`unit/Host/SimulatorWebSocketTest.cpp`, `support/`), with a `.clang-tidy` and a `CPPLINT.cfg`
    that say what those of `test/` say; and scripts: `WebTest.sh` checks what a browser would get from `--web`, `ControlTest.sh` the
    commands of the page with `SerialControl` (both with the WebSocket of `WebTestLib.sh`),
    `TcpTest.sh` the same commands over `--tcp`, and `PageTest.js` the page's own script, against
    stand-ins for the DOM, the WebSocket and a board on Web Serial.
- `control/` — the control program of roadmap.md item 26, `MaxMatrixControl`: SerialControl on a board
  over its serial port, or in the simulator over `--tcp`, from a wxWidgets window laid out as the
  old Windows tool of `AndreasBur/Led-Matrix`. A CMake project of its own as well, for Windows.
  Classes start with `Control`, families of functions with `control_`; everything but the window
  is the library `Control`, tested without wxWidgets:
  - `ControlPort` — one end: `ControlSerialPort` (`termios` / Win32) or `ControlTcpPort`;
    `control_stream` holds the loops that send all and read what has arrived, which the serial port
    on Linux and the TCP port share.
  - `ControlLink` — the lines over a port, waiting for `ready` on a board, and asking for the
    `picture` the window shows.
  - `control_command` — the lines `Command` reads, whether one fits its buffer, and the
    answer to `picture`.
  - `ControlWindow`, `ControlDotPanel` — the window and the matrix as SerialControl answers
    `picture`, to click and paint on, checked by hand;
    `.clang-tidy` there switches off the check that argues with wxWidgets' flag enums.
  - `test/` — the control program's tests, laid out as the simulator's (`unit/ControlLinkTest.cpp`,
    `support/`), with a `.clang-tidy` and a `CPPLINT.cfg` that say what those of `test/` say.
- `diagram.json`, `wokwi.toml` — a Uno with four FC-16 modules for Wokwi, which runs the real
  AVR binary that `tools/wokwi.py EXAMPLE` builds; to look at, not tested in CI.
- `docs/roadmap.md` — the roadmap: what is planned, in which order, and why. A PR that works
  on an item updates its row.
- `test/` — host-side tests on GoogleTest against a mock of the Arduino core in `test/mock/`
  and a model of the MAX7219 chain in `test/model/`, built by `CMakeLists.txt` in the root.
  CMake includes the mock as a system header, as the board includes the core, so that nothing
  in it is reported; the model is our own code and is checked as the tests are. The tests of
  the library are unit tests, a file per header in folders as in `src/`
  (`test/unit/Command/CommandTest.cpp`), so that clang-tidy reads them side by side. A test file
  holds its tests alone (TS-36): its fixtures lie in `test/support/fixtures/`
  (`unit/Command/CommandFixture.h`), and what every file shares, the fixtures `MaxMatrixTest`
  and `MaxMatrixMappingTest`, `Display()` and the reports, in `test/support/MaxMatrixTestSupport.h`.
  A file whose tests run in every mapping derives a suite of its own from `MaxMatrixMappingTest`.
  The simulator's tests lie beside it, in `simulator/test/unit/`, and the control program's in
  `control/test/unit/`, as `add_host_tests()` of `cmake/checks.cmake` takes every test below
  `test/` for the library's; the model's are in `test/unit/model/`.
  `test/compile_warn/` holds what has to make the compiler warn, a dropped result of a getter,
  compiled under `compile_warn/` in gnu++11 and C++17 and left out by clang-tidy.
  `test/fuzz/` holds `CommandFuzz`, the fuzzer of `Command`, the one parser of what comes from
  outside (TS-28): every input fed to a matrix of its own, and what a program at the other end
  relies on checked, every frame whole and every answer one it knows; beside it the corpus it
  starts from, the words of its dictionary and its options. `make fuzz` builds and runs it.
- `.github/workflows/` — the template's `ci.yml`, `static-analysis.yml`, `docs.yml` and
  `release.yml`, which run the targets of the `Makefile`, and two of MaxMatrix's own: `avr.yml`,
  which runs `make avr`, the examples in simavr, as the template's SelfCheck in simavr does for a
  project that has one; and `boards.yml`, which runs `make boards` for the Uno R4, the Pico and
  the ESP32, a job and a cache each, as their cores take 8 GB. The reference is published on GitHub Pages from `main`.
- `.devcontainer/` — the template's; what MaxMatrix needs beyond it, simavr's library for
  `SimulatorAvr` and wxWidgets for the control program, is in `apt-packages.txt`, which CI
  installs as well.
