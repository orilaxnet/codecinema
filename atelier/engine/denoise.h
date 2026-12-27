// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// denoise.h - a clean picture from few rays: Open Image Denoise, if ./libs.sh has fetched it. Inner part.
#pragma once
#include "core.h"
struct Clean { int on = 0 /*0 off, 1 denoise*/, quality = 3 /*1 fast, 2 balanced, 3 high*/; bool plain = false /*the library alone, without what clean_picture does round it*/; };
bool can_denoise();                    // was the library there when this was built?
struct Traced { Img<V>& light; const Img<V>&albedo, &normal; const Img<float>&squares /*sum of the squared brightness of the rays*/, &rays /*how many*/, &thin; }; // a picture as it was traced; light is replaced
Img<float> thin_things(const Img<V>& normal, const Img<float>& rays); // 0..1: hair, grass, whatever is thinner than a pixel; normal = sum over the rays
void clean_picture(Traced t, const Clean& how); void warm_up(int w, int h, const Clean& how); // once, before the first picture
bool save_npy(const string& name, const float* d, int h, int w, int c); // numbers for tests: numpy reads them
