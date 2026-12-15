// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* Tests of the MAX7219 model in test/model/, against the datasheet rather than
 * against the library.
 *
 * The library tests take the model's word for what is lit, so a mistake here
 * would hide one there. */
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

// Three chips, so that the middle one tells the order from a swap of two.
TEST(Max7219Test, FirstPairSentEndsUpAtTheFarEnd) {
  Max7219Chain chain{ChainInNormalOperation(3)};

  SendFrame(chain, {{0x01, 0x11}, {0x01, 0x22}, {0x01, 0x33}});

  EXPECT_EQ(chain.chips[2].digit[0], 0x11);
  EXPECT_EQ(chain.chips[1].digit[0], 0x22);
  EXPECT_EQ(chain.chips[0].digit[0], 0x33);
}

/* the chip at the far end still holds a pair of the frame before and latches it
 * again */
TEST(Max7219Test, ShortFrameLatchesWhatIsLeftInTheChain) {
  Max7219Chain chain{ChainInNormalOperation(2)};
  SendFrame(chain, {{0x01, 0xAA}, {0x02, 0xBB}});

  SendFrame(chain, {{0x03, 0xCC}});

  EXPECT_EQ(chain.chips[0].digit[2], 0xCC);
  EXPECT_EQ(chain.chips[1].digit[1], 0xBB);
}

/* the register shifts bit by bit: a frame one bit short, as bit banging could
 * send it, latches every pair one bit to the right - 0x02 0x22 as digit 0 with
 * 0x11 */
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

// Register 00, with a value that would light a digit.
TEST(Max7219Test, NoOpChangesNothing) {
  Max7219Chain chain{ChainInNormalOperation(2)};
  SendFrame(chain, {{0x01, 0x11}, {0x01, 0x22}});

  SendFrame(chain, {{0x00, 0xFF}, {0x00, 0xFF}});

  EXPECT_EQ(chain.chips[1].digit[0], 0x11);
  EXPECT_EQ(chain.chips[0].digit[0], 0x22);
}

// The datasheet leaves the upper four bits open; F1 is digit 0 as 01 is.
TEST(Max7219Test, OnlyTheLowNibbleOfTheAddressCounts) {
  Max7219Chain chain{ChainInNormalOperation(1)};

  SendFrame(chain, {{0xF1, 0x5A}});

  EXPECT_EQ(chain.chips[0].digit[0], 0x5A);
}

// A chain reset and sent nothing, as before Init() of the library.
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

// The digit is taken, but the chip is still shut down.
TEST(Max7219Test, DigitAfterPowerUpIsDark) {
  Max7219Chain chain;
  chain.Reset(1);

  SendFrame(chain, {{0x01, 0xFF}});

  EXPECT_EQ(chain.chips[0].Segments(0), 0x00);
}

// Register 0C with 0; the digit was shown before.
TEST(Max7219Test, ShutdownBlanksTheDigits) {
  Max7219Chain chain{ChainInNormalOperation(1)};
  SendFrame(chain, {{0x01, 0x81}});

  SendFrame(chain, {{0x0C, 0x00}});

  EXPECT_EQ(chain.chips[0].Segments(0), 0x00);
}

// The digit is not sent again after the shutdown.
TEST(Max7219Test, NormalOperationShowsTheDigitsKeptInShutdown) {
  Max7219Chain chain{ChainInNormalOperation(1)};
  SendFrame(chain, {{0x01, 0x81}});
  SendFrame(chain, {{0x0C, 0x00}});

  SendFrame(chain, {{0x0C, 0x01}});

  EXPECT_EQ(chain.chips[0].Segments(0), 0x81);
}

/* a scan limit of 2 shows digits 0 to 2: digit 2 is register 03 */
TEST(Max7219Test, DigitAtTheScanLimitIsShown) {
  Max7219Chain chain{ChainInNormalOperation(1)};
  SendFrame(chain, {{0x03, 0xFF}});

  SendFrame(chain, {{0x0B, 0x02}});

  EXPECT_EQ(chain.chips[0].Segments(2), 0xFF);
}

// The same limit, with digit 3, register 04.
TEST(Max7219Test, DigitBeyondTheScanLimitIsDark) {
  Max7219Chain chain{ChainInNormalOperation(1)};
  SendFrame(chain, {{0x04, 0xFF}});

  SendFrame(chain, {{0x0B, 0x02}});

  EXPECT_EQ(chain.chips[0].Segments(3), 0x00);
}

/* the display test lights every LED, even in shutdown after power-up: the
 * first and the last digit */
TEST(Max7219Test, EveryLedLightsEvenInShutdown) {
  Max7219Chain chain;
  chain.Reset(1);

  SendFrame(chain, {{0x0F, 0x01}});

  EXPECT_EQ(chain.chips[0].Segments(0), 0xFF);
  EXPECT_EQ(chain.chips[0].Segments(7), 0xFF);
}

// The digit is empty, and the chip still shut down.
TEST(Max7219Test, DigitIsDarkAgainAfterEveryLedWasLit) {
  Max7219Chain chain;
  chain.Reset(1);
  SendFrame(chain, {{0x0F, 0x01}});

  SendFrame(chain, {{0x0F, 0x00}});

  EXPECT_EQ(chain.chips[0].Segments(0), 0x00);
}

/* decode mode 01 decodes digit 0 alone: 85 is DP, 0x80, and '5', 0x5B */
TEST(Max7219Test, CodeBDecodesASelectedDigit) {
  Max7219Chain chain{ChainInNormalOperation(1)};
  SendFrame(chain, {{0x09, 0x01}});

  SendFrame(chain, {{0x01, 0x85}});

  EXPECT_EQ(chain.chips[0].Segments(0), 0xDBu);
}

// The same decode mode, with digit 1, which shows its bits as they are.
TEST(Max7219Test, CodeBLeavesADigitNotSelected) {
  Max7219Chain chain{ChainInNormalOperation(1)};
  SendFrame(chain, {{0x09, 0x01}});

  SendFrame(chain, {{0x02, 0x85}});

  EXPECT_EQ(chain.chips[0].Segments(1), 0x85);
}

// F7 is the intensity 7, as the register has four bits.
TEST(Max7219Test, IntensityKeepsFourBits) {
  Max7219Chain chain{ChainInNormalOperation(1)};

  SendFrame(chain, {{0x0A, 0xF7}});

  EXPECT_EQ(chain.chips[0].intensity, 0x07);
}

INSTANTIATE_TEST_SUITE_P(Wirings, WiringTest,
                         ::testing::ValuesIn(kMax7219Wirings),
                         CaseName<Max7219Wiring>);

// A segment that lit none or two would be a wiring no module has.
TEST_P(WiringTest, EverySegmentLightsOneLed) {
  std::vector<size_t> const counts{LedsPerSegment(GetParam())};

  EXPECT_EQ(counts, std::vector<size_t>(64, 1));
}

// With the test above, the 64 segments are the 64 LEDs.
TEST_P(WiringTest, NoTwoSegmentsLightTheSameLed) {
  std::vector<Led> leds{LedOfEverySegment(GetParam())};

  std::sort(leds.begin(), leds.end());

  EXPECT_EQ(std::unique(leds.begin(), leds.end()), leds.end());
}

/* Digit 0, segment bit 0, where MD_MAX72XX's setPoint() puts it, with its
 * column 0 on the right. */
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

// One LED in a corner tells the four wirings apart.
TEST_P(NamedWiringTest, LightsTheLedOfMdMax72xx) {
  std::vector<Led> const leds{
      LitLeds(ChainWithOneSegment(1, 0, 0, 0), *GetParam().wiring)};

  EXPECT_EQ(leds, (std::vector<Led>{Led(GetParam().x, GetParam().y)}));
}

/* the first chip of the chain drives the module on the right */
TEST(Max7219Test, ChainRunsFromRightToLeft) {
  Max7219Chain const chain{ChainWithOneSegment(2, 0, 0, 0)};

  std::vector<Led> const leds{LitLeds(chain, kMax7219WiringFc16)};

  EXPECT_EQ(leds, (std::vector<Led>{Led(15, 0)}));
}

/* upside down, the chain starts on the left and the LED is in the opposite
 * corner of its module */
TEST(Max7219Test, ChainUpsideDownRunsFromLeftToRight) {
  Max7219Chain const chain{ChainWithOneSegment(2, 0, 0, 0)};

  std::vector<Led> const leds{LitLeds(chain, kMax7219WiringFc16, true)};

  EXPECT_EQ(leds, (std::vector<Led>{Led(0, 7)}));
}

// The library sends the pair of module 0, the leftmost, first.
TEST(Max7219Test, ChipAtTheLeftColumnIsTheLastOfTheChain) {
  Max7219Chain const chain{ChainInNormalOperation(2)};

  Max7219 const& chip{chain.ChipAt(0)};

  EXPECT_EQ(&chip, &chain.chips[1]);
}

// The last column of a chain of two.
TEST(Max7219Test, ChipAtTheRightColumnIsTheFirstOfTheChain) {
  Max7219Chain const chain{ChainInNormalOperation(2)};

  Max7219 const& chip{chain.ChipAt(15)};

  EXPECT_EQ(&chip, chain.chips.data());
}

// Turned, the board has its first chip on the left.
TEST(Max7219Test, ChipAtTheLeftColumnUpsideDownIsTheFirstOfTheChain) {
  Max7219Chain const chain{ChainInNormalOperation(2)};

  Max7219 const& chip{chain.ChipAt(0, true)};

  EXPECT_EQ(&chip, chain.chips.data());
}

}  // namespace
