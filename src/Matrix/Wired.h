// Copyright 2020 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief The matrix as it is wired.
 *
 * The matrix buffer and what sends it: columns as the MAX7219 drive them,
 * without any orientation. Writing only changes the buffer; Send() brings the
 * changes to the chain.
 */

#ifndef MAXMATRIX_SRC_MATRIX_WIRED_H_
#define MAXMATRIX_SRC_MATRIX_WIRED_H_

#include <stdint.h>

#include "Arduino.h"
#include "Max7219/Chain.h"
#include "MaxMatrixAttributes.h"
#include "MaxMatrixConfig.h"
#include "MaxMatrixStandardTypes.h"
#include "Utility/Byte.h"
#include "Utility/span.h"
#if (MAXMATRIX_USE_SPI == STD_ON)
#include "SPI.h"
#endif

namespace max_matrix {
namespace internal {

/*!
 * \brief The matrix as it is wired: the buffer of what the LEDs show, and what
 *        of it changed.
 *
 * The buffer mirrors the LEDs, one byte per column, columns of all modules in a
 * row, module 0 first. Drawing only changes the buffer; Send() brings what
 * changed to the chain.
 */
class Wired {
 public:
  /*!
   * \brief Makes the matrix of the chain at these pins, and empties its buffer.
   *
   * \param[in] data_in_pin The pin DIN of the chain is connected to.
   * \param[in] chip_select_pin The pin CS of the chain is connected to.
   * \param[in] clock_pin The pin CLK of the chain is connected to.
   * \param[out] buffer The buffer, `BufferSize()` of the modules in the chain,
   *                    1 to `kMaxNumberOfModules`.
   * \pre `buffer` lives as long as the matrix; otherwise the matrix writes
   *      memory that is no longer the buffer, which is undefined.
   */
  Wired(DataInPin data_in_pin, ChipSelectPin chip_select_pin,
        ClockPin clock_pin, span<Byte> buffer);

#if (MAXMATRIX_USE_SPI == STD_ON)
  /*!
   * \brief Makes the matrix of the chain on this bus and at this pin CS, and
   *        empties its buffer.
   *
   * \param[in] spi The bus DIN and CLK of the chain are connected to.
   * \param[in] chip_select_pin The pin CS of the chain is connected to.
   * \param[out] buffer The buffer, `BufferSize()` of the modules in the chain,
   *                    1 to `kMaxNumberOfModules`.
   * \pre `spi` and `buffer` live as long as the matrix; otherwise the matrix
   *      writes memory that is no longer the buffer, which is undefined.
   */
  Wired(SPIClass& spi, ChipSelectPin chip_select_pin, span<Byte> buffer);
#endif

  /*! \brief Returns the chain the matrix sends to. */
  Chain& GetChain() & { return chain_; }

  /*! \copydoc GetChain() & */
  MAXMATRIX_NODISCARD Chain const& GetChain() const& { return chain_; }

  /*! \brief Deleted, as a reference into a temporary would dangle (C-16). */
  MAXMATRIX_NODISCARD Chain const& GetChain() const&& = delete;

  /*! \brief Returns the columns of the chain, eight per module. */
  MAXMATRIX_NODISCARD uint8_t GetNumberOfColumns() const {
    return static_cast<uint8_t>(matrix_buffer_.size());
  }

  /*! \brief Returns the modules in the chain, one per eight bytes of buffer. */
  MAXMATRIX_NODISCARD uint8_t GetNumberOfModules() const {
    // From the columns, a byte, rather than the size of the buffer, which the
    // Uno would shift as 16 bits.
    return static_cast<uint8_t>(GetNumberOfColumns() / kColumnNumberOfModule);
  }

  /*!
   * \brief Returns whether the buffer is that of a chain: 1 to
   *        `kMaxNumberOfModules` modules, eight bytes each.
   */
  MAXMATRIX_NODISCARD bool HoldsAChain() const;

  /*!
   * \brief Returns a column of the buffer, unchecked.
   *
   * For Panel, whose coordinates are checked and mapped already.
   *
   * \param[in] column The column in the buffer.
   */
  MAXMATRIX_NODISCARD Byte GetColumn(uint_fast8_t column) const {
    return matrix_buffer_[column];
  }

  /*!
   * \brief Sets one bit of the buffer.
   *
   * Send() brings the change to the chain. The column is marked as changed only
   * when its value changes, so that drawing what is shown already sends
   * nothing.
   *
   * \param[in] column The column in the buffer.
   * \param[in] bit The bit in the column, the row as wired.
   * \param[in] value True for a lit LED.
   * \pre `column` lies within the buffer and `bit` within a byte: Panel has
   *      checked and mapped them.
   */
  void StoreBit(uint_fast8_t column, uint8_t bit, bool value);

  /*!
   * \brief Turns every LED off in the buffer, and marks every column as
   *        changed.
   *
   * Even a column that was empty already is marked: after power-up the
   * registers of the MAX7219 hold anything, and Matrix::Init() clears them
   * this way.
   */
  void Clear();

  /*!
   * \brief Sends what has changed.
   *
   * Every changed column of a module goes out in one frame for all modules;
   * nothing goes out when nothing has changed.
   */
  void Send();

 private:
  Chain chain_;
  // The sketch's, BufferSize() of the chain's modules long, which says how
  // many modules the chain has; MatrixOf brings one.
  span<Byte> matrix_buffer_;
  /*
   * A frame carries one register of every module, so the same column of all
   * modules goes out in one frame. The buffer therefore keeps which columns of
   * a module have changed, one bit each, and Send() needs one frame per changed
   * column: eight at most for a whole picture, however many calls drew it.
   */
  Byte changed_columns_{};
};

}  // namespace internal
}  // namespace max_matrix

#endif  // MAXMATRIX_SRC_MATRIX_WIRED_H_
