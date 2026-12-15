// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* Tests of the link between the control program and SerialControl, against a
 * port that is a string each way. */
#include "ControlLink.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "control/test/support/fixtures/unit/ControlLinkFixture.h"

namespace {

/* Opening the port resets an Uno, and a line sent before SerialControl has
 * started is lost; the link holds back until the sketch says ready. */
TEST_F(ControlLinkTest, IsNotReadyOnABoardBeforeItSaysSo) {
  link_.Begin(true);

  EXPECT_FALSE(link_.IsReady());
}

// The caller is told, and nothing reaches the port.
TEST_F(ControlLinkTest, SendsNothingToABoardBeforeItIsReady) {
  link_.Begin(true);

  bool const sent{link_.Send("text=Hi")};

  EXPECT_FALSE(sent);
  EXPECT_EQ(port_.written, "");
}

// The line as println() of the sketch ends it.
TEST_F(ControlLinkTest, IsReadyOnceTheBoardSaysSo) {
  link_.Begin(true);
  port_.incoming = "ready\r\n";

  ASSERT_TRUE(Task());

  EXPECT_TRUE(link_.IsReady());
}

// The link adds the newline that ends a line for the board.
TEST_F(ControlLinkTest, SendsALineOnceTheBoardIsReady) {
  link_.Begin(true);
  port_.incoming = "ready\r\n";
  ASSERT_TRUE(Task());

  bool const sent{link_.Send("text=Hi")};

  EXPECT_TRUE(sent);
  EXPECT_EQ(port_.written, "text=Hi\n");
}

/* The simulator's sketch said ready long before the program connected; waiting
 * for it would wait for ever. */
TEST_F(ControlLinkTest, IsReadyAtOnceWithTheSimulator) {
  link_.Begin(false);

  EXPECT_TRUE(link_.IsReady());
}

// No ready has come, and none is waited for.
TEST_F(ControlLinkTest, SendsALineAtOnceToTheSimulator) {
  link_.Begin(false);

  bool const sent{link_.Send("clear")};

  EXPECT_TRUE(sent);
  EXPECT_EQ(port_.written, "clear\n");
}

/* A serial port delivers a line in pieces; the link gives whole lines, without
 * the \r\n of println(). */
TEST_F(ControlLinkTest, GivesNoLineBeforeItsEnd) {
  link_.Begin(false);
  port_.incoming = "o";

  Task();

  EXPECT_TRUE(lines_.empty());
}

// Two reads: the end of one line, a whole one, and the start of a third.
TEST_F(ControlLinkTest, CutsWhatArrivesIntoLines) {
  link_.Begin(false);
  port_.incoming = "o";
  Task();
  port_.incoming = "k\r\nerror: out of range\r\nre";

  Task();

  EXPECT_EQ(lines_, (std::vector<std::string>{"ok", "error: out of range"}));
}

/* a sketch that never ends a line would grow the buffer without end; its text
 * is shown in pieces instead */
TEST_F(ControlLinkTest, CutsALineThatNeverEnds) {
  link_.Begin(false);
  port_.incoming = std::string(kControlLinkMaxLineLength + 10, 'x');

  Task();

  ASSERT_EQ(lines_.size(), 1u);
  EXPECT_EQ(lines_[0].size(), kControlLinkMaxLineLength);
}

// The window then shows the port as closed.
TEST_F(GoneLinkTest, SaysThePortIsGone) {
  bool const open{Task()};

  EXPECT_FALSE(open);
}

// The last line arrives with the read that finds the port gone.
TEST_F(GoneLinkTest, GivesTheLinesThatCameBefore) {
  Task();

  EXPECT_EQ(lines_, (std::vector<std::string>{"ok"}));
}

// The link was ready before, as with the simulator.
TEST_F(GoneLinkTest, IsNoLongerReady) {
  Task();

  EXPECT_FALSE(link_.IsReady());
}

// The caller is told, as before the board was ready.
TEST_F(GoneLinkTest, SendsNoMoreCommands) {
  Task();

  bool const sent{link_.Send("clear")};

  EXPECT_FALSE(sent);
}

/* half a line left from the last connection would be glued to the first line of
 * the next */
TEST_F(ControlLinkTest, BeginForgetsHalfALine) {
  link_.Begin(true);
  port_.incoming = "rea";
  Task();
  link_.Begin(true);
  port_.incoming = "dy\r\n";

  Task();

  EXPECT_EQ(lines_, (std::vector<std::string>{"dy"}));
  EXPECT_FALSE(link_.IsReady());
}

// The window has nothing to draw until the first answer.
TEST_F(ControlLinkTest, HasNoPictureBeforeAnAnswer) {
  link_.Begin(false);

  EXPECT_TRUE(link_.GetPicture().empty());
}

// The window asks with each tick of its timer; 10 ms are within the interval.
TEST_F(ControlLinkTest, AsksForThePictureOncePerInterval) {
  link_.Begin(false);

  link_.AskForPicture(1000);
  link_.AskForPicture(1010);

  EXPECT_EQ(port_.written, "picture\n");
}

// A first column that is not dark, with 31 dark ones behind it.
TEST_F(ControlLinkTest, KeepsTheAnswerToPicture) {
  link_.Begin(false);
  link_.AskForPicture(1000);
  port_.incoming = Picture("81");

  Task();

  ASSERT_EQ(link_.GetPicture().size(), 32u);
  EXPECT_EQ(link_.GetPicture()[0], 0x81);
}

// The log would fill with twenty of them a second.
TEST_F(ControlLinkTest, ShowsNoAnswerToPictureAsALine) {
  link_.Begin(false);
  link_.AskForPicture(1000);
  port_.incoming = Picture("81");

  Task();

  EXPECT_TRUE(lines_.empty());
}

/* the interval is 50 ms */
TEST_F(ControlLinkTest, AsksNotAgainBeforeTheInterval) {
  link_.Begin(false);
  link_.AskForPicture(1000);
  port_.incoming = Picture("81");
  Task();

  link_.AskForPicture(1049);

  EXPECT_EQ(port_.written, "picture\n");
}

// The first millisecond at which the next question is due.
TEST_F(ControlLinkTest, AsksAgainAfterTheInterval) {
  link_.Begin(false);
  link_.AskForPicture(1000);
  port_.incoming = Picture("81");
  Task();

  link_.AskForPicture(1050);

  EXPECT_EQ(port_.written, "picture\npicture\n");
}

/* An answer that never comes, a line lost on the wire say, would stop the
 * picture for good; the link waits a second for it. */
TEST_F(ControlLinkTest, WaitsForALostAnswerUntilTheTimeout) {
  link_.Begin(false);
  link_.AskForPicture(0);

  link_.AskForPicture(999);

  EXPECT_EQ(port_.written, "picture\n");
}

// The first millisecond at which the second is over.
TEST_F(ControlLinkTest, AsksAgainWhenAnAnswerIsLost) {
  link_.Begin(false);
  link_.AskForPicture(0);

  link_.AskForPicture(1000);

  EXPECT_EQ(port_.written, "picture\npicture\n");
}

/* A dot clicked while an answer is due: the answer shows the matrix before the
 * click and would turn the dot off again on the screen for a moment, so it is
 * dropped. */
TEST_F(ControlLinkTest, DropsAPictureAskedForBeforeACommand) {
  link_.Begin(false);
  link_.AskForPicture(0);
  link_.Send("setDot=0,0,1");
  port_.incoming = Picture("00") + "ok\r\n";

  Task();

  EXPECT_TRUE(link_.GetPicture().empty());
  EXPECT_EQ(lines_, (std::vector<std::string>{"ok"}));
}

// The second answer, which shows the matrix with the dot lit.
TEST_F(ControlLinkTest, KeepsThePictureAskedForAfterTheCommand) {
  link_.Begin(false);
  link_.AskForPicture(0);
  link_.Send("setDot=0,0,1");
  port_.incoming = Picture("00") + "ok\r\n";
  Task();
  link_.AskForPicture(50);
  port_.incoming = Picture("01");

  Task();

  ASSERT_FALSE(link_.GetPicture().empty());
  EXPECT_EQ(link_.GetPicture()[0], 0x01);
}

/* A board reset by its button says ready again and answers nothing asked for
 * before; the link asks again at the next interval rather than after the
 * timeout. */
TEST_F(ControlLinkTest, ShowsTheReadyOfABoardStartedAgain) {
  link_.Begin(false);
  link_.AskForPicture(0);
  port_.incoming = "ready\r\n";

  Task();

  EXPECT_EQ(lines_, (std::vector<std::string>{"ready"}));
}

// At the next interval, 50 ms on, with the first question unanswered.
TEST_F(ControlLinkTest, AsksAgainWhenTheBoardHasStartedAgain) {
  link_.Begin(false);
  link_.AskForPicture(0);
  port_.incoming = "ready\r\n";
  Task();

  link_.AskForPicture(50);

  EXPECT_EQ(port_.written, "picture\npicture\n");
}

/* a board that waits for ready is not asked, as it would lose the line */
TEST_F(ControlLinkTest, AsksNothingBeforeReady) {
  link_.Begin(true);

  link_.AskForPicture(1000);

  EXPECT_EQ(port_.written, "");
}

}  // namespace
