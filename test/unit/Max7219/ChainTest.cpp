// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The transfer to the chain: the pins and the bus it takes, and every bit
// within a frame.

#include <gtest/gtest.h>
#include <stdint.h>

#include <vector>

#include "Arduino.h"
#include "Max7219.h"
#include "test/support/MaxMatrixTestSupport.h"
#include "test/support/fixtures/unit/Max7219/ChainFixture.h"

#if MAXMATRIX_USE_SPI
#include "SPI.h"
#endif

namespace max_matrix {
namespace {

/*!
 * Test that chip select is an output once Init() has run, in the fixture.
 */
TEST_F(ChainTest, ChipSelectIsAnOutput) {
  uint8_t const mode{mock::pin_mode[kChipSelectPin]};

  EXPECT_EQ(mode, OUTPUT);
}

/*!
 * Test that chip select is left high after a transfer; chip select was not an
 * output in SPI mode, and the SPI transaction was never ended.
 */
TEST_F(ChainTest, ChipSelectIsHighAfterTheTransfers) {
  Transfer();

  EXPECT_EQ(mock::pin_level[kChipSelectPin], HIGH);
}

/*!
 * Test that a transfer leaves no SPI transaction open, as an open one would
 * keep another device off the bus.
 */
TEST_F(ChainTest, NoTransactionIsLeftOpen) {
  Transfer();

  EXPECT_FALSE(mock::transaction_open);
}

/*!
 * Test that a sketch that draws with the interrupts off, as inside a critical
 * section of its own, finds them off afterwards: the library puts back the
 * state it found rather than turning them on (AVR-2, ATOMIC_RESTORESTATE).
 */
TEST_F(ChainTest, InterruptsThatWereOffStayOff) {
  SREG = 0x00;

  Transfer();
  uint8_t const status_register_after{SREG};
  SREG = 0x80;

  EXPECT_EQ(status_register_after, 0x00);
}

/*!
 * Test that a transfer writes the pins through their port registers exactly
 * when the build says so: the AVR writes its pins through their port registers;
 * every other board, and the AVR when told so, through digitalWrite(), which
 * every core has.
 */
TEST_F(ChainTest, PinsGoThroughPortRegistersWhenTheyAreConfigured) {
  Transfer();

  EXPECT_EQ(mock::port_register_writes > 0, MAXMATRIX_USE_PORT_REGISTERS == 1);
}

/*!
 * Test that a transfer goes through SPI exactly when the build says so, as the
 * other transfer path would light the same LEDs.
 */
TEST_F(ChainTest, TransfersGoThroughSpiWhenItIsConfigured) {
  Transfer();

  EXPECT_EQ(mock::UsesSpi(), MAXMATRIX_USE_SPI == 1);
}

// With SPI, the bus drives data in and clock at pins of its own, so that only
// chip select is the sketch's
INSTANTIATE_TEST_SUITE_P(
    EachPin, PinBeyondTheBoardTest,
    ::testing::Values(
#if !MAXMATRIX_USE_SPI
        PinCase{"DataIn", kBeyondPin, kChipSelectPin, kClockPin},
        PinCase{"Clock", kDataInPin, kChipSelectPin, kBeyondPin},
#endif
        PinCase{"ChipSelect", kDataInPin, kBeyondPin, kClockPin}),
    CaseName<PinCase>);

/*!
 * Test that Init() refuses a pin one beyond the last pin of the board as out of
 * range.
 */
TEST_P(PinBeyondTheBoardTest, IsRefusedByInit) {
  Error const error{pinned_.Init().GetError()};

  EXPECT_EQ(error, Error::kOutOfRange);
}

/*!
 * Test that Init() with a pin beyond the board leaves the state none, so that a
 * sketch that drops the error finds it in GetState().
 */
TEST_P(PinBeyondTheBoardTest, LeavesTheMatrixNotSetUp) {
  pinned_.Init();

  EXPECT_EQ(pinned_.GetState(), State::kNone);
}

/*!
 * Test that Init() with a pin beyond the board sends no frame, not on the other
 * two pins either, which the board has.
 */
TEST_P(PinBeyondTheBoardTest, SendsNothing) {
  pinned_.Init();

  EXPECT_EQ(mock::frames, 0);
}

/*!
 * Test that Init() with a pin beyond the board leaves all three pins inputs, as
 * the pins are checked before the first of them is made an output.
 */
TEST_P(PinBeyondTheBoardTest, LeavesEveryPinAnInput) {
  pinned_.Init();

  EXPECT_EQ(mock::pin_mode[kDataInPin], INPUT);
  EXPECT_EQ(mock::pin_mode[kChipSelectPin], INPUT);
  EXPECT_EQ(mock::pin_mode[kClockPin], INPUT);
}

INSTANTIATE_TEST_SUITE_P(
    EachPin, LastPinTest,
    ::testing::Values(
#if !MAXMATRIX_USE_SPI
        PinCase{"DataIn", kLastPin, kChipSelectPin, kClockPin},
        PinCase{"Clock", kDataInPin, kChipSelectPin, kLastPin},
#endif
        PinCase{"ChipSelect", kDataInPin, kLastPin, kClockPin}),
    CaseName<PinCase>);

/*!
 * Test that Init() takes the greatest number a pin may have and leaves the
 * matrix ready.
 */
TEST_P(LastPinTest, IsTakenByInit) {
  Error const error{pinned_.Init().GetError()};

  EXPECT_EQ(error, Error::kOk);
  EXPECT_EQ(pinned_.GetState(), State::kReady);
}

/*!
 * Test that the last pin carries the transfers: Init() sends the intensity it
 * starts with, 5, to every chip.
 */
TEST_P(LastPinTest, CarriesTheTransfers) {
  ASSERT_EQ(pinned_.Init().GetError(), Error::kOk);

  EXPECT_EQ(ChipValues(&Max7219::intensity),
            (std::vector<uint8_t>{5, 5, 5, 5}));
}

// A failed Init() keeps the pins the chain was set up with

/*!
 * Test that Init() of a matrix set up already refuses a chip select pin beyond
 * the board as out of range.
 */
TEST_F(ChainTest, InitAfterAChipSelectPinBeyondTheBoardIsRefused) {
  matrix_.SetChipSelectPin(kBeyondPin);

  Error const error{matrix_.Init().GetError()};

  EXPECT_EQ(error, Error::kOutOfRange);
}

/*!
 * Test that a failed Init() leaves the state ready, as the chain was set up
 * before and still is.
 */
TEST_F(ChainTest, FailedInitLeavesTheMatrixReady) {
  matrix_.SetChipSelectPin(kBeyondPin);

  matrix_.Init();

  EXPECT_EQ(matrix_.GetState(), State::kReady);
}

/*!
 * Test that a matrix whose Init() on a pin beyond the board failed draws "Hi!"
 * on the old pins: 7F 08 08 7F, the space, 44 7D 40, the space, 5F.
 */
TEST_F(ChainTest, MatrixDrawsOnTheOldPinsAfterAFailedInit) {
  matrix_.SetChipSelectPin(kBeyondPin);
  matrix_.Init();

  matrix_.SetText("Hi!");

  EXPECT_EQ(LeftEdge(matrix_, 10),
            (std::vector<uint8_t>{0x7F, 0x08, 0x08, 0x7F, 0x00, 0x44, 0x7D,
                                  0x40, 0x00, 0x5F}));
}

/*!
 * Test that a matrix whose Init() failed sends nothing of what it draws; it
 * used to send it to a chain that was never set up: with SPI, the Uno waited
 * for ever on a byte before SPI.begin(), and bit banging wrote the register of
 * the core's NOT_A_PORT, address 0, the register r0.
 */
TEST_F(ChainTest, NothingIsSentBeforeInitSucceeded) {
  mock::Reset(kDataInPin, kChipSelectPin, kClockPin, kNumberOfModules);
  MatrixOf<kNumberOfModules> matrix{
      DataInPin{kDataInPin}, ChipSelectPin{kBeyondPin}, ClockPin{kClockPin}};
  ASSERT_EQ(matrix.Init().GetError(), Error::kOutOfRange);

  matrix.SetDot(Point{X{0}, Y{0}}, true);
  // A frame for every module at once, as SetIntensity() sent one before it
  // refused a matrix not set up itself
  matrix.RegisterWrite(max7219::Register::kIntensity, 1);
  matrix.Update();

  EXPECT_EQ(mock::frames, 0);
}

#if MAXMATRIX_USE_SPI
/*!
 * Test that with SPI, Init() takes data in and clock beyond the board: the pin
 * constructor takes them only so that a sketch builds with bit banging and with
 * SPI alike; with SPI they are the bus's.
 */
TEST_F(ChainTest, DataInAndClockBeyondTheBoardAreLeftToTheBus) {
  MatrixOf<kNumberOfModules> matrix{DataInPin{kBeyondPin},
                                    ChipSelectPin{kChipSelectPin},
                                    ClockPin{kBeyondPin}};

  Error const error{matrix.Init().GetError()};

  EXPECT_EQ(error, Error::kOk);
}

/*!
 * Test that Init() of a matrix given a bus sends the intensity it starts with,
 * 5, to every chip on that bus.
 */
TEST_F(ChainBusTest, InitSendsOnTheBusGiven) {
  ASSERT_EQ(on_bus_.Init().GetError(), Error::kOk);

  EXPECT_EQ(ChipValues(&Max7219::intensity),
            (std::vector<uint8_t>{5, 5, 5, 5}));
}

/*!
 * Test that Init() of a matrix given another bus makes no call on SPI; the mock
 * counts a call on a bus the chain is not wired to as an error.
 */
TEST_F(ChainBusTest, SpiIsLeftAlone) {
  on_bus_.Init();

  EXPECT_EQ(mock::errors, 0);
}

/*!
 * Test that a Matrix with its own buffer, given a bus, sends the intensity it
 * starts with on that bus, as Matrix has a constructor for a bus beside that of
 * MatrixOf.
 */
TEST_F(ChainBusTest, MatrixWithItsOwnBufferSendsOnTheBusGiven) {
  array<Byte, BufferSize(kNumberOfModules)> buffer{};
  Matrix matrix{SPI1, ChipSelectPin{kChipSelectPin}, buffer};

  ASSERT_EQ(matrix.Init().GetError(), Error::kOk);

  EXPECT_EQ(ChipValues(&Max7219::intensity),
            (std::vector<uint8_t>{5, 5, 5, 5}));
}

/*!
 * Test that Init() of a matrix given a bus refuses a chip select pin beyond the
 * board, as with a bus given, chip select is the one pin left to check.
 */
TEST_F(ChainBusTest, ChipSelectBeyondTheBoardIsRefusedByInit) {
  MatrixOf<kNumberOfModules> matrix{SPI1, ChipSelectPin{kBeyondPin}};

  Error const error{matrix.Init().GetError()};

  EXPECT_EQ(error, Error::kOutOfRange);
}
#endif

/*!
 * Test that the three pins are made by the compiler, as a sketch keeps its pins
 * in constants.
 */
TEST_F(ChainTest, PinsAreMadeWhenCompiling) {
  static_assert(DataInPin{11}.number == 11, "data in");
  static_assert(ChipSelectPin{10}.number == 10, "chip select");
  static_assert(ClockPin{13}.number == 13, "clock");

  EXPECT_EQ(ClockPin{13}.number, 13);
}

}  // namespace
}  // namespace max_matrix
