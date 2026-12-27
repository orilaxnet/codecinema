// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// fresh.cpp - the drawing with the new switches, kept in a file of its own (see the head of render.h).
#define FRESH
#include "render.h"
Img<V> frame_new(const void* renderer, const Cam& c0, const Cam& c1, int W, int H, u64 seed) { return static_cast<const Fresh*>(renderer)->frame(c0, c1, W, H, seed); }
