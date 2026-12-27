// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// measure.cpp - measures the eight faces of the tests on their meshes and says whether they lie where faces do
#include "../engine/engine.h"
#include "../engine/human_in.h"
#include "cast8.h"
int main() { int bad = 0; const char* N[8] = {"girl 7", "woman 24", "man 26", "woman 46", "man 48", "woman 76", "man 74", "man 33"}; auto P = eight(); vector<vector<float>> all;
  printf("%-10s %9s %14s %12s %12s %12s %10s %7s\n", "person", "eye line", "between eyes", "mouth/eye", "ear top", "ear base", "head, cm", "heads");
  for (int k = 0; k < 8; k++) { Figure f; f.build(P[k]); auto& R = f.rest; const float s = f.grown;
    auto& C = eye_corners(); float w = .5f * (fabsf(R[C[1]].x - R[C[0]].x) + fabsf(R[C[3]].x - R[C[2]].x)), gap = fabsf(R[C[2]].x - R[C[0]].x), mouth = fabsf(R[7185].x) * 2, head = f.crown.y - f.chinY, line = (f.eyeY - f.chinY) / head, top = R[11994].y, base = R[12329].y; bool kid = P[k].age < 14, ok = (kid || (line >= .47f && line <= .53f)) && gap / w >= .9f && gap / w <= 1.15f && mouth / w >= 1.3f && mouth / w <= 1.7f && top < f.browC.y + (kid ? .010f : .006f) * s && base > f.noseY - (kid ? .010f : .006f) * s; float tall = f.crown.y / head; ok = ok && (kid || (tall >= 7 && tall <= 8)); bad += !ok;
    printf("%-10s %9.3f %14.2f %12.2f %9.1f mm %9.1f mm %10.1f %7.2f  %s\n", N[k], line, gap / w, mouth / w, (top - f.browC.y) * 1000, (base - f.noseY) * 1000, head * 100, tall, ok ? "good" : "NOT GOOD"); all.push_back({line, gap / w, mouth / w, (f.browC.y - f.noseY) / head, (f.mouthY - f.chinY) / head, fabsf(R[11994].x) * 2 / head}); }
  printf("ear top against the brow, ear base against the base of the nose: 0 = the same height\n%s\n", bad ? "NOT GOOD" : "ALL GOOD"); return bad; }
