// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* What the tests of SimulatorSerialHostTest.cpp share: a client on loopback,
 * and the tick that serves it. */
#ifndef MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_HOST_SIMULATORSERIALHOSTFIXTURE_H_
#define MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_HOST_SIMULATORSERIALHOSTFIXTURE_H_

#include <netinet/in.h>
#include <poll.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <array>
#include <string>

#include "Host/SimulatorSerialHost.h"
#include "MaxMatrixAttributes.h"

constexpr uint16_t kPort{18087};

// A client connected to the host on loopback, or -1 if the connection failed.
inline int Connect() {
  int const client{socket(AF_INET, SOCK_STREAM, 0)};
  if (client < 0) {
    return -1;
  }
  sockaddr_in address{};

  address.sin_family = AF_INET;
  address.sin_port = htons(kPort);
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (connect(client, reinterpret_cast<sockaddr*>(&address), sizeof(address)) !=
      0) {
    close(client);
    return -1;
  }
  return client;
}

// What arrives at `client` within half a second; "" if the host closed the
// connection or sent nothing.
inline std::string Receive(int client) {
  pollfd ready{client, POLLIN, 0};
  std::array<char, 256> chunk{};

  if (poll(&ready, 1, 500) <= 0) {
    return "";
  }
  ssize_t const length{recv(client, chunk.data(), chunk.size(), 0)};
  return (length > 0) ? std::string(chunk.data(), static_cast<size_t>(length))
                      : "";
}

// Whether the host has closed the connection of `client` within half a second:
// a read then returns 0.
inline bool IsClosedByHost(int client) {
  pollfd ready{client, POLLIN, 0};
  char c{0};

  return (poll(&ready, 1, 500) > 0) && (recv(client, &c, 1, 0) == 0);
}

// Calls Task() until something arrives or a second has passed, as the tick
// would.
inline std::string TaskUntilReceived(SimulatorSerialHost& host) {
  std::string received;

  int16_t i{0};
  while ((i < 100) && received.empty()) {
    received += host.Task();
    usleep(10000);
    i++;
  }
  return received;
}

// Calls Task() once, as the tick would, for the host to take or let go of a
// connection; nothing has been sent yet that it could return.
inline void Take(SimulatorSerialHost& host) {
  max_matrix::Discard(host.Task());
}

#endif  // MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_HOST_SIMULATORSERIALHOSTFIXTURE_H_
