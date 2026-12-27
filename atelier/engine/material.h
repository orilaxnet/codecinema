// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// material.h - materials from a few numbers over tiling textures. All take a colour first. Change one with .worn(.5).sized(.2) ...; each call gives a new material.
#pragma once
#include "mesh.h"
struct Tex; // a tiling picture with relief
struct Surf { V p, n, gn, alb, emit; float rough = .8f, spec = .04f, cav = 1; V ref /*point in the thing's own frame*/, on /*normal before relief*/; float metal = 0, edge = 0; bool back = false; V seen /*glow for the eye only*/; V2 uv; float wet = 0, soft = 0 /*light goes in and comes out beside: skin*/; };
struct Material { const Tex* t = nullptr; float per = 1 /*metres per repeat*/, bump = 1, rough = .8f, spec = .04f, metal = 0, wear = 0; float soft = 0, wet = 0 /*how much brighter lamps are seen in it*/; bool glass = false, uv = false; V tint{1}, emit, seen, dust{.72f, .66f, .56f}; std::function<void(Surf&, float)> more; };
vector<Material>& materials();
Mat material(const Material& m);
// a tiling texture: f(u, v, colour) with u, v in 0..1 returns the height 0..1 and may change colour (1 = the material's colour). Use noise with a period so that it tiles.
const Tex* tile(const string& name, int n, float relief, const std::function<float(float, float, V&)>& f);
const Tex* picture(const string& rgb_file, const string& height_file, int w, int h, float relief); // raw bytes, top row first
void lay(Surf& s, const Tex* t, float u, float v, float px_per_uv, float relief = 1); // inside a look(): puts a picture on the surface

Mat plain(Colour c, float rough = .6f);   Mat plaster(Colour c = 0xcfc3ac);   Mat stone(Colour c = 0xb5a68c);     Mat broken(Colour c = 0xc9bca6); // fresh break
Mat brick(Colour c = 0xa4583a);           Mat wood(Colour c = 0x86684a);      Mat earth(Colour c = 0x6d5a40);     Mat tiles(Colour c = 0x94664c, float size = .3f);
Mat concrete(Colour c = 0xb0afaa);
Mat metal(Colour c = 0x8d8a86, float rough = .32f); Mat cloth(Colour c = 0xd6cab2); Mat skin(Colour c = 0xc48a62); Mat glass(Colour tint = 0xf2f8f6);
Mat glowing(Colour c, float strength = 5); Mat vertex_paint(float rough = .5f);  // colours come from the mesh
