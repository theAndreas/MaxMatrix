// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The panel as the viewer sees it: every matrix orientation and module type,
// dots, rows, columns and shifts, and the shapes drawn on it.

#include <avr/pgmspace.h>
#include <gtest/gtest.h>
#include <stdint.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "Arduino.h"
#include "Max7219.h"
#include "MaxMatrixAttributes.h"
#include "test/support/MaxMatrixTestSupport.h"
#include "test/support/fixtures/unit/Matrix/PanelFixture.h"

namespace max_matrix {
namespace {

INSTANTIATE_TEST_SUITE_P(
    AllMappings, PanelMappingTest,
    ::testing::Combine(::testing::ValuesIn(kMatrixOrientations),
                       ::testing::ValuesIn(kModuleTypes)),
    MappingPairName);

/*!
 * Test that the top row set across all four modules is read back whole, in
 * every orientation and module type. Bug: the bit position used to run on
 * across modules, so only module 0 got its row.
 */
TEST_P(PanelMappingTest, TopRowRoundTrips) {
  PanelRow read{};
  matrix_.SetRow(Y{0}, kRow);

  ASSERT_EQ(matrix_.GetRow(Y{0}, read).GetError(), Error::kOk);

  EXPECT_EQ(Bytes(read), (std::vector<uint8_t>{0xA5, 0x99, 0xDD, 0x11}));
}

/*!
 * Test that the last row, at the other end of the bits from the top row, is
 * read back whole.
 */
TEST_P(PanelMappingTest, BottomRowRoundTrips) {
  PanelRow read{};
  matrix_.SetRow(Y{7}, kRow);

  ASSERT_EQ(matrix_.GetRow(Y{7}, read).GetError(), Error::kOk);

  EXPECT_EQ(Bytes(read), (std::vector<uint8_t>{0xA5, 0x99, 0xDD, 0x11}));
}

/*!
 * Test that the display follows the buffer during the shift too, not only once
 * the text has left it: seven steps are inside the second char of "Hi".
 */
TEST_P(PanelMappingTest, DisplayFollowsTheShift) {
  ASSERT_EQ(matrix_.SetTextWithShift("Hi").GetError(), Error::kOk);

  ShiftSteps(matrix_, 7);

  EXPECT_EQ(Display(), Bytes(buffer_));
}

INSTANTIATE_TEST_SUITE_P(
    Calls, FrameCountTest,
    ::testing::Combine(::testing::Values(ModuleType::kDr0Cr0Rr1,
                                         ModuleType::kDr1Cr0Rr1),
                       ::testing::ValuesIn(kDrawCalls)),
    FrameCaseName);

/*!
 * Test that each call sends at most eight frames, one for each column of a
 * module.
 */
TEST_P(FrameCountTest, CallSendsAtMostEightFrames) {
  int32_t const frames_before{mock::frames};

  std::get<1>(GetParam()).draw(matrix_);

  EXPECT_LE(mock::frames - frames_before, 8);
}

/*!
 * Test that the seventh step of "Hi" sends at most eight frames: it moves the
 * H, which is whole on the panel, and brings in more of the i.
 */
TEST_P(PanelMappingTest, ShiftStepSendsAtMostEightFrames) {
  ASSERT_EQ(matrix_.SetTextWithShift("Hi").GetError(), Error::kOk);
  ShiftSteps(matrix_, 6);
  int32_t const frames_before{mock::frames};

  matrix_.ShiftStep();

  EXPECT_LE(mock::frames - frames_before, 8);
}

/*!
 * Test that every getter of the picture can be called through a Matrix const&,
 * as what reads the picture changes nothing, so a function handed the matrix
 * only to look at it takes it so (FN-11); the getters were not const. The dot
 * at 3, 2 is 04 in its column and 10 in its row of module 0.
 */
TEST_F(PanelTest, PictureIsReadThroughAConstMatrix) {
  PanelRow row{};
  matrix_.SetDot(Point{X{3}, Y{2}}, true);

  Matrix const& seen{matrix_};

  EXPECT_TRUE(seen.GetDot(Point{X{3}, Y{2}}).GetValue());
  EXPECT_EQ(seen.GetColumn(X{3}).GetValue(), Byte{0x04});
  EXPECT_EQ(seen.GetColumn(Module{0}, 3).GetValue(), Byte{0x04});
  EXPECT_EQ(seen.GetRow(Module{0}, 2).GetValue(), Byte{0x10});
  ASSERT_EQ(seen.GetRow(Y{2}, row).GetError(), Error::kOk);
  EXPECT_EQ(row[0], Byte{0x10});
}

/*!
 * Test that a column of a module is drawn as the column of the panel that many
 * modules in: column 2 of module 1 is column 10, A3 its rows 0, 1, 5 and 7.
 */
TEST_F(PanelTest, ColumnOfAModuleIsAColumnOfThePanel) {
  matrix_.SetColumn(Module{1}, 2, Byte{0xA3});

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       "..........#.....................",
                                       "..........#.....................",
                                       "................................",
                                       "................................",
                                       "................................",
                                       "..........#.....................",
                                       "................................",
                                       "..........#.....................",
                                   }));
}

/*!
 * Test that a column written as column 10 of the panel is read back as column 2
 * of module 1.
 */
TEST_F(PanelTest, ColumnOfAModuleIsReadBack) {
  matrix_.SetColumn(X{10}, Byte{0xA3});

  Result<Byte> const value{matrix_.GetColumn(Module{1}, 2)};

  EXPECT_EQ(value.GetError(), Error::kOk);
  EXPECT_EQ(value.GetValue(), Byte{0xA3});
}

/*!
 * Test that a row is drawn with bit 7 of the byte of each module at its left,
 * in every orientation and module type: 81, 97, AD and C3 are #......#,
 * #..#.###, #.#.##.# and ##....##. Rows and columns are two views of one
 * picture: in orientation 180 SetColumn turned the whole panel while SetRow
 * turned each module.
 */
TEST_P(PanelMappingTest, RowIsDrawnAsTheViewerSeesIt) {
  PanelRow const row{{Byte{0x81}, Byte{0x97}, Byte{0xAD}, Byte{0xC3}}};

  matrix_.SetRow(Y{2}, row);

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       "................................",
                                       "................................",
                                       "#......##..#.####.#.##.###....##",
                                       "................................",
                                       "................................",
                                       "................................",
                                       "................................",
                                       "................................",
                                   }));
}

/*!
 * Test that a column is drawn with its bit 0 at the top: A3 lights rows 0, 1, 5
 * and 7.
 */
TEST_P(PanelMappingTest, ColumnIsDrawnAsTheViewerSeesIt) {
  matrix_.SetColumn(X{5}, Byte{0xA3});

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       ".....#..........................",
                                       ".....#..........................",
                                       "................................",
                                       "................................",
                                       "................................",
                                       ".....#..........................",
                                       "................................",
                                       ".....#..........................",
                                   }));
}

/*!
 * Test that column 5 is read as bit 2 of a row of module 0, as its bit 7 is at
 * the left.
 */
TEST_P(PanelMappingTest, RowOfAModuleCrossingALitColumnHasItsBit) {
  matrix_.SetColumn(X{5}, Byte{0xA3});

  Result<Byte> const value{matrix_.GetRow(Module{0}, 0)};

  EXPECT_EQ(value.GetError(), Error::kOk);
  EXPECT_EQ(value.GetValue(), Byte{0x04});
}

/*!
 * Test that row 2 of module 0, one the column A3 leaves dark, is read as 00.
 */
TEST_P(PanelMappingTest, RowOfAModuleCrossingADarkDotOfAColumnIsDark) {
  matrix_.SetColumn(X{5}, Byte{0xA3});

  Result<Byte> const value{matrix_.GetRow(Module{0}, 2)};

  EXPECT_EQ(value.GetError(), Error::kOk);
  EXPECT_EQ(value.GetValue(), Byte{0x00});
}

INSTANTIATE_TEST_SUITE_P(
    Shifts, ShiftTest,
    ::testing::Combine(::testing::ValuesIn(kMatrixOrientations),
                       ::testing::ValuesIn(kModuleTypes),
                       ::testing::ValuesIn(kShiftCases)),
    ShiftName);

/*!
 * Test that a shift moves the dots at 0, 0, at 5, 3 and at 31, 7 to those its
 * case lists: two dots in corners and one within, so that each edge has a part
 * in it.
 */
TEST_P(ShiftTest, MovesThePicture) {
  matrix_.SetDot(Point{X{0}, Y{0}}, true);
  matrix_.SetDot(Point{X{5}, Y{3}}, true);
  matrix_.SetDot(Point{X{31}, Y{7}}, true);

  std::get<2>(GetParam()).shift(matrix_);

  EXPECT_EQ(ShownPicture(matrix_), Expected());
}

/*
 * A column given to ShiftLeft() or ShiftRight() comes in at the edge the shift
 * leaves, and the one that falls out at the other edge comes back, both bit 0
 * at the top; a literal is a column, not a fill. 5A is rows 1, 3, 4 and 6, A5
 * rows 0, 2, 5 and 7.
 */

/*!
 * Test that ShiftLeft() returns the left column, 5A, which it pushes out.
 */
TEST_P(PanelMappingTest, ShiftLeftGivesTheLeftColumnOut) {
  matrix_.SetColumn(X{0}, Byte{0x5A});

  Byte const out{matrix_.ShiftLeft(Byte{0xA5})};

  EXPECT_EQ(out, Byte{0x5A});
}

/*!
 * Test that ShiftLeft() draws the column given, A5, at the right edge; the dot
 * at 5, 3 shows that the rest of the picture moves as well.
 */
TEST_P(PanelMappingTest, ShiftLeftTakesTheColumnInAtTheRight) {
  matrix_.SetDot(Point{X{5}, Y{3}}, true);

  matrix_.ShiftLeft(Byte{0xA5});

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       "...............................#",
                                       "................................",
                                       "...............................#",
                                       "....#...........................",
                                       "................................",
                                       "...............................#",
                                       "................................",
                                       "...............................#",
                                   }));
}

/*!
 * Test that ShiftRight() returns the right column, 5A, which falls out of the
 * last module.
 */
TEST_P(PanelMappingTest, ShiftRightGivesTheRightColumnOut) {
  matrix_.SetColumn(X{31}, Byte{0x5A});

  Byte const out{matrix_.ShiftRight(Byte{0xA5})};

  EXPECT_EQ(out, Byte{0x5A});
}

/*!
 * Test that ShiftRight() draws the column given, A5, at the left edge, while
 * the dot at 5, 3 moves away from it.
 */
TEST_P(PanelMappingTest, ShiftRightTakesTheColumnInAtTheLeft) {
  matrix_.SetDot(Point{X{5}, Y{3}}, true);

  matrix_.ShiftRight(Byte{0xA5});

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       "#...............................",
                                       "................................",
                                       "#...............................",
                                       "......#.........................",
                                       "................................",
                                       "#...............................",
                                       "................................",
                                       "#...............................",
                                   }));
}

/*!
 * Test that as many columns as the panel has, shifted in at the right, stand in
 * their order, so that the first is at its left edge.
 */
TEST_F(PanelTest, ColumnsShiftedInStandInTheirOrder) {
  ShiftInAtTheRight(matrix_, kBand);

  EXPECT_EQ(LeftEdge(matrix_, 32), kBand);
}

/*!
 * Test that the columns shifted in push 32 dark columns out first, as the panel
 * is dark before.
 */
TEST_F(PanelTest, ColumnsShiftedInPushTheEmptyPanelOut) {
  std::vector<uint8_t> const out{ShiftInAtTheRight(matrix_, kBand)};

  EXPECT_EQ(out, std::vector<uint8_t>(32));
}

/*!
 * Test that three columns more than the panel has push the first three out, 01,
 * 02 and 03, in their order.
 */
TEST_F(PanelTest, ColumnsShiftedOnComeOutInTheirOrder) {
  ShiftInAtTheRight(matrix_, kBand);

  std::vector<uint8_t> const out{
      ShiftInAtTheRight(matrix_, std::vector<uint8_t>{0x21, 0x22, 0x23})};

  EXPECT_EQ(out, (std::vector<uint8_t>{0x01, 0x02, 0x03}));
}

/*!
 * Test that every dot set is read back as it was set, on a pattern with no
 * symmetry a wrong mapping could hide behind.
 */
TEST_P(PanelMappingTest, DotsRoundTrip) {
  DrawPattern(matrix_);

  EXPECT_EQ(ShownPicture(matrix_), Picture(Pattern));
}

/*!
 * Test that each of the four named module types has the name of the model's
 * wiring for it, as the named types have to be the wirings MD_MAX72XX gives
 * those names.
 */
TEST_F(PanelTest, NamedModuleTypesAreTheirWirings) {
  EXPECT_EQ(ModuleTypeName(ModuleType::kFc16), kMax7219WiringFc16.name);
  EXPECT_EQ(ModuleTypeName(ModuleType::kGeneric), kMax7219WiringGeneric.name);
  EXPECT_EQ(ModuleTypeName(ModuleType::kParola), kMax7219WiringParola.name);
  EXPECT_EQ(ModuleTypeName(ModuleType::kIcstation),
            kMax7219WiringIcstation.name);
}

INSTANTIATE_TEST_SUITE_P(Modules, PanelModuleTest,
                         ::testing::Combine(::testing::ValuesIn(kModuleTypes),
                                            ::testing::Bool()),
                         ModuleName);

/*!
 * Test that a dot set at X, Y is lit at X, Y of the panel on the wiring its
 * module type is named after, mounted upside down in orientation 180; the
 * pattern has no symmetry a wrong mapping could hide behind.
 */
TEST_P(PanelModuleTest, DotsAppearWhereTheyAreSet) {
  ModuleType const module_type{std::get<0>(GetParam())};
  bool const upside_down{std::get<1>(GetParam())};
  matrix_.SetMatrixOrientation(upside_down ? MatrixOrientation::k180
                                           : MatrixOrientation::k0);
  matrix_.SetModuleType(module_type);

  DrawPattern(matrix_);

  EXPECT_EQ(LitPicture(kMax7219Wirings[static_cast<uint8_t>(module_type)],
                       upside_down),
            Picture(Pattern));
}

INSTANTIATE_TEST_SUITE_P(Calls, OffPanelTest, ::testing::ValuesIn(kOffPanel),
                         CaseName<OffPanel>);

/*!
 * Test that a call that draws off the panel leaves the display dark; the
 * display, so that a dot drawn on another module shows as well.
 */
TEST_P(OffPanelTest, LeavesThePanelDark) {
  GetParam().draw(matrix_);

  EXPECT_EQ(Display(), std::vector<uint8_t>(kNumberOfColumns));
}

/*!
 * Test that a call that draws off the panel sends no frame, as a frame that
 * changes no LED would still cost its time.
 */
TEST_P(OffPanelTest, SendsNothing) {
  int32_t const frames_before{mock::frames};

  GetParam().draw(matrix_);

  EXPECT_EQ(mock::frames, frames_before);
}

/*!
 * Test that a call that draws off the panel reports no error, as a sprite that
 * moves off the panel is no mistake of the sketch.
 */
TEST_P(OffPanelTest, ReportsNothing) {
  GetParam().draw(matrix_);

  EXPECT_TRUE(reports.empty());
}

/*
 * A char partly off the panel shows the part on it, through either path of
 * SetSprite(): whole columns for a char at the top, single dots for one moved
 * down. The A is 7E 11 11 7E.
 */

/*!
 * Test that an A two columns off the left edge shows its last two columns, 11
 * 7E, at the left edge.
 */
TEST_P(PanelMappingTest, CharOffTheLeftEdgeShowsItsRightColumns) {
  ASSERT_EQ(matrix_.SetChar(Point{X{-2}, Y{0}}, 'A').GetError(), Error::kOk);

  EXPECT_EQ(LeftEdge(matrix_, 3), (std::vector<uint8_t>{0x11, 0x7E, 0x00}));
}

/*!
 * Test that an A at column 30 shows the first two columns of the A, 7E 11, on
 * the panel.
 */
TEST_P(PanelMappingTest, CharOffTheRightEdgeShowsItsLeftColumns) {
  ASSERT_EQ(matrix_.SetChar(Point{X{30}, Y{0}}, 'A').GetError(), Error::kOk);

  EXPECT_EQ(RightEdge(matrix_, 3), (std::vector<uint8_t>{0x00, 0x7E, 0x11}));
}

/*!
 * Test that an A two columns left and three rows up shows its lower right:
 * three rows up, 11 7E are 02 0F.
 */
TEST_P(PanelMappingTest, CharOffTheTopLeftCornerShowsItsLowerRight) {
  ASSERT_EQ(matrix_.SetChar(Point{X{-2}, Y{-3}}, 'A').GetError(), Error::kOk);

  EXPECT_EQ(LeftEdge(matrix_, 3), (std::vector<uint8_t>{0x02, 0x0F, 0x00}));
}

/*!
 * Test that an A at column 30 and five rows down shows its upper left: five
 * rows down, 7E 11 are C0 20.
 */
TEST_P(PanelMappingTest, CharOffTheBottomRightCornerShowsItsUpperLeft) {
  ASSERT_EQ(matrix_.SetChar(Point{X{30}, Y{5}}, 'A').GetError(), Error::kOk);

  EXPECT_EQ(RightEdge(matrix_, 3), (std::vector<uint8_t>{0x00, 0xC0, 0x20}));
}

INSTANTIATE_TEST_SUITE_P(Lines, LineTest,
                         ::testing::Combine(::testing::ValuesIn(kLines),
                                            ::testing::Bool()),
                         LineName);

/*!
 * Test that each line, drawn from either end, is the ideal line, as the
 * rounding must not depend on the direction.
 */
TEST_P(LineTest, RunsFromEndToEnd) {
  Line const& line{std::get<0>(GetParam()).line};
  Point const first{X{line.x0}, Y{line.y0}};
  Point const second{X{line.x1}, Y{line.y1}};
  bool const reversed{std::get<1>(GetParam())};

  matrix_.DrawLine(reversed ? second : first, reversed ? first : second, true);

  ExpectLine(matrix_, line);
}

/*!
 * Test that a line as long as an int16_t reaches, drawn over itself in the
 * dark, meets every dot it lit and leaves the panel dark.
 */
TEST_F(PanelTest, LineDrawnDarkTurnsItsDotsOff) {
  Point const far_left{X{-32768}, Y{0}};
  Point const far_right{X{32767}, Y{7}};
  matrix_.DrawLine(far_left, far_right, true);

  matrix_.DrawLine(far_left, far_right, false);

  EXPECT_EQ(ShownPicture(matrix_), Dots({}));
}

INSTANTIATE_TEST_SUITE_P(Rectangles, RectangleTest,
                         ::testing::Combine(::testing::ValuesIn(kRectangles),
                                            ::testing::ValuesIn(kCorners)),
                         RectangleName);

/*!
 * Test that FillRect() covers the area of the rectangle from each pair of
 * corners, as the order they are given in is free.
 */
TEST_P(RectangleTest, FillRectCoversItsArea) {
  std::pair<Point, Point> const corners{GetCorners()};

  matrix_.FillRect(corners.first, corners.second, true);

  EXPECT_EQ(ShownPicture(matrix_), Picture(Inside));
}

/*!
 * Test that DrawRect() lights the sides of the rectangle from each pair of
 * corners, and leaves a side off the panel out rather than drawing it at its
 * edge.
 */
TEST_P(RectangleTest, DrawRectDrawsItsSides) {
  std::pair<Point, Point> const corners{GetCorners()};

  matrix_.DrawRect(corners.first, corners.second, true);

  EXPECT_EQ(ShownPicture(matrix_), Picture(OnASide));
}

/*!
 * Test that FillRect() of false turns the area from 1, 1 to 3, 2 off, on a lit
 * panel, so that a dot too many or too few shows.
 */
TEST_F(PanelTest, FillRectOfFalseTurnsItsAreaOff) {
  matrix_.FillRect(Point{X{0}, Y{0}}, Point{X{31}, Y{7}}, true);

  matrix_.FillRect(Point{X{1}, Y{1}}, Point{X{3}, Y{2}}, false);

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       "################################",
                                       "#...############################",
                                       "#...############################",
                                       "################################",
                                       "################################",
                                       "################################",
                                       "################################",
                                       "################################",
                                   }));
}

/*!
 * Test that DrawRect() of false turns the sides of a three by three off on a
 * lit panel, while the dot in its middle stays lit.
 */
TEST_F(PanelTest, DrawRectOfFalseTurnsItsSidesOff) {
  matrix_.FillRect(Point{X{0}, Y{0}}, Point{X{31}, Y{7}}, true);

  matrix_.DrawRect(Point{X{5}, Y{3}}, Point{X{7}, Y{5}}, false);

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       "################################",
                                       "################################",
                                       "################################",
                                       "#####...########################",
                                       "#####.#.########################",
                                       "#####...########################",
                                       "################################",
                                       "################################",
                                   }));
}

/*!
 * Test that a circle of radius 3 is the outline the midpoint circle gives,
 * round and closed.
 */
TEST_F(PanelTest, DrawCircleDrawsItsOutline) {
  matrix_.DrawCircle(Point{X{10}, Y{3}}, 3, true);

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       ".........###....................",
                                       "........#...#...................",
                                       ".......#.....#..................",
                                       ".......#.....#..................",
                                       ".......#.....#..................",
                                       "........#...#...................",
                                       ".........###....................",
                                       "................................",
                                   }));
}

/*!
 * Test that a circle around 0, 0 shows the quarter on the panel; the other
 * three lie off the panel and must not wrap round to it.
 */
TEST_F(PanelTest, CircleAcrossTheCornerShowsTheQuarterOnThePanel) {
  matrix_.DrawCircle(Point{X{0}, Y{0}}, 3, true);

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       "...#............................",
                                       "...#............................",
                                       "..#.............................",
                                       "##..............................",
                                       "................................",
                                       "................................",
                                       "................................",
                                       "................................",
                                   }));
}

/*!
 * Test that the least radius, 0, lights its centre alone, as its eight octants
 * are all the same dot.
 */
TEST_F(PanelTest, CircleOfRadius0IsADot) {
  matrix_.DrawCircle(Point{X{20}, Y{4}}, 0, true);

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       "................................",
                                       "................................",
                                       "................................",
                                       "................................",
                                       "....................#...........",
                                       "................................",
                                       "................................",
                                       "................................",
                                   }));
}

/*!
 * Test that a radius of 1, the least that leaves its centre dark, lights the
 * four dots around it.
 */
TEST_F(PanelTest, CircleOfRadius1IsACross) {
  matrix_.DrawCircle(Point{X{25}, Y{4}}, 1, true);

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       "................................",
                                       "................................",
                                       "................................",
                                       ".........................#......",
                                       "........................#.#.....",
                                       ".........................#......",
                                       "................................",
                                       "................................",
                                   }));
}

/*!
 * Test that a radius of -1, one below the least, draws nothing.
 */
TEST_F(PanelTest, CircleOfANegativeRadiusDrawsNothing) {
  matrix_.DrawCircle(Point{X{28}, Y{4}}, -1, true);

  EXPECT_EQ(ShownPicture(matrix_), Dots({}));
}

/*!
 * Test that a circle of radius 32767 around the panel draws nothing on it,
 * though its sums do not fit in an int, which has 16 bits on the Uno.
 */
TEST_F(PanelTest, CircleOfTheLargestRadiusAroundThePanelDrawsNothing) {
  matrix_.DrawCircle(Point{X{16}, Y{3}}, 32767, true);

  EXPECT_EQ(ShownPicture(matrix_), Dots({}));
}

/*!
 * Test that a circle centred as far off as an int16_t allows, at the largest
 * radius, draws nothing.
 */
TEST_F(PanelTest, CircleFarBeyondThePanelDrawsNothing) {
  matrix_.DrawCircle(Point{X{-32768}, Y{-32768}}, 32767, true);

  EXPECT_EQ(ShownPicture(matrix_), Dots({}));
}

/*!
 * Test that a bitmap is drawn column by column from flash, bit 0 at the top: 01
 * 82 FF 00 3C.
 */
TEST_F(PanelTest, DrawBitmapDrawsItsColumns) {
  matrix_.DrawBitmap(Point{X{3}, Y{0}}, kBitmap);

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       "...#.#..........................",
                                       "....##..........................",
                                       ".....#.#........................",
                                       ".....#.#........................",
                                       ".....#.#........................",
                                       ".....#.#........................",
                                       ".....#..........................",
                                       "....##..........................",
                                   }));
}

/*!
 * Test that a bitmap off the left edge, three rows down, shows FF 00 3C of its
 * columns, of which the rows on the panel.
 */
TEST_F(PanelTest, BitmapOffTheLeftEdgeShowsThePartOnThePanel) {
  matrix_.DrawBitmap(Point{X{-2}, Y{3}}, kBitmap);

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       "................................",
                                       "................................",
                                       "................................",
                                       "#...............................",
                                       "#...............................",
                                       "#.#.............................",
                                       "#.#.............................",
                                       "#.#.............................",
                                   }));
}

/*!
 * Test that a bitmap off the right edge, a row up, shows 01 82 FF of its
 * columns.
 */
TEST_F(PanelTest, BitmapOffTheRightEdgeShowsThePartOnThePanel) {
  matrix_.DrawBitmap(Point{X{29}, Y{-1}}, kBitmap);

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       "..............................##",
                                       "...............................#",
                                       "...............................#",
                                       "...............................#",
                                       "...............................#",
                                       "...............................#",
                                       "..............................##",
                                       "................................",
                                   }));
}

/*!
 * Test that a bitmap three rows high over a lit panel shows the rows 0 to 2 of
 * its columns, 1 0 0, 0 1 0, 1 1 1, 0 0 0 and 0 0 1, and leaves the rest of the
 * panel as it was.
 */
TEST_F(PanelTest, BitmapOfThreeRowsLeavesTheRowsBelowIt) {
  matrix_.FillRect(Point{X{0}, Y{0}}, Point{X{31}, Y{7}}, true);

  matrix_.DrawBitmap(Point{X{10}, Y{2}}, 3, kBitmap);

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       "################################",
                                       "################################",
                                       "###########.#..#################",
                                       "##########.##..#################",
                                       "##########..#.##################",
                                       "################################",
                                       "################################",
                                       "################################",
                                   }));
}

INSTANTIATE_TEST_SUITE_P(Places, FarBitmapTest,
                         ::testing::ValuesIn(kFarBitmaps), CaseName<FarBitmap>);

/*!
 * Test that a bitmap as far off as an int16_t allows, on each side of the
 * panel, draws nothing.
 */
TEST_P(FarBitmapTest, DrawsNothing) {
  GetParam().draw(matrix_);

  EXPECT_EQ(ShownPicture(matrix_), Dots({}));
}

/*!
 * Test that a call with a width after the bitmap does not compile, as the
 * height goes before the bitmap. Bug, of the width taken from the bitmap:
 * DrawBitmap(x, y, bitmap, width), as it was called before, compiled with the
 * height last and drew the width as the height.
 */
TEST_F(PanelTest, DrawBitmapTakesNoWidthAfterTheBitmap) {
  static_assert(!TakesAWidthAfterTheBitmap<Matrix>::value,
                "a width after the bitmap would be read as its height");
}

/*!
 * Test that a bitmap less than a module high at the top row leaves the rows
 * below it lit, where a whole column at once would have turned them off.
 */
TEST_F(PanelTest, BitmapAtTheTopLeavesTheRowsBelowIt) {
  matrix_.FillRect(Point{X{0}, Y{0}}, Point{X{31}, Y{7}}, true);

  matrix_.DrawBitmap(Point{X{10}, Y{0}}, 3, kBitmap);

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       "###########.#..#################",
                                       "##########.##..#################",
                                       "##########..#.##################",
                                       "################################",
                                       "################################",
                                       "################################",
                                       "################################",
                                       "################################",
                                   }));
}

INSTANTIATE_TEST_SUITE_P(Heights, BitmapHeightTest,
                         ::testing::Values(uint8_t{9}, uint8_t{255}),
                         HeightName);

/*!
 * Test that a bitmap of 9 and of 255 rows, drawn a row up, turns off its eight
 * rows alone, so that the row below them, on the panel, stays lit.
 */
TEST_P(BitmapHeightTest, BitmapHigherThanAModuleIsDrawnEightHigh) {
  constexpr auto kTopDot PROGMEM{make_array<uint8_t>(0x01)};
  matrix_.FillRect(Point{X{0}, Y{0}}, Point{X{31}, Y{7}}, true);

  matrix_.DrawBitmap(Point{X{0}, Y{-1}}, GetParam(), kTopDot);

  EXPECT_EQ(ShownPicture(matrix_), (std::vector<std::string>{
                                       ".###############################",
                                       ".###############################",
                                       ".###############################",
                                       ".###############################",
                                       ".###############################",
                                       ".###############################",
                                       ".###############################",
                                       "################################",
                                   }));
}

/*!
 * Test that a bitmap of no row leaves a lit panel lit; its column is dark, so
 * that a row drawn would show.
 */
TEST_F(PanelTest, BitmapOfNoRowDrawsNothing) {
  constexpr auto kDarkColumn PROGMEM{make_array<uint8_t>(0x00)};
  matrix_.FillRect(Point{X{0}, Y{0}}, Point{X{31}, Y{7}}, true);

  matrix_.DrawBitmap(Point{X{0}, Y{0}}, 0, kDarkColumn);

  EXPECT_EQ(ShownPicture(matrix_),
            Picture([](int16_t, int16_t) { return true; }));
}

/*!
 * Test that GetRow() of the row right below the panel reports out of range and
 * does not empty the caller's bytes.
 */
TEST_F(PanelTest, GetRowOffThePanelLeavesTheValues) {
  PanelRow row{{Byte{0xA5}, Byte{0xA5}, Byte{0xA5}, Byte{0xA5}}};

  Error const error{matrix_.GetRow(Y{kRowNumberOfModule}, row).GetError()};

  EXPECT_EQ(error, Error::kOutOfRange);
  EXPECT_EQ(Bytes(row), (std::vector<uint8_t>{0xA5, 0xA5, 0xA5, 0xA5}));
}

/*!
 * Test that GetRow() into one byte fewer than the chain has modules reports out
 * of range and leaves the bytes as they were.
 */
TEST_F(PanelTest, GetRowIntoTooFewBytesLeavesThem) {
  array<Byte, kNumberOfModules - 1> row{{Byte{0xA5}, Byte{0xA5}, Byte{0xA5}}};

  Error const error{matrix_.GetRow(Y{0}, row).GetError()};

  EXPECT_EQ(error, Error::kOutOfRange);
  EXPECT_EQ(Bytes(row), (std::vector<uint8_t>{0xA5, 0xA5, 0xA5}));
}

/*!
 * Test that columns, rows, dots and modules are made by the compiler, as a
 * sketch keeps its points in constants.
 */
TEST_F(PanelTest, CoordinatesAreMadeWhenCompiling) {
  static_assert(X{3}.number == 3, "a column");
  static_assert(Y{-2}.number == -2, "a row");
  static_assert(Point{X{3}, Y{2}}.y.number == 2, "a dot");
  static_assert(Module{1}.number == 1, "a module");

  EXPECT_EQ((Point{X{3}, Y{2}}).x.number, 3);
}

}  // namespace
}  // namespace max_matrix
