# MaxMatrix

[![CI](https://img.shields.io/github/actions/workflow/status/theAndreas/MaxMatrix/ci.yml?branch=main&label=CI&logo=github)](https://github.com/theAndreas/MaxMatrix/actions/workflows/ci.yml)
[![static analysis](https://img.shields.io/github/actions/workflow/status/theAndreas/MaxMatrix/static-analysis.yml?branch=main&label=static%20analysis&logo=github)](https://github.com/theAndreas/MaxMatrix/actions/workflows/static-analysis.yml)
[![issues](https://img.shields.io/github/issues/theAndreas/MaxMatrix)](https://github.com/theAndreas/MaxMatrix/issues)

[![license](https://img.shields.io/github/license/theAndreas/MaxMatrix)](LICENSE)
[![release](https://img.shields.io/github/v/release/theAndreas/MaxMatrix)](https://github.com/theAndreas/MaxMatrix/releases)

This is an Arduino library for chained 8x8 LED dot matrix modules driven by the MAX7219.
The reference of every class and function is on [GitHub Pages](https://theandreas.github.io/MaxMatrix/).

Features:

- set and get single dots, rows and columns, in the same coordinates on every type of module
- draw lines, rectangles, circles and pictures from flash
- print chars and text (ASCII 32 to 126, the German umlauts, ß and °, variable char width)
- shift a char or a text over the matrix without blocking `loop()`, a column per call, once or over and over
- shift the matrix content left, right, up and down, with or without rotation
- send a picture drawn with many calls at once, in at most eight frames
- all eight ways a module can be wired, mirrored ones included, and a board mounted upside down
- bit banging (any pins) or hardware SPI
- the Arduino Uno and Nano, the Uno R4, the Raspberry Pi Pico and the ESP32
- a simulator that runs the examples on the PC, in the terminal or in a browser
- a control program for Linux and Windows that drives a board or the simulator over SerialControl

## Installation
Download the repository as ZIP and add it in the Arduino IDE with *Sketch > Include Library > Add .ZIP Library...*,
or clone it into your `Arduino/libraries` folder.

## Wiring

| Module | Board  | Uno / Nano / Uno R4 | Pico | ESP32 |
|--------|--------|---------------------|------|-------|
| VCC    | 5V     | 5V                  | VBUS | 5V    |
| GND    | GND    | GND                 | GND  | GND   |
| DIN    | `MOSI` | 11                  | 19   | 23    |
| CS     | `SS`   | 10                  | 17   | 5     |
| CLK    | `SCK`  | 13                  | 18   | 18    |

The examples take the pins by the names the core gives them, `MOSI`, `SS` and `SCK`, so that they run on every board
unchanged. In bit banging mode any digital pins can be used. With hardware SPI, DIN and CLK must be connected to the SPI
pins of the board (MOSI and SCK), and the matrix sends through `SPI`. A board with a second bus, as the Pico and the
ESP32, takes the chain on that one as well: the bus is named instead of DIN and CLK, `SPI1` of the Pico's core, or a bus
the sketch makes on the ESP32, `SPIClass hspi{HSPI};`.

```cpp
max_matrix::MatrixOf<4> matrix{SPI1, max_matrix::ChipSelectPin{13}};  // MAXMATRIX_USE_SPI at 1
```

The Pico and the ESP32 drive their pins with 3.3 V. A MAX7219 at 5 V takes 3.5 V as high, by its datasheet: many
modules work at 3.3 V all the same, but a level shifter, or a module made for 3.3 V, is within the datasheet.

## Configuration
The configuration is done in [src/MaxMatrixConfig.h](src/MaxMatrixConfig.h):

| Parameter                                  | Default   | Description                                           |
|--------------------------------------------|-----------|-------------------------------------------------------|
| `MAXMATRIX_USE_SPI`                        | `0`       | use hardware SPI instead of bit banging on any pins   |
| `MAXMATRIX_USE_PORT_REGISTERS`             | AVR: `1`, else `0` | bit bang through the port registers, four times as fast as `digitalWrite()`; the AVR only |
| `MAXMATRIX_SPI_CLOCK_SPEED`                | `10000000`| SPI clock, the MAX7219 supports max. 10 MHz           |
| `MAXMATRIX_SPACE_BETWEEN_CHARS_INIT_VALUE` | `1`       | empty columns between chars                           |
| `MAXMATRIX_INTENSITY_INIT_VALUE`           | `5`       | LED intensity after `Init()` (0 to 15)                |
| `MAXMATRIX_COMMAND_LINE_LENGTH`            | `64`      | longest command line of `max_matrix::Command`, in chars   |
| `MAXMATRIX_DEV_ERROR_DETECT`               | `0`       | report every failed call, see [Functions](#functions)  |

A switch is `1` for on and `0` for off, any other value stops the build. `STD_ON` and `STD_OFF`, which the switches
took before, are gone: a sketch or a build that still sets one stops with an error that names it, so write `1` for
`STD_ON` and `0` for `STD_OFF`.

The length of the chain is not configured here but in the sketch, where the Arduino IDE lets it change: `max_matrix::MatrixOf<4>`
is a matrix of four modules and brings their buffer, eight bytes per module, and `max_matrix::MatrixOf<8>` one of eight, up to 31.
A chain whose length is known only at run time hands `MaxMatrix` a buffer of its own, whose length says how many
modules there are:

```cpp
max_matrix::array<max_matrix::Byte, max_matrix::BufferSize(6)> buffer;
max_matrix::Matrix matrix{max_matrix::DataInPin{11}, max_matrix::ChipSelectPin{10},
                          max_matrix::ClockPin{13}, buffer};
```

## Usage

```cpp
#include <MaxMatrix.h>

max_matrix::MatrixOf<4> matrix{max_matrix::DataInPin{11},  // a chain of 4 modules
                               max_matrix::ChipSelectPin{10},
                               max_matrix::ClockPin{13}};
max_matrix::Interval shift_interval{50};    // ms per column
char const kText[] = "Hello World!   ";

void setup()
{
    matrix.Init();
    matrix.SetModuleType(max_matrix::ModuleType::kFc16);    // see "Module type"
    matrix.SetTextWithShift(kText, true);    // over and over
}

void loop()
{
    if (shift_interval.IsDue(millis())) {
        matrix.ShiftStep();     // shifts the text one column
    }
}
```

`ShiftStep()` shifts the text one column on every call; the sketch decides when. `max_matrix::Interval` says when the
next step is due: `IsDue(millis())` is true once its milliseconds have passed since the last step, and `SetMs()`
changes them; with `0` every check is due. A check that comes late, because `loop()` was busy, is due once and does
not catch up. The library itself reads no clock, so an animation of the sketch's own takes an `Interval` as well.

With `true`, `SetTextWithShift()` starts the text over with its first char right after its last, so the spaces at the
end of the text keep the two apart; `StopShift()` ends it. `SetTextWithShift()` only keeps where the text is and how
long, so the text has to stay valid as long as it shifts.

A text in quotes or in a `char` array passes as it is, and its length goes with it: the text ends at its null
character or at the end of its array, whichever comes first. A text known only by a pointer, as `String::c_str()`
gives one, goes with its length: `matrix.SetText({text, strlen(text)})`.

A text that never changes can stay in flash, where it takes no RAM, of which the Uno has 2 KiB: `F()` of the
Arduino core keeps it there, `matrix.SetTextWithShift(F("Hello World!   "), true)`. `F()` can only be written
inside a function; a table of texts lies in flash with `PROGMEM`, and `max_matrix::FromFlash()` hands one of them on,
as the [Messages](https://github.com/theAndreas/MaxMatrix/blob/main/examples/Messages/Messages.ino) example does:

```cpp
char const kHello[] PROGMEM = "Hello!    ";

matrix.SetTextWithShift(max_matrix::FromFlash(kHello));
```

More examples can be found in [examples/](https://github.com/theAndreas/MaxMatrix/tree/main/examples/):

| Example | Shows |
|---|---|
| [Basics](https://github.com/theAndreas/MaxMatrix/blob/main/examples/Basics/Basics.ino) | text, dots, rows, a picture drawn in one go, the intensity |
| [ScrollText](https://github.com/theAndreas/MaxMatrix/blob/main/examples/ScrollText/ScrollText.ino) | one text scrolling endlessly, without blocking `loop()` |
| [Messages](https://github.com/theAndreas/MaxMatrix/blob/main/examples/Messages/Messages.ino) | several texts in turn, each at its own speed, with umlauts |
| [Animation](https://github.com/theAndreas/MaxMatrix/blob/main/examples/Animation/Animation.ino) | a ball bouncing off the edges, one picture per step |
| [Sprites](https://github.com/theAndreas/MaxMatrix/blob/main/examples/Sprites/Sprites.ino) | a sprite of its own walking across, with two frames |
| [Shapes](https://github.com/theAndreas/MaxMatrix/blob/main/examples/Shapes/Shapes.ino) | a frame, lines, circles and a picture from flash, one after the other |
| [Shutdown](https://github.com/theAndreas/MaxMatrix/blob/main/examples/Shutdown/Shutdown.ino) | the LEDs off while drawing goes on, and the display test |
| [Band](https://github.com/theAndreas/MaxMatrix/blob/main/examples/Band/Band.ino) | a heartbeat without end, a column from flash coming in at every step |
| [SerialControl](https://github.com/theAndreas/MaxMatrix/blob/main/examples/SerialControl/SerialControl.ino) | the matrix controlled by lines of text over `Serial` |

## Coordinates

![Coordinates as a sketch uses them](docs/wiring/coordinates.svg)

A dot is a `max_matrix::Point` of its column x, counted from the left across all modules, and its row y, counted
from the top: x from 0 to `GetNumberOfColumns() - 1`, eight columns per module, y from 0 to 7. Module 0 is the
leftmost, at the far end of the chain from DIN. This holds for every type of module once the module type is set, see
[Module type](#module-type).

x and y take a type each, `max_matrix::X` and `max_matrix::Y`, so that a point with the two swapped does not
compile. Named once at the top of a sketch, they keep every call short:

```cpp
using max_matrix::Point;
using max_matrix::X;
using max_matrix::Y;

matrix.SetDot(Point{X{20}, Y{3}}, true);
matrix.DrawRect(Point{X{0}, Y{0}}, Point{X{31}, Y{7}}, true);   // the frame of four modules
```

Eight LEDs at once are a `max_matrix::Byte`, a byte of dots that is no number, so that a column and its value
cannot be swapped: `matrix.SetColumn(X{3}, max_matrix::Byte{0x3C})`. `ToInteger()` gives its bits as a number, and it
takes the bitwise operators `&`, `|`, `~`, `<<` and `>>`, as `std::byte` does. The two functions that set eight LEDs
at once read their byte in different directions:

- `SetColumn(X{x}, value)` sets a column, **bit 0 at the top**.
- `SetRow(max_matrix::Module{m}, row, value)` sets the row of one module, **bit 7 on the left**, so the byte reads as
  it is written: `max_matrix::Byte{0b10000000}` lights the leftmost LED. `SetRow(Y{y}, values)` sets a whole row, an
  array of one `Byte` per module, module 0 first. The module is a type of its own, so that it cannot be swapped
  with the row.

## Functions

| Function | What it does |
|----------|--------------|
| `Init()` | sets up the pins and every MAX7219, clears the LEDs and sets the intensity; fails with `kOutOfRange` on a pin the board lacks |
| `Clear()` | turns every LED off |
| `SetDot(point, value)`, `GetDot(point)` | one LED |
| `SetColumn(X{x}, value)`, `SetColumn(Module{m}, column, value)`, `GetColumn(…)` | a column, bit 0 at the top |
| `SetRow(Y{y}, values)`, `SetRow(Module{m}, row, value)`, `GetRow(…)` | a row, bit 7 on the left |
| `SetChar(top_left, c)`, `SetText(text)` | a char with its top left corner at a point, or a text from the left edge, in RAM or in flash with `F("…")` |
| `SetSprite(top_left, sprite)` | a sprite of your own, up to 5 columns wide |
| `DrawLine(from, to, value)` | a straight line between two points, both ends included |
| `DrawRect(corner, opposite_corner, value)`, `FillRect(…)` | the outline of a rectangle between two opposite corners, both part of it, or the rectangle with its inside |
| `DrawCircle(centre, radius, value)` | the outline of a circle; radius 3 fills the height |
| `DrawBitmap(top_left, bitmap)`, `DrawBitmap(top_left, height, bitmap)` | a picture in `PROGMEM`, a column per byte as wide as its array, bit 0 at the top |
| `SetFont(font)`, `GetFont()` | the font every char is drawn in, see [below](#fonts) |
| `SetCharWithShift(c)`, `SetTextWithShift(text, repeat)`, `ShiftStep()`, `GetState()` | a char or a text that shifts in from the right, one column per `ShiftStep()`, a text once or over and over, in RAM or in flash |
| `max_matrix::FromFlash(text)` | a text of a table in flash, `PROGMEM`, handed on as `F()` hands on one in quotes |
| `StopShift()` | stops a shifting char or text where it stands |
| `max_matrix::Interval{milliseconds}`, `IsDue(now)`, `SetMs(milliseconds)` | when the next step of a shifting text, or of anything that moves, is due |
| `SetSpaceBetweenChars(columns)` | how far apart the chars of a text are |
| `ShiftLeft(fill)`, `ShiftRight(fill)`, `ShiftUp(fill)`, `ShiftDown(fill)` | moves the whole picture by one dot; what comes in is empty, what fell out at the other edge, or kept: `max_matrix::ShiftFill::kZero`, `kRotate`, `kKeep` |
| `ShiftLeft(column)`, `ShiftRight(column)` | moves the picture by one column and brings `column` in, bit 0 at the top; returns the column that fell out |
| `GetNumberOfModules()`, `GetNumberOfColumns()` | the length of the chain, eight columns per module |
| `SetIntensity(intensity)` | brightness of every module, 0 to 15 |
| `SetShutdown(on)` | turns the LEDs off without losing the picture, which still takes what is drawn |
| `SetDisplayTest(on)` | lights every LED at full brightness, to check the modules, and shows the picture again |
| `max_matrix::Batch`, `SetAutoUpdate(on)`, `Update()` | holds the sending back, see [below](#drawing-a-picture-in-one-go) |
| `SetModuleType(…)`, `SetMatrixOrientation(…)` | fits the coordinates to the module, see [below](#module-type) |
| `RegisterWrite(address, value)` | writes a register of every MAX7219, past the picture |
| `max_matrix::Command`, `Feed(matrix, c, answer)` | carries out commands that arrive as lines of text, see [below](#control-over-serial) |

Drawing leaves out whatever lies off the panel, so that a sprite or a text may stand partly off it while it moves
in or out: `SetDot(Point{X{-1}, Y{0}}, true)` does nothing, and a char at x = -2 shows its right part. x and y may be
negative, in every point: the ends of a line, the corners of a rectangle and the centre of a circle as well. `value` false turns the dots off rather than on.
A function that can fail says why, and changes nothing when it does. A getter returns the value together with the
error, so ask `IsOk()` before you use `GetValue()`:

```cpp
max_matrix::Result<bool> lit = matrix.GetDot(Point{X{x}, Y{y}});
if(lit.IsOk() && lit.GetValue()) { /* the LED at x, y is on */ }

max_matrix::Status status = matrix.SetText(text);
if(status == max_matrix::Error::kUnknownChar) { /* the font lacks a char of Text */ }
```

The errors are `max_matrix::Error::kOutOfRange`, `max_matrix::Error::kUnknownChar`, `max_matrix::Error::kNoText` and
`max_matrix::Error::kNotSetUp`, a shift or a setting sent before `Init()` has succeeded, and from
`max_matrix::Command` also `max_matrix::Error::kNotANumber`, `max_matrix::Error::kUnknownCommand` and `max_matrix::Error::kLineTooLong`;
`max_matrix::Error::kOk` means none. A status is not a `bool`: write `Status.IsOk()`, not `if(Status)`.
`Serial.println(Status.GetErrorText())` prints the error in words, such as `out of range`; the texts lie in flash,
and a sketch that never asks for one does not carry them.

To find a call that fails where the sketch checks nothing, switch `MAXMATRIX_DEV_ERROR_DETECT` to `1`: in
`MaxMatrixConfig.h`, as the Arduino IDE passes no define of a sketch to a library, or with arduino-cli as
`--build-property "compiler.cpp.extra_flags=-DMAXMATRIX_DEV_ERROR_DETECT=1"`. Every function that fails then
prints a line on `Serial`, such as `MaxMatrix SetText: unknown char`, so call `Serial.begin()` in `setup()`. A sketch
whose `Serial` carries something else, or which would rather blink or halt, defines the report itself, and the one
that prints is left out:

```cpp
void max_matrix::ReportError(__FlashStringHelper const* api, max_matrix::Error error)
{
    digitalWrite(LED_BUILTIN, HIGH);
}
```

Switched off, as it is by default, the reports cost nothing. Switched on, `Basics` grows by 1178 bytes of flash and
179 of RAM, most of it `Serial`; with a report of its own, by little more than the names of the functions it calls.
In SerialControl a `text=` with a char the font lacks is then reported as well, in a line before its answer.

## Drawing a picture in one go
Every call that draws shows its result before it returns, and sends only what it changed: at most eight frames to
the chain, however much it drew. A picture made of many calls would still be shown half drawn in between. For that,
draw it inside a block that starts with a `max_matrix::Batch`; the picture is sent at the end of the block:

```cpp
{
    max_matrix::Batch batch(matrix);   // nothing is sent until the end of this block
    matrix.Clear();
    for(int16_t x = 0; x < 8; x++) matrix.SetDot(Point{X{x}, Y{x}}, true);
}                                   // the whole picture at once, in at most eight frames
```

The batch needs a name: `max_matrix::Batch{Matrix};` on its own is gone again before the next line and holds nothing
back. Batches can be nested; only the outermost one sends.

A picture that is built over several calls of `loop()` does not fit into a block. There, turn the automatic update
off with `SetAutoUpdate(false)` and send with `Update()` whenever the picture is complete.

`SetIntensity()` takes effect at once either way. `Init()` always clears the LEDs, whatever the setting.

## Control over Serial
`max_matrix::Command` carries out commands that arrive as lines of text, one command per line:

| Command | What it does |
|---------|--------------|
| `text=Hello` | shows a text from the left edge, on a cleared matrix |
| `textShift=Hello` | shifts a text in from the right |
| `intensity=8` | brightness, 0 to 15 |
| `speed=50` | milliseconds per column of a shifting text, set on the `Interval` handed to `Feed()` |
| `space=1` | empty columns between chars |
| `setDot=5,3,1` | column, row, `1` for on and `0` for off |
| `clear` | turns every LED off |
| `picture` | answers with what the matrix shows |

A line ends in `\n` or `\r\n`. `Feed()` answers each line on the `Print` it is given, as a rule `Serial`, with one line:
`ok`, or `error: ` and the reason, or for `picture` with `picture=` and two hex digits per column, from the left as the
viewer sees it, bit 0 the top row. The [SerialControl](https://github.com/theAndreas/MaxMatrix/blob/main/examples/SerialControl/SerialControl.ino) example reads the lines from `Serial` at 115200 baud; the serial monitor of the
Arduino IDE sends them with "Newline" as line ending:

```cpp
max_matrix::Interval shift_interval{50};
max_matrix::Command command;

void loop()
{
    while (Serial.available() > 0) {
        command.Feed(matrix, shift_interval, static_cast<char>(Serial.read()), Serial);
    }
    if (shift_interval.IsDue(millis())) {
        matrix.ShiftStep();
    }
}
```

`Feed()` also returns what became of the line: `max_matrix::CommandState::kPending` while it goes on,
`max_matrix::CommandState::kDone` when it is carried out, `max_matrix::CommandState::kAnswered` after `picture`, and
why it failed otherwise: `intensity=16` is `max_matrix::Error::kOutOfRange`, `intensity=x` `max_matrix::Error::kNotANumber`. A line
longer than `MAXMATRIX_COMMAND_LINE_LENGTH` is dropped whole rather than carried out cut short. The class keeps the
line and the text of `textShift=`, so it takes twice that length in RAM; a sketch that does not use it pays nothing.

The simulator's page has buttons for the commands, and a click on an LED switches it. They drive the simulator when it
runs SerialControl, and a board running SerialControl as well, connected with *Connect board* over the browser's Web
Serial API: every command goes to both, so the panel shows what the board should. Web Serial needs Chrome or Edge, and
the page served by the simulator on `localhost` is enough for it, even with a board alone:

```sh
build/Simulator-SerialControl-bitbang --web
```

Opening the port resets an Uno; the page sends the board nothing until SerialControl has said `ready`.

### The control program
`control/` holds the same controls as a program of its own, for a browser without Web Serial and for whoever wants a
window rather than a page, laid out as the Windows tool of [Led-Matrix](https://github.com/AndreasBur/Led-Matrix) was,
but for its tabs: the whole panel on top, below it the text, *Shift in*, the space and the intensity and speed
sliders, and on the right the board's serial port, the simulator and a log of every line and answer. Every command goes
to the board and to the simulator, whichever is connected.

The panel shows what the board shows, or the simulator while no board is ready: the program asks SerialControl for
its `picture` up to twenty times a second, so a text that shifts in moves there as well, and a click switches the LED
that is lit or dark on the matrix; moved with the button held, the mouse paints every LED it passes the way the first
one went. Beside the text the window counts the bytes it may still take in SerialControl's line, an umlaut two, and
sends no line that would be dropped. When SerialControl starts, or the simulator is connected, the program sends it the
intensity, speed and space the window shows.

It is built with the rest when CMake finds wxWidgets 3.2 (`apt install libwxgtk3.2-dev`, in the dev container
already), and runs the simulator over a TCP port that `--tcp` opens beside the page:

```sh
build/Simulator-SerialControl-bitbang --tcp 8081 &
build/control/MaxMatrixControl
```

On Windows, `cmake -S control -B build-control` is meant to build the program alone, against a wxWidgets found by CMake;
its serial port and socket code compile with MinGW, but the program has not been built or run on Windows yet. The board's ports are listed as `COM` ports there and as `/dev/ttyACM*` and `/dev/ttyUSB*` on Linux; another name can
be typed into the box. As on the page, nothing goes to a board until SerialControl has said `ready`.

## Module type
Two settings make the text upright:

- `SetModuleType()` says how the LEDs of a module are wired to its MAX7219. The types are named as the hardware types of [MD_MAX72XX](https://github.com/MajicDesigns/MD_MAX72XX), so a module that works there with `FC16_HW` takes `max_matrix::ModuleType::kFc16` here.
- `SetMatrixOrientation()` turns the whole display by 0 or 180 degrees, for a board mounted upside down, with the input (DIN) on the left.

| Module | Module type |
|--------|-------------|
| FC-16 (`FC16_HW`), the common 4-in-1 boards | `max_matrix::ModuleType::kFc16` (checked on hardware) |
| Parola (`PAROLA_HW`) | `max_matrix::ModuleType::kParola` |
| ICStation (`ICSTATION_HW`) | `max_matrix::ModuleType::kIcstation` |
| Generic (`GENERIC_HW`) | `max_matrix::ModuleType::kGeneric` |
| `DR0CR0RR0_HW` to `DR1CR1RR1_HW` | `max_matrix::ModuleType::kDr0Cr0Rr0` to `kDr1Cr1Rr1` |

For a module of unknown type, try the four named ones first; if none of them shows the text upright, one of the four others does. With the input on the right, the matrix orientation stays at `max_matrix::MatrixOrientation::k0`; mounted upside down, it is `max_matrix::MatrixOrientation::k180` with the same module type.

How the bytes of the MAX7219 lie on the LEDs of each module type is drawn in [docs/wiring/](docs/wiring/README.md); a sketch
does not need it, only work on the library does.

## Umlauts
The German umlauts Ä, Ö, Ü, ä, ö and ü, the ß and the degree sign ° are supported in texts. `SetText()` and `SetTextWithShift()` accept UTF-8 (the encoding of the Arduino IDE) and ISO 8859-1.
`SetChar()` and `SetCharWithShift()` take a single `char`, so these have to be passed as ISO 8859-1 code there, e.g. `'\xE4'` for ä, `'\xDF'` for ß or `'\xB0'` for °.
The € is not in ISO 8859-1, and its three bytes of UTF-8 are not read.
While shifting a text, chars which are not part of the font are skipped.

## Fonts
A font is an array of bytes in flash, in the font format of [MD_MAX72XX](https://github.com/MajicDesigns/MD_MAX72XX),
so that its fonts and its font builder serve here as well: `'F'`, the version, the code of the first char, that of
the last, and the height in rows, and then every char from the first to the last as its width and that many columns,
bit 0 the top row. A char of width 0 is not in the font. Version 1 gives each code in one byte, version 2 in two, high
byte first. A char may be wider than a sprite's 5 columns.

The bytes go into `max_matrix::make_array<uint8_t>()`, which counts them, rather than a C array: a font of
MD_MAX72XX keeps its bytes as they are, and only its first and its last line change. A value that does not fit a byte
stops the build.

```cpp
constexpr auto kDigits PROGMEM{max_matrix::make_array<uint8_t>(
    'F', 1, '0', '1', 7,                // version 1, the chars 0 to 1, 7 rows high
    3, B00111110, B01000001, B00111110, // 0
    2, B01000010, B01111111)};          // 1

matrix.SetFont(kDigits);                // max_matrix::Error::kNotAFont for an array that is not a font of its length
matrix.SetText("10");
matrix.SetFont(max_matrix::kDefaultFont);  // the font MaxMatrix starts with
```

`SetFont()` takes the array with its length, so that the chars from the first to the last have to fill it exactly,
and no char can then be read past its end. A font forgotten in RAM, without `PROGMEM`, is refused as well, almost
always, as the Uno reads it from flash. A font known only by its address, from a table of fonts, goes with its
length: `SetFont({font, sizeof(kDigits)})`.

The font has to stay where it is as long as it is set, as a `PROGMEM` array does. Chars are looked up by their latin-1
code, the one `DecodeChar()` makes of UTF-8. The default font holds ASCII and the chars of [Umlauts](#umlauts), 8 rows
high, in 614 bytes; a sketch that draws no char does not link it.

## Development
The host-side tests build the library against a mock of the Arduino core, once with bit banging and once with SPI:

```sh
cmake --workflow --preset default
```

They need `g++`, CMake, Ninja and GoogleTest (`apt install cmake ninja-build libgtest-dev`). Compiling the examples with the real AVR toolchain needs `arduino-cli` with the `arduino:avr` core:

```sh
arduino-cli compile --fqbn arduino:avr:uno --library . examples/ScrollText
```

Both run in CI on every pull request, together with `arduino-lint`.

Every example also builds into a simulator, which runs the sketch unchanged on the PC and draws the panel in the terminal, as a module of the given type would show it:

```sh
build/Simulator-ScrollText-bitbang --wiring FC16
```

`--wiring` takes `FC16` (the default), `GENERIC`, `PAROLA`, `ICSTATION` or `DR0CR0RR0` to `DR1CR1RR1`, and `--upside-down` turns the board around. A sketch with the wrong module type shows the text turned or mirrored, as the hardware would.

With `--web` it draws in a browser instead, on <http://localhost:8080/>, which VS Code forwards out of the dev container: the panel with the brightness of every module, the frames on the wire, the module type and mounting to switch while the sketch runs, and the controls of [Control over Serial](#control-over-serial). `--port` picks another port, for a second simulator beside it. `--tcp PORT` opens the sketch's `Serial` as a TCP port on `localhost`, for [the control program](#the-control-program): what it sends, the sketch reads, and what the sketch prints, it gets back.

`build/SimulatorAvr` runs the same, but with the binary avr-gcc made for the Uno rather than with the sketch built for
the PC: [simavr](https://github.com/buserror/simavr) simulates the ATmega328P, and its pins and SPI drive the MAX7219
model. CMake builds the examples for it with `arduino-cli` into `build/avr/` when it finds both:

```sh
build/SimulatorAvr --elf build/avr/bitbang/ScrollText/ScrollText.ino.elf --wiring FC16
```

[Wokwi](https://wokwi.com) runs the real AVR binary as well, on a simulated Uno with four FC-16 modules at pins 11, 10
and 13, so that the bit banging and the SPI of the board are what drive the LEDs. `diagram.json` and `wokwi.toml` in
the root describe that board; build an example into the file `wokwi.toml` names and start it with *Wokwi: Start
Simulator* from the [Wokwi extension](https://docs.wokwi.com/vscode/getting-started) for VS Code, which is free for
open source:

```sh
tools/wokwi.py Sprites          # or with --spi, for hardware SPI on the same pins
```

Wokwi has two of the eight module types (FC-16 and Parola) and shows no frames; the simulator above covers those.

The pictures in [docs/wiring/](docs/wiring/README.md) are drawn from the library and the MAX7219 model, not by hand. After a change
that moves a dot, `build/host/DocuPictures --write docs/wiring` draws them again; until then the test `wiring/pictures` fails.
