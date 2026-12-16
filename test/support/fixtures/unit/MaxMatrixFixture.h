// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The fixtures of MaxMatrixTest.cpp: a matrix before its Init(), a char that
// shifts in, and chains of other lengths.
#ifndef MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MAXMATRIXFIXTURE_H_
#define MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MAXMATRIXFIXTURE_H_

#include <gtest/gtest.h>
#include <stdint.h>

#include <string>
#include <tuple>
#include <vector>

#include "Arduino.h"
#include "MaxMatrixAttributes.h"
#include "test/support/MaxMatrixTestSupport.h"

namespace max_matrix {

// A matrix on the fixture's pins that no Init() has set up yet
class MatrixBeforeInitTest : public ::testing::Test {
 protected:
  array<Byte, BufferSize(kNumberOfModules)> buffer_{};
  Matrix matrix_{DataInPin{kDataInPin}, ChipSelectPin{kChipSelectPin},
                 ClockPin{kClockPin}, buffer_};

  void SetUp() override {
    mock::Reset(kDataInPin, kChipSelectPin, kClockPin, kNumberOfModules);
  }
};

/*
 * A char shifting in. Its tests tell the steps of it by the three columns at
 * the right edge of the panel, where '#' brings 0x14, 0x3E and 0x14, one per
 * step. Up to three steps, each leaves the edge another picture.
 */
class ShiftStepTest : public MaxMatrixTest {
 protected:
  void SetUp() override {
    MaxMatrixTest::SetUp();
    ASSERT_EQ(matrix_.SetCharWithShift('#').GetError(), Error::kOk);
  }
};

/*
 * Chains of other lengths than the examples', in every orientation: one module,
 * which is a pair of itself when the orientation changes, three, with one
 * module in the middle, and six. The buffer is the test's, filled with a
 * pattern that the matrix has to empty. A parameter starts with the length of
 * the chain and the mapping it is set to.
 */
template <typename Parameter>
class ChainFixture : public ::testing::TestWithParam<Parameter> {
 protected:
  uint8_t number_of_modules_{std::get<0>(this->GetParam())};
  uint8_t number_of_columns_{
      static_cast<uint8_t>(number_of_modules_ * kColumnNumberOfModule)};
  // A count and a value take parentheses, as braces name a vector's elements,
  // and a member's initializer has parentheses only after =
  std::vector<Byte> buffer_ =
      std::vector<Byte>(BufferSize(number_of_modules_), Byte{0xAA});
  Matrix matrix_{DataInPin{kDataInPin}, ChipSelectPin{kChipSelectPin},
                 ClockPin{kClockPin},
                 span<Byte>{buffer_.data(), buffer_.size()}};

  void SetUp() override {
    mock::Reset(kDataInPin, kChipSelectPin, kClockPin, number_of_modules_);
    reports.clear();
    ASSERT_EQ(matrix_.Init().GetError(), Error::kOk);
    matrix_.SetMatrixOrientation(std::get<1>(this->GetParam()));
    matrix_.SetModuleType(std::get<2>(this->GetParam()));
  }

  // As in MaxMatrixTest: the LEDs show the buffer, and every bit went out
  // within a frame
  void TearDown() override {
    EXPECT_EQ(Display(), Bytes({buffer_.data(), buffer_.size()}))
        << "display differs from the buffer";
    EXPECT_EQ(mock::errors, 0);
  }

  MAXMATRIX_NODISCARD std::vector<std::string> Pattern() const {
    return Picture(::Pattern, number_of_columns_);
  }

  // A picture of one lit dot
  MAXMATRIX_NODISCARD std::vector<std::string> OneDot(int16_t dot_x,
                                                      int16_t dot_y) const {
    return Picture(
        [dot_x, dot_y](int16_t x, int16_t y) {
          return (x == dot_x) && (y == dot_y);
        },
        number_of_columns_);
  }

  MAXMATRIX_NODISCARD std::vector<std::string> Dark() const {
    return Picture([](int16_t, int16_t) { return false; }, number_of_columns_);
  }
};

/*
 * Of the mapping, only the matrix orientation reckons with the length of the
 * chain, as it turns the whole panel; a module type works within a module, and
 * PanelMappingTest tries every one. So the behaviours run on one module
 * type, and only a change of the mapping, which works on a pair of modules at a
 * time, on every one.
 */
using ChainParameter = std::tuple<uint8_t, MatrixOrientation, ModuleType>;
using ChainLengthTest = ChainFixture<ChainParameter>;

inline std::string ChainName(
    ::testing::TestParamInfo<ChainParameter> const& info) {
  return std::to_string(std::get<0>(info.param)) + "modules_matrix" +
         MappingName(std::get<1>(info.param), std::get<2>(info.param));
}

// A row of the whole panel takes one byte per module; an array longer than the
// chain is taken up to the chain
array<Byte, 6> const kRowValues{
    {Byte{0x81}, Byte{0x42}, Byte{0x24}, Byte{0x18}, Byte{0xF0}, Byte{0x0F}}};

// Chains of more than one module, for what a row of one byte does there
class LongChainTest : public ChainLengthTest {};

/*
 * A buffer that is no chain of 1 to kMaxNumberOfModules modules: more than 255
 * bytes wrapped the count of the columns, a length that is no multiple of eight
 * left columns no module has, and none was a chain of no module
 */
struct BufferCase {
  char const* name;
  size_t length;
};

class MatrixBufferTest : public ::testing::TestWithParam<BufferCase> {};

inline std::string BufferCaseName(
    ::testing::TestParamInfo<BufferCase> const& info) {
  return info.param.name;
}

class OneModuleChainTest : public ChainLengthTest {};

// The mapping changes a pair of modules at a time, m and n - 1 - m; the picture
// has to stay for every pair, from every mapping to every other
using MappingChange = std::tuple<uint8_t, MatrixOrientation, ModuleType,
                                 MatrixOrientation, ModuleType>;

using MappingChangeTest = ChainFixture<MappingChange>;

inline std::string MappingChangeName(
    ::testing::TestParamInfo<MappingChange> const& info) {
  return std::to_string(std::get<0>(info.param)) + "modules_from_" +
         MappingName(std::get<1>(info.param), std::get<2>(info.param)) +
         "_to_" + MappingName(std::get<3>(info.param), std::get<4>(info.param));
}

}  // namespace max_matrix

#endif  // MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MAXMATRIXFIXTURE_H_
