// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* The simulator's panel, against the MAX7219 model rather than a sketch. */

#include "SimulatorPanel.h"

#include <gtest/gtest.h>
#include <stdint.h>

#include "simulator/test/support/DistinctIntensities.h"

namespace {

/* ChipAt() places the chips as the viewer sees them: upright the leftmost
 * module is the chip at the far end */
TEST(SimulatorPanelTest, IntensityIsCountedFromTheLeft) {
  SimulatorPanel const panel;
  ResetChainWithDistinctIntensities();

  uint8_t const intensity{panel.GetIntensity(0)};

  EXPECT_EQ(intensity, kNumberOfModules - 1u);
}

// Turned, the leftmost module is the first chip of the chain.
TEST(SimulatorPanelTest, IntensityUpsideDownIsCountedFromTheLeft) {
  SimulatorPanel panel;
  ResetChainWithDistinctIntensities();
  panel.SetUpsideDown(true);

  uint8_t const intensity{panel.GetIntensity(0)};

  EXPECT_EQ(intensity, 0u);
}

}  // namespace
