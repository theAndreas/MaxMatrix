// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The fixtures of BitTest.cpp: the bits of a byte and of a word.
#ifndef MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_UTILITY_BITFIXTURE_H_
#define MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_UTILITY_BITFIXTURE_H_

#include <cstdint>

#include "Utility/Bit.h"

namespace max_matrix {

using Bits = Bit<uint8_t>;
using WordBits = Bit<uint32_t>;

}  // namespace max_matrix

#endif  // MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_UTILITY_BITFIXTURE_H_
