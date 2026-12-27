// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// denoise.cpp - the bridge to Open Image Denoise. Without the library: a stub that says so.
#include "denoise.h"
bool save_npy(const string& name, const float* d, int h, int w, int c) { FILE* f = fopen(name.c_str(), "wb"); if (!f) { perror(name.c_str()); return false; } char b[200]; int n = snprintf(b, 200, "{'descr': '<f4', 'fortran_order': False, 'shape': (%d, %d, %d), }", h, w, c); string s(b, n); while ((s.size() + 11) % 64) s += ' '; s += '\n'; unsigned short l = (unsigned short)s.size(); fwrite("\x93NUMPY\x01\x00", 1, 8, f); fwrite(&l, 2, 1, f); fwrite(s.data(), 1, s.size(), f); fwrite(d, 4, size_t(h) * w * c, f); fclose(f); return true; }
// the blur of core.h, by whole rows: several times as fast
static void soft(Img<float>& a, float sigma) { const int r = max(1, int(sigma * 2.5f)), W = a.w, H = a.h; vector<float> k(r + 1); float s = 0; for (int i = 0; i <= r; i++) k[i] = expf(-.5f * sq(i / sigma)), s += i ? 2 * k[i] : k[i]; for (float& x : k) x /= s;
  Img<float> b(W, H); pfor(H, 16, [&](int y) { vector<float> p(W + 2 * r); const float* q = &a.at(0, y); for (int i = 0; i < r; i++) p[i] = q[0], p[W + r + i] = q[W - 1]; memcpy(&p[r], q, W * 4); float* o = &b.at(0, y); for (int x = 0; x < W; x++) o[x] = p[x + r] * k[0]; for (int i = 1; i <= r; i++) { const float *l = &p[r - i], *m = &p[r + i], w = k[i]; for (int x = 0; x < W; x++) o[x] += (l[x] + m[x]) * w; } });
  pfor(H, 16, [&](int y) { float* o = &a.at(0, y); const float* c = &b.at(0, y); for (int x = 0; x < W; x++) o[x] = c[x] * k[0]; for (int i = 1; i <= r; i++) { const float *l = &b.at(0, max(0, y - i)), *m = &b.at(0, min(H - 1, y + i)), w = k[i]; for (int x = 0; x < W; x++) o[x] += (l[x] + m[x]) * w; } }); }
// Found where the normal turns from every pixel to the next, all round; at an edge it turns on one line only.
Img<float> thin_things(const Img<V>& normal, const Img<float>& rays) { const int W = normal.w, H = normal.h; Img<float> o(W, H); pfor(H, 8, [&](int y) { for (int x = 0; x < W; x++) { V n = normal.at(x, y) / max(1.f, rays.at(x, y)); float s = 0; for (int k = 0; k < 2; k++) if (k ? y : x) { V d = n - normal.at(x - !k, y - k) / max(1.f, rays.at(x - !k, y - k)); s += fabsf(d.x) + fabsf(d.y) + fabsf(d.z); } o.at(x, y) = min(1.f, s); } }); soft(o, 2.5f); for (float& k : o.d) k = sstep(.5f, .8f, k); return o; }
#ifdef HAVE_OIDN
#include <OpenImageDenoise/oidn.h>
bool can_denoise() { return true; }
static void fault(OIDNDevice d, const char* what) { const char* m = nullptr; if (oidnGetDeviceError(d, &m) != OIDN_ERROR_NONE) { fprintf(stderr, "denoise, %s: %s\n", what, m ? m : "?"); exit(4); } }
// The device, its filters and the pictures they work on live as long as the program: making them costs more than using them.
struct Bench { OIDNDevice dev = nullptr; OIDNFilter f[4] = {} /*albedo, normal, picture with cleaned guides, picture with guides as they are*/; Img<V> in, albedo, normal, albedo1, normal1, out[2]; int quality = 0;
  void size(int w, int h, int q) { if (!dev) { dev = oidnNewDevice(OIDN_DEVICE_TYPE_CPU); oidnSetDeviceInt(dev, "numThreads", nthreads()); oidnSetDeviceBool(dev, "setAffinity", false); oidnCommitDevice(dev); fault(dev, "start"); }
    if (in.w == w && in.h == h && quality == q) return; quality = q; for (auto& k : f) if (k) oidnReleaseFilter(k), k = nullptr; for (Img<V>* k : {&in, &albedo, &normal, &albedo1, &normal1, &out[0], &out[1]}) *k = Img<V>(w, h);
    for (int i = 0; i < 4; i++) { f[i] = oidnNewFilter(dev, "RT"); auto pic = [&](const char* n, Img<V>& a) { oidnSetSharedFilterImage(f[i], n, a.d.data(), OIDN_FORMAT_FLOAT3, w, h, 0, sizeof(V), sizeof(V) * w); }; oidnSetFilterInt(f[i], "quality", q == 1 ? OIDN_QUALITY_FAST : q == 2 || (i < 2) ? OIDN_QUALITY_BALANCED : OIDN_QUALITY_HIGH);
      if (i == 0) pic("albedo", albedo), pic("output", albedo1); else if (i == 1) pic("normal", normal), pic("output", normal1); else { pic("color", in); pic("albedo", i == 2 ? albedo1 : albedo); pic("normal", i == 2 ? normal1 : normal); pic("output", out[i - 2]); oidnSetFilterBool(f[i], "hdr", true); oidnSetFilterBool(f[i], "cleanAux", i == 2); oidnSetFilterFloat(f[i], "inputScale", 1.f); /* a fixed scale: one found anew in every picture would make the light breathe */ } oidnCommitFilter(f[i]); } fault(dev, "filters"); }
  void run(int i) { oidnExecuteFilter(f[i]); fault(dev, "picture"); } };
static Bench b; void warm_up(int w, int h, const Clean& how) { b.size(w, h, how.quality); for (int i = 0; i < 4; i++) b.run(i); }
void clean_picture(Traced t, const Clean& how) { const int W = t.light.w, H = t.light.h; b.size(W, H, how.quality); auto each = [&](auto f) { pfor(H, 8, [&](int y) { for (int x = 0; x < W; x++) f(x, y); }); };
  each([&](int x, int y) { b.in.at(x, y) = t.light.at(x, y); b.albedo.at(x, y) = vmin(vmax(t.albedo.at(x, y), V(0)), V(1)); b.normal.at(x, y) = t.normal.at(x, y); }); b.run(0); b.run(1); b.run(2); if (how.plain) { t.light.d = b.out[0].d; return; }
  // Hair and grass: things thinner than a pixel. Cleaned guides lose them, so there the guides are taken as they are.
  double thin = 0; for (float k : t.thin.d) thin += k;
  if (thin > W * H * .0005) { b.run(3); each([&](int x, int y) { b.out[0].at(x, y) = mix(b.out[0].at(x, y), b.out[1].at(x, y), .7f * t.thin.at(x, y)); }); }
  // What the denoiser changed more than the noise of the rays can explain was a detail, not noise: the traced picture comes back there, by its share. Noise under 2 % is not seen and stays: with it stay weaves finer than a pixel.
  // v: noise of the traced picture, from the spread of its rays; they are spread evenly, so it is .6 of what throwing dice would give, and less among hair, where most of the spread is hair. e: what was changed.
  Img<float> v(W, H), e(W, H); each([&](int x, int y) { float n = t.rays.at(x, y), l = lum(t.light.at(x, y)), c = lum(b.out[0].at(x, y)), q = 1 / sq(c + .05f); v.at(x, y) = max(0.f, t.squares.at(x, y) / n - l * l) / max(1.f, n - 1) * q; e.at(x, y) = sq(l - c) * q; }); soft(v, 2); soft(e, 2);
  each([&](int x, int y) { float n = v.at(x, y) * (.6f - .32f * t.thin.at(x, y)), k = max(0.f, e.at(x, y) - n), w = sq(k / (k + max(0.f, n - sq(.02f)) + 1e-7f)), here = fabsf(lum(t.light.at(x, y)) - lum(b.out[0].at(x, y))) / (lum(b.out[0].at(x, y)) + .05f); if (here > 0) w *= min(1.f, (.012f + 2 * sqrtf(k)) / here); /* no single pixel stands out much more than its neighbours do */ t.light.at(x, y) = mix(b.out[0].at(x, y), t.light.at(x, y), w); }); }
#else
bool can_denoise() { return false; }
void warm_up(int, int, const Clean&) {} void clean_picture(Traced, const Clean&) { fprintf(stderr, "--denoise needs Open Image Denoise: run ./libs.sh, then make\n"); exit(2); }
#endif
