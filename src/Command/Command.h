// Copyright 2020 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief Commands for the matrix, one per line of text.
 *
 * The lines a control page or program sends to a board over Serial, read char
 * by char, carried out on a Matrix and answered on a Print. Knows nothing of
 * where the chars come from.
 */

#ifndef MAXMATRIX_SRC_COMMAND_COMMAND_H_
#define MAXMATRIX_SRC_COMMAND_COMMAND_H_

#include <stdint.h>

#include "Arduino.h"
#include "MaxMatrixAttributes.h"
#include "MaxMatrixConfig.h"
#include "MaxMatrixError.h"
#include "Utility/array.h"

namespace max_matrix {

/*!
 * \brief What Command::Feed() says about the char it was given, when the line
 *        did not fail; why it failed is the error beside it.
 */
enum class CommandState : uint8_t {
  kPending, /*!< The line goes on, or was empty. */
  kDone,    /*!< The line was a command, and it is carried out. */
  kAnswered /*!< The line asked for something, and the answer is printed. */
};

class Interval;
class Matrix;

/*!
 * \brief The lines of text a control page or program sends, carried out on a
 *        Matrix.
 *
 * One command per line, as the Windows tool in AndreasBur/Led-Matrix sends
 * them:
 *
 * | Line | Does |
 * |---|---|
 * | `text=TEXT` | Clears the matrix and shows the text from the left edge, as
 * one picture. | | `textShift=TEXT` | Shifts the text in from the right. | |
 * `intensity=0..15` | Sets the brightness. | | `speed=MILLISECONDS` | Sets the
 * shift interval per column. | | `space=COLUMNS` | Sets the empty columns
 * between the chars of a text. | | `setDot=COLUMN,ROW,VALUE` | Lights a dot,
 * with 1, or turns it off, with 0. | | `clear` | Turns every LED off. | |
 * `picture` | Asks what the matrix shows. |
 *
 * Every line is answered with one line: `ok`, `error: ` and the reason, such as
 * `error: out of range` for `intensity=16`, or the answer to `picture`,
 * `picture=` and two hex digits per column as the viewer sees it, from the
 * left, bit 0 the top row. A program that shows the matrix asks for it over and
 * over; a board cannot be told what it shows otherwise.
 *
 * \code{.cpp}
 * max_matrix::Interval shift_interval{50};
 * max_matrix::Command command;
 *
 * void loop() {
 *     while (Serial.available() > 0) {
 *         command.Feed(matrix, shift_interval,
 *                      static_cast<char>(Serial.read()), Serial);
 *     }
 *     if (shift_interval.IsDue(millis())) {
 *         matrix.ShiftStep();
 *     }
 * }
 * \endcode
 *
 * A sketch that does not use it pays nothing. It costs twice
 * `MAXMATRIX_COMMAND_LINE_LENGTH` bytes of RAM: the line, and the text of
 * `textShift=`, which Matrix::SetTextWithShift() reads for as long as it
 * shifts while the next line fills the line buffer.
 */
class Command {
 public:
  /*! \brief Makes a reader at the start of an empty line. */
  Command();

  /*!
   * \brief Takes the next char of a command line, and carries the line out and
   *        answers it at its end.
   *
   * The chars are collected up to a line feed. A carriage return is skipped, so
   * that lines may end in `\\r\\n` as well; an empty line is no command and
   * gets no answer. A line too long for the buffer is dropped whole, rather
   * than carried out cut short.
   *
   * \param[in,out] matrix The matrix the command acts on.
   * \param[in,out] shift_interval The sketch's interval of a shifting text,
   *                               which `speed=` sets.
   * \param[in] c The next char, as `Serial.read()` gives it.
   * \param[out] answer Where the answer to a line goes, as a rule `Serial`.
   * \return CommandState::kPending while the line goes on or after an empty
   *         line, CommandState::kDone once it was carried out, or
   *         CommandState::kAnswered once the answer to `picture` is printed.
   *         Error::kLineTooLong if the line did not fit and is dropped;
   *         Error::kUnknownCommand if no command has its name; or why the
   *         command failed: kNoText, kNotANumber, kOutOfRange or kUnknownChar.
   */
  Result<CommandState> Feed(Matrix& matrix, Interval& shift_interval, char c,
                            Print& answer);

 private:
  /*
   * The commands find their parts by their position in line_, a byte, as the
   * static_assert below holds the line to: walked by a span instead, as T-20
   * would have it for a text of unknown length, SerialControl was larger. The
   * line always ends with a null character, which Feed() puts there, so a
   * position needs no check against its size.
   */
  static constexpr uint16_t kMaxLineLength{0xFF};

  static_assert(MAXMATRIX_COMMAND_LINE_LENGTH <= kMaxLineLength,
                "a position in the line has to fit into a byte");
  MAXMATRIX_NODISCARD Result<CommandState> Execute(Matrix& matrix,
                                                   Interval& shift_interval,
                                                   Print& answer);
  MAXMATRIX_NODISCARD uint8_t Find(uint_fast8_t from, char c) const;
  MAXMATRIX_NODISCARD bool IsName(char const* name) const;
  MAXMATRIX_NODISCARD Status ExecuteWithValue(Matrix& matrix,
                                              Interval& shift_interval,
                                              uint_fast8_t value);
  MAXMATRIX_NODISCARD Status ExecuteTextShift(Matrix& matrix,
                                              uint_fast8_t value);
  MAXMATRIX_NODISCARD Status ExecuteText(Matrix& matrix,
                                         uint_fast8_t value) const;
  MAXMATRIX_NODISCARD Status ExecuteDot(Matrix& matrix, uint_fast8_t value);
  MAXMATRIX_NODISCARD Status ExecuteSetting(Matrix& matrix,
                                            Interval& shift_interval,
                                            uint_fast8_t value) const;
  static void AnswerPicture(Matrix const& matrix, Print& answer);
  MAXMATRIX_NODISCARD Result<uint16_t> ConvertToNumber(
      uint_fast8_t text, uint_fast16_t maximum) const;

  /*
   * As internal::Text is, the class is handed the matrix by every call rather
   * than keeping a reference to it.
   */
  array<char, MAXMATRIX_COMMAND_LINE_LENGTH + 1> line_;
  array<char, MAXMATRIX_COMMAND_LINE_LENGTH + 1> shift_text_;
  uint8_t line_length_{0};
  bool line_too_long_{false};
};

}  // namespace max_matrix

#endif  // MAXMATRIX_SRC_COMMAND_COMMAND_H_
