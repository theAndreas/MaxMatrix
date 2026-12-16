// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The simulator's page: the JSON it is sent.

#include "Web/SimulatorWeb.h"

#include <gtest/gtest.h>
#include <stddef.h>

#include <array>
#include <string>

#include "simulator/test/support/fixtures/unit/Web/SimulatorWebFixture.h"
#include "test/support/CaseName.h"

namespace {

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
