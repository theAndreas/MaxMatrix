// Copyright 2020 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief Why a call did not do what it was asked.
 *
 * The text of every error, for a sketch that prints it.
 */

#include "MaxMatrixError.h"

#include <stdint.h>

#include "MaxMatrixPgmspace.h"
#include "Utility/array.h"

namespace max_matrix {

/*
 * The texts and the table of them lie in flash. A switch that returned F("...")
 * for each error was turned by avr-gcc into a table of pointers in .rodata,
 * which the Uno copies into RAM: 14 bytes for seven errors.
 */
static char const kErrorTextOk[] PROGMEM = "ok";
static char const kErrorTextOutOfRange[] PROGMEM = "out of range";
static char const kErrorTextUnknownChar[] PROGMEM = "unknown char";
static char const kErrorTextNoText[] PROGMEM = "no text";
static char const kErrorTextNotANumber[] PROGMEM = "not a number";
static char const kErrorTextUnknownCommand[] PROGMEM = "unknown command";
static char const kErrorTextLineTooLong[] PROGMEM = "line too long";
static char const kErrorTextNotAFont[] PROGMEM = "not a font";
static char const kErrorTextNotSetUp[] PROGMEM = "not set up";
static char const kErrorTextUnknownError[] PROGMEM = "unknown error";

/* in the order of Error */
static constexpr auto kErrorTexts PROGMEM{make_array<char const*>(
    kErrorTextOk, kErrorTextOutOfRange, kErrorTextUnknownChar, kErrorTextNoText,
    kErrorTextNotANumber, kErrorTextUnknownCommand, kErrorTextLineTooLong,
    kErrorTextNotAFont, kErrorTextNotSetUp)};

static_assert(kErrorTexts.size() ==
                  (static_cast<uint8_t>(Error::kNotSetUp) + 1),
              "every error needs a text");

__FlashStringHelper const* Status::GetErrorText() const {
  char const* text{kErrorTextUnknownError};
  auto const index{static_cast<uint_fast8_t>(error_)};

  if (index < kErrorTexts.size()) {
    text = static_cast<char const*>(pgm_read_ptr(&kErrorTexts[index]));
  }
  // AVR-1: a text in flash is handed on as F() of the core makes one
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  return reinterpret_cast<__FlashStringHelper const*>(text);
}

}  // namespace max_matrix
