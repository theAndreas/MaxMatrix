// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* The fixtures of ControlLinkTest.cpp: a link over a port that is a string each
 * way, and one whose port goes. */
#ifndef MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLLINKFIXTURE_H_
#define MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLLINKFIXTURE_H_

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "ControlCommand.h"
#include "ControlLink.h"
#include "ControlPort.h"
#include "MaxMatrixAttributes.h"

// A port whose other end is the test: what the link writes collects in
// `written`, what the test puts into `incoming` arrives at the next Read(), and
// `gone` ends the connection as a pulled cable would.
class FakePort : public ControlPort {
 public:
  bool open{true};
  bool gone{false};
  std::string written;
  std::string incoming;

  MAXMATRIX_NODISCARD bool IsOpen() const override { return open; }
  bool Write(std::string const& data) override {
    if (!open) {
      return false;
    }
    written += data;
    return true;
  }
  bool Read(std::string& data) override {
    if (!open) {
      return false;
    }
    data += incoming;
    incoming.clear();
    if (gone) {
      open = false;
    }
    return open;
  }
  void Close() override { open = false; }
};

/* A link over a port that is a string each way, and the lines it has read. */
class ControlLinkTest : public ::testing::Test {
 protected:
  FakePort port_;
  ControlLink link_{port_};
  std::vector<std::string> lines_;

  // Calls Task() and appends the lines it read to lines_, as the window logs
  // them one after another; returns whether the port is still open.
  bool Task() {
    ControlLinkLines const read{link_.Task()};

    lines_.insert(lines_.end(), read.lines.begin(), read.lines.end());
    return read.open;
  }
};

/* A board unplugged: the link says so, with the lines that came before, and
 * takes no more commands. */
class GoneLinkTest : public ControlLinkTest {
 protected:
  void SetUp() override {
    link_.Begin(false);
    port_.incoming = "ok\r\n";
    port_.gone = true;
  }
};

// The answer to picture with the first column `first` and the rest dark, as
// SerialControl prints it.
inline std::string Picture(char const* first) {
  return std::string("picture=") + first +
         std::string((2 * kControlNumberOfColumns) - 2, '0') + "\r\n";
}

#endif  // MAXMATRIX_CONTROL_TEST_SUPPORT_FIXTURES_UNIT_CONTROLLINKFIXTURE_H_
