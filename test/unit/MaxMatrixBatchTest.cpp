// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// Batch: auto update held off for a block, and put back as it was.

#include "MaxMatrixBatch.h"

#include <gtest/gtest.h>
#include <stdint.h>

#include "Arduino.h"
#include "test/support/MaxMatrixTestSupport.h"
#include "test/support/fixtures/unit/MaxMatrixBatchFixture.h"

namespace max_matrix {
namespace {

/*!
 * Test that auto update is off inside the block of a batch, read within the
 * block, as its end turns it on again.
 */
TEST_F(MaxMatrixBatchTest, TurnsAutoUpdateOffForItsBlock) {
  bool auto_update_inside{true};

  {
    Batch const batch{matrix_};
    auto_update_inside = matrix_.GetAutoUpdate();
  }

  EXPECT_FALSE(auto_update_inside);
}

/*!
 * Test that auto update is on again after the block of a batch, as it was
 * before: a matrix starts with auto update on.
 */
TEST_F(MaxMatrixBatchTest, PutsAutoUpdateBackAtTheEndOfItsBlock) {
  {
    Batch const batch{matrix_};
  }

  EXPECT_TRUE(matrix_.GetAutoUpdate());
}

/*!
 * Test that a dot drawn inside the block of a batch sends no frame, though it
 * would go out at once without the batch.
 */
TEST_F(MaxMatrixBatchTest, SendsNothingInsideItsBlock) {
  int32_t const frames_before{mock::frames};
  int32_t frames_inside{0};

  {
    Batch const batch{matrix_};
    matrix_.SetDot(Point{X{0}, Y{0}}, true);
    frames_inside = mock::frames;
  }

  EXPECT_EQ(frames_inside, frames_before);
}

/*!
 * Test that the end of the block sends each changed column of a module once:
 * two frames for columns 0 and 3 here.
 */
TEST_F(MaxMatrixBatchTest, SendsAtTheEndOfItsBlock) {
  int32_t const frames_before{mock::frames};

  {
    Batch const batch{matrix_};
    matrix_.SetDot(Point{X{0}, Y{0}}, true);
    matrix_.SetDot(Point{X{3}, Y{2}}, true);
  }

  EXPECT_EQ(mock::frames - frames_before, 2);
}

/*!
 * Test that nested batches send at the end of the outermost: the inner batch
 * puts back the state it found, which the outer one had turned off, so that
 * nothing is sent before the outer block ends.
 *
 * - Draw a dot inside the inner block, and another after it in the outer.
 * - Expect no frame when the inner block ends.
 * - Expect a frame for each of the two changed columns once the outer ends.
 */
TEST_F(MaxMatrixBatchTest, NestedBatchesSendAtTheOutermost) {
  int32_t const frames_before{mock::frames};
  int32_t frames_after_inner{0};

  {
    Batch const outer{matrix_};
    {
      Batch const inner{matrix_};
      matrix_.SetDot(Point{X{1}, Y{1}}, true);
    }
    frames_after_inner = mock::frames;
    matrix_.SetDot(Point{X{2}, Y{2}}, true);
  }

  EXPECT_EQ(frames_after_inner, frames_before);
  EXPECT_EQ(mock::frames - frames_before, 2);
}

/*!
 * Test that a batch inside a sketch that sends with Update() itself leaves auto
 * update off, as it found it.
 */
TEST_F(MaxMatrixBatchTest, KeepsAutoUpdateOffThatWasOff) {
  matrix_.SetAutoUpdate(false);

  {
    Batch const batch{matrix_};
  }

  EXPECT_FALSE(matrix_.GetAutoUpdate());
}

}  // namespace
}  // namespace max_matrix
