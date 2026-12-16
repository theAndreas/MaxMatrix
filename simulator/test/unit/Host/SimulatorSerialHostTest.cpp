// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Tests of the simulator's serial host, the sketch's Serial on a TCP port, over
 * a real socket on loopback.
 *
 * simulator/tcp checks it with SerialControl behind it; these check what a
 * client may do that the sketch never sees: connect a second time, go away and
 * come back. On a port of its own, so that it needs no lock with the others.
 */
#include "Host/SimulatorSerialHost.h"

#include <gtest/gtest.h>
#include <sys/socket.h>
#include <unistd.h>

#include <string>

#include "simulator/test/support/fixtures/unit/Host/SimulatorSerialHostFixture.h"

namespace {

/*!
 * Test that a line of the control program, with the newline Command waits for,
 * reaches the sketch.
 */
TEST(SimulatorSerialHostTest, CarriesWhatAClientSendsToTheSketch) {
  SimulatorSerialHost host;
  ASSERT_TRUE(host.Begin(kPort));
  int const client{Connect()};
  ASSERT_GE(client, 0);
  ASSERT_EQ(send(client, "text=Hi\n", 8, 0), 8);

  std::string const received{TaskUntilReceived(host)};

  EXPECT_EQ(received, "text=Hi\n");
  close(client);
}

/*!
 * Test that the answer to a line reaches the client; the host knows the client
 * only once Task() has run.
 */
TEST(SimulatorSerialHostTest, CarriesWhatTheSketchPrintsToTheClient) {
  SimulatorSerialHost host;
  ASSERT_TRUE(host.Begin(kPort));
  int const client{Connect()};
  ASSERT_GE(client, 0);
  Take(host);

  host.Send("ok\r\n");

  EXPECT_EQ(Receive(client), "ok\r\n");
  close(client);
}

/*!
 * Test that a second client is told at once that the port is taken, rather than
 * being left waiting for answers that go to the first, as a serial port has one
 * program at its other end.
 */
TEST(SimulatorSerialHostTest, ClosesASecondClient) {
  SimulatorSerialHost host;
  ASSERT_TRUE(host.Begin(kPort));
  int const first{Connect()};
  ASSERT_GE(first, 0);
  Take(host);
  int const second{Connect()};
  ASSERT_GE(second, 0);

  Take(host);

  EXPECT_TRUE(IsClosedByHost(second));
  close(first);
  close(second);
}

/*!
 * Test that the first client, still connected beside a second, gets the answers
 * as before.
 */
TEST(SimulatorSerialHostTest, KeepsTheFirstClientBesideASecond) {
  SimulatorSerialHost host;
  ASSERT_TRUE(host.Begin(kPort));
  int const first{Connect()};
  ASSERT_GE(first, 0);
  Take(host);
  int const second{Connect()};
  ASSERT_GE(second, 0);
  Take(host);

  host.Send("ok\r\n");

  EXPECT_EQ(Receive(first), "ok\r\n");
  close(first);
  close(second);
}

/*!
 * Test that the host lets go of a client that has gone, so that a control
 * program that is closed and opened again finds the port free.
 *
 * - Connect a first client and close it, the host taking a turn after each.
 * - Connect the next client, send a line, and expect it at the sketch.
 */
TEST(SimulatorSerialHostTest, TakesTheNextClientOnceTheFirstHasGone) {
  SimulatorSerialHost host;
  ASSERT_TRUE(host.Begin(kPort));
  int const first{Connect()};
  ASSERT_GE(first, 0);
  Take(host);
  close(first);
  Take(host);

  int const next{Connect()};
  ASSERT_GE(next, 0);
  ASSERT_EQ(send(next, "clear\n", 6, 0), 6);
  EXPECT_EQ(TaskUntilReceived(host), "clear\n");
  close(next);
}

/*!
 * Test that the port is free again once the host is gone, so that a simulator
 * in the same process, or the next test, can open it.
 */
TEST(SimulatorSerialHostTest, LetsGoOfThePortWhenDestroyed) {
  {
    SimulatorSerialHost host;
    ASSERT_TRUE(host.Begin(kPort));
  }
  SimulatorSerialHost host;
  EXPECT_TRUE(host.Begin(kPort));
}

}  // namespace
