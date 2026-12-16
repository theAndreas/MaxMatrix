// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The control program's serial port, against a pseudo terminal.

#include "ControlSerialPort.h"

#include <gtest/gtest.h>
#include <unistd.h>

#include <string>

#include "MaxMatrixAttributes.h"
#include "control/test/support/ReadUntilReceived.h"
#include "control/test/support/fixtures/unit/ControlSerialPortFixture.h"

namespace {

/*!
 * Test that the port is open once opened at the rate of SerialControl.
 */
TEST_F(ControlSerialPortTest, IsOpenOnceOpened) {
  ControlSerialPort port;

  ASSERT_TRUE(port.Open(name_, 115200));

  EXPECT_TRUE(port.IsOpen());
}

/*!
 * Test that a line reaches the board raw, no \n turned into \r\n on its way.
 */
TEST_F(ControlSerialPortTest, WritesALineAsItIs) {
  ControlSerialPort port;
  ASSERT_TRUE(port.Open(name_, 115200));

  ASSERT_TRUE(port.Write("text=Hi\n"));

  EXPECT_EQ(Receive(board_), "text=Hi\n");
}

/*!
 * Test that what the board says is read raw, the line end of println() too,
 * whose \r a terminal would turn into a newline.
 */
TEST_F(ControlSerialPortTest, ReadsWhatTheBoardSaysRaw) {
  ControlSerialPort port;
  ASSERT_TRUE(port.Open(name_, 115200));
  ASSERT_EQ(write(board_, "ok\r\n", 4), 4);

  std::string const received{ReadUntilReceived(port)};

  EXPECT_EQ(received, "ok\r\n");
}

/*!
 * Test that a read without data returns at once with nothing rather than
 * waiting, as the window reads from a timer.
 */
TEST_F(ControlSerialPortTest, ReadDoesNotWait) {
  ControlSerialPort port;
  std::string received;
  ASSERT_TRUE(port.Open(name_, 115200));

  bool const open{port.Read(received)};

  EXPECT_TRUE(open);
  EXPECT_EQ(received, "");
}

/*!
 * Test that a read says the port is gone once the board is unplugged, rather
 * than reporting no data for ever, which a read that returned 0 would have done
 * with VMIN 0.
 */
TEST_F(ControlSerialPortTest, ReadSaysWhenTheBoardIsGone) {
  ControlSerialPort port;
  std::string received;
  ASSERT_TRUE(port.Open(name_, 115200));
  close(board_);
  board_ = -1;

  bool const open{port.Read(received)};

  EXPECT_FALSE(open);
}

/*!
 * Test that the port closes itself once the board is gone, so that the program
 * can open it again without closing it first.
 */
TEST_F(ControlSerialPortTest, ClosesItselfWhenTheBoardIsGone) {
  ControlSerialPort port;
  std::string received;
  ASSERT_TRUE(port.Open(name_, 115200));
  close(board_);
  board_ = -1;

  max_matrix::Discard(port.Read(received));  // the port is asked afterwards

  EXPECT_FALSE(port.IsOpen());
}

/*!
 * Test that a second port cannot open the board's port: the Arduino IDE's
 * serial monitor opened beside the program would take half of what the board
 * says.
 */
TEST_F(ControlSerialPortTest, KeepsTheBoardToItself) {
  ControlSerialPort port;
  ControlSerialPort second;
  ASSERT_TRUE(port.Open(name_, 115200));

  bool const opened{second.Open(name_, 115200)};

  EXPECT_FALSE(opened);
}

/*!
 * Test that Open() fails at a rate the port does not take rather than open the
 * port at another rate.
 */
TEST_F(ControlSerialPortTest, RefusesARateItDoesNotTake) {
  ControlSerialPort port;

  bool const opened{port.Open(name_, 12345)};

  EXPECT_FALSE(opened);
  EXPECT_FALSE(port.IsOpen());
}

/*!
 * Test that Open() fails for a port that does not exist, a name typed wrong or
 * a board that is not plugged in.
 */
TEST_F(ControlSerialPortTest, RefusesAPortThatDoesNotExist) {
  ControlSerialPort port;

  bool const opened{port.Open("/dev/no-such-port", 115200)};

  EXPECT_FALSE(opened);
  EXPECT_FALSE(port.IsOpen());
}

}  // namespace
