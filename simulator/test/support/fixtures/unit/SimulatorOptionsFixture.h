// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// What the tests of SimulatorOptionsTest.cpp share: a command line, and values
// of its options.
#ifndef MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_SIMULATOROPTIONSFIXTURE_H_
#define MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_SIMULATOROPTIONSFIXTURE_H_

#include <stdint.h>

#include <array>
#include <string>
#include <vector>

#include "SimulatorOptions.h"

// Parses `arguments` as main() hands them on, behind the name of the program
inline bool Parse(SimulatorOptions& options,
                  std::vector<std::string> arguments) {
  std::vector<char*> argv;

  arguments.insert(arguments.begin(), "Simulator");
  argv.reserve(arguments.size());
  for (std::string& argument : arguments) {
    argv.push_back(argument.data());
  }
  return options.Parse(static_cast<int>(argv.size()), argv.data());
}

// A value of an option on the command line, and what it is taken as
struct TakenValue {
  char const* name;
  char const* text;
  uint32_t value;
};

// A value of an option on the command line that is refused
struct RefusedValue {
  char const* name;
  char const* text;
};

constexpr std::array<TakenValue, 3> kTakenPorts{{
    {"Least", "1", 1},
    {"Greatest", "65535", 65535},
    {"LeadingZeros", "0080", 80},
}};

class TakenPortTest : public ::testing::TestWithParam<TakenValue> {};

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

#endif  // MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_SIMULATOROPTIONSFIXTURE_H_
