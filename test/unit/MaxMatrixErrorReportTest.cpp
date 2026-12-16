// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * The report of MAXMATRIX_DEV_ERROR_DETECT as a sketch without a report of its
 * own gets it: the library's default. Built into a program of its own, the only
 * one with MAXMATRIX_TEST_DEFAULT_REPORT, as test/support/ defines the report
 * itself to record it; in the programs of the levels this file is empty. Tested
 * by #ifdef, not by value (T-27): it is no switch of the library.
 */
#ifdef MAXMATRIX_TEST_DEFAULT_REPORT

#include <gtest/gtest.h>
#include <stdint.h>

#include "Arduino.h"
#include "MaxMatrix.h"
#include "test/support/fixtures/unit/MaxMatrixErrorReportFixture.h"

namespace max_matrix {
namespace {

/*!
 * Test that a call that fails, GetColumn() left of the panel, prints its name
 * and the error on Serial by the default report.
 */
TEST(MaxMatrixErrorReportTest, DefaultReportPrintsOnSerial) {
  mock::Reset(kDataInPin, kChipSelectPin, kClockPin, kNumberOfModules);
  MatrixOf<kNumberOfModules> const matrix{DataInPin{kDataInPin},
                                          ChipSelectPin{kChipSelectPin},
                                          ClockPin{kClockPin}};
  mock::serial_output.clear();

  Error const error{matrix.GetColumn(X{-1}).GetError()};

  ASSERT_EQ(error, Error::kOutOfRange);
  EXPECT_EQ(mock::serial_output, "MaxMatrix GetColumn: out of range\r\n");
}

}  // namespace
}  // namespace max_matrix
#endif  // MAXMATRIX_TEST_DEFAULT_REPORT
