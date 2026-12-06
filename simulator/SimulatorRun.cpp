// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief How a run of either simulator starts and ends.
 */

#include "SimulatorRun.h"

#include "Arduino.h"
#include "SimulatorOptions.h"
#include "SimulatorPanel.h"
#include "SimulatorTerminal.h"

bool simulator_run::SetUp(int argc, char** argv, SimulatorOptions& options,
                          SimulatorPanel& panel) {
  if (!options.Parse(argc, argv) || !panel.SetWiring(options.GetWiringName())) {
    return false;
  }
  panel.SetUpsideDown(options.IsUpsideDown());
  mock::Reset(kSimulatorRunDataInPin, kSimulatorRunChipSelectPin,
              kSimulatorRunClockPin, kSimulatorRunNumberOfModules);
  mock::serial_input = options.GetSerialInput();
  return true;
}

int simulator_run::End(SimulatorOptions const& options,
                       SimulatorPanel const& panel) {
  simulator_terminal::PrintResult(panel);
  bool const as_expected{
      simulator_terminal::IsExpected(panel, options.GetExpectFile())};
  bool const passed{as_expected && (mock::errors == 0)};
  return passed ? kSimulatorRunExitOk : kSimulatorRunExitFailed;
}
