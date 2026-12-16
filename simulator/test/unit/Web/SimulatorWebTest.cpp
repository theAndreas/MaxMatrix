// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The simulator's page: the JSON it is sent.

#include "Web/SimulatorWeb.h"

#include <gtest/gtest.h>
#include <stddef.h>

#include <array>
#include <string>

#include "test/support/CaseName.h"

namespace {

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

INSTANTIATE_TEST_SUITE_P(Json, SerialOutputTest,
                         ::testing::ValuesIn(kJsonCases), CaseName<JsonCase>);

/*!
 * Test that a char of each kind beside the printable ASCII, and the two a
 * string escapes, is escaped for a string of JSON.
 */
TEST_P(SerialOutputTest, IsEscapedForJson) {
  std::string const text{GetParam().text, GetParam().length};

  std::string const json{SimulatorWeb::ConvertToJsonString(text)};

  EXPECT_EQ(json, GetParam().json);
}

}  // namespace
