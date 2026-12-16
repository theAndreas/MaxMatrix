// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// Interval: when a step of something that moves is due, from a clock the
// sketch reads, at 50 ms unless a test says otherwise.

#include "Interval/Interval.h"

#include <gtest/gtest.h>

namespace max_matrix {
namespace {

/*!
 * Test that an interval gives the milliseconds it is made with, the value a
 * sketch starts with.
 */
TEST(IntervalTest, GivesTheMillisecondsItIsMadeWith) {
  Interval const interval{50};

  EXPECT_EQ(interval.GetMs(), 50);
}

/*!
 * Test that a value set replaces the one the interval was made with.
 */
TEST(IntervalTest, GivesTheMillisecondsSetLast) {
  Interval interval{50};

  interval.SetMs(120);

  EXPECT_EQ(interval.GetMs(), 120);
}

/*!
 * Test that no step is due a millisecond before the first interval has passed:
 * the clock of a sketch starts at 0, and so does the interval, so the first
 * step comes one interval after the start.
 */
TEST(IntervalTest, IsNotDueBeforeTheFirstIntervalHasPassed) {
  Interval interval{50};

  EXPECT_FALSE(interval.IsDue(49));
}

/*!
 * Test that the first step is due at the first millisecond at which the first
 * interval has passed.
 */
TEST(IntervalTest, IsDueOnceTheFirstIntervalHasPassed) {
  Interval interval{50};

  EXPECT_TRUE(interval.IsDue(50));
}

/*!
 * Test that the second step is not due one millisecond before it, counted from
 * the first.
 */
TEST(IntervalTest, IsNotDueBeforeTheNextIntervalHasPassed) {
  Interval interval{50};
  ASSERT_TRUE(interval.IsDue(1000));

  EXPECT_FALSE(interval.IsDue(1049));
}

/*!
 * Test that the second step is due at the first millisecond at which an
 * interval has passed since the first.
 */
TEST(IntervalTest, IsDueOnceTheNextIntervalHasPassed) {
  Interval interval{50};
  ASSERT_TRUE(interval.IsDue(1000));

  EXPECT_TRUE(interval.IsDue(1050));
}

/*!
 * Test that a check after loop() was held up is due once, not for each step it
 * missed.
 */
TEST(IntervalTest, IsDueOnceAfterALateCheck) {
  Interval interval{50};
  ASSERT_TRUE(interval.IsDue(1000));
  ASSERT_TRUE(interval.IsDue(1180));

  EXPECT_FALSE(interval.IsDue(1180));
}

/*!
 * Test that the interval counts from a late step, not from when it was due: no
 * step is due a millisecond before an interval has passed since the late one.
 */
TEST(IntervalTest, IsNotDueAnIntervalAfterTheMissedStep) {
  Interval interval{50};
  ASSERT_TRUE(interval.IsDue(1000));
  ASSERT_TRUE(interval.IsDue(1180));

  EXPECT_FALSE(interval.IsDue(1229));
}

/*!
 * Test that the step after a late one is due at the first millisecond at which
 * an interval has passed since the late step.
 */
TEST(IntervalTest, IsDueAnIntervalAfterTheLateStep) {
  Interval interval{50};
  ASSERT_TRUE(interval.IsDue(1000));
  ASSERT_TRUE(interval.IsDue(1180));

  EXPECT_TRUE(interval.IsDue(1230));
}

/*!
 * Test that an interval of 0 is due on every check: no time passes between the
 * two checks, and the second is due as well.
 */
TEST(IntervalTest, ZeroIsDueOnEveryCheck) {
  Interval interval{0};
  ASSERT_TRUE(interval.IsDue(1000));

  EXPECT_TRUE(interval.IsDue(1000));
}

/*!
 * Test that a new interval counts from the last step, as the old one did: no
 * step is due a millisecond before it has passed, and one is due once it has.
 */
TEST(IntervalTest, NewMillisecondsCountFromTheLastStep) {
  Interval interval{50};
  ASSERT_TRUE(interval.IsDue(1000));

  interval.SetMs(120);

  EXPECT_FALSE(interval.IsDue(1119));
  EXPECT_TRUE(interval.IsDue(1120));
}

/*!
 * Test that an interval beyond 16 bits is kept whole: a uint16_t took 70000 as
 * 4464, with no more than a warning in a sketch, as Arduino compiles with
 * -Wno-error=narrowing.
 */
TEST(IntervalTest, KeepsAnIntervalBeyondSixteenBits) {
  Interval interval{70000};
  ASSERT_TRUE(interval.IsDue(70000));

  EXPECT_EQ(interval.GetMs(), 70000u);
  EXPECT_FALSE(interval.IsDue(139999));
  EXPECT_TRUE(interval.IsDue(140000));
}

/*!
 * Test that the interval is counted across the overflow of millis() after 49.7
 * days (H-2): a step 50 ms after 0xFFFFFFF0 comes at 0x22, and none at
 * 0xFFFFFFFF, where a comparison with the sum, which wraps first, is due.
 */
TEST(IntervalTest, IsNotDueJustBeforeTheClockWraps) {
  Interval interval{50};
  ASSERT_TRUE(interval.IsDue(0xFFFFFFF0u));

  EXPECT_FALSE(interval.IsDue(0xFFFFFFFFu));
}

/*!
 * Test that no step is due one millisecond before it, with the clock past its
 * overflow.
 */
TEST(IntervalTest, IsNotDueBeforeTheIntervalHasPassedAcrossTheWrap) {
  Interval interval{50};
  ASSERT_TRUE(interval.IsDue(0xFFFFFFF0u));

  EXPECT_FALSE(interval.IsDue(0x21u));
}

/*!
 * Test that the step past the overflow of the clock is due at the first
 * millisecond at which the interval has passed.
 */
TEST(IntervalTest, IsDueOnceTheIntervalHasPassedAcrossTheWrap) {
  Interval interval{50};
  ASSERT_TRUE(interval.IsDue(0xFFFFFFF0u));

  EXPECT_TRUE(interval.IsDue(0x22u));
}

}  // namespace
}  // namespace max_matrix
