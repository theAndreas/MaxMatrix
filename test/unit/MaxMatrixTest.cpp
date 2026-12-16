// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// The facade: what Init() sets, sending at once or on Update(), the pace of a
// shifting text, and the settings of the MAX7219. Batch has a file of its own.

#include <gtest/gtest.h>
#include <stddef.h>
#include <stdint.h>

#include <string>
#include <tuple>
#include <vector>

#include "Arduino.h"
#include "Max7219.h"
#include "MaxMatrixAttributes.h"
#include "test/support/MaxMatrixTestSupport.h"
#include "test/support/fixtures/unit/MaxMatrixFixture.h"

namespace max_matrix {
namespace {

/*!
 * Test that Init() sets every chip to normal operation, without the display
 * test, scanning all eight digits without decoding, at
 * MAXMATRIX_INTENSITY_INIT_VALUE, as after power-up a chip is shut down and
 * scans one digit alone.
 */
TEST_F(MaxMatrixTest, InitConfiguresEveryChip) {
  EXPECT_EQ(ChipValues(&Max7219::shutdown),
            std::vector<uint8_t>(kNumberOfModules,
                                 max7219::kShutdownModeNormalOperation));
  EXPECT_EQ(ChipValues(&Max7219::display_test),
            std::vector<uint8_t>(kNumberOfModules,
                                 max7219::kDisplayTestNormalOperation));
  EXPECT_EQ(ChipValues(&Max7219::scan_limit),
            std::vector<uint8_t>(kNumberOfModules,
                                 max7219::kScanLimitDisplayDigit0To7));
  EXPECT_EQ(
      ChipValues(&Max7219::decode_mode),
      std::vector<uint8_t>(kNumberOfModules, max7219::kDecodeModeNoDecode));
  EXPECT_EQ(
      ChipValues(&Max7219::intensity),
      std::vector<uint8_t>(kNumberOfModules, MAXMATRIX_INTENSITY_INIT_VALUE));
}

/*!
 * Test that a char shift before Init() fails as not set up and sets no state: a
 * shift started before Init() had succeeded set its state, so that GetState()
 * no longer said that the chain was not set up, and Init() then ended the shift
 * unseen.
 */
TEST_F(MatrixBeforeInitTest, CharShiftNeedsInit) {
  Error const error{matrix_.SetCharWithShift('A').GetError()};

  EXPECT_EQ(error, Error::kNotSetUp);
  EXPECT_EQ(matrix_.GetState(), State::kNone);
}

/*!
 * Test that a text shift before Init() fails as not set up and sets no state,
 * as a text starts its shift on a path of its own.
 */
TEST_F(MatrixBeforeInitTest, TextShiftNeedsInit) {
  Error const error{matrix_.SetTextWithShift("Hi").GetError()};

  EXPECT_EQ(error, Error::kNotSetUp);
  EXPECT_EQ(matrix_.GetState(), State::kNone);
}

/*!
 * Test that an intensity set before Init() fails as not set up and sends
 * nothing: it reported success, or nothing, and Init() then sent its own; the
 * setting was lost unseen.
 */
TEST_F(MatrixBeforeInitTest, IntensityNeedsInit) {
  Error const error{matrix_.SetIntensity(1).GetError()};

  EXPECT_EQ(error, Error::kNotSetUp);
  EXPECT_EQ(mock::frames, 0);
}

/*!
 * Test that a shutdown before Init() fails as not set up and sends nothing, as
 * Init() ends a shutdown, so one before it would not last.
 */
TEST_F(MatrixBeforeInitTest, ShutdownNeedsInit) {
  Error const error{matrix_.SetShutdown(true).GetError()};

  EXPECT_EQ(error, Error::kNotSetUp);
  EXPECT_EQ(mock::frames, 0);
}

/*!
 * Test that the display test before Init() fails as not set up and sends
 * nothing, as Init() ends the display test, so one before it would not last.
 */
TEST_F(MatrixBeforeInitTest, LightingEveryLedNeedsInit) {
  Error const error{matrix_.SetDisplayTest(true).GetError()};

  EXPECT_EQ(error, Error::kNotSetUp);
  EXPECT_EQ(mock::frames, 0);
}

/*!
 * Test that the greatest intensity reaches every chip.
 */
TEST_F(MaxMatrixTest, IntensityReachesEveryChip) {
  Error const error{
      matrix_.SetIntensity(max7219::kIntensityMaxValue).GetError()};

  EXPECT_EQ(error, Error::kOk);
  EXPECT_EQ(ChipValues(&Max7219::intensity),
            std::vector<uint8_t>(kNumberOfModules, 15));
}

/*!
 * Test that with auto update each call that draws sends its own frame, without
 * an Update() of the sketch.
 */
TEST_F(MaxMatrixTest, AutoUpdateSendsAFrameForEveryCallThatDraws) {
  int32_t const frames_before{mock::frames};

  matrix_.SetDot(Point{X{0}, Y{0}}, true);
  matrix_.SetDot(Point{X{9}, Y{1}}, true);

  EXPECT_EQ(mock::frames - frames_before, 2);
}

/*!
 * Test that with auto update off a call that draws sends nothing: the display
 * is dark while the buffer already holds the dots.
 */
TEST_F(MaxMatrixTest, AutoUpdateOffSendsNothing) {
  matrix_.SetAutoUpdate(false);
  int32_t const frames_before{mock::frames};

  matrix_.SetDot(Point{X{0}, Y{0}}, true);
  matrix_.SetDot(Point{X{9}, Y{1}}, true);

  EXPECT_EQ(mock::frames, frames_before);
  EXPECT_EQ(Display(), std::vector<uint8_t>(kNumberOfColumns, 0));
  // The check after every test compares the LEDs with the buffer
  matrix_.Update();
}

/*!
 * Test that Update() sends each changed column of a module once, in one frame
 * for every module: columns 0 and 3 here, column 0 changed in two modules, so
 * two frames.
 */
TEST_F(MaxMatrixTest, UpdateSendsEachChangedColumnOfAModuleOnce) {
  matrix_.SetAutoUpdate(false);
  matrix_.SetDot(Point{X{0}, Y{0}}, true);
  matrix_.SetDot(Point{X{3}, Y{2}}, true);
  matrix_.SetDot(Point{X{8}, Y{1}}, true);
  int32_t const frames_before{mock::frames};

  matrix_.Update();

  EXPECT_EQ(mock::frames - frames_before, 2);
  EXPECT_EQ(Display(), (std::vector<uint8_t>{
                           0x01, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00,  //
                           0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  //
                           0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  //
                           0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}));
}

/*!
 * Test that turning auto update on sends what was drawn while it was off, as
 * that must not wait for the next call that draws.
 */
TEST_F(MaxMatrixTest, AutoUpdateOnSendsWhatWasDrawn) {
  matrix_.SetAutoUpdate(false);
  matrix_.SetDot(Point{X{3}, Y{2}}, true);

  matrix_.SetAutoUpdate(true);

  EXPECT_EQ(Display(), (std::vector<uint8_t>{
                           0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00,  //
                           0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  //
                           0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  //
                           0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}));
}

/*!
 * Test that every call of ShiftStep() is a step, however close to the last: the
 * sketch decides when a step comes, with an Interval of its own.
 */
TEST_F(ShiftStepTest, EveryCallIsAStep) {
  matrix_.ShiftStep();
  matrix_.ShiftStep();
  matrix_.ShiftStep();

  EXPECT_EQ(RightEdge(matrix_), (std::vector<uint8_t>{0x14, 0x3E, 0x14}));
}

/*!
 * Test that a step comes with the call, wherever the clock stands, as the
 * library reads no clock (H-2).
 */
TEST_F(ShiftStepTest, StepsWhateverTheClockSays) {
  mock::SetMillis(0);

  matrix_.ShiftStep();

  EXPECT_EQ(RightEdge(matrix_), (std::vector<uint8_t>{0x00, 0x00, 0x14}));
}

/*!
 * Test that a new char or text starts with the next step: '+' brings 0x08
 * first, beside the 0x14 of '#'.
 */
TEST_F(ShiftStepTest, NewShiftStartsWithTheNextStep) {
  matrix_.ShiftStep();
  ASSERT_EQ(matrix_.SetCharWithShift('+').GetError(), Error::kOk);

  matrix_.ShiftStep();

  EXPECT_EQ(RightEdge(matrix_, 2), (std::vector<uint8_t>{0x14, 0x08}));
}

/*!
 * Test that a char shift that fails leaves the glyph that shifts in as it was:
 * '#' goes on with its third column, 0x14, as the font leaves the glyph alone
 * (roadmap.md item 51).
 */
TEST_F(ShiftStepTest, FailedCharShiftKeepsTheRunningGlyph) {
  matrix_.ShiftStep();
  matrix_.ShiftStep();
  ASSERT_EQ(matrix_.SetCharWithShift('\x01').GetError(), Error::kUnknownChar);

  matrix_.ShiftStep();

  EXPECT_EQ(RightEdge(matrix_), (std::vector<uint8_t>{0x14, 0x3E, 0x14}));
}

/*!
 * Test that a shutdown puts every chip in shutdown and darkens every module; a
 * text is shown before, so that there is something to darken.
 */
TEST_F(MaxMatrixTest, ShutdownDarkensEveryModule) {
  ASSERT_EQ(matrix_.SetText("Hi").GetError(), Error::kOk);

  ASSERT_EQ(matrix_.SetShutdown(true).GetError(), Error::kOk);

  EXPECT_EQ(ChipValues(&Max7219::shutdown),
            std::vector<uint8_t>(kNumberOfModules,
                                 max7219::kShutdownModeShutdownMode));
  EXPECT_EQ(Display(), std::vector<uint8_t>(kNumberOfColumns, 0));
  // The check after every test compares the LEDs with the buffer
  ASSERT_EQ(matrix_.SetShutdown(false).GetError(), Error::kOk);
}

/*!
 * Test that a dot drawn in shutdown stays dark: its frame reaches the chips,
 * but must not wake them.
 */
TEST_F(MaxMatrixTest, DotDrawnInShutdownStaysDark) {
  ASSERT_EQ(matrix_.SetShutdown(true).GetError(), Error::kOk);

  matrix_.SetDot(Point{X{31}, Y{7}}, true);

  EXPECT_EQ(Display(), std::vector<uint8_t>(kNumberOfColumns, 0));
  // The check after every test compares the LEDs with the buffer
  ASSERT_EQ(matrix_.SetShutdown(false).GetError(), Error::kOk);
}

/*!
 * Test that a shutdown loses nothing: a dot drawn meanwhile shows once it ends.
 */
TEST_F(MaxMatrixTest, DotDrawnInShutdownShowsWhenItEnds) {
  ASSERT_EQ(matrix_.SetShutdown(true).GetError(), Error::kOk);
  matrix_.SetDot(Point{X{31}, Y{7}}, true);

  ASSERT_EQ(matrix_.SetShutdown(false).GetError(), Error::kOk);

  EXPECT_EQ(Display(), (std::vector<uint8_t>{
                           0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  //
                           0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  //
                           0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  //
                           0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80}));
}

/*!
 * Test that the intensity set before a shutdown is still set after it ends; 9
 * is neither the value of Init() nor that of the power-up.
 */
TEST_F(MaxMatrixTest, ShutdownKeepsTheIntensity) {
  ASSERT_EQ(matrix_.SetIntensity(9).GetError(), Error::kOk);
  ASSERT_EQ(matrix_.SetShutdown(true).GetError(), Error::kOk);

  ASSERT_EQ(matrix_.SetShutdown(false).GetError(), Error::kOk);

  EXPECT_EQ(ChipValues(&Max7219::intensity),
            std::vector<uint8_t>(kNumberOfModules, 9));
}

/*!
 * Test that the display test lights every LED of every module, even in
 * shutdown.
 */
TEST_F(MaxMatrixTest, EveryLedLightsEvenInShutdown) {
  ASSERT_EQ(matrix_.SetShutdown(true).GetError(), Error::kOk);

  ASSERT_EQ(matrix_.SetDisplayTest(true).GetError(), Error::kOk);

  EXPECT_EQ(Display(), std::vector<uint8_t>(kNumberOfColumns, 0xFF));
  // The check after every test compares the LEDs with the buffer
  ASSERT_EQ(matrix_.SetDisplayTest(false).GetError(), Error::kOk);
  ASSERT_EQ(matrix_.SetShutdown(false).GetError(), Error::kOk);
}

/*!
 * Test that a panel in shutdown is dark again once the display test ends, as
 * the display test wins over the shutdown, but does not end it.
 */
TEST_F(MaxMatrixTest, ShutdownIsDarkAgainAfterEveryLedWasLit) {
  ASSERT_EQ(matrix_.SetText("Hi").GetError(), Error::kOk);
  ASSERT_EQ(matrix_.SetShutdown(true).GetError(), Error::kOk);
  ASSERT_EQ(matrix_.SetDisplayTest(true).GetError(), Error::kOk);

  ASSERT_EQ(matrix_.SetDisplayTest(false).GetError(), Error::kOk);

  EXPECT_EQ(Display(), std::vector<uint8_t>(kNumberOfColumns, 0));
  // The check after every test compares the LEDs with the buffer
  ASSERT_EQ(matrix_.SetShutdown(false).GetError(), Error::kOk);
}

/*!
 * Test that the picture shows again once the display test ends, as the test
 * lights the LEDs without touching the digits of the chips.
 */
TEST_F(MaxMatrixTest, PictureShowsAgainAfterEveryLedWasLit) {
  ASSERT_EQ(matrix_.SetText("Hi").GetError(), Error::kOk);
  std::vector<uint8_t> const shown{Display()};
  ASSERT_EQ(matrix_.SetDisplayTest(true).GetError(), Error::kOk);

  ASSERT_EQ(matrix_.SetDisplayTest(false).GetError(), Error::kOk);

  EXPECT_EQ(Display(), shown);
}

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

std::string BufferCaseName(::testing::TestParamInfo<BufferCase> const& info) {
  return info.param.name;
}

/*!
 * Test that Init() refuses a buffer that is no chain as out of range and sets
 * no state, before a pin is made an output or a frame is sent.
 */
TEST_P(MatrixBufferTest, InitRefusesABufferThatIsNoChain) {
  mock::Reset(kDataInPin, kChipSelectPin, kClockPin, kNumberOfModules);
  std::vector<Byte> buffer(GetParam().length);
  Matrix matrix{DataInPin{kDataInPin}, ChipSelectPin{kChipSelectPin},
                ClockPin{kClockPin}, span<Byte>{buffer.data(), buffer.size()}};

  Error const error{matrix.Init().GetError()};

  EXPECT_EQ(error, Error::kOutOfRange);
  EXPECT_EQ(matrix.GetState(), State::kNone);
  EXPECT_EQ(mock::frames, 0);
  EXPECT_EQ(mock::pin_mode[kChipSelectPin], INPUT);
}

INSTANTIATE_TEST_SUITE_P(
    Lengths, MatrixBufferTest,
    ::testing::Values(BufferCase{"Empty", 0},
                      BufferCase{"LessThanAModule", kColumnNumberOfModule - 1},
                      BufferCase{"OneColumnMore", kColumnNumberOfModule + 1},
                      BufferCase{"OneModuleTooMany",
                                 BufferSize(kMaxNumberOfModules + 1)}),
    BufferCaseName);

/*!
 * Test that Clear() of an empty buffer, which Init() refuses, sends nothing and
 * the mock counts no error: it was cleared by a memset() of a null pointer,
 * which C does not define even for no byte.
 */
TEST(MatrixTest, ClearOfAnEmptyBufferSendsNothing) {
  mock::Reset(kDataInPin, kChipSelectPin, kClockPin, kNumberOfModules);
  Matrix matrix{DataInPin{kDataInPin}, ChipSelectPin{kChipSelectPin},
                ClockPin{kClockPin}, span<Byte>{}};

  matrix.Clear();

  EXPECT_EQ(mock::frames, 0);
  EXPECT_EQ(mock::errors, 0);
}

/*!
 * Test that Init() takes the longest chain, kMaxNumberOfModules modules, and
 * reaches its last chip.
 */
TEST(MatrixTest, InitTakesTheLongestChain) {
  mock::Reset(kDataInPin, kChipSelectPin, kClockPin, kMaxNumberOfModules);
  array<Byte, BufferSize(kMaxNumberOfModules)> buffer{};
  Matrix matrix{DataInPin{kDataInPin}, ChipSelectPin{kChipSelectPin},
                ClockPin{kClockPin}, buffer};

  Error const error{matrix.Init().GetError()};

  EXPECT_EQ(error, Error::kOk);
  EXPECT_EQ(matrix.GetNumberOfModules(), kMaxNumberOfModules);
  EXPECT_EQ(mock::chain.chips.back().intensity, MAXMATRIX_INTENSITY_INIT_VALUE);
  EXPECT_EQ(mock::errors, 0);
}

/*!
 * Test that Init() again clears what was drawn, as the first clears what the
 * power-up left (TS-26).
 */
TEST_F(MaxMatrixTest, InitAgainClearsThePanel) {
  matrix_.SetDot(Point{X{3}, Y{2}}, true);

  Error const error{matrix_.Init().GetError()};

  EXPECT_EQ(error, Error::kOk);
  EXPECT_EQ(Display(), std::vector<uint8_t>(kNumberOfColumns, 0));
}

/*!
 * Test that Init() during a shift ends it, so that the next step draws nothing,
 * as it clears the panel the shift draws on.
 */
TEST_F(MaxMatrixTest, InitEndsARunningShift) {
  ASSERT_EQ(matrix_.SetTextWithShift("Hi", true).GetError(), Error::kOk);
  matrix_.ShiftStep();

  Error const error{matrix_.Init().GetError()};
  matrix_.ShiftStep();

  EXPECT_EQ(error, Error::kOk);
  EXPECT_EQ(matrix_.GetState(), State::kReady);
  EXPECT_EQ(Display(), std::vector<uint8_t>(kNumberOfColumns, 0));
}

/*!
 * Test that what is drawn before Init() only changes the buffer, which Init()
 * clears.
 */
TEST_F(MatrixBeforeInitTest, InitClearsWhatWasDrawnBefore) {
  matrix_.SetDot(Point{X{3}, Y{2}}, true);

  Error const error{matrix_.Init().GetError()};

  EXPECT_EQ(error, Error::kOk);
  EXPECT_FALSE(matrix_.GetDot(Point{X{3}, Y{2}}).GetValue());
  EXPECT_EQ(Display(), std::vector<uint8_t>(kNumberOfColumns, 0));
}

/*!
 * Test that a step before Init() sets no state and sends nothing, as of a
 * loop() that steps although setup() dropped the error of Init().
 */
TEST_F(MatrixBeforeInitTest, ShiftStepBeforeInitDoesNothing) {
  matrix_.ShiftStep();

  EXPECT_EQ(matrix_.GetState(), State::kNone);
  EXPECT_EQ(mock::frames, 0);
}

/*!
 * Test that StopShift() before Init() leaves the matrix not set up: it makes a
 * matrix ready, but not one that was never set up.
 */
TEST_F(MatrixBeforeInitTest, StopShiftBeforeInitLeavesTheMatrixNotSetUp) {
  matrix_.StopShift();

  EXPECT_EQ(matrix_.GetState(), State::kNone);
}

/*!
 * Test that a step without a shift sends nothing and leaves the matrix ready,
 * as a sketch may go on stepping after a shift, with a text that stands.
 */
TEST_F(MaxMatrixTest, ShiftStepWithoutAShiftSendsNothing) {
  matrix_.SetText("Hi");
  int32_t const frames_before{mock::frames};

  matrix_.ShiftStep();

  EXPECT_EQ(mock::frames, frames_before);
  EXPECT_EQ(matrix_.GetState(), State::kReady);
}

/*!
 * Test that StopShift() with no shift run before sends nothing and leaves the
 * matrix ready, and the text that stands as it is.
 */
TEST_F(MaxMatrixTest, StopShiftWithoutAShiftDoesNothing) {
  matrix_.SetText("Hi");
  int32_t const frames_before{mock::frames};

  matrix_.StopShift();

  EXPECT_EQ(mock::frames, frames_before);
  EXPECT_EQ(matrix_.GetState(), State::kReady);
}

/*!
 * Test that Update() with nothing changed sends nothing, as with auto update
 * on, every call has sent its result already.
 */
TEST_F(MaxMatrixTest, UpdateWithNothingChangedSendsNothing) {
  matrix_.SetText("Hi");
  int32_t const frames_before{mock::frames};

  matrix_.Update();

  EXPECT_EQ(mock::frames, frames_before);
}

/*!
 * Test that a char shift takes over from a running text, which repeats, so that
 * it would never end by itself.
 */
TEST_F(MaxMatrixTest, CharShiftTakesOverFromARunningText) {
  ASSERT_EQ(matrix_.SetTextWithShift("Hi", true).GetError(), Error::kOk);
  matrix_.ShiftStep();

  Error const error{matrix_.SetCharWithShift('#').GetError()};

  EXPECT_EQ(error, Error::kOk);
  EXPECT_EQ(matrix_.GetState(), State::kCharShift);
}

/*!
 * Test that a text shift takes over from a running char, the other way round,
 * with the char partly on the panel.
 */
TEST_F(MaxMatrixTest, TextShiftTakesOverFromARunningChar) {
  ASSERT_EQ(matrix_.SetCharWithShift('#').GetError(), Error::kOk);
  matrix_.ShiftStep();

  Error const error{matrix_.SetTextWithShift("Hi").GetError()};

  EXPECT_EQ(error, Error::kOk);
  EXPECT_EQ(matrix_.GetState(), State::kStringShift);
}

/*!
 * Test that a char shift that fails to start leaves the text shift that runs,
 * as nothing starts on an error.
 */
TEST_F(MaxMatrixTest, CharShiftThatFailsLeavesTheRunningText) {
  ASSERT_EQ(matrix_.SetTextWithShift("Hi", true).GetError(), Error::kOk);
  matrix_.ShiftStep();

  Error const error{matrix_.SetCharWithShift('\x01').GetError()};

  EXPECT_EQ(error, Error::kUnknownChar);
  EXPECT_EQ(matrix_.GetState(), State::kStringShift);
}

/*!
 * Test that a text shift of a text without a char fails and leaves the char
 * shift that runs, while the char is partly on the panel.
 */
TEST_F(MaxMatrixTest, TextShiftThatFailsLeavesTheRunningChar) {
  ASSERT_EQ(matrix_.SetCharWithShift('#').GetError(), Error::kOk);
  matrix_.ShiftStep();

  Error const error{matrix_.SetTextWithShift({}).GetError()};

  EXPECT_EQ(error, Error::kNoText);
  EXPECT_EQ(matrix_.GetState(), State::kCharShift);
}

/*!
 * Test that the intensity takes its least value, 0, which is the dimmest the
 * chip has, not off.
 */
TEST_F(MaxMatrixTest, IntensityTakesItsLeastValue) {
  Error const error{matrix_.SetIntensity(0).GetError()};

  EXPECT_EQ(error, Error::kOk);
  EXPECT_EQ(ChipOfModule(0).intensity, 0);
}

/*!
 * Test that BufferSize() is made when compiling, as a sketch sizes its array
 * with it.
 */
TEST(MatrixTest, BufferSizeIsMadeWhenCompiling) {
  static_assert(BufferSize(1) == 8, "a byte per column");
  static_assert(BufferSize(kMaxNumberOfModules) == 248, "of the longest chain");

  EXPECT_EQ(BufferSize(4), 32u);
}

INSTANTIATE_TEST_SUITE_P(
    Lengths, ChainLengthTest,
    ::testing::Combine(::testing::Values(uint8_t{1}, uint8_t{3}, uint8_t{6}),
                       ::testing::ValuesIn(kMatrixOrientations),
                       ::testing::Values(ModuleType::kDr0Cr0Rr1)),
    ChainName);

/*!
 * Test that a chain counts its modules and its columns from the length of the
 * buffer alone.
 */
TEST_P(ChainLengthTest, CountsItsModulesAndColumns) {
  uint8_t const modules{matrix_.GetNumberOfModules()};
  uint8_t const columns{matrix_.GetNumberOfColumns()};

  EXPECT_EQ(modules, number_of_modules_);
  EXPECT_EQ(columns, number_of_columns_);
}

/*!
 * Test that Init() empties the buffer it is handed, which the fixture fills
 * with AA before Init().
 */
TEST_P(ChainLengthTest, EmptiesTheBufferItIsHanded) {
  std::vector<uint8_t> const buffer{Bytes({buffer_.data(), buffer_.size()})};

  EXPECT_EQ(buffer, std::vector<uint8_t>(number_of_columns_, 0x00));
}

/*!
 * Test that a frame carries an address and a value for every module.
 */
TEST_P(ChainLengthTest, FrameCarriesEveryModule) {
  size_t const frame_length{mock::last_frame.size()};

  EXPECT_EQ(frame_length, 2u * number_of_modules_);
}

/*!
 * Test that the dots drawn are the dots shown, with a pattern without a
 * symmetry that a wrong mapping could hide behind.
 */
TEST_P(ChainLengthTest, DotsRoundTrip) {
  DrawPattern(matrix_);

  EXPECT_EQ(ShownPicture(matrix_), Pattern());
}

/*!
 * Test that a dot of the first column beyond this chain, which a longer one
 * has, is refused as out of range.
 */
TEST_P(ChainLengthTest, DotRightOfThePanelIsRefused) {
  Error const error{
      matrix_.GetDot(Point{X{number_of_columns_}, Y{0}}).GetError()};

  EXPECT_EQ(error, Error::kOutOfRange);
}

/*!
 * Test that a dot drawn beyond the buffer, which ends with the chain, is left
 * out.
 */
TEST_P(ChainLengthTest, DotRightOfThePanelIsLeftOut) {
  matrix_.SetDot(Point{X{number_of_columns_}, Y{0}}, true);

  EXPECT_EQ(ShownPicture(matrix_), Dark());
}

/*!
 * Test that a rotation left and back right gives the picture again, as a column
 * lost between two modules would show.
 */
TEST_P(ChainLengthTest, RotationLeftAndBackGivesThePicture) {
  DrawPattern(matrix_);

  matrix_.ShiftLeft(ShiftFill::kRotate);
  matrix_.ShiftRight(ShiftFill::kRotate);

  EXPECT_EQ(ShownPicture(matrix_), Pattern());
}

/*!
 * Test that a rotation left takes the left column round to the right edge, from
 * the first module to the last, or within the only one.
 */
TEST_P(ChainLengthTest, RotationLeftTakesTheLeftColumnRound) {
  matrix_.SetDot(Point{X{0}, Y{0}}, true);

  matrix_.ShiftLeft(ShiftFill::kRotate);

  EXPECT_EQ(ShownPicture(matrix_),
            OneDot(static_cast<int16_t>(number_of_columns_ - 1), 0));
}

/*!
 * Test that a rotation up and back down gives the picture again, as a row of
 * every module goes round, not only of the first.
 */
TEST_P(ChainLengthTest, RotationUpAndBackGivesThePicture) {
  DrawPattern(matrix_);

  matrix_.ShiftUp(ShiftFill::kRotate);
  matrix_.ShiftDown(ShiftFill::kRotate);

  EXPECT_EQ(ShownPicture(matrix_), Pattern());
}

/*!
 * Test that a shift right moves the left column on by one; the left edge fills
 * with nothing, so that one dot is left.
 */
TEST_P(ChainLengthTest, ShiftRightMovesTheLeftColumnOn) {
  matrix_.SetDot(Point{X{0}, Y{3}}, true);

  matrix_.ShiftRight();

  EXPECT_EQ(ShownPicture(matrix_), OneDot(1, 3));
}

/*!
 * Test that a shift left gives the column it pushes out, with bit 0 at the top,
 * as it went in.
 */
TEST_P(ChainLengthTest, ShiftLeftGivesTheColumnItPushesOut) {
  matrix_.SetColumn(X{0}, Byte{0x5A});

  Byte const pushed_out{matrix_.ShiftLeft(Byte{0x81})};

  EXPECT_EQ(pushed_out, Byte{0x5A});
}

/*!
 * Test that a shift left brings in the column it is given as the last column of
 * this chain, wherever it ends.
 */
TEST_P(ChainLengthTest, ShiftLeftBringsInTheColumnItIsGiven) {
  Discard(matrix_.ShiftLeft(Byte{0x81}));

  Byte const brought_in{
      matrix_.GetColumn(X{static_cast<int16_t>(number_of_columns_ - 1)})
          .GetValue()};

  EXPECT_EQ(brought_in, Byte{0x81});
}

/*!
 * Test that SetRow() writes a byte for every module, from an array as long as
 * the longest chain here, read back as far as this one.
 */
TEST_P(ChainLengthTest, SetRowWritesAByteForEveryModule) {
  array<Byte, 6> read{};

  matrix_.SetRow(Y{2}, kRowValues);

  ASSERT_EQ(matrix_.GetRow(Y{2}, read).GetError(), Error::kOk);
  EXPECT_EQ(Bytes({read.data(), number_of_modules_}),
            Bytes({kRowValues.data(), number_of_modules_}));
}

/*!
 * Test that the row of the last module, which is the first in a chain of one,
 * is its byte of the row set.
 */
TEST_P(ChainLengthTest, RowOfTheLastModuleIsItsByte) {
  matrix_.SetRow(Y{2}, kRowValues);

  Byte const last{
      matrix_.GetRow(Module{static_cast<uint8_t>(number_of_modules_ - 1)}, 2)
          .GetValue()};

  EXPECT_EQ(last, kRowValues[number_of_modules_ - 1u]);
}

/*!
 * Test that a text shifts in from the right edge of this chain and ends with
 * the space behind its last char; of "Hi", 7F 08 08 7F, the space, 44 7D 40,
 * the last module shows all but the first column.
 */
TEST_P(ChainLengthTest, TextShiftEndsWithTheSpaceBehindItsLastChar) {
  ASSERT_EQ(matrix_.SetTextWithShift("Hi").GetError(), Error::kOk);

  ShiftUntilReady(matrix_);

  EXPECT_EQ(matrix_.GetState(), State::kReady);
  EXPECT_EQ(
      RightEdge(matrix_, 8),
      (std::vector<uint8_t>{0x08, 0x08, 0x7F, 0x00, 0x44, 0x7D, 0x40, 0x00}));
}

/*!
 * Test that the answer to picture is as long as two hex digits for every
 * column, after "picture=" and before the line's end.
 */
TEST_P(ChainLengthTest, PictureAnswersEveryColumn) {
  Command command;
  TextPrint answer;

  FeedLine(command, matrix_, "picture\n", answer);

  EXPECT_EQ(answer.text.size(), 8u + (2u * number_of_columns_) + 2u);
}

INSTANTIATE_TEST_SUITE_P(
    Lengths, LongChainTest,
    ::testing::Combine(::testing::Values(uint8_t{3}, uint8_t{6}),
                       ::testing::ValuesIn(kMatrixOrientations),
                       ::testing::Values(ModuleType::kDr0Cr0Rr1)),
    ChainName);

/*!
 * Test that a row read into one byte is refused as out of range in a chain of
 * more modules, as a row needs a byte for each module.
 */
TEST_P(LongChainTest, GetRowIntoOneByteIsRefused) {
  array<Byte, 1> read{};

  Error const error{matrix_.GetRow(Y{2}, read).GetError()};

  EXPECT_EQ(error, Error::kOutOfRange);
}

/*!
 * Test that a row of one byte is drawn as far as it reaches, the first module,
 * and leaves the others.
 */
TEST_P(LongChainTest, SetRowOfOneByteLeavesTheOtherModules) {
  array<Byte, 1> const one{{Byte{0xFF}}};

  matrix_.SetRow(Y{3}, one);

  EXPECT_EQ(matrix_.GetRow(Module{0}, 3).GetValue(), Byte{0xFF});
  EXPECT_EQ(matrix_.GetRow(Module{1}, 3).GetValue(), Byte{0x00});
}

class OneModuleChainTest : public ChainLengthTest {};

INSTANTIATE_TEST_SUITE_P(
    Lengths, OneModuleChainTest,
    ::testing::Combine(::testing::Values(uint8_t{1}),
                       ::testing::ValuesIn(kMatrixOrientations),
                       ::testing::Values(ModuleType::kDr0Cr0Rr1)),
    ChainName);

/*!
 * Test that a row read into one byte is taken in a chain of one module, where
 * one byte is the whole row.
 */
TEST_P(OneModuleChainTest, GetRowIntoOneByteIsTaken) {
  array<Byte, 1> read{};

  Error const error{matrix_.GetRow(Y{2}, read).GetError()};

  EXPECT_EQ(error, Error::kOk);
}

// The mapping changes a pair of modules at a time, m and n - 1 - m; the picture
// has to stay for every pair, from every mapping to every other
using MappingChange = std::tuple<uint8_t, MatrixOrientation, ModuleType,
                                 MatrixOrientation, ModuleType>;
using MappingChangeTest = ChainFixture<MappingChange>;

std::string MappingChangeName(
    ::testing::TestParamInfo<MappingChange> const& info) {
  return std::to_string(std::get<0>(info.param)) + "modules_from_" +
         MappingName(std::get<1>(info.param), std::get<2>(info.param)) +
         "_to_" + MappingName(std::get<3>(info.param), std::get<4>(info.param));
}

INSTANTIATE_TEST_SUITE_P(
    Lengths, MappingChangeTest,
    ::testing::Combine(::testing::Values(uint8_t{1}, uint8_t{3}, uint8_t{6}),
                       ::testing::ValuesIn(kMatrixOrientations),
                       ::testing::ValuesIn(kModuleTypes),
                       ::testing::ValuesIn(kMatrixOrientations),
                       ::testing::ValuesIn(kModuleTypes)),
    MappingChangeName);

/*!
 * Test that the picture stays when the mapping changes: it is drawn in the
 * first mapping and read in the second.
 */
TEST_P(MappingChangeTest, PictureStaysWhenTheMappingChanges) {
  DrawPattern(matrix_);

  matrix_.SetMatrixOrientation(std::get<3>(GetParam()));
  matrix_.SetModuleType(std::get<4>(GetParam()));

  EXPECT_EQ(ShownPicture(matrix_), Pattern());
}

}  // namespace
}  // namespace max_matrix
