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

constexpr std::array<TakenValue, 3> kTakenPorts{{
    {"Least", "1", 1},
    {"Greatest", "65535", 65535},
    {"LeadingZeros", "0080", 80},
}};

class TakenPortTest : public ::testing::TestWithParam<TakenValue> {};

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

// Bug: atoi() and a cast to unsigned short turned --port 70000 into port 4464,
// so the simulator listened somewhere else than asked, without a word.
constexpr std::array<RefusedValue, 9> kRefusedPorts{{
    {"Zero", "0"},
    {"OneBeyondTheGreatest", "65536"},
    {"FarBeyondTheGreatest", "70000"},
    // 2^64 + 80, port 80 if the digits wrapped round a uint64_t
    {"BeyondAUint64", "18446744073709551696"},
    {"Negative", "-1"},
    {"Sign", "+80"},
    {"Empty", ""},
    {"Word", "web"},
    {"NumberAndALetter", "80x"},
}};

class RefusedPortTest : public ::testing::TestWithParam<RefusedValue> {};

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

/*
 * --for takes the seconds as far as a millisecond, a fraction past it dropped,
 * up to the most milliseconds a uint32_t holds; as atof() read them, which went
 * for the double the coding style forbids (H-7)
 */
constexpr std::array<TakenValue, 6> kTakenDurations{{
    {"Fraction", "1.5", 1500},
    {"OneMillisecond", "0.001", 1},
    {"FractionAlone", ".5", 500},
    {"PointWithoutAFraction", "2.", 2000},
    {"PastAMillisecond", "1.2349", 1234},
    {"Greatest", "4294967.295", 4294967295u},
}};

class TakenDurationTest : public ::testing::TestWithParam<TakenValue> {};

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

// Bug: atof() took --for 2x as two seconds, and turned -1 and 1e10 into a value
// a cast to uint32_t is undefined for.
constexpr std::array<RefusedValue, 9> kRefusedDurations{{
    {"OneBeyondTheGreatest", "4294967.296"},
    {"LessThanAMillisecond", "0.0009"},
    {"PointAlone", "."},
    {"TwoPoints", "1.2.3"},
    {"NumberAndALetter", "2x"},
    {"Negative", "-1"},
    {"Exponent", "1e10"},
    {"NotANumber", "nan"},
    {"Zero", "0"},
}};

class RefusedDurationTest : public ::testing::TestWithParam<RefusedValue> {};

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
