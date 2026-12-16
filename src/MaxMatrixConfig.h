// Copyright 2020 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief Configuration of the MaxMatrix library.
 *
 * The parameters every part of the library builds on: the size of the chain and
 * how it is driven.
 */

#ifndef MAXMATRIX_SRC_MAXMATRIXCONFIG_H_
#define MAXMATRIX_SRC_MAXMATRIXCONFIG_H_

// Not Arduino.h: the control program on the host reads the sizes of a module
// too, without the core.
#include <stddef.h>
#include <stdint.h>

/*
 * The configuration. Each parameter can be given on the compiler command line
 * instead, which is how the tests build both the bit banging and the SPI
 * variant. The Arduino IDE does not pass a sketch's defines to a library, so
 * for a sketch they are changed here.
 */

/*!
 * \brief `1` sends through the hardware SPI, whose pins are fixed; `0` bit
 *        bangs on any three pins. Any other value fails when compiling.
 */
#ifndef MAXMATRIX_USE_SPI
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): T-6, T-27, #if reads it
#define MAXMATRIX_USE_SPI 0
#endif

/*!
 * \brief `1` writes the pins through their port registers, four times as fast
 *        as digitalWrite() on the AVR, and the default there; `0` through
 *        digitalWrite(), which every core has, and the default on every other
 *        board. Any other value fails when compiling.
 */
#ifndef MAXMATRIX_USE_PORT_REGISTERS
#ifdef ARDUINO_ARCH_AVR
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): T-6, T-27, #if reads it
#define MAXMATRIX_USE_PORT_REGISTERS 1
#else
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): T-6, T-27, #if reads it
#define MAXMATRIX_USE_PORT_REGISTERS 0
#endif
#endif

/*!
 * \brief The SPI clock in Hz; the MAX7219 takes 10 MHz at most, and a value
 *        beyond fails when compiling.
 */
#ifndef MAXMATRIX_SPI_CLOCK_SPEED
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): T-6, a sketch sets it
#define MAXMATRIX_SPI_CLOCK_SPEED 10000000
#endif

/*!
 * \brief The empty columns between two chars of a text, until
 *        Matrix::SetSpaceBetweenChars(), 0 to 255; a value beyond fails when
 *        compiling.
 */
#ifndef MAXMATRIX_SPACE_BETWEEN_CHARS_INIT_VALUE
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): T-6, a sketch sets it
#define MAXMATRIX_SPACE_BETWEEN_CHARS_INIT_VALUE 1
#endif

/*!
 * \brief The intensity Matrix::Init() sets, 0 to 15; a value beyond fails when
 *        compiling.
 */
#ifndef MAXMATRIX_INTENSITY_INIT_VALUE
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): T-6, a sketch sets it
#define MAXMATRIX_INTENSITY_INIT_VALUE 5
#endif

/*!
 * \brief The chars of a line Command takes; it costs twice as many bytes of
 *        RAM.
 */
#ifndef MAXMATRIX_COMMAND_LINE_LENGTH
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): T-6, a sketch sets it
#define MAXMATRIX_COMMAND_LINE_LENGTH 64
#endif

/*
 * 1 reports every error to ReportError(), see MaxMatrixError.h.
 * Not a Doxygen block: the Doxyfile sets it, so that the report is in the
 * reference, and the README's table has it.
 */
#ifndef MAXMATRIX_DEV_ERROR_DETECT
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): T-6, T-27, #if reads it
#define MAXMATRIX_DEV_ERROR_DETECT 0
#endif

/*
 * E-2: a switch is 1 or 0 (T-27), and any other value is refused here rather
 * than taken by #if as it comes. A STD_ON or STD_OFF of before, names no longer
 * defined, stops here as well: #if read them as 0 and switched off unseen.
 */
static_assert((MAXMATRIX_USE_SPI == 1) || (MAXMATRIX_USE_SPI == 0),
              "MAXMATRIX_USE_SPI is 1 or 0");
static_assert((MAXMATRIX_USE_PORT_REGISTERS == 1) ||
                  (MAXMATRIX_USE_PORT_REGISTERS == 0),
              "MAXMATRIX_USE_PORT_REGISTERS is 1 or 0");
static_assert((MAXMATRIX_DEV_ERROR_DETECT == 1) ||
                  (MAXMATRIX_DEV_ERROR_DETECT == 0),
              "MAXMATRIX_DEV_ERROR_DETECT is 1 or 0");

namespace max_matrix {

/*! \brief The columns of one module. */
constexpr uint8_t kColumnNumberOfModule{8};

/*! \brief The rows of one module, and of the matrix. */
constexpr uint8_t kRowNumberOfModule{8};

/*!
 * \brief The most modules a chain may have: a column is counted in a byte
 *        throughout, as an index into the buffer and in every loop over the
 *        columns.
 */
constexpr uint8_t kMaxNumberOfModules{31};

/*!
 * \brief The bytes of the buffer of a chain, one per column.
 *
 * \param[in] modules The modules of the chain.
 * \return The size of its buffer in bytes.
 */
constexpr size_t BufferSize(size_t modules) {
  return modules * kColumnNumberOfModule;
}

}  // namespace max_matrix

#endif  // MAXMATRIX_SRC_MAXMATRIXCONFIG_H_
