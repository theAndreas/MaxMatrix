// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// What the tests of ControlCommandTest.cpp share.
#ifndef MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLCOMMANDFIXTURE_H_
#define MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLCOMMANDFIXTURE_H_

#include <array>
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

// A command SerialControl knows, and the line it is spelled as
struct CommandLine {
  char const* name;
  std::string (*make)();
  char const* line;
};

constexpr std::array<CommandLine, 9> kCommandLines{{
    {"Text", [] { return control_command::MakeText("Hello", false); },
     "text=Hello"},
    {"TextShift", [] { return control_command::MakeText("Hello", true); },
     "textShift=Hello"},
    {"Intensity", [] { return control_command::MakeIntensity(15); },
     "intensity=15"},
    {"Speed", [] { return control_command::MakeSpeed(500); }, "speed=500"},
    {"Space", [] { return control_command::MakeSpace(0); }, "space=0"},
    {"LitDot", [] { return control_command::MakeDot(31, 7, true); },
     "setDot=31,7,1"},
    {"DarkDot", [] { return control_command::MakeDot(0, 0, false); },
     "setDot=0,0,0"},
    {"Clear", [] { return control_command::MakeClear(); }, "clear"},
    {"Picture", [] { return control_command::MakePicture(); }, "picture"},
}};

class CommandLineTest : public ::testing::TestWithParam<CommandLine> {};

// A char that is no hex digit, in the first column's high or low digit: each
// lies just outside one of the three ranges of hex digits
struct NoHexDigit {
  char const* name;
  char digit;
  size_t position;
};

constexpr std::array<NoHexDigit, 6> kNoHexDigits{{
    {"BelowTheDigits", '/', 0},
    {"AboveTheDigits", ':', 1},
    {"BelowTheCapitals", '@', 0},
    {"AboveTheCapitals", 'G', 1},
    {"BelowTheSmallLetters", '`', 0},
    {"AboveTheSmallLetters", 'g', 1},
}};

class NoHexDigitTest : public ::testing::TestWithParam<NoHexDigit> {};

// Any other line is no answer to picture
struct OtherLine {
  char const* name;
  char const* line;
};

constexpr std::array<OtherLine, 2> kOtherLines{{
    {"Ok", "ok"},
    {"Error", "error: unknown command"},
}};

class OtherLineTest : public ::testing::TestWithParam<OtherLine> {};

#endif  // MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLCOMMANDFIXTURE_H_
