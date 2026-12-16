// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * The simulator's command line.
 *
 * simulator/Basics and simulator/web run a whole sketch; what they cannot see
 * is a value on the command line that is quietly wrong.
 */

#include "SimulatorOptions.h"

#include <gtest/gtest.h>

#include <array>

#include "simulator/test/support/fixtures/unit/SimulatorOptionsFixture.h"
#include "test/support/CaseName.h"

namespace {

INSTANTIATE_TEST_SUITE_P(Ports, TakenPortTest, ::testing::ValuesIn(kTakenPorts),
                         CaseName<TakenValue>);

/*!
 * Test that a port at the edges, and one with zeros that make no octal number
 * of it, is taken as written.
 */
TEST_P(TakenPortTest, IsTaken) {
  SimulatorOptions options;

  ASSERT_TRUE(Parse(options, {"--port", GetParam().text}));

  EXPECT_EQ(options.GetPort(), GetParam().value);
}

INSTANTIATE_TEST_SUITE_P(Ports, RefusedPortTest,
                         ::testing::ValuesIn(kRefusedPorts),
                         CaseName<RefusedValue>);

/*!
 * Test that a port out of range or not a number is refused, so that the
 * simulator says so rather than listening somewhere else.
 */
TEST_P(RefusedPortTest, IsRefused) {
  SimulatorOptions options;

  bool const taken{Parse(options, {"--port", GetParam().text})};

  EXPECT_FALSE(taken);
}

INSTANTIATE_TEST_SUITE_P(Durations, TakenDurationTest,
                         ::testing::ValuesIn(kTakenDurations),
                         CaseName<TakenValue>);

/*!
 * Test that a duration at the edges, and each way to write a fraction, is taken
 * in milliseconds.
 */
TEST_P(TakenDurationTest, IsTakenInMilliseconds) {
  SimulatorOptions options;

  ASSERT_TRUE(Parse(options, {"--for", GetParam().text}));

  EXPECT_EQ(options.GetRunFor(), GetParam().value);
}

INSTANTIATE_TEST_SUITE_P(Durations, RefusedDurationTest,
                         ::testing::ValuesIn(kRefusedDurations),
                         CaseName<RefusedValue>);

/*!
 * Test that a duration out of range or not a number of seconds is refused, so
 * that the simulator says so rather than running for another time.
 */
TEST_P(RefusedDurationTest, IsRefused) {
  SimulatorOptions options;

  bool const taken{Parse(options, {"--for", GetParam().text})};

  EXPECT_FALSE(taken);
}

}  // namespace
