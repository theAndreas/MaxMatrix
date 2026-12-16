// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The fixtures of MaxMatrixErrorReportTest.cpp: the pins and the length of the
// chain of the matrix whose call fails.
#ifndef MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MAXMATRIXERRORREPORTFIXTURE_H_
#define MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MAXMATRIXERRORREPORTFIXTURE_H_

#include <stdint.h>

namespace max_matrix {

constexpr uint8_t kDataInPin{11};
constexpr uint8_t kChipSelectPin{10};
constexpr uint8_t kClockPin{13};
constexpr uint8_t kNumberOfModules{4};

}  // namespace max_matrix

#endif  // MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MAXMATRIXERRORREPORTFIXTURE_H_
