// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// cast.h - how the film uses people. Inner part.
#pragma once
#include "people.h"
#include "trace.h"
void build_actor(Actor& a, const string& cache); void swing_sleeves(Actor& a, float dt); void place_actor(Actor& a, World& w, const X now[2], const X then[2], float dt);
