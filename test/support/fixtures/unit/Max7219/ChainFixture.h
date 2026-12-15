// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* The fixtures of ChainTest.cpp: a matrix that makes every kind of transfer, on
 * pins at the edge of the board's, and on a bus of its own. */
#ifndef MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MAX7219_CHAINFIXTURE_H_
#define MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MAX7219_CHAINFIXTURE_H_

#include <gtest/gtest.h>
#include <stdint.h>

#include "Arduino.h"
#include "test/support/MaxMatrixTestSupport.h"

namespace max_matrix {

uint8_t const kLastPin{NUM_DIGITAL_PINS - 1};
uint8_t const kBeyondPin{NUM_DIGITAL_PINS};

/* The tests on the fixture take the name of the file, as TS-7 asks. */
class ChainTest : public MaxMatrixTest {
 protected:
  /* a text drawn, a module type changed, and a text shifted to its end: every
   * kind of transfer the matrix makes */
  void Transfer() {
    matrix_.SetText("Hi!");
    matrix_.SetModuleType(ModuleType::kIcstation);
    ASSERT_EQ(matrix_.SetTextWithShift("Hello").GetError(), Error::kOk);
    ShiftUntilReady(matrix_);
  }
};

/* the three pins of a chain, one of them at the edge of the board's */
struct PinCase {
  char const* name;
  uint8_t data_in;
  uint8_t chip_select;
  uint8_t clock;
};

/* a matrix on the pins of a case, beside the fixture's, on a chain reset */
class PinTest : public ChainTest,
                public ::testing::WithParamInterface<PinCase> {
 protected:
  MatrixOf<kNumberOfModules> pinned_{DataInPin{GetParam().data_in},
                                     ChipSelectPin{GetParam().chip_select},
                                     ClockPin{GetParam().clock}};
};

/* Init() took a pin beyond the board's: the core looks a pin up in tables of
 * NUM_DIGITAL_PINS entries without a check, so that the bit banging wrote to
 * whatever address the bytes past them made, on the Uno pin 20 to address 0,
 * the register r0, and pin 21 to PORTB */
class PinBeyondTheBoardTest : public PinTest {
 protected:
  void SetUp() override {
    PinTest::SetUp();
    mock::Reset(kDataInPin, kChipSelectPin, kClockPin, kNumberOfModules);
  }
};

/* the last pin of the board is one of it */
class LastPinTest : public PinTest {
 protected:
  void SetUp() override {
    PinTest::SetUp();
    mock::Reset(GetParam().data_in, GetParam().chip_select, GetParam().clock,
                kNumberOfModules);
  }
};

#if MAXMATRIX_USE_SPI
/* a matrix on a bus other than SPI, as a board with two may want, on a chain
 * wired to that bus */
class ChainBusTest : public ChainTest {
 protected:
  void SetUp() override {
    ChainTest::SetUp();
    mock::Reset(kDataInPin, kChipSelectPin, kClockPin, kNumberOfModules);
    mock::chain_bus = &SPI1;
  }

  MatrixOf<kNumberOfModules> on_bus_{SPI1, ChipSelectPin{kChipSelectPin}};
};
#endif

}  // namespace max_matrix

#endif  // MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MAX7219_CHAINFIXTURE_H_
