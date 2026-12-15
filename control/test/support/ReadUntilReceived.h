// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* Waiting for what arrives at a port, for the tests of both ports. */
#ifndef MAXMATRIX_CONTROL_TEST_SUPPORT_READUNTILRECEIVED_H_
#define MAXMATRIX_CONTROL_TEST_SUPPORT_READUNTILRECEIVED_H_

#include <stdint.h>
#include <unistd.h>

#include <string>

#include "ControlPort.h"

// Reads `port` until something arrives or half a second has passed, as the
// window's timer would.
inline std::string ReadUntilReceived(ControlPort& port) {
  std::string received;

  int16_t i{0};
  while ((i < 50) && received.empty() && port.Read(received)) {
    usleep(10000);
    i++;
  }
  return received;
}

#endif  // MAXMATRIX_CONTROL_TEST_SUPPORT_READUNTILRECEIVED_H_
