// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* The fixtures of PanelTest.cpp: the panel in every mapping, what lies off it,
 * and rectangles. */
#ifndef MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MATRIX_PANELFIXTURE_H_
#define MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MATRIX_PANELFIXTURE_H_

#include <avr/pgmspace.h>
#include <gtest/gtest.h>
#include <stddef.h>
#include <stdint.h>

#include <algorithm>
#include <array>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "test/support/MaxMatrixTestSupport.h"

namespace max_matrix {

/* a picture in flash, a column per byte, for DrawBitmap() */
constexpr auto kBitmap PROGMEM{
    make_array<uint8_t>(0x01, 0x82, 0xFF, 0x00, 0x3C)};

/* The tests on the fixture take the name of the file, as TS-7 asks. */
class PanelTest : public MaxMatrixTest {};

/* The panel in every mapping. */
class PanelMappingTest : public MaxMatrixMappingTest {};

/* the dots lit, and every other dark */
inline std::vector<std::string> Dots(std::vector<Point> const& dots) {
  return Picture([&dots](int16_t x, int16_t y) {
    return std::any_of(dots.begin(), dots.end(), [x, y](Point const& dot) {
      return (dot.x.number == x) && (dot.y.number == y);
    });
  });
}

/* a row of the whole panel, a byte per module: A5, 99, DD and 11 differ in
 * every module, so that a row that reached module 0 alone shows */
constexpr PanelRow kRow{{Byte{0xA5}, Byte{0x99}, Byte{0xDD}, Byte{0x11}}};

/* shifts each of `columns` in at the right and returns what came out at the
 * left, in their order */
inline std::vector<uint8_t> ShiftInAtTheRight(
    Matrix& matrix, std::vector<uint8_t> const& columns) {
  std::vector<uint8_t> out;
  out.reserve(columns.size());
  for (uint8_t const column : columns) {
    out.push_back(matrix.ShiftLeft(Byte{column}).ToInteger());
  }
  return out;
}

/* Columns fed one by one make a band longer than the panel, and come out at the
 * other edge in the order they went in: what a sketch passes on to a second
 * matrix. The band is 32 columns, 01 to 20, and three more. */
std::vector<uint8_t> const kBand{
    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B,
    0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16,
    0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20};

/* Drawing off the panel leaves the panel as it was, sends nothing and reports
 * nothing; column 8 of module 0 used to be checked against the panel alone,
 * which would have drawn it on module 1. */
struct OffPanel {
  char const* name;
  void (*draw)(Matrix&);
};

constexpr std::array<OffPanel, 12> kOffPanel{{
    {"SetDotLeft", [](Matrix& m) { m.SetDot(Point{X{-1}, Y{0}}, true); }},
    {"SetDotRight", [](Matrix& m) { m.SetDot(Point{X{32}, Y{0}}, true); }},
    {"SetDotAbove", [](Matrix& m) { m.SetDot(Point{X{0}, Y{-1}}, true); }},
    {"SetDotBelow", [](Matrix& m) { m.SetDot(Point{X{0}, Y{8}}, true); }},
    {"SetColumnLeft", [](Matrix& m) { m.SetColumn(X{-1}, Byte{0xFF}); }},
    {"SetColumnRight", [](Matrix& m) { m.SetColumn(X{32}, Byte{0xFF}); }},
    {"SetColumnOfNoModule",
     [](Matrix& m) { m.SetColumn(Module{4}, 0, Byte{0xFF}); }},
    {"SetColumnOffItsModule",
     [](Matrix& m) { m.SetColumn(Module{0}, 8, Byte{0xFF}); }},
    {"SetRowAbove", [](Matrix& m) { m.SetRow(Y{-1}, kRow); }},
    {"SetRowBelow", [](Matrix& m) { m.SetRow(Y{8}, kRow); }},
    {"SetRowOfNoModule", [](Matrix& m) { m.SetRow(Module{4}, 0, Byte{0xFF}); }},
    {"SetRowOffItsModule",
     [](Matrix& m) { m.SetRow(Module{0}, 8, Byte{0xFF}); }},
}};

class OffPanelTest : public PanelTest,
                     public ::testing::WithParamInterface<OffPanel> {};

/* a rectangle by its sides */
struct Rectangle {
  char const* name;
  int16_t left, top, right, bottom;
};

/* A rectangle on the panel, one partly off it, one of a column, a row or a
 * dot, and one as large as an int16_t allows. Each is checked against what it
 * is rather than a picture written down: the dots between its sides, or on
 * them. */
constexpr std::array<Rectangle, 9> kRectangles{{
    {"OnThePanel", 2, 1, 6, 4},
    {"Column", 10, 0, 10, 7},
    {"Row", 20, 6, 23, 6},
    {"Dot", 12, 4, 12, 4},
    {"OffTheTopLeft", -3, -2, 2, 2},
    {"OffTheBottomRight", 29, 5, 38, 14},
    {"AsLargeAsInt16Allows", -32768, -32768, 32767, 32767},
    {"FromTheCornerToTheEnd", 0, 0, 32767, 32767},
    {"ColumnAtTheEnd", 32767, 0, 32767, 7},
}};

/* which pair of opposite corners a rectangle is given by, in which order */
enum class Corners : uint8_t {
  kTopLeftFirst,
  kBottomRightFirst,
  kTopRightFirst,
  kBottomLeftFirst
};

constexpr std::array<Corners, 4> kCorners{
    {Corners::kTopLeftFirst, Corners::kBottomRightFirst,
     Corners::kTopRightFirst, Corners::kBottomLeftFirst}};

using RectangleParameter = std::tuple<Rectangle, Corners>;

class RectangleTest : public PanelTest,
                      public ::testing::WithParamInterface<RectangleParameter> {
 protected:
  /* the two corners of the rectangle in the order of the parameter */
  static std::pair<Point, Point> GetCorners() {
    Rectangle const& r{std::get<0>(GetParam())};
    Point const top_left{X{r.left}, Y{r.top}};
    Point const bottom_right{X{r.right}, Y{r.bottom}};
    Point const top_right{X{r.right}, Y{r.top}};
    Point const bottom_left{X{r.left}, Y{r.bottom}};
    std::array<std::pair<Point, Point>, 4> const pairs{{
        {top_left, bottom_right},
        {bottom_right, top_left},
        {top_right, bottom_left},
        {bottom_left, top_right},
    }};
    return pairs[static_cast<size_t>(std::get<1>(GetParam()))];
  }

  /* whether a dot lies between the sides of the rectangle */
  static bool Inside(int16_t x, int16_t y) {
    Rectangle const& r{std::get<0>(GetParam())};
    return (x >= r.left) && (x <= r.right) && (y >= r.top) && (y <= r.bottom);
  }

  /* whether a dot lies on a side of the rectangle */
  static bool OnASide(int16_t x, int16_t y) {
    Rectangle const& r{std::get<0>(GetParam())};
    bool const on_a_side{(x == r.left) || (x == r.right) || (y == r.top) ||
                         (y == r.bottom)};
    return Inside(x, y) && on_a_side;
  }
};

inline std::string RectangleName(
    ::testing::TestParamInfo<RectangleParameter> const& info) {
  std::array<char const*, 4> const corners{
      {"TopLeftFirst", "BottomRightFirst", "TopRightFirst", "BottomLeftFirst"}};
  std::string const name{std::get<0>(info.param).name};
  return name + "_" + corners[static_cast<size_t>(std::get<1>(info.param))];
}

/* whether DrawBitmap() takes a bitmap and then a number, as its width once
 * came after the bitmap */
template <typename Matrix, typename = void>
struct TakesAWidthAfterTheBitmap : std::false_type {};
template <typename Matrix>
struct TakesAWidthAfterTheBitmap<
    Matrix, std::void_t<decltype(std::declval<Matrix&>().DrawBitmap(
                Point{X{0}, Y{0}}, kBitmap, kBitmap.size()))>>
    : std::true_type {};

}  // namespace max_matrix

#endif  // MAXMATRIX_TEST_SUPPORT_FIXTURES_UNIT_MATRIX_PANELFIXTURE_H_
