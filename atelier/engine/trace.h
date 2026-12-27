// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// trace.h - triangle meshes, 8-wide BVH (AVX2), rigid instances and vertex motion, both blurred by ray time.
#pragma once
#include "mesh.h"
#include <sys/mman.h>
// memory for trees in pages of 2 MB, if the system gives them: a ray jumps about in it, and with small pages the processor keeps looking up where a page lies
template <class T> struct Wide { typedef T value_type; Wide() {} template <class U> Wide(const Wide<U>&) {} static const size_t P = size_t(2) << 20; T* allocate(size_t n) { size_t b = n * sizeof(T); if (b < P) { void* p = nullptr; if (posix_memalign(&p, 64, b)) throw std::bad_alloc(); return (T*)p; } b = (b + P - 1) / P * P; void* p = nullptr; if (posix_memalign(&p, P, b)) throw std::bad_alloc(); madvise(p, b, MADV_HUGEPAGE); return (T*)p; } void deallocate(T* p, size_t) { free(p); } template <class U> bool operator==(const Wide<U>&) const { return true; } template <class U> bool operator!=(const Wide<U>&) const { return false; } };
struct alignas(32) Node8 { float b[6][8]; int child[8]; int cnt[8]; }; // cnt 0: inner node, >0: leaf of cnt items from child, -1 empty
struct Ray { V o, d; float tmax = 1e30f, time = 0; };
struct Hit { float t = 1e30f, u = 0, v = 0; int inst = -1, tri = -1; };

struct BVH8 { vector<Node8, Wide<Node8>> nodes; vector<int> order;
  // the boxes travel with their numbers while they are sorted, side by side in memory, four numbers at a time
  struct Rec { __m128 lo, hi; int id() const { return _mm_extract_epi32(_mm_castps_si128(lo), 3); } }; // the fourth number of lo is the number of the thing
  static Box box_(__m128 lo, __m128 hi) { alignas(16) float a[4], b[4]; _mm_store_ps(a, lo); _mm_store_ps(b, hi); Box o; o.lo = V(a[0], a[1], a[2]); o.hi = V(b[0], b[1], b[2]); return o; }
  void build(const vector<Box>& bx, int leaf) {
    const int n = int(bx.size()); order.resize(n); nodes.clear(); struct Bin { Box b; int a, e; }; vector<Rec> R(n); for (int i = 0; i < n; i++) { const Box& q = bx[i]; R[i] = {_mm_castsi128_ps(_mm_insert_epi32(_mm_castps_si128(_mm_setr_ps(q.lo.x, q.lo.y, q.lo.z, 0)), i, 3)), _mm_setr_ps(q.hi.x, q.hi.y, q.hi.z, 0)}; }
    const __m128 BIG = _mm_set1_ps(1e30f), LOW = _mm_set1_ps(-1e30f), HALF = _mm_set1_ps(.5f); auto bound = [&](int a, int e) { __m128 l = BIG, h = LOW; for (int i = a; i < e; i++) l = _mm_min_ps(l, R[i].lo), h = _mm_max_ps(h, R[i].hi); return box_(l, h); };
    auto split = [&](int a, int e) { // binned SAH; returns middle
      __m128 cl = BIG, ch = LOW; for (int i = a; i < e; i++) { __m128 m = _mm_mul_ps(_mm_add_ps(R[i].lo, R[i].hi), HALF); cl = _mm_min_ps(cl, m); ch = _mm_max_ps(ch, m); } const Box c = box_(cl, ch); V ext = c.hi - c.lo; float best = 1e30f; int ax = -1, at = 0; const int B = 16; struct Two { __m128 lo, hi; } b[3][B]; int cn[3][B] = {}; float sc[4] = {}; bool on[3]; for (int k = 0; k < 3; k++) { on[k] = ext[k] >= 1e-7f; sc[k] = on[k] ? B * .9999f / ext[k] : 0; if (on[k]) for (auto& q : b[k]) q = {BIG, LOW}; }
      const __m128 S = _mm_loadu_ps(sc); for (int i = a; i < e; i++) { const Rec& q = R[i]; alignas(16) int j[4]; _mm_store_si128((__m128i*)j, _mm_cvttps_epi32(_mm_mul_ps(_mm_sub_ps(_mm_mul_ps(_mm_add_ps(q.lo, q.hi), HALF), cl), S))); for (int k = 0; k < 3; k++) if (on[k]) { Two& t = b[k][j[k]]; t.lo = _mm_min_ps(t.lo, q.lo); t.hi = _mm_max_ps(t.hi, q.hi); cn[k][j[k]]++; } }
      for (int k = 0; k < 3; k++) if (on[k]) { float ra[B]; __m128 l = BIG, h = LOW; int m = 0; for (int i = B - 1; i > 0; i--) { l = _mm_min_ps(l, b[k][i].lo); h = _mm_max_ps(h, b[k][i].hi); m += cn[k][i]; ra[i] = box_(l, h).area() * m; } l = BIG; h = LOW; m = 0; for (int i = 0; i < B - 1; i++) { l = _mm_min_ps(l, b[k][i].lo); h = _mm_max_ps(h, b[k][i].hi); m += cn[k][i]; float co = box_(l, h).area() * m + ra[i + 1]; if (m && m < e - a && co < best) best = co, ax = k, at = i; } }
      if (ax < 0) return (a + e) / 2; const __m128 s4 = _mm_set1_ps(sc[ax]); auto it = std::partition(R.begin() + a, R.begin() + e, [&](const Rec& q) { alignas(16) int j[4]; _mm_store_si128((__m128i*)j, _mm_cvttps_epi32(_mm_mul_ps(_mm_sub_ps(_mm_mul_ps(_mm_add_ps(q.lo, q.hi), HALF), cl), s4))); return j[ax] <= at; }); return int(it - R.begin()); };
    std::function<int(int, int)> rec = [&](int a, int e) { Bin k[8]; int n = 1; k[0] = {bound(a, e), a, e};
      while (n < 8) { int w = -1; float m = -1; for (int i = 0; i < n; i++) if (k[i].e - k[i].a > leaf && k[i].b.area() > m) m = k[i].b.area(), w = i; if (w < 0) break; Bin o = k[w]; int mid = split(o.a, o.e); k[w] = {bound(o.a, mid), o.a, mid}; k[n++] = {bound(mid, o.e), mid, o.e}; }
      int id = int(nodes.size()); nodes.emplace_back(); for (int i = 0; i < 8; i++) { Box b; int ch = 0, c = -1; if (i < n && k[i].e > k[i].a) { b = k[i].b; if (k[i].e - k[i].a <= leaf) ch = k[i].a, c = k[i].e - k[i].a; else ch = rec(k[i].a, k[i].e), c = 0; } Node8& N = nodes[id]; for (int j = 0; j < 3; j++) { N.b[j][i] = c < 0 ? 1e30f : b.lo[j]; N.b[j + 3][i] = c < 0 ? -1e30f : b.hi[j]; } N.child[i] = ch; N.cnt[i] = c; } return id; };
    nodes.reserve(n / max(1, leaf) + 8); if (n) rec(0, n); for (int i = 0; i < n; i++) order[i] = R[i].id(); }
  // leaf(first, count, tmax) may shorten tmax; returns true to stop
  template <class L> bool walk(const Ray& r, float& tmax, L leaf) const { if (nodes.empty()) return false;
    V id(1.f / (fabsf(r.d.x) < 1e-12f ? 1e-12f : r.d.x), 1.f / (fabsf(r.d.y) < 1e-12f ? 1e-12f : r.d.y), 1.f / (fabsf(r.d.z) < 1e-12f ? 1e-12f : r.d.z)); __m256 ox = _mm256_set1_ps(r.o.x), oy = _mm256_set1_ps(r.o.y), oz = _mm256_set1_ps(r.o.z), ix = _mm256_set1_ps(id.x), iy = _mm256_set1_ps(id.y), iz = _mm256_set1_ps(id.z);
    int nx = id.x < 0 ? 3 : 0, ny = id.y < 0 ? 4 : 1, nz = id.z < 0 ? 5 : 2; struct E { int c, n; float t; } st[128]; int sp = 0; st[sp++] = {0, 0, 0};
    while (sp) { E e = st[--sp]; if (e.t > tmax) continue; if (e.n) { if (leaf(e.c, e.n, tmax)) return true; continue; }
      const Node8& N = nodes[e.c]; auto pl = [&](int k, __m256 o, __m256 i) { return _mm256_mul_ps(_mm256_sub_ps(_mm256_load_ps(N.b[k]), o), i); };
      __m256 tn = _mm256_max_ps(_mm256_max_ps(pl(nx, ox, ix), pl(ny, oy, iy)), _mm256_max_ps(pl(nz, oz, iz), _mm256_setzero_ps()));
      __m256 tf = _mm256_min_ps(_mm256_min_ps(pl((nx + 3) % 6, ox, ix), pl((ny + 3) % 6, oy, iy)), _mm256_min_ps(pl((nz + 3) % 6, oz, iz), _mm256_set1_ps(tmax)));
      int m = _mm256_movemask_ps(_mm256_cmp_ps(tn, _mm256_mul_ps(tf, _mm256_set1_ps(1.0000004f)), _CMP_LE_OQ)); alignas(32) float t[8]; _mm256_store_ps(t, tn); int s0 = sp;
      while (m) { int i = __builtin_ctz(m); m &= m - 1; if (N.cnt[i] < 0) continue; E q{N.child[i], N.cnt[i], t[i]}; int j = sp++; while (j > s0 && st[j - 1].t < q.t) { st[j] = st[j - 1]; j--; } st[j] = q; } }
    return false; }
  // the same question when any answer will do: nothing is sorted, the first leaf that says true ends it
  template <class L> bool any(const Ray& r, const float tmax, L leaf) const { if (nodes.empty()) return false;
    V id(1.f / (fabsf(r.d.x) < 1e-12f ? 1e-12f : r.d.x), 1.f / (fabsf(r.d.y) < 1e-12f ? 1e-12f : r.d.y), 1.f / (fabsf(r.d.z) < 1e-12f ? 1e-12f : r.d.z)); __m256 ox = _mm256_set1_ps(r.o.x), oy = _mm256_set1_ps(r.o.y), oz = _mm256_set1_ps(r.o.z), ix = _mm256_set1_ps(id.x), iy = _mm256_set1_ps(id.y), iz = _mm256_set1_ps(id.z);
    int nx = id.x < 0 ? 3 : 0, ny = id.y < 0 ? 4 : 1, nz = id.z < 0 ? 5 : 2; int st[256]; int sp = 0; st[sp++] = 0; const __m256 far = _mm256_set1_ps(tmax);
    while (sp) { const Node8& N = nodes[st[--sp]]; auto pl = [&](int k, __m256 o, __m256 i) { return _mm256_mul_ps(_mm256_sub_ps(_mm256_load_ps(N.b[k]), o), i); };
      __m256 tn = _mm256_max_ps(_mm256_max_ps(pl(nx, ox, ix), pl(ny, oy, iy)), _mm256_max_ps(pl(nz, oz, iz), _mm256_setzero_ps()));
      __m256 tf = _mm256_min_ps(_mm256_min_ps(pl((nx + 3) % 6, ox, ix), pl((ny + 3) % 6, oy, iy)), _mm256_min_ps(pl((nz + 3) % 6, oz, iz), far));
      int m = _mm256_movemask_ps(_mm256_cmp_ps(tn, _mm256_mul_ps(tf, _mm256_set1_ps(1.0000004f)), _CMP_LE_OQ)); while (m) { int i = __builtin_ctz(m); m &= m - 1; if (N.cnt[i] < 0) continue; if (N.cnt[i]) { if (leaf(N.child[i], N.cnt[i])) return true; } else st[sp++] = N.child[i]; } }
    return false; } };

struct alignas(16) Pack { __m128 v[3], e1[3], e2[3]; int id[4]; };
struct Blas { const Mesh* m = nullptr; BVH8 b; vector<Pack, Wide<Pack>> a, z; Box box; // z: same at shutter close
  void build(const Mesh& M) { m = &M; int n = int(M.f.size()); vector<Box> bx(n); bool mo = M.q.size(); for (int i = 0; i < n; i++) { auto t = M.f[i]; for (int k : {t.a, t.b, t.c}) { bx[i].add(M.p[k]); if (mo) bx[i].add(M.q[k]); } box.add(bx[i]); } b.build(bx, 4);
    a.clear(); z.clear(); auto mk = [&](const vector<V>& P, vector<Pack, Wide<Pack>>& out, int s, int c) { Pack k; float v[9][4]; for (int i = 0; i < 4; i++) { int id = i < c ? b.order[s + i] : -1; k.id[i] = id; V p0(1e20f), p1 = p0, p2 = p0; if (id >= 0) p0 = P[M.f[id].a], p1 = P[M.f[id].b], p2 = P[M.f[id].c]; V e = p1 - p0, g = p2 - p0; for (int j = 0; j < 3; j++) v[j][i] = p0[j], v[3 + j][i] = e[j], v[6 + j][i] = g[j]; } for (int j = 0; j < 3; j++) k.v[j] = _mm_loadu_ps(v[j]), k.e1[j] = _mm_loadu_ps(v[3 + j]), k.e2[j] = _mm_loadu_ps(v[6 + j]); out.push_back(k); };
    for (auto& N : b.nodes) for (int i = 0; i < 8; i++) if (N.cnt[i] > 0) { int s = N.child[i], c = N.cnt[i]; N.child[i] = int(a.size()); mk(M.p, a, s, c); if (mo) mk(M.q, z, s, c); } }
  bool pack(const Ray& r, int i, float& tmax, Hit& h) const { Pack k = a[i]; if (z.size()) { __m128 t = _mm_set1_ps(r.time); const Pack& y = z[i]; auto L = [&](__m128& p, __m128 q) { p = _mm_add_ps(p, _mm_mul_ps(_mm_sub_ps(q, p), t)); }; for (int j = 0; j < 3; j++) L(k.v[j], y.v[j]), L(k.e1[j], y.e1[j]), L(k.e2[j], y.e2[j]); }
    __m128 dx = _mm_set1_ps(r.d.x), dy = _mm_set1_ps(r.d.y), dz = _mm_set1_ps(r.d.z);
    #define X_(ax, ay, az, bx, by, bz, cx, cy, cz) __m128 cx = _mm_fmsub_ps(ay, bz, _mm_mul_ps(az, by)), cy = _mm_fmsub_ps(az, bx, _mm_mul_ps(ax, bz)), cz = _mm_fmsub_ps(ax, by, _mm_mul_ps(ay, bx));
    #define D_(ax, ay, az, bx, by, bz) _mm_fmadd_ps(ax, bx, _mm_fmadd_ps(ay, by, _mm_mul_ps(az, bz)))
    X_(dx, dy, dz, k.e2[0], k.e2[1], k.e2[2], px, py, pz) __m128 det = D_(k.e1[0], k.e1[1], k.e1[2], px, py, pz), inv = _mm_div_ps(_mm_set1_ps(1), det);
    __m128 tx = _mm_sub_ps(_mm_set1_ps(r.o.x), k.v[0]), ty = _mm_sub_ps(_mm_set1_ps(r.o.y), k.v[1]), tz = _mm_sub_ps(_mm_set1_ps(r.o.z), k.v[2]); __m128 u = _mm_mul_ps(D_(tx, ty, tz, px, py, pz), inv);
    X_(tx, ty, tz, k.e1[0], k.e1[1], k.e1[2], qx, qy, qz) __m128 v = _mm_mul_ps(D_(dx, dy, dz, qx, qy, qz), inv), t = _mm_mul_ps(D_(k.e2[0], k.e2[1], k.e2[2], qx, qy, qz), inv), O = _mm_set1_ps(-1e-5f);
    __m128 ok = _mm_and_ps(_mm_and_ps(_mm_cmpge_ps(u, O), _mm_cmpge_ps(v, O)), _mm_and_ps(_mm_cmple_ps(_mm_add_ps(u, v), _mm_set1_ps(1.00001f)), _mm_and_ps(_mm_cmpgt_ps(t, _mm_setzero_ps()), _mm_cmplt_ps(t, _mm_set1_ps(tmax))))); int mk = _mm_movemask_ps(ok); if (!mk) return false;
    alignas(16) float T[4], U[4], W[4]; _mm_store_ps(T, t); _mm_store_ps(U, u); _mm_store_ps(W, v); bool any = false; while (mk) { int j = __builtin_ctz(mk); mk &= mk - 1; if (k.id[j] >= 0 && T[j] < tmax) { tmax = T[j]; h.t = T[j]; h.u = U[j]; h.v = W[j]; h.tri = k.id[j]; any = true; } } return any; }
  bool hit(const Ray& r, float& tmax, Hit& h, bool any) const { bool got = false; b.walk(r, tmax, [&](int s, int, float& tm) { if (pack(r, s, tm, h)) { got = true; return any; } return false; }); return got; }
  bool stops(const Ray& r) const { Hit h; return b.any(r, r.tmax, [&](int s, int) { float t = r.tmax; return pack(r, s, t, h); }); } };

struct Inst { const Blas* b; X a, z; bool moving = false; float away = 1; X at(float t) const { return moving ? X{qmix(a.q, z.q, t), mix(a.p, z.p, t)} : a; } };
struct World { vector<Inst> in; BVH8 top; vector<int> flat; // identity instances skip the transform
  void add(const Blas& b, X a = X()) { in.push_back({&b, a, a, false}); } void add(const Blas& b, X a, X z) { in.push_back({&b, a, z, true}); }
  void build() { vector<Box> bx(in.size()); for (size_t i = 0; i < in.size(); i++) { auto& I = in[i]; for (int k = 0; k < 8; k++) { V c(k & 1 ? I.b->box.hi.x : I.b->box.lo.x, k & 2 ? I.b->box.hi.y : I.b->box.lo.y, k & 4 ? I.b->box.hi.z : I.b->box.lo.z); bx[i].add(I.a.at(c)); if (I.moving) { bx[i].add(I.z.at(c)); bx[i].add(I.at(.5f).at(c)); } } bx[i].lo -= V(1e-4f); bx[i].hi += V(1e-4f); } top.build(bx, 1); }
  bool hit(const Ray& r, Hit& h, bool any = false) const { float tmax = min(h.t, r.tmax); bool got = false; top.walk(r, tmax, [&](int s, int n, float& tm) { for (int i = s; i < s + n; i++) { int id = top.order[i]; const Inst& I = in[id]; bool g; if (I.a.q.w == 1 && !I.moving && dot(I.a.p, I.a.p) == 0) g = I.b->hit(r, tm, h, any); else { X x = I.at(r.time); Q c = conj(x.q); g = I.b->hit(Ray{rot(c, r.o - x.p), rot(c, r.d), tm, r.time}, tm, h, any); } if (g) { h.inst = id; got = true; if (any) return true; } } return false; }); return got; }
  bool blocked(const Ray& r) const { return top.any(r, r.tmax, [&](int s, int n) { for (int i = s; i < s + n; i++) { const Inst& I = in[top.order[i]]; if (I.a.q.w == 1 && !I.moving && dot(I.a.p, I.a.p) == 0) { if (I.b->stops(r)) return true; } else { X x = I.at(r.time); Q c = conj(x.q); if (I.b->stops(Ray{rot(c, r.o - x.p), rot(c, r.d), r.tmax, r.time})) return true; } } return false; }); } };
inline bool save_mesh(const string& n, const Mesh& m) { return save_vec(n + ".p", m.p) && save_vec(n + ".n", m.n) && save_vec(n + ".c", m.col) && save_vec(n + ".u", m.uv) && save_vec(n + ".f", m.f) && save_vec(n + ".r", m.ref); }
inline bool load_mesh(const string& n, Mesh& m) { return load_vec(n + ".p", m.p) && load_vec(n + ".n", m.n) && load_vec(n + ".c", m.col) && load_vec(n + ".u", m.uv) && load_vec(n + ".f", m.f) && load_vec(n + ".r", m.ref); }
