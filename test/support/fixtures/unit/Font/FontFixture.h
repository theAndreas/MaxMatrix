// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The fixtures of FontTest.cpp: fonts of a sketch's own, chars beyond ASCII,
// and what is no font.
#ifndef MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_FONT_FONTFIXTURE_H_
#define MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_FONT_FONTFIXTURE_H_

#include <avr/pgmspace.h>
#include <gtest/gtest.h>
#include <stddef.h>
#include <stdint.h>

#include <array>
#include <string>
#include <vector>

#include "test/support/MaxMatrixTestSupport.h"

namespace max_matrix {

/*
 * Fonts in the format of MD_MAX72XX for the tests of SetFont(): the digits 0
 * and 1, 7 rows high, with a 2 of width 0 that the font lacks, in version 1 and
 * in version 2; and a char of 8 columns. kNoFont, which the tests of errors
 * use as well, lies in MaxMatrixTestSupport.h
 */
constexpr auto kDigitFont PROGMEM{make_array<uint8_t>(
    'F', 1, '0', '2', 7, 3, 0b00111110, 0b01000001, 0b00111110,  // 0
    2, 0b01000010, 0b01111111,                                   // 1
    0)};  // 2, not in the font
constexpr auto kDigitFontVersion2 PROGMEM{make_array<uint8_t>(
    'F', 2, 0, '0', 0, '1', 7, 3, 0b00111110, 0b01000001, 0b00111110,  // 0
    2, 0b01000010, 0b01111111)};                                       // 1
constexpr auto kWideFont PROGMEM{
    make_array<uint8_t>('F', 1, 'W', 'W', 8, 8, 0x01, 0x02, 0x04, 0x08, 0x10,
                        0x20, 0x40, 0x80)};  // W, a diagonal

// The tests on the fixture take the name of the file, as TS-7 asks.
class FontTest : public MaxMatrixTest {};

// A char beyond ASCII of the default font, its two bytes of UTF-8 and its
// latin-1 code
struct CharBeyondAscii {
  char const* name;
  char const* utf8;
  uint8_t code;
};

constexpr std::array<CharBeyondAscii, 8> kCharsBeyondAscii{{
    {"CapitalAUmlaut", "\xC3\x84", 0xC4},
    {"CapitalOUmlaut", "\xC3\x96", 0xD6},
    {"CapitalUUmlaut", "\xC3\x9C", 0xDC},
    {"SmallAUmlaut", "\xC3\xA4", 0xE4},
    {"SmallOUmlaut", "\xC3\xB6", 0xF6},
    {"SmallUUmlaut", "\xC3\xBC", 0xFC},
    {"SharpS", "\xC3\x9F", 0xDF},
    {"Degree", "\xC2\xB0", 0xB0},
}};

class CharBeyondAsciiTest : public ::testing::TestWithParam<CharBeyondAscii> {};

// "ab" as it ends on the panel: a, the space, b, the space
inline std::vector<uint8_t> Ab() {
  return {0x20, 0x54, 0x54, 0x78, 0x00, 0x7F, 0x44, 0x44, 0x38, 0x00};
}

// The name of a case that is the code of a char
inline std::string CodeName(::testing::TestParamInfo<uint16_t> const& info) {
  return "Code" + std::to_string(info.param);
}

// What SetFont() refuses, and why
struct BadFont {
  char const* name;
  uint8_t const* font;
  size_t size;
};

constexpr auto kVersion3 PROGMEM{make_array<uint8_t>('F', 3, 32, 32, 8, 1, 0)};
constexpr auto kNoHeight PROGMEM{make_array<uint8_t>('F', 1, 32, 32, 0, 1, 0)};
constexpr auto kTooHigh PROGMEM{make_array<uint8_t>('F', 1, 32, 32, 9, 1, 0)};
constexpr auto kLastBeforeFirst PROGMEM{
    make_array<uint8_t>('F', 1, 33, 32, 8, 1, 0)};
/*
 * Bug: only the header of a font was checked, as the format holds no length, so
 * a font whose header promised more chars than its array held was taken, and a
 * char beyond its end was read from whatever lay behind it in flash. Now the
 * chars have to fill the array exactly, from a header that fits into it.
 */
constexpr auto kLastBeyondTheEnd PROGMEM{
    make_array<uint8_t>('F', 1, '0', '1', 7, 1, 0x7F)};
constexpr auto kByteAfterTheLast PROGMEM{
    make_array<uint8_t>('F', 1, '0', '0', 7, 1, 0x7F, 0)};
constexpr auto kWidthBeyondTheEnd PROGMEM{
    make_array<uint8_t>('F', 1, '0', '0', 7, 3, 0x7F)};
constexpr auto kShortHeader PROGMEM{make_array<uint8_t>('F', 1, '0', '0')};
constexpr auto kShortHeaderVersion2 PROGMEM{
    make_array<uint8_t>('F', 2, 0, '0', 0, '0')};

constexpr std::array<BadFont, 12> kBadFonts{{
    {"Nothing", nullptr, 0},
    {"NoFont", kNoFont.data(), kNoFont.size()},
    {"Version3", kVersion3.data(), kVersion3.size()},
    {"NoHeight", kNoHeight.data(), kNoHeight.size()},
    {"TooHigh", kTooHigh.data(), kTooHigh.size()},
    {"LastBeforeFirst", kLastBeforeFirst.data(), kLastBeforeFirst.size()},
    {"LastBeyondTheEnd", kLastBeyondTheEnd.data(), kLastBeyondTheEnd.size()},
    {"ByteAfterTheLast", kByteAfterTheLast.data(), kByteAfterTheLast.size()},
    {"WidthBeyondTheEnd", kWidthBeyondTheEnd.data(), kWidthBeyondTheEnd.size()},
    {"ShortHeader", kShortHeader.data(), kShortHeader.size()},
    {"ShortHeaderVersion2", kShortHeaderVersion2.data(),
     kShortHeaderVersion2.size()},
    {"ArrayOneShort", kDigitFont.data(), kDigitFont.size() - 1},
}};

// Only what starts as a font and fills its array is taken
class BadFontTest : public MaxMatrixTest,
                    public ::testing::WithParamInterface<BadFont> {
 protected:
  void SetUp() override {
    MaxMatrixTest::SetUp();
    ASSERT_EQ(matrix_.SetFont(kDigitFont).GetError(), Error::kOk);
  }
};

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

// Every ASCII char from the space to the tilde
class AsciiCharTest : public ::testing::TestWithParam<uint16_t> {};

// No char between the tilde and the degree sign
class CharBetweenTildeAndDegreeTest
    : public ::testing::TestWithParam<uint16_t> {};

/*
 * The glyph of a char the font lacks is left as it was, as a char shift that
 * fails leaves the glyph that shifts in: past the last char, and within the
 * font at a width of 0
 */
class CharWithoutAGlyphTest : public ::testing::TestWithParam<char> {};

constexpr char kHi[] = "Hi";

}  // namespace max_matrix

#endif  // MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_FONT_FONTFIXTURE_H_
