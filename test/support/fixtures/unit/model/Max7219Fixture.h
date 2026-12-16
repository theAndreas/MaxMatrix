// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// What the tests of Max7219Test.cpp share: frames sent to a chain, and the LEDs
// it lights.
#ifndef MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MODEL_MAX7219FIXTURE_H_
#define MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MODEL_MAX7219FIXTURE_H_

#include <gtest/gtest.h>
#include <stddef.h>
#include <stdint.h>

#include <initializer_list>
#include <utility>
#include <vector>

#include "Max7219.h"
#include "Utility/Bit.h"

using Pair = std::pair<uint8_t, uint8_t>;

// One frame: every pair shifted in, address first, then the rising edge of chip
// select
inline void SendFrame(Max7219Chain& chain, std::initializer_list<Pair> pairs) {
  for (Pair const& pair : pairs) {
    chain.Shift(pair.first);
    chain.Shift(pair.second);
  }
  chain.Latch();
}

inline Max7219Chain ChainInNormalOperation(uint8_t number_of_chips) {
  Max7219Chain chain;
  chain.Reset(number_of_chips);
  for (uint8_t i{0}; i < number_of_chips; i++) {
    chain.chips[i].shutdown = 1;
    chain.chips[i].scan_limit = 7;
  }
  return chain;
}

// FN-16: a test's helper; a swap lights another LED, which the test it
// serves reports
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
inline Max7219Chain ChainWithOneSegment(uint8_t number_of_chips, uint8_t chip,
                                        uint8_t digit, uint8_t segment) {
  Max7219Chain chain{ChainInNormalOperation(number_of_chips)};
  chain.chips[chip].digit[digit] = max_matrix::Bit<uint8_t>::ToMask(segment);
  return chain;
}

// An LED as the viewer sees it, column X and row Y
using Led = std::pair<uint16_t, uint16_t>;

inline std::vector<Led> LitLeds(Max7219Chain const& chain,
                                Max7219Wiring const& wiring,
                                bool upside_down = false) {
  std::vector<Led> leds;
  uint16_t const width{
      static_cast<uint16_t>(chain.chips.size() * Max7219::kNumberOfDigits)};
  for (uint16_t x{0}; x < width; x++) {
    for (uint8_t y{0}; y < Max7219::kNumberOfDigits; y++) {
      if (chain.IsLit(wiring, x, y, upside_down)) {
        leds.emplace_back(x, y);
      }
    }
  }
  return leds;
}

// How many LEDs each of the 64 segments of a chip lights, one after another, in
// `wiring`
inline std::vector<size_t> LedsPerSegment(Max7219Wiring const& wiring) {
  std::vector<size_t> counts;
  for (uint8_t digit{0}; digit < Max7219::kNumberOfDigits; digit++) {
    for (uint8_t segment{0}; segment < 8; segment++) {
      counts.push_back(
          LitLeds(ChainWithOneSegment(1, 0, digit, segment), wiring).size());
    }
  }
  return counts;
}

// The LEDs the 64 segments of a chip light, one after another, in `wiring`,
// each that lights exactly one
inline std::vector<Led> LedOfEverySegment(Max7219Wiring const& wiring) {
  std::vector<Led> seen;
  for (uint8_t digit{0}; digit < Max7219::kNumberOfDigits; digit++) {
    for (uint8_t segment{0}; segment < 8; segment++) {
      std::vector<Led> const leds{
          LitLeds(ChainWithOneSegment(1, 0, digit, segment), wiring)};
      seen.insert(seen.end(), leds.begin(), leds.end());
    }
  }
  return seen;
}

// Every digit and segment drives one LED of its own, in every wiring
class WiringTest : public ::testing::TestWithParam<Max7219Wiring> {};

using max_matrix::Bit;

// Digit 0, segment bit 0, where MD_MAX72XX's setPoint() puts it, with its
// column 0 on the right.
struct NamedWiring {
  char const* name;
  Max7219Wiring const* wiring;
  uint16_t x;
  uint16_t y;
};

constexpr std::array<NamedWiring, 4> kNamedWirings{{
    {"FC16", &kMax7219WiringFc16, 7, 0},
    {"GENERIC", &kMax7219WiringGeneric, 7, 7},
    {"PAROLA", &kMax7219WiringParola, 0, 0},
    {"ICSTATION", &kMax7219WiringIcstation, 0, 7},
}};

class NamedWiringTest : public ::testing::TestWithParam<NamedWiring> {};

#endif  // MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MODEL_MAX7219FIXTURE_H_
