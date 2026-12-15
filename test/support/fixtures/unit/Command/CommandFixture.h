// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* The fixture of CommandTest.cpp: a command that is sent whole lines. */
#ifndef MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_COMMAND_COMMANDFIXTURE_H_
#define MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_COMMAND_COMMANDFIXTURE_H_

#include <stdint.h>

#include <string>
#include <vector>

#include "test/support/MaxMatrixTestSupport.h"

namespace max_matrix {

/* The tests on the fixture take the name of the file, as TS-7 asks. */
class CommandTest : public MaxMatrixTest {
 protected:
  Command command_;
  /* the sketch's, which speed= sets */
  Interval shift_interval_{50};
  TextPrint answer_;

  /* sends a line as a program does, char by char, and returns what the last
   * char brought; answer_ holds the answer to this line alone */
  Result<CommandState> Send(std::string const& line) {
    answer_.text.clear();
    Result<CommandState> result{CommandState::kPending};
    for (char const c : line) {
      result = command_.Feed(matrix_, shift_interval_, c, answer_);
    }
    return result;
  }

  /* the panel dark, laid out as Display() lays it out */
  static std::vector<uint8_t> Dark() {
    return std::vector<uint8_t>(kNumberOfColumns);
  }
};

}  // namespace max_matrix

#endif  // MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_COMMAND_COMMANDFIXTURE_H_
