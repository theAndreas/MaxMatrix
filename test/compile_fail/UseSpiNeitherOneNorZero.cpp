// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// A switch that is neither 1 nor 0 (coding-style.md T-27, E-2): #if would take
// it for on, whatever the sketch meant by it.
// Expected: MAXMATRIX_USE_SPI

#define MAXMATRIX_USE_SPI 2

#include "MaxMatrix.h"
