// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* A chain whose order shows, for the tests of the panel and of the terminal. */
#ifndef MAXMATRIX_SIMULATOR_TEST_SUPPORT_DISTINCTINTENSITIES_H_
#define MAXMATRIX_SIMULATOR_TEST_SUPPORT_DISTINCTINTENSITIES_H_

#include <stddef.h>
#include <stdint.h>

#include "Arduino.h"

/* the chain the examples have */
constexpr uint8_t kNumberOfModules{4};

/* a chain whose chips each have their own intensity, Chips[i] the intensity i,
 * so that an order shows */
inline void ResetChainWithDistinctIntensities() {
  mock::Reset(11, 10, 13, kNumberOfModules);
  for (size_t chip{0}; chip < mock::chain.chips.size(); chip++) {
    mock::chain.chips[chip].intensity = static_cast<uint8_t>(chip);
  }
}

#endif  // MAXMATRIX_SIMULATOR_TEST_SUPPORT_DISTINCTINTENSITIES_H_
