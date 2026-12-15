// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* The control program's TCP port, against the simulator's serial host on
 * loopback. */

#include "ControlTcpPort.h"

#include <gtest/gtest.h>

#include <string>

#include "Host/SimulatorSerialHost.h"
#include "MaxMatrixAttributes.h"
#include "control/test/support/ReadUntilReceived.h"
#include "control/test/support/fixtures/unit/ControlTcpPortFixture.h"

namespace {

// The control program and the simulator's serial host, each from its own end.
TEST(ControlTcpPortTest, WritesALineToTheSimulator) {
  SimulatorSerialHost host;
  ControlTcpPort port;
  ASSERT_TRUE(host.Begin(kPort));
  ASSERT_TRUE(port.Open(kPort));

  ASSERT_TRUE(port.Write("clear\n"));

  EXPECT_EQ(TaskUntilReceived(host), "clear\n");
}

// The line end of println() arrives as it is.
TEST(ControlTcpPortTest, ReadsWhatTheSimulatorSays) {
  SimulatorSerialHost host;
  ControlTcpPort port;
  ASSERT_TRUE(host.Begin(kPort));
  ASSERT_TRUE(port.Open(kPort));
  // the host takes the connection; nothing has been sent that it could return
  max_matrix::Discard(host.Task());
  host.Send("ok\r\n");

  std::string const received{ReadUntilReceived(port)};

  EXPECT_EQ(received, "ok\r\n");
}

// A simulator that stops, or one that has a control program already and closes
// the second: the port says it is gone.
TEST(ControlTcpPortTest, ClosesItselfWhenTheSimulatorIsGone) {
  ControlTcpPort port;
  {
    SimulatorSerialHost host;
    ASSERT_TRUE(host.Begin(kPort));
    ASSERT_TRUE(port.Open(kPort));
    // the host takes the connection; nothing has been sent that it could return
    max_matrix::Discard(host.Task());
  }

  max_matrix::Discard(ReadUntilReceived(port));  // the port is asked afterwards

  EXPECT_FALSE(port.IsOpen());
}

// No simulator on the port: Open() fails at once, so that the window can say
// how to start one.
TEST(ControlTcpPortTest, OpenFailsWithoutASimulator) {
  ControlTcpPort port;

  bool const opened{port.Open(kPort)};

  EXPECT_FALSE(opened);
  EXPECT_FALSE(port.IsOpen());
}

}  // namespace
