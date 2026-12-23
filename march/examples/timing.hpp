// stands in for the timing.hpp that a film writes from its narration, so the examples compile by themselves
#pragma once
struct Sent { double t0, t1; const char* text; };
constexpr Sent S[] = {{0.0, 3.0, "First sentence."}, {3.2, 6.0, "Second sentence."}};
constexpr int NS = 2;
constexpr double VOICE_END = 6.0, DURATION = 7.2;
