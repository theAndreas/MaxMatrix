// Copyright 2020 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief Text on the matrix.
 *
 * Chars and strings in the font, drawn on the matrix as the viewer sees it,
 * standing or shifting in.
 */

#ifndef MAXMATRIX_SRC_TEXT_TEXT_H_
#define MAXMATRIX_SRC_TEXT_TEXT_H_

#include <stddef.h>
#include <stdint.h>

#include "Arduino.h"
#include "Font/Font.h"
#include "Matrix/Panel.h"
#include "MaxMatrixAttributes.h"
#include "MaxMatrixConfig.h"
#include "MaxMatrixError.h"
#include "Utility/array.h"
#include "Utility/span.h"

namespace max_matrix {
namespace internal {

/*!
 * \brief Text on the matrix: chars and strings in the font, standing or
 *        shifting in.
 *
 * Every function that draws is given the panel it draws on. A text shifts in
 * from the right, one column per call of CharShiftStep() or StringShiftStep(),
 * which Matrix::ShiftStep() makes.
 */
class Text {
 public:
  /*! \brief Makes a text with nothing to shift. */
  Text();

  /*! \brief Returns the empty columns between two chars of a text. */
  MAXMATRIX_NODISCARD uint8_t GetSpaceBetweenChars() const {
    return space_between_chars_;
  }

  /*! \brief Returns the font every char is drawn in. */
  MAXMATRIX_NODISCARD span<uint8_t const> GetFont() const {
    return (font_.size() != 0) ? font_ : DefaultFont();
  }

  /*!
   * \brief Sets the font every char is drawn in from now on.
   *
   * A char that shifts in already goes on in the font it started in.
   *
   * \param[in] font The font, in flash, in the format max_matrix::font
   *                 describes.
   * \return Error::kOk, or Error::kNotAFont if font::CheckFont() does not take
   *         it; the font then stays as it was.
   * \pre `font` lives as long as it is set; otherwise every char is drawn from
   *      memory that is no longer the font, which is undefined.
   */
  MAXMATRIX_NODISCARD Status SetFont(span<uint8_t const> font);

  /*!
   * \brief Draws a char with its top left corner at a dot.
   *
   * What lies off the panel is left out.
   *
   * \param[in,out] panel The panel to draw on.
   * \param[in] top_left The top left corner; it may lie off the panel.
   * \param[in] c The char, latin-1.
   * \return Error::kOk, or Error::kUnknownChar if the font has no char for it;
   *         nothing is drawn then.
   */
  MAXMATRIX_NODISCARD Status SetChar(Panel& panel, Point top_left,
                                     char c) const;

  /*!
   * \brief Starts shifting a char in from the right, until it and the space
   *        behind it have come in.
   *
   * \param[in] c The char, latin-1.
   * \return Error::kOk, or Error::kUnknownChar if the font has no sprite for
   *         the char; nothing starts then.
   */
  MAXMATRIX_NODISCARD Status SetCharWithShift(char c);

  /*!
   * \brief Draws a text from the left edge, as far as it fits.
   *
   * \param[in,out] panel The panel to draw on.
   * \param[in] text The text, UTF-8 or latin-1, up to its terminating null
   *                 character or the end of the span.
   * \return Error::kOk; Error::kNoText if `text` is an empty span; or
   *         Error::kUnknownChar if the font lacks a char of the text, with the
   *         chars before it drawn.
   */
  MAXMATRIX_NODISCARD Status SetText(Panel& panel, span<char const> text) const;

  /*!
   * \brief Draws a text that lies in flash from the left edge, as far as it
   *        fits.
   *
   * \param[in,out] panel The panel to draw on.
   * \param[in] text The text in flash, UTF-8 or latin-1, as F() gives it, up to
   *                 its terminating null character.
   * \return Error::kOk; Error::kNoText if `text` is a null pointer; or
   *         Error::kUnknownChar if the font lacks a char of the text, with the
   *         chars before it drawn.
   */
  MAXMATRIX_NODISCARD Status SetText(Panel& panel,
                                     __FlashStringHelper const* text) const;

  /*!
   * \brief Starts shifting a text in from the right, until its last char and
   *        the space behind it have come in, or over and over.
   *
   * \param[in] text The text, UTF-8 or latin-1, up to its terminating null
   *                 character or the end of the span; it is kept as a span.
   * \param[in] repeat True to start over with the first char after the last,
   *                   without end.
   * \return Error::kOk, or Error::kNoText if `text` is an empty span; nothing
   *         starts then.
   * \pre `text` lives until the text stands, or as long as it starts over;
   *      otherwise a step reads memory that is no longer the text, which is
   *      undefined.
   */
  MAXMATRIX_NODISCARD Status SetTextWithShift(span<char const> text,
                                              bool repeat);

  /*!
   * \brief Starts shifting a text that lies in flash in from the right, as
   *        SetTextWithShift() does a text in RAM.
   *
   * \param[in] text The text in flash, UTF-8 or latin-1, as F() gives it, up to
   *                 its terminating null character; it is kept as a pointer.
   * \param[in] repeat True to start over with the first char after the last,
   *                   without end.
   * \return Error::kOk, or Error::kNoText if `text` is a null pointer; nothing
   *         starts then.
   */
  MAXMATRIX_NODISCARD Status SetTextWithShift(__FlashStringHelper const* text,
                                              bool repeat);

  /*!
   * \brief Sets the empty columns between two chars of a text.
   *
   * \param[in] space_between_chars The number of empty columns.
   */
  void SetSpaceBetweenChars(uint8_t space_between_chars);

  /*!
   * \brief Draws a sprite with its top left corner at a dot.
   *
   * What lies off the panel is left out.
   *
   * \param[in,out] panel The panel to draw on.
   * \param[in] top_left The top left corner; it may lie off the panel.
   * \param[in] sprite The sprite.
   */
  static void SetSprite(Panel& panel, Point top_left, Sprite const& sprite);

  /*!
   * \brief Draws a glyph of a font with its top left corner at a dot.
   *
   * What lies off the panel is left out.
   *
   * \param[in,out] panel The panel to draw on.
   * \param[in] top_left The top left corner; it may lie off the panel.
   * \param[in] glyph The glyph, its columns in flash.
   */
  static void SetGlyph(Panel& panel, Point top_left, Glyph const& glyph);

  /*!
   * \brief Shifts the char one column further.
   *
   * Called by Matrix::ShiftStep(), or by StringShiftStep() for each char of
   * a text, until it returns false.
   *
   * \param[in,out] panel The panel to draw on.
   * \return True while the char or the space after it is still shifting.
   */
  bool CharShiftStep(Panel& panel);

  /*!
   * \brief Shifts the text one column further.
   *
   * Called by Matrix::ShiftStep() until it returns false.
   *
   * \param[in,out] panel The panel to draw on.
   * \return True while the text is still shifting.
   */
  bool StringShiftStep(Panel& panel);

 private:
  /*
   * Every function that draws is given the panel rather than the class keeping
   * a reference to it. A reference costs two bytes of RAM, and avr-gcc no
   * longer sees through it that the panel is the one inside the global
   * Matrix of the sketch: ScrollText was 86 bytes of flash larger with it.
   */

  /*
   * The step of a char under way, from kShiftStart, one per column of the char
   * and of its space: kShiftIdle while no char is shifting. A count rather
   * than a state, so the two values are constants, not an enum.
   */
  static constexpr uint16_t kShiftIdle{0};
  static constexpr uint16_t kShiftStart{1};

  void ReadNextChar();
  MAXMATRIX_NODISCARD Status DrawText(Panel& panel, span<char const> text,
                                      bool in_flash) const;
  static span<char const> ToFlashText(__FlashStringHelper const* text);
  static span<char const> ReadChars(span<char const> text, size_t position,
                                    bool in_flash, array<char, 2>& buffer);
  static span<uint8_t const> DefaultFont();

  /*
   * The font every char is drawn in, empty for kDefaultFont: only a
   * function that draws a char names the default font then, and a sketch that
   * draws none does not link its 614 bytes, as Animation and Sprites did with
   * the default font set here. And the char that shifts in, which lies in the
   * font.
   */
  span<uint8_t const> font_;
  Glyph glyph_{};
  // 16 bits, as a char and its space take up to 255 + 255 columns
  uint16_t sprite_shift_counter_{kShiftIdle};
  /*
   * E-2: braces only warn of a value beyond a byte in a sketch, as Arduino
   * compiles with -Wno-error=narrowing. Asked as whether the value survives
   * the byte, as avr-libc has no UINT8_MAX in C++.
   */
  static_assert(
      static_cast<uint8_t>(MAXMATRIX_SPACE_BETWEEN_CHARS_INIT_VALUE) ==
          MAXMATRIX_SPACE_BETWEEN_CHARS_INIT_VALUE,
      "MAXMATRIX_SPACE_BETWEEN_CHARS_INIT_VALUE is 0 to 255");
  uint8_t space_between_chars_{MAXMATRIX_SPACE_BETWEEN_CHARS_INIT_VALUE};
  // The text that shifts in, the position of its next char, and whether it
  // starts over after its last char
  span<char const> text_;
  size_t position_{0};
  bool repeat_{false};
  // Whether text_ lies in flash, where a byte is read by pgm_read_byte()
  bool text_in_flash_{false};
};

}  // namespace internal
}  // namespace max_matrix

#endif  // MAXMATRIX_SRC_TEXT_TEXT_H_
