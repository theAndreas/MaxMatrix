// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The control program's TCP port, against the simulator's serial host on
// loopback.

#include "ControlTcpPort.h"

#include <gtest/gtest.h>

#include <string>

#include "Host/SimulatorSerialHost.h"
#include "MaxMatrixAttributes.h"
#include "control/test/support/ReadUntilReceived.h"
#include "control/test/support/fixtures/unit/ControlTcpPortFixture.h"

namespace {

/*!
 * Test that a line the port writes reaches the simulator's serial host, each
 * opened from its own end.
 */
TEST(ControlTcpPortTest, WritesALineToTheSimulator) {
  SimulatorSerialHost host;
  ControlTcpPort port;
  ASSERT_TRUE(host.Begin(kPort));
  ASSERT_TRUE(port.Open(kPort));

  ASSERT_TRUE(port.Write("clear\n"));

  EXPECT_EQ(TaskUntilReceived(host), "clear\n");
}

/*!
 * Test that what the simulator sends arrives as it is, the line end of
 * println() too.
 */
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

/*!
 * Test that the port says it is gone once the simulator stops, as it also does
 * when a simulator that serves a control program already closes a second one.
 *
 * - Open the port to a host that is destroyed at the end of its scope.
 * - Read once, and expect the port closed.
 */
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

/*!
 * Test that Open() fails at once with no simulator on the port, so that the
 * window can say how to start one.
 */
TEST(ControlTcpPortTest, OpenFailsWithoutASimulator) {
  ControlTcpPort port;

  bool const opened{port.Open(kPort)};

  EXPECT_FALSE(opened);
  EXPECT_FALSE(port.IsOpen());
}

}  // namespace
