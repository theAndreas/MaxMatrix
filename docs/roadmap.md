# Roadmap

What is planned for MaxMatrix, in the order it can be done. A pull request that works on an
item sets its status and links itself in the same PR; an item is `done` once that PR is
merged. New items go at the end with the next free number, so a number never changes meaning.

Status: `open`, `in progress`, `done`, `dropped` (with the reason in the item).

## Items

| #  | Item | Depends on | Status | PR |
|----|------|------------|--------|----|
| 1  | Build with CMake | – | done | #5 |
| 2  | Tests on GoogleTest | 1 | done | #5 |
| 3  | MAX7219 model, driven from the wire | 2 | done | #6 |
| 4  | Module wiring variants in the model | 3 | done | #7 |
| 5  | Simulator that runs the example sketches | 3 | done | #9 |
| 6  | Web front end for the simulator | 5 | done | #10 |
| 7  | Simulator in CI | 6 | done | #11 |
| 8  | Batched updates in the library | 13 | done | #20 |
| 9  | Mirrored modules in the library | 25 | in progress | #61 |
| 10 | Adafruit GFX as an option | 8 | done | #62 |
| 11 | Wokwi as a complement | – | done | #40 |
| 12 | Later ideas | 8 | open | |
| 13 | Split the library into modules | 3 | done | #13 |
| 14 | Chain length at run time | 13 | done | #60 |
| 15 | Font format | 13 | done | #42, #58 |
| 16 | Static analysis in CI | 1 | done | #36 |
| 17 | Documentation from the Doxygen blocks | – | done | #39 |
| 18 | Releases and the Library Manager | 13 | open | |
| 19 | More of the MAX7219 in the public API | 3 | done | #55 |
| 20 | More examples | 5 | done | #38 |
| 21 | Control page for simulator and board | 6 | done | #28 |
| 22 | Fast pin access for bit banging | 3 | in progress | #57 |
| 23 | The library keeps the shift timing | 13 | done | #22 |
| 24 | No pause for a skipped char | 2 | done | #12 |
| 25 | Matrix orientation apart from module orientation | 4 | done | #8 |
| 26 | Control program for Linux and Windows | 20 | in progress | #51, #52, #56 |
| 27 | Errors that say what went wrong | 13 | done | #29, #30, #31, #32, #33 |
| 28 | Errors and containers from Utl | 27 | dropped | #43 |
| 29 | The real binary against the model, in simavr | 3 | done | #41 |
| 30 | Documentation in the style of Utl | 17 | done | #47, #48, #50 |
| 31 | A shifting text that starts over | 23 | done | #63 |
| 32 | The column shifted in and out | 12 | done | #66 |
| 33 | A font checked against its length | 15 | done | #67 |
| 34 | On the template embedded-cpp-template | 16, 30 | done | #69 |
| 35 | Version 2.0.0: a namespace, and constants for macros | 34 | done | #70, #71 |
| 36 | The template's checks, one group at a time | 35 | done | #73, #74, #78, #79, #80, #82, #85, #87, #88, #89, #90, #91 |
| 37 | Files named as their class | 35 | done | #77 |
| 38 | Results that must not be ignored | 36 | done | #94 |
| 39 | MC/DC coverage | 34 | done | #95, #96 |
| 40 | Braced initialization checked | 34 | done | #93 |
| 41 | The template's rules that review checks | 36 | done | #99, #100, #101, #102, #104, #105, #106, #107, #113, #115, #116, #117, #118, #121, #122, #124, #125, #126, #127, #128, #129, #130, #132, #133, #134, #135, #136, #139, #140, #141, #142, #143, #144, #145, #146, #147, #148, #149, #150, #151, #152, #153, #154, #155, #156, #157, #158, #159, #160, #161, #162, #163, #166, #167, #168, #169, #170, #172 |
| 42 | A newer avr-gcc as a cross-check | 41 | done | |
| 43 | Bit operations in one class, from the template | 41 | done | #109 |
| 44 | A text in flash | 41 | done | #176 |
| 45 | The pace of a shifting text in the sketch | 23, 41 | done | #173, #175 |
| 46 | ESP32, RP2040 and Uno R4 beside the AVR | 12 | done | #177, #178 |
| 47 | A SPI bus of the sketch's choice | 46 | done | #179 |
| 48 | Switches as 1 and 0, without STD_ON and STD_OFF | – | done | #185 |
| 49 | Fast integer types for what the library computes with | – | done | #183 |
| 50 | Families of functions as namespaces | – | done | #184 |
| 51 | A glyph through a parameter | 50 | done | #186 |
| 52 | Tests in the template's three levels | – | done | #197, #198, #199 |

### 1 Build with CMake

Replace `test/Makefile` with CMake, building the bit banging and the SPI variant as before.
`cmake` and `ninja-build` go into the `Dockerfile`; CI and the build section of `CLAUDE.md`
switch to `cmake` / `ctest`. Check whether `arduino-lint --library-manager submit` accepts a
`CMakeLists.txt` in the root; if not, keep it under `test/` and `simulator/`.

*Done when* CI runs the same twelve tests on both variants through `ctest`, and
`compile_commands.json` gives cpptools the mock's include path and the variant's defines.

### 2 Tests on GoogleTest

Port `test/MaxMatrixTest.cpp` to GoogleTest from `libgtest-dev`, found with
`find_package(GTest)` and registered with `gtest_discover_tests`. The loops over
`Orientations[]` become `TEST_P`, the repeated `mock::Reset` / `initMatrix` a fixture.

- The library stays a target of its own built as `gnu++11`, because that is what `avr-gcc`
  compiles; only the tests are C++17 (GoogleTest 1.17 needs it).
- `#define private public` moves below every GoogleTest and standard header: defined above
  them, it rewrites their classes too.

*Done when* every former check has a test, and putting back the bugs the tests were written
for (see their comments) turns them red.

May go in one PR with 1.

### 3 MAX7219 model, driven from the wire

A model of one MAX7219 per module in `test/mock/`, fed by the frames the mock records: the
chain shifts each frame through, every chip latches its own address/value pair on the rising
chip select. Registers: no-op, digit 0–7, decode mode, intensity, scan limit, shutdown,
display test. Tests then check what is lit rather than which bytes went out.

Driven from the wire and not from `matrix_buffer_`, because the buffer only says what the
library believes is on the LEDs; a wrong module address, register index or frame boundary
leaves the buffer right and the display wrong.

### 4 Module wiring variants in the model

How a module maps digit and segment onto rows and columns, in the eight variants
MD_MAX72XX names `DR0CR0RR0_HW` … `DR1CR1RR1_HW`: digit is a row or a column, columns
reversed, rows reversed. Covers the common FC-16, generic, Parola and ICStation modules.

May go in one PR with 3.

### 5 Simulator that runs the example sketches

A host program that compiles an example from `examples/` unchanged against the mock, calls
`setup()` once and `loop()` on a timer, with `millis()` from the host clock. Bit banging and
SPI, as in the tests; the wiring variant from 4 selectable.

### 6 Web front end for the simulator

An HTTP and WebSocket server on `localhost:8080`, ported from Wordclock's
`platform/simulator/src/WebHost.cpp` (loopback only, polled from the simulator's tick rather
than a thread), and one HTML page: a canvas with the matrix and its brightness, the wiring
variant, and a log of the frames.

A browser rather than a wxWidgets window: no GUI packages in the container, it runs in every
dev container variant through VS Code's port forwarding, and a headless browser can check it
in CI, which Wordclock's window cannot (see its README, "Gaps").

May go in one PR with 5.

### 7 Simulator in CI

Build the simulator, start it, check with `curl` that the page answers. A Playwright
screenshot may follow later.

### 8 Batched updates in the library

Separate drawing from sending: today every `SetDot` / `SetColumn` sends a frame to the whole
chain at once (see `MaxMatrixWired::SetColumn`). A mode that only updates the buffer and a call that
flushes it, as `control(UPDATE, OFF)` / `Update()` in MD_MAX72XX, `Display()` in
LEDMatrixDriver and `write()` in Max72xxPanel do. A full refresh is eight frames however much
was drawn, and animations stop flickering.

*Done when* a test counts the frames of a drawing in both modes, and flash and RAM of every
example on the Uno are in the PR.

As built, sending immediately stays the default, as in MD_MAX72XX: a sketch that never heard of
`Update()` keeps working. What changed underneath is that no call sends a frame per dot or
column any more. Drawing only changes the buffer, which keeps which columns of a module changed;
every public function that draws sends those before it returns, one frame per changed column
for all modules. So a call sends eight frames at most, and nothing when it changed nothing.
`SetAutoUpdate(false)` stops the sending until `Update()`, for a picture made of many calls.
`MaxMatrixBatch` does the same for one block, as `std::lock_guard` holds a mutex: it puts back
what it found when the block ends, so nothing has to be turned on again. A default parameter
`Update = true` on every function that draws was weighed and dropped: with it,
`SetColumn(module, column, value)` became ambiguous with `SetColumn(column, value, update)` and
no longer compiled.
`writeRegister()` and its no-op frames are gone: nothing sends to a single module any more.

### 9 Mirrored modules in the library

`MaxMatrixModuleOrientation` covers rotations only. The model in 4 shows four wirings
that are mirror images of the rotations and that no orientation reaches: `PAROLA` and the
unnamed `DR0CR0RR0`, `DR0CR1RR1`, `DR1CR0RR1`. Decide between a mirror setting next to the
orientation and the three-bit wiring description from 4 in place of it.

After 25, which gives the rotations their full set. Needs a mirrored module to try it on;
the PR says whether it ran on hardware.

As built, the three-bit description replaces the orientation: `SetModuleType()` takes a
`MaxMatrixModuleType`, the eight wirings as MD_MAX72XX names them, `kDr0Cr0Rr0` to `kDr1Cr1Rr1`,
with `kFc16`, `kGeneric`, `kParola` and `kIcstation` for the four that have a name. A mirror
setting would have kept the README's table of which rotation fits which module, then with eight
rows; a module type is what a sketch knows of its module, and what MD_MAX72XX already calls it.
`ConvertDotToBuffer()` follows the three bits, as the model does, rather than a case per
rotation, which made every example 12 bytes smaller. `MaxMatrixModuleTest` checks every type,
upright and upside down, on the wiring of its name, and the four pictures of `docs/wiring/` became
eight; the four that the rotations reached are the same LED for LED. Not tried on a mirrored
module.

### 10 Adafruit GFX as an option

Lines, circles, bitmaps and fonts through Adafruit GFX, switched by a
`MAXMATRIX_USE_ADAFRUIT_GFX` `STD_ON`/`STD_OFF`, as LEDMatrixDriver does with
`USE_ADAFRUIT_GFX`. Decide after measuring what it costs in flash on the Uno.

Measured on the Uno: a sketch that draws a line, a circle and a filled rectangle through a class
on top of `Adafruit_GFX` took 7522 bytes of flash and 261 of RAM, against 1564 and 75 for the same
sketch setting two dots; the same three shapes written on `SetDot()` took 1822 and 75. GFX costs
about 6 KB of flash and 186 bytes of RAM: the vtable of `Adafruit_GFX` links every one of its
virtual functions, called or not, and avr-gcc keeps a vtable in RAM beside the object. A switch
would not have helped: the Arduino IDE passes a sketch's defines to no library.

As built, without GFX: `DrawLine()`, `DrawRect()`, `FillRect()`, `DrawCircle()` and
`DrawBitmap()` in `MaxMatrixPanel`, through the facade, in the viewer's coordinates and leaving
out what lies off the panel, as `SetDot()` does. A bitmap is a column per byte in `PROGMEM`, as a
glyph is, and the text draws its glyphs and sprites through the same `DrawColumn()`. The fonts of
GFX are not missed on a panel eight dots high, which has `SetFont()`. The new example `Shapes`
shows all of it, 4124 bytes of flash; examples that draw no shapes grew by 18 to 38 bytes, for the
check that keeps a sprite at the right edge from overflowing an `int`.

### 11 Wokwi as a complement

A `diagram.json` with a Uno and a `wokwi-max7219-matrix` (`chain`, layout `parola` / `fc16`),
to see the real AVR binary run, including the bit banging timing the mock cannot show. Free
for open source in VS Code; clarify whether `wokwi-cli` runs in CI without the Pro plan,
whose pricing page is the only one listing CI minutes.

A complement to the simulator, not a replacement: it has two of the eight wirings, no view of
the frames and no test framework.

As built, `diagram.json` and `wokwi.toml` in the root put a Uno and four FC-16 modules on pins 11,
10 and 13, as the examples use them, and `tools/wokwi.py EXAMPLE [--spi]` builds an example into
the one file `wokwi.toml` names. It is there to look at, in the VS Code extension, not in CI.

`wokwi-cli` does run in CI on the free plan, with a token of a Wokwi account as a secret: 50
minutes of simulated time in 30 days, five per run. It could even compare a screenshot of the
matrix with a picture at a fixed simulated time. But a check that needs an account and a budget,
and fails when Wokwi draws its LEDs differently, is worse than the one in 29, which needs neither.

### 12 Later ideas

Not planned yet, collected so they are not lost:

- Callbacks for the column shifted in and out, as `setShiftDataInCallback` /
  `setShiftDataOutCallback` in MD_MAX72XX: became item 32, without callbacks.
- More than one row of modules, as `setPosition` in Max72xxPanel.
- Other architectures: an `SPIClass&` instead of the global `SPI`, and more than `avr` in
  `library.properties`: became items 46 and 47.
- Text effects and zones, as in MD_Parola. A shifting text that starts over by itself became
  item 31.

### 13 Split the library into modules

`MaxMatrix` does five things in one class of about 1500 lines: the transfer to the chain,
the buffer as wired, the coordinates as the viewer sees them, the font, and the text that
shifts through. The transfer alone is written out five times - `RegisterWrite` and the four
`set…LL` / `set…OnAllModulesLL` functions each carry their own frame loop with its own
`#if` on `MAXMATRIX_USE_SPI`.

One module per subject under `src/`, in the Arduino library format 1.5, as Wordclock's
`firmware/` is laid out:

```
src/
├── MaxMatrix.h   the facade: today's public API, unchanged
├── Max7219/      the transfer: frame, no-op, SPI or bit banging, written once
├── Matrix/       the buffer and the orientation: today's LL and public layer
├── Font/         SpriteTable, the latin-1 lookup, decodeChar
└── Text/         the shifting text as a state machine, using Font and Matrix
```

Dependencies point one way: `Text` → `Font` and `Matrix`, `Matrix` → `Max7219` →
`Arduino.h` / `SPI.h`. The two layers `CLAUDE.md` describes become class boundaries instead
of a discipline.

Not taken from Wordclock: swapping the hardware by header name (there is one hardware here,
and the mock already stands in at the level of `Arduino.h` and `SPI.h`), singletons and a
scheduler (every instance stays on its own, the sketch keeps calling `ShiftTask()`), and
virtual functions (a vtable costs RAM on the Uno; the parts are composed at compile time).

*Done when* the public API is unchanged - `#include <MaxMatrix.h>` and every example compile
as before - the tests from 3 pass without a change to what reaches the wire, and the PR
gives flash and RAM of every example on the Uno before and after. Breaking the API would be
a 2.0 and a decision of its own.

After 3, because only the model's tests check what reaches the wire and so tell whether the
split changed anything; before 8, which is simpler once the buffer is a class of its own.

The `…LL` suffix goes with it. "Low level" names a height, not what differs: `SetColumn` and
`setColumnLL` work in two coordinate systems, the viewer's and the modules' as wired, and
only `CLAUDE.md` tells a reader so. Once each layer is a class, both may be called
`SetColumn` and the object says which is meant - as Adafruit GFX's `drawPixel` applies the
rotation and then writes the buffer. Where a name still has to tell them apart, it names the
frame of reference ("wired", as graphics says "device space" against "user space"), and the
translation becomes one function in the facade instead of a part of every public one:

```
MaxMatrix      viewer's coordinates   setColumn, setDot, shiftLeft …
  └─ WiredMatrix   buffer as wired    setColumn, setRow, shiftLeft …
       └─ Max7219Chain  transfer      writeRegister(Module, Address, Value), writeRegisterAll(…)
```

The `…LL` functions are private, so no sketch notices. The tests reach
`setColumnOnAllModulesLL` through `#define private public` today; they would test
`WiredMatrix` directly. `CLAUDE.md`'s "Two layers" and its `LL` naming rule change with it.

As built, three things differ from the plan above:

- **Names.** Every class starts with `MaxMatrix` (`MaxMatrixChain`, `MaxMatrixWired`,
  `MaxMatrixPanel`, `MaxMatrixFont`, `MaxMatrixText`). A sketch shares one namespace with
  every library it includes, and the mock already has a `Max7219Chain`.
- **A panel class.** The viewer's coordinates are `MaxMatrixPanel`, not the facade itself,
  because `Text` draws in them and would otherwise call back into the class that holds it.
- **No reference.** `MaxMatrixText` is handed the panel by each function that draws: a
  reference member cost 2 bytes of RAM and 86 bytes of flash in `ScrollText`.

### 14 Chain length at run time

The number of modules is `MAXMATRIX_NUMBER_OF_MODULES` in the header, so a chain of another
length means editing the library. MD_MAX72XX and LEDMatrixDriver take it in the constructor.
Open: a buffer allocated at run time or one the sketch hands in (LEDMatrixDriver allows
both), and what that costs on the Uno against today's fixed array.

Decided on 2026-11-06: the sketch holds the buffer. Not one allocated at run time, which brings
the heap of the Uno and a way to fail; not the whole library as a template, which would put every
part into headers and compile it once per length.

As built, `MaxMatrix` takes a buffer and the number of modules, and `MaxMatrixOf<N>` brings the
buffer for N modules in a base class, made before the `MaxMatrix` it is handed to, and refuses a
length outside 1 to 31 when the sketch is compiled; every example is a `MaxMatrixOf<4>` now, and
`MAXMATRIX_NUMBER_OF_MODULES` is gone. No array of the library is sized by the chain any more: the
shifts work a column at a time in place; an orientation changes a pair of modules at a time, m and
n - 1 - m, which hold their own picture in every orientation, in 16 bytes on the stack for any
chain; `Send()` hands the chain a column of every module straight from the buffer. A row of the
whole panel is an array the sketch passes, whose length the template of `GetRow()` and `SetRow()`
takes from its type, rather than `MaxMatrixRow`, a reference so that `GetRow(module, 0)` stays
unambiguous. The simulator draws as many modules as its model has; the control program, the
tests and `docs/wiring/` name their chain of four themselves. The tests run again over chains of 1, 3
and 6 modules in all eight orientations.

What it costs on the Uno, against main: RAM +3 bytes, the pointer to the buffer and the number of
modules. Flash: Animation 2318 to 2426, Basics 3584 to 3730, Messages 3704 to 3726, ScrollText
3638 to 3658, SerialControl 6124 to 6076, Sprites 2378 to 2444 bytes; the length in a local
constant in each loop rather than read again after every store through the buffer, and memset()
to empty it, took 80 to 110 bytes off what the first version cost.

### 15 Font format

`SpriteTable` is one built-in font. Open: variable-width characters, a font the sketch
supplies, a second smaller one - and whether to adopt MD_MAX72XX's font format and its
tooling rather than invent one. Whatever comes keeps the latin-1 lookup behind `DecodeChar`.

The font now has the ß and the degree sign as well, `0xDF` and `0xB0` in latin-1. Without them
`SetText("Grüße")` failed and a shifting "Grüße" or "21 °C" lost the char without a word, as
`Messages` showed when it was written. They cost 30 to 38 bytes of flash in the examples that
draw text, none of RAM. The € was left out: it is not in latin-1, and `DecodeChar()` reads two
bytes of UTF-8, not the three it takes.

Decided on 2026-11-06: the font format of MD_MAX72XX, rather than a format of our own with an index
of each char's place, which no font and no tool would have come with, or that of Adafruit GFX, whose
bitmaps lie in rows with seven bytes of header per char and fit an 8-row matrix badly.

As built, a font is a `PROGMEM` array in that format, version 1 or 2, and `SetFont()` sets the one
every char is drawn in; `CheckFont()` refuses an array that does not start as a font with
`kNotAFont`. The sprite table became `kMaxMatrixDefaultFont` in the same format, converted once
with the same look, the chars at their latin-1 codes and a width of 0 between them: 614 bytes
against 721. A char is found by walking from the first to it, as MD_MAX72XX does: 34 us for an A
and 211 us for an ü on the Uno, measured in simavr; an index would cost two bytes per char. A char of a font is a
`MaxMatrixGlyph`, its columns in flash, so it may be wider than a sprite's five columns; a sprite
of the sketch stays a `MaxMatrixSprite`. `GetSprite()` by an index into the table is gone with the
table. The text keeps `NULL` for the default font, so that a sketch that draws no char does not
link it: Animation stays 2282 bytes. Basics 3608 to 3548, Messages 3742 to 3698, ScrollText 3668
to 3632, SerialControl 6048 to 6088, Sprites 2314 to 2342 bytes of flash; RAM as it was, as the
font pointer and the glyph take the seven bytes the sprite buffer took. The count of a shifting
char's columns became 16 bits, as with a space of 255 it never reached a char's width and space.
A second, smaller font is not shipped: any font of MD_MAX72XX serves.

### 16 Static analysis in CI

`clang-tidy` and `cppcheck` over the library, as Wordclock's `static-analysis.yml` does.
Needs the `compile_commands.json` from 1.

As built, `.github/workflows/static-analysis.yml` has Wordclock's checks and its jobs:
clang-tidy over the host build's database, which holds the library in all three variants and
the simulator; clang-tidy over the database arduino-cli writes for the Uno, once with
`MAXMATRIX_DEV_ERROR_DETECT` off and once on, read through `tools/cross-clang-tidy.py` so that
clang sees avr-libc and a 16-bit int; and cppcheck over `src/` and `simulator/` against the
mock. `.clang-tidy` says why each check that is off is off: the include guards, the
coordinates side by side, a byte counting the columns, and the simulator's prints and statics.

What the checks found was fixed rather than switched off where a fix was cheap:

- `--for` of the simulator went through `atof()`, which took `2x` as two seconds and passed a
  negative number to a cast to `uint32_t` that is undefined for it; it is checked now, as
  `--port` is, with a test.
- Nothing kept the chain under 32 modules, past which a byte no longer counts the columns;
  `MaxMatrixConfig.h` asserts it now.
- Five enums got `uint8_t` as their base, as `MaxMatrixError` has: 44 to 80 bytes of flash
  and 3 of RAM in every example.
- `SpriteTable` is an array of sprites rather than of bytes, the getters are `const`, functions
  without state `static`, and the unused bit macros of `MaxMatrixStandardTypes.h` are gone.

cppcheck found nothing; that it reads the tree was checked with a write past `matrix_buffer_`.

### 17 Documentation from the Doxygen blocks

Every function already carries a Doxygen block; generate HTML from them, for instance on
GitHub Pages, together with the pictures in `docs/wiring/`.

As built, `.github/workflows/docs.yml` runs Doxygen over `src/`, with the README as the main page
and `docs/wiring/README.md` with the pictures of the wirings as the page of `docs/wiring/`, and publishes the
HTML on GitHub Pages from `main`. Every pull request builds it, and `tools/docs.py` fails on any
warning but a member left undocumented below the facade.

Every function did not carry a block after all: the one-line functions of the facade in
`MaxMatrix.h` had none, nor did the configuration, the error classes and the enums - what a sketch
reads most. They have one now; a function that only passes a call on takes the block below with
`\copydoc`. `\return -` went from every function that returns nothing, as Doxygen warns of it,
and the README's links to the examples point at GitHub, as Pages has no copy of them.

### 18 Releases and the Library Manager

Version tags, a changelog, and the submission to the Arduino Library Manager -
`arduino-lint --library-manager submit` already passes. After 13, so the first published
version has the API that is meant to stay.

A version is tagged only once `docs/hardware-check.md` has passed on a matrix, and the release says on
which board.

### 19 More of the MAX7219 in the public API

Shutdown and display test as public functions, and the decode mode for 7-segment displays,
which LedControl offers. Today only `RegisterWrite` reaches them. The model from 3 already
knows the registers, so the tests come with it.

As built, `SetShutdown()` and `SetDisplayTest()`, both sent at once whatever auto update is, and
both leaving the buffer and the intensity alone, so that the picture is back when they end. The
decode mode got no function: it turns a digit's byte into the segments of a 7-segment digit, so
on a dot matrix the LEDs no longer show the buffer, which every getter and every drawing function
rely on. `RegisterWrite()` still reaches it for whoever drives a 7-segment display.

That the LEDs really go dark and light up is checked on a matrix with the example `Shutdown`, as
`docs/hardware-check.md` lists it; the registers it writes are the model's, tested against the
datasheet.

### 20 More examples

Besides `Basics` and `ScrollText`: an animation, sprites, more than one text. Each one is
compiled by CI on the Uno, and with 5 it can be watched in the simulator.

The libraries collected in `AndreasBur/MaxMatrix` under `LED/LED Anzeige/Max7219/` suggest
more: `MAX7219_8x8_matrix` has a clock, numbers, a mask and a rotation as examples, the old
Arduino `Matrix` / `Sprite` pair shows sprites as objects of their own. And a `SerialControl`
example that takes the commands from 21 over `Serial`.

`SerialControl` is built. The commands are a class of the library, `MaxMatrixCommand`, rather
than code in the example: so they are tested with GoogleTest, and 21, 26 and the simulator rely
on one implementation of the lines. The sketch feeds it the chars from `Serial` and answers each
line with `ok` or `error`, at 115200 baud. Of the old tool's names, `spaceBetweenChars=` is left
out beside `space=`; `clear` is new.

`Animation`, `Sprites` and `Messages` are built as well. `Animation` bounces a ball off the edges
without blocking `loop()`, each step one picture through `MaxMatrixBatch`; `Sprites` walks a sprite
of its own with two frames across the panel, from beyond one edge to beyond the other; `Messages`
scrolls several texts in turn, each at its own speed, one of them with umlauts. Each runs for two
seconds in the simulator in CI, `simulator/run/<example>`, which fails on a frame the chain cannot
take; what they draw is not compared, as it depends on the host's clock. The clock, the numbers and
the mask of `MAX7219_8x8_matrix` were left out: they show nothing of the library the six do not.

### 21 Control page for simulator and board

`AndreasBur/Led-Matrix` had a Windows tool (VB.NET, WinForms and WPF) that drove the matrix
over a serial port: click an LED to set it, a text to show or to shift, sliders for intensity
and speed. The sketch on the other side (also `MaxMatrix/async/…/Sketch.cpp` in
`AndreasBur/MaxMatrix`) took one line per command: `text=`, `textShift=`, `intensity=`,
`speed=`, `space=` / `spaceBetweenChars=`, `setDot=column,row,value`.

The page from 6 can be that tool again, for both ends: against the simulator over the
WebSocket, and against a real board over the browser's Web Serial API (Chromium-based
browsers), with the `SerialControl` example from 20 on the board. One page, no installer,
no Windows. Inside the simulator, the commands reach the sketch through a simulated `Serial`.
A program of its own beside the page, for Firefox users and without a browser, is 26.

As built, every command goes to the simulator and to the board at once, whichever is
connected, so with `SerialControl` in both the panel shows what the board should. The page
sends `serial LINE` over the WebSocket, the simulator appends the line to the sketch's `Serial`,
and what the sketch prints returns with the next panel; an answer that lights nothing asks for
a panel of its own rather than waiting for the next frame. A click on an LED sends `setDot=`.
The page is served by the simulator on `localhost`, which Web Serial takes as secure, so it
drives a board alone as well; a page on GitHub Pages would be 17. Opening the port resets an
Uno, so nothing goes to the board until `SerialControl` has said `ready`. The Web Serial side is
tested against a fake port under Node, not yet with a board.

### 22 Fast pin access for bit banging

`MAXMATRIX_USE_DIGITAL_WRITE_FAST` changes nothing as it stands. Measured on 2026-10-29
with `digitalWriteFast` 1.3.1 from the Library Manager (ArminJo's, which is what
`arduino-cli lib install digitalWriteFast` fetches):

- `digitalWriteFast` is only fast when the pin is a compile-time constant
  (`__builtin_constant_p`). The pins here are members set at run time, so every call falls
  back to `digitalWrite`: `Basics` is 4316 bytes with the switch on against 4318 off, and
  with `-DTHROW_ERROR_IF_NOT_FAST` the build fails on all four calls (now in `MaxMatrixChain.cpp`)
  ("Parameter for digitalWriteFast() function is not constant"). NicksonYap's variant of the
  header fails that way without being asked to.
- The dependency is not declared: `library.properties` has no `depends=digitalWriteFast`,
  and no test or CI job builds with the switch on.

The old TODO in `AndreasBur/MaxMatrix` already says "SPI und digitalwritefast testen".
Options: drop the switch; or look up port register and bit mask once in `Init()`
(`portOutputRegister(digitalPinToPort(Pin))`, `digitalPinToBitMask(Pin)`) and write them
directly, which is fast with pins chosen at run time. Measure the frame time either way; the
mock from 3 checks that the bits stay the same.

As built, the second, and the switch is gone. `Init()` looks up port and bit of each pin, and a
byte goes out through the port registers with the interrupts held off, as `digitalWrite()` holds
them off; the register's address is read where it is written, since the core reads it from
flash with a statement expression that `decltype()` cannot take outside a function. In simavr a
frame of four modules took 12 600 cycles through `shiftOut()` and takes 2 600 to 3 500 now, about
four times as fast; flash grew by 6 to 36 bytes per example, RAM by 6. simavr's SPI is no faster
than the old bit banging, so it says nothing of the SPI path, whose code did not change but for
chip select. The mock now follows the pins bit by bit, as SimulatorAvr does, and counts a port
written with the interrupts on as an error. Not run on hardware yet.

### 23 The library keeps the shift timing

Every sketch times `ShiftTask()` itself: `ScrollText` with `millis()`, the old sketches with
a TimerOne interrupt that set a flag. A speed setting in the library and a `ShiftTask()` that
is called on every `loop()` and decides itself whether a step is due - as `setSpeed` and
`displayAnimate()` in MD_Parola - takes that out of every sketch. The interrupt must still
only set a flag: a transfer from inside an ISR would cut into an SPI transaction of the
sketch.

As built, `SetShiftInterval()` takes milliseconds per column, as `setSpeed` in MD_Parola does,
and starts at `MAXMATRIX_SHIFT_INTERVAL_INIT_VALUE`, 50. So the library keeps the pace out of
the box; a sketch that timed itself at 50 ms or slower, as `ScrollText` and the README did,
behaves as before, and one that wants a step on every call sets 0. The first step comes on the
first call after `SetTextWithShift()`; a late call takes one step and does not catch up, so
that the text never jumps after `loop()` was held up. Starting a text over by itself was left
for 12, beside the text effects.

### 24 No pause for a skipped char

A char that is not in the font is skipped while shifting, but `StringShiftTask()` spends a
whole `ShiftTask()` call on it and sends nothing, so the text stands still for one step per
unknown char. Found while porting the tests (#5): `"a\x01b"` takes one call more than `"ab"`
for the same frames. The fix is to read on to the next known char or the end of the string
within the same call.

*Done when* `UnknownChars` also compares the number of `ShiftTask()` calls, and that check is
red without the fix. If 23 lands first, check whether its timing still shows the pause.

### 25 Matrix orientation apart from module orientation

Two settings, as first planned (the commented-out `MaxMatrixMatrixOrientation` in
`MaxMatrix.h`):

- the module orientation 0, 90, 180, 270 turns every module in its place;
- the matrix orientation 0, 180 turns the whole panel, module order included, for a board
  mounted upside down.

Today the module orientation 180 does what the matrix orientation 180 should, as the model
in 4 showed: 90 and 270 turn each module, 180 the panel. So there is no way to turn a
module by 180 degrees in its place, and `GENERIC` modules with the input on the right
cannot be shown upright. With the split, the four rotations each fit one module
(`DR0CR0RR1`, `ICSTATION`, `GENERIC`, `FC16`), and every one of them also mounted upside
down. The module orientation 180 changes meaning; a sketch that uses it today switches to the
matrix orientation 180.

*Done when* `MaxMatrixModuleTest` covers all eight combinations of the two settings, each with
its wiring and input side, and the README table lists them.

### 26 Control program for Linux and Windows

The control of 21 as a program of its own, beside the page: for a browser without Web
Serial, and for whoever wants a program rather than a page. wxWidgets in C++, as Wordclock's
simulator window. It drives a board over its serial port and the simulator over TCP, with the
lines of 21 (`text=`, `textShift=`, `intensity=`, `speed=`, `space=`, `setDot=column,row,value`),
so that to the program both ends look alike, and to the sketch the program and the page.

- **Serial port:** a small class of its own, over `termios` on Linux and
  `CreateFile`/`SetCommState` on Windows, rather than libserialport: one port, text only, and
  no further dependency.
- **Simulator:** a plain TCP port beside the WebSocket of 6, which takes the same lines as the
  simulated `Serial` of 21. wxWidgets has `wxSocketClient`, but no WebSocket.
- **A thin window:** the commands, the protocol and the connections are classes without
  wxWidgets, tested with GoogleTest like the rest. The window itself is checked by hand, or
  under `xvfb-run` in CI.
- **Dev container:** wxWidgets from apt in the `Dockerfile`; showing the window needs a
  display from the host, which WSLg gives the `wsl2` variant and the `linux` variant has to
  forward.

How it is shipped, a Windows `.exe` and an AppImage, is decided with 18.

As built, the window follows the old tool's layout, in English as the rest of the repository, but
for its two tabs: every LED of the panel on top, rather than one module at a time, the text with the
intensity and speed sliders below it, and on the right the board, the simulator and a log. The old
tool only sent; the panel here shows what the board shows, as SerialControl answers `picture`, up
to twenty times a second, and a SerialControl that starts takes the window's settings, so that the
window and the matrix agree. For that `MaxMatrixCommand` answers every line itself, on a `Print`,
rather than leaving `ok` and `error:` to the sketch, which would have had to know that `picture`
answers in their place; SerialControl grew by 152 bytes of flash and no RAM. Then a stroke with the
button held paints every LED it passes, and the field counts the bytes the text may still take, so
that a line too long is not sent. Like the page,
it sends every command to both ends, whichever is connected, and nothing to a board until
SerialControl has said `ready`; the simulator's sketch said so before the program connected, so
there it is not waited for. The simulator's TCP port is `--tcp PORT`, in both simulators, with one
client at a time. Opened on Linux against the simulator, under Xvfb: text, LEDs and a simulator that
stops. Not yet on Windows, where only the serial port and socket code are compiled, with MinGW, and
not yet with a board.

*Done when* the program drives a board running `SerialControl` and the simulator, built from
the same CMake on Linux and Windows, its classes without a window have tests, and the PR says
on which systems and boards it ran.

After 20, which defines the lines and `SerialControl`; beside 21, which uses the same lines.

### 27 Errors that say what went wrong

`stdReturnType` says only that a call failed, and as `E_OK` is 0, `if(matrix.SetDot(…))` is
true on an error. Five reasons lie behind `E_NOT_OK` today: a coordinate, module or intensity
out of range, a char the font lacks, a `NULL` text, and in `MaxMatrixCommand` a value that is
empty, no number or too large. The command answers all of them with
`MAXMATRIX_COMMAND_INVALID_VALUE`, and no example checks a return value at all.

- **One flat enum of one byte**, `MaxMatrixError`, in a wrapper with `IsOk()` and no
  conversion to `bool`. A getter of a single value returns the value and the error together
  (`MaxMatrixResult<T>`) rather than through a pointer; both fit into registers on the AVR.
  `GetRow()` and `GetSprite()` keep their pointer, as C++ cannot return an array.
- **`GetErrorText()`** returns the text from `PROGMEM` as a `__FlashStringHelper const*`, which
  `Serial.print` reads from flash. A sketch that does not call it pays nothing; the linker
  drops it. `MaxMatrixCommand` passes the error on, so that `SerialControl` and the page of 21
  can say what was wrong.
- **`MAXMATRIX_DEV_ERROR_DETECT`**, `STD_OFF` by default, as the DET of AUTOSAR Classic: where
  a check fails, the library reports the function and the error to a `weak`
  `MaxMatrixReportError()`, so that a sketch which checks nothing still learns where it went
  wrong. The default prints on `Serial`, a sketch may define its own. `SerialControl` keeps the
  default, as the page shows any line and reads only `ready`. Switched off, the preprocessor removes every call. The Arduino IDE
  has no debug build and does not pass a sketch's defines to the library, so it is switched in
  `MaxMatrixConfig.h` or with `--build-property "compiler.cpp.extra_flags=-D…"`
  (`build.extra_flags` carries the USB flags of some boards). The tests build a third variant
  with it on and check that every error is reported, once, under the name of its function.

Drawing clips, decided first because it decides how many errors there are: `SetDot()`,
`SetColumn()` and `SetRow()` take `int16_t` as `SetChar()` does, leave out what lies off the
panel and return nothing, as `embedded-graphics` in Rust and Adafruit GFX's `drawPixel()` do.
Out of range is left for the getters, the intensity and the commands; `MaxMatrixCommand` checks
the coordinates it is sent itself, so that a typed line that would do nothing says so.

In four steps, a PR each: drawing clips; the enum, the wrapper and `MaxMatrixResult<T>`;
`GetErrorText()` with the reason in the answer of `SerialControl`, after 21 is merged, as the
page of 21 reads those answers; `MAXMATRIX_DEV_ERROR_DETECT`.

The alternatives weighed, AUTOSAR's error domains and Rust's enums among them, and what each
costs on the Uno are in `docs/error-handling.md`.

*Done when* every function that can fail says why, the tests check each reason in both
variants and with the switch on, and the PR gives flash and RAM of every example against
today.

### 28 Errors and containers from Utl

27 set error domains aside, as their vtables cost RAM and keep their texts linked. The library
[Utl](https://github.com/theAndreas/Utl) has since built the domain by its address out on its
own, and found a way around both: a GCC plugin that moves the vtables into flash, leaving 2 bytes
of RAM a group, and a switch that leaves the texts out. It also brings what avr-gcc lacks of the
standard library: `array`, `span`, `optional`, `string_view`, and a `flash_string_view` that
compares a line in RAM with a keyword in flash. What it showed is in `docs/error-handling.md`,
"Tried out: the domain by its address, in Utl".

To decide is whether MaxMatrix takes it over:

- `MaxMatrixStatus` and `MaxMatrixResult<T>` would become `utl::Status` and `utl::Result<T>`, with
  a group `MaxMatrixError` of its own. Errors from outside the library, a sketch's own commands or
  a transfer that can fail, would then pass through the same type.
- `MaxMatrixCommand` compares the lines it is sent with `strcmp_P()` by hand; `string_view` and
  `flash_string_view` would do that, and `span` could carry the picture buffers.
- Against it: a dependency (`depends=Utl`) for every user, a style apart from the conventions
  here, as Utl follows Google's, and the RAM of a vtable per group for a sketch built without the
  plugin.

After Utl is released, as a dependency has to come from the Library Manager. *Done when* it is
decided, and if taken, the examples' flash and RAM against today are in the PR.

Dropped, after a prototype that was not merged; its numbers are in `docs/error-handling.md`, "Tried
out: MaxMatrix on Utl". The vtable and the texts linked into every sketch that draws text, 144 to
166 bytes of flash, are gone with Utl's groups without `virtual` (Utl #24, #25): a sketch that
prints no error is where it is today. So are the warnings at every dropped status (Utl #27) and the
mix of names (#44). What stays: a sketch that prints errors pays more, `SerialControl` 378 bytes of
flash and 8 of RAM, as an error is 3 bytes where an enum is one and the texts are looked up at run
time; and every user installs Utl. What it buys, one type for errors from several sources, has no user here, as
every error comes from the library itself.

Taken up again when an error comes from outside the library, from commands a sketch registers or a
transfer that can fail, such as I²C with a NACK; the wrapper is kept so that a sketch would not
change. The containers alone, `string_view` and `flash_string_view` for the commands, were not
measured and could be taken without the errors.

### 29 The real binary against the model, in simavr

The tests and the simulator build the library with the host's `g++`, against the mock; what the
Uno runs - `avr-gcc`'s code, the bit banging with `shiftOut()` and the SPI peripheral - is only
compiled, never run. simavr runs it: the `.elf` of an example, on a simulated ATmega328P, as Utl
runs its `SelfCheck`. A program on the host would load it with simavr as a library, hang the
MAX7219 model of `test/mock/Max7219.h` on the pins (DIN, CS and CLK, or the SPI output), and
compare what lights up with an expectation in the format of `simulator/Basics.txt`, for any of the
eight wirings and both transfer paths.

Simulated time is exact, so a moving example can be checked at a fixed time as well, which the
simulator on the host clock cannot. It needs no account, unlike Wokwi in CI (11). It does not
replace a run on a board: the timing of a real MAX7219 and its wiring are not simulated.

As built, `build/SimulatorAvr --elf FILE` is the simulator of 5 for the `.elf`: simavr runs it, and
its pins, its SPI output and its UART drive the `mock::` variables the Arduino stand-in drives, so
that the panel, the terminal and the page work unchanged, `SerialControl` included. The model now
shifts bit by bit, as the MAX7219 does, since bit banging clocks single bits; a byte is eight of
them. CMake builds every example with `arduino-cli`, with bit banging and with SPI, and the tests
`avr/` compare each panel at a simulated time with `simulator/EXAMPLE.txt`: both transfer paths
light the same, and the panels are the ones the examples are meant to show. Bit banging with the
low bit first fails all six of its tests. The CI job "Examples in simavr" runs them.

### 30 Documentation in the style of Utl

The comments followed a style of their own: banners around every section and function, a name
after every closing brace, and the Doxygen blocks of a function at its definition in the `.cpp`,
where a sketch's author does not look, in columns and in lower case. Utl has a style written
down in its `docs/documentation.md`; MaxMatrix takes it, so that every project documents alike.

In steps, each its own pull request: the banners go and the header of a file becomes the one of
Utl, and the rules move into `docu/Documentation.md`, with clang's `-Wdocumentation` reading
every block; then the blocks of the facade, of `Command/`, of the errors and the configuration
move into the headers and are written anew; then those of the parts below; then those of the
simulator.

The facade and the parts below went in one step, #48, not two: the facade takes most of its texts
from MaxMatrixPanel and MaxMatrixFont with `\copydoc`, and would have shown their old texts until
the next one.

### 31 A shifting text that starts over

`ScrollText` started its text again itself, whenever the state was `MaxMatrixState::kReady`; a
sketch that scrolls a text without end, the most common one, had to know that. Taken out of 12,
where the rest of its ideas stay.

As built, `SetTextWithShift(text, true)` starts the text over with its first char in the same step
that would have ended it, so no column comes between its end and its start, where the restart in
the sketch had one; a few spaces at the end of the text keep the two apart. `StopShift()` ends it,
or any shift, with the picture as it stands, which a text without end needs and no function did
before. A text without a char of the font ends at once rather than reading itself over and over.
It costs 2 bytes of RAM for the start of the text, in every sketch, and 4 bytes of flash in a
sketch that shifts no text. `ScrollText` became 44 bytes smaller without its own restart,
`SerialControl` 42 larger, and `Messages` 124, of which 80 because avr-gcc now inlines
`SetTextWithShift()` at both calls of `Show()`, as an attribute `noinline` showed; one was not
added for a choice of the compiler's.

### 32 The column shifted in and out

MD_MAX72XX asks a callback for the column a shift brings in and tells another the one that falls
out, so that a sketch can run a band of any length, from flash, a sensor or a calculation, and
pass on what leaves the matrix. Taken out of 12.

Decided on 2026-11-06: no callbacks. `ShiftLeft(column)` and `ShiftRight(column)` take the column
that comes in and return the one that falls out. Two function pointers would have cost every
sketch 4 bytes of RAM and an indirect call per column, for one use the column as an argument does
not cover: reporting the columns the shifting text pushes out, to a second chain behind the first,
which since 14 is one longer chain. Up and down take no row, as a row of the panel is wider than a
byte.

As built, the bools of the shifts, `rotate` and `fill_with_zero`, became `MaxMatrixShiftFill`:
`kZero`, `kRotate` and `kKeep`, for all four directions. A literal such as `ShiftLeft(0x81)` was
ambiguous between a `bool` and a `byte` and did not compile; an `enum class` takes no `int`. The
two bools also had a combination without meaning, `fill_with_zero` with `rotate`, and up and down
had no keep. The text shifts by the column as well, so that a sketch that only shifts text does
not link the fills. The new example `Band` runs a heartbeat from flash.

### 33 A font checked against its length

`SetFont(uint8_t const* font)` of 15 checked only the header, as the format of MD_MAX72XX holds
no length. A header that promised more chars than the array held was taken, and `GetGlyph()`
walked on past its end, through whatever lay behind it in flash, and on ARM into undefined
behaviour. Nor could a pointer tell flash from RAM: a font without `PROGMEM` compiled, and on the
Uno was read from flash at its RAM address.

`SetFont()` now takes the array, `template<size_t Size> SetFont(uint8_t const (&font)[Size])`, as
`GetRow()` and `SetRow()` take theirs, and `CheckFont(font, size)` walks every char once: each has
to fit into the array, and the last has to end it. A font it took cannot lead `GetGlyph()` past
its end, which keeps walking without a bound, and the length is not kept, so it costs no RAM. A
font in RAM fails as well, almost always, as the bytes in flash at its address would have to add
up to its length exactly. A pointer no longer compiles; `SetFont(font, size)` takes a font from a
table of fonts. `kMaxMatrixDefaultFont` is declared with its length, 614, for the template.

Measured on the Uno: every example is the same size, as none sets a font; a sketch that sets one
takes 52 bytes more flash and no RAM.

### 34 On the template embedded-cpp-template

The checks, CI and the dev container from the copier template
[embedded-cpp-template](https://github.com/theAndreas/embedded-cpp-template), which Utl and
Wordclock share, so that a change to one reaches the others with `copier update`. What is
MaxMatrix's own stays its own: the variants, the simulator, the tests in simavr (`make avr`), the
control program, the pictures of `docs/wiring/`. The template's tools replace `tools/apt-install.sh`,
`cross-clang-tidy.py`, `east-const.py`, `doc-indent.py` and `docs.py`, and its
`docs/documentation.md` `docu/Documentation.md`, as 30 meant it to.

In small steps, as the template checks more than MaxMatrix did: clang-format once, the warnings
of `-Wconversion`, `-Wsign-conversion` and `-Wshadow`, and of clang-tidy what the groups
MaxMatrix checked before find. The other groups wait for 35 and 36.

### 35 Version 2.0.0: a namespace, and constants for macros

The classes in a namespace `max_matrix`, without the prefix: `max_matrix::Matrix`,
`max_matrix::MatrixOf<4>`, `max_matrix::ModuleType::kFc16`, as the template's coding-style.md asks
of a library (F-9) and Utl does. The macros that are constants become `constexpr` in it, which
takes most of the some 670 places clang-tidy's groups find in `src/`; what a sketch sets with
`-D` stays a macro. The parts below the facade go into `max_matrix::internal`. A sketch has to
change its names: no aliases for the old ones, a clean break, version 2.0.0.

In two pull requests, released together as 2.0.0: first the namespace, the names without the
prefix and `max_matrix::internal`; then the macros that are constants as `constexpr`.

### 36 The template's checks, one group at a time

`.clang-tidy` turns off, for now, the groups of the template that MaxMatrix did not check before
34: `cppcoreguidelines-*`, `google-*`, `house-*`, `misc-*`, `modernize-*`, `portability-*`,
`readability-*` but three, and `bugprone-signed-bitwise`. After 35, each comes on in a pull
request of its own, with what it finds fixed, and leaves the list.

What each group found on 2026-11-11, after 35, with clang-tidy 23 as `make tidy` runs it: the
library and the examples in the three variants, the tests and the host code. A place reported
under two names, as `google-readability-braces-around-statements` and
`readability-braces-around-statements`, counts in both groups.

| Group | All | `src/` | `examples/` | Tests and host code |
|---|---|---|---|---|
| `portability-*` | 0 | 0 | 0 | 0 |
| `house-*` | 18 | 11 | 0 | 7 |
| `bugprone-signed-bitwise` | 94 | 30 | 1 | 63 |
| `google-*` | 133 | 30 | 5 | 98 |
| `misc-*` | 518 | 91 | 57 | 370 |
| `modernize-*` | 595 | 29 | 3 | 563 |
| `cppcoreguidelines-*` | 719 | 102 | 21 | 596 |
| `readability-*` | 776 | 148 | 50 | 578 |

They come on in this order, the smallest first: each pull request stays one a reviewer can
read, and what an early group fixes, a later one no longer finds, as the braces both `google-*`
and `readability-*` ask for. Some 510 of the places of `cppcoreguidelines-macro-usage` and
`modernize-macro-to-enum` lay in `test/mock/binary.h`, the stand-in for the core's `B00000001`
and its kin, which `tools/tidy.sh` means to leave out with the rest of the mock but reached
through the tests' header filter. CMake now includes the mock as `SYSTEM`, as the board
includes the core it stands in for: neither clang-tidy nor the compiler reports what lies in
its headers, which took the 513 places of the two checks in `binary.h`, seen from
`MaxMatrixTest.cpp`, to none, and `bitRead()` is the core's macro again. The mock's `NOLINT`s
stay, as clangd reads a header of the mock open in the editor as a file of its own, and
`bitClear()` stays a function, as `-Wconversion` reports a macro where it is expanded, which
`SYSTEM` does not cover. The model of the MAX7219 is no stand-in but our own code, so it
lies in `test/model/` instead, included as every header of the tests and checked as they are;
its source, which `tools/tidy.sh` left out with the mock until then, had 19 places to fix.

`readability-*` came on last, at first without its `function-size`,
`function-cognitive-complexity` and `magic-numbers` in the host code, `simulator/`, `control/`
and `docs/wiring/`; a pull request of their own then named the 65 sizes, ports and constants of SHA-1,
and split the long functions. Two of the window's functions keep a `NOLINT`: wxWidgets tabs
through the controls in the order they are made, which splitting them would change, and only a
look at the window shows.

### 37 Files named as their class

35 put the classes into `max_matrix` without the prefix, and left the files as they were:
`internal::Panel` lay in `Matrix/MaxMatrixPanel.h`, which F-3 of coding-style.md does not allow.
The files in the folders of `src/` now take the name of their class, `Matrix/Panel.h`,
`Font/Font.h` and so on. Those at the root keep the prefix: `MaxMatrix.h`, as a sketch includes
it by the library's name, and the others because Arduino puts `src/` on the include path of
every sketch and library built with MaxMatrix, where an `Error.h` or `Config.h` would meet
another library's; a file in a folder is included with the folder's name. A sketch notices
nothing, as it includes `MaxMatrix.h` only.

### 38 Results that must not be ignored

FN-10 of coding-style.md marks a result that must not be dropped, as an error, with
`MAXMATRIX_NODISCARD`: `[[nodiscard]]` from C++17, GCC's `warn_unused_result` before it, chosen by
`__cplusplus` in a header of the library's own; a result dropped on purpose goes to `Discard()` of
that header, with the reason in a comment. MaxMatrix has neither yet, so `Status` and
`Result<T>`, the reasons a call failed, can be dropped without a word, and
`modernize-use-nodiscard` is off: it would write `[[nodiscard]]`, which does not compile as
gnu++11. With the header, the library's results that say why a call failed are marked, the
host code's as the check finds them, and the check comes on with `ReplacementString` naming the
macro. `make examples` alone sees what avr-gcc 7 reports through a cast (testing.md).

As built, `src/MaxMatrixAttributes.h` holds the macro and `Discard()`, named as the other headers at
the root of `src/` rather than `max_matrix/attributes.h` as FN-10 has it, since Arduino puts `src/`
on the include path of every library a sketch is built with. Marked are the results whose drop is
a mistake: the getters, the `Result<T>` ones and the `const` ones `modernize-use-nodiscard` finds,
as `IsOk()`, and the `Status` the parts below `Matrix` pass on. Not a setter's `Status`, as of
`SetText()` or `SetIntensity()`, which a sketch drops when it has no one to tell, nor what
`Command::Feed()` returns, as it answers on its `Print` itself: the examples are unchanged, which is
why Utl #27 took the attribute off its `Status` as well. The library dropped one result on purpose,
a char the font lacks while a text shifts in, and hands it to `Discard()` now. The check is on, and
found 29 places in the host code.

Measured: avr-gcc 7.3, GCC 15 and clang 21 take `[[nodiscard]]` in gnu++11 as well, so the reason
given for keeping the check off was wrong. And `warn_unused_result`, as FN-10 has it before C++17,
made every example 10 to 30 bytes of flash larger on the Uno, from the marks in `internal::Text`
and `internal::Panel`, while `[[nodiscard]]` left every example as it was, to the byte. So the
macro is `[[nodiscard]]` wherever `__has_cpp_attribute` says the compiler has it, and
`warn_unused_result` only elsewhere, against FN-10, which chooses by `__cplusplus`; the template
should follow. clang warns of `[[nodiscard]]` before C++17 only under `-Wpedantic`. A test compiles a dropped
`GetColumn()` in both standards and passes only on the compiler's warning. CMake first wrote it into
the build folder, as `tools/tidy.sh` read every file below `test/` but `compile_fail/` from the
database of the tests, where a file that has to warn has no place; since template v0.7.0 it is
`test/compile_warn/DroppedGetColumn.cpp`, which `add_compile_warn_tests()` builds and clang-tidy
leaves out. The model of the MAX7219 and the
simulator's hosts have `src/` on their include path now, for this header alone.

### 39 MC/DC coverage

`make coverage` measures lines, functions and gcov's branches of `src/`, and fails at no figure:
TS-4 asks for every line and branch, which the review checks. GCC 14 and later measure MC/DC
with `-fcondition-coverage`, whether each condition of a decision alone turns its outcome, and
gcovr 8 reads it. The coverage preset and `tools/coverage.sh` are the template's, so this
goes into embedded-cpp-template first and reaches MaxMatrix, Utl and Wordclock by
`copier update`; whether a figure then fails the build is decided there as well.

Decided on 2026-11-13: `make coverage` fails below 100 % of lines, branches and conditions of
`src/`, an exclusion only by `GCOVR_EXCL_*` with its reason, as TS-4 has it. Measured here first,
with GCC 15 and gcovr 8.8: 6 lines, 9 branches and 11 of 394 conditions no test reached, so
MaxMatrix closes them before the template: the column of a module, a rectangle with a width but
no height and the other way round, a bitmap less than a module high at the top, a column far
above the panel, a char stopped while it shifts in, `setDot=` with one number, and the library's
own report, which the other tests replace, in a binary of its own. A mutation of the bitmap at
the top, a whole column for any height at row 0, passed every other test, though gcov counted its
condition as shown already.

As built, template v0.7.0 adds `-fcondition-coverage` with GCC 14 and later, and
`tools/coverage.sh` fails below 100 % of each of the three and lists the lines and branches
missed; gcovr names no line for a condition, so the HTML report in `build/coverage/html/` shows
those. The same release chooses the template's nodiscard macro as 38 found, and brings
`add_compile_warn_tests()` for the case of 38.

### 40 Braced initialization checked

T-3 of coding-style.md has every variable initialized in braces, `int count{0};`, which refuses a
narrowing conversion. Only the member initializer list was checked, by `house-braced-member-init`;
a variable was left to review.

The template's second check, `house-braced-var-init` of embedded-cpp-template v0.6.0, checks
variables and a data member's default as well, with a fix-it where braces mean the same and none
where an argument narrows or an explicit constructor would be considered. It reported some 570
places here; most took the fix-it, and where braces would refuse a narrowing the conversion is
written out. An `auto` takes braces too: avr-gcc 7.3 in gnu++11 deduces `auto x{1}` as the `int` of
N3922, as `MaxMatrixError.cpp` compiles for the board. v0.6.0 also rewrote a text in a C array, `char const kName[] = "font";`, which
`modernize-avoid-c-arrays` then reported, as it allows a text only with `=` (T-20); found on
this update, the template leaves such a text alone since v0.6.1. The fix-its were taken with the
board's flags, where an `int` has 16 bits; one in `Shapes` narrowed on the host, which only the
simulator's build showed.

### 41 The template's rules that review checks

34 to 40 made the code pass every rule of the template that a tool checks. The rules that
`docs/` marks "Review", 53 of coding-style.md, 25 of testing.md, 84 of misra.md and 7 of
`targets/avr.md`, were never gone through one by one: they held as far as each pull request's
author and reviewer saw them.

Decided on 2026-11-14: where the project's notes in `AGENTS.md` say otherwise, the template's
rule wins, and the notes change with the code:

- **T-17, no `byte`.** A byte that is a number, as a coordinate, a count or an intensity, is a
  `uint8_t`; one that is raw data, as a column of the buffer or a row of a glyph, a type that is
  no number, by M-3. `std::byte` is C++17 and avr-gcc brings no standard library, and MaxMatrix
  depends on neither the ETL nor Utl (28), so the type is MaxMatrix's own: a class
  `max_matrix::Byte` with the interface of `std::byte`, not the `enum class` T-17 names, as an
  `enum class` cannot be made from a number in braces before C++17, `Byte{0x3C}`, which a sketch
  would have to write as a `static_cast` (tried with avr-gcc 7.3 and GCC in gnu++11). Being no
  number, it keeps a column and its value from being swapped, the reason
  `bugprone-easily-swappable-parameters` is off. It is named `Byte` against the names of
  coding-style.md, which give a type that mimics the standard's its name: a `max_matrix::byte`
  would meet Arduino's `byte` in a sketch that is `using namespace max_matrix`. Not taken from
  Utl, which is in no Library Manager yet and would be a dependency for every user for one type;
  Utl gets a `utl::byte` of its own, and the template's T-17 the class for C++11, once MaxMatrix
  has measured it. What it costs on the Uno is measured on a prototype before it is built.
- **F-10, ASCII only.** A non-ASCII char in a string is written as its bytes in escapes; an escape
  takes every hex digit after it, so a string goes on in a literal of its own:
  `"\xC3\x96" "fen"`. In a comment the char is named, as `A umlaut`.

A first look found, besides those two:

- T-17: `byte` in 248 lines of `src/`; and T-20: `Sprite` is a C array.

  T-20 went further than `Sprite`: `src/.clang-tidy` and `examples/.clang-tidy` turn its two
  checks off for the library and the examples, as avr-gcc has no `std::array`, which M-3 no
  longer accepts as a reason. Turned on, they reported 16 C arrays and 41 places of pointer
  arithmetic. Decided on 2026-11-14: T-20 holds everywhere, also for what a sketch hands in,
  as 3.0.0. A font or a bitmap is written `constexpr auto kFont PROGMEM{max_matrix::make_array<uint8_t>(...)}`,
  its values as MD_MAX72XX writes them. Measured with avr-gcc 7.3 on a font of 1501 bytes: in
  flash, as large as the C array; `to_array<uint8_t>({...})` of C++20 does not compile there,
  as GCC 7 does not take the size from a list of `int` into an array of `uint8_t`, and Utl's
  `make_array()`, which takes the type from the first value, refuses every `int` after it as
  narrowing. In four pull requests: `array` and `make_array()` with `Sprite` as a struct; the
  arrays inside the library; what a sketch hands in, with the examples and the docs; a `span`
  for the pointer arithmetic, and the two files go.

  As built, the first: `max_matrix::array` and `make_array<T>()` in `Utility/array.h`, by M-3,
  only with what is used. A value that does not fit `T` stops the build, also in a sketch,
  which Arduino compiles with `-Wno-error=narrowing`. `Sprite` is a struct of its width, its
  height and an array of its columns, `Sprite const kInvader{5, 5, {{0x16, ...}}}`, and the
  enum that indexed its bytes is gone. Every example is the same size in every variant. Its
  columns stay numbers, as the sketch writes them beside its width and height, against T-17,
  which the review of T-17 may take up. For others: Utl could have `make_array<T>()` beside
  its own, where `make_array<uint8_t>(uint8_t{1}, uint8_t{2})` would then match both; and the
  template's `add_compile_fail_tests()` expects a `static_assert`, which a value out of range
  cannot give, as it is a function's argument, so `CMakeLists.txt` runs `test/compile_fail/`
  itself.

  As built, the second: the line and the text of `Command`, the pair that changing the
  orientation swaps, the buffer of `MatrixOf` and the table of error texts are arrays, the
  table made with `make_array()`. The pair stays uninitialized, against T-13: cleared first, it
  made every example 10 to 12 bytes larger. Every example is the same size as before.

  As built, the third, decided on 2026-11-14 before the arrays of a sketch, so that what took a
  pointer and a length gets its final form once: `max_matrix::span`, and every font, bitmap,
  row, buffer and text the library takes is one. `SetText("Hi")` and an array still compile;
  a text known by a pointer goes with its length, `{text, strlen(text)}`, and ends at its null
  character or at the end of the span, so that a buffer without one is not read past its end.
  `Matrix` takes its buffer as a span whose length gives the modules, so the constructors have
  four parameters; `Chain` keeps no count of its own. `DrawBitmap(x, y, height, bitmap)` puts
  the height before the bitmap, as an old call with a width after it would compile and draw
  the width as the height. `Command` walks its own line by byte positions, as it always ends
  with a null character: by spans, SerialControl was 232 bytes larger.

  Measured on the Uno against the second step, in all three variants alike but `Messages` with
  `MAXMATRIX_DEV_ERROR_DETECT`, 138 bytes:

  | Example | Flash | RAM |
  |---|---|---|
  | Shapes | +24 | +7 |
  | Sprites | +48 | +7 |
  | Animation | +56 | +7 |
  | Band, Messages | +60 | +7, +15 |
  | Basics | +104 | +7 |
  | ScrollText | +146 | +7 |
  | Shutdown | +220 | +7 |
  | SerialControl | +334 | +7 |

  A span is 4 bytes on the Uno where a pointer is 2: the font, the glyph and the text that
  shifts in, and the buffer, 7 bytes of RAM, which the constructor of a global `Matrix` zeroes
  one store each; a text checks its end and its null character; sizes are 16 bits. Taken on
  2026-11-14, against keeping C strings for texts.
  avr-gcc 7.3 crashed on `Text.h` alone, as the check of self-contained headers compiles it
  with `-Os`, `-Wnonnull` or `-Wrestrict` and `-fsyntax-only`, where the span of the default
  font was made inline; it is made in `Text.cpp` now. A real compile never crashed.

  As built, the fourth: a font, a bitmap and a row of a sketch are a `max_matrix::array`, made
  by `make_array<uint8_t>()`, `kDefaultFont` among them, and the examples, the docs and the
  tests write them so. `src/.clang-tidy` is gone, and `examples/.clang-tidy` no longer turns
  T-20's checks off; a text in quotes is the one C array left, as T-20 allows. Every example
  is the same size as after the third step. T-20 holds everywhere now.
- F-10: umlauts in `Font/Font.h`, `Font/Font.cpp`, the example `Messages`, `FontTest.cpp` and
  `simulator/test/TcpTest.sh`.
- FN-15: `Batch` holds its `Matrix` by reference, where the rule asks for a `reference_wrapper`;
  why no check reported it is to be found out as well. As built, `Batch` holds it in an
  `internal::reference_wrapper` of MaxMatrix's own, by M-3: avr-gcc brings no `<functional>`,
  and MaxMatrix depends on neither the ETL nor Utl, whose `utl::reference_wrapper` it follows
  without what nothing here calls. Every example is the same size in every variant. No check
  reported it, as `cppcoreguidelines-avoid-const-or-ref-data-members` of clang-tidy 23 leaves
  out a class whose assignment is deleted, as `Batch`'s is: the check follows the reason of
  the rule, assignability, where the rule says never. The template names that gap in the
  rule's "Checked by" since v0.10.1, and leaves such a class to review. `Batch` was the only
  such member in the repository.
- F-5: `misc-include-cleaner` is still off, with some 540 places, waiting for the pull request
  36 named for it. As built, it is on, and every file includes what it uses: some 175 includes
  in 59 files, and 7 that nothing used are gone. The C library's headers are written as
  `<stdint.h>` and `<stddef.h>`, as the template and Utl write them, since avr-gcc has no
  `<cstdint>`. `MaxMatrix.h` exports the headers whose names a sketch uses, with
  `// IWYU pragma: export`, so that a sketch includes it alone and, of avr-libc, what it uses
  itself: `<stdint.h>`, and `<avr/pgmspace.h>` where it keeps a table in flash.
  `MaxMatrixTestSupport.h` exports `MaxMatrix.h` to the tests, which must see the library after
  `#define private public`. The mock has avr-libc's `avr/pgmspace.h`, `avr/io.h` and
  `avr/interrupt.h`, as the core has them, so that a file of the library includes the same
  header on the host and the board.

  Where include-cleaner takes for a name's provider a header that a public one includes,
  `IgnoreHeaders` leaves it out, as the template does for `avr/io*.h`, decided on 2026-11-16
  against a NOLINT on each of some 20 lines: `avr/common.h`, where `SREG` is, which the
  template's pattern missed as well and has since v0.12.1; glibc's `bits/` and
  `sys/poll.h`, Linux's `asm-generic/`, and the GTK port of wxWidgets. Six includes that the
  check takes for unused stay, with `// IWYU pragma: keep`: four of wxWidgets that only include
  the port's header, `<sys/time.h>` for `timeval`, and `MaxMatrixConfig.h` in
  `MaxMatrixErrorReport.cpp`, whose switch the variant with `MAXMATRIX_DEV_ERROR_DETECT` sets
  with `-D`. Every example is the same size in every variant.
- S-5: the reasons in `.clang-tidy` for `bugprone-easily-swappable-parameters` and
  `bugprone-too-small-loop-variable` name `MaxMatrixChain` and `MAXMATRIX_NUMBER_OF_COLUMNS`,
  which are gone. As built, every check the project turns off was run again with clang-tidy 23.
  `bugprone-too-small-loop-variable` found nothing in `src/` any more, but eight loops of the
  tests, `docs/wiring/` and the simulator that counted to a size in a `uint8_t`, against T-1: they
  count in `size_t` now, and the check is on. `cert-err33-c` found one call left, whose result
  goes to `Discard()` now, and is on as well. `bugprone-easily-swappable-parameters` still
  reports coordinates and pins; its reason names them as they are now, and it waits for the
  review of FN-16. The reason given for `readability-*` went, as 36 turned the group on.
  `bugprone-dynamic-static-initializers`, an exception of the template's, reports one place
  only, the declaration of `kDefaultFont` in `Font.h`, which carries its `NOLINT`; on the
  board it does so even with the definition `constexpr`, as the other files cannot see it.
  The template dropped the exception in v0.10.1, so the check is on here as well.
- FN-16: `bugprone-easily-swappable-parameters` is off. Turned on, it reports 20 places: the
  three pins of `internal::Chain`, a port and its mask, the coordinates of the shapes and of
  `internal::Text::SetChar()`, a register's address and value, and the host code's own. It
  sees none of the facade, whose functions pass their parameters on in one call, which the
  check takes for parameters used together; the pins of `Matrix`, `SetDot(x, y)` and a module
  beside its column, `GetColumn(module, column)`, which swapped are as valid, it leaves to
  review. Decided on 2026-11-17: a type for each pin, `DataInPin{11}`, `ChipSelectPin{10}`
  and `ClockPin{13}`; a `struct Point` for the coordinates, `DrawLine(Point, Point)`, at
  first of two numbers, which kept x and y swappable, and the same day of a type for each,
  `Point{X{3}, Y{2}}`, with a rectangle by two opposite corners rather than a corner and a
  size, which would want two types more; a type `Module`; and an `enum class` for the
  registers. What no sketch sees is weighed place by place. A pull request each, and the
  last turns the check on.

  As built, the first: the registers are `max7219::Register`, and `RegisterWrite()` takes
  one, `RegisterWrite(max7219::Register::kIntensity, 5)`; `test/compile_fail/` checks that a
  value in its place does not compile. Every example is the same size in every variant.

  As built, the second: the pins are `DataInPin`, `ChipSelectPin` and `ClockPin`, each with
  an `explicit` constructor, as a bare number would be any of them again; `Matrix`,
  `MatrixOf` and the parts below take them,
  `MatrixOf<4> matrix{DataInPin{11}, ChipSelectPin{10}, ClockPin{13}}`. The getters and
  setters of one pin keep a number, as there is nothing to swap. `test/compile_fail/` checks
  that numbers and swapped pins do not compile. Every example is the same size in every
  variant.

  As built, the third: a module beside its column or row is a `Module`, with an `explicit`
  constructor, in `GetColumn()`, `SetColumn()`, `GetRow()` and `SetRow()` of one module,
  `SetRow(Module{2}, 3, value)`; `test/compile_fail/` checks that a number or a column in its
  place does not compile. Every example is the same size in every variant. It also tells these functions from those of the whole panel,
  `GetRow(0, values)`, by type rather than by the number of arguments.

  As built, the fourth: a dot is a `Point` of an `X` and a `Y`, each with an `explicit`
  constructor, in every function that takes one, `SetDot(Point{X{3}, Y{2}}, true)`,
  `DrawLine(from, to, value)`, `DrawRect(corner, opposite_corner, value)`, `FillRect()`,
  `DrawCircle(centre, radius, value)`, `DrawBitmap(top_left, ...)`, `SetChar(top_left, c)` and
  `SetSprite(top_left, sprite)`; a column or row of the whole panel takes its `X` or `Y`,
  `SetColumn(X{5}, value)`. A rectangle by two corners has at least one dot, where a width of
  0 drew nothing. No function takes more than four parameters now, and the
  `NOLINT(readability-function-size)` of the shapes went. `test/compile_fail/` checks that
  swapped axes and bare numbers do not compile. avr-gcc 7.3 made the examples up to 176 bytes
  of flash larger at first, and Shapes 8 bytes of RAM: it folds no constant through a part of
  a point passed on, 120 bytes in ScrollText; it passes a point to a function it does not
  inline as one value of four bytes, 88 in Basics; and it kept constant points made as an
  aggregate in RAM. With each point unpacked at the start of a function, `SetDot()` unpacking
  inline before its call and a constructor for `Point`, on the Uno, the same in every
  variant: Shapes 214 bytes of flash smaller, as `DrawRect()` adds nothing up; SerialControl
  36 larger, Basics 8, Sprites 4, Messages and ScrollText 2; the rest and every RAM the same.

  As built, the last: the check is on. Of the 20 places, the four pull requests above took
  seven, and it no longer sees the shapes. Of the 13 left, two take a type: the receive
  timeout of the simulator's socket is a `std::chrono::milliseconds`, and the LED the control
  program finds under the mouse a struct with a member for its column and its row, rather
  than two pointers to bytes. Eleven keep their parameters, each with a `NOLINT` that names
  FN-16 and why: five private functions of the library whose callers pass named values,
  `internal::Chain::WritePin()` and `WriteRegisterAll()`, `Command::Find()` and
  `ConvertToNumber()`, `internal::Panel::ConvertDotToBuffer()`; SHA-1's mixing of `b`, `c`
  and `d` in RFC 3174's order; the size of `DocuSvg`, the texts of
  `SimulatorPanel::GetText()`, the model's `IsLit(x, y)` and two helpers of the tests, whose
  tests fail on a swap. Nothing a sketch sees changes; every example is the same size.

The rest a review finds, chapter by chapter, as the files of `docs/` group them: files,
functions, types, classes, memory and hardware, errors, tests and MISRA. A pull request per
rule or chapter, with what it finds fixed, F-10 first, as it changes no code.

As built for T-17: every `byte` is a `uint8_t` first, the same type, and then the raw data a
`Byte`: the buffer, a column, a row, what a shift takes in and gives out, the digit registers.
The values of the configuration registers are numbers and stay `uint8_t`, as does a table in
flash: a `constexpr Byte` passed by value is odr-used and lay in RAM, 4 bytes in `Basics`.
Measured on the Uno with avr-gcc 7.3 against `uint8_t`: every example 34 to 50 bytes of flash
smaller, in every variant, and the same RAM; at first, with an initialized member and an array
of `Byte` in `ChangeMapping()`, 30 to 50 bytes larger, see 42. A sketch writes
`SetColumn(X{3}, max_matrix::Byte{0x3C})` now, the column an `X` since #121 (FN-16).

As reviewed for the chapter Functions on 2026-11-17, in `src/`, `simulator/`, `control/` and
`docs/wiring/`, the tests keeping their lighter style. The library had three findings, the host code
more; decided the same day: in the host code a result is returned, several as a small struct,
rather than written through a pointer (FN-8, FN-15), and every result dropped on purpose goes to
`Discard()` with its reason, a system call's as well (FN-10). A pull request for the library
first, then one per rule for the host code.

As built for the library: what only reads the picture is `const`, `GetColumn()`, `GetRow()` and
`GetDot()`, so that a sketch reads it through a `Matrix const&` (FN-11); `Status`, `Result` and
three small helpers are `constexpr` (FN-9); the range checks of `internal::Panel`, written out
up to three times each, are one function each, and `internal::Chain` keeps a pin's port and bit
as one, looked up by one function, which took the last FN-16 `NOLINT` of `src/` but four (FN-13).
On the Uno every example 20 bytes of flash smaller with bit banging, with the reports of
`MAXMATRIX_DEV_ERROR_DETECT` and without, and the same with SPI, where only chip select is
looked up; the same RAM in every variant.

As built for FN-13 in the host code: what was written out twice or more is one function each. The
loops that send all and read what has arrived, of the serial port on Linux and the TCP port, are
`ControlStream`'s; how a run of either simulator starts and ends is `SimulatorRun`'s, with the
chain every example has; reading a whole file is `SimulatorFile`'s, for the page and `--expect`;
`SimulatorSocket` tells a connection that is gone, for both hosts. The control program's window
makes each line from its fields in one place, the front end says a port is taken in one, and
`DocuPictures` has its pattern and the panel's height once. Left as they are: the two
`Begin()` of the hosts, one shared call and a check; the accept loops, whose bodies differ; and
the seven `avr_irq_register_notify()` of `SimulatorAvr`, one call of simavr each, which a function
of two numbers side by side, the port and the bit, would only make swappable.

As built for FN-8 and FN-15 in the host code: no function writes its result through a pointer.
What one finds or reads it returns, with whether it did in a small struct of its own where both
are needed, as the WebSocket's frames and key, the web host's path, the command line's numbers,
the control program's picture, lines and LED under the mouse, and the LEDs `DocuPictures` looks
up; what the hosts receive they return, and the caller appends. A buffer that grows over many
calls, as what a port has read, the index into the command line and the labels and picture
`DocuPictures` draws on are references. `SimulatorRun::SetUp()` keeps its two references, as it
sets up the objects the tick reaches through a plain function pointer.

As built for FN-10 in the host code: no result is dropped without `Discard()` and its reason,
a system call's included. Where a failure matters it is handled instead: a socket that still
blocks after `SetNonBlocking()`, or that would wait without end for a request, is closed rather
than polled; `avr_init()` that fails fails the load; a matrix of `DocuPictures` that does not
start fails the run; and the control program logs a window without a timer. What only says
whether something changed, as wxWidgets' `Enable()`, goes to `Discard()` as well, and so does
`close()`, through `SimulatorSocket::Close()` in the simulator. What the host code computes or
finds is `MAXMATRIX_NODISCARD` now, some thirty functions. A reference to the object itself or a
handle to what was just added is no result, AGENTS.md says why.

As built for the rest of the chapter: printing the panel at the end of a run and comparing it
with `--expect` are two functions (FN-1), as are writing the pictures of `DocuPictures` and
checking them, which reports a picture it cannot write now; `IsUpright()` returns at the first
dot that differs, and the name MD_MAX72XX gives a wiring is found by a function of its own
(FN-14); `DocuSvg` takes its paint and font by `const&`, the control program a `wxPoint` by
value (FN-7); a few helpers of `control/` and `docs/wiring/` are `constexpr` (FN-9); the panel of the
simulator holds its wiring by `std::reference_wrapper`, as it always has one (FN-15);
`SimulatorAvr::TakeByte()` is not `const`, as it writes the frame (FN-11); and `DocuPictures`
reads a file through `SimulatorFile` (FN-13). Left as they are for FN-16, as clang-tidy does not
see them and a test fails on a swap of each: `ControlCommand::MakeDot(column, row)` and the
column and row of `ControlDotPanel`, which `ControlCommandTest` and the order of the line pin;
`DocuSvg::AddArrow(from, to_x, thickness)`, `CountLit(chip, digit)` and `FindLedOfDot(x, y)`, which
`wiring/pictures` pins; and `SimulatorWebHost::SendResponse(status, content_type)`, which
`simulator/web` pins for the page and a 404, the page's now as well. `SimulatorWeb::ConvertToHex(value,
digits)` is left too: `SimulatorTest` pins the call that escapes a char, the frame log of the page
only the eye.

As reviewed for the chapter Types on 2026-11-17, its review parts T-1, T-8, T-13, T-14, T-18, T-19
and T-23, T-17 being done above. As built for the library: a char is stored and the length counted
in two statements (T-14); `internal::Panel::ChangeMapping()` walks its pairs of modules by one
counter rather than two in one declaration (T-13, T-14); the header of a font is read by one
function into a struct, where `CheckFont()` and `GetGlyph()` each assigned four variables declared
ahead, which also takes a copy the chapter Functions missed (T-13, FN-13); `Command` passes a
command with a value on in a function of its own, where its status was declared ahead (T-13); a
condition of three parts in `CheckFont()` and a sum in that of `CharShiftTask()` are named steps
(T-18); and the `auto` of a port register says why the type cannot be written (T-8). On the Uno,
in every variant, every example 8 bytes of flash smaller, Shutdown 12 and SerialControl 22; the
same RAM.

As built for the host code: no assignment or second side effect stands in a condition any more
(T-14): the hosts accept in a loop that declares what it accepted, `ControlLink::Task()` finds
each line end in a statement of its own, and the setup of a listener, of a serial port and of a
WebSocket client is a named step per call; `SimulatorAvr` counts a bit before it compares. A
variable stands where it is first needed (T-13), the length field of a WebSocket frame and the
length of its payload are two, and a chunk is made only after the guard that may return. A
condition or sum of several parts is named steps (T-18): where a frame's payload starts and ends,
a port's text and range, how long a picture is waited for, a module's pitch in the pictures. A
range-`for` names its element's type (T-8), and the counter of lit LEDs in `DocuPictures` is a
`uint16_t`, as all 256 would wrap a byte (T-1). The control program's stroke rounds with integers
as `lround()` did, which takes its `double` (H-7). Left for the compiler that is not in the dev
container: the Windows half of the serial port declares some variables ahead, which only got
their initializers here.

As reviewed for the chapter Classes on 2026-11-17, its review parts C-2, C-3, C-6, C-8, C-11 and
C-13, in the library and the host code. Every class but those of `src/Utility/` began with its
private members; all are in the order of C-2 now, public, protected, private, and in each types
and constants, constructors, functions, data members, the text moved and not changed. A class
that declares a special member declares all six (C-3): the moves are deleted where the copies
were, and `Matrix` and `Batch` delete their default constructor; `SimulatorWebHost`, which held
sockets without a destructor and so kept its port taken until the program ended, closes them
now, which a test checks. The virtual functions of `ControlPort` give a reason C-6 takes, the
cost that does not count on a PC and one class for both kinds of port, not a test's; `MatrixOf`
and the control program's windows say why they derive (C-8). Nothing to change for C-11, as no
member is `mutable`, nor for C-13, as the operators are the bitwise ones of `Byte` and the
comparisons of `Status` and `Result`.

As reviewed for the chapters Memory and Time, hardware and interrupts on 2026-11-17, their review
parts M-2, M-3, M-4, M-6 and H-1 to H-8. The library holds them: it does not block, takes its
pins as parameters, names its registers, has no interrupt routine, leaves the bitwise operators
to `Bit`, has neither exceptions nor RTTI, and what it writes itself lies in `Utility/` with its
tests. Changed: `--for` of the simulator reads its seconds with integers, where `strtod()` went
through the last `double` of the repository (H-7), which tests at the edges pin; the three texts
whose address the host code takes, the default wiring, SerialControl's `ready` and the AVR's
name, are declared `extern` in their header and defined once (M-4); and the block of `Matrix`
says what RAM it takes on the Uno, 43 bytes with bit banging and 39 with SPI, besides its buffer
(M-6).

As reviewed for the chapter Files on 2026-11-18, its review parts F-1 to F-3 and F-8 to F-15.
Decided the same day: `Batch` gets a header of its own, `MaxMatrixBatch.h` with the library's
prefix, as a file at the root of `src/` has; `MatrixOf` and its buffer stay beside `Matrix`, a
Matrix with its buffer, as a header of their own would make an include cycle with
`MaxMatrix.h`, which has to export them (F-14); the small value types, the coordinates and the
pins, stay with the class they serve as its family. `test/` is split by what it tests, and the
examples check `Init()` (F-13, F-15), each in a pull request of its own. As built for the rest:
the bodies of the facade of more than one statement are defined in `MaxMatrix.cpp` (F-2), but
`DrawLine()` and `Clear()`, which avr-gcc 7.3 inlines only from the header, 46 and 24 bytes of
flash otherwise; every `.cpp` defines its members in the order its header declares them, which
the order of C-2 had undone in eight (F-11); and the test support's constants are `constexpr`
rather than `static` (F-9). Every example the same size. Nothing else: every file starts with its
copyright and licence, the sources are ASCII, and no header includes itself round about.

As built for F-13: `test/`, of fifteen files that tested the library, the simulator, the
control program and the model side by side, keeps the library's; the simulator's tests lay in
`test/Simulator/`, the control program's in `test/Control/`, and the model's test beside the
model in `test/model/`, until item 52 moved them. `control/` stays one folder of fifteen, as it holds one program.

As built for F-15: every example checks `Init()`, which fails on a pin the board lacks, as a
user who copies an example may set one; it then lights the board's LED and draws nothing, at 166
to 188 bytes of flash with bit banging for the core's `pinMode()` and `digitalWrite()`, 12 to 30
with SPI, whose library links them already, as decided on 2026-11-18 over a matrix that only
stays dark, as it would with a wiring fault. The examples still drop what a setter returns, why
is in AGENTS.md.

As reviewed for the chapter Errors on 2026-11-18, its rules E-1 to E-3. Found: `Init()` dropped
the status of `SetIntensity()` for the intensity a sketch configures, and `Command` dropped it
for one it had checked (E-1); no value of the configuration was checked, though the compiler can
check each, and braces alone only warn in a sketch, as Arduino compiles with
`-Wno-error=narrowing` (E-2); `SetShutdown()` and `SetDisplayTest()` named `Init()` as their
precondition, which #137 made a lost setting rather than a hang, `ShiftTask()` one that
SerialControl does not keep, as it calls it on every `loop()`, and what a sketch has to keep
alive stood in a `\param` rather than a `\pre` (E-2); and no test proved that `MatrixOf` with no
module or too many, a status as a `bool`, arithmetic on a `Byte` and a copy of a `Matrix` fail
when compiling (E-3). What the scan found besides, a byte count of `Print` and the byte SPI
receives, are no errors of E-1, and the chaining returns are none at all. Decided the same day:
the settings that are sent at once fail with `Error::kNotSetUp` before an `Init()` has
succeeded, as the shifts of #138 do. As built for the configuration: every parameter fails when
compiling outside its range, the intensity and the SPI clock beside the limits of the MAX7219,
the space and the interval beside their members, and the two switches unless `STD_ON` or
`STD_OFF`, each with a test in `test/compile_fail/`; `Init()` hands the status of
`SetIntensity()`, which can no longer fail there, to `Discard()` with that reason, rather than
writing the register itself, which made `Basics` 14 bytes larger, as its own call of
`SetIntensity()` no longer shares the function.

As built for the preconditions of the chapter Errors (E-2): what a sketch has to keep alive, the
buffer of a `Matrix`, the text that shifts, the font and the matrix of a `Batch`, is a `\pre`
that says what happens otherwise, as documentation.md asks, rather than a half sentence of a
`\param`; `ShiftTask()` names no precondition, as without a shift it changes nothing, and
SerialControl calls it on every `loop()`; and `Command` passes the status of `SetIntensity()` on
rather than dropping it (E-1), which costs SerialControl 2 bytes of flash with
`MAXMATRIX_DEV_ERROR_DETECT` and nothing otherwise.

As built for the settings of the chapter Errors (E-1, E-2): `SetIntensity()`, `SetShutdown()` and
`SetDisplayTest()` return `Error::kNotSetUp` before an `Init()` has succeeded and change nothing,
as decided on 2026-11-18, rather than a success, or nothing, for a setting that `Init()` then
overwrote unseen; the two that returned `void` return a `Status`, and their `\pre Init()` is gone.
An `intensity=` line on such a matrix is answered `error: not set up`, as `Command` passes the
status on since #140. `Init()` writes its intensity through `RegisterWrite()` now rather than
handing the status of `SetIntensity()` to `Discard()` (#139): with the check of the state, that
cost up to 82 bytes of flash with `MAXMATRIX_DEV_ERROR_DETECT` in every example that never sets
the intensity, against 10 in `Basics`, which does.

As built for the rest of the chapter Errors (E-3): `test/compile_fail/` proves that `MatrixOf`
with no module or more than 31, a `Status` or a `Result` taken for a `bool`, arithmetic on a
`Byte`, a bare number for a `Byte` or for the `X` of a column, and a copy of a `Matrix` or a
`Batch` fail when compiling; each case was seen to fail its test once its safeguard was taken
out, as it then compiled, or failed with another message. And AGENTS.md names E-1 where the host
code returns a `bool` rather than an error type.

As reviewed for the chapter Names on 2026-11-18, its two parts that review checks, the names that
say what a thing is and the template parameters, by a scan of every name of the code against
common short forms and of every part of a name of up to four letters. Found: template parameters
of a single letter, `T` and `N` of `array`, `span`, `reference_wrapper` and the mock's
`BitSet()`; the wirings of the model, `kMaX7219WiringFC16` and three more, which spelt the chip
otherwise than their type `Max7219Wiring` and FC16 otherwise than `ModuleType::kFc16`; and two
glyphs of a test named `ue` and `o`. As built: `Element` and `Size`, `Referred`, `Declared` for
`DeclVal()`, `Source` and `Target` where a span converts, and `Integer`, as `Bit` names it;
`kMax7219WiringFc16` and the rest; `u_umlaut` and `letter_o`. Nothing else: the short names left
live a few lines, as the matrix `m` of a lambda, or are the domain's or another's, as SHA-1's
`a` to `e` of RFC 3174, wxWidgets' `dc` and the `Ms` of a time in milliseconds; and `c` stays
for a char, as common as `i` for an index.

As reviewed for the chapter Tests on 2026-11-18, the rules of `docs/testing.md` that review
checks. Decided the same day: the tests reach the library through its API only, as TS-8 asks,
rather than through `#define private public`, which AGENTS.md had laid down; they lie in the
library's namespace, as TS-6 asks, rather than naming what they use with using-declarations;
`Command`, the library's one reader of outside input, gets a fuzzer (TS-28), the simulator's and
the control program's readers none, as they read only from loopback or a board of one's own; and
the tests of the TCP ports and the pseudo terminal keep their real time, which a socket needs,
named as a departure from TS-18. As built for TS-6: the ten files of tests of the library that
lay outside it, nine of them with using-declarations, lie in `namespace max_matrix { namespace {
... } }`, and a test's own alias `Module` for a module type and a mounting, which hid
`max_matrix::Module` there, is `ModuleCase`.

As built for TS-8: `#define private public` is gone from the test support. The fixture owns its
buffer and hands it to a `Matrix`, as a sketch may, so that the check after every test, and
the tests that compare the buffer, read it without a private member; the tests of the pace of
a shift tell its steps by the columns at the right edge of the panel rather than by the text's
counter, and still fail when a step comes a millisecond late; and the test of which frame a
changed column of the buffer turns into is a test of `internal::Wired`, made in the test.

As built for the drawing out of range (TS-25), as decided on 2026-11-18: a bitmap, a glyph or a
sprite higher than a module is drawn eight rows high, and a sprite wider than its columns as
wide as they, rather than reading bits past a byte, which turned the row below the eighth off and
from bit 32 on was undefined, or columns past the sprite's array; a height or width of 0 draws
nothing. The reference says so where it names the ranges.

As built for the buffer handed to a `Matrix` (TS-25), as decided on 2026-11-18: `Init()` refuses
with `Error::kOutOfRange` a buffer that is no chain of 1 to `kMaxNumberOfModules` modules, eight
bytes each, as it refuses a pin the board lacks, and sends nothing; one longer than 255 bytes
wrapped the count of the columns, one that is no multiple of eight left columns no module has,
and an empty one was a chain of none. `MatrixOf` was checked when compiling already. The
longest chain, of 31 modules, has a test of its own.

As built for the gaps the review of the chapter Tests found, tests only, each of what the
reference promises: the pace of a shift across the overflow of the clock (H-2), with a call
before the overflow, where a comparison with the sum would step at once; `Init()` again, `Init()`
during a shift, which ends it, as the reference now says, and drawing before `Init()`;
`ShiftTask()` and `StopShift()` before `Init()` and without a shift; `Update()` with nothing to
send; a shift that takes over from another, and one that fails to start and leaves the one
that runs (TS-26); the chars `SetText()` draws before one the font lacks, and the row
`GetRow()` leaves on an error (TS-25); the least and greatest values of the settings and of
`Command`, and a line one char too long (TS-15); the constructors of the coordinates and the
pins, `BufferSize()`, `IsEndOfText()`, `span`, a group of `Bit` and the conversion of
`reference_wrapper` when compiling (TS-16); the first and last port and the edges of the
WebSocket's 16-bit length; and an `array` of no element as a case of `test/compile_fail/`.

As built for `test/MaxMatrixErrorTest.cpp` (TS-5, 9, 10, 14, 17): the 34 ways to fail are a
`TEST_P` with a name each, every one on a fixture of its own, rather than a loop over one
matrix, whose cases depended on their order; the text of every error is a `TEST_P` over a table
that a `static_assert` holds as long as the enum, and the text of a `Result` and of a byte off
the enum are tests of their own; the tests on the fixture take the file's name; and every test
is arranged, acted and asserted in paragraphs.

As built for `test/MaxMatrixTest.cpp` (TS-5, 9, 10, 13, 14, 17): the tests of `Batch` have a file
of their own, `test/MaxMatrixBatchTest.cpp`; a test that drew in both modes, those of the
shutdown and of the display test, and the tests of the pace of a shift are split into one
behaviour each, the pace's on a fixture that starts the shift; what a test saw inside a block is
asserted after it; a register of every chip is compared with a vector written down rather than
looped over; the tests of a matrix not set up share a fixture of their own rather than making
one beside the fixture's; and a test that leaves the LEDs other than the buffer, as one in
shutdown, puts them back at its end, with the reason.

As built for the end of a shift (TS-4), as decided on 2026-11-19: a shifting char brings one
column per step, its glyph and the space behind it, and no more, and a text ends once the space
behind its last char has come in, in a call that shifts nothing, as one more caller of the
function that reads the next char made avr-gcc keep it out of line, 46 to 64 bytes of flash; as
built, the examples that shift text are 14 to 20 bytes smaller instead. The first step of a char
had brought two of its columns at once, against the interval the reference gives per column, the
step that ended a char one more empty column, and the end of a text another; the reference had
promised that the last char stands at the right edge. The test of the chain lengths found it, as
it was the first to write the end of a shift down rather than see that something was lit. The
tests that pinned the old steps, the pace of a shift among them, and the panels of `ScrollText`
and `Messages` at their time in simavr, each one column behind, follow.

As built for the tests of the chain lengths (TS-5, 9, 13, 14): `test/MaxMatrixChainLengthTest.cpp`
tested the facade without a header of its own, and its tests lie in `test/MaxMatrixTest.cpp` now,
one behaviour each. A shift and a text are compared with the columns written down rather than seen
to light something, and a text ends with the space behind its last char on every length, as on the
four modules of the examples. What held for one module and not for more by an `if` is a suite for
each, and the change of the mapping, which looped over every mapping to change to, takes it as a
parameter, from every mapping to every other. The behaviours run on one module type, as only the
matrix orientation reckons with the length of the chain and `MaxMatrixMappingTest` tries every
module type: on all eight, the chain lengths took 74 seconds under the sanitizers on 16 cores
rather than the 37 they take now, against 19 for all the other tests.

As built for `test/Text/TextTest.cpp` (TS-7, 9, 10, 13, 14): its tests take the file's name; a
test of a text that repeats, which compared every picture with the one a pass later and computed
the pass from a text that does not repeat, writes down the columns of two passes at the right
edge, and that the shift goes on is a test of its own; the test of `StopShift()` is split into
the end and the picture it holds, its stop twice being a test of the facade already; a sprite's
picture and the text a span cuts short are written down rather than drawn by a lambda as the
code draws them, the text drawn and the text shifted each a test; and a test that steps a shift
calls a helper rather than a loop of its own, which counts the steps where a test needs them.

As built for `test/Font/FontTest.cpp` (TS-7, 9, 10, 13, 14): its tests take the file's name; a
test that looped over chars, fonts or columns is a table of named cases, the chars beyond ASCII,
the sharp s and the degree sign drawn, every code of the default font from the space to the degree
sign, and the fonts `SetFont()` refuses, the refusals for a font that does not fill its array among
them; the columns a font draws are written down, read by a helper at the left edge as at the right;
the tests that compared a text with unknown chars with one without, frames and calls, write down
the columns of "ab" and its steps instead; and a test of several behaviours, a font that is set,
drawn, lacks a char, and is set back, is a test for each. The cases of the default font are 432 of
the 642 tests the file runs in its three variants, five seconds of the nine it takes under the
sanitizers on 16 cores.

As built for `test/Command/CommandTest.cpp` (TS-7, 9, 10, 13, 14): its tests take the file's name;
the helper that fed a line no longer checks every char but the last itself, as a line without its
end, pending and unanswered, is a test of its own; a test of all the settings and of the dots is
a test for each; the lines refused and the answer to each line are tables of named cases rather
than loops; and what `text=` and `textShift=` show, and the answer to `picture`, are written down
rather than compared with the same text drawn again or put together column by column. The helper
that feeds a line and the name of a case of a table lie in the test support now, as the tests of
the chain lengths and of fonts use them as well.

As built for the first half of `test/Matrix/PanelTest.cpp`, the dots, rows, columns, shifts and
mappings (TS-7, 9, 10, 13, 14): its tests take the file's name, and `MaxMatrixModuleTest` is
`PanelModuleTest`; a row, a column, a char at an edge and the columns shifted through the panel
are written down, a picture or its columns, rather than drawn by a lambda as the code draws them;
the twelve shifts are a table of named cases in every mapping, each moving three dots whose places
are written down; what was checked at every step of a shift or every row is checked at one, the
edges where there are two; the calls that send at most eight frames are a table as well, on a
module type with digits as columns and one with digits as rows, as only that bit of the mapping
changes how many columns a call touches; and the change of the mapping, which the tests of the
chain lengths run from every mapping to every other on one, three and six modules, is no longer
run here on four as well. Every behaviour that
reckons with the mapping runs in all sixteen, as the loops of the old tests did: the run under the
sanitizers on 16 cores went from 70 to 98 seconds for it, as decided on 2026-11-19.

As built for the second half of `test/Matrix/PanelTest.cpp`, the shapes and bitmaps (TS-7, 9,
13, 14), as decided on 2026-11-19: a line is checked against the ideal line and a rectangle
against its sides rather than against a picture written down, as they test what a line and a
rectangle are and not how the code draws them, which TS-13 is about, and a line or a rectangle
worked out by hand where it runs as far as an `int16_t` reaches would be the likelier mistake;
each line, both ways round, and each rectangle by each pair of corners is a named case of a table
rather than a loop. A circle, a bitmap and a shape turned off are pictures written down, a test
each, where the old tests drew them by a lambda as the code draws them; and what lies far off the
panel is a table of named places.

As built for `test/Matrix/WiredTest.cpp` and `test/Max7219/ChainTest.cpp`, the parts below the
facade (TS-7, 9, 13, 14, 17): the test of `internal::Wired` itself has a fixture of its own, and
the frame it sends is written down rather than compared module by module in a loop; the tests
through the matrix take the file's name; a test of a transfer that checked chip select, the
transaction and the path at once, and the tests of a pin beyond the board or at its edge, are a
test for each behaviour; and what a matrix draws after a failed `Init()` is written down. The
fixture's `ShiftWholeText()`, which no test calls any more, is gone.

As built for the tests of `Utility/` and of the report of `MAXMATRIX_DEV_ERROR_DETECT` (TS-9,
10): they were close to the rules already, as they test functions of values with the values
written down. A test of several operators or functions at once, `&`, `|` and `~`, `<<` and `>>`,
`==` and `!=`, a bit set, cleared or kept, `ShiftUp()` and `ShiftDown()`, `SetBits()` and
`ClearBits()`, is a test for each; a test that acted again after it had asserted, a span or a
reference written through, the report checked beside its call, acts first; and the empty end of
`subspan()`, a test of its own already, is no longer checked beside its middle.

As built for the tests of the simulator (TS-9, 10, 13, 14): the ports and the durations of
`--for`, taken or refused, the examples of FIPS 180-2 and RFC 4648, and the texts escaped for
JSON are tables of named cases, the bugs they guard against named at their cases; a test that took
a frame byte by byte in a loop takes it at its edges, the header alone, all but its last byte, and
a later read that completes it; and a test of two behaviours, the intensity or the status line
upright and upside down, a frame taken first and second, a serial host that carries both ways or
keeps a first client beside a second, is a test for each. A result a test takes only to prepare
what it tests goes to `Discard()`, with the reason. `CaseName()`, which names the cases of a table,
lies in `test/CaseName.h` now, for the tests of the host code as well, and ctest names their cases
by it rather than by their bytes. `SimulatorAvrTest` and `SimulatorWebHostTest` were as the rules
ask already, the real time of the latter as TS-18 allows the tests of a port.

As built for the tests of the control program (TS-9, 10, 13, 14, 17): the lines of the commands
and the lines that are no answer to `picture` are tables of named cases; a test of several
behaviours, the bytes that fit or are left, the line breaks a text may not hold, the picture
decoded, waiting for `ready`, a port that is gone, asking for the picture at its interval and
after its timeout, a picture dropped after a command, opening, writing and reading a serial or a
TCP port, is a test for each; the tests of the link share a fixture of the port, the link and the
lines it read, and those of a port that is gone one of their own; and the picture, the interval of
50 ms and the timeout of a second are written down rather than computed from the constants.

As built for the test of the model of the MAX7219 (TS-9, 10, 14), the last file of the chapter:
a test that sent several frames and checked after each, a short frame, shutdown and normal
operation, the scan limit, the display test and Code B, is a test for each, its frames before the
one it tests arranged; the wirings are tables of named cases, all eight for every segment lighting
one LED of its own, and the four MD_MAX72XX names for the LED of its first segment; and the order
of the chain, upright, upside down and the chip of a column, is a test each.

As built for TS-28, the last rule of the chapter, as decided on 2026-11-18: `Command` has a
fuzzer, `test/fuzz/CommandFuzz.cpp`, as it is the one parser of the library that reads from
outside; the font, the WebSocket and HTTP of the simulator and the picture the control program
decodes have none, as what they read comes from the sketch, the page or the board. Every input
starts from a board that has just started, is fed char by char, and steps on a shift it started,
so that a text kept past its line is read; beyond what ASan and UBSan find, it aborts where a frame
went out broken, the interrupts stayed off, a line was answered twice or an answer is none a
program knows. A wrong answer planted in `Command` made it abort on its first input. It starts from
a line of each command and a dictionary of their words.

As reviewed for the chapter MISRA on 2026-11-19, the rows of `docs/misra.md` that review checks,
in `src/`, `simulator/`, `control/`, `docs/wiring/` and the examples. Decided the same day: the numeric
value of a char, where a digit is parsed or printed, a char's code is an index or UTF-8 is
decoded, is a deviation of the template (7.0.3); the functions of the C library that the rules
ban by name are reported by `bugprone-unsafe-functions`, by a list of the template, and replaced
in MaxMatrix's code, but for three that keep a `NOLINT`: `strcmp_P()`, which compares with a text
in flash, `vfprintf()`, the one taker of simavr's `va_list`, and `exit()`, the one way out of a
sketch's `loop()` (21.2.2, 24.5.1, 30.0.1, 18.5.2); a member function that returns a reference
into its object is ref-qualified (6.8.4); and a `for` loop that does more than count is a `while`
(9.5.1). The last two are rules of the template's coding-style.md, T-26 and C-16.

As built for the small findings of the chapter: the escape sequences of the terminal end their
literal (5.13.2), the greatest shift interval is an unsigned literal, as `0xFFFF` is unsigned on
the Uno, whose `int` has 16 bits (5.13.4), a string of the simulator no longer takes the name of
`log()` (5.10.1), `mock::tick` takes `Tick` by its address (7.11.3), and `ShiftTask()` takes its
step on its own rather than as the right side of a `&&` that may skip it (8.14.1), which made
Messages, ScrollText and SerialControl 4 to 6 bytes of flash smaller.

As built for the functions of the C library (21.2.2, 24.5.1, 30.0.1, 18.5.2), with the template's
v0.15.0, whose `bugprone-unsafe-functions` reports them by name: `Command` copies the whole line
for `textShift=` and starts the shift at its text, rather than `strcpy()` the text alone, 8 bytes
more of flash in SerialControl, where a loop over the text cost 24; it compares a command's name
with a text in flash through one function, whose `strcmp_P()` keeps a `NOLINT`. The simulator reads
the digits of `--port`, `--tcp` and `--for` itself, which takes no sign any longer, as `+80`, and a
run of digits too long for a `uint64_t` stops counting rather than wrapping round into range; the
WebSocket lowers a header's name, and the control program decodes a hex digit, by comparing chars
rather than by `<cctype>`, which depends on the locale. `vfprintf()` of simavr's log and `exit()`
at the end of `--for` keep a `NOLINT`, as does the fuzzer's `abort()` (TS-29).

As built for C-16 (6.8.4): the index operator and `data()` of `array`, the panel's `GetWired()`,
the wired buffer's `GetChain()`, and in the host code the link's picture, the options' and the
panel's names and the window's shown link are `&`-qualified, their `const` overload `const&` with
a `const&&` overload deleted, so that a call on a temporary, whose reference would dangle, does
not compile; `test/compile_fail/` holds the element of a temporary array. `span` keeps its index
operator, a view of what another owns. No example changes in size.

As built for T-26 (9.5.1): a `for` loop that did more than count is a `while`, or counts against a
bound computed before it: the font's walk to its last char, which ended by `break`, Command's
digits, which end at a null character, the bits of a byte out of the chain and into the model,
which step by a shift, the bitmap at the panel's edge, the shift until it is ready and the tests
that wait for a port, which stop on a second condition, and the simulator's frame log, whose
condition was no compare of its counter; a row of the whole panel counts to the fewer of its
modules and the values given. No example changes in size.

As reviewed for the profile AVR on 2026-11-22, the rules AVR-1 to AVR-7 of `docs/targets/avr.md`,
in `src/` and the examples. Found: the two writes to a port held the interrupts off by hand, SREG
saved, `cli()` and SREG put back; they are `ATOMIC_BLOCK(ATOMIC_RESTORESTATE)` now, as AVR-2 asks,
with a stand-in in `test/mock/util/atomic.h` built as avr-libc builds it, and a test that the
interrupts a sketch had off stay off, which fails when the block turns them on. Every example is
the same size, in all three variants. Held: the library's own texts lie in flash and print
through `F()` (AVR-1); it names SREG and the ports as `<avr/io.h>` and the core do (AVR-3); its
pace takes the difference of two readings of `millis()`, with tests across the overflow (AVR-4);
it has no interrupt routine (AVR-5), no `delay()` (AVR-6) and no `asm` (AVR-7). Decided the same
day: AVR-6 holds for the library, as H-1, which it names; an example may wait for what it shows,
as Basics, Shutdown and Sprites do. Left for items of their own: a text a sketch hands in lies in
RAM, as `SetText()` takes none in flash (AVR-1), 44; and the library reads `millis()` itself
rather than being given its clock (AVR-4, H-2), 45.

### 42 A newer avr-gcc as a cross-check

`max_matrix::Byte` (41) made the examples 30 to 50 bytes of flash larger on the Uno at first,
though every function of it is inlined. avr-gcc 7.3, which the Arduino AVR core brings and every
user of the IDE compiles with, walks an array of a class by a 16-bit index rather than a pointer,
and a class whose member is initialized has a constructor that is not trivial: the buffer of a
`MatrixOf` is then cleared by a loop at start, and `memset()` may not clear it. The question was
whether the two exceptions this called for, a private array of numbers in
`internal::Panel::ChangeMapping()` and a constructor that leaves the byte as `std::byte` does,
are needed for 7.3 alone.

Measured on 2026-11-14 with avr-gcc 16.1 of [avr-gcc-build](https://github.com/ZakKemble/avr-gcc-build),
flash of the examples on the Uno:

| Example | `uint8_t` | `Byte`, initialized, array of `Byte` | `Byte` as built |
|---|---|---|---|
| Basics | 3658 | 3648 | 3604 |
| ScrollText | 3470 | 3472 | 3426 |
| Sprites | 2354 | 2344 | 2300 |

16.1 compiles the plain `Byte` about as small as `uint8_t`, where 7.3 took 30 to 50 bytes more;
the two exceptions save 44 to 54 bytes with 16.1 as well, and `ChangeMapping()` with an array
of `Byte` is 46 bytes larger there too. So they stay for both. The library is measured with
the avr-gcc the core brings; when the core moves to a newer one, the numbers are taken again.

### 43 Bit operations in one class, from the template

The bits of a byte are read and written in several ways today: the core's `bitRead()`,
`bitWrite()` and `bitSet()`, which are macros (T-6) and shift a `1UL`, 32 bits on the Uno, and
`ReadBit()` and `WriteBit()` of `Byte` (41). Utl has them in one class, `utl::Bit<Integer>`:
a value read and written bit by bit, and static functions for a value only passed through.
The template is to bring it to every project; once it does, MaxMatrix takes it, the core's
macros go from `src/`, and `Byte` passes its bit functions on to it. 41 measured that shifting
the value down to the bit, rather than a mask up to it, is 26 bytes smaller in `Basics`, while
`Bit::ReadBit()` shifts the mask: to be measured there.

The same update brings the template's #78, unreleased after v0.9.0: `add_compile_fail_tests()`
takes a stop of a constant evaluation as well as a `static_assert`. `test/compile_fail/` then
goes back to it, and the loop of its own that 41 put into `CMakeLists.txt` for `make_array()`
goes, its cases naming `ValueOutOfRange` in their `// Expected: ...` line.

As built, with the template at v0.10.1, which brings `house-bitwise-in-bit-class`,
`house-no-friend` and `house-operator-form` of its v0.8.0 and the lower-case `u` of T-22: the
template brings its `Bit` only to a project it makes, so MaxMatrix has its own in
`Utility/Bit.h`, by M-3, with the static functions of `utl::Bit` and what the simulator's SHA-1
and Base64 need, a rotation, a toggle, an inversion and the shifts; its tests are
`test/Utility/BitTest.cpp`. `ReadBit()` shifts the value down, as 41 measured; built on
`ShiftDown()` it is as large. `SetBits()` and `ClearBits()` take their target as a template,
as the mock's port registers are objects. Everything that read or wrote bits goes through it,
the simulator, the control program, the model and the tests among it; `Byte` passes
`ReadBit()` and `WriteBit()` on to it and keeps the built-in operators in its own, as H-9
allows a type of raw data. The core's macros were gone from `src/` already; `docs/wiring/` used
`bitRead()` once. A friend, `Byte`'s `ToInteger()`, is a member now, and the operators of
`Byte`, `Status` and `Result` are hidden friends or members, as C-15 asks. Measured on the Uno
with avr-gcc 7.3, every example in all three variants: the same size as before, SerialControl
2 bytes smaller. The UTF-8 of a char is put together in one expression with the lead byte not
masked first; masked first, every example that draws a text took 2 bytes more. The cases of
`test/compile_fail/` run through `add_compile_fail_tests()` of the template, in gnu++11 alone,
as the function takes one standard; the loop of its own ran them in C++17 as well. With the
template at v0.11.0, whose function takes several standards, they run in C++17 again.

### 44 A text in flash

AVR-1 asks for constant text in flash. The library keeps it for its own texts, but a text a
sketch shows lies in RAM: `SetText()` and `SetTextWithShift()` take a `span<char const>`, which
is read from RAM, so `Messages` keeps its four texts there. Found by the review of the profile
AVR in 41. A text in flash, as `F("...")` gives it to the core's `Print`, beside the span; what a
shifting text that reads flash costs is measured before it is built. A change of the API is
allowed, as 3.0.0 is not released.

Measured on 2026-11-22 on prototypes, on the Uno with avr-gcc 7.3, every example in all three
variants. A flag in `internal::Text` that says whether its text lies in flash: 1 byte of RAM and
4 of flash in every sketch, 82 to 94 bytes of flash in a sketch that shifts a text but writes no
`F()`, as SerialControl, and with the texts in flash 15 bytes of RAM less in ScrollText and 77 in
Messages. A pointer to the function that reads the text instead, set to the reader of flash only
by the overload that takes one, so that the linker could drop it: worse, 38 bytes of flash and 2
of RAM in every sketch, as avr-gcc no longer inlines the reader of RAM behind the call. Decided
the same day: the flag, as RAM is what the Uno lacks.

As built: `SetText()` and `SetTextWithShift()` take a `__FlashStringHelper const*`, as `F()` of the
core gives one, beside the span, and `FromFlash()` hands on a text of a table in flash, which
`F()` cannot be written for, without a cast in the sketch. `internal::Text` reads a text of either
kind through `ReadChars()`, which the drawn and the shifting text share: a text in RAM as it is,
from flash the byte of a char or the two of its UTF-8 sequence, the second only behind a first that
is not the null character, so never past the end of the text, which needs no length and no
`strlen_P()`. A null pointer is no text, `Error::kNoText`, as `{}` is one where a sketch writes it
for an empty text; `F("")` draws nothing, as `""` does. `ScrollText` writes its text with `F()` and
`Messages` its table with `PROGMEM`: the mock reads flash where RAM is, so only the examples in
simavr tell the two apart, and their panels are the same as before. Measured on the Uno with
avr-gcc 7.3, every example in all three variants, against the texts in RAM: Messages 75 to 77 bytes
of RAM less and 120 to 146 of flash more, ScrollText 15 of RAM less and 24 to 46 of flash more;
every other example 1 byte of RAM more, for the flag, and of flash 4 where it draws no text, 20 to
28 where it draws one, as Basics and Shutdown, and 54 to 56 in SerialControl, which shifts a text
from RAM. A `Matrix` takes 38 bytes of RAM with bit banging and 34 with SPI.

### 45 The pace of a shifting text in the sketch

`ShiftTask()` reads `millis()` and steps only once `shift_interval_` has passed (23): most calls
do nothing, and the library reads a clock rather than being given one, against H-2 and AVR-4.
Found by the review of the profile AVR in 41. Decided on 2026-11-22: the time is measured outside
the library, as Wordclock's platform measures it while its firmware counts ticks alone. A call
shifts one step, always, and a helper the sketch takes decides when:

```cpp
max_matrix::Interval shift_interval{50};  // ms per column

void loop() {
  if (shift_interval.IsDue(millis())) {
    matrix.ShiftStep();
  }
}
```

Proposed, the names open until its pull request:

- `ShiftStep()` in place of `ShiftTask()`, one step a call.
- `Interval`, with `IsDue(now)`, `SetMs()`, `GetMs()` and `Restart(now)`: the difference of two
  readings rather than a sum, right across the overflow, and no catching up after a late call,
  as Wordclock's tick. `Animation`, `Band` and `Shapes` take it for their own steps as well (M-3).
- `SetShiftInterval()`, `GetShiftInterval()` and `MAXMATRIX_SHIFT_INTERVAL_INIT_VALUE` go.
  `speed=` of `Command` stays on the wire and sets the sketch's `Interval`, which the sketch then
  hands `Command` as well.

A break of the API, for 3.0.0, which is not released. To measure: flash and RAM of every example;
the matrix loses `last_shift_` and `shift_interval_`, 6 bytes of RAM.

As built, with the names proposed, and decided on 2026-11-22 for the two questions left: `Command`
is handed the `Interval` with every char, `Feed(matrix, shift_interval, c, answer)`, as it is
handed the matrix, rather than keeping a reference or owning it; and `Interval` has no `Restart()`,
so a new text takes its first step one interval after it starts rather than at once, which moved
the panels `ScrollText` and `Messages` show after their simulated time by one and two columns.
`Interval` lies in `src/Interval/`, with its tests in `test/Interval/`, which took over those of
`ShiftPaceTest`: no step before the interval has passed, one after a late check and counted from
it, every check with 0, and across the overflow of the clock. The library reads no clock any
longer, and its tests none. `Animation`, `Band` and `Shapes` time their steps with an `Interval`
as well. Measured on the Uno with avr-gcc 7.3, every example in all three variants: 12 to 78 bytes
of flash smaller; 6 bytes of RAM less where a sketch shifts no text, 4 where an `Interval` took the
place of the sketch's own `uint32_t`, and the same where the sketch's `Interval` took the matrix's
6 bytes. A `Matrix` takes 37 bytes of RAM with bit banging and 33 with SPI. The shift functions
of `internal::Text` that `ShiftStep()` calls are `CharShiftStep()` and `StringShiftStep()`, as
each takes one step.

As built, decided on 2026-11-22: an `Interval` keeps its milliseconds in 32 bits, as the clock.
In 16 bits, `Interval{70000}` was 4464 ms with no more than a warning in a sketch, as Arduino
compiles with `-Wno-error=narrowing`, and no check when compiling can see the value a constructor
is handed in C++11, as `static_assert` saw the macro it replaced. 2 bytes of RAM and 12 to 24 of
flash in every example that has an `Interval`; `speed=` still takes up to 65535.

### 46 ESP32, RP2040 and Uno R4 beside the AVR

MaxMatrix built for the AVR alone: `library.properties` said `architectures=avr`, the pins were
written through the AVR's port registers with `ATOMIC_BLOCK` of `<util/atomic.h>`, and `PROGMEM`
came from avr-libc's `<avr/pgmspace.h>`. Compiled unchanged on 2026-11-22, every example failed on
the three: the Uno R4 and the Pico on `<util/atomic.h>`, the ESP32 on `<avr/pgmspace.h>`, which its
core has as `<pgmspace.h>` alone; and the examples on `LED_BUILTIN`, which the ESP32 DevKit lacks,
and on their pins 11, 10 and 13, where the ESP32's GPIO 6 to 11 drive its own flash.

Decided the same day: the ESP32 (`esp32:esp32`), the Pico (`rp2040:rp2040`, arduino-pico) and the
Uno R4 (`arduino:renesas_uno`), at versions at least two weeks old, 3.3.12, 6.3.2 and 1.6.0. Bit
banging goes through `digitalWrite()` there, which every core has and a 32-bit chip runs fast
enough; the port registers stay the AVR's, behind a switch, so that the host tests both. The
examples take the board's SPI pins by name, `MOSI`, `SS` and `SCK`, the same 11, 10 and 13 on the
Uno, and light the LED only where the board has one. In two pull requests: the library and the
examples, compiled here for all four; then the three as targets of `tools/project.sh`, which
`make examples` and CI build, as the ESP32's core takes 11 GB with its toolchains, and clang-tidy
is yet to read their flags. A SPI bus other than the global `SPI` is 47.

Nothing here runs on those boards: simavr is an AVR. The pull request says on which boards the
examples ran, if any.

As built for the first of the two: `MAXMATRIX_USE_PORT_REGISTERS` chooses how bit banging and chip
select write a pin, on by default where `ARDUINO_ARCH_AVR` is, which the mock defines, as it stands
in for the AVR's core; the variant `portable` turns it off, in the host tests and in the examples
on the Uno, and a test pins that only the AVR's way writes a port register. `MaxMatrixPgmspace.h`
finds `PROGMEM` by `__has_include`, in avr-libc's header or the ESP32's, and `MaxMatrix.h` exports
it, so that a sketch names neither. The examples take `MOSI`, `SS` and `SCK`, the same pins on the
Uno, whose panels in simavr are the same. The font and its example were written with `B01011111`
of `binary.h`, which the cores of the Uno R4 and the Pico mark deprecated: as `0b01011111` now,
which GCC and clang take in gnu++11 and c++11 without a warning but under `-Wpedantic`, which
the project does not set. Compiled on 2026-11-22, every example with bit banging and with SPI, on
the Uno, the Uno R4, the Pico and the ESP32: no error, and no warning from this repository.
Measured on the Uno with avr-gcc 7.3: the variants as before; through `digitalWrite()` every
example 144 to 150 bytes of flash and 3 of RAM smaller, but a byte four times as slow (22), so
the AVR keeps its port registers. Not run on any of the three boards.

As built for the second, decided on 2026-11-22: the three are targets of `tools/project.sh`, but
`TARGETS` stays the Uno for every check, and `MAXMATRIX_BOARDS` names the boards to build instead.
`make boards` installs their cores and compiles every example in every variant through the
template's `tools/setup.sh` and `tools/compile_examples.sh`, which fail on a warning of this
repository, and the workflow `boards.yml` runs it, a job per board, each with a cache of its own
without arduino-cli's downloaded archives. The cores take 8 GB installed, the ESP32's 6 of it with
the toolchains of every ESP32, where GitHub keeps 10 GB of cache for a repository: as targets of
every check, each job that sets up the targets would have installed all of them, and clang-tidy
would have read the ESP32's flags, which no one has tried. The code that differs on those boards,
the pins through `digitalWrite()`, is what the variant `portable` compiles, checks and tests on
the Uno and the host. Not part of `make check`, so that a check in a new dev container does not
download 8 GB.

### 47 A SPI bus of the sketch's choice

The library sends through the global `SPI`. A board with more than one bus, as the ESP32 and the
Pico, may want the matrix on another, `SPIClass&` as MD_MAX72XX takes it. The constructor takes
four parameters already, the most FN-3 allows, so how a sketch names the bus is decided before it
is built. After 46.

Decided on 2026-11-24, after a prototype measured on the Uno: in the SPI variant a constructor
takes the bus in place of DIN and CLK, `MatrixOf<4>{SPI1, ChipSelectPin{13}}` and
`Matrix{SPI1, ChipSelectPin{13}, buffer}`, three parameters; a setter `SetSpi()` would have cost a
sketch 12 bytes of flash more for its call, and a macro would have needed `MaxMatrixConfig.h`
edited in the Arduino IDE, with one bus for every matrix of a sketch. `SPIClass` is a type on all
four boards, checked in their cores' headers: a class of its own on the AVR and the ESP32, and
`arduino::HardwareSPI` with virtual functions on the Uno R4 and the Pico. The Uno, which has one
bus, keeps the bus as the others do, so that the host tests check the code it runs.

As built: with SPI the chain keeps chip select and the bus, and no longer DIN and CLK, which are the
bus's; the pin constructor stays, takes the two so that a sketch builds both ways, and means the
global `SPI`. `Init()` then checks chip select alone, and the getters and setters of DIN and CLK are
there only with bit banging. The mock has a second bus, `SPI1`, each with its own `begin()`, and
`mock::chain_bus` says which one the chain is wired to; a call on the other counts as an error.
Measured on the Uno with avr-gcc 7.3, the SPI variant: every example 20 bytes of flash smaller, as
`Init()` checks one pin, and 1 byte of RAM larger, the AVR's empty `SPI` object, whose address the
matrix now keeps; a `MatrixOf<4>` stays at 66 bytes. Bit banging is unchanged. `make boards`
compiled every example in every variant for the Uno R4, the Pico and the ESP32, and a sketch on a
second bus compiled for the Pico, with `SPI1`, and for the ESP32, with `SPIClass hspi{HSPI}`; the
Uno R4 has one bus, `SPI_HOWMANY` 1 in both of its variants. Not run on a board with two buses.

### 48 Switches as 1 and 0, without STD_ON and STD_OFF

The configuration's switches, `MAXMATRIX_USE_SPI`, `MAXMATRIX_USE_PORT_REGISTERS` and
`MAXMATRIX_DEV_ERROR_DETECT`, take `STD_ON` and `STD_OFF` from `MaxMatrixStandardTypes.h` and are
tested as `#if(X == STD_ON)`. The template's coding-style.md T-27 asks a switch to be `1` or `0`,
tested as `#if X`: `#if` reads a name it does not know as `0`, so a test against `STD_ON` with
neither defined is `0 == 0` and silently on, as Wordclock found when its reference documented a part
that was switched off. The pair then goes from the library; MaxMatrix stays without Utl, on
purpose, so nothing takes its place. A break for a sketch that sets a switch with
`-DMAXMATRIX_USE_SPI=STD_ON`, which reads as `0` once the name is gone: whether the pair stays
defined for one version, or the README says what to write instead, is decided before it is built.
`-Wundef` reports the name either way.

Decided on 2026-12-06: the pair goes at once, and the README says to write `1` for `STD_ON` and `0`
for `STD_OFF`; MaxMatrix may break a sketch where that makes it better.

As built: the three switches default to `1` or `0` and are tested as `#if X` or `#if !X`.
`MaxMatrixConfig.h` keeps its `static_assert` that a switch is `1` or `0`, which now stops a
`STD_ON` of before as well, as the name is no longer declared; `test/compile_fail/UseSpiStdOn.cpp`
pins that, as `#if` alone would read it as `0` and bit bang where SPI was meant.
`MaxMatrixStandardTypes.h` holds the end of a text alone, and the headers that included it for the
pair no longer do. The variants of CMake, `tools/project.sh` and `tools/wokwi.py` pass `1` and `0`.
The reference had shown both transfer paths only by the same accident, both `== STD_ON` and
`== STD_OFF` read as `0 == 0` by Doxygen; the facade's blocks of one path now add
`|| defined(MAXMATRIX_DOXYGEN)`, which `Doxyfile.project` defines, so that the bus constructors of
47 and the pins DIN and CLK are both in it, as the review found.

### 49 Fast integer types for what the library computes with

The template's coding-style.md T-1, since its v0.21.0, asks a value that lives only in a function, a
counter, an index or an intermediate, for `uint_fast8_t` or `uint_fast16_t`: the exact type on the
Uno, a register on the Uno R4, the Pico and the ESP32, which then spare the instructions that cut
each result back to 8 or 16 bits. What is stored or sent keeps its exact width.

Decided on 2026-12-06: in `src/` alone, as the host code gains nothing on 64 bits; the locals, and
the parameters of the parts below the facade and of private functions, so that a value stays fast
on its way down rather than being cut back at each call. Exact stay what is stored or sent, a
return value, the public functions of the facade and of `Command`, which a sketch calls, and
`Utility/`, whose classes follow Utl and the standard. `docs/code-conventions.md`
says so under "Integer types".

As built, measured by CI against `main`, every example in every variant: on the Uno flash and RAM
are the same to the byte, as the fast types are the exact ones there; on the Uno R4 40 to 56 bytes
of flash smaller, on the Pico 56 to 88, on the ESP32 80 to 176; the RAM of all the same.
`DrawLine()` and `DrawCircle()` keep their points as `int16_t`, as each use widens them to
`int32_t`. A syntax check of `src/` for a Cortex-M0+ with `-Wconversion`, where the fast types are
32 bits wide, found one sum that went unsigned there, `x` plus a column in `SetSprite()`.

### 50 Families of functions as namespaces

The template's coding-style.md C-18, since its v0.21.0, asks a family of functions without state for a
namespace rather than a class whose every function is `static`. Seven classes were such a family:
`Font` in the library, `ControlCommand` and `ControlStream` in the control program, and
`SimulatorFile`, `SimulatorSocket`, `SimulatorRun` and `SimulatorTerminal` in the simulator.
`Bit<T>` and `ArrayElement` stay classes, a class template whose functions take their type from
its parameter and a trait a template reads, which C-18 leaves out.

Decided on 2026-12-06: the namespace is named in `snake_case`, `max_matrix::font`, and in the host
code with the prefix its classes have, `simulator_terminal`; its file keeps its name in
`PascalCase`, against F-3, which names a family's file in lower case, as every other file of the
repository is `PascalCase` (#45). A sketch that called `max_matrix::Font::GetGlyph()` now calls
`max_matrix::font::GetGlyph()`; no example did.

As built: every example in every variant is the same size on the Uno as before, to the byte, as
CI measured against `main`.

### 51 A glyph through a parameter

The template's coding-style.md FN-8 and its AVR profile's AVR-8, since its v0.21.0, send a value of
more than about four bytes that comes with an error through a parameter on the AVR, and return the
error alone: avr-gcc returns up to eight bytes in registers, so a value with its error is built on
the stack and copied into them and back. `font::GetGlyph()` returned a `Result<Glyph>`, a glyph of
five bytes, its columns' span and its height, beside the error. After 50, which named the function.

Decided on 2026-12-06, to be built only if it measured smaller. Measured on the Uno with avr-gcc
7.3, bit banging, against `main`: `GetGlyph()` writing a `Glyph&` made Basics 100 bytes of flash
smaller, Messages and ScrollText 68 and SerialControl 194, and every other example 12, as the
glyph's height now has its default, 0, which `cppcoreguidelines-pro-type-member-init` asked for
once the glyph was made empty to be filled; the RAM of all stayed the same. It leaves the glyph as
it was for a char the font lacks, so that `SetCharWithShift()` hands it its own glyph, which
already kept the glyph that shifts in for such a char.

E-4 of the same version, a function that checks what it is given once before it does anything, was
measured on the same text as well and left: `DrawText()` checking every char it draws before
drawing the first made Basics 166 bytes of flash larger and SerialControl 130, as the chars are then
walked twice. A text with a char the font lacks still draws the chars before it.

### 52 Tests in the template's three levels

The template's v0.30.0 lays the tests on the host out in three levels, `test/unit/` mirroring
`src/`, `test/multi_unit/` and `test/component/`, each a program of its own and labelled in CTest
(testing.md TS-33 to TS-35); a test file holds only tests, its fixture lying in
`test/support/fixtures/` at the test file's path (TS-36, TS-37), and each test has a comment above
it (TS-38), which the check `house-test-file` reads in the folders of the levels. The template
was taken up to v0.31.2 without the move, which `copier update` leaves to the project, as
`test/` and `CMakeLists.txt` are its own: until then `make unit` finds no test, and the coverage
counts every test rather than the unit tests alone.

To move each test file of `test/` and its folders to its level, the fixtures of
`MaxMatrixTestSupport.h` to `test/support/`, the binary per folder of `CMakeLists.txt` to
`add_host_tests()` per variant, and to give every test its comment. The tests of the simulator,
the control program and the model are levels of their own programs and are placed alike.

First the library's: its tests lie in `test/unit/`, as each file shows what one header does through
its API, their fixtures in `test/support/fixtures/`, and every test has its comment. `make unit`
runs them alone, still a binary per folder of `CMakeLists.txt`, as `add_host_tests()` fails on a test
file in no level. The suite `MaxMatrixMappingTest`, which two files instantiated, is one per file, as
the tests of a level are one program there.

Then the simulator's, which lie beside it in `simulator/test/unit/`, as `add_host_tests()` takes
every test below `test/` for the library's; `SimulatorTest.cpp`, which tested four headers, is a file
per header.

Then the control program's, in `control/test/unit/` for the same reason, the serial and the TCP port
in a file each, and the model's in `test/unit/model/`.

Last `add_host_tests()`, a program per level and variant in place of the one per folder, the model's
tests among them, and a run of each program in a random order. It links `test/support/` into every
program, the report that records among it, so `MaxMatrixErrorReportTest`, which tests the library's
own report, is still built into a program of its own as well, by a definition without which the file is
empty. The simulators and the pictures, which run whole programs, are labelled `component`, so that the
coverage counts the unit tests alone. One branch of the library, a sprite right of the panel, only the
simulators had reached; it has its unit test now. A program of every test of a variant costs time where
each test runs as a process of its own, which registers all of them first: the run under the sanitizers
takes eight minutes in CI rather than four and a half, of the thirty the job has.

*Done when* `make unit` runs the unit tests alone, `make tidy` reports nothing of
`house-test-file`, and `make coverage` passes on the unit tests.

## Decisions

Why it is planned this way rather than the obvious alternative.

- **Browser, not wxWidgets, for the simulator (6).** See the item.
- **wxWidgets, not Qt, Tauri or Electron, for the control program (26).** Native controls and
  a small program, on Windows a single `.exe`, as its licence allows static linking; and the
  toolkit Wordclock already uses. What Qt has and wxWidgets lacks is a serial port class and a
  WebSocket; a serial class of its own and a TCP port in the simulator make up for both.
  Tauri would bring Rust into the project and needs a serial plugin on Linux anyway, where its
  webview has no Web Serial; Electron is 100 MB for a few lines over a port. The browser
  restriction of 6 was about the simulator: no GUI packages in the container and no check in
  CI. Here the window stays thin and everything behind it is tested.
- **CMake, not Bazel (1).** Bazel pays off for large multi-language builds; here it would
  bring its own toolchain and build language for three source files, in an ecosystem where
  nobody uses it. CMake gives `ctest`, `compile_commands.json` and the same layout as
  Wordclock.
- **GoogleTest, not the own harness or doctest (2).** The own harness reports only that a
  check failed, not with which values or in which orientation. doctest would avoid the
  dependency, but GoogleTest comes from apt (no download through the proxy) and integrates
  with `ctest` and VS Code's test view without extra scripts. Wordclock keeps its own harness
  for reasons that do not apply here: its tests depend on their order through singletons, and
  the same cases are built by two harnesses without CMake.
- **A flat enum, not an error domain (27).** Measured on 2026-11-01 with sketches on the Uno,
  two domains each: a flat enum takes 486 bytes of flash and 9 of RAM. An error of a domain
  pointer and a `uint8_t` takes 684 and 69 with a virtual function for the text, 628 and 9 with
  the domain as a table in `PROGMEM`, and 580 and 9 with that table's texts switched off. The
  error itself is 3 bytes and returns in registers. The vtable costs RAM because the ATmega328P
  reads flash only with `LPM`, so avr-gcc keeps all of `.rodata`, vtables included, in RAM
  (`avr5.x`); a table read with `pgm_read_ptr()` avoids that. Either way the domain keeps its
  texts linked, as every error takes its address, so only a switch takes them out. And the
  domain pointer is then a flash address that must not be dereferenced, which the tests on the
  host cannot see; the public header would have to declare the domain type only. What a domain
  buys, an open set of errors, has no user: every error comes from the library itself. A
  static `kind()` per error type, as `embedded-hal` has it, pays off only with error sources
  the library does not know, such as a transfer that can fail.
