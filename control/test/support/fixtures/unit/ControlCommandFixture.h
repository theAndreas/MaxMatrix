// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// What the tests of ControlCommandTest.cpp share.
#ifndef MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLCOMMANDFIXTURE_H_
#define MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLCOMMANDFIXTURE_H_

#include <string>

#include "MaxMatrixConfig.h"

/*
 * The longest line the board takes. A line longer than its buffer is dropped
 * there whole, so the program does not send it; the buffer counts bytes, and an
 * umlaut takes two of them in UTF-8.
 */
inline std::string Longest() {
  return std::string(MAXMATRIX_COMMAND_LINE_LENGTH, 'x');
}

#endif  // MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLCOMMANDFIXTURE_H_
