// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* The fixtures of MaxMatrixErrorTest.cpp: a way a call can fail, and the text
 * of every error. */
#ifndef MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MAXMATRIXERRORFIXTURE_H_
#define MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MAXMATRIXERRORFIXTURE_H_

#include <gtest/gtest.h>

#include <array>
#include <ostream>
#include <string>
#include <vector>

#include "Arduino.h"
#include "test/support/MaxMatrixTestSupport.h"

namespace max_matrix {

/* a whole line to a command of its own, and why it failed */
inline Error FeedText(Matrix& matrix, std::string const& text) {
  Command command;
  Interval shift_interval{50};
  TextPrint answer;
  Result<CommandState> result{CommandState::kPending};

  for (char const c : text) {
    result = command.Feed(matrix, shift_interval, c, answer);
  }
  return result.GetError();
}

/* The tests on the fixture take the name of the file, as TS-7 asks. */
class MaxMatrixErrorTest : public MaxMatrixTest {};

/* a way a call can fail, with the reason it gives and the function of Matrix
 * that reports it, if any */
struct ErrorCase {
  char const* name;
  Error (*call)(Matrix&);
  Error expected;
  char const* api;
};

inline void PrintTo(ErrorCase const& error_case, std::ostream* out) {
  *out << error_case.name;
}

inline std::string ErrorCaseName(
    ::testing::TestParamInfo<ErrorCase> const& info) {
  return info.param.name;
}

/* what MAXMATRIX_DEV_ERROR_DETECT reports of a case: its function once, or
 * nothing without the switch */
inline std::vector<Report> ReportsOf(ErrorCase const& error_case) {
  std::vector<Report> expected;
  if (kDevErrorDetect && (error_case.api != nullptr)) {
    expected.emplace_back(error_case.api, error_case.expected);
  }
  return expected;
}

class ErrorCaseTest : public MaxMatrixTest,
                      public ::testing::WithParamInterface<ErrorCase> {};

/* an error and its text, as SerialControl answers with it */
struct TextCase {
  char const* name;
  Error error;
  char const* text;
};

inline void PrintTo(TextCase const& text_case, std::ostream* out) {
  *out << text_case.name;
}

inline std::string TextCaseName(
    ::testing::TestParamInfo<TextCase> const& info) {
  return info.param.name;
}

constexpr std::array<TextCase, 9> kTextCases{{
    {"Ok", Error::kOk, "ok"},
    {"OutOfRange", Error::kOutOfRange, "out of range"},
    {"UnknownChar", Error::kUnknownChar, "unknown char"},
    {"NoText", Error::kNoText, "no text"},
    {"NotANumber", Error::kNotANumber, "not a number"},
    {"UnknownCommand", Error::kUnknownCommand, "unknown command"},
    {"LineTooLong", Error::kLineTooLong, "line too long"},
    {"NotAFont", Error::kNotAFont, "not a font"},
    {"NotSetUp", Error::kNotSetUp, "not set up"},
}};
// a new error that kErrorNames has needs its text here as well
static_assert(kTextCases.size() == kNumberOfErrors, "every error has a case");

class ErrorTextTest : public ::testing::TestWithParam<TextCase> {};

}  // namespace max_matrix

#endif  // MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MAXMATRIXERRORFIXTURE_H_
