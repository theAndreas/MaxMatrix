// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The lines a control page or program sends, carried out on a matrix.

#include <gtest/gtest.h>
#include <stdint.h>

#include <array>
#include <string>
#include <vector>

#include "Max7219.h"
#include "test/support/MaxMatrixTestSupport.h"
#include "test/support/fixtures/unit/Command/CommandFixture.h"

namespace max_matrix {
namespace {

/*!
 * Test that a text line replaces the text before it on the panel.
 *
 * - Set "xx", which reaches to the eleventh column, and send "text=Hi!".
 * - Expect "Hi!", 7F 08 08 7F, the space, 44 7D 40, the space, 5F, and the
 *   eleventh column dark.
 */
TEST_F(CommandTest, TextReplacesThePanelWithItsText) {
  matrix_.SetText("xx");

  ASSERT_EQ(Send("text=Hi!\n"), CommandState::kDone);

  EXPECT_EQ(LeftEdge(matrix_, 11),
            (std::vector<uint8_t>{0x7F, 0x08, 0x08, 0x7F, 0x00, 0x44, 0x7D,
                                  0x40, 0x00, 0x5F, 0x00}));
}

/*!
 * Test that a shifted text keeps its text while further lines follow, as
 * SetTextWithShift() keeps only a pointer: a shift that read its text out of
 * the line buffer would shift whatever line came next.
 *
 * - Send "textShift=AB", then "intensity=3" into the same line buffer.
 * - Shift until the text is through.
 * - Expect "AB" at the right edge: 7E 11 11 7E, the space, 7F 49 49 36, the
 *   space.
 */
TEST_F(CommandTest, TextShiftKeepsItsTextWhileLinesFollow) {
  ASSERT_EQ(Send("textShift=AB\n"), CommandState::kDone);
  ASSERT_EQ(Send("intensity=3\n"), CommandState::kDone);

  ShiftUntilReady(matrix_);

  EXPECT_EQ(RightEdge(matrix_, 10),
            (std::vector<uint8_t>{0x7E, 0x11, 0x11, 0x7E, 0x00, 0x7F, 0x49,
                                  0x49, 0x36, 0x00}));
}

/*!
 * Test that an intensity line sets every chip to its value, one between the
 * edges, which no chip has after Init().
 */
TEST_F(CommandTest, IntensityReachesEveryChip) {
  ASSERT_EQ(Send("intensity=8\n"), CommandState::kDone);

  EXPECT_EQ(ChipValues(&Max7219::intensity),
            (std::vector<uint8_t>{8, 8, 8, 8}));
}

/*!
 * Test that a speed line sets the shift interval, which is the sketch's,
 * handed to Feed() beside the matrix.
 */
TEST_F(CommandTest, SpeedSetsTheShiftInterval) {
  ASSERT_EQ(Send("speed=120\n"), CommandState::kDone);

  EXPECT_EQ(shift_interval_.GetMs(), 120);
}

/*!
 * Test that a space line sets the space between chars to one other than the
 * one column a matrix starts with.
 */
TEST_F(CommandTest, SpaceSetsTheSpaceBetweenChars) {
  ASSERT_EQ(Send("space=3\n"), CommandState::kDone);

  EXPECT_EQ(matrix_.GetSpaceBetweenChars(), 3);
}

/*!
 * Test that a setDot line lights the dot at its column and row, which differ,
 * so that the two swapped would show.
 */
TEST_F(CommandTest, SetDotLightsTheDot) {
  ASSERT_EQ(Send("setDot=5,3,1\n"), CommandState::kDone);

  EXPECT_TRUE(matrix_.GetDot(Point{X{5}, Y{3}}).GetValue());
}

/*!
 * Test that a setDot line of value 0 darkens a dot lit before, so that a line
 * that did nothing would show.
 */
TEST_F(CommandTest, SetDotOfZeroDarkensTheDot) {
  matrix_.SetDot(Point{X{5}, Y{3}}, true);

  ASSERT_EQ(Send("setDot=5,3,0\n"), CommandState::kDone);

  EXPECT_FALSE(matrix_.GetDot(Point{X{5}, Y{3}}).GetValue());
}

/*!
 * Test that clear, a command without a value, darkens a panel that shows a
 * text.
 */
TEST_F(CommandTest, ClearDarkensThePanel) {
  matrix_.SetText("Hi");

  ASSERT_EQ(Send("clear\n"), CommandState::kDone);

  EXPECT_EQ(Display(), Dark());
}

// a line the matrix refuses, and why
struct RefusedLine {
  char const* name;
  char const* line;
  Error error;
};

constexpr std::array<RefusedLine, 16> kRefusedLines{{
    {"UnknownCommand", "blink\n", Error::kUnknownCommand},
    {"ClearWithAValue", "clear=1\n", Error::kUnknownCommand},
    {"IntensityAbove15", "intensity=16\n", Error::kOutOfRange},
    {"IntensityWithoutAValue", "intensity=\n", Error::kNotANumber},
    {"IntensityOfALetter", "intensity=x\n", Error::kNotANumber},
    {"SpeedAbove65535", "speed=65536\n", Error::kOutOfRange},
    {"SpeedAboveEveryCount", "speed=99999999999999999999\n",
     Error::kOutOfRange},
    // 2^32, which a count in 32 bits wraps round to 0, a speed it would take
    {"SpeedOf2To32", "speed=4294967296\n", Error::kOutOfRange},
    {"NegativeSpace", "space=-1\n", Error::kNotANumber},
    {"SetDotOfOneNumber", "setDot=5\n", Error::kNotANumber},
    {"SetDotOfTwoNumbers", "setDot=1,2\n", Error::kNotANumber},
    {"SetDotRightOfThePanel", "setDot=32,0,1\n", Error::kOutOfRange},
    {"SetDotBelowThePanel", "setDot=1,8,1\n", Error::kOutOfRange},
    {"SetDotOfValue2", "setDot=1,2,2\n", Error::kOutOfRange},
    {"TextShiftWithoutText", "textShift=\n", Error::kNoText},
    {"TextWithAnUnknownChar", "text=a\x01\n", Error::kUnknownChar},
}};

class RefusedLineTest : public CommandTest,
                        public ::testing::WithParamInterface<RefusedLine> {};

INSTANTIATE_TEST_SUITE_P(Lines, RefusedLineTest,
                         ::testing::ValuesIn(kRefusedLines),
                         CaseName<RefusedLine>);

/*!
 * Test that each refused line fails with the error of its one reason, which a
 * program reads in the answer.
 */
TEST_P(RefusedLineTest, IsRefusedWithItsError) {
  Result<CommandState> const result{Send(GetParam().line)};

  EXPECT_EQ(result, GetParam().error);
}

/*!
 * Test that a speed one above the greatest, which 16 bits would wrap round to
 * 0, leaves the shift interval at the 50 ms it had.
 */
TEST_F(CommandTest, SpeedOutOfRangeLeavesTheShiftInterval) {
  Send("speed=65536\n");

  EXPECT_EQ(shift_interval_.GetMs(), 50);
}

/*!
 * Test that a line that ends in a carriage return and a newline, the line end
 * a terminal on Windows sends, is carried out.
 */
TEST_F(CommandTest, LineEndsInCarriageReturnNewline) {
  ASSERT_EQ(Send("intensity=4\r\n"), CommandState::kDone);

  EXPECT_EQ(ChipValues(&Max7219::intensity),
            (std::vector<uint8_t>{4, 4, 4, 4}));
}

/*!
 * Test that an empty line leaves the state pending: it is no command, so it is
 * neither done nor an error.
 */
TEST_F(CommandTest, EmptyLineLeavesItPending) {
  Result<CommandState> const result{Send("\n")};

  EXPECT_EQ(result, CommandState::kPending);
}

/*!
 * Test that a line is carried out at its end, and not before: without its end
 * it is pending, and the chips keep the 5 Init() gave them.
 */
TEST_F(CommandTest, LineWithoutItsEndIsPending) {
  Result<CommandState> const result{Send("intensity=8")};

  EXPECT_EQ(result, CommandState::kPending);
  EXPECT_EQ(ChipValues(&Max7219::intensity),
            (std::vector<uint8_t>{5, 5, 5, 5}));
}

/*!
 * Test that a line without its end is not answered, as a program pairs each
 * answer with a line it has ended.
 */
TEST_F(CommandTest, LineWithoutItsEndIsNotAnswered) {
  Send("intensity=8");

  EXPECT_EQ(answer_.text, "");
}

/*!
 * Test that a line too long draws nothing: a line cut short would carry out a
 * different command, so a line too long is dropped whole; the next one is
 * read.
 */
TEST_F(CommandTest, LineTooLongDrawsNothing) {
  Send("text=" + std::string(MAXMATRIX_COMMAND_LINE_LENGTH, 'x') + "\n");

  EXPECT_EQ(Display(), Dark());
}

/*!
 * Test that the line after a line too long is carried out, as the rest of the
 * long line must not run into the next one.
 */
TEST_F(CommandTest, LineAfterALineTooLongIsCarriedOut) {
  Send("text=" + std::string(MAXMATRIX_COMMAND_LINE_LENGTH, 'x') + "\n");

  ASSERT_EQ(Send("intensity=2\n"), CommandState::kDone);

  EXPECT_EQ(ChipValues(&Max7219::intensity),
            (std::vector<uint8_t>{2, 2, 2, 2}));
}

// a line and the one line back a program pairs it with; an empty line has
// none
struct AnsweredLine {
  char const* name;
  char const* line;
  char const* answer;
};

constexpr std::array<AnsweredLine, 6> kAnsweredLines{{
    {"Done", "intensity=8\n", "ok\r\n"},
    {"DoneAfterCarriageReturn", "clear\r\n", "ok\r\n"},
    {"OutOfRange", "intensity=16\n", "error: out of range\r\n"},
    {"UnknownCommand", "blink\n", "error: unknown command\r\n"},
    {"Empty", "\n", ""},
    {"EmptyAfterCarriageReturn", "\r\n", ""},
}};

class AnsweredLineTest : public CommandTest,
                         public ::testing::WithParamInterface<AnsweredLine> {};

INSTANTIATE_TEST_SUITE_P(Lines, AnsweredLineTest,
                         ::testing::ValuesIn(kAnsweredLines),
                         CaseName<AnsweredLine>);

/*!
 * Test that each line is answered once, and an empty line not at all, as a
 * second answer would be taken for that of the next line.
 */
TEST_P(AnsweredLineTest, IsAnsweredOnce) {
  Send(GetParam().line);

  EXPECT_EQ(answer_.text, GetParam().answer);
}

/*!
 * Test that a line too long is answered with its error: the line is dropped,
 * but the program that sent it waits for an answer.
 */
TEST_F(CommandTest, LineTooLongIsAnsweredWithItsError) {
  Send("text=" + std::string(MAXMATRIX_COMMAND_LINE_LENGTH, 'x') + "\n");

  EXPECT_EQ(answer_.text, "error: line too long\r\n");
}

/*!
 * Test that picture answers in place of ok, with two hex digits for every
 * column: "Hi" is 7F 08 08 7F, the space, 44 7D 40.
 */
TEST_F(CommandTest, PictureIsAnsweredWithTheColumns) {
  matrix_.SetText("Hi");

  Send("picture\n");

  EXPECT_EQ(answer_.text,
            "picture=7F08087F00447D40"
            "000000000000000000000000000000000000000000000000\r\n");
}

/*!
 * Test that picture returns the state answered, which tells a sketch that the
 * line brought an answer of its own.
 */
TEST_F(CommandTest, PictureIsAnswered) {
  Result<CommandState> const result{Send("picture\n")};

  EXPECT_EQ(result, CommandState::kAnswered);
}

/*!
 * Test that picture leaves the panel as it was, as a program asks for the
 * picture many times a second while a text stands.
 */
TEST_F(CommandTest, PictureChangesNothing) {
  matrix_.SetText("Hi");

  Send("picture\n");

  EXPECT_EQ(Display(), (std::vector<uint8_t>{
                           0x7F, 0x08, 0x08, 0x7F, 0x00, 0x44, 0x7D, 0x40,  //
                           0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  //
                           0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  //
                           0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}));
}

/*!
 * Test that picture with a value is an unknown command: as clear, picture
 * takes no value, and one is a mistake of the sender.
 */
TEST_F(CommandTest, PictureWithAValueIsUnknown) {
  Result<CommandState> const result{Send("picture=1\n")};

  EXPECT_EQ(result, Error::kUnknownCommand);
}

// Command on the panel in every mapping.
class CommandMappingTest : public MaxMatrixMappingTest {};

INSTANTIATE_TEST_SUITE_P(
    AllMappings, CommandMappingTest,
    ::testing::Combine(::testing::ValuesIn(kMatrixOrientations),
                       ::testing::ValuesIn(kModuleTypes)),
    MappingPairName);

/*!
 * Test that picture answers with the panel as the viewer sees it, in every
 * mapping, so that a program draws it without knowing the orientations.
 *
 * - Light one dot in a column of every module, each in another row.
 * - Expect columns 0, 9, 16 and 31 to be 01, 02, 10 and 80, the others 00.
 */
TEST_P(CommandMappingTest, PictureAnswerIsWhatTheViewerSees) {
  Command command;
  TextPrint answer;
  matrix_.SetDot(Point{X{0}, Y{0}}, true);
  matrix_.SetDot(Point{X{9}, Y{1}}, true);
  matrix_.SetDot(Point{X{16}, Y{4}}, true);
  matrix_.SetDot(Point{X{31}, Y{7}}, true);

  FeedLine(command, matrix_, "picture\n", answer);

  EXPECT_EQ(answer.text,
            "picture="
            "0100000000000000"
            "0002000000000000"
            "1000000000000000"
            "0000000000000080\r\n");
}

/*!
 * Test that the longest line the buffer holds, its five chars of "text="
 * counted, is carried out.
 */
TEST_F(CommandTest, LineOfFullLengthIsTaken) {
  std::string const line{
      "text=" + std::string(MAXMATRIX_COMMAND_LINE_LENGTH - 5, 'x') + "\n"};

  Result<CommandState> const result{Send(line)};

  EXPECT_EQ(result, CommandState::kDone);
}

/*!
 * Test that a line of one char more than the longest is refused as too long.
 */
TEST_F(CommandTest, LineOneCharTooLongIsRefused) {
  std::string const line{
      "text=" + std::string(MAXMATRIX_COMMAND_LINE_LENGTH - 4, 'x') + "\n"};

  Result<CommandState> const result{Send(line)};

  EXPECT_EQ(result, Error::kLineTooLong);
}

/*!
 * Test that intensity takes 15, the last the register of the MAX7219 has.
 */
TEST_F(CommandTest, IntensityTakesItsGreatestValue) {
  ASSERT_EQ(Send("intensity=15\n"), CommandState::kDone);

  EXPECT_EQ(ChipOfModule(0).intensity, 15);
}

/*!
 * Test that space takes 255, the last a byte holds.
 */
TEST_F(CommandTest, SpaceTakesItsGreatestValue) {
  ASSERT_EQ(Send("space=255\n"), CommandState::kDone);

  EXPECT_EQ(matrix_.GetSpaceBetweenChars(), 255);
}

/*!
 * Test that speed takes 65535, the last before the line is out of range.
 */
TEST_F(CommandTest, SpeedTakesItsGreatestValue) {
  ASSERT_EQ(Send("speed=65535\n"), CommandState::kDone);

  EXPECT_EQ(shift_interval_.GetMs(), 65535);
}

/*!
 * Test that setDot lights the dot at the bottom right, the last in both
 * directions.
 */
TEST_F(CommandTest, SetDotTakesTheLastDot) {
  ASSERT_EQ(Send("setDot=31,7,1\n"), CommandState::kDone);

  EXPECT_TRUE(matrix_.GetDot(Point{X{31}, Y{7}}).GetValue());
}

}  // namespace
}  // namespace max_matrix
