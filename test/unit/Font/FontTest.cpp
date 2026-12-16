// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// Fonts: the chars beyond ASCII and how a text reaches them, the default
// font, and a font of a sketch's own.

#include <avr/pgmspace.h>
#include <gtest/gtest.h>
#include <stdint.h>

#include <array>
#include <string>
#include <vector>

#include "test/support/MaxMatrixTestSupport.h"
#include "test/support/fixtures/unit/Font/FontFixture.h"

namespace max_matrix {
namespace {

/*!
 * Test that a text in UTF-8 is drawn as the same text in latin-1, as the
 * Arduino IDE saves sketches as UTF-8, so an umlaut arrives as two bytes.
 *
 * - Draw three umlauts and "!" in latin-1 and keep the picture.
 * - Clear, and draw them in UTF-8.
 * - Expect the same picture.
 */
TEST_F(FontTest, Utf8TextIsDrawnAsLatin1) {
  ASSERT_EQ(matrix_.SetText("\xC4\xF6\xFC!").GetError(), Error::kOk);
  std::vector<std::string> const latin1{ShownPicture(matrix_)};
  matrix_.Clear();

  ASSERT_EQ(matrix_.SetText("\xC3\x84\xC3\xB6\xC3\xBC!").GetError(),
            Error::kOk);

  EXPECT_EQ(ShownPicture(matrix_), latin1);
}

/*!
 * Test that a shifting text in UTF-8 is shifted as the same text in latin-1,
 * as a shifting text decodes its chars on a path of its own, a step at a time.
 *
 * - Shift a text of umlauts and a sharp s in latin-1 and keep the picture.
 * - Clear, and shift it in UTF-8.
 * - Expect the same picture.
 */
TEST_F(FontTest, Utf8TextIsShiftedAsLatin1) {
  ASSERT_EQ(matrix_
                .SetTextWithShift("Gr\xFC\xDF"
                                  "e \xC4")
                .GetError(),
            Error::kOk);
  ShiftUntilReady(matrix_);
  std::vector<std::string> const latin1{ShownPicture(matrix_)};
  matrix_.Clear();
  ASSERT_EQ(matrix_
                .SetTextWithShift("Gr\xC3\xBC\xC3\x9F"
                                  "e \xC3\x84")
                .GetError(),
            Error::kOk);

  ShiftUntilReady(matrix_);

  EXPECT_EQ(ShownPicture(matrix_), latin1);
}

INSTANTIATE_TEST_SUITE_P(DefaultFont, CharBeyondAsciiTest,
                         ::testing::ValuesIn(kCharsBeyondAscii),
                         CaseName<CharBeyondAscii>);

/*!
 * Test that the two bytes of a char beyond ASCII decode to its latin-1 code as
 * one char, whose length of 2 says where the next one starts.
 */
TEST_P(CharBeyondAsciiTest, DecodesToItsLatin1Code) {
  DecodedChar const decoded{
      font::DecodeChar(span<char const>{GetParam().utf8, 2})};

  EXPECT_EQ(static_cast<uint8_t>(decoded.c), GetParam().code);
  EXPECT_EQ(decoded.length, 2);
}

/*!
 * Test that each char beyond ASCII has a glyph in the default font, as a char
 * decoded still has to be in the font.
 */
TEST_P(CharBeyondAsciiTest, HasAGlyphInTheDefaultFont) {
  Glyph glyph{};
  Error const error{
      font::GetGlyph(kDefaultFont, static_cast<char>(GetParam().code), glyph)
          .GetError()};

  EXPECT_EQ(error, Error::kOk);
}

/*!
 * Test that the U umlaut has a glyph of its own, 3D 40 40 3D. Bug: the sprite
 * of the U umlaut was a copy of the O, which is 3E 41 41 3E.
 */
TEST_F(FontTest, UUmlautHasAGlyphOfItsOwn) {
  Glyph u_umlaut{};
  ASSERT_EQ(font::GetGlyph(kDefaultFont, '\xDC', u_umlaut).GetError(),
            Error::kOk);

  EXPECT_EQ(Bytes(u_umlaut.columns),
            (std::vector<uint8_t>{0x3D, 0x40, 0x40, 0x3D}));
}

// A text of one char beyond ASCII, as UTF-8 or as latin-1, and the columns it
// draws from the left edge
struct DrawnChar {
  char const* name;
  char const* text;
  array<uint8_t, 4> columns;
};

/*
 * Bug: the font had no sharp s and no degree sign, so SetText() failed on them
 * and a shifting text lost them without a word; the sharp s is FE 01 49 36,
 * the degree sign 02 05 02
 */
constexpr std::array<DrawnChar, 4> kDrawnChars{{
    {"SharpSUtf8", "\xC3\x9F", {{0xFE, 0x01, 0x49, 0x36}}},
    {"SharpSLatin1", "\xDF", {{0xFE, 0x01, 0x49, 0x36}}},
    {"DegreeUtf8", "\xC2\xB0", {{0x02, 0x05, 0x02, 0x00}}},
    {"DegreeLatin1", "\xB0", {{0x02, 0x05, 0x02, 0x00}}},
}};

class DrawnCharTest : public MaxMatrixTest,
                      public ::testing::WithParamInterface<DrawnChar> {};

INSTANTIATE_TEST_SUITE_P(DefaultFont, DrawnCharTest,
                         ::testing::ValuesIn(kDrawnChars), CaseName<DrawnChar>);

/*!
 * Test that a char beyond ASCII, as UTF-8 or as latin-1, is drawn by its
 * glyph; the span holds two chars at most, as the text ends at its null
 * character.
 */
TEST_P(DrawnCharTest, IsDrawnByItsGlyph) {
  ASSERT_EQ(matrix_.SetText(span<char const>{GetParam().text, 2}).GetError(),
            Error::kOk);

  EXPECT_EQ(LeftEdge(matrix_, 4), Bytes(GetParam().columns));
}

/*!
 * Test that an ASCII char, of one byte with the null character of the text
 * behind it, decodes as itself with a length of 1.
 */
TEST_F(FontTest, DecodesAsciiAsItself) {
  DecodedChar const decoded{font::DecodeChar("A")};

  EXPECT_EQ(decoded.c, 'A');
  EXPECT_EQ(decoded.length, 1);
}

/*!
 * Test that a lead byte of UTF-8 at the end of a text, which has no
 * continuation to read, is taken as itself with a length of 1.
 */
TEST_F(FontTest, TakesALeadByteAtTheEndAsItself) {
  DecodedChar const decoded{font::DecodeChar("\xC3")};

  EXPECT_EQ(decoded.c, '\xC3');
  EXPECT_EQ(decoded.length, 1);
}

/*!
 * Test that a shifting text that ends in a lead byte ends there.
 *
 * - Shift "a" and a lead byte through.
 * - Expect the state ready, and at the right edge the a, 20 54 54 78, and the
 *   space behind it.
 */
TEST_F(FontTest, TextShiftEndsAtALeadByteAtItsEnd) {
  ASSERT_EQ(matrix_.SetTextWithShift("a\xC3").GetError(), Error::kOk);

  ShiftUntilReady(matrix_);

  EXPECT_EQ(matrix_.GetState(), State::kReady);
  EXPECT_EQ(RightEdge(matrix_, 5),
            (std::vector<uint8_t>{0x20, 0x54, 0x54, 0x78, 0x00}));
}

/*!
 * Test that a shifting text leaves out unknown chars in its middle and shows
 * "ab" alone. Bug: an unknown char was shifted in all the same, with whatever
 * sprite was left over.
 */
TEST_F(FontTest, TextShiftLeavesOutUnknownCharsInTheMiddle) {
  ASSERT_EQ(matrix_
                .SetTextWithShift("a\x01\x02"
                                  "b")
                .GetError(),
            Error::kOk);

  ShiftUntilReady(matrix_);

  EXPECT_EQ(RightEdge(matrix_, 10), Ab());
}

/*!
 * Test that a shifting text leaves out an unknown char at its end, behind which
 * comes the end of the text rather than a char.
 */
TEST_F(FontTest, TextShiftLeavesOutAnUnknownCharAtTheEnd) {
  ASSERT_EQ(matrix_.SetTextWithShift("ab\x01").GetError(), Error::kOk);

  ShiftUntilReady(matrix_);

  EXPECT_EQ(RightEdge(matrix_, 10), Ab());
}

/*!
 * Test that a shifting text skips unknown chars in its middle without a step:
 * "ab" takes a step for each of its ten columns and one that finds its end.
 * Bug: skipping an unknown char took a ShiftStep() call of its own that sent
 * nothing, and the text stood still for a step.
 */
TEST_F(FontTest, TextShiftSkipsUnknownCharsInTheMiddleWithoutAStep) {
  ASSERT_EQ(matrix_
                .SetTextWithShift("a\x01\x02"
                                  "b")
                .GetError(),
            Error::kOk);

  uint16_t const steps{ShiftUntilReady(matrix_)};

  EXPECT_EQ(steps, 11);
}

/*!
 * Test that a shifting text skips an unknown char at its end without a step:
 * the step that skips the char has to find the end of the text as well.
 */
TEST_F(FontTest, TextShiftSkipsAnUnknownCharAtTheEndWithoutAStep) {
  ASSERT_EQ(matrix_.SetTextWithShift("ab\x01").GetError(), Error::kOk);

  uint16_t const steps{ShiftUntilReady(matrix_)};

  EXPECT_EQ(steps, 11);
}

/*!
 * Test that a matrix starts with the default font, so that a sketch that sets
 * no font draws all the same.
 */
TEST_F(FontTest, MatrixStartsWithTheDefaultFont) {
  uint8_t const* const font{matrix_.GetFont().data()};

  EXPECT_EQ(font, kDefaultFont.data());
}

/*!
 * Test that the default font, converted from the table of sprites the library
 * had, passes its check.
 */
TEST_F(FontTest, DefaultFontPassesItsCheck) {
  Status const status{font::CheckFont(kDefaultFont)};

  EXPECT_TRUE(status.IsOk());
}

// Every ASCII char from the space to the tilde
class AsciiCharTest : public ::testing::TestWithParam<uint16_t> {};

INSTANTIATE_TEST_SUITE_P(DefaultFont, AsciiCharTest,
                         ::testing::Range(uint16_t{32}, uint16_t{127}),
                         CodeName);

/*!
 * Test that each ASCII char has a glyph eight rows high, as the height is the
 * font's, and the same for every char of it.
 */
TEST_P(AsciiCharTest, HasAGlyphEightRowsHigh) {
  Glyph glyph{};
  Error const error{
      font::GetGlyph(kDefaultFont, static_cast<char>(GetParam()), glyph)
          .GetError()};

  EXPECT_EQ(error, Error::kOk);
  EXPECT_EQ(glyph.height, 8);
}

// No char between the tilde and the degree sign
class CharBetweenTildeAndDegreeTest
    : public ::testing::TestWithParam<uint16_t> {};

INSTANTIATE_TEST_SUITE_P(DefaultFont, CharBetweenTildeAndDegreeTest,
                         ::testing::Range(uint16_t{127}, uint16_t{0xB0}),
                         CodeName);

/*!
 * Test that each char between the tilde and the degree sign is unknown: within
 * the first and the last char of the font, each has a width of 0.
 */
TEST_P(CharBetweenTildeAndDegreeTest, HasNoGlyph) {
  Glyph glyph{};
  Error const error{
      font::GetGlyph(kDefaultFont, static_cast<char>(GetParam()), glyph)
          .GetError()};

  EXPECT_EQ(error, Error::kUnknownChar);
}

/*!
 * Test that the char one below the space, the first char of the font, is
 * unknown.
 */
TEST_F(FontTest, CharBelowTheSpaceHasNoGlyph) {
  Glyph glyph{};
  Error const error{font::GetGlyph(kDefaultFont, '\x1F', glyph).GetError()};

  EXPECT_EQ(error, Error::kUnknownChar);
}

/*!
 * Test that the greatest code, beyond the last char of the font, is unknown.
 */
TEST_F(FontTest, CharAboveTheLastHasNoGlyph) {
  Glyph glyph{};
  Error const error{font::GetGlyph(kDefaultFont, '\xFF', glyph).GetError()};

  EXPECT_EQ(error, Error::kUnknownChar);
}

/*
 * The glyph of a char the font lacks is left as it was, as a char shift that
 * fails leaves the glyph that shifts in: past the last char, and within the
 * font at a width of 0
 */
class CharWithoutAGlyphTest : public ::testing::TestWithParam<char> {};

INSTANTIATE_TEST_SUITE_P(DefaultFont, CharWithoutAGlyphTest,
                         ::testing::Values('\xFF', '\x7F'));

/*!
 * Test that a char without a glyph leaves the glyph handed in as it was.
 *
 * - Get the glyph of the A first, so that one emptied would show.
 * - Get the glyph of the char without one.
 * - Expect the error of an unknown char, and the glyph of the A unchanged.
 */
TEST_P(CharWithoutAGlyphTest, LeavesTheGlyphAsItWas) {
  Glyph glyph{};
  ASSERT_EQ(font::GetGlyph(kDefaultFont, 'A', glyph).GetError(), Error::kOk);
  Glyph const before{glyph};

  ASSERT_EQ(font::GetGlyph(kDefaultFont, GetParam(), glyph).GetError(),
            Error::kUnknownChar);

  EXPECT_EQ(glyph.columns.data(), before.columns.data());
  EXPECT_EQ(glyph.columns.size(), before.columns.size());
  EXPECT_EQ(glyph.height, before.height);
}

/*!
 * Test that SetFont() makes the font the one GetFont() gives: the font set,
 * not a copy of it.
 */
TEST_F(FontTest, SetFontMakesItTheFont) {
  ASSERT_EQ(matrix_.SetFont(kDigitFont).GetError(), Error::kOk);

  uint8_t const* const font{matrix_.GetFont().data()};

  EXPECT_EQ(font, kDigitFont.data());
}

/*!
 * Test that a font of MD_MAX72XX that the sketch sets draws its chars in its
 * height, which is not the panel's: "10" is 42 7F, the space, 3E 41 3E, the
 * space.
 */
TEST_F(FontTest, SetFontDrawsInThatFont) {
  ASSERT_EQ(matrix_.SetFont(kDigitFont).GetError(), Error::kOk);

  ASSERT_EQ(matrix_.SetText("10").GetError(), Error::kOk);

  EXPECT_EQ(LeftEdge(matrix_, 7),
            (std::vector<uint8_t>{0x42, 0x7F, 0x00, 0x3E, 0x41, 0x3E, 0x00}));
}

/*!
 * Test that a char a font lacks, by a width of 0 as here or beyond its last,
 * fails as unknown, as one the default font lacks.
 */
TEST_F(FontTest, CharOfWidthZeroIsUnknown) {
  ASSERT_EQ(matrix_.SetFont(kDigitFont).GetError(), Error::kOk);

  Error const error{matrix_.SetText("2").GetError()};

  EXPECT_EQ(error, Error::kUnknownChar);
}

/*!
 * Test that the A, which the default font has, is unknown in a font whose last
 * char lies before it.
 */
TEST_F(FontTest, CharBeyondTheLastIsUnknown) {
  ASSERT_EQ(matrix_.SetFont(kDigitFont).GetError(), Error::kOk);

  Error const error{matrix_.SetText("A").GetError()};

  EXPECT_EQ(error, Error::kUnknownChar);
}

/*!
 * Test that the default font, set again after another, draws its chars, as a
 * sketch that changes the font for one text goes back to the default.
 */
TEST_F(FontTest, DefaultFontSetAgainDrawsItsChars) {
  ASSERT_EQ(matrix_.SetFont(kDigitFont).GetError(), Error::kOk);
  ASSERT_EQ(matrix_.SetFont(kDefaultFont).GetError(), Error::kOk);

  Error const error{matrix_.SetText("A").GetError()};

  EXPECT_EQ(error, Error::kOk);
}

/*!
 * Test that SetFont() takes a font of version 2, which gives first and last
 * char in two bytes each, so its chars start two bytes later: "01" is
 * 3E 41 3E, the space, 42 7F.
 */
TEST_F(FontTest, SetFontTakesVersion2) {
  ASSERT_EQ(matrix_.SetFont(kDigitFontVersion2).GetError(), Error::kOk);

  ASSERT_EQ(matrix_.SetText("01").GetError(), Error::kOk);

  EXPECT_EQ(LeftEdge(matrix_, 6),
            (std::vector<uint8_t>{0x3E, 0x41, 0x3E, 0x00, 0x42, 0x7F}));
}

/*!
 * Test that a char wider than a sprite stands whole: a sprite has five columns
 * at most; a char of a font may have more, as the diagonal W of eight.
 */
TEST_F(FontTest, CharWiderThanASpriteStandsWhole) {
  ASSERT_EQ(matrix_.SetFont(kWideFont).GetError(), Error::kOk);

  ASSERT_EQ(matrix_.SetChar(Point{X{0}, Y{0}}, 'W').GetError(), Error::kOk);

  EXPECT_EQ(
      LeftEdge(matrix_, 8),
      (std::vector<uint8_t>{0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80}));
}

/*!
 * Test that a char wider than a sprite shifts in whole: the W and the space
 * behind it.
 */
TEST_F(FontTest, CharWiderThanASpriteShiftsInWhole) {
  ASSERT_EQ(matrix_.SetFont(kWideFont).GetError(), Error::kOk);
  ASSERT_EQ(matrix_.SetCharWithShift('W').GetError(), Error::kOk);

  ShiftUntilReady(matrix_);

  EXPECT_EQ(RightEdge(matrix_, 9),
            (std::vector<uint8_t>{0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40,
                                  0x80, 0x00}));
}

/*!
 * Test that a char wider than a sprite takes a step for each of its eight
 * columns and the space.
 */
TEST_F(FontTest, CharWiderThanASpriteTakesAStepPerColumn) {
  ASSERT_EQ(matrix_.SetFont(kWideFont).GetError(), Error::kOk);
  ASSERT_EQ(matrix_.SetCharWithShift('W').GetError(), Error::kOk);

  uint16_t const steps{ShiftUntilReady(matrix_)};

  EXPECT_EQ(steps, 8 + 1);
}

INSTANTIATE_TEST_SUITE_P(SetFont, BadFontTest, ::testing::ValuesIn(kBadFonts),
                         CaseName<BadFont>);

/*!
 * Test that each bad font is refused with the same error, whichever check
 * finds it.
 */
TEST_P(BadFontTest, IsRefused) {
  Error const error{
      matrix_.SetFont({GetParam().font, GetParam().size}).GetError()};

  EXPECT_EQ(error, Error::kNotAFont);
}

/*!
 * Test that a bad font leaves the font set before, so that a sketch that drops
 * the error goes on with the font it had.
 */
TEST_P(BadFontTest, LeavesTheFontSetBefore) {
  matrix_.SetFont({GetParam().font, GetParam().size});

  EXPECT_EQ(matrix_.GetFont().data(), kDigitFont.data());
}

/*!
 * Test that SetFont() takes a font that fills its array, of the same char as
 * kLastBeyondTheEnd.
 */
TEST_F(FontTest, SetFontTakesAFontThatFillsItsArray) {
  static constexpr auto kOneChar PROGMEM{
      make_array<uint8_t>('F', 1, '0', '0', 7, 1, 0x7F)};

  Error const error{matrix_.SetFont(kOneChar).GetError()};

  EXPECT_EQ(error, Error::kOk);
}

/*!
 * Test that SetFont() takes a font by its address and length apart, as for a
 * font that is no array of the library, and makes it the font.
 */
TEST_F(FontTest, SetFontTakesAFontByItsAddressAndLength) {
  Error const error{
      matrix_.SetFont({kDigitFontVersion2.data(), kDigitFontVersion2.size()})
          .GetError()};

  EXPECT_EQ(error, Error::kOk);
  EXPECT_EQ(matrix_.GetFont().data(), kDigitFontVersion2.data());
}

constexpr char kHi[] = "Hi";

/*!
 * Test that the end of a text is found when compiling: not within the text,
 * but at its null character and at the end of its span.
 */
TEST_F(FontTest, EndOfTextIsFoundWhenCompiling) {
  static_assert(!internal::IsEndOfText(kHi, 1), "within the text");
  static_assert(internal::IsEndOfText(kHi, 2), "at its null character");
  static_assert(internal::IsEndOfText(span<char const>{kHi, 1}, 1),
                "at the end of its span");

  EXPECT_TRUE(internal::IsEndOfText(kHi, 2));
}

}  // namespace
}  // namespace max_matrix
