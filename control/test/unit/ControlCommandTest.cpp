// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// Tests of the lines the control program sends, which max_matrix::Command reads
// on the board.
#include "ControlCommand.h"

#include <gtest/gtest.h>
#include <stddef.h>
#include <stdint.h>

#include <array>
#include <string>
#include <vector>

#include "MaxMatrixConfig.h"
#include "control/test/support/fixtures/unit/ControlCommandFixture.h"
#include "test/support/CaseName.h"

namespace {

// a command SerialControl knows, and the line it is spelled as
struct CommandLine {
  char const* name;
  std::string (*make)();
  char const* line;
};

constexpr std::array<CommandLine, 9> kCommandLines{{
    {"Text", [] { return control_command::MakeText("Hello", false); },
     "text=Hello"},
    {"TextShift", [] { return control_command::MakeText("Hello", true); },
     "textShift=Hello"},
    {"Intensity", [] { return control_command::MakeIntensity(15); },
     "intensity=15"},
    {"Speed", [] { return control_command::MakeSpeed(500); }, "speed=500"},
    {"Space", [] { return control_command::MakeSpace(0); }, "space=0"},
    {"LitDot", [] { return control_command::MakeDot(31, 7, true); },
     "setDot=31,7,1"},
    {"DarkDot", [] { return control_command::MakeDot(0, 0, false); },
     "setDot=0,0,0"},
    {"Clear", [] { return control_command::MakeClear(); }, "clear"},
    {"Picture", [] { return control_command::MakePicture(); }, "picture"},
}};

class CommandLineTest : public ::testing::TestWithParam<CommandLine> {};

INSTANTIATE_TEST_SUITE_P(SerialControl, CommandLineTest,
                         ::testing::ValuesIn(kCommandLines),
                         CaseName<CommandLine>);

/*!
 * Test that each command SerialControl knows is made as the line Command of the
 * library reads; the words are written down here, as Command compares them.
 */
TEST_P(CommandLineTest, IsSpelledAsCommandReadsIt) {
  std::string const line{GetParam().make()};

  EXPECT_EQ(line, GetParam().line);
}

/*!
 * Test that the longest line the board takes fits.
 */
TEST(ControlCommandTest, FitsALineAsLongAsTheBuffer) {
  bool const fits{control_command::Fits(Longest())};

  EXPECT_TRUE(fits);
}

/*!
 * Test that a line one byte longer than the longest the board takes does not
 * fit.
 */
TEST(ControlCommandTest, RefusesALineOneByteLongerThanTheBuffer) {
  bool const fits{control_command::Fits(Longest() + "x")};

  EXPECT_FALSE(fits);
}

/*!
 * Test that a line of as many chars as the buffer has bytes does not fit when
 * one of them is an umlaut, which makes it one byte more.
 */
TEST(ControlCommandTest, CountsAnUmlautAsTwoBytes) {
  bool const fits{control_command::Fits(Longest().substr(1) + "\xC3\xA4")};

  EXPECT_FALSE(fits);
}

/*!
 * Test that a text with a line break does not fit, as the break would end the
 * line early and send the rest as a command of its own.
 */
TEST(ControlCommandTest, RefusesANewlineInAText) {
  bool const fits{
      control_command::Fits(control_command::MakeText("one\nclear", false))};

  EXPECT_FALSE(fits);
}

/*!
 * Test that a text with a carriage return at the end does not fit, as the board
 * would leave it out of the text.
 */
TEST(ControlCommandTest, RefusesACarriageReturnInAText) {
  bool const fits{
      control_command::Fits(control_command::MakeText("one\r", false))};

  EXPECT_FALSE(fits);
}

/*!
 * Test that an empty line leaves the whole buffer: the field next to the text
 * shows the bytes the text may still take, counted as Fits() counts them.
 */
TEST(ControlCommandTest, BytesLeftOfAnEmptyLineAreTheBuffer) {
  int32_t const left{control_command::GetBytesLeft("")};

  EXPECT_EQ(left, MAXMATRIX_COMMAND_LINE_LENGTH);
}

/*!
 * Test that the longest line leaves no bytes, the last count at which the line
 * is still sent.
 */
TEST(ControlCommandTest, BytesLeftOfAFullLineAreNone) {
  int32_t const left{control_command::GetBytesLeft(Longest())};

  EXPECT_EQ(left, 0);
}

/*!
 * Test that a line two bytes too long leaves minus two, which the field shows
 * as what has to go.
 */
TEST(ControlCommandTest, BytesLeftOfALineTooLongAreNegative) {
  int32_t const left{control_command::GetBytesLeft(Longest() + "xy")};

  EXPECT_EQ(left, -2);
}

/*!
 * Test that a text of an umlaut leaves the buffer less seven bytes, five of
 * "text=" and two of the umlaut.
 */
TEST(ControlCommandTest, BytesLeftCountAnUmlautAsTwo) {
  int32_t const left{control_command::GetBytesLeft(
      control_command::MakeText("\xC3\xA4", false))};

  EXPECT_EQ(left, MAXMATRIX_COMMAND_LINE_LENGTH - 7);
}

/*!
 * Test that the answer to picture, as max_matrix::Command prints it, is decoded
 * into its columns: "Hi" from the left edge, 7F 08 08 7F, the space, 44 7D 40,
 * and the empty columns after it.
 */
TEST(ControlCommandTest, DecodesThePicture) {
  ControlPicture const hi{control_command::DecodePicture(
      "picture=7F08087F00447D40"
      "000000000000000000000000000000000000000000000000")};

  ASSERT_TRUE(hi.answers_picture);
  EXPECT_EQ(hi.columns, (std::vector<uint8_t>{
                            0x7F, 0x08, 0x08, 0x7F, 0x00, 0x44, 0x7D, 0x40,  //
                            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  //
                            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  //
                            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}));
}

/*!
 * Test that a first column of two small letters is decoded, though the board
 * prints capitals.
 */
TEST(ControlCommandTest, DecodesHexDigitsInLowerCase) {
  ControlPicture const lower_case{control_command::DecodePicture(
      "picture=ff"
      "00000000000000000000000000000000000000000000000000000000000000")};

  ASSERT_TRUE(lower_case.answers_picture);
  EXPECT_EQ(lower_case.columns[0], 0xFF);
}

/*!
 * Test that a picture too long, as one of another chain, still answers
 * `picture` but has no columns to draw.
 */
TEST(ControlCommandTest, DecodesAPictureTooLongAsEmpty) {
  ControlPicture const too_long{control_command::DecodePicture(
      "picture="
      "000000000000000000000000000000000000000000000000000000000000000000")};

  EXPECT_TRUE(too_long.answers_picture);
  EXPECT_TRUE(too_long.columns.empty());
}

// a char that is no hex digit, in the first column's high or low digit: each
// lies just outside one of the three ranges of hex digits
struct NoHexDigit {
  char const* name;
  char digit;
  size_t position;
};

constexpr std::array<NoHexDigit, 6> kNoHexDigits{{
    {"BelowTheDigits", '/', 0},
    {"AboveTheDigits", ':', 1},
    {"BelowTheCapitals", '@', 0},
    {"AboveTheCapitals", 'G', 1},
    {"BelowTheSmallLetters", '`', 0},
    {"AboveTheSmallLetters", 'g', 1},
}};

class NoHexDigitTest : public ::testing::TestWithParam<NoHexDigit> {};

INSTANTIATE_TEST_SUITE_P(Chars, NoHexDigitTest,
                         ::testing::ValuesIn(kNoHexDigits),
                         CaseName<NoHexDigit>);

/*!
 * Test that a picture with a char that is no hex digit is still an answer to
 * picture but has no columns; its length is right, so that the digit alone is
 * what is wrong.
 */
TEST_P(NoHexDigitTest, DecodesThePictureAsEmpty) {
  std::string line{
      "picture=" +
      std::string(2u * static_cast<size_t>(kControlNumberOfColumns), '0')};
  line[8 + GetParam().position] = GetParam().digit;

  ControlPicture const no_hex{control_command::DecodePicture(line)};

  EXPECT_TRUE(no_hex.answers_picture);
  EXPECT_TRUE(no_hex.columns.empty());
}

// any other line is no answer to picture
struct OtherLine {
  char const* name;
  char const* line;
};

constexpr std::array<OtherLine, 2> kOtherLines{{
    {"Ok", "ok"},
    {"Error", "error: unknown command"},
}};

class OtherLineTest : public ::testing::TestWithParam<OtherLine> {};

INSTANTIATE_TEST_SUITE_P(Answers, OtherLineTest,
                         ::testing::ValuesIn(kOtherLines), CaseName<OtherLine>);

/*!
 * Test that a line other than a picture is no answer to picture, so that the
 * link shows it in the log rather than drawing it.
 */
TEST_P(OtherLineTest, IsNoAnswerToPicture) {
  ControlPicture const picture{control_command::DecodePicture(GetParam().line)};

  EXPECT_FALSE(picture.answers_picture);
}

}  // namespace
