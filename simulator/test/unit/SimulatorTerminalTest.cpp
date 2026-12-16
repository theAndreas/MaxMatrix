// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The simulator's terminal: the line below the panel, which must not show the
// chips in the wrong order.

#include "SimulatorTerminal.h"

#include <gtest/gtest.h>

#include <string>

#include "SimulatorPanel.h"
#include "simulator/test/support/DistinctIntensities.h"

namespace {

/*!
 * Test that the status line of a panel upright lists the intensities from the
 * left, which is against the order of the chain.
 */
TEST(SimulatorTerminalTest, StatusLineListsTheIntensitiesFromTheLeft) {
  SimulatorPanel const panel;
  ResetChainWithDistinctIntensities();

  std::string const line{simulator_terminal::GetStatusLine(panel)};

  EXPECT_EQ(line, "FC16, 4 modules, intensity 3 2 1 0, 0 frames");
}

/*!
 * Test that the status line of a panel upside down lists the intensities from
 * the left as the viewer sees the panel, as the page does.
 *
 * Bug: the terminal listed the intensities in the order of the chain, whatever
 * the mounting, while the page lists them from the left as the viewer sees the
 * panel; upside down, the terminal had them backwards.
 */
TEST(SimulatorTerminalTest, StatusLineFollowsTheMounting) {
  SimulatorPanel panel;
  ResetChainWithDistinctIntensities();
  panel.SetUpsideDown(true);

  std::string const line{simulator_terminal::GetStatusLine(panel)};

  EXPECT_EQ(line, "FC16, 4 modules, upside down, intensity 0 1 2 3, 0 frames");
}

}  // namespace
