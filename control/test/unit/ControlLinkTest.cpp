// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// Tests of the link between the control program and SerialControl, against a
// port that is a string each way.
#include "ControlLink.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "control/test/support/fixtures/unit/ControlLinkFixture.h"

namespace {

/*!
 * Test that the link is not ready on a board before it says ready, as opening
 * the port resets an Uno, and a line sent before SerialControl has started is
 * lost.
 */
TEST_F(ControlLinkTest, IsNotReadyOnABoardBeforeItSaysSo) {
  link_.Begin(true);

  EXPECT_FALSE(link_.IsReady());
}

/*!
 * Test that a line sent to a board before it is ready fails, so that the caller
 * is told, and nothing reaches the port.
 */
TEST_F(ControlLinkTest, SendsNothingToABoardBeforeItIsReady) {
  link_.Begin(true);

  bool const sent{link_.Send("text=Hi")};

  EXPECT_FALSE(sent);
  EXPECT_EQ(port_.written, "");
}

/*!
 * Test that the link is ready once the board says ready, the line ended as
 * println() of the sketch ends it.
 */
TEST_F(ControlLinkTest, IsReadyOnceTheBoardSaysSo) {
  link_.Begin(true);
  port_.incoming = "ready\r\n";

  ASSERT_TRUE(Task());

  EXPECT_TRUE(link_.IsReady());
}

/*!
 * Test that a line is sent once the board is ready, with the newline that ends
 * a line for the board added by the link.
 */
TEST_F(ControlLinkTest, SendsALineOnceTheBoardIsReady) {
  link_.Begin(true);
  port_.incoming = "ready\r\n";
  ASSERT_TRUE(Task());

  bool const sent{link_.Send("text=Hi")};

  EXPECT_TRUE(sent);
  EXPECT_EQ(port_.written, "text=Hi\n");
}

/*!
 * Test that the link is ready at once with the simulator, whose sketch said
 * ready long before the program connected; waiting for it would wait for ever.
 */
TEST_F(ControlLinkTest, IsReadyAtOnceWithTheSimulator) {
  link_.Begin(false);

  EXPECT_TRUE(link_.IsReady());
}

/*!
 * Test that a line goes to the simulator at once, though no ready has come, as
 * none is waited for.
 */
TEST_F(ControlLinkTest, SendsALineAtOnceToTheSimulator) {
  link_.Begin(false);

  bool const sent{link_.Send("clear")};

  EXPECT_TRUE(sent);
  EXPECT_EQ(port_.written, "clear\n");
}

/*!
 * Test that the start of a line gives no line yet: a serial port delivers a
 * line in pieces, and the link gives whole lines, without the \r\n of
 * println().
 */
TEST_F(ControlLinkTest, GivesNoLineBeforeItsEnd) {
  link_.Begin(false);
  port_.incoming = "o";

  Task();

  EXPECT_TRUE(lines_.empty());
}

/*!
 * Test that what arrives over two reads is cut into whole lines.
 *
 * - Read "o", the start of the first line.
 * - Read the end of it, a whole line and the start of a third.
 * - Expect the two whole lines, without the start of the third.
 */
TEST_F(ControlLinkTest, CutsWhatArrivesIntoLines) {
  link_.Begin(false);
  port_.incoming = "o";
  Task();
  port_.incoming = "k\r\nerror: out of range\r\nre";

  Task();

  EXPECT_EQ(lines_, (std::vector<std::string>{"ok", "error: out of range"}));
}

/*!
 * Test that a line longer than the link keeps is cut: a sketch that never ends
 * a line would grow the buffer without end, so its text is shown in pieces
 * instead.
 */
TEST_F(ControlLinkTest, CutsALineThatNeverEnds) {
  link_.Begin(false);
  port_.incoming = std::string(kControlLinkMaxLineLength + 10, 'x');

  Task();

  ASSERT_EQ(lines_.size(), 1u);
  EXPECT_EQ(lines_[0].size(), kControlLinkMaxLineLength);
}

/*!
 * Test that the read that finds the port gone says so, so that the window shows
 * the port as closed.
 */
TEST_F(GoneLinkTest, SaysThePortIsGone) {
  bool const open{Task()};

  EXPECT_FALSE(open);
}

/*!
 * Test that the line that came before the port went is still given, as it
 * arrives with the read that finds the port gone.
 */
TEST_F(GoneLinkTest, GivesTheLinesThatCameBefore) {
  Task();

  EXPECT_EQ(lines_, (std::vector<std::string>{"ok"}));
}

/*!
 * Test that the link is no longer ready once the port is gone, though it was
 * ready before, as with the simulator.
 */
TEST_F(GoneLinkTest, IsNoLongerReady) {
  Task();

  EXPECT_FALSE(link_.IsReady());
}

/*!
 * Test that a line sent once the port is gone fails, so that the caller is
 * told, as before the board was ready.
 */
TEST_F(GoneLinkTest, SendsNoMoreCommands) {
  Task();

  bool const sent{link_.Send("clear")};

  EXPECT_FALSE(sent);
}

/*!
 * Test that Begin() forgets half a line left from the last connection, which
 * would be glued to the first line of the next.
 *
 * - Read "rea" of a first connection, then begin again.
 * - Read "dy" and a line end.
 * - Expect the line "dy", and the link not ready.
 */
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

/*!
 * Test that the link has no picture before the first answer, so that the window
 * has nothing to draw.
 */
TEST_F(ControlLinkTest, HasNoPictureBeforeAnAnswer) {
  link_.Begin(false);

  EXPECT_TRUE(link_.GetPicture().empty());
}

/*!
 * Test that a second question 10 ms after the first sends nothing, as the first
 * answer is still due; the window asks with each tick of its timer.
 */
TEST_F(ControlLinkTest, AsksForThePictureOncePerInterval) {
  link_.Begin(false);

  link_.AskForPicture(1000);
  link_.AskForPicture(1010);

  EXPECT_EQ(port_.written, "picture\n");
}

/*!
 * Test that the link keeps the answer to picture, a first column that is not
 * dark with 31 dark ones behind it.
 */
TEST_F(ControlLinkTest, KeepsTheAnswerToPicture) {
  link_.Begin(false);
  link_.AskForPicture(1000);
  port_.incoming = Picture("81");

  Task();

  ASSERT_EQ(link_.GetPicture().size(), 32u);
  EXPECT_EQ(link_.GetPicture()[0], 0x81);
}

/*!
 * Test that an answer to picture is given as no line, as the log would fill
 * with twenty of them a second.
 */
TEST_F(ControlLinkTest, ShowsNoAnswerToPictureAsALine) {
  link_.Begin(false);
  link_.AskForPicture(1000);
  port_.incoming = Picture("81");

  Task();

  EXPECT_TRUE(lines_.empty());
}

/*!
 * Test that the link does not ask again 49 ms after a question that was
 * answered, as the interval is 50 ms.
 */
TEST_F(ControlLinkTest, AsksNotAgainBeforeTheInterval) {
  link_.Begin(false);
  link_.AskForPicture(1000);
  port_.incoming = Picture("81");
  Task();

  link_.AskForPicture(1049);

  EXPECT_EQ(port_.written, "picture\n");
}

/*!
 * Test that the link asks again 50 ms after a question that was answered, the
 * first millisecond at which the next question is due.
 */
TEST_F(ControlLinkTest, AsksAgainAfterTheInterval) {
  link_.Begin(false);
  link_.AskForPicture(1000);
  port_.incoming = Picture("81");
  Task();

  link_.AskForPicture(1050);

  EXPECT_EQ(port_.written, "picture\npicture\n");
}

/*!
 * Test that the link does not ask again 999 ms after a question that was not
 * answered: an answer that never comes, a line lost on the wire say, would stop
 * the picture for good, so the link waits a second for it.
 */
TEST_F(ControlLinkTest, WaitsForALostAnswerUntilTheTimeout) {
  link_.Begin(false);
  link_.AskForPicture(0);

  link_.AskForPicture(999);

  EXPECT_EQ(port_.written, "picture\n");
}

/*!
 * Test that the link asks again a second after a question that was not
 * answered, the first millisecond at which the second is over.
 */
TEST_F(ControlLinkTest, AsksAgainWhenAnAnswerIsLost) {
  link_.Begin(false);
  link_.AskForPicture(0);

  link_.AskForPicture(1000);

  EXPECT_EQ(port_.written, "picture\npicture\n");
}

/*!
 * Test that a picture asked for before a command is dropped, and the answer to
 * the command still given: for a dot clicked while an answer is due, the answer
 * shows the matrix before the click and would turn the dot off again on the
 * screen for a moment.
 */
TEST_F(ControlLinkTest, DropsAPictureAskedForBeforeACommand) {
  link_.Begin(false);
  link_.AskForPicture(0);
  link_.Send("setDot=0,0,1");
  port_.incoming = Picture("00") + "ok\r\n";

  Task();

  EXPECT_TRUE(link_.GetPicture().empty());
  EXPECT_EQ(lines_, (std::vector<std::string>{"ok"}));
}

/*!
 * Test that the picture asked for after a command is kept: the second answer,
 * which shows the matrix with the dot lit.
 *
 * - Ask for the picture, light a dot, and drop the answer that was due.
 * - Ask again 50 ms on, and expect its answer kept.
 */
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

/*!
 * Test that the ready of a board reset by its button is given as a line, which
 * the window logs.
 */
TEST_F(ControlLinkTest, ShowsTheReadyOfABoardStartedAgain) {
  link_.Begin(false);
  link_.AskForPicture(0);
  port_.incoming = "ready\r\n";

  Task();

  EXPECT_EQ(lines_, (std::vector<std::string>{"ready"}));
}

/*!
 * Test that the link asks again at the next interval, 50 ms on, rather than
 * after the timeout, once the board has said ready again, as a board started
 * again answers nothing asked for before.
 */
TEST_F(ControlLinkTest, AsksAgainWhenTheBoardHasStartedAgain) {
  link_.Begin(false);
  link_.AskForPicture(0);
  port_.incoming = "ready\r\n";
  Task();

  link_.AskForPicture(50);

  EXPECT_EQ(port_.written, "picture\npicture\n");
}

/*!
 * Test that a board that waits for ready is not asked for the picture, as it
 * would lose the line.
 */
TEST_F(ControlLinkTest, AsksNothingBeforeReady) {
  link_.Begin(true);

  link_.AskForPicture(1000);

  EXPECT_EQ(port_.written, "");
}

}  // namespace
