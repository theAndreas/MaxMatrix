// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* The fixtures of WiredTest.cpp: the buffer as wired, on its own and through
 * the matrix. */
#ifndef MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MATRIX_WIREDFIXTURE_H_
#define MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MATRIX_WIREDFIXTURE_H_

#include <gtest/gtest.h>
#include <stdint.h>

#include "Arduino.h"
#include "Matrix/Wired.h"
#include "test/support/MaxMatrixTestSupport.h"

namespace max_matrix {

/* internal::Wired itself, set up on the chain of the examples with all it
 * shows sent, so that a test names the buffer column as wired rather than
 * reaching it through an orientation */
class WiredTest : public ::testing::Test {
 protected:
  array<Byte, BufferSize(kNumberOfModules)> buffer_{};
  internal::Wired wired_{DataInPin{kDataInPin}, ChipSelectPin{kChipSelectPin},
                         ClockPin{kClockPin}, buffer_};

  void SetUp() override {
    mock::Reset(kDataInPin, kChipSelectPin, kClockPin, kNumberOfModules);
    ASSERT_TRUE(wired_.GetChain().Init(kNumberOfModules).IsOk());
    wired_.Send();
  }

  /* every bit went out within a frame */
  void TearDown() override { EXPECT_EQ(mock::errors, 0); }
};

/* column 3 of module 2 */
constexpr uint8_t kColumn{(2 * kColumnNumberOfModule) + 3};

/* The tests through the matrix, as a sketch sees what Wired sends. */
class WiredMatrixTest : public MaxMatrixTest {};

}  // namespace max_matrix

#endif  // MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MATRIX_WIREDFIXTURE_H_
