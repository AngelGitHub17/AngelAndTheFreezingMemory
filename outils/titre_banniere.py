#!/usr/bin/env python3
"""Le titre de la bannière du menu HOME (gfx/titre_banniere.png), dessiné pour être lu à sa taille réelle : 1 pixel de
l'image = 1 pixel de l'écran de la 3DS. Lettres hautes et épaisses, remplissage clair, contour sombre."""
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); K = 8; L, H = 254, 100
def ligne(morceaux, haut):
    """[(texte, hauteur des capitales, graisse, écart)] -> masque des lettres, à l'échelle K, posé en bas de « haut »."""
    ims = []
    for t, cap, gras, ecart in morceaux:
        f = ImageFont.truetype(R + "/gfx/cinzel.ttf", 100); b = f.getbbox("H"); f = ImageFont.truetype(R + "/gfx/cinzel.ttf", round(100 * cap * K / (b[3] - b[1]) / 1.28)); x, m = 40, Image.new("L", (6000, 900))
        for c in t: ImageDraw.Draw(m).text((x, 100), c, 255, f, stroke_width=round(gras * K), stroke_fill=255); x += f.getlength(c) + ecart * K
        m = m.crop(m.getbbox()); ims.append(m.resize((m.width, round(m.height * 1.28)), Image.LANCZOS))                    # 1,28 : lettres étirées en hauteur
    e = 9 * K; o = Image.new("L", (sum(i.width for i in ims) + e * (len(ims) - 1), haut * K)); x = 0
    for i in ims: o.paste(i, (x, haut * K - i.height)); x += i.width + e
    return o
def pose(fond, m, y, large=None):
    if large and m.width != large * K: m = m.resize((large * K, m.height), Image.LANCZOS)
    fond.paste(m, ((L * K - m.width) // 2, y * K), m)
masque = Image.new("L", (L * K, H * K))
pose(masque, ligne([("ANGEL", 24, .8, 3), ("AND THE", 21, .7, 3)], 26), 2, 236)
pose(masque, ligne([("FREEZING", 31, 1., 4.5)], 33), 32, 218); pose(masque, ligne([("MEMORY", 31, 1., 4.5)], 33), 65, 190)
def gonfle(m, r):
    a = np.array(m) > 127; o = a.copy(); r = int(r * K)
    from math import sqrt
    for dy in range(-r, r + 1):
        w = int(sqrt(r * r - dy * dy)); l = np.zeros_like(a); s = a[max(0, -dy):a.shape[0] - max(0, dy)]; c = np.cumsum(np.pad(s, ((0, 0), (w + 1, w))).astype(np.int32), 1); l[max(0, dy):a.shape[0] - max(0, -dy)] = (c[:, 2 * w + 1:] - c[:, :-2 * w - 1]) > 0; o |= l
    return Image.fromarray((o * 255).astype(np.uint8))
y = np.linspace(0, 1, H * K)[:, None]; g = np.zeros((H * K, L * K, 3)); 
for a, b in ((2, 28), (32, 65), (65, 98)): t = np.clip((y * H - a) / (b - a), 0, 1); g = np.where((y * H >= a - 2)[..., None], np.array([255, 255, 255]) * (1 - t[..., None] ** 2) + np.array([255, 150, 165]) * t[..., None] ** 2, g)
im = Image.new("RGBA", masque.size); im.paste((58, 6, 22, 255), (0, 0), gonfle(masque, 1.9)); im.paste(Image.fromarray(g.astype(np.uint8)).convert("RGBA"), (0, 0), masque)
im = im.resize((L, H), Image.BOX); im.save(R + "/gfx/titre_banniere.png")
