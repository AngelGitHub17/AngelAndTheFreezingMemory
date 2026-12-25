#!/usr/bin/env python3
"""La bannière animée du menu HOME : une petite scène avec les vrais modèles 3D du jeu (format CGFX).

Même méthode que la bannière d'Angel and The Life Broken : le squelette du fichier vient de bannertool, on y met nos
triangles, notre image et une animation de 4 secondes en boucle. Le menu HOME n'éclaire rien : la lumière est calculée ici
et rangée dans une palette. Le menu fait tourner la bannière : la scène est donc complète, dos compris, et la console cache
elle-même ce qui est derrière (profondeur activée dans la matière).
« apercu » relit le fichier fabriqué et dessine l'animation dans build/apercu_banniere.png."""
import math, os, random, struct, subprocess, sys
import numpy as np
from PIL import Image
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); B = R + "/build/"; BT = os.environ.get("BANNERTOOL", "bannertool")
IMAGES = 240
# --- les modèles du jeu
D = open(R + "/romfs/modeles.bin", "rb").read(); NM, NV = struct.unpack_from("<II", D)
SOM = np.frombuffer(D, np.dtype([("p", "<f4", 3), ("t", "<f4", 2), ("n", "<f4", 3), ("c", "u1", 4)]), NV, 8 + 24 * NM)
MOD = {}
for i in range(NM): n_, d_, k_ = struct.unpack_from("<16sII", D, 8 + 24 * i); MOD[n_.rstrip(b"\0").decode()] = SOM[d_:d_ + k_]
ATLAS = np.array(Image.open(R + "/gfx/atlas.png").convert("RGBA")).astype(float) / 255
VISAGES = {"visage": (32, 32), "elior": (0, 96)}                                         # cases de l'atlas gardées telles quelles

def rot(ax, a):
    c, s = math.cos(a), math.sin(a); m = np.eye(4)
    if ax == "x": m[1, 1], m[1, 2], m[2, 1], m[2, 2] = c, -s, s, c
    if ax == "y": m[0, 0], m[0, 2], m[2, 0], m[2, 2] = c, s, -s, c
    if ax == "z": m[0, 0], m[0, 1], m[1, 0], m[1, 1] = c, -s, s, c
    return m
def tr(x, y, z): m = np.eye(4); m[:3, 3] = x, y, z; return m
def ech(k): m = np.eye(4); m[0, 0] = m[1, 1] = m[2, 2] = k; return m
def fils(p, x, y, z, rx=0, ry=0, rz=0): return p @ tr(x, y, z) @ rot("y", ry) @ rot("x", rx) @ rot("z", rz)

faces = {}                                                                                # morceau -> [(profondeur, sommets, couleur ou visage)]
LUM = np.array([-.42, .62, .66]); LUM /= np.linalg.norm(LUM); DOS = np.array([.5, .3, -.81])
def ajoute(piece, nom, m, feu=None, plein=False, teinte=(1, 1, 1)):
    """Pose un modèle entier et calcule la couleur de ses faces."""
    v = MOD[nom] if isinstance(nom, str) else nom; P = v["p"] @ m[:3, :3].T + m[:3, 3]; N = v["n"] @ m[:3, :3].T; N /= np.linalg.norm(N, axis=1)[:, None] + 1e-9
    for k in range(0, len(v), 3):
        a, b, c = P[k:k + 3]; g = np.cross(b - a, c - a); s = np.linalg.norm(g)
        if s < 1e-7: continue
        uv = v["t"][k:k + 3] * (1, 1); px = uv[:, 0] * 256; py = (1 - uv[:, 1]) * 256; cx, cy = px.mean(), py.mean(); q = (a + b + c) / 3; n = N[k:k + 3].mean(0)
        l = 1.12 if plein else .60 + .62 * max(0, n @ LUM) + .34 * max(0, n @ DOS); col = np.array([l, l, l * 1.04])
        if feu is not None and not plein:
            f = feu - q; d = np.linalg.norm(f); col += np.array([.85, .36, .12]) * max(0, n @ (f / d) * .8 + .2) * max(0, 1 - d / 11) ** 1.2
        vis = next((i for i, (X, Y) in VISAGES.items() if X <= cx < X + 32 and Y <= cy < Y + 32), None)
        vc = v["c"][k:k + 3, :3].mean(0) / 255 * teinte
        if vis: X, Y = VISAGES[vis]; faces.setdefault(piece, []).append((q[2], [a, b, c], (vis, [((x - X) / 32, (y - Y) / 32) for x, y in zip(px, py)]))); continue
        t = ATLAS[min(255, max(0, int(cy))), min(255, max(0, int(cx)))][:3]; X, Y = int(cx) // 32 * 32, int(cy) // 32 * 32; moy = ATLAS[Y + 2:Y + 30, X + 2:X + 30, :3].mean((0, 1))
        faces.setdefault(piece, []).append((q[2], [a, b, c], tuple(np.clip((moy * .7 + t * .3) * vc * col, 0, 1))))

def perso(piece, p, base, feu, epees=False, ap=(.12, .12), ae=(.38, .38), ar=(.17, .17), pg=1.05, hy=0, hx=0, lp=(0, 0)):
    """La même articulation que dessPerso, dans le jeu."""
    A = lambda n, m: ajoute(piece, n, m, feu)                                             # noqa: E731
    h = fils(base, 0, .92, 0); t = h; A(p + "_torse", t); A(p + "_tete", fils(t, 0, .58, 0, hx, hy))
    if p + "_cote" in MOD:
        A(p + "_pan", fils(h, 0, 0, -.085, .06))
        for i in (0, 1): A(p + "_cote", fils(h, -.135 if i else .115, -.01, .06, 0, 0, -.10 if i else .10))
    else: A(p + "_pan", h)
    for i in (0, 1):
        s = -1 if i else 1; m = fils(h, s * .095, 0, 0, -lp[i]); A(p + "_cuisse", m); A(p + "_tibia", fils(m, 0, -.44, 0))
        m = fils(t, s * .25, .49, 0, -ap[i], 0, s * ar[i]); A(p + "_bras", m); m = fils(m, 0, -.28, 0, -ae[i]); A(p + "_avant", m)
        if epees: A("epee", fils(m, 0, -.31, .01, pg))

def forme(tris_, couleur):
    """Triangles simples -> le format des modèles."""
    v = np.zeros(len(tris_) * 3, SOM.dtype)
    for k, t in enumerate(tris_):
        n = np.cross(np.subtract(t[1], t[0]), np.subtract(t[2], t[0])); n = n / (np.linalg.norm(n) + 1e-9)
        for i in range(3): v[k * 3 + i]["p"] = t[i]; v[k * 3 + i]["n"] = n; v[k * 3 + i]["t"] = (16 / 256, 1 - 16 / 256); v[k * 3 + i]["c"] = (*[int(x * 255) for x in (couleur(t) if callable(couleur) else couleur)], 255)
    return v
def cone(y0, y1, r0, r1, n=8, ph=0.):
    o = []
    for i in range(n):
        a, b = ph + i * 2 * math.pi / n, ph + (i + 1) * 2 * math.pi / n; p = lambda q, r, y: (r * math.sin(q), y, r * math.cos(q))          # noqa: E731
        o += [(p(a, r0, y0), p(b, r0, y0), p(b, r1, y1))] + ([(p(a, r0, y0), p(b, r1, y1), p(a, r1, y1))] if r1 > 0 else [])
    return o
def sapin(x, z, k, ph):
    m = tr(x, y_sol(x, z) - .15, z) @ ech(k); ajoute("decor", forme(cone(0, 1.2, .28, .24, 6, ph), (.34, .22, .20)), m, FEU)
    for j in range(4):
        y, r = .8 + j * 1.25, 1.75 - j * .38; ajoute("decor", forme(cone(y, y + 1.9, r, 0, 9, ph + j), (.17, .30, .30)), m, FEU); ajoute("decor", forme(cone(y + .62, y + 1.98, r * .80, 0, 9, ph + j), (.90, .93, 1.05 / 1.05)), m, FEU)

# --- la scène : environ 26 unités de large, sur une butte de neige que l'on voit de tous les côtés
SOL = -1.0; K = 4.6; FACE = {"titre"}; FEU = np.array([0, SOL + 1.6, 1.6]); BUTTE = 1.4
def y_sol(x, z):
    d = math.hypot(x / 12.4, (z + .6) / 6.0); return SOL - (BUTTE * d * d * .55 if d < .6 else BUTTE * (.198 + (d - .6) / .4 * .802))
PIECES = ["decor", "souvenir", "elior", "angel", "feu", "neige_loin", "neige_pres", "titre", "lueur"]          # la lueur, transparente, en dernier
r = random.Random(4)
def neige(t):
    return (.93, .94, 1.) if t[0][1] + t[1][1] + t[2][1] > -.4 else (.56, .56, .78)
ile = []
for i in range(24):                                                                       # une île de neige, plus sombre dessous
    a, b = i * math.pi / 12, (i + 1) * math.pi / 12; p = lambda q, k, y, e=0: (12.4 * k * math.sin(q) * (1 + .03 * math.sin(q * 5)), y, 6.0 * k * math.cos(q) * (1 + .04 * math.sin(q * 7)))          # noqa: E731
    ile += [((0, BUTTE, 0), p(a, .6, BUTTE * .802), p(b, .6, BUTTE * .802)), (p(a, .6, BUTTE * .802), p(a, 1, 0), p(b, 1, 0)), (p(a, .6, BUTTE * .802), p(b, 1, 0), p(b, .6, BUTTE * .802)), (p(a, 1, 0), p(a, .93, -.7), p(b, .93, -.7)), (p(a, 1, 0), p(b, .93, -.7), p(b, 1, 0)),
            (p(a, .93, -.7), p(a, .55, -1.5), p(b, .55, -1.5)), (p(a, .93, -.7), p(b, .55, -1.5), p(b, .93, -.7)), (p(a, .55, -1.5), (0, -1.6, 0), p(b, .55, -1.5))]
ajoute("decor", forme(ile, neige), tr(0, SOL - BUTTE, -.6), FEU)
for x, z, k, ph in ((-10., -1.8, 1.15, .3), (10.1, -1.6, 1.2, 1.1), (-7.3, -4.2, 1.5, 2.), (7.4, -4.3, 1.45, .8), (0, -5.2, 1.3, .1)): sapin(x, z, k, ph)
BASE = lambda x, z, a, k=1.: tr(x, y_sol(x, z) + .02, z) @ rot("y", a) @ ech(K * k)          # noqa: E731
perso("elior", "e", BASE(4.1, -.2, -.34, .964), FEU, ap=(.10, .55), ae=(.45, 1.15), ar=(.16, .10), hy=-.18)
perso("angel", "a", BASE(-4.0, .2, .32), FEU, epees=True, hy=.14)
for a in (0, 1.05, 2.1): ajoute("feu", forme([(tuple(q[0]), tuple(q[1]), tuple(q[2])) for q in cone(-1.5, 1.5, .26, .22, 6)], (.40, .25, .18)), tr(0, SOL + .1, 1.6) @ rot("y", a) @ rot("x", math.pi / 2 - .12), FEU)
for a, k in ((.3, 1.), (2.2, .78)): ajoute("feu", "flamme", tr(0, SOL + .1, 1.9 + .2 * k) @ rot("y", a) @ ech(3.4 * k), plein=True)
ajoute("souvenir", "memoire", tr(0, SOL + 6.9, -1.2) @ rot("y", .4) @ ech(2.1), plein=True)

# --- l'image : le titre du jeu, les visages, la palette, un flocon et une lueur
atlas = Image.new("RGBA", (256, 256)); titre = Image.open(R + "/gfx/titre_banniere.png").convert("RGBA"); L_, H_ = titre.size; atlas.paste(titre, (1, 1)); BAS = H_ + 4; assert BAS + 66 <= 256, "atlas plein"
PLACE = {}
for i, (n_, (X, Y)) in enumerate(VISAGES.items()): atlas.paste(Image.open(R + "/gfx/atlas.png").convert("RGBA").crop((X, Y, X + 32, Y + 32)), (70 + i * 34, BAS)); PLACE[n_] = (70 + i * 34, BAS)
yy, xx = np.mgrid[:32, :32]; f_ = np.clip(1 - np.hypot(xx - 15.5, yy - 15.5) / 15.5, 0, 1)
atlas.paste(Image.fromarray(np.dstack([np.full((32, 32), 255), np.full((32, 32), 130), np.full((32, 32), 50), f_ ** 1.3 * 200]).astype(np.uint8)), (140, BAS)); f_ = np.hypot(xx[:16, :16] - 7.5, yy[:16, :16] - 7.5)
flo = np.zeros((16, 16, 4), np.uint8); flo[f_ < 7] = (120, 140, 200, 150); flo[f_ < 5.4] = (236, 242, 255, 255); atlas.paste(Image.fromarray(flo), (176, BAS))
cols = sorted({c for p in faces.values() for _, _, c in p if not isinstance(c[0], str)}); im = Image.fromarray((np.array(cols)[None] * 255).astype(np.uint8)); q_ = im.quantize(256, Image.Quantize.MEDIANCUT); pal = q_.getpalette()[:768]; pal += [0] * (768 - len(pal)); idx = dict(zip(cols, np.array(q_)[0].tolist()))
for i in range(256): atlas.paste((*pal[i * 3:i * 3 + 3], 255), (i % 16 * 4, BAS + i // 16 * 4, i % 16 * 4 + 4, BAS + i // 16 * 4 + 4))

tris = []; T_ = lambda x, y: (x / 256, 1 - y / 256)          # noqa: E731
def rect(piece, x0, y0, x1, y1, z, u0, v0, u1, v1, dos=False):
    if dos: x0, x1 = x1, x0                                                               # vu de derrière, et lisible dans ce sens
    a, b, c, d = (x0, y0, z, *T_(u0, v1)), (x1, y0, z, *T_(u1, v1)), (x1, y1, z, *T_(u1, v0)), (x0, y1, z, *T_(u0, v0)); tris.extend([(piece, [a, b, c]), (piece, [a, c, d])])
def flocons(piece, n, z0, z1, periode, t0, t1, graine):
    """Le motif se répète tous les « periode » : la chute se rejoue sans que l'on voie le raccord."""
    g = random.Random(graine)
    for _ in range(n):
        x, y, z, t = g.uniform(-14, 14), g.uniform(0, periode), g.uniform(z0, z1), g.uniform(t0, t1); k = -13 + y
        while k < 13 + periode: [rect(piece, x - t, k - t, x + t, k + t, z, 176, BAS, 192, BAS + 16, d) for d in (False, True)]; k += periode
for p in PIECES:
    if p == "lueur": [rect(p, -5, SOL - 2.2, 5, SOL + 6.2, .3, 140, BAS, 172, BAS + 32, d) for d in (False, True)]
    if p == "neige_loin": flocons(p, 20, -8, -3, 8, .10, .16, 1)
    if p == "neige_pres": flocons(p, 7, 3, 6, 12, .10, .17, 2)
    if p == "titre":                                                                      # taille réelle : 1 pixel de l'image = 1 pixel de l'écran ; au niveau de l'écran, donc net même avec le relief
        u = 24.4 / 240 * (60 - .5) / 60; w, h = L_ * u, H_ * u; rect(p, -w / 2, -11.5, w / 2, -11.5 + h, .5, 1, 1, 1 + L_, 1 + H_)
    for _, s, c in sorted(faces.get(p, []), key=lambda q: q[0]):
        if isinstance(c[0], str): X, Y = PLACE[c[0]]; tris.append((p, [(*v, *T_(X + a * 32, Y + b * 32)) for v, (a, b) in zip(s, c[1])]))
        else: i = idx[c]; tris.append((p, [(*v, *T_(i % 16 * 4 + 2, BAS + i // 16 * 4 + 2)) for v in s]))

REDUIT, MONTE = .80, 2.1                                                                  # la scène laisse la place au titre, sur trois lignes
tris = [(p, s if p in FACE else [(v[0] * REDUIT, v[1] * REDUIT + MONTE, v[2] * REDUIT, *v[3:]) for v in s]) for p, s in tris]
def pose(n, t): a, *d = pose_(n, t); return (a, *[k * REDUIT for k in d])
def pose_(n, t):
    """(rotation Y, translation x, y, z) d'un morceau à l'instant t, de 0 à 1."""
    s = lambda k, d=0.: math.sin(2 * math.pi * (k * t + d))          # noqa: E731
    def autour(x, z, a, y=0.): return a, x - (x * math.cos(a) + z * math.sin(a)), y, z - (-x * math.sin(a) + z * math.cos(a))
    if n == "neige_loin": return 0., .5 * s(1), -8. * t, 0.
    if n == "neige_pres": return 0., .8 * s(1, .3), -12. * t, 0.
    if n == "angel": return autour(-4.0, .2, .10 * s(1), .07 * s(2))
    if n == "elior": return autour(4.1, -.2, .09 * s(1, .4), .07 * s(2, .3))
    if n == "feu": return autour(0, 1.6, .22 * s(3) + .10 * s(5, .2), .10 * s(4) + .05 * s(7, .1))
    if n == "souvenir": return autour(0, -1.2, .38 * s(1, .1), .45 * s(1, .5))
    return 0., 0., 0., 0.


def dico(noms):
    """L'arbre de recherche des dictionnaires CGFX (« Patricia ») : [bit, gauche, droite] par nœud."""
    bit = lambda n, b: bool(n) and b >> 3 < len(n) and ord(n[b >> 3]) >> (b & 7) & 1 == 1          # noqa: E731
    N = [[0xFFFFFFFF, 0, 0, None]]; mx = max(map(len, noms)) * 8 - 1

    def aller(n, jusque=0):
        r = 0; o = N[0][1]
        while N[r][0] > N[o][0] > jusque: r, o = o, N[o][2 if bit(n, N[o][0]) else 1]
        return o, r
    for n in noms:
        b = mx; o, _ = aller(n)
        while bit(N[o][3], b) == bit(n, b): b -= 1
        o, r = aller(n, b); N.append([b, o, len(N), n] if bit(n, b) else [b, len(N), o, n]); N[r][2 if bit(n, N[r][0]) else 1] = len(N) - 1
    return N


def cgfx():
    subprocess.check_call([BT, "makebanner", "-i", B + "vide.png", "-a", B + "banniere.wav", "-o", B + "plat.bnr"], stdout=subprocess.DEVNULL)
    d = open(B + "plat.bnr", "rb").read(); p = struct.unpack("<I", d[8:12])[0]; assert d[p] == 0x11; n = d[p + 1] | d[p + 2] << 8 | d[p + 3] << 16; p += 4; o = bytearray()     # LZ11
    while len(o) < n:
        f = d[p]; p += 1
        for k in range(7, -1, -1):
            if len(o) >= n: break
            if not f >> k & 1: o.append(d[p]); p += 1; continue
            t = d[p] >> 4
            if t == 0: l = (d[p] << 4 | d[p + 1] >> 4) + 0x11; s = ((d[p + 1] & 15) << 8 | d[p + 2]) + 1; p += 3
            elif t == 1: l = ((d[p] & 15) << 12 | d[p + 1] << 4 | d[p + 2] >> 4) + 0x111; s = ((d[p + 2] & 15) << 8 | d[p + 3]) + 1; p += 4
            else: l = t + 1; s = ((d[p] & 15) << 8 | d[p + 1]) + 1; p += 2
            for _ in range(l): o.append(o[-s])
    g = lambda q: struct.unpack_from("<I", o, q)[0]; s = lambda q, v: struct.pack_into("<I", o, q, v)          # noqa: E731
    # le squelette attendu : si bannertool change, on s'arrête plutôt que de fabriquer un fichier faux
    assert o[:4] == b"CGFX" and o[0x14F8:0x14FC] == b"IMAG" and g(0xE08) == 0x1401 and g(0xE10) == 6 and 0xE14 + g(0xE14) == 0x1500 and g(0xE48) == 0x50 and 0xE4C + g(0xE4C) == 0x1508 and g(0x1024) == 128 and g(0x1028) == 256 and g(0x1048) == 128 and 0x1054 + g(0x1054) == 0x1580 and g(0xDC8) == 0x41D00000
    noms = list(PIECES); e = bytearray(o[:0x14F8]); W = lambda q, v: struct.pack_into("<I", e, q, v & 0xFFFFFFFF); P = lambda q, v: W(q, v - q)          # noqa: E731
    G = lambda q: struct.unpack_from("<I", e, q)[0]          # noqa: E731

    def ajouter(b):
        q = len(e); e.extend(b); e.extend(b"\0" * (-len(e) % 4)); return q
    mots = lambda *v: ajouter(b"".join(struct.pack("<f", x) if isinstance(x, float) else struct.pack("<I", x & 0xFFFFFFFF) for x in v))          # noqa: E731
    textes = {}

    def texte(t):
        if t not in textes: textes[t] = ajouter(t.encode() + b"\0")
        return textes[t]

    def dictionnaire(L):
        """L : [(nom, adresse)]"""
        N = dico([n for n, _ in L]); q = ajouter(b"DICT" + struct.pack("<2I", 12 + 16 * len(N), len(L)) + b"".join(struct.pack("<I2H2I", b & 0xFFFFFFFF, g_, d_, 0, 0) for b, g_, d_, _ in N))
        for k, (n, a) in enumerate(L): P(q + 28 + 16 * k + 8, texte(n)); P(q + 28 + 16 * k + 12, a)
        return q
    # l'arbre refait doit être celui de l'original (17 noms)
    q = 0x3C8; vus = [struct.unpack_from("<I2H", e, q + 12 + 16 * k) for k in range(18)]; lus = []
    for k in range(17): a = q + 28 + 16 * k + 8; a += G(a); lus.append(bytes(e[a:e.index(0, a)]).decode())
    assert [tuple(n[:3]) for n in dico(lus)] == vus, "dictionnaire"
    # le squelette attendu
    assert G(0x9C + 0) and G(0x838) == 0x01000000 and G(0x1A0) == 1 and 0x1A4 + G(0x1A4) == 0x1D0 and G(0xD74) == 1 and 0xD78 + G(0xD78) == 0xD8C and G(0xEEC) == 1 and 0xEF0 + G(0xEF0) == 0xF00 and 0xEF4 + G(0xEF4) == 0xF2C and G(0x260) == 1 and 0x264 + G(0x264) == 0x278 and G(0x2A4) == 0x40000000
    # les os : l'ancien reste la racine, avec trois enfants
    racine = 0xF2C; nom_r = racine + G(racine); nom_r = bytes(e[nom_r:e.index(0, nom_r)]).decode(); os_ = [ajouter(e[racine:0x100C]) for _ in noms]; tous = [racine] + os_
    for k, q in enumerate(tous):
        P(q, texte(([nom_r] + noms)[k])); W(q + 8, k); W(q + 12, 0 if k else -1)
        if k: P(q + 16, racine)
        if k:                                                                             # os neutre, tout est recalculé à chaque image
            W(q + 4, 64 | 128 | 256); struct.pack_into("<9f", e, q + 32, 1, 1, 1, 0, 0, 0, 0, 0, 0); W(q + 0xD4, 5 if noms[k - 1] in FACE else 0)          # 5 : toujours face à la caméra, comme la bannière plate
            for m in range(3): struct.pack_into("<12f", e, q + 0x44 + 48 * m, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0)
        if k > 1: P(q + 24, tous[k - 1])
        if 0 < k < len(tous) - 1: P(q + 28, tous[k + 1])
    W(racine + 0xD4, 0); P(racine + 20, os_[0]); W(0xEEC, len(tous)); P(0xEF0, dictionnaire(list(zip([nom_r] + noms, tous))))
    grp = [0x2A4]
    for n in noms:
        q = ajouter(e[0x2A4:0x2D4]); grp.append(q)
        for d_ in (4, 8, 0x28): P(q + d_, texte(n))
    W(0x260, len(grp)); P(0x264, dictionnaire(list(zip([nom_r] + noms, grp))))
    # un maillage par morceau, dessinés dans l'ordre
    mail = []
    for k in range(len(noms)):
        q = 0x838 if k == 0 else ajouter(e[0x838:0x8B8]); mail.append(q)
        if k:
            for d_ in (0xC, 0x20, 0x70): v = 0x838 + d_ + struct.unpack_from("<i", e, 0x838 + d_)[0]; P(q + d_, v)
        W(q + 0x18, k); e[q + 0x25] = k; assert G(q + 0x28) == 0              # sa forme, son rang ; +0x28 reste à zéro (sinon : plantage du menu HOME)
    q = mots(*[0] * len(noms)); W(0x1A0, len(noms)); P(0x1A4, q)
    for k in range(len(noms)): P(q + 4 * k, mail[k])
    # la matière : profondeur lue et écrite, pixels transparents ignorés. Les deux empreintes changent aussi :
    # le menu saute les réglages dont l'empreinte est la même que celle du logiciel affiché juste avant.
    M = 0x8B8; assert G(M + 0x118) == 1 and G(M + 0x11C) == 0x41 and G(M + 0x110) == 2 and G(M + 0x458) == 0x10 and G(M + 0x45C) == 0xF0104 and G(M + 0x2CC) == 0x640102F8 and G(M + 0x2D0) == 0xCDF201A2
    W(M + 0x118, 3); W(M + 0x458, 1 | 6 << 4 | 24 << 8); W(M + 0x2CC, 0x5A1E0D31); W(M + 0x2D0, 0x5A1E0D32)
    # une forme par morceau : ses sommets, un seul groupe de triangles, un seul os
    som, ind = {n: [] for n in noms}, {n: [] for n in noms}; deja = {n: {} for n in noms}
    for n, tri in tris:
        for v in tri:
            v = tuple(round(float(x), 4) for x in v)
            if v not in deja[n]: deja[n][v] = len(som[n]); som[n].append(v)
            ind[n].append(deja[n][v])
    assert G(0x1B0) == 1 and 0x1B4 + G(0x1B4) == 0x1D4 and 0x1D4 + G(0x1D4) == 0xD48 and G(0xD48) == 0x10000001 and G(0xE34) == 0x40000002 and 0xD64 + G(0xD64) == 0xD94 and G(0xD80) == 1 and 0xD90 + G(0xD90) == 0xE34
    desc, flux, formes = {}, {}, []
    for k, n in enumerate(noms):
        f = ajouter(e[0xD48:0xD8C]); formes.append(f); P(f + 12, 0xD54 + G(0xD54)); X = np.array(som[n])[:, :3]; mi, ma = X.min(0) - 1, X.max(0) + 1
        bo = ajouter(e[0xD94:0xDD4]); P(f + 0x1C, bo); struct.pack_into("<3f", e, bo + 4, *((ma + mi) / 2)); struct.pack_into("<3f", e, bo + 0x34, *(ma - mi))
        d_ = ajouter(e[0xE08:0xE34]); W(d_, 0x1403); W(d_ + 8, len(ind[n]) * 2); desc[n] = d_; pd = mots(0); P(pd, d_); tp = mots(0); fa = mots(1, 0, 1, 0, 0, 0); P(fa + 4, pd); P(fa + 12, tp); pf = mots(0); P(pf, fa); bi = mots(k + 1)
        a = mots(1, 0, 0, 1, 0); P(a + 4, bi); P(a + 16, pf); la = mots(0); P(la, a); W(f + 0x2C, 1); P(f + 0x30, la)
        fx = ajouter(e[0xE34:0xED4]); flux[n] = fx; lf = mots(0); P(lf, fx); W(f + 0x38, 1); P(f + 0x3C, lf)
    q = mots(*[0] * len(noms)); W(0x1B0, len(noms)); P(0x1B4, q)
    for k, f in enumerate(formes): P(q + 4 * k, f)
    # l'animation
    el = []
    for n in noms:
        if n in FACE: continue
        q = mots(0, 0, 0, 0, 5, 1., 1., 1., 0., 0, 0., 0, 0, 0, 0); P(q + 4, texte(n)); P(q + 8, texte("")); P(q + 12, texte("")); W(q, sum(1 << b for b in (6, 7, 8, 9, 11))); K = 16
        for place_, c_ in ((9, 0), (12, 1), (13, 2), (14, 3)):                  # rotation Y, puis translation
            v = [pose(n, k / K)[c_] for k in range(K + 1)]; dt = 1e-4; w = [(pose(n, k / K + dt)[c_] - pose(n, k / K - dt)[c_]) / (2 * dt * IMAGES) for k in range(K + 1)]
            c = mots(0., float(IMAGES), 0x0101, 0, 1, 4, 0., float(IMAGES), 8, K + 1, 1 / IMAGES, *[x for k in range(K + 1) for x in (k * IMAGES / K, float(v[k]), float(w[k]), float(w[k]))]); P(q + 4 * (5 + (place_ - 5)), c)
        el.append((n, q))
    an = ajouter(b"CANM" + struct.pack("<7I", 0x05000000, 0, 0, 1, 0, len(el), 0) + bytes(8)); struct.pack_into("<f", e, an + 20, float(IMAGES)); P(an + 8, texte("COMMON")); a = bytes(e).index(b"SkeletalAnimation\0"); P(an + 12, a); P(an + 28, dictionnaire(el))
    W(0x1C + 9 * 8, 1); P(0x1C + 9 * 8 + 4, dictionnaire([("COMMON", an)]))
    # la fin : les données brutes (triangles, sommets, image)
    e.extend(b"\0" * ((-len(e) - 8) % 0x80)); im = len(e); W(0x18, im - 0x14); e.extend(b"IMAG" + bytes(4))
    for n in noms: q = ajouter(struct.pack("<%dH" % len(ind[n]), *ind[n])); P(desc[n] + 12, q); e.extend(b"\0" * (-len(e) % 8))
    for n in noms: V = b"".join(struct.pack("<5f", *v) for v in som[n]); q = ajouter(V); W(flux[n] + 0x14, len(V)); P(flux[n] + 0x18, q)
    px = np.array(atlas).astype(int); px = (px[..., 0] >> 4) << 12 | (px[..., 1] >> 4) << 8 | (px[..., 2] >> 4) << 4 | px[..., 3] >> 4
    T = b"".join(struct.pack("<H", px[by + (m >> 1 & 1 | m >> 2 & 2 | m >> 3 & 4), bx + (m & 1 | m >> 1 & 2 | m >> 2 & 4)]) for by in range(0, 256, 8) for bx in range(0, 256, 8) for m in range(64))
    e.extend(b"\0" * (-len(e) % 0x80)); q = len(e); e.extend(T); W(0x1024, 256); W(0x1048, 256); W(0x1050, len(T)); P(0x1054, q); W(0xC, len(e)); W(im + 4, len(e) - im)
    assert len(e) < 0x80000 and max(map(len, som.values())) < 65536
    open(B + "banniere.cgfx", "wb").write(e); print("bannière 3D animée :", len(tris), "triangles,", sum(map(len, som.values())), "sommets,", len(e) >> 10, "Ko")


def apercu():
    """Relit banniere.cgfx comme le ferait la console : morceaux, os, courbes et image, puis dessine un tour complet."""
    e = open(B + "banniere.cgfx", "rb").read(); g = lambda q: struct.unpack_from("<I", e, q)[0]; rel = lambda q: q + struct.unpack_from("<i", e, q)[0] if g(q) else 0          # noqa: E731
    mot = lambda q: e[q:e.index(0, q)].decode()          # noqa: E731
    def liste(q): assert e[q:q + 4] == b"DICT"; return {mot(rel(q + 28 + 16 * k + 8)): rel(q + 28 + 16 * k + 12) for k in range(g(q + 8))}
    px = rel(0x1054); A = np.zeros((256, 256, 4)); os_ = sorted(((g(a + 8), n) for n, a in liste(rel(0xEF0)).items())); fixe = {n: g(a + 0xD4) == 5 for n, a in liste(rel(0xEF0)).items()}; lots = []
    for m in range(g(0x1A0)):
        me = rel(rel(0x1A4) + 4 * m); f = rel(rel(0x1B4) + 4 * g(me + 0x18)); a = rel(rel(f + 0x30)); d = rel(rel(rel(rel(a + 16)) + 4)); fx = rel(rel(f + 0x3C))
        S = np.frombuffer(e, "<f4", g(fx + 0x14) // 4, rel(fx + 0x18)).reshape(-1, 5); lots.append((os_[g(rel(a + 4))][1], np.frombuffer(e, "<u2", g(d + 8) // 2, rel(d + 12)).reshape(-1, 3), S))
    i = 0
    for by in range(0, 256, 8):
        for bx in range(0, 256, 8):
            for m in range(64): v = struct.unpack_from("<H", e, px + 2 * i)[0]; i += 1; A[by + (m >> 1 & 1 | m >> 2 & 2 | m >> 3 & 4), bx + (m & 1 | m >> 1 & 2 | m >> 2 & 4)] = [(v >> 12) / 15, (v >> 8 & 15) / 15, (v >> 4 & 15) / 15, (v & 15) / 15]
    an = liste(rel(0x1C + 9 * 8 + 4))["COMMON"]; mv = liste(rel(an + 28)); duree = struct.unpack_from("<f", e, an + 20)[0]
    def courbe(q, t):
        n = g(q + 36); K_ = np.frombuffer(e, "<f4", n * 4, q + 44).reshape(-1, 4); k = min(n - 2, max(0, int(np.searchsorted(K_[:, 0], t, "right")) - 1)); a, b = K_[k], K_[k + 1]; h = b[0] - a[0]; u = (t - a[0]) / h
        return (2 * u ** 3 - 3 * u * u + 1) * a[1] + (u ** 3 - 2 * u * u + u) * h * a[3] + (3 * u * u - 2 * u ** 3) * b[1] + (u ** 3 - u * u) * h * b[2]
    def dessine(t, tour, H=240, W=400):
        im = np.full((H, W, 3), (.90, .91, .94)); zb = np.full((H, W), -1e9); De = 60.; f = H / 24.4 * De
        for n, tr_, S in lots:
            ry, x, y, z = (courbe(rel(mv[n] + 4 * k), t) if n in mv else 0. for k in (9, 12, 13, 14)); C, Z = (1., 0.) if fixe[n] else (math.cos(tour), math.sin(tour)); c, s = math.cos(ry), math.sin(ry); P = S[:, :3]; Q = np.stack([P[:, 0] * c + P[:, 2] * s + x, P[:, 1] + y, -P[:, 0] * s + P[:, 2] * c + z], 1)
            Q = np.stack([Q[:, 0] * C + Q[:, 2] * Z, Q[:, 1], -Q[:, 0] * Z + Q[:, 2] * C], 1); w = f / (De - Q[:, 2]); X, Y = Q[:, 0] * w + W / 2, H / 2 - (Q[:, 1] + 1) * w
            for a in tr_:
                (x0, x1, x2), (y0, y1, y2) = X[a], Y[a]; d = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
                if d > -1e-6: continue                                                    # face arrière
                a0, b0, a1, b1 = max(0, int(min(x0, x1, x2))), max(0, int(min(y0, y1, y2))), min(W, int(max(x0, x1, x2)) + 2), min(H, int(max(y0, y1, y2)) + 2)
                if a1 <= a0 or b1 <= b0: continue
                yy, xx = np.mgrid[b0:b1, a0:a1] + .5; s_ = ((xx - x0) * (y2 - y0) - (x2 - x0) * (yy - y0)) / d; r_ = ((x1 - x0) * (yy - y0) - (xx - x0) * (y1 - y0)) / d; o_ = 1 - s_ - r_; zz = o_ * w[a[0]] + s_ * w[a[1]] + r_ * w[a[2]]
                U = S[a, 3:]; u = U[0, 0] * o_ + U[1, 0] * s_ + U[2, 0] * r_; v = U[0, 1] * o_ + U[1, 1] * s_ + U[2, 1] * r_; q = A[np.clip(((1 - v) * 256).astype(int), 0, 255), np.clip((u * 256).astype(int), 0, 255)]
                ok = (s_ >= -1e-6) & (r_ >= -1e-6) & (o_ >= -1e-6) & (q[..., 3] > 24 / 255) & (zz > zb[b0:b1, a0:a1]); zb[b0:b1, a0:a1][ok] = zz[ok]; al = (q[..., 3] * ok)[..., None]
                im[b0:b1, a0:a1] = im[b0:b1, a0:a1] * (1 - al) + q[..., :3] * al
        return Image.fromarray((np.clip(im, 0, 1) * 255).astype(np.uint8))
    if "tour" in sys.argv:
        os.makedirs(B + "tour", exist_ok=True); [dessine(duree * j / 48, 2 * math.pi * j / 48).resize((800, 480), Image.NEAREST).save(B + f"tour/{j:02}.png") for j in range(48)]
    vues = [dessine(duree * j / 8, 2 * math.pi * j / 8) for j in range(8)]; o = Image.new("RGB", (404 * 4, 244 * 2))
    for j, v in enumerate(vues): o.paste(v, (j % 4 * 404, j // 4 * 244))
    o.save(B + "apercu_banniere.png"); atlas.save(B + "atlas_banniere.png")


if __name__ == "__main__":
    Image.new("RGBA", (256, 128)).save(B + "vide.png"); cgfx()
    if "apercu" in sys.argv: apercu()
