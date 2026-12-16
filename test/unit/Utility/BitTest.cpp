// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// Bit: the bits of an unsigned integer, read and written by static functions,
// the one place for bitwise operators (coding-style.md H-9).

#include "Utility/Bit.h"

#include <gtest/gtest.h>

#include <cstdint>

#include "test/support/fixtures/unit/Utility/BitFixture.h"

namespace max_matrix {
namespace {

/*!
 * Test that the mask of a position is made for the lowest and the highest bit,
 * of the widest type as well.
 */
TEST(BitTest, MakesTheMaskOfAPosition) {
  static_assert(Bits::ToMask(0) == 0x01u, "made when compiling");

  EXPECT_EQ(Bits::ToMask(3), 0x08u);
  EXPECT_EQ(Bits::ToMask(7), 0x80u);
  EXPECT_EQ(WordBits::ToMask(31), 0x80000000u);
}

/*!
 * Test that two values combine into the bits of both, for values apart and for
 * one combined with itself.
 */
TEST(BitTest, CombinesTwoValues) {
  static_assert(Bits::Combine(0x0Fu, 0x30u) == 0x3Fu, "made when compiling");

  EXPECT_EQ(Bits::Combine(0x81u, 0x81u), 0x81u);
}

/*!
 * Test that a bit is read as it is, a bit dark among lit ones as well, and the
 * highest of each type.
 */
TEST(BitTest, ReadsABit) {
  static_assert(Bits::ReadBit(0x08u, 3), "made when compiling");

  EXPECT_FALSE(Bits::ReadBit(0xF7u, 3));
  EXPECT_TRUE(Bits::ReadBit(0x80u, 7));
  EXPECT_TRUE(WordBits::ReadBit(0x80000000u, 31));
}

/*!
 * Test that a bit is written either way, each value over each, so that writing
 * a bit as it is changes nothing.
 */
TEST(BitTest, WritesABitEitherWay) {
  static_assert(Bits::WriteBit(0x00u, 2, true) == 0x04u, "made when compiling");

  EXPECT_EQ(Bits::WriteBit(0xFFu, 2, false), 0xFBu);
  EXPECT_EQ(Bits::WriteBit(0x04u, 2, true), 0x04u);
  EXPECT_EQ(Bits::WriteBit(0x00u, 2, false), 0x00u);
}

/*!
 * Test that a group is read in place, of the lower and of the upper half,
 * which stays in the upper half.
 */
TEST(BitTest, ReadsAGroupInPlace) {
  static_assert(Bits::ReadBitGroup(0xA5u, 0x0Fu) == 0x05u,
                "made when compiling");

  EXPECT_EQ(Bits::ReadBitGroup(0xA5u, 0xF0u), 0xA0u);
}

/*!
 * Test that a group is read shifted down from its position, with a mask that
 * is that of the field at bit 0.
 */
TEST(BitTest, ReadsAGroupShiftedDownFromItsPosition) {
  static_assert(Bits::ReadBitGroup(0xD5u, 0x07u, 4) == 0x05u,
                "made when compiling");

  // A field of three bits at bit 4, as a datasheet writes it
  EXPECT_EQ(Bits::ReadBitGroup(0xD5u, 0x07u, 4), 0x05u);
  EXPECT_EQ(WordBits::ReadBitGroup(0x12345678u, 0xFFu, 24), 0x12u);
}

/*!
 * Test that the bits of a mask are toggled, for a mask of every bit, of none,
 * and of each bit that is set.
 */
TEST(BitTest, TogglesTheBitsOfAMask) {
  static_assert(Bits::ToggleBits(0xF0u, 0xFFu) == 0x0Fu, "made when compiling");

  EXPECT_EQ(Bits::ToggleBits(0xA5u, 0x00u), 0xA5u);
  EXPECT_EQ(Bits::ToggleBits(0xA5u, 0xA5u), 0x00u);
}

/*!
 * Test that every bit is inverted within the type: ~ of a uint8_t is a
 * negative int; the result is cut back to the byte.
 */
TEST(BitTest, InvertsEveryBit) {
  static_assert(Bits::Invert(0x0Fu) == 0xF0u, "made when compiling");

  EXPECT_EQ(Bits::Invert(0x00u), 0xFFu);
  EXPECT_EQ(WordBits::Invert(0u), 0xFFFFFFFFu);
}

/*!
 * Test that a shift up stays within the type: a uint8_t shifted as an int
 * would have a sign; the bits beyond the byte fall out.
 */
TEST(BitTest, ShiftsUp) {
  static_assert(Bits::ShiftUp(0x81u, 1) == 0x02u, "made when compiling");

  EXPECT_EQ(Bits::ShiftUp(0xFFu, 7), 0x80u);
  EXPECT_EQ(WordBits::ShiftUp(0xFFu, 24), 0xFF000000u);
}

/*!
 * Test that a shift down brings a zero in at the top, with the highest bit set
 * before.
 */
TEST(BitTest, ShiftsDown) {
  static_assert(Bits::ShiftDown(0x81u, 1) == 0x40u, "made when compiling");

  EXPECT_EQ(Bits::ShiftDown(0xFFu, 7), 0x01u);
}

/*!
 * Test that a rotation left brings in at the bottom what falls out at the top.
 */
TEST(BitTest, RotatesLeft) {
  static_assert(WordBits::RotateLeft(0x80000001u, 1) == 0x00000003u,
                "made when compiling");

  EXPECT_EQ(WordBits::RotateLeft(0x12345678u, 8), 0x34567812u);
  EXPECT_EQ(WordBits::RotateLeft(0x12345678u, 31), 0x091A2B3Cu);
  EXPECT_EQ(Bits::RotateLeft(0x81u, 4), 0x18u);
}

/*!
 * Test that the bits of a mask are set in a volatile target, and the bits
 * outside the mask stay as they were: a register is volatile, a variable is
 * not, and both take the same functions.
 */
TEST(BitTest, SetsTheBitsOfAVolatileTarget) {
  uint8_t volatile port{0x81u};

  Bits::SetBits(port, 0x18u);

  EXPECT_EQ(port, 0x99u);
}

/*!
 * Test that the bits of a mask are cleared in a volatile target, with a mask
 * that takes a bit of each half, and the others stay.
 */
TEST(BitTest, ClearsTheBitsOfAVolatileTarget) {
  uint8_t volatile port{0x99u};

  Bits::ClearBits(port, 0x81u);

  EXPECT_EQ(port, 0x18u);
}

/*!
 * Test that the bits of a mask are set in a target of the widest type, with a
 * bit in its upper half.
 */
TEST(BitTest, SetsTheBitsOfATarget) {
  uint32_t flags{0x0000FF00u};

  WordBits::SetBits(flags, 0x00010001u);

  EXPECT_EQ(flags, 0x0001FF01u);
}

/*!
 * Test that the bits of a mask are cleared in a target of the widest type, for
 * only a part of the bits that are set.
 */
TEST(BitTest, ClearsTheBitsOfATarget) {
  uint32_t flags{0x0001FF01u};

  WordBits::ClearBits(flags, 0x0000F000u);

  EXPECT_EQ(flags, 0x00010F01u);
}

}  // namespace
}  // namespace max_matrix
