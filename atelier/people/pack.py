#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 orilaxnet. See LICENSE.
# pack.py MAKEHUMAN_CLONE SYSTEM_ASSETS_DIR OUT - offline, run once by a developer: puts the CC0 data of MakeHuman that human.cpp needs into one
# small file (people.dat, already in git). Nothing here runs when a film is built or drawn. Sources and licences: ../NOTICE
import sys, os, glob, json, re, zlib, struct
import numpy as np
from PIL import Image
mh, sysa, out = sys.argv[1], sys.argv[2], sys.argv[3]
D = mh + '/makehuman/data/'
chunks = []
def put(name, arr, *dims):
    raw = arr if isinstance(arr, bytes) else np.ascontiguousarray(arr).tobytes()
    c = zlib.compressobj(9, zlib.DEFLATED, -15); z = c.compress(raw) + c.flush()
    chunks.append((name, len(raw), z, (list(dims) + [0] * 4)[:4]))
# ---- mesh
V, T, F, FT, G = [], [], [], [], []; g = ''; gid = {}
for l in open(D + '3dobjs/base.obj'):
    s = l.split()
    if not s: continue
    if s[0] == 'v': V.append([float(x) for x in s[1:4]])
    elif s[0] == 'vt': T.append([float(x) for x in s[1:3]])
    elif s[0] == 'g': g = s[1]
    elif s[0] == 'f' and not g.startswith('joint') and g != 'helper-genital':
        a = [x.split('/') for x in s[1:]]; assert len(a) == 4
        F.append([int(x[0]) - 1 for x in a]); FT.append([int(x[1]) - 1 for x in a]); G.append(gid.setdefault(g, len(gid)))
V = np.array(V, 'f4'); put('v', V, len(V)); put('vt', np.array(T, 'f4'), len(T)); put('f', np.array(F, 'u2'), len(F)); put('ft', np.array(FT, 'u2')); put('g', np.array(G, 'u1'))
put('groups', '\n'.join(gid).encode())
# ---- skeleton: name parent, vertices of head and tail
R = json.load(open(D + 'rigs/default.mhskel')); names = []
def order(n):
    names.append(n)
    for k, b in R['bones'].items():
        if b['parent'] == n: order(k)
order('root'); ix = {n: i for i, n in enumerate(names)}; txt = []
for n in names:
    b = R['bones'][n]; txt.append(' '.join([n, str(ix[b['parent']] if b['parent'] else -1), ','.join(map(str, R['joints'][b['head']])), ','.join(map(str, R['joints'][b['tail']]))]))
put('bones', '\n'.join(txt).encode(), len(names))
W = json.load(open(D + 'rigs/default_weights.mhw'))['weights']; per = [[] for _ in V]
for b, v in W.items():
    for k, x in v: per[k].append((x, ix[b]))
wi = np.zeros((len(V), 8), 'u1'); ww = np.zeros((len(V), 8), 'u2')
for k, p in enumerate(per):
    p = sorted(p, reverse=True)[:8] or [(1, 0)]; s = sum(x for x, _ in p)
    for j, (x, b) in enumerate(p): wi[k, j] = b; ww[k, j] = round(x / s * 65535)
put('wi', wi); put('ww', ww)
# ---- facial units: one turn for every bone and frame, axes of the world
L = open(D + 'poseunits/face-poseunits.bvh').read().split('\n'); jn = [l.split()[1] for l in L if l.strip().startswith(('ROOT', 'JOINT'))]; at = [i for i, l in enumerate(L) if l.startswith('Frame Time')][0] + 1
un = json.load(open(D + 'poseunits/face-poseunits.json'))['framemapping']; chan = [re.findall(r'[XYZ]rotation', l) for l in L if 'CHANNELS' in l]
def q(ax, d):
    a = np.radians(d) / 2; r = np.zeros(4); r[0] = np.cos(a); r['XYZ'.index(ax) + 1] = np.sin(a); return r
def qm(a, b): return np.array([a[0]*b[0]-a[1]*b[1]-a[2]*b[2]-a[3]*b[3], a[0]*b[1]+a[1]*b[0]+a[2]*b[3]-a[3]*b[2], a[0]*b[2]-a[1]*b[3]+a[2]*b[0]+a[3]*b[1], a[0]*b[3]+a[1]*b[2]-a[2]*b[1]+a[3]*b[0]])
Q = np.zeros((len(un), len(names), 4), 'f4'); Q[:, :, 0] = 1
for f in range(len(un)):
    x = [float(v) for v in L[at + f].split()]
    for j, n in enumerate(jn):
        r = np.array([1., 0, 0, 0]); o = 6 + 3 * j - 3
        for k in range(3): r = qm(r, q(chan[j][k][0], x[o + k]))
        if n in ix: Q[f, ix[n]] = r
used = np.where((np.abs(Q[:, :, 1:]) > 1e-5).any((0, 2)))[0]
put('units', '\n'.join(un).encode()); put('unit_bones', used.astype('u1'), len(used)); put('unit_turns', np.round(Q[:, used] * 32000).astype('i2'))
# ---- shapes
def target(path, name, fine):
    idx, d = [], []
    for l in open(path):
        if l[0] == '#' or not l.strip(): continue
        s = l.split(); i = int(s[0])
        if 15128 <= i <= 15327: continue
        idx.append(i); d.append([float(x) for x in s[1:4]])
    if not idx: return
    o = np.argsort(idx); idx = np.array(idx)[o]; d = np.array(d)[o]; m = np.abs(d).max(); k = np.abs(d).max(1) > m * .004; idx, d = idx[k], d[k]
    step = np.diff(idx, prepend=0).astype('u2'); hi = 32000 if fine else 127; q = np.round(d / m * hi).astype('i2' if fine else 'i1')
    q = np.diff(q, axis=0, prepend=np.zeros((1, 3), q.dtype)).astype(q.dtype) # wraps; the reader wraps back
    b = np.frombuffer(q.T.tobytes(), 'u1').reshape(-1, q.itemsize).T.tobytes() # bytes of one kind together: packs better
    put('t/' + name, struct.pack('<fI', m / hi, len(idx)) + step.tobytes() + b, len(idx), int(fine))
M = D + 'targets/macrodetails/'
for p in sorted(glob.glob(M + '*.target')):
    n = os.path.basename(p)[:-7]
    if '-baby-' in n + '-' and n.startswith('universal') and 'averagemuscle-averageweight' not in n: continue
    target(p, n, False if n.startswith('universal') else True)
for s in ('female', 'male'):
    for a in ('child', 'young', 'old'): target(M + 'proportions/%s-%s-averagemuscle-averageweight-idealproportions.target' % (s, a), '%s-%s-ideal' % (s, a), False)
for d in ('cheek', 'chin', 'ears', 'eyes', 'eyebrows', 'forehead', 'head', 'mouth', 'neck', 'nose'):
    for p in sorted(glob.glob(D + 'targets/%s/*.target' % d)): target(p, os.path.basename(p)[:-7], False)
for p in sorted(glob.glob(D + 'targets/expression/units/caucasian/*.target')): target(p, 'x-' + os.path.basename(p)[:-7], False)
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'pack_more.py')).read()) if os.path.exists(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'pack_more.py')) else None
with open(out, 'wb') as f:
    f.write(b'PPL1' + struct.pack('<I', len(chunks))); off = 8 + sum(2 + len(n.encode()) + 28 for n, *_ in chunks)
    for n, raw, z, dims in chunks: b = n.encode(); f.write(struct.pack('<H', len(b)) + b + struct.pack('<III4I', off, len(z), raw, *dims)); off += len(z)
    for n, raw, z, dims in chunks: f.write(z)
S = {}
for n, raw, z, dims in chunks: k = n.split('/')[0] if '/' in n else n; S[k] = S.get(k, 0) + len(z)
print({k: v for k, v in S.items() if v > 5000}, 'all', off)
