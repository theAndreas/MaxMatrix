# How the library is built

## The matrix buffer

`matrix_buffer_` mirrors what is on the LEDs: **one byte per column, one bit per row**
(bit 0 is row 0), columns of all modules in a row, module 0 first — as wired, which for
the module type `kDr0Cr0Rr1` is also how the viewer sees it; `docs/wiring/wiring-*.svg` show all eight.
The buffer is what `get…` functions read — the MAX7219 cannot be read back.

The buffer is the sketch's, and so is the length of the chain: `MatrixOf<N>` brings a buffer
of `BufferSize(N)` bytes in a base class, which is made before the `Matrix` it is
handed to, and `Matrix` takes any buffer at run time, as a span whose length says how many
modules the chain has, as the Arduino IDE passes a sketch's defines to no library. So nothing
in the library may size an array by the chain: what needs the whole panel works in place, a
column at a time, or on a pair of modules, as `internal::Panel::ChangeOrientation()` does,
and `Send()` hands the chain the buffer and a column, whose values lie a module's columns
apart.

Drawing only changes the buffer. `internal::Wired` keeps which columns of a module changed, one
bit each in `changed_columns_`, and `Send()` sends each of them in one frame for all modules:
eight frames at most for a whole picture. The facade decides when: with `auto_update_`, the
default, every public function that draws calls `UpdateIfAuto()` before it returns, so that each
call shows its result; with it off, only `Update()` sends. A new public function that draws
ends with `UpdateIfAuto()` as well, and nothing below the facade sends. `Clear()` marks every
column, even one that was empty already, because after power-up the registers hold anything.
`Batch` turns `auto_update_` off for the life of a block and puts back what it found, so
that a sketch cannot forget to turn it on again; the sketch-facing docs lead with it.

The library reads no clock (H-2, AVR-4): `ShiftStep()` shifts a text one column on every call, and
the sketch decides when, as a rule with an `Interval` (`src/Interval/`), which takes the clock it is
given and says when the next step is due. `Command` sets that `Interval` for `speed=`, as the sketch
hands it to `Feed()` beside the matrix. Wordclock does the same: its platform reads the clock, its
firmware counts ticks.

## The parts

Dependencies point one way: `internal::Text` → `font` and `internal::Panel`,
`internal::Panel` → `internal::Wired` → `internal::Chain` → `Arduino.h` / `SPI.h`. Each part is a
member of the one above it, by value and without virtual functions, so that the parts cost no
RAM of their own; `internal::Text` is handed the panel by every function that draws, rather
than keeping a reference, which cost 86 bytes of flash in `ScrollText` (see its header).

`Command` sits on top of the facade rather than in it: the sketch owns it beside its
`Matrix` and hands it the matrix with every char, as the panel is handed to the text. A sketch
that does not use it pays nothing, because the linker drops what no one calls; `Basics` and
`ScrollText` are the same size with it as without.

## Two coordinate systems

- **`internal::Panel`** (`SetColumn`, `SetRow`, `SetDot`, `ShiftLeft`, `DrawLine`, …) takes coordinates as
  the viewer sees them.
- **`internal::Wired`** works on the buffer and the hardware as wired and knows nothing about
  orientation. Its functions have the same names; the object says which system is meant.

Between them, `ConvertDotToBuffer()` is the only function that knows the matrix orientation
and the module type: the matrix orientation (0, 180) turns the whole panel, the module type then
says which digit register and bit drive a dot within its module, by the three properties
MD_MAX72XX names its hardware types by (DR, CR, RR), one bit each of `ModuleType`. It
maps one dot as the viewer sees it to a buffer column and bit. Lines go through
`GetLine()`/`SetLine()`; shifting and changing the mapping work on the picture in viewer
coordinates, a column of it at a time.

The shapes, `DrawLine()`, `DrawRect()`, `FillRect()` and `DrawCircle()`, are drawn dot by dot
through `SetDot()`; a column of a bitmap, a glyph or a sprite goes through `DrawColumn()`, which
the text uses as well. Their sums are kept from overflowing an `int`, which is 16 bits on the
Uno: the line and the circle add up in `int32_t`, which only a sketch that draws them pays for,
a rectangle walks only the part of it on the panel, and a column returns early where the sum
could overflow, as the text should not pay for the shapes.

A new feature that works on coordinates builds on these and never branches on an orientation
or a module type itself. When every function handled the orientations on its own, rows, shifts and dots
disagreed in all but orientation 0.

## Hardware access

Only `internal::Chain` touches the pins. A transfer to the MAX7219 chain is framed by
`StartTransmission()` and `StopTransmission()`, which drive chip select and, in SPI mode, begin
and end the SPI transaction. Every module in the chain gets one address/value pair per frame.
`WriteRegisterAll()` (one value for every module) and `WriteRegisterEach()` (one value per
module) are the two kinds of frame. Bit banging and SPI are selected with `#if` on
`MAXMATRIX_USE_SPI` in `Transfer()`, and in `Init()` and the members for the two pins only bit
banging uses; both branches have to keep working. With SPI the chain keeps the bus instead, the
global `SPI` or the one a sketch names, `MatrixOf<4>{SPI1, ChipSelectPin{13}}`, for a board with
two (roadmap.md item 47); DIN and CLK are then the bus's, and the pin constructor takes them only so that a
sketch builds both ways. The mock has `SPI` and `SPI1`, and `mock::chain_bus` says which the chain
is wired to: a call on the other counts as an error.

The pins are written through their port registers, not with `digitalWrite()`: `Init()` looks up
each pin's port and bit once (`digitalPinToPort()`, `digitalPinToBitMask()`), and a write takes
`portOutputRegister()` of the port, with the interrupts held off as `digitalWrite()` holds them
off. That made a bit-banged frame four times as fast (measured in simavr). The mock's port
registers are objects that pass every bit on to the pins, so the host tests run the same code.
The port registers are the AVR's alone, `MAXMATRIX_USE_PORT_REGISTERS`, on by default where
`ARDUINO_ARCH_AVR` is, as the mock defines it: every other board writes its pins through
`digitalWrite()`, which every core has, and the variant `portable` tests that way on the host and
compiles it for the Uno (roadmap.md item 46).
