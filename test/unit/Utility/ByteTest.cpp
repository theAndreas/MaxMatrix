// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* Byte: a byte of raw data, which takes only bitwise operators and is a
 * number only through ToInteger(). */

#include "Utility/Byte.h"

#include <gtest/gtest.h>

namespace max_matrix {
namespace {

// The least and the greatest value, and one between.
TEST(ByteTest, HoldsTheValueItIsMadeOf) {
  static_assert(Byte{0xA5}.ToInteger() == 0xA5, "made when compiling");

  EXPECT_EQ(Byte{0x00}.ToInteger(), 0x00);
  EXPECT_EQ(Byte{0xFF}.ToInteger(), 0xFF);
}

// With empty braces; without them it is left as it is, as std::byte.
TEST(ByteTest, IsZeroWhenMadeWithoutAValue) {
  static_assert(Byte{}.ToInteger() == 0, "made when compiling");

  Byte const value{};

  EXPECT_EQ(value.ToInteger(), 0);
}

// The same bits, and bits that differ in one.
TEST(ByteTest, IsEqualToAByteOfTheSameBits) {
  static_assert(Byte{0x3C} == Byte{0x3C}, "made when compiling");

  EXPECT_TRUE(Byte{0x3C} == Byte{0x3C});
  EXPECT_FALSE(Byte{0x3C} == Byte{0x3D});
}

// The same two pairs the other way round.
TEST(ByteTest, IsUnequalToAByteOfOtherBits) {
  static_assert(Byte{0x3C} != Byte{0x3D}, "made when compiling");

  EXPECT_TRUE(Byte{0x3C} != Byte{0x3D});
  EXPECT_FALSE(Byte{0x3C} != Byte{0x3C});
}

// Two values that share two bits.
TEST(ByteTest, AndKeepsTheBitsBothHave) {
  static_assert((Byte{0xF0} & Byte{0x3C}) == Byte{0x30}, "made when compiling");

  EXPECT_EQ(Byte{0xF0} & Byte{0x3C}, Byte{0x30});
}

// Two values that share none.
TEST(ByteTest, OrKeepsTheBitsEitherHas) {
  static_assert((Byte{0xF0} | Byte{0x0C}) == Byte{0xFC}, "made when compiling");

  EXPECT_EQ(Byte{0xF0} | Byte{0x0C}, Byte{0xFC});
}

// ~ works on an int, whose bits above the byte have to go.
TEST(ByteTest, NotTurnsEveryBit) {
  static_assert(~Byte{0xF0} == Byte{0x0F}, "made when compiling");

  EXPECT_EQ(~Byte{0xF0}, Byte{0x0F});
  EXPECT_EQ(~Byte{0x00}, Byte{0xFF});
}

// By one, by as far as a byte goes, and not at all.
TEST(ByteTest, ShiftsLeftWithTheTopBitOut) {
  static_assert((Byte{0x81} << 1u) == Byte{0x02}, "made when compiling");

  EXPECT_EQ(Byte{0x81} << 1u, Byte{0x02});
  EXPECT_EQ(Byte{0x01} << 7u, Byte{0x80});
  EXPECT_EQ(Byte{0xFF} << 0u, Byte{0xFF});
}

// By one, and by as far as a byte goes.
TEST(ByteTest, ShiftsRightWithTheBottomBitOut) {
  static_assert((Byte{0x81} >> 1u) == Byte{0x40}, "made when compiling");

  EXPECT_EQ(Byte{0x81} >> 1u, Byte{0x40});
  EXPECT_EQ(Byte{0x80} >> 7u, Byte{0x01});
}

// The lowest and the highest bit, set alone and dark alone.
TEST(ByteTest, ReadsEachBit) {
  static_assert(ReadBit(Byte{0x80}, 7), "made when compiling");

  EXPECT_TRUE(ReadBit(Byte{0x01}, 0));
  EXPECT_FALSE(ReadBit(Byte{0xFE}, 0));
  EXPECT_TRUE(ReadBit(Byte{0x80}, 7));
  EXPECT_FALSE(ReadBit(Byte{0x7F}, 7));
}

// The lowest and the highest bit of an empty byte.
TEST(ByteTest, WriteBitSetsOneBit) {
  static_assert(WriteBit(Byte{0x00}, 7, true) == Byte{0x80},
                "made when compiling");

  EXPECT_EQ(WriteBit(Byte{0x00}, 0, true), Byte{0x01});
  EXPECT_EQ(WriteBit(Byte{0x00}, 7, true), Byte{0x80});
}

// The lowest and the highest bit of a full byte.
TEST(ByteTest, WriteBitClearsOneBit) {
  static_assert(WriteBit(Byte{0xFF}, 0, false) == Byte{0xFE},
                "made when compiling");

  EXPECT_EQ(WriteBit(Byte{0xFF}, 0, false), Byte{0xFE});
  EXPECT_EQ(WriteBit(Byte{0xFF}, 7, false), Byte{0x7F});
}

// A bit that is set and one that is not.
TEST(ByteTest, WriteBitOfTheValueItHasChangesNothing) {
  EXPECT_EQ(WriteBit(Byte{0x5A}, 1, true), Byte{0x5A});
  EXPECT_EQ(WriteBit(Byte{0x5A}, 0, false), Byte{0x5A});
}

}  // namespace
}  // namespace max_matrix
