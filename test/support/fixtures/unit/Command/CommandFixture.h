// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The fixture of CommandTest.cpp: a command that is sent whole lines.
#ifndef MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_COMMAND_COMMANDFIXTURE_H_
#define MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_COMMAND_COMMANDFIXTURE_H_

#include <stdint.h>

#include <array>
#include <string>
#include <vector>

#include "test/support/MaxMatrixTestSupport.h"

namespace max_matrix {

// The tests on the fixture take the name of the file, as TS-7 asks.
class CommandTest : public MaxMatrixTest {
 protected:
  Command command_;
  // The sketch's, which speed= sets
  Interval shift_interval_{50};
  TextPrint answer_;

  // Sends a line as a program does, char by char, and returns what the last
  // char brought; answer_ holds the answer to this line alone
  Result<CommandState> Send(std::string const& line) {
    answer_.text.clear();
    Result<CommandState> result{CommandState::kPending};
    for (char const c : line) {
      result = command_.Feed(matrix_, shift_interval_, c, answer_);
    }
    return result;
  }

  // The panel dark, laid out as Display() lays it out
  static std::vector<uint8_t> Dark() {
    return std::vector<uint8_t>(kNumberOfColumns);
  }
};

// A line the matrix refuses, and why
struct RefusedLine {
  char const* name;
  char const* line;
  Error error;
};

constexpr std::array<RefusedLine, 16> kRefusedLines{{
    {"UnknownCommand", "blink\n", Error::kUnknownCommand},
    {"ClearWithAValue", "clear=1\n", Error::kUnknownCommand},
    {"IntensityAbove15", "intensity=16\n", Error::kOutOfRange},
    {"IntensityWithoutAValue", "intensity=\n", Error::kNotANumber},
    {"IntensityOfALetter", "intensity=x\n", Error::kNotANumber},
    {"SpeedAbove65535", "speed=65536\n", Error::kOutOfRange},
    {"SpeedAboveEveryCount", "speed=99999999999999999999\n",
     Error::kOutOfRange},
    // 2^32, which a count in 32 bits wraps round to 0, a speed it would take
    {"SpeedOf2To32", "speed=4294967296\n", Error::kOutOfRange},
    {"NegativeSpace", "space=-1\n", Error::kNotANumber},
    {"SetDotOfOneNumber", "setDot=5\n", Error::kNotANumber},
    {"SetDotOfTwoNumbers", "setDot=1,2\n", Error::kNotANumber},
    {"SetDotRightOfThePanel", "setDot=32,0,1\n", Error::kOutOfRange},
    {"SetDotBelowThePanel", "setDot=1,8,1\n", Error::kOutOfRange},
    {"SetDotOfValue2", "setDot=1,2,2\n", Error::kOutOfRange},
    {"TextShiftWithoutText", "textShift=\n", Error::kNoText},
    {"TextWithAnUnknownChar", "text=a\x01\n", Error::kUnknownChar},
}};

class RefusedLineTest : public CommandTest,
                        public ::testing::WithParamInterface<RefusedLine> {};

// A line and the one line back a program pairs it with; an empty line has
// none
struct AnsweredLine {
  char const* name;
  char const* line;
  char const* answer;
};

constexpr std::array<AnsweredLine, 6> kAnsweredLines{{
    {"Done", "intensity=8\n", "ok\r\n"},
    {"DoneAfterCarriageReturn", "clear\r\n", "ok\r\n"},
    {"OutOfRange", "intensity=16\n", "error: out of range\r\n"},
    {"UnknownCommand", "blink\n", "error: unknown command\r\n"},
    {"Empty", "\n", ""},
    {"EmptyAfterCarriageReturn", "\r\n", ""},
}};

class AnsweredLineTest : public CommandTest,
                         public ::testing::WithParamInterface<AnsweredLine> {};

// Command on the panel in every mapping.
class CommandMappingTest : public MaxMatrixMappingTest {};

}  // namespace max_matrix

#endif  // MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_COMMAND_COMMANDFIXTURE_H_
