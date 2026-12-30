// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * A switch set to STD_ON, as it was before the switches were 1 and 0
 * (roadmap.md item 48): the name is gone, #if reads it as 0, and the library
 * would bit bang where the sketch meant SPI, without a word.
 */
// Expected: STD_ON

#define MAXMATRIX_USE_SPI STD_ON

#include "MaxMatrix.h"
