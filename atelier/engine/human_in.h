// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// human_in.h - inside of a person. Inner part: scenes use human.h
#pragma once
#include "human.h"
#include "stock.h"
#include <map>
#include <mutex>
#include <deque>
struct Finer { vector<int> at, i; vector<float> w; vector<std::array<int, 4>> f, ft; vector<V2> vt; vector<int> from; };
struct Sheeted { Mesh mesh; vector<int> src, quad; };
struct Layer { vector<Finer> up; Sheeted s; vector<std::array<int, 4>> fine; vector<int> face0 /*first face each fine one comes from*/; int nLast = 0;
  void build(const vector<std::array<int, 4>>& F, const vector<std::array<int, 4>>& FT, const vector<V2>& vt, int nOld, int levels); void points(const vector<V>& base, vector<V>& out, vector<V>* nrm) const; };
// a place on the skin: three points of the fine skin and shares of them
struct Tie { int a, b, c; float u, v; };
struct Hairs { vector<V> p; vector<int> from /*first point of each strand, and the end*/; vector<float> wide, roll, shade; vector<Tie> tie; vector<V> nrm /*which way is outside at the root*/; int count() const { return int(from.size()) - 1; } Hairs() { from = {0}; } };
X tie_frame(const Tie& t, const vector<V>& p); // the place and turn of a bit of skin
inline bool& round_hair() { static bool b = false; return b; } // --round-hair
Mat hair_material(float shine); Mesh ribbons(const Hairs& h, Colour c, float grey, float volume); // two triangles per piece of a strand
// a garment cut from the surface of the body: its own points stand off the skin; every frame the cloth looks for its folds
struct Shell { Layer base /*fine points of the cloth out of the body's*/, show; vector<V> rest /*shell in the numbering of the body*/, start /*fine points at rest*/; struct Con { int a, b; float l, k; }; vector<Con> con; vector<float> near_, pin, far_, fold, start_fold /*where folds begin: the same in every frame*/; float sag = .0004f, quilt = 0; int rounds = 14; bool loose = true /*sleeves end before the hand and do not bend with it*/; float thick = .0025f; Mesh mesh; std::unique_ptr<Blas> tree; vector<std::array<int, 2>> rim; int body = 0; vector<V> last;
  void solve(const vector<V>& shell, const vector<V>& skin, vector<V>& out) const; };
// a skirt, the lower part of a coat: a grid that hangs from a line round the waist
struct Drape { int nu = 0, nv = 0; bool ring = true; vector<V> rest; vector<std::array<float, 5>> w /*pelvis, two thighs, two shins*/; vector<Shell::Con> con; vector<float> pin; Mesh mesh; std::unique_ptr<Blas> tree; float off = .012f; vector<std::array<int, 2>> hang /*the shell point that holds a point of the first row*/; };
struct Rigid { Mesh rest; int bone; std::unique_ptr<Blas> tree; };                          // hats, helmets
struct Bound { Mesh rest; vector<std::array<std::pair<int, float>, 4>> w; Mesh now; std::unique_ptr<Blas> tree; }; // follows bones: shoes, collars
struct Moment { vector<X> b; X palm[2]; float seat = -99; vector<V> v; X eye[2]; }; // a person at one instant: bones, points of the base body
struct Figure { Who who; vector<V> rest, J, K; Layer flesh, mouth; vector<char> mouthKind; Mesh eye, eyes[2]; V eyeC[2]; float eyeR[2]; int eyeBone[2], headBone; vector<int> lids; float grown = 1 /*size against the base body*/; std::unique_ptr<Blas> tFlesh, tMouth, tEye[2];
    float grain = 0 /*size of a pixel at the head, metres*/, keptHead = -1; Hairs head, fur /*brows, lashes, beard: go with the skin*/; Mesh headMesh, furMesh, furNow, headNow; bool hangs = false; std::unique_ptr<Blas> tHead, tFur; vector<V> skin0; vector<X> furRest; vector<int> furStrand, headStrand; vector<char> sector; Mesh quarter[4]; std::unique_ptr<Blas> tQuarter[4]; float chinY = 0, shoulderY = 0; V crown, chin, browC; float eyeY = 0, noseY = 0, mouthY = 0;
  void landmarks(); void grow(); void paint(); float scalp(V p, float wider = 0) const; void thin(const Mesh& all, const Hairs& h, float least, Mesh& out, vector<float>& scale, int whole = 0) const; int fine_ = 0; void show_hair(World& w, const Moment& a, const Moment& z, const vector<V>& sa, const vector<V>& sz, vector<std::function<void()>>& jobs);
  Outfit wear; std::deque<Shell> shells; std::deque<Drape> drapes; std::deque<Rigid> rigids; std::deque<Bound> bounds; vector<float> cover /*0 bare, 1 under cloth*/; vector<float> armS, armShare; float waistY = 0, hipY = 0, crotchY = 0; V neckC;
  struct Girth { static const int NH = 14, NA = 18; V a, b, x, y; float r[NH * NA]; void measure(const Figure& F, const vector<int>& pts, V A, V B); float at(float h, V o) const; } girth[4];
  struct ClothTie { int shell; Mesh rest, now; vector<int> at; std::unique_ptr<Blas> tree; }; std::deque<ClothTie> clothTies; int shellMat(Shell* s); void hats();
  float hangK = 0 /*how cloth falls from the chest: 1 straight down*/, hangTo = -99, creases = 0; int rimSmooth = 14; void sew(); float neckline(V p, float up, float tilt) const; Shell& shell(const std::function<float(int)>& inside, const std::function<V(int, V, V)>& shape, int smooth, Mat m, Colour c, bool loose, int finer = 1); void drape(float top, float bottom, float flare, float wide, float gap, Mat m, Colour c, float off); void bound(const Mesh& m, const std::function<void(V, std::array<std::pair<int, float>, 4>&)>& w); void show_clothes(World& w, const Moment& a, const Moment& z, vector<std::function<void()>>& jobs);
  void build(const Who& w, const Outfit& o = Outfit()); void rig(); void face_turns(const float* unit, vector<Q>& local) const; void hang(const vector<Q>& local, X root, vector<X>& b) const; void stance(const Human& h, vector<Q>& local, Moment& m) const; void hands(); void finger_turns(int side, const Fingers& f, vector<Q>& local) const; struct Hold { Fingers f; X at /*the thing, in the frame of the palm*/; }; Hold closed(int side, Grip g, float size) const; void hand_points(int side, const Fingers& f, vector<X>& b) const; mutable std::map<std::array<int, 3>, Hold> known; mutable std::mutex gate; X palm0[2] /*hand at rest*/; float upA, foA, thigh, shin, ankle; vector<int> handV[2]; V hip0; void skin(const vector<V>& r, const vector<X>& b, vector<V>& o) const; Moment solve(const Human& h) const; struct Put { Blas* b; X a, z; }; vector<Put> place; void show(World& w, const Moment& a, const Moment& z, vector<std::function<void()>>& jobs); };
const std::array<int, 4>& eye_corners(); vector<V> shape_of(const Who& w, float* size = nullptr); const vector<string>& forms(); // names of the shapes that expressions use
