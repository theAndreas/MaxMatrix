// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The fixtures of SimulatorWebTest.cpp: the texts a sketch prints, and the JSON
// the page is sent for each.
#ifndef MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_WEB_SIMULATORWEBFIXTURE_H_
#define MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_WEB_SIMULATORWEBFIXTURE_H_

#include <gtest/gtest.h>
#include <stddef.h>

#include <array>

/*
 * What a sketch prints goes to the page inside a JSON string, in a WebSocket
 * text frame. A quote or backslash would end or break the string, and a byte
 * that is not valid UTF-8, such as a latin-1 umlaut, makes the browser close
 * the connection; so everything outside printable ASCII is written as \u00XX.
 */
struct JsonCase {
  char const* name;
  char const* text;
  size_t length;
  char const* json;
};

constexpr std::array<JsonCase, 4> kJsonCases{{
    {"LineEnd", "ok\r\n", 4, "ok\\u000D\\u000A"},
    {"QuoteAndBackslash", R"(say "hi" \ bye)", 14, R"(say \"hi\" \\ bye)"},
    {"Latin1", "\xE4", 1, "\\u00E4"},
    {"ControlChars", "\x00\x1F\x7F", 3, R"(\u0000\u001F\u007F)"},
}};

class SerialOutputTest : public ::testing::TestWithParam<JsonCase> {};

#endif  // MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_WEB_SIMULATORWEBFIXTURE_H_
