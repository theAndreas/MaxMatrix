// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief Commands for the matrix, one per line of text.
 *
 * The names are compared with strcmp_P against strings in flash: in RAM, on the
 * Uno, they would take their length again for nothing.
 */

#include "Command.h"

#include <stdint.h>

#include "MaxMatrix.h"
#include "MaxMatrixPgmspace.h"
#include "MaxMatrixStandardTypes.h"
#include "Utility/Bit.h"
#include "Utility/Byte.h"

namespace max_matrix {

namespace {

// The chars that end a line and divide it
constexpr char kLineEnd{'\n'};
constexpr char kCarriageReturn{'\r'};
constexpr char kValueSeparator{'='};
constexpr char kListSeparator{','};

// The largest numbers the commands take: a column, row or space fits a byte,
// the shift interval a uint16_t
constexpr uint16_t kMaxByte{0xFF};
constexpr uint16_t kMaxInterval{0xFFFFu};

// The digits a number is written in, and the first that hex writes as a letter
constexpr uint8_t kDecimalBase{10};

// A byte of `picture` is two hex digits, the high nibble first
constexpr uint8_t kLowNibble{0x0Fu};
constexpr uint8_t kNibbleWidth{4u};

// Computed rather than looked up: a table of the digits would lie in RAM on the
// Uno.
constexpr char ConvertToHexDigit(uint8_t value) {
  return static_cast<char>(
      (value < kDecimalBase) ? ('0' + value) : ('A' + value - kDecimalBase));
}

}  // namespace

// P-1: a line ends at its null character, so only that is set; emptying both
// buffers whole would cost flash and time for bytes no one reads.
// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init)
Command::Command() {
  line_[0] = internal::kNullCharacter;
  shift_text_[0] = internal::kNullCharacter;
}

/*
 * Every line but an empty one gets one line back, so that a program can tell
 * which answer is whose by counting; the answer to `picture` stands in for its
 * `ok`.
 */
Result<CommandState> Command::Feed(Matrix& matrix, Interval& shift_interval,
                                   char c, Print& answer) {
  if (c == kCarriageReturn) {
    return CommandState::kPending;
  }
  if (c != kLineEnd) {
    if (line_length_ < MAXMATRIX_COMMAND_LINE_LENGTH) {
      line_[line_length_] = c;
      line_length_++;
    } else {
      line_too_long_ = true;
    }
    return CommandState::kPending;
  }

  bool const too_long{line_too_long_};
  bool const empty{line_length_ == 0};

  line_[line_length_] = internal::kNullCharacter;
  line_length_ = 0;
  line_too_long_ = false;
  if (empty) {
    return CommandState::kPending;
  }
  Result<CommandState> result{Error::kLineTooLong};
  if (!too_long) {
    result = Execute(matrix, shift_interval, answer);
  }
  if (!result.IsOk()) {
    answer.print(F("error: "));
    answer.println(result.GetErrorText());
  } else if (result.GetValue() == CommandState::kDone) {
    answer.println(F("ok"));
  } else {
    // kAnswered: picture has answered with the picture, in place of ok
  }
  return result;
}

// Splits the line at its first '=' into name and value, overwriting the '='
// with the end of the name, and passes it on by name.
Result<CommandState> Command::Execute(Matrix& matrix, Interval& shift_interval,
                                      Print& answer) {
  uint_fast8_t const separator{Find(0, kValueSeparator)};

  if (line_[separator] != internal::kNullCharacter) {
    line_[separator] = internal::kNullCharacter;
    Status const status{ExecuteWithValue(
        matrix, shift_interval, static_cast<uint_fast8_t>(separator + 1))};
    if (!status.IsOk()) {
      return status.GetError();
    }
    return CommandState::kDone;
  }
  if (IsName(PSTR("picture"))) {
    AnswerPicture(matrix, answer);
    return CommandState::kAnswered;
  }
  if (!IsName(PSTR("clear"))) {
    return Error::kUnknownCommand;
  }
  matrix.Clear();
  return CommandState::kDone;
}

/*
 * Returns the position of the first `c` in the line from `from` on, or that of
 * the line's null character if there is none. The line always ends with one,
 * as Feed() puts it there.
 * FN-16: private; its callers pass a position in the line and a named
 * separator
 */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
uint8_t Command::Find(uint_fast8_t from, char c) const {
  uint_fast8_t position{from};

  while ((line_[position] != internal::kNullCharacter) &&
         (line_[position] != c)) {
    position++;
  }
  return static_cast<uint8_t>(position);
}

// Whether the line, or its name once Execute() has ended it at its '=', is
// `name`, a text in flash.
bool Command::IsName(char const* name) const {
  // MISRA 21.2.2: strcmp_P() compares with a text where it lies in flash. Both
  // end with a null character: the line as Feed() ends it, `name` as a literal.
  // NOLINTNEXTLINE(bugprone-unsafe-functions)
  return 0 == strcmp_P(line_.data(), name);
}

// Passes a command NAME=VALUE on by its name, which ends where `value` starts.
Status Command::ExecuteWithValue(Matrix& matrix, Interval& shift_interval,
                                 uint_fast8_t value) {
  if (IsName(PSTR("text"))) {
    return ExecuteText(matrix, value);
  }
  if (IsName(PSTR("textShift"))) {
    return ExecuteTextShift(matrix, value);
  }
  if (IsName(PSTR("setDot"))) {
    return ExecuteDot(matrix, value);
  }
  return ExecuteSetting(matrix, shift_interval, value);
}

// textShift=TEXT copies the text out of the line buffer first: the shift reads
// it for as long as it runs, and the next line would overwrite it there.
Status Command::ExecuteTextShift(Matrix& matrix, uint_fast8_t value) {
  if (line_[value] == internal::kNullCharacter) {
    return Error::kNoText;
  }
  /*
   * The whole line is copied, and the shift starts at its text: the text alone
   * by a loop cost 16 bytes more of flash in SerialControl, and strcpy() is one
   * of the string functions of C that MISRA 21.2.2 rules out.
   */
  shift_text_ = line_;
  return matrix.SetTextWithShift(span<char const>{shift_text_}.subspan(value));
}

// text=TEXT clears the matrix first and sends clear and text as one picture; an
// empty text only clears it.
Status Command::ExecuteText(Matrix& matrix, uint_fast8_t value) const {
  Batch const batch{matrix};

  matrix.Clear();
  return matrix.SetText(span<char const>{line_}.subspan(value));
}

/*
 * setDot=COLUMN,ROW,VALUE reads three numbers separated by commas, overwriting
 * the commas with ends of text; the value is 0 or 1. The dot is checked against
 * the panel here, because SetDot() leaves a dot off the panel out without a
 * word, and whoever typed the line should learn that it did nothing.
 */
Status Command::ExecuteDot(Matrix& matrix, uint_fast8_t value) {
  uint_fast8_t const row_separator{Find(value, kListSeparator)};
  if (line_[row_separator] == internal::kNullCharacter) {
    return Error::kNotANumber;
  }
  auto const row_text{static_cast<uint_fast8_t>(row_separator + 1)};
  uint_fast8_t const lit_separator{Find(row_text, kListSeparator)};
  if (line_[lit_separator] == internal::kNullCharacter) {
    return Error::kNotANumber;
  }
  line_[row_separator] = internal::kNullCharacter;
  line_[lit_separator] = internal::kNullCharacter;
  auto const lit_text{static_cast<uint_fast8_t>(lit_separator + 1)};
  Result<uint16_t> const column{ConvertToNumber(
      value, static_cast<uint_fast16_t>(matrix.GetNumberOfColumns() - 1))};
  Result<uint16_t> const row{ConvertToNumber(row_text, kRowNumberOfModule - 1)};
  Result<uint16_t> const lit{ConvertToNumber(lit_text, 1)};
  if (!column.IsOk()) {
    return column.GetError();
  }
  if (!row.IsOk()) {
    return row.GetError();
  }
  if (!lit.IsOk()) {
    return lit.GetError();
  }
  // ConvertToNumber() held both to the panel, which an int16_t holds.
  Point const dot{X{static_cast<int16_t>(column.GetValue())},
                  Y{static_cast<int16_t>(row.GetValue())}};
  matrix.SetDot(dot, lit.GetValue() == 1);
  return Error::kOk;
}

// The commands that set a number: intensity=0..15, speed=MILLISECONDS and
// space=COLUMNS.
Status Command::ExecuteSetting(Matrix& matrix, Interval& shift_interval,
                               uint_fast8_t value) const {
  Status status{Error::kOk};

  if (IsName(PSTR("intensity"))) {
    Result<uint16_t> const number{
        ConvertToNumber(value, max7219::kIntensityMaxValue)};
    if (!number.IsOk()) {
      return number.GetError();
    }
    // ConvertToNumber() held it to the intensity's 15; the status is passed
    // on all the same, rather than dropped, should the matrix refuse it.
    status = matrix.SetIntensity(static_cast<uint8_t>(number.GetValue()));
  } else if (IsName(PSTR("speed"))) {
    Result<uint16_t> const number{ConvertToNumber(value, kMaxInterval)};
    if (!number.IsOk()) {
      return number.GetError();
    }
    shift_interval.SetMs(number.GetValue());
  } else if (IsName(PSTR("space"))) {
    Result<uint16_t> const number{ConvertToNumber(value, kMaxByte)};
    if (!number.IsOk()) {
      return number.GetError();
    }
    // ConvertToNumber() held it to a byte.
    matrix.SetSpaceBetweenChars(static_cast<uint8_t>(number.GetValue()));
  } else {
    return Error::kUnknownCommand;
  }
  return status;
}

/*
 * `picture` is answered with the panel as the viewer sees it, rather than the
 * buffer as wired, so that the answer does not depend on the modules, their
 * type and orientation. The column is on the panel, so GetColumn() cannot fail.
 */
void Command::AnswerPicture(Matrix const& matrix, Print& answer) {
  int16_t const columns{matrix.GetNumberOfColumns()};

  answer.print(F("picture="));
  for (int16_t column{0}; column < columns; column++) {
    uint8_t const value{matrix.GetColumn(X{column}).GetValue().ToInteger()};
    uint8_t const high_nibble{Bit<uint8_t>::ShiftDown(value, kNibbleWidth)};
    uint8_t const low_nibble{Bit<uint8_t>::ReadBitGroup(value, kLowNibble)};
    answer.write(static_cast<uint8_t>(ConvertToHexDigit(high_nibble)));
    answer.write(static_cast<uint8_t>(ConvertToHexDigit(low_nibble)));
  }
  answer.println();
}

/*
 * Converts a decimal number of digits only, at least one, up to `maximum`. It
 * stops counting as soon as the number is past `maximum`, so that a long run of
 * digits cannot overflow into a small number, but reads on to the end all the
 * same, so that "999x" is no number rather than too large.
 */
// FN-16: private; its callers pass a position in the line and a named
// maximum
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
Result<uint16_t> Command::ConvertToNumber(uint_fast8_t text,
                                          uint_fast16_t maximum) const {
  uint32_t value{0};

  if (line_[text] == internal::kNullCharacter) {
    return Error::kNotANumber;
  }
  uint_fast8_t position{text};
  while (line_[position] != internal::kNullCharacter) {
    char const digit{line_[position]};
    if ((digit < '0') || (digit > '9')) {
      return Error::kNotANumber;
    }
    if (value <= maximum) {
      value = (value * kDecimalBase) + static_cast<uint32_t>(digit - '0');
    }
    position++;
  }
  if (value > maximum) {
    return Error::kOutOfRange;
  }
  return static_cast<uint16_t>(value);
}

}  // namespace max_matrix
