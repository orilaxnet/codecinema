// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// human.h - believable people from a few numbers. MANUAL.md, chapter "People", explains it.
#pragma once
#include "mesh.h"
#include "people.h"
enum HairStyle { SHORT_HAIR, LONG_STRAIGHT, LONG_WAVY, TIGHT_CURLS, TIED_BACK, BALD_RIM, SHAVED, BOB };
struct Who { // a person from a few numbers
  float age = 32 /*years, 5 to 90*/, woman = 0 /*0 man, 1 woman*/, weight = .5f, muscle = .5f /*0..1*/, height = 0 /*metres; 0 = usual for age and sex*/;
  float african = 0, asian = 0;                     // shape of the bones; what is left of 1 is european
  Colour skin = 0xe0b293, eyes = 0x5b4632; int seed = 1; float character = 1 /*0 = average face, 1 = as different as people are*/;
  HairStyle hair = SHORT_HAIR; Colour hair_colour = 0x3b2718; float hair_length = 1 /*of the usual length of the style*/, grey = 0, beard = 0 /*0..1 length*/, moustache = 0; float narrow = 0 /*metres that each shoulder comes in*/;
  vector<std::pair<string, float>> shape; };        // single traits: {"nose-hump", .6f}, {"chin-width", -.4f}; the list is in the manual
enum Top { T_SHIRT, SHIRT, SWEATER, JACKET, WINTER_JACKET, LONG_COAT, OLD_COAT /*17th century: wide skirts, linen collar and cuffs*/, DRESS, WORK_JACKET, ROBE };
enum Hat { NO_HAT, HELMET, KNITTED_CAP, BROAD_HAT, FLAT_CAP, HOOD }; enum Shoes { LOW_SHOES, BOOTS, BAREFOOT };
struct Outfit { Top top = SHIRT; Colour colour = 0x6f86a0, trousers = 0x3a3f4a, shoes = 0x33251c; Shoes kind = LOW_SHOES; Hat hat = NO_HAT; Colour hat_colour = 0xd8a21c, trim = 0xf0ebdf /*linen, fur, stripes*/; bool gloves = false; Colour glove = 0x26262a; float sleeve = 1 /*0 none, .35 short, 1 to the wrist*/, length = 1 /*of the usual length of a coat, dress, robe*/, loose = 1; bool belt = false; Colour belt_colour = 0x3b2618; int front = 0 /*1 jacket open over a shirt (trim) with a tie, 2 waistcoat over a shirt*/; Colour front_colour = 0x1c1a1e;
  Outfit() {} Outfit(Top t, Colour c, Colour trousers_ = 0x3a3f4a, Colour shoes_ = 0x33251c) : top(t), colour(c), trousers(trousers_), shoes(shoes_) { if (t == T_SHIRT) sleeve = .36f; if (t == WINTER_JACKET) kind = BOOTS; if (t == WORK_JACKET) kind = BOOTS; if (t == OLD_COAT) belt = false; }
  Outfit& with(Hat h, Colour c) { hat = h; hat_colour = c; return *this; } Outfit& mittens(Colour c = 0x26262a) { gloves = true; glove = c; return *this; } Outfit& boots(Colour c) { kind = BOOTS; shoes = c; return *this; } Outfit& belted(Colour c = 0x3b2618) { belt = true; belt_colour = c; return *this; } Outfit& trimmed(Colour c) { trim = c; return *this; } Outfit& shirt_and_tie(Colour tie = 0x1c1a1e, Colour linen = 0xe9e4d8) { front = 1; front_colour = tie; trim = linen; return *this; } Outfit& waistcoat(Colour c = 0x2c2a2c) { front = 2; front_colour = c; return *this; } Outfit& sleeves(float s) { sleeve = s; return *this; } Outfit& longer(float k) { length = k; return *this; } };
struct Figure; // inside of a person
// what a hand does. BAR, PEN, CUP_, BALL_: closes until the fingers touch a thing of that size (radius, metres); SHEET: thumb against fingers, size = thickness
enum Grip { OPEN_HAND, RELAXED, FIST_HAND, POINTING, HOLD_BAR, HOLD_PEN, HOLD_CUP, HOLD_SHEET, FLAT_HAND };
struct Fingers { float bend[5][3] = {}; float spread = .2f; }; // thumb first; thumb: towards the palm, root, tip
struct Stance { V hip{0, -1, 0} /*middle of the two hip joints, own frame; y < 0: upright*/; float tilt = 0 /*pelvis forward*/, roll = 0, yaw = 0, lean = 0 /*chest forward, with the pelvis*/, side = 0, twist = 0;
  V foot[2] = {{-.09f, 0, 0}, {.09f, 0, 0}} /*point of the sole under the ankle, own frame*/; float foot_yaw[2] = {-.15f, .15f}, foot_pitch[2] = {0, 0} /*heel up*/, foot_roll[2] = {0, 0}; V knee[2] = {{-.12f, .1f, 1}, {.12f, .1f, 1}} /*where knees point*/;
  bool set[2] = {false, false}; X hand[2] /*place of the thing in the hand, or of the palm*/; V hang[2] = {{-.105f, -.565f, .05f}, {.105f, -.565f, .05f}} /*a free hand: wrist from the shoulder, chest frame*/; V elbow[2] = {{-.45f, -.5f, -.9f}, {.45f, -.5f, -.9f}}; float swing[2] = {0, 0} /*turns a free hand about the forearm*/; Grip grip[2] = {RELAXED, RELAXED}; float size[2] = {.01f, .01f}, how[2] = {1, 1} /*0 free .. 1 at its target*/; float shrug = 0, seat = -99 /*height of what one sits on, in the world*/; };
struct Human {
  Who who; Outfit wear;
  // ---- how the person is at this moment; set in at(), all of it, every time
  bool show = true; V feet; float turn = 0; /*0 looks at +z*/ Stance pose; bool heads = false /*the head follows the look*/; float follow = .7f;
  // movements by name: each sets the whole pose; what comes after it changes it
  Human& stand(V at, float turn = 0, float t = 0);                         // t: seconds, for breathing and small shifts of weight
  Human& walk(V from, V to, float t, float t0, float t1, float turn_at_end = 99); // stands before t0 and after t1; planted feet do not slide
  Human& run(V from, V to, float t, float t0, float t1);
  Human& sit(V seat, float turn = 0, float t = 0, float down = 1, float floor = -99); // seat: middle of the front half of the seat; down 0..1 from standing to sitting; floor: height of the ground
  Human& kneel(V at, float turn = 0, bool both = false); Human& crouch(float k = 1);
  Human& bend(float forward, float side = 0, float twist = 0);              // radians, more or less of it
  Human& fall(V centre, float turn, float t);                               // in the air, arms and legs out
  Human& look(V at, float head = .7f);                                      // eyes, and that much of the turn by the head
  Human& hand(int side, X frame, Grip g = HOLD_BAR, float size = .012f);    // frame of the thing held: grip(point, along the bar, out of the palm)
  Human& part(int side, float k);                                           // after hand, reach, point, write: only so far on the way there, 0..1
  Human& gesture(float t, float k = 1);                                     // hands and head of somebody who talks
  Human& reach(int side, V point, V palm, V fingers, Grip g = FLAT_HAND);   // palm on a point; fingers: which way they point
  Human& point(int side, V target);                                         // the finger points at it, or touches it when it is near
  Human& write(int side, V tip, V towards_end, float radius = .0045f);      // holds a pen with its point on `tip`
  Human& fingers(int side, Grip g, float size = .012f); Human& elbow(int side, V towards);
  V before(V seat, float turn) const;                                       // where to stand before sitting down on it
  X palm(int side) const;                                                   // frame of the hand now: put the thing that is held here
  float arm() const, leg() const;                                           // metres
  float unit[64] = {}, form[40] = {}; V gaze{0, 1.6f, 5}; float eyes_up = 0, eyes_side = 0; float head_yaw = 0, head_pitch = 0, head_roll = 0;
  Human& muscle(const string& name, float k);          // one movement of the face alone, see the list in the manual
  Human& face(const string& expression, float k = 1); // adds: face("smile", .7f).face("blink", 1)
  Human& speak(float t, float loud = 1, int words = 1); // a talking mouth; other `words`, other sounds
  Human& blinks(float t);                              // now and then, by itself
  Human& calm();                                       // back to neutral
  // ---- to ask
  V at(const string& bone) const;                      // where a joint is
  std::shared_ptr<Figure> body; };
