// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* The fixture of ControlSerialPortTest.cpp: a pseudo terminal, which stands in
 * for a board's port as the kernel gives it to a program. */
#ifndef MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLSERIALPORTFIXTURE_H_
#define MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLSERIALPORTFIXTURE_H_

#include <gtest/gtest.h>
#include <poll.h>
#include <pty.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>

#include <array>
#include <string>

// What arrives on `descriptor` within half a second.
inline std::string Receive(int descriptor) {
  pollfd ready{descriptor, POLLIN, 0};
  std::array<char, 256> chunk{};

  if (poll(&ready, 1, 500) <= 0) {
    return "";
  }
  ssize_t const length{read(descriptor, chunk.data(), chunk.size())};
  return (length > 0) ? std::string(chunk.data(), static_cast<size_t>(length))
                      : "";
}

// A pseudo terminal: `board_` is the board's end, the one the test writes and
// reads, and `name_` the port the program opens.
class ControlSerialPortTest : public testing::Test {
 protected:
  int board_{-1};
  int port_end_{-1};
  std::string name_;

  void SetUp() override {
    std::array<char, 64> path{};
    ASSERT_EQ(openpty(&board_, &port_end_, path.data(), nullptr, nullptr), 0);
    name_ = path.data();
  }
  void TearDown() override {
    if (port_end_ >= 0) {
      close(port_end_);
    }
    if (board_ >= 0) {
      close(board_);
    }
  }
};

#endif  // MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLSERIALPORTFIXTURE_H_
