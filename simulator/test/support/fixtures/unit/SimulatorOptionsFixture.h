// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* What the tests of SimulatorOptionsTest.cpp share: a command line, and values
 * of its options. */
#ifndef MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_SIMULATOROPTIONSFIXTURE_H_
#define MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_SIMULATOROPTIONSFIXTURE_H_

#include <stdint.h>

#include <string>
#include <vector>

#include "SimulatorOptions.h"

/* parses `arguments` as main() hands them on, behind the name of the program */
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

/* a value of an option on the command line, and what it is taken as */
struct TakenValue {
  char const* name;
  char const* text;
  uint32_t value;
};

/* a value of an option on the command line that is refused */
struct RefusedValue {
  char const* name;
  char const* text;
};

#endif  // MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_SIMULATOROPTIONSFIXTURE_H_
