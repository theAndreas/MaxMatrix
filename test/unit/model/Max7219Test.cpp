// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Tests of the MAX7219 model in test/model/, against the datasheet rather than
 * against the library.
 *
 * The library tests take the model's word for what is lit, so a mistake here
 * would hide one there.
 */
#include "Max7219.h"

#include <gtest/gtest.h>
#include <stddef.h>
#include <stdint.h>

#include <algorithm>
#include <array>
#include <vector>

#include "Utility/Bit.h"
#include "test/support/CaseName.h"
#include "test/support/fixtures/unit/model/Max7219Fixture.h"

namespace {

using max_matrix::Bit;

/*!
 * Test that a frame to three chips puts its first pair in the chip at the far
 * end and its last in the first chip; three, so that the middle one tells the
 * order from a swap of two.
 */
TEST(Max7219Test, FirstPairSentEndsUpAtTheFarEnd) {
  Max7219Chain chain{ChainInNormalOperation(3)};

  SendFrame(chain, {{0x01, 0x11}, {0x01, 0x22}, {0x01, 0x33}});

  EXPECT_EQ(chain.chips[2].digit[0], 0x11);
  EXPECT_EQ(chain.chips[1].digit[0], 0x22);
  EXPECT_EQ(chain.chips[0].digit[0], 0x33);
}

/*!
 * Test that a frame of one pair to a chain of two latches it in the first chip,
 * while the chip at the far end still holds a pair of the frame before and
 * latches it again.
 */
TEST(Max7219Test, ShortFrameLatchesWhatIsLeftInTheChain) {
  Max7219Chain chain{ChainInNormalOperation(2)};
  SendFrame(chain, {{0x01, 0xAA}, {0x02, 0xBB}});

  SendFrame(chain, {{0x03, 0xCC}});

  EXPECT_EQ(chain.chips[0].digit[2], 0xCC);
  EXPECT_EQ(chain.chips[1].digit[1], 0xBB);
}

/*!
 * Test that the register shifts bit by bit: a frame one bit short, as bit
 * banging could send it, latches every pair one bit to the right, 0x02 0x22 as
 * digit 0 with 0x11.
 */
TEST(Max7219Test, FrameOneBitShortIsLatchedOneBitOff) {
  Max7219Chain chain{ChainInNormalOperation(1)};
  uint16_t const pair{0x0222};
  for (uint8_t bit{15}; bit >= 1; bit--) {
    chain.ShiftBit(Bit<uint16_t>::ReadBit(pair, bit));
  }

  chain.Latch();

  EXPECT_EQ(chain.chips[0].digit[0], 0x11);
  EXPECT_EQ(chain.chips[0].digit[1], 0x00);
}

/*!
 * Test that a no-op, register 00, with a value that would light a digit, leaves
 * the digits of both chips as they were.
 */
TEST(Max7219Test, NoOpChangesNothing) {
  Max7219Chain chain{ChainInNormalOperation(2)};
  SendFrame(chain, {{0x01, 0x11}, {0x01, 0x22}});

  SendFrame(chain, {{0x00, 0xFF}, {0x00, 0xFF}});

  EXPECT_EQ(chain.chips[1].digit[0], 0x11);
  EXPECT_EQ(chain.chips[0].digit[0], 0x22);
}

/*!
 * Test that address F1 is digit 0 as 01 is, as the datasheet leaves the upper
 * four bits open.
 */
TEST(Max7219Test, OnlyTheLowNibbleOfTheAddressCounts) {
  Max7219Chain chain{ChainInNormalOperation(1)};

  SendFrame(chain, {{0xF1, 0x5A}});

  EXPECT_EQ(chain.chips[0].digit[0], 0x5A);
}

/*!
 * Test that a chain reset and sent nothing, as before Init() of the library,
 * also has decode mode and display test off.
 */
TEST(Max7219Test, PowerUpIsShutDownWithOneDigitAndMinimumIntensity) {
  Max7219Chain chain;

  chain.Reset(1);

  Max7219 const& chip{chain.chips[0]};
  EXPECT_EQ(chip.shutdown, 0);
  EXPECT_EQ(chip.scan_limit, 0);
  EXPECT_EQ(chip.decode_mode, 0);
  EXPECT_EQ(chip.intensity, 0);
  EXPECT_EQ(chip.display_test, 0);
}

/*!
 * Test that a digit sent after power-up stays dark: the digit is taken, but the
 * chip is still shut down.
 */
TEST(Max7219Test, DigitAfterPowerUpIsDark) {
  Max7219Chain chain;
  chain.Reset(1);

  SendFrame(chain, {{0x01, 0xFF}});

  EXPECT_EQ(chain.chips[0].Segments(0), 0x00);
}

/*!
 * Test that shutdown, register 0C with 0, blanks a digit that was shown before.
 */
TEST(Max7219Test, ShutdownBlanksTheDigits) {
  Max7219Chain chain{ChainInNormalOperation(1)};
  SendFrame(chain, {{0x01, 0x81}});

  SendFrame(chain, {{0x0C, 0x00}});

  EXPECT_EQ(chain.chips[0].Segments(0), 0x00);
}

/*!
 * Test that normal operation after a shutdown shows the digit again, though the
 * digit is not sent again after the shutdown.
 */
TEST(Max7219Test, NormalOperationShowsTheDigitsKeptInShutdown) {
  Max7219Chain chain{ChainInNormalOperation(1)};
  SendFrame(chain, {{0x01, 0x81}});
  SendFrame(chain, {{0x0C, 0x00}});

  SendFrame(chain, {{0x0C, 0x01}});

  EXPECT_EQ(chain.chips[0].Segments(0), 0x81);
}

/*!
 * Test that a scan limit of 2 shows digits 0 to 2, digit 2 among them, which is
 * register 03.
 */
TEST(Max7219Test, DigitAtTheScanLimitIsShown) {
  Max7219Chain chain{ChainInNormalOperation(1)};
  SendFrame(chain, {{0x03, 0xFF}});

  SendFrame(chain, {{0x0B, 0x02}});

  EXPECT_EQ(chain.chips[0].Segments(2), 0xFF);
}

/*!
 * Test that a scan limit of 2 leaves digit 3, register 04, dark.
 */
TEST(Max7219Test, DigitBeyondTheScanLimitIsDark) {
  Max7219Chain chain{ChainInNormalOperation(1)};
  SendFrame(chain, {{0x04, 0xFF}});

  SendFrame(chain, {{0x0B, 0x02}});

  EXPECT_EQ(chain.chips[0].Segments(3), 0x00);
}

/*!
 * Test that the display test lights every LED, even in shutdown after power-up,
 * here of the first and the last digit.
 */
TEST(Max7219Test, EveryLedLightsEvenInShutdown) {
  Max7219Chain chain;
  chain.Reset(1);

  SendFrame(chain, {{0x0F, 0x01}});

  EXPECT_EQ(chain.chips[0].Segments(0), 0xFF);
  EXPECT_EQ(chain.chips[0].Segments(7), 0xFF);
}

/*!
 * Test that a digit is dark again once the display test ends, as the digit is
 * empty and the chip still shut down.
 */
TEST(Max7219Test, DigitIsDarkAgainAfterEveryLedWasLit) {
  Max7219Chain chain;
  chain.Reset(1);
  SendFrame(chain, {{0x0F, 0x01}});

  SendFrame(chain, {{0x0F, 0x00}});

  EXPECT_EQ(chain.chips[0].Segments(0), 0x00);
}

/*!
 * Test that decode mode 01, which decodes digit 0 alone, shows 85 as DP, 0x80,
 * and '5', 0x5B.
 */
TEST(Max7219Test, CodeBDecodesASelectedDigit) {
  Max7219Chain chain{ChainInNormalOperation(1)};
  SendFrame(chain, {{0x09, 0x01}});

  SendFrame(chain, {{0x01, 0x85}});

  EXPECT_EQ(chain.chips[0].Segments(0), 0xDBu);
}

/*!
 * Test that decode mode 01 leaves digit 1, which shows its bits, 85, as they
 * are.
 */
TEST(Max7219Test, CodeBLeavesADigitNotSelected) {
  Max7219Chain chain{ChainInNormalOperation(1)};
  SendFrame(chain, {{0x09, 0x01}});

  SendFrame(chain, {{0x02, 0x85}});

  EXPECT_EQ(chain.chips[0].Segments(1), 0x85);
}

/*!
 * Test that an intensity of F7 is taken as 7, as the register has four bits.
 */
TEST(Max7219Test, IntensityKeepsFourBits) {
  Max7219Chain chain{ChainInNormalOperation(1)};

  SendFrame(chain, {{0x0A, 0xF7}});

  EXPECT_EQ(chain.chips[0].intensity, 0x07);
}

INSTANTIATE_TEST_SUITE_P(Wirings, WiringTest,
                         ::testing::ValuesIn(kMax7219Wirings),
                         CaseName<Max7219Wiring>);

/*!
 * Test that every segment of each wiring lights one LED; a segment that lit
 * none or two would be a wiring no module has.
 */
TEST_P(WiringTest, EverySegmentLightsOneLed) {
  std::vector<size_t> const counts{LedsPerSegment(GetParam())};

  EXPECT_EQ(counts, std::vector<size_t>(64, 1));
}

/*!
 * Test that the 64 segments of each wiring light 64 different LEDs, so that,
 * with the test above, the 64 segments are the 64 LEDs.
 */
TEST_P(WiringTest, NoTwoSegmentsLightTheSameLed) {
  std::vector<Led> leds{LedOfEverySegment(GetParam())};

  std::sort(leds.begin(), leds.end());

  EXPECT_EQ(std::unique(leds.begin(), leds.end()), leds.end());
}

// Digit 0, segment bit 0, where MD_MAX72XX's setPoint() puts it, with its
// column 0 on the right.
struct NamedWiring {
  char const* name;
  Max7219Wiring const* wiring;
  uint16_t x;
  uint16_t y;
};

constexpr std::array<NamedWiring, 4> kNamedWirings{{
    {"FC16", &kMax7219WiringFc16, 7, 0},
    {"GENERIC", &kMax7219WiringGeneric, 7, 7},
    {"PAROLA", &kMax7219WiringParola, 0, 0},
    {"ICSTATION", &kMax7219WiringIcstation, 0, 7},
}};

class NamedWiringTest : public ::testing::TestWithParam<NamedWiring> {};

INSTANTIATE_TEST_SUITE_P(MdMax72xx, NamedWiringTest,
                         ::testing::ValuesIn(kNamedWirings),
                         CaseName<NamedWiring>);

/*!
 * Test that digit 0, segment bit 0, lights the LED where MD_MAX72XX's
 * setPoint() puts it in each of its four wirings; one LED in a corner tells the
 * four wirings apart.
 */
TEST_P(NamedWiringTest, LightsTheLedOfMdMax72xx) {
  std::vector<Led> const leds{
      LitLeds(ChainWithOneSegment(1, 0, 0, 0), *GetParam().wiring)};

  EXPECT_EQ(leds, (std::vector<Led>{Led(GetParam().x, GetParam().y)}));
}

/*!
 * Test that the first chip of a chain of two drives the module on the right:
 * its LED of digit 0, segment bit 0, is at 15, 0.
 */
TEST(Max7219Test, ChainRunsFromRightToLeft) {
  Max7219Chain const chain{ChainWithOneSegment(2, 0, 0, 0)};

  std::vector<Led> const leds{LitLeds(chain, kMax7219WiringFc16)};

  EXPECT_EQ(leds, (std::vector<Led>{Led(15, 0)}));
}

/*!
 * Test that upside down, the chain starts on the left and the LED is in the
 * opposite corner of its module, at 0, 7.
 */
TEST(Max7219Test, ChainUpsideDownRunsFromLeftToRight) {
  Max7219Chain const chain{ChainWithOneSegment(2, 0, 0, 0)};

  std::vector<Led> const leds{LitLeds(chain, kMax7219WiringFc16, true)};

  EXPECT_EQ(leds, (std::vector<Led>{Led(0, 7)}));
}

/*!
 * Test that the chip at column 0 is the last of a chain of two, as the library
 * sends the pair of module 0, the leftmost, first.
 */
TEST(Max7219Test, ChipAtTheLeftColumnIsTheLastOfTheChain) {
  Max7219Chain const chain{ChainInNormalOperation(2)};

  Max7219 const& chip{chain.ChipAt(0)};

  EXPECT_EQ(&chip, &chain.chips[1]);
}

/*!
 * Test that the chip at the last column of a chain of two, 15, is the first of
 * the chain.
 */
TEST(Max7219Test, ChipAtTheRightColumnIsTheFirstOfTheChain) {
  Max7219Chain const chain{ChainInNormalOperation(2)};

  Max7219 const& chip{chain.ChipAt(15)};

  EXPECT_EQ(&chip, chain.chips.data());
}

/*!
 * Test that the chip at column 0 of a board upside down is the first of the
 * chain, as turned, the board has its first chip on the left.
 */
TEST(Max7219Test, ChipAtTheLeftColumnUpsideDownIsTheFirstOfTheChain) {
  Max7219Chain const chain{ChainInNormalOperation(2)};

  Max7219 const& chip{chain.ChipAt(0, true)};

  EXPECT_EQ(&chip, chain.chips.data());
}

}  // namespace
