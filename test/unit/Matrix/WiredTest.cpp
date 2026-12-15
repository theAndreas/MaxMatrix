// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* The buffer as wired: which columns go out, and when nothing has to. */

#include "Matrix/Wired.h"

#include <gtest/gtest.h>
#include <stdint.h>

#include <vector>

#include "Arduino.h"
#include "Max7219.h"
#include "test/support/MaxMatrixTestSupport.h"
#include "test/support/fixtures/unit/Matrix/WiredFixture.h"

namespace max_matrix {
namespace {

// One column of one module changed, in a module within the chain.
TEST_F(WiredTest, ChangedColumnGoesOutInOneFrame) {
  int32_t const frames_before{mock::frames};
  wired_.StoreBit(kColumn, 1, true);

  wired_.Send();

  EXPECT_EQ(mock::frames - frames_before, 1);
}

/* a changed column of a module goes out with the same column of every other
 * module: digit 3, register 04, for each, 02 for module 2 */
TEST_F(WiredTest, ChangedColumnIsSentForEveryModule) {
  wired_.StoreBit(kColumn, 1, true);

  wired_.Send();

  EXPECT_EQ(mock::last_frame, (std::vector<uint8_t>{0x04, 0x00, 0x04, 0x00,
                                                    0x04, 0x02, 0x04, 0x00}));
}

/* Clear() has to reach LEDs the buffer knows nothing of: after power-up the
 * registers hold anything while the buffer is empty, so a clear that sent only
 * what changed in the buffer would send nothing */
TEST_F(WiredMatrixTest, InitClearsWhatThePowerUpLeft) {
  mock::Reset(kDataInPin, kChipSelectPin, kClockPin, kNumberOfModules);
  mock::chain.chips[0].digit[0] = 0xA5;
  mock::chain.chips[3].digit[7] = 0xA5;

  ASSERT_EQ(matrix_.Init().GetError(), Error::kOk);

  EXPECT_EQ(Display(), std::vector<uint8_t>(kNumberOfColumns));
}

// SetText() draws every column again, but none of them changes.
TEST_F(WiredMatrixTest, DrawingTheSameTextAgainSendsNothing) {
  matrix_.SetText("Hi!");
  int32_t const frames_before{mock::frames};

  matrix_.SetText("Hi!");

  EXPECT_EQ(mock::frames, frames_before);
}

// A dot that is lit already.
TEST_F(WiredMatrixTest, SettingADotAsItIsSendsNothing) {
  matrix_.SetDot(Point{X{0}, Y{0}}, true);
  int32_t const frames_before{mock::frames};

  matrix_.SetDot(Point{X{0}, Y{0}}, true);

  EXPECT_EQ(mock::frames, frames_before);
}

}  // namespace
}  // namespace max_matrix
