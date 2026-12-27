# pictures: 8x8 cosine blocks, rounded, coefficient by coefficient, colour at half size
def dct_mat():
    n = np.arange(8); m = np.cos((2 * n[None] + 1) * n[:, None] * np.pi / 16) * .5; m[0] /= np.sqrt(2); return m
QL = np.array([16,11,10,16,24,40,51,61,12,12,14,19,26,58,60,55,14,13,16,24,40,57,69,56,14,17,22,29,51,87,80,62,18,22,37,56,68,109,103,77,24,35,55,64,81,104,113,92,49,64,78,87,103,121,120,101,72,92,95,98,112,100,103,99]).reshape(8, 8)
ZZ = sorted(range(64), key=lambda k: (k // 8 + k % 8, k % 8 if (k // 8 + k % 8) % 2 == 0 else k // 8))
def plane(a, q):
    h, w = a.shape; a = np.pad(a, ((0, -h % 8), (0, -w % 8)), 'edge') - 128.; H, W_ = a.shape; b = a.reshape(H // 8, 8, W_ // 8, 8).transpose(0, 2, 1, 3).reshape(-1, 8, 8); M_ = dct_mat(); c = M_ @ b @ M_.T
    c = np.round(c / np.maximum(1, QL * q)).reshape(-1, 64)[:, ZZ]; dc = np.diff(c[:, 0].astype('i2'), prepend=np.int16(0)).astype('i2'); return dc.tobytes() + np.clip(c[:, 1:], -127, 127).astype('i1').T.tobytes()
def image(name, im, q):
    im = im.convert('RGB'); w, h = im.size; y, cb, cr = [np.asarray(c, 'f4') for c in im.convert('YCbCr').split()]
    half = lambda a: np.asarray(Image.fromarray(a.astype('u1')).resize(((w + 1) // 2, (h + 1) // 2), Image.BOX), 'f4')
    put('i/' + name, plane(y, q) + plane(half(cb), q * 1.3) + plane(half(cr), q * 1.3), w, h, int(q * 1000))
FACE = (1300, 350, 2048, 1760) # part of the 2048 picture that holds the head
for s in ('female', 'male'):
    for a in ('young', 'middleage', 'old'):
        for r in ('caucasian', 'african', 'asian'):
            im = Image.open(glob.glob(sysa + '/skins/%s_%s_%s/*.png' % (a, r, s))[0]).convert('RGB'); assert im.size == (2048, 2048)
            image('face-%s-%s-%s' % (s, a, r), im.crop(FACE), .30); image('skin-%s-%s-%s' % (s, a, r), im.resize((1024, 1024), Image.LANCZOS), .35)
