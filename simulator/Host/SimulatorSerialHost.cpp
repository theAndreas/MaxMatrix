// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief The sketch's `Serial` as a TCP port on loopback, for the control
 *        program.
 */

#include "SimulatorSerialHost.h"

#include <stddef.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>

#include <array>
#include <string>

#include "SimulatorSocket.h"

namespace {

/* SimulatorSerialHost Parameter */
constexpr size_t kChunkLength{256u};

}  // namespace

SimulatorSerialHost::SimulatorSerialHost()
    : listener_{kSimulatorSocketNone}, client_{kSimulatorSocketNone} {}

SimulatorSerialHost::~SimulatorSerialHost() {
  if (client_ != kSimulatorSocketNone) {
    simulator_socket::Close(client_);
  }
  if (listener_ != kSimulatorSocketNone) {
    simulator_socket::Close(listener_);
  }
}

bool SimulatorSerialHost::Begin(uint16_t port) {
  listener_ = simulator_socket::OpenListener(port);
  return listener_ != kSimulatorSocketNone;
}

std::string SimulatorSerialHost::Task() {
  std::string received;

  if (listener_ == kSimulatorSocketNone) {
    return received;
  }
  std::array<char, kChunkLength> chunk{};

  // The client first, so that one which has gone frees the port for the next in
  // the same call.
  while (client_ != kSimulatorSocketNone) {
    ssize_t const length{recv(client_, chunk.data(), chunk.size(), 0)};
    if (length > 0) {
      received.append(chunk.data(), static_cast<size_t>(length));
    } else {
      if (simulator_socket::IsGone(length)) {
        DropClient();
      }
      break;
    }
  }
  AcceptClient();
  return received;
}

void SimulatorSerialHost::Send(std::string const& text) {
  bool const to_send{(client_ != kSimulatorSocketNone) && !text.empty()};

  if (to_send && !simulator_socket::SendAll(client_, text)) {
    DropClient();
  }
}

/*
 * Accepts every connection that waits: keeps the first while there is no
 * client, and closes every other one at once, so that it learns that the port
 * is taken rather than waiting for an answer that never comes.
 */
void SimulatorSerialHost::AcceptClient() {
  for (;;) {
    int const accepted{accept(listener_, nullptr, nullptr)};
    if (accepted < 0) {
      break;
    }
    if ((client_ == kSimulatorSocketNone) &&
        simulator_socket::SetNonBlocking(accepted)) {
      client_ = accepted;
    } else {
      simulator_socket::Close(accepted);
    }
  }
}

// Closes the client's connection, so that the next one may connect.
void SimulatorSerialHost::DropClient() {
  simulator_socket::Close(client_);
  client_ = kSimulatorSocketNone;
}
