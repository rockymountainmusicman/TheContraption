#!/usr/bin/env python3
"""Draws the icon, a bass drum with crossed sticks, cut like an old newspaper print.   make_icon.py <repository folder>"""
import sys, numpy as np
from PIL import Image, ImageDraw, ImageFilter
root = sys.argv[1]; rng = np.random.default_rng(1935); Z = 2
INK, PAPER, WINE, BRASS, LIGHT, RED, NIGHT, WOOD = (28, 26, 23), (240, 232, 211), (118, 46, 46), (217, 164, 65), (255, 198, 92), (179, 67, 43), (36, 65, 74), (138, 90, 58)

def draw(simple):
    im = Image.new('RGB', (1024 * Z, 1024 * Z), INK); d = ImageDraw.Draw(im); rough = 0 if simple else 1
    def wob(pts, a):                       # a hand-cut edge
        pts = np.array(pts, float); out = []
        for p, q in zip(pts, np.roll(pts, -1, 0)):
            n = max(2, int(np.hypot(*(q - p)) / 24)); out += [p + (q - p) * i / n for i in range(n)]
        out = np.array(out); j = rng.normal(0, min(a, np.ptp(pts, 0).max() / 34) * rough, out.shape); j = (j + np.roll(j, 1, 0) + np.roll(j, -1, 0)) / 1.7
        return [tuple(v * Z) for v in out + j]
    def poly(pts, c, a=5): d.polygon(wob(pts, a), fill=c)
    def ring(cx, cy, r, n=64, r2=None): t = np.linspace(0, 2 * np.pi, n, endpoint=False); return np.stack([cx + r * np.cos(t), cy + (r2 or r) * np.sin(t)], 1)
    def cut(a, b, w, c=INK):
        a, b = np.array(a, float), np.array(b, float); n = np.array([a[1] - b[1], b[0] - a[0]]); n = n / (np.hypot(*n) + 1e-6) * w / 2; k = 9; t = np.linspace(0, 1, k)[:, None]
        mid = a + (b - a) * t + rng.normal(0, min(1.8, np.hypot(*(b - a)) / 90) * rough, (k, 2)); h = np.sin(np.pi * t) * n
        d.polygon([tuple(v * Z) for v in np.concatenate([mid + h, (mid - h)[::-1]])], fill=c)
    def bar(a, b, w, c, taper=1.0):
        a, b = np.array(a, float), np.array(b, float); n = np.array([a[1] - b[1], b[0] - a[0]]); n = n / np.hypot(*n) * w / 2; poly([a + n, b + n * taper, b - n * taper, a - n], c, 3)
    k = np.linspace(0, np.pi / 2, 7); c = 130; corners = [(944 - c, 80 + c), (944 - c, 944 - c), (80 + c, 944 - c), (80 + c, 80 + c)]
    poly([(x + c * np.cos(t + s), y + c * np.sin(t + s)) for (x, y), s in zip(corners, (-np.pi / 2, 0, np.pi / 2, np.pi)) for t in k], WINE, 6)
    if not simple:
        for y in range(100, 940, 27): cut((92, y), (932, y + rng.normal(0, 4)), rng.uniform(3, 7))
    for s in (-1, 1):                      # the sticks, behind the drum
        a, b = (512 + s * 60, 640), (512 + s * 365, 150); bar(a, b, 74 if not simple else 100, INK, 0.8); bar(a, b, 44 if not simple else 62, PAPER, 0.62)
        poly(ring(b[0], b[1], 45 if not simple else 62, 24), INK, 3); poly(ring(b[0], b[1], 29 if not simple else 42, 24), PAPER, 3)
        if not simple:
            for i in range(9): f = 0.42 + 0.055 * i; p = np.array(a) + (np.array(b) - a) * f; cut(p + (2, 2), p + (17, 13), 6)
    cx, cy, R = 512, 574, 322
    poly(ring(cx, cy, R + 24), INK, 5); poly(ring(cx, cy, R), WOOD if simple else BRASS, 4); poly(ring(cx, cy, R - 46), INK, 5); H = R - 66; poly(ring(cx, cy, H), PAPER, 4)
    head = ring(cx, cy, H - 2, 90)           # a painted landscape, as bandleaders had them: moon, mountains and a lake
    def clip(pts):                         # keep a shape inside the drum head
        v = pts - (cx, cy); r = np.hypot(v[:, 0], v[:, 1]); return (cx, cy) + v * np.minimum(1, (H - 3) / np.maximum(r, 1e-6))[:, None]
    def dense(pts): pts = np.array(pts, float); return np.concatenate([p + (q - p) * np.linspace(0, 1, 40, endpoint=False)[:, None] for p, q in zip(pts, np.roll(pts, -1, 0))])
    poly(head, NIGHT, 0); base = cy + 88
    poly(ring(cx + 92, cy - 130, 58, 40), LIGHT, 2)
    peaks = [(-260, 30), (-196, -52), (-150, -8), (-70, -150), (-8, -58), (40, -96), (112, 10), (168, -40), (262, 40)]
    d.polygon([tuple(v * Z) for v in clip(dense([(cx + x, cy + y) for x, y in peaks] + [(cx + 260, base), (cx - 260, base)]))], fill=INK)
    for x, y, w, h in ((-196, -52, 40, 58), (-70, -150, 78, 118), (40, -96, 54, 76), (168, -40, 44, 54)):      # snow on the lit side
        poly([(cx + x - 2, cy + y + 12), (cx + x + w * .30, cy + y + h * .55), (cx + x + w * .02, cy + y + h * .50), (cx + x - w * .12, cy + y + h * .98), (cx + x - w * .42, cy + y + h * .70), (cx + x - w * .74, cy + y + h * 1.0)], PAPER, 2)
    t0 = np.arcsin(88 / H); t = np.linspace(t0, np.pi - t0, 40); d.polygon([(float(cx + (H - 2) * np.cos(v)) * Z, float(cy + (H - 2) * np.sin(v)) * Z) for v in t], fill=RED); cut((cx - H + 8, base), (cx + H - 8, base), 16)
    for i in range(3 if simple else 6):
        y = base + 28 + i * (46 if simple else 24); h = np.sqrt(max(0, (H - 14) ** 2 - (y - cy) ** 2)); cut((cx - h * rng.uniform(.4, .9), y), (cx + h * rng.uniform(.5, .95), y), 16 if simple else 9, LIGHT if i == 0 else INK)
    if not simple:
        for i in range(8):
            a = np.pi / 8 + i * np.pi / 4; x, y = cx + (R - 20) * np.cos(a), cy + (R - 20) * np.sin(a); poly(ring(x, y, 34, 18), INK, 3); poly(ring(x, y, 19, 18), LIGHT, 2)
        for i in range(26): a = 0.15 + i * 0.048; cut((cx + (R - 4) * np.cos(a), cy + (R - 4) * np.sin(a)), (cx + (R - 34) * np.cos(a + .02), cy + (R - 34) * np.sin(a + .02)), 7)
    im = im.resize((1024, 1024), Image.LANCZOS)
    if not simple:
        g = rng.normal(0, 1, (512, 512)); g = np.array(Image.fromarray((g * 40 + 128).clip(0, 255).astype(np.uint8)).resize((1024, 1024), Image.BICUBIC), float) - 128
        im = Image.fromarray((np.array(im, float) + g[..., None] * 0.14).clip(0, 255).astype(np.uint8))
    return im
big, small = draw(False), draw(True)
big.save(root + '/icon.png'); small.resize((128, 128), Image.LANCZOS).save(root + '/icons/icon-small.png')
pick = lambda n: (small if n <= 48 else big).resize((n, n), Image.LANCZOS)
sizes = [16, 24, 32, 48, 64, 128, 256]; pick(256).save(root + '/icons/icon.ico', sizes=[(n, n) for n in sizes], append_images=[pick(n) for n in sizes[:-1]])
big.save(root + '/icons/icon.icns', append_images=[pick(n) for n in (16, 32, 64, 128, 256, 512)])
