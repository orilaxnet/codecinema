// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// stock.h - reads people/people.dat (built into the program): the base body, its shapes, its skeleton, skins and garments. Inner part. Sources: NOTICE
#pragma once
#include "tex.h"
struct Stock {
  struct Bone { string name; int parent; vector<int> head, tail; };
  struct Shape { vector<int> i; vector<V> d; };
  struct Garment { vector<V2> uv; vector<std::array<int, 4>> f, ft; vector<std::array<int, 3>> on; vector<std::array<float, 3>> w; vector<V> off; int sx[3][2]; float sl[3]; vector<char> hides; }; // tied to three points of the body each
  vector<V> v; vector<V2> vt; vector<std::array<int, 4>> f, ft; vector<u8> g; vector<string> groups, units; vector<Bone> bones;
  vector<std::array<int, 8>> wi; vector<std::array<float, 8>> ww; vector<int> unitBone; vector<vector<Q>> unit; // turn of unitBone[k] in unit u
  int group(const string& n) const; int bone(const string& n) const; int unitOf(const string& n) const;
  const Shape* shape(const string& n) const;                   // nullptr: there is none
  vector<string> shapes() const; const Garment* garment(const string& n) const;
  Img<V> picture(const string& n) const;                       // sRGB values 0..1, top row first; empty when missing
  bool has(const string& n) const;
};
const Stock& stock();
