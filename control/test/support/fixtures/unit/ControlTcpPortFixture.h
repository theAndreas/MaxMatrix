// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* What the tests of ControlTcpPortTest.cpp share: the port, and the simulator's
 * serial host at its other end. */
#ifndef MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLTCPPORTFIXTURE_H_
#define MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLTCPPORTFIXTURE_H_

#include <stdint.h>
#include <unistd.h>

#include <string>

#include "Host/SimulatorSerialHost.h"

constexpr uint16_t kPort{18086};

// Calls Task() of `host` until something arrives or half a second has passed,
// as the simulator's tick would.
inline std::string TaskUntilReceived(SimulatorSerialHost& host) {
  std::string received;

  int16_t i{0};
  while ((i < 50) && received.empty()) {
    received += host.Task();
    usleep(10000);
    i++;
  }
  return received;
}

#endif  // MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLTCPPORTFIXTURE_H_
