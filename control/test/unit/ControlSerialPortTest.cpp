// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* The control program's serial port, against a pseudo terminal. */

#include "ControlSerialPort.h"

#include <gtest/gtest.h>
#include <unistd.h>

#include <string>

#include "MaxMatrixAttributes.h"
#include "control/test/support/ReadUntilReceived.h"
#include "control/test/support/fixtures/unit/ControlSerialPortFixture.h"

namespace {

// At the rate of SerialControl.
TEST_F(ControlSerialPortTest, IsOpenOnceOpened) {
  ControlSerialPort port;

  ASSERT_TRUE(port.Open(name_, 115200));

  EXPECT_TRUE(port.IsOpen());
}

// Raw: no \n turned into \r\n on its way to the board.
TEST_F(ControlSerialPortTest, WritesALineAsItIs) {
  ControlSerialPort port;
  ASSERT_TRUE(port.Open(name_, 115200));

  ASSERT_TRUE(port.Write("text=Hi\n"));

  EXPECT_EQ(Receive(board_), "text=Hi\n");
}

// The line end of println(), which a terminal would turn into a newline.
TEST_F(ControlSerialPortTest, ReadsWhatTheBoardSaysRaw) {
  ControlSerialPort port;
  ASSERT_TRUE(port.Open(name_, 115200));
  ASSERT_EQ(write(board_, "ok\r\n", 4), 4);

  std::string const received{ReadUntilReceived(port)};

  EXPECT_EQ(received, "ok\r\n");
}

// a read without data returns at once rather than waiting, as the window reads
// from a timer
TEST_F(ControlSerialPortTest, ReadDoesNotWait) {
  ControlSerialPort port;
  std::string received;
  ASSERT_TRUE(port.Open(name_, 115200));

  bool const open{port.Read(received)};

  EXPECT_TRUE(open);
  EXPECT_EQ(received, "");
}

// A board unplugged: the read says the port is gone, and the port closes
// itself, rather than reporting no data for ever, which a read that returned 0
// would have done with VMIN 0.
TEST_F(ControlSerialPortTest, ReadSaysWhenTheBoardIsGone) {
  ControlSerialPort port;
  std::string received;
  ASSERT_TRUE(port.Open(name_, 115200));
  close(board_);
  board_ = -1;

  bool const open{port.Read(received)};

  EXPECT_FALSE(open);
}

// The program can open the port again without closing it first.
TEST_F(ControlSerialPortTest, ClosesItselfWhenTheBoardIsGone) {
  ControlSerialPort port;
  std::string received;
  ASSERT_TRUE(port.Open(name_, 115200));
  close(board_);
  board_ = -1;

  max_matrix::Discard(port.Read(received));  // the port is asked afterwards

  EXPECT_FALSE(port.IsOpen());
}

// the Arduino IDE's serial monitor opened beside the program would take half of
// what the board says
TEST_F(ControlSerialPortTest, KeepsTheBoardToItself) {
  ControlSerialPort port;
  ControlSerialPort second;
  ASSERT_TRUE(port.Open(name_, 115200));

  bool const opened{second.Open(name_, 115200)};

  EXPECT_FALSE(opened);
}

// It fails rather than open the port at another rate.
TEST_F(ControlSerialPortTest, RefusesARateItDoesNotTake) {
  ControlSerialPort port;

  bool const opened{port.Open(name_, 12345)};

  EXPECT_FALSE(opened);
  EXPECT_FALSE(port.IsOpen());
}

// A name typed wrong, or a board that is not plugged in.
TEST_F(ControlSerialPortTest, RefusesAPortThatDoesNotExist) {
  ControlSerialPort port;

  bool const opened{port.Open("/dev/no-such-port", 115200)};

  EXPECT_FALSE(opened);
  EXPECT_FALSE(port.IsOpen());
}

}  // namespace
