# Code conventions

[docs/coding-style.md](coding-style.md) is the standard, as in every project made from the
template; this section says how MaxMatrix's code is written today where it says more or else. Since
version 2.0.0 the library lies in the namespace `max_matrix` (F-9) and its constants are
`constexpr`, as docs/roadmap.md records. They hold for `simulator/` and `control/` as much as for `src/`: host code that runs beside
the library is read beside it. Only the tests in `test/` keep a lighter style, a comment at the top
and one above each test.

## Naming

Google's names, as in Utl and Wordclock, so that every project names alike; clang-tidy's
`readability-identifier-naming` checks them, with the options in `.clang-tidy`:

- Types, functions and methods `PascalCase`: `internal::Panel`, `SetText()`, `GetState()`;
  `Get`/`Set` for accessors, `Convert…`/`Decode…` for conversions.
- Variables and parameters `snake_case`; private and protected members end in `_`
  (`module_type_`), so that a setter's parameter takes the plain name
  (`SetModuleType(ModuleType module_type)`). Members of a
  struct whose members are all public have no `_`.
- Constants, `constexpr` and `const` with static storage, start with `k`: `kErrorTexts`,
  `kDataInPin` in a sketch.
- Enums are `enum class` with values in the same form: `State::kReady`,
  `Error::kOutOfRange`.
- Macros upper case and prefixed with the library: `MAXMATRIX_USE_SPI`. An include guard
  names the path:
  `MAXMATRIX_SRC_MATRIX_PANEL_H_`.
- The library lies in the namespace `max_matrix` (F-9 of `docs/coding-style.md`), so its names
  carry no prefix: `max_matrix::Matrix`, `max_matrix::font`. What a sketch does not use, the
  parts below the facade, lies in `max_matrix::internal`. A test of the library lies in the
  namespace `max_matrix` and an anonymous one inside it, as TS-6 of `docs/testing.md` asks; a
  program on the host names what it uses with a using-declaration (`using max_matrix::Error;`),
  never with `using namespace`. The simulator is linked with the sketch and has no namespace
  yet, so its classes start with `Simulator`.
- A family of functions without state is a namespace, not a class of static functions (C-18),
  named in `snake_case` as a namespace is: `max_matrix::font`, and in the host code, which has
  no namespace of its own, with the prefix its classes have, `simulator_terminal`,
  `control_stream`. Its file keeps the name in `PascalCase`, `SimulatorTerminal.h`, against
  F-3, which names a family's file in lower case: every other file is `PascalCase` (#45), and
  the user decided on 2026-12-06 that a family's is too (roadmap.md item 50).
- N-4: `Byte` stands in for `std::byte` and is named `Byte`, not as the standard names it: a
  `max_matrix::byte` would meet Arduino's `byte` in a sketch that is `using namespace max_matrix`
  (roadmap.md item 41).
- N-3: What Arduino names keeps its name: `setup()` and `loop()` in a sketch, and the stand-ins
  of the Arduino core in `test/mock/` (`digitalWrite()`, `Serial`, `SPI`), which carry a NOLINT.
- Files are named exactly as the class they hold (F-3), in `PascalCase`, as Arduino names its own
  (`Arduino.h`, `HardwareSerial.h`, `Servo.h`): `Matrix/Panel.h` for `internal::Panel`,
  `simulator/Host/SimulatorWebHost.cpp`. Google's `snake_case` for files was tried and dropped
  (#45); Utl keeps it, as it stands in for the STL. The files at the root of `src/` keep the
  prefix, against F-3: `src/MaxMatrix.h`, as a sketch includes it by the library's name, and
  `MaxMatrixAttributes.h`, `MaxMatrixBatch.h`, `MaxMatrixConfig.h`, `MaxMatrixError.h`,
  `MaxMatrixErrorReport.cpp` and `MaxMatrixStandardTypes.h`, as Arduino puts `src/` on the
  include path of every sketch and library it builds with MaxMatrix, where an `Error.h` or
  `Config.h` would meet another's. In a
  folder, the folder's name in the path keeps them apart.

## Parameters

FN-3 allows four parameters, and nothing in `src/` takes more, as a dot is one `Point`: the
shapes take two points or a point and a radius, `DrawLine(from, to, value)`,
`DrawRect(corner, opposite_corner, value)`, `DrawCircle(centre, radius, value)`;
`DrawBitmap(top_left, height, bitmap)` takes three, and the constructors, three pins and the
buffer, four, as a span brings its length.

Parameters that a caller could swap unnoticed take a type each (FN-16): the three pins are
`DataInPin`, `ChipSelectPin` and `ClockPin`, with an `explicit` constructor, as a bare number
would be any of them again; a module beside its column or row is a `Module`, as in
`SetRow(Module{2}, 3, value)`; a register is a `max7219::Register`; and a dot is a `Point` of an
`X` and a `Y`, `Point{X{3}, Y{2}}`, so that a point with its column and row swapped does not
compile either. A column or a row of the whole panel takes its `X` or `Y` as well,
`SetColumn(X{5}, value)`, so that every coordinate a sketch writes names its axis. A rectangle is
given by two opposite corners rather than a corner and a size, which would want a type each for
its width and height; swapped, the two corners draw the same rectangle, as the two ends of a line
draw the same line. Below the facade, the parts take a `Point` where a sketch's point arrives,
and unpack it into `int16_t` at the start of a function, and pass on a new point rather than a
part of one; `internal::Panel::SetDot()` unpacks it inline, before the call. avr-gcc 7.3 folds
no constant through a part of a point, and passes a point to a function it does not inline as
one value of four bytes: both cost the examples up to 120 bytes of flash (roadmap.md item 41).

clang-tidy's `bugprone-easily-swappable-parameters` checks FN-16, though not a function that
passes its parameters on in one call, as the facade's do, which it takes for parameters used
together; there review checks it. Where two such parameters stay, a `NOLINT` names FN-16 and
why: a private function whose few callers pass named values, an order a standard fixes, as
RFC 3174's for SHA-1, or a test's helper whose test fails on a swap.

## Integer types

Every integer has a fixed width, in `src/`, `simulator/` and `test/` alike: `uint8_t`,
`int8_t`, `int16_t`, `uint16_t`, `uint32_t` and so on — never `int`, `unsigned`, `short` or
`long`, and never Arduino's `byte`, which says nothing of what it holds (T-17). An `int` is 16
bits on the Uno and 32 on the host, so the same code would behave differently in the tests
than on the board. A coordinate that can lie off the panel to the left or above is signed
(`int16_t`); a `uint8_t` that goes into a `std::ostream` is cast to `uint16_t` first, or it
prints as a char. Only the mock keeps `byte`, as the core it stands in for declares it.

In `src/`, a value that is computed with inside the library and neither stored nor sent is of the
fast type of its width, as T-1 asks (roadmap.md item 49): a counter, an index, a coordinate unpacked from a
`Point`, and the parameters of the parts below the facade and of private functions, so that a value
stays fast on its way down: `uint_fast8_t`, `uint_fast16_t`, `int_fast16_t`. On the Uno they are
the exact types, on the 32-bit boards a register, and on the host `uint_fast16_t` is 64 bits wide.
What is stored or sent keeps its exact width: a member, a field of a struct, an element of an array
or a `Point`, a value for the MAX7219, a return value, and the parameters of what a sketch calls,
the public functions of the facade and of `Command`; so does what `Utility/` takes, as its classes
follow Utl and the standard. A fast value goes there by `static_cast`, and a value that only
arrives exact and is passed on to an exact parameter, as a bit's position to `ReadBit()`, stays
exact. The host code keeps the exact types, as a 64-bit host gains nothing.

A byte of dots is raw data, no number (T-17): a column or a row, the buffer, what a shift takes
in and gives out is a `Byte`, which takes only the bitwise operators and is a number only
through `ToInteger()`. A value of a configuration register of the MAX7219, as the intensity
or the scan limit, is a number and stays a `uint8_t`, `RegisterWrite()` among them; so does a
table in flash, a font or a bitmap, which mixes numbers with columns or is read by
`pgm_read_byte()`, and so do the columns of a `Sprite`, which a sketch writes beside its width
and height, as a font's; each is made a `Byte` column by column as it is read. Two things of `Byte`
are measured choices, each with its reason at the code: its default constructor leaves it as
`std::byte`'s does, against T-13, and `internal::Panel::ChangeMapping()` keeps its private
array as numbers, as avr-gcc walks an array of a class by an index (roadmap.md items 41 and 42).

Bits of a number are read and written through `Bit` (H-9), in the host code as well: the
simulator's SHA-1 and Base64, the frames of the WebSocket, the model and the tests. `Byte`
keeps the built-in operators in the bodies of its own `&`, `|`, `~`, `<<` and `>>`, as H-9
allows a type of raw data. `Bit::SetBits()` and `ClearBits()` take the target as a template, so
that the mock's port registers, objects with `|=` and `&=` of their own, are written as the
board's are. A combination of flags of an outside interface that takes them as an `int`, as
wxWidgets' and POSIX's, is named once, in a `constexpr`, which H-9 allows.

The type stays where an outside interface fixes it: `main(int argc, char** argv)` and an index
into `argv`; `millis()`, `micros()` and `delay()` in the mock, declared with `unsigned long` as
the Arduino core declares them (a value from `millis()` is kept in a `uint32_t`, which is what
it is on the Uno); POSIX file descriptors and `setsockopt()` options (`int`); and `size_t` for
sizes of containers. What `strtoul()` returns is kept in a `uint64_t`, which holds it on every
host, until its range is checked.

## const

`const` stands right of what it qualifies, in every file alike: `char const* Text`,
`Batch const&`, `std::string const Name`, `static char const kErrorTextOk[] PROGMEM`,
`struct { … } const Names[]`. Read from right to left, the declaration then says what it is,
and `char const* const` needs no second rule. The Arduino core writes `const` on the left; the
mock, which stands in for it, and the examples follow this repository all the same.

clang-format puts it there, `QualifierAlignment: Right` of `.clang-format`, and `make lint`
fails on one left of it.

What a function only reads through a pointer or a span is `const` (coding-style.md T-5), also
where it keeps it: `SetTextWithShift()` keeps its `span<char const>` in a member, and once took
a `char*` while it read the text only, so that a sketch could not make its text `const`. No
check finds that: the const checks of clang-tidy take a pointer stored in a member that is not
`const` for a write, so review does.

A text itself is an array, `char const kText[] = "...";` (T-20): the object is the chars, and
only an array takes `PROGMEM`. A `span<char const>` picks a text that exists already, with its
length, as `text` of `Message` in `Messages`, and is what a function of the library takes for a
text: the text ends at its null character or at the end of the span, whichever comes first,
so that a buffer without one is not read past its end. A text in flash, as `F()` gives it or
`FromFlash()` a text of a table with `PROGMEM`, is a `__FlashStringHelper const*`, as the core's
`Print` takes it, and ends at its null character alone; `internal::Text` reads either through
`ReadChars()`, which copies a char from flash a byte or two at a time for `DecodeChar()` (roadmap.md item 44).
The mock reads flash where RAM is, so only the examples in simavr tell the two apart: `Messages`
and `ScrollText` keep their texts in flash. `Command` alone walks its own line by
byte positions, as that line always ends with a null character and a span cost SerialControl
flash (roadmap.md item 41).

Every other table is a `max_matrix::array`, a font, a bitmap or a row of a sketch and the
library's own, made by `make_array<T>()` where its values are known when compiling, so that
nobody counts them: `constexpr auto kHeart PROGMEM{max_matrix::make_array<uint8_t>(0x0C, ...)}`.
T-20 leaves the C array to a text in quotes alone, and no folder turns its checks off.

## Constants and configuration

Constants are `constexpr` in the namespace, grouped under a comment; one that only a `.cpp`
uses lies in an anonymous namespace there. The host code, which has no namespace yet, does the
same, but a constant of a header carries its module's name, as a class does:
`kSimulatorWebSocketOpcodeText`. A macro is left for what a sketch or the build sets
with `-D` and what `#if` reads: the configuration parameters; and in the host code for what is
no constant expression, a `wxColour`. A configuration switch is `1` or `0` and is tested by its
value, `#if MAXMATRIX_USE_SPI` or `#if !MAXMATRIX_USE_SPI`, as T-27 asks: no pair of names for
the two values, which `#if` reads as `0` where they are not defined, and no `#ifdef` (roadmap.md item 48).
`MaxMatrixConfig.h` refuses any other value, a `STD_ON` of before among them, with a
`static_assert`, and `-Wundef` reports a switch `#if` reads without the header. The facade's
blocks of one transfer path add `|| defined(MAXMATRIX_DOXYGEN)`, which `Doxyfile.project` defines
and no build does, so that the reference shows both paths. The registers of the
MAX7219 are the `enum class max7219::Register`, so that a value cannot take the place of an
address (FN-16), and their values get a named constant in `max7219` rather than a literal, as
`Matrix::RegisterWrite()` takes them:
`RegisterWrite(max7219::Register::kIntensity, max7219::kIntensityMaxValue)`.

Every configuration parameter is wrapped in `#ifndef`, because that is how the tests build the
SPI variant (`-DMAXMATRIX_USE_SPI=1`). A new parameter gets the same guard.

## Return values

A function of the library that can fail says why, in `Error`
(`src/MaxMatrixError.h`): it returns a `Status`, or a getter of a single value a
`Result<T>` with the value and the error side by side. Neither converts to `bool`, as
`E_OK` was 0 and `if(matrix.SetText(…))` was true on an error; code asks `IsOk()` or compares
with an error. Only an array still goes through a parameter (`GetRow()` of the whole panel by
reference), and a glyph, which `font::GetGlyph()` writes into a `Glyph&` and leaves as it was
for a char the font lacks: a value of five bytes with its error, which AVR-8 sends through a
parameter, and returned as a `Result<Glyph>` it cost the examples that draw text 56 to 184 bytes
of flash on the Uno (roadmap.md item 51). A new reason gets its own value in the enum, a text in `kErrorTexts`
(`src/MaxMatrixError.cpp`), a case in `kTextCases` of
`test/support/fixtures/unit/MaxMatrixErrorFixture.h`, and each
way to fail a case of `ErrorCaseTest` in `test/unit/MaxMatrixErrorTest.cpp`, which checks the reason and that the call changes
nothing. One function does change something when it fails: `SetText()` draws the chars before
one the font lacks, and returns `Error::kUnknownChar`, so that a text from outside shows as far
as it can; its cases in `ErrorCaseTest` fail on the first char, and `TextTest` pins the chars
drawn before one that fails, from RAM and from flash.
Checking the text first walks it twice, 130 to 166 bytes of flash more on the Uno (roadmap.md item 51).
`Command::Feed()` answers a failed line with
`GetErrorText()` on the `Print` it is given, and returns the reason as well.

A result whose drop is a mistake is `MAXMATRIX_NODISCARD` (FN-10): a getter's, whose value would
be lost, and the `Status` a part below the facade passes on. A setter's `Status`, as of
`SetText()`, is not, nor what `Command::Feed()` returns: a sketch drops them when it has no one
to tell, and the examples do. Where the library drops a marked result on purpose, it hands it to
`Discard()` with the reason beside it.

An example checks the results it gets (F-15), but drops a setter's: `Init()` fails on a pin the
board lacks, which a user who copies an example and changes its pins can hit, so every example
lights the board's LED then and draws nothing, at 166 to 188 bytes of flash with bit banging for
`pinMode()` and `digitalWrite()` of the core, which the SPI library links already, 12 to 30
there; a setter fails only on a value the example itself wrote, which a run of every example in
simavr would show, as its panel would differ, and a check would cost flash for an error no run
can meet.

The host code marks alike what it computes or finds, as `control_command::MakeText()` or
`SimulatorWebSocket::EncodeFrame()`, and leaves unmarked what only says whether an action
worked, as `Send()` or `Begin()`. It drops no result without `Discard()` and its reason, marked
or not, a system call's as well (`close()`, `setsockopt()`, `avr_ioctl()`), and handles one
whose failure matters instead: a socket that still blocks is closed, not polled. A result is a
value that tells the caller something, success, a count, a place or whether something changed;
a reference to the object itself, as `std::string::append()` and `std::ostream::flush()` return,
or a handle to what was just added, as `wxSizer::Add()` returns, is none, as the call returns
it only so that calls can be chained.

The texts lie in a table in `PROGMEM`, not behind a `switch`: avr-gcc turns a `switch` that
returns a constant per case into a table in `.rodata`, which the Uno copies into RAM, as it does
with every constant not marked `PROGMEM`.

Coordinates and indices are range checked before the buffer is touched. A function that draws
leaves out what lies off the panel rather than failing, because drawing partly off the panel is
what a moving sprite or text does all the time (see `internal::Panel::SetDot()`); `SetDot`,
`SetColumn` and `SetRow` cannot fail at all and return `void`, while `SetChar` and `SetText`
still fail on a char the font lacks. A getter or a setting out of range returns
`Error::kOutOfRange` and changes nothing. `Command` checks the coordinates it is
sent itself, so that a typed line that would do nothing says so.

With `MAXMATRIX_DEV_ERROR_DETECT`, every function of the facade that fails reports its name and
the error to `ReportError()`, as the DET of AUTOSAR Classic does. A new function of the
facade that can fail wraps the call of the part below in `MAXMATRIX_REPORT_ERROR("name", …)`,
which is the bare call when the switch is off; the parts below the facade and `Command`
report nothing. The weak default, which prints on `Serial`, lies in `MaxMatrixErrorReport.cpp`,
and `library.properties` links the library as an archive (`dot_a_linkage`): linked as loose
objects, the default pulled `Serial` into a sketch that defines its own report, 175 bytes of RAM
on the Uno.

Host code whose failures no sketch sees, the simulator and `DocuPictures`, returns `bool`, `true`
for success, against E-1 of coding-style.md, which asks for an error type: each of its functions
fails for one reason, which its `\return` names beside `false`.
`Error` has no words for a port that is taken, and `std::optional` is C++17, while the
simulator is built as `gnu++11` with the library. A function that finds or reads something
returns it, and whether it found it, in a small struct of its own, as `SimulatorFoundText` or
`ControlPicture`, never through a pointer (FN-8); a buffer that grows over many calls, as what a
port has read, is a reference, as is an object a function draws on (FN-15).

## Layout of a source file

Every file of `src/`, `simulator/`, `control/` and `docs/wiring/` starts with the copyright, the SPDX line and a
`\file` block, as the files of Utl do; then come the includes and the code, with no banners
between them and no name after a closing brace. The format is clang-format's: `make fmt`.

How the code is documented is in [docs/documentation.md](documentation.md), the style of
Utl: a Doxygen block at each declaration, in the header, for the one who uses it; a comment on the
implementation, `//` for one or two lines and `/* ... */` from three, where the code it explains
is; what a sketch reads documented whole, and how `make docs` and clang's `-Wdocumentation`
check it.

An include in `src/` names a header by its path from `src/` (`"Font/Font.h"`), or a
header in the same folder by its name alone, never with `../`. Both builds put `src/` on the
include path: `arduino-cli` for a library in format 1.5, and `CMakeLists.txt`. The simulator
does the same from `simulator/` (`"Host/SimulatorSerialHost.h"`), in its own files and in the
tests. A header includes what it uses itself, rather than relying on a header included before
it.

Every file includes what it uses (F-5, `misc-include-cleaner`), the C library's headers as
`<stdint.h>`, as avr-gcc has no `<cstdint>`. `MaxMatrix.h` exports the headers whose names a
sketch uses, with `// IWYU pragma: export`, so that a sketch includes it alone; a new public
header is exported there as well. `PROGMEM` and `pgm_read_byte()` come from `MaxMatrixPgmspace.h`,
which finds them where the board's core has them, `<avr/pgmspace.h>` or the ESP32's `<pgmspace.h>`,
so that neither the library nor a sketch names avr-libc's header itself.
`MaxMatrixTestSupport.h` exports `MaxMatrix.h` to the tests of the facade.

## Comments

Comments say *why*, not what — the reasoning that is not recoverable from the code, such as
which alternative was rejected and what went wrong with it. Keep a comment where the code it
explains is, as `docs/documentation.md` says: in the body, at the private member, or at the
definition in the `.cpp`, never between a Doxygen block and its declaration.


## Encoding and umlauts

A source file of this repository is **ASCII**, an example and a test as well (F-10 of
coding-style.md). A user's sketch is not: the Arduino IDE saves it as UTF-8, so an a umlaut in a
user's text arrives as the two bytes `0xC3 0xA4`.

- **A char beyond ASCII is written as its bytes:** in a string as escapes, in a comment by its
  name (`A umlaut`, `sharp s`), as `kDefaultFont` does. An escape takes every hex digit after
  it, so a string that goes on with one starts a literal of its own: `"\xC3\x96" "fen"`.
- **Compare against the latin-1 code** (`0xE4`), never a character literal: an umlaut in
  quotes would be two bytes of UTF-8 that never equal a `char`.
- Text goes through `DecodeChar()`, which turns a two-byte UTF-8 sequence into one latin-1
  char before the glyph lookup. A new function that walks a string uses it too.
- A font holds its chars at their latin-1 codes, a char it lacks as a width of 0: a char added
  to `kDefaultFont` takes the place of the 0 at its code.
