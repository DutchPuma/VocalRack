#!/usr/bin/env python3
# Gebruik:  python3 art/gen_art.py art     (maakt art/ox.svg en art/dragon.svg opnieuw)
"""Vocal Rack - eigen artwork voor de rack-oren (versie 2, meer detail en vloeiende lijnen).
   ox.svg (links) en dragon.svg (rechts), 160 x 980.
   Alleen path/circle/ellipse/rect + linear/radial gradients, zodat JUCE's SVG-parser het leest.
   Alles is procedureel getekend: taps toelopende 'penseel'-lijnen, schubben, vlammen, wolken."""
import math, sys

W, H = 160, 980
GOLD, GOLD_LIGHT, GOLD_DARK = "#e8b75a", "#f8dc98", "#94621f"
CREAM, CREAM_DARK = "#f1dcae", "#b88a4c"
RED, RED_LIGHT, RED_DARK, RED_DEEP = "#cf2a27", "#ef5a43", "#9b1519", "#5e0b0e"
ORANGE, ORANGE_LIGHT = "#f09a35", "#ffd27a"

_gid = [0]
defs = []

def gid(prefix):
    _gid[0] += 1
    return f"{prefix}{_gid[0]}"

def f(v):
    s = f"{v:.1f}"
    return s[:-2] if s.endswith(".0") else s

# ---------------------------------------------------------------- geometrie
def catmull(keys, per=14):
    K = [keys[0]] + list(keys) + [keys[-1]]
    pts = []
    for i in range(1, len(K) - 2):
        p0, p1, p2, p3 = K[i - 1], K[i], K[i + 1], K[i + 2]
        for j in range(per):
            t = j / per
            t2, t3 = t * t, t * t * t
            pts.append(tuple(0.5 * ((2 * p1[k]) + (-p0[k] + p2[k]) * t + (2 * p0[k] - 5 * p1[k] + 4 * p2[k] - p3[k]) * t2
                                    + (-p0[k] + 3 * p1[k] - 3 * p2[k] + p3[k]) * t3) for k in (0, 1)))
    pts.append(tuple(keys[-1]))
    return pts

def smooth(pts, close=False, step=1):
    p = pts[::step]
    if close is False and p[-1] != pts[-1]:
        p.append(pts[-1])
    n = len(p)
    if n < 3:
        return "M" + " L".join(f"{f(x)},{f(y)}" for x, y in p) + (" Z" if close else "")
    d = f"M{f(p[0][0])},{f(p[0][1])}"
    rng = range(n) if close else range(n - 1)
    for i in rng:
        p0 = p[(i - 1) % n] if close else p[max(i - 1, 0)]
        p1, p2 = p[i], p[(i + 1) % n]
        p3 = p[(i + 2) % n] if close else p[min(i + 2, n - 1)]
        c1 = (p1[0] + (p2[0] - p0[0]) / 6, p1[1] + (p2[1] - p0[1]) / 6)
        c2 = (p2[0] - (p3[0] - p1[0]) / 6, p2[1] - (p3[1] - p1[1]) / 6)
        d += f" C{f(c1[0])},{f(c1[1])} {f(c2[0])},{f(c2[1])} {f(p2[0])},{f(p2[1])}"
    return d + (" Z" if close else "")

def frames_of(pts):
    out = []
    n = len(pts)
    for i, (x, y) in enumerate(pts):
        x0, y0 = pts[max(0, i - 1)]
        x1, y1 = pts[min(n - 1, i + 1)]
        tx, ty = x1 - x0, y1 - y0
        L = math.hypot(tx, ty) or 1.0
        tx, ty = tx / L, ty / L
        out.append((x, y, tx, ty, -ty, tx))
    return out

def ribbon(center, hw_fn, step=2):
    """Taps toelopende vorm rond een middenlijn: hw_fn(t) = halve breedte."""
    fr = frames_of(center)
    n = len(center) - 1 or 1
    L, R = [], []
    for i, (x, y, tx, ty, nx, ny) in enumerate(fr):
        w = hw_fn(i / n)
        L.append((x + nx * w, y + ny * w))
        R.append((x - nx * w, y - ny * w))
    return smooth(L[::step] + [L[-1]] + R[::-1][::step], close=True)

def taper(w, start=0.15, power=0.9):
    """Penseel-profiel: dun begin, dik rond 'start', loopt uit naar een punt."""
    def fn(t):
        if t < start:
            return w * (0.25 + 0.75 * math.sin(t / start * math.pi / 2))
        return w * ((1 - (t - start) / (1 - start)) ** power) + 0.15
    return fn

def brush(keys, w, start=0.15, power=0.9, per=12):
    return ribbon(catmull(keys, per), taper(w, start, power))

def spiral_pts(cx, cy, r0, turns=1.6, a0=0.0, ccw=False, shrink=0.85, n=60):
    pts = []
    s = -1 if ccw else 1
    for i in range(n + 1):
        t = i / n
        a = a0 + s * t * turns * 2 * math.pi
        r = r0 * (1 - shrink * t)
        pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts

def spiral_brush(cx, cy, r0, w, turns=1.6, a0=0.0, ccw=False):
    pts = spiral_pts(cx, cy, r0, turns, a0, ccw)
    return ribbon(pts, lambda t: w * (1 - 0.8 * t) + 0.2)

def rot(px, py, cx, cy, a):
    c, s = math.cos(a), math.sin(a)
    return (cx + (px - cx) * c - (py - cy) * s, cy + (px - cx) * s + (py - cy) * c)

# ---------------------------------------------------------------- kleuren/gradients
def lin(c0, c1, x1, y1, x2, y2, mid=None):
    i = gid("g")
    stops = f'<stop offset="0" stop-color="{c0}"/>'
    if mid:
        stops += f'<stop offset="0.5" stop-color="{mid}"/>'
    stops += f'<stop offset="1" stop-color="{c1}"/>'
    defs.append(f'<linearGradient id="{i}" x1="{f(x1)}" y1="{f(y1)}" x2="{f(x2)}" y2="{f(y2)}" gradientUnits="userSpaceOnUse">{stops}</linearGradient>')
    return f"url(#{i})"

def rad(c0, c1, cx, cy, r, fade=False):
    i = gid("r")
    end = f'<stop offset="1" stop-color="{c1}" stop-opacity="0"/>' if fade else f'<stop offset="1" stop-color="{c1}"/>'
    defs.append(f'<radialGradient id="{i}" cx="{f(cx)}" cy="{f(cy)}" r="{f(r)}" gradientUnits="userSpaceOnUse">'
                f'<stop offset="0" stop-color="{c0}"/>{end}</radialGradient>')
    return f"url(#{i})"

def P(d, fill="none", stroke=None, sw=1.0, op=None, extra=""):
    s = f'<path d="{d}" fill="{fill}"'
    if stroke:
        s += f' stroke="{stroke}" stroke-width="{f(sw)}" stroke-linejoin="round" stroke-linecap="round"'
    if op is not None:
        s += f' fill-opacity="{op}"'
    return s + f"{extra}/>"

# ---------------------------------------------------------------- achtergrond & lijst
def background(out):
    out.append(f'<rect x="0" y="0" width="{W}" height="{H}" fill="{lin("#7a1216", "#220306", 0, 0, 0, H, mid="#4a0a0d")}"/>')
    # zachte gloed bovenin
    out.append(f'<circle cx="80" cy="180" r="170" fill="{rad("#b02a2f", "#7a1216", 80, 180, 170, fade=True)}" fill-opacity="0.6"/>')
    # golfpatroon (seigaiha) onderin, heel subtiel
    g = ""
    for row in range(7):
        y = 600 + row * 34
        for col in range(-1, 6):
            cx = col * 36 + (18 if row % 2 else 0)
            for r in (16, 11, 6):
                g += f"M{f(cx-r)},{f(y)} A{f(r)},{f(r)} 0 0 1 {f(cx+r)},{f(y)} "
    out.append(P(g, stroke=GOLD, sw=0.6, extra=' stroke-opacity="0.07"'))
    # vloeiende windlijnen
    for (y0, amp, ph) in ((300, 10, 0.0), (470, 12, 1.3), (640, 9, 2.4), (800, 11, 0.7)):
        pts = [(x, y0 + amp * math.sin(x / 26 + ph)) for x in range(12, W - 11, 4)]
        out.append(P(ribbon(pts, lambda t: 0.9 * math.sin(math.pi * t) + 0.1), fill=GOLD, op=0.12))

def frame(out):
    gold = lin(GOLD_DARK, GOLD_DARK, 0, 0, W, 0, mid=GOLD_LIGHT)
    out.append(f'<rect x="5" y="5" width="{W-10}" height="{H-10}" rx="11" fill="none" stroke="{gold}" stroke-width="2.6"/>')
    out.append(f'<rect x="10.5" y="10.5" width="{W-21}" height="{H-21}" rx="7" fill="none" stroke="{GOLD}" stroke-opacity="0.5" stroke-width="0.8"/>')
    # sierlijke hoeken met krul
    for (x, y, sx, sy) in [(11, 11, 1, 1), (W - 11, 11, -1, 1), (11, H - 11, 1, -1), (W - 11, H - 11, -1, -1)]:
        pts = spiral_pts(x + 12 * sx, y + 12 * sy, 7, 1.25, a0=math.pi if sx > 0 else 0, ccw=(sx * sy < 0))
        out.append(P(ribbon(pts, lambda t: 1.4 * (1 - 0.7 * t) + 0.2), fill=GOLD))
        out.append(P(f"M{x},{y+30*sy} L{x},{y} L{x+30*sx},{y}", stroke=GOLD, sw=1.6))
    for y in (30, H - 30):
        out.append(f'<circle cx="80" cy="{y}" r="8.5" fill="{lin(GOLD_LIGHT, GOLD_DARK, 72, y-8, 88, y+8)}" stroke="{GOLD_DARK}" stroke-width="1"/>')
        out.append(P(f"M74.5,{y-2.5} L85.5,{y+2.5}", stroke=GOLD_DARK, sw=1.8))

def sun_disc(out, cx, cy, r):
    out.append(f'<circle cx="{cx}" cy="{cy}" r="{r+3}" fill="#3a0507" fill-opacity="0.5"/>')
    out.append(f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="{rad("#b0262b", "#7d1015", cx, cy-10, r)}"/>')
    # fijne stralen
    rays = ""
    for i in range(48):
        a = 2 * math.pi * i / 48
        r0, r1 = r * 0.62, r * (0.95 if i % 2 else 0.86)
        rays += f"M{f(cx+math.cos(a)*r0)},{f(cy+math.sin(a)*r0)} L{f(cx+math.cos(a)*r1)},{f(cy+math.sin(a)*r1)} "
    out.append(P(rays, stroke=GOLD, sw=0.6, extra=' stroke-opacity="0.22"'))
    for rr, op, sw in ((r, 0.85, 1.6), (r - 5, 0.4, 0.8), (r * 0.6, 0.3, 0.8)):
        out.append(f'<circle cx="{cx}" cy="{cy}" r="{f(rr)}" fill="none" stroke="{GOLD}" stroke-opacity="{op}" stroke-width="{sw}"/>')

def seal(out):
    out.append(f'<rect x="46" y="844" width="72" height="72" rx="8" fill="#000" fill-opacity="0.35"/>')
    out.append(f'<rect x="44" y="842" width="72" height="72" rx="8" fill="{rad("#b3242a", "#7d1015", 80, 870, 60)}" stroke="{lin(GOLD_DARK, GOLD_DARK, 44, 0, 116, 0, mid=GOLD_LIGHT)}" stroke-width="2.4"/>')
    out.append(f'<rect x="50" y="848" width="60" height="60" rx="5" fill="none" stroke="{GOLD}" stroke-opacity="0.55" stroke-width="0.9"/>')

# ---------------------------------------------------------------- motieven
def xiangyun(out, cx, cy, s, flip=False, op=1.0, tail=True):
    """Gelukswolk: drie krullende koppen + een wolkensliert."""
    k = -1 if flip else 1
    heads = [(-0.95, 0.15, 0.62), (0.0, -0.32, 0.88), (0.95, 0.12, 0.58)]
    g = f'<g opacity="{op}">'
    # schaduw + basis
    for dx, dy, col, o in ((2.2, 2.6, "#2a0305", 0.55), (0, 0, CREAM, 1)):
        for hx, hy, hr in heads:
            g += f'<circle cx="{f(cx+k*hx*s+dx)}" cy="{f(cy+hy*s+dy)}" r="{f(hr*s)}" fill="{col}" fill-opacity="{o}"/>'
        g += f'<rect x="{f(cx-1.55*s+dx)}" y="{f(cy+0.05*s+dy)}" width="{f(3.1*s)}" height="{f(0.62*s)}" rx="{f(0.31*s)}" fill="{col}" fill-opacity="{o}"/>'
    # gouden binnenrand-licht
    g += f'<rect x="{f(cx-1.35*s)}" y="{f(cy+0.38*s)}" width="{f(2.7*s)}" height="{f(0.08*s)}" rx="{f(0.04*s)}" fill="{CREAM_DARK}" fill-opacity="0.6"/>'
    # krullen (penseel-spiralen)
    for i, (hx, hy, hr) in enumerate(heads):
        x0, y0 = cx + k * hx * s, cy + hy * s
        g += P(spiral_brush(x0, y0 - hr * s * 0.05, hr * s * 0.78, max(0.7, s * 0.09), 1.55,
                            a0=math.pi * (0.5 if i != 1 else 1.0), ccw=(i % 2 == 1) ^ flip), fill=CREAM_DARK)
    # sliert
    if tail:
        d = 1 if cx < 80 else -1          # sliert wijst naar het midden, nooit buiten de lijst
        t0 = (cx + d * 1.45 * s, cy + 0.42 * s)
        keys = [t0, (t0[0] + d * 0.5 * s, t0[1] + 0.25 * s), (t0[0] + d * 1.0 * s, t0[1] + 0.2 * s),
                (t0[0] + d * 1.25 * s, t0[1] - 0.15 * s)]
        g += P(brush(keys, 0.2 * s, 0.1, 0.8), fill=CREAM)
        g += P(spiral_brush(keys[-1][0] - d * 0.12 * s, keys[-1][1] - 0.1 * s, 0.2 * s, 0.05 * s + 0.3, 1.2,
                            a0=0 if d > 0 else math.pi, ccw=d < 0), fill=CREAM_DARK)
    g += "</g>"
    out.append(g)

def peony(out, cx, cy, r, op=1.0):
    g = f'<g opacity="{op}">'
    layers = [(1.0, 10, "#9e1a1b", "#d23a33", 0.0), (0.78, 9, "#c4302c", "#f06a52", 0.3), (0.56, 7, "#e0503f", "#ff9a7c", 0.6),
              (0.34, 5, "#f07a5e", "#ffc1a0", 0.15)]
    for (rs, n, c0, c1, rot0) in layers:
        rr = r * rs
        fill = rad(c1, c0, cx, cy, rr * 1.05)
        for i in range(n):
            a = 2 * math.pi * i / n + rot0
            # bloemblad met golvende rand
            tip = (cx + math.cos(a) * rr, cy + math.sin(a) * rr)
            l1 = (cx + math.cos(a - 0.42) * rr * 0.9, cy + math.sin(a - 0.42) * rr * 0.9)
            r1 = (cx + math.cos(a + 0.42) * rr * 0.9, cy + math.sin(a + 0.42) * rr * 0.9)
            notch = (cx + math.cos(a) * rr * 0.86, cy + math.sin(a) * rr * 0.86)
            lb = (cx + math.cos(a - 0.5) * rr * 0.25, cy + math.sin(a - 0.5) * rr * 0.25)
            rb = (cx + math.cos(a + 0.5) * rr * 0.25, cy + math.sin(a + 0.5) * rr * 0.25)
            d = (f"M{f(lb[0])},{f(lb[1])} Q{f(l1[0])},{f(l1[1])} {f((l1[0]+tip[0])/2)},{f((l1[1]+tip[1])/2)} "
                 f"Q{f(tip[0])},{f(tip[1])} {f(notch[0])},{f(notch[1])} Q{f(tip[0])},{f(tip[1])} {f((r1[0]+tip[0])/2)},{f((r1[1]+tip[1])/2)} "
                 f"Q{f(r1[0])},{f(r1[1])} {f(rb[0])},{f(rb[1])} Z")
            g += P(d, fill=fill, stroke=GOLD, sw=0.55, extra=' stroke-opacity="0.7"')
            # ader
            g += P(f"M{f(cx+math.cos(a)*rr*0.3)},{f(cy+math.sin(a)*rr*0.3)} L{f(cx+math.cos(a)*rr*0.75)},{f(cy+math.sin(a)*rr*0.75)}",
                   stroke=GOLD_LIGHT, sw=0.4, extra=' stroke-opacity="0.5"')
    g += f'<circle cx="{f(cx)}" cy="{f(cy)}" r="{f(r*0.16)}" fill="{rad(GOLD_LIGHT, GOLD_DARK, cx, cy, r*0.16)}"/>'
    for i in range(10):
        a = 2 * math.pi * i / 10
        g += f'<circle cx="{f(cx+math.cos(a)*r*0.2)}" cy="{f(cy+math.sin(a)*r*0.2)}" r="{f(r*0.035)}" fill="{GOLD_LIGHT}"/>'
    g += "</g>"
    out.append(g)

def leaf(out, x, y, ang, L, col=GOLD, curl=0.25):
    a = math.radians(ang)
    ux, uy = math.cos(a), math.sin(a)
    nx, ny = -uy, ux
    keys = [(x, y), (x + ux * L * 0.4 + nx * L * curl * 0.4, y + uy * L * 0.4 + ny * L * curl * 0.4),
            (x + ux * L + nx * L * curl, y + uy * L + ny * L * curl)]
    out.append(P(ribbon(catmull(keys, 10), lambda t: L * 0.22 * math.sin(math.pi * t) ** 0.8 + 0.1),
                 fill=lin(GOLD_LIGHT, GOLD_DARK, x, y, keys[-1][0], keys[-1][1])))
    out.append(P(smooth(catmull(keys, 6)), stroke=GOLD_DARK, sw=0.5))

def flame_strand(base, ang, L, w, bend=0.5, col0=ORANGE, col1=ORANGE_LIGHT, hl=True):
    """Vloeiende vlam/lok: S-vormige penseelstreek met lichte binnenstreek."""
    a = math.radians(ang)
    ux, uy = math.cos(a), math.sin(a)
    nx, ny = -uy, ux
    bx, by = base
    keys = [(bx, by),
            (bx + ux * L * 0.3 + nx * L * bend * 0.18, by + uy * L * 0.3 + ny * L * bend * 0.18),
            (bx + ux * L * 0.68 - nx * L * bend * 0.08, by + uy * L * 0.68 - ny * L * bend * 0.08),
            (bx + ux * L + nx * L * bend * 0.3, by + uy * L + ny * L * bend * 0.3)]
    pts = catmull(keys, 10)
    s = P(ribbon(pts, taper(w, 0.2, 1.1)), fill=lin(col0, col1, bx, by, keys[-1][0], keys[-1][1]), stroke=GOLD_DARK, sw=0.45)
    if hl:
        s += P(ribbon(pts[2:-3], taper(w * 0.32, 0.25, 1.0)), fill=GOLD_LIGHT, op=0.75)
    return s

# ---------------------------------------------------------------- DRAAK
def dragon():
    out = []
    background(out)
    sun_disc(out, 80, 182, 66)
    xiangyun(out, 116, 340, 15, flip=True, op=0.92)
    xiangyun(out, 44, 560, 16, op=0.92)
    xiangyun(out, 116, 720, 14, flip=True, op=0.92)

    keys = [(110, 176), (124, 214), (114, 262), (68, 314), (40, 374), (60, 438), (116, 496),
            (130, 558), (98, 620), (48, 678), (44, 736), (84, 784), (112, 806)]
    spine = catmull(keys, 22)
    fr = frames_of(spine)
    N = len(spine) - 1

    def width(t):
        if t < 0.04:
            return 12.5 + t * 90
        return 17.5 * (1 - 0.86 * t) + 2.0

    def at(t):
        i = max(0, min(N, int(round(t * N))))
        return fr[i], width(i / N)

    # --- pootjes (achter het lijf)
    def leg(t, side):
        (x, y, tx, ty, nx, ny), wv = at(t)
        sx, sy = x + side * nx * wv * 0.5, y + side * ny * wv * 0.5
        ex, ey = sx + side * nx * 24 + tx * 6, sy + side * ny * 24 + ty * 6
        fx, fy = ex + tx * 13 + side * nx * 2, ey + ty * 13 + 3
        pts = catmull([(sx, sy), (sx + side * nx * 12 - tx * 2, sy + side * ny * 12 - ty * 2), (ex, ey), (fx, fy)], 10)
        s = P(ribbon(pts, lambda u: 5.2 - 2.2 * u), fill=lin(RED_LIGHT, RED_DARK, sx, sy, fx, fy), stroke=GOLD_LIGHT, sw=0.8)
        # schubbenstreepjes op de poot
        for u in (0.25, 0.45, 0.65):
            px, py = pts[int(u * (len(pts) - 1))]
            s += f'<circle cx="{f(px)}" cy="{f(py)}" r="1.6" fill="none" stroke="{GOLD_LIGHT}" stroke-width="0.6" stroke-opacity="0.8"/>'
        # vlammen bij de elleboog
        ang = math.degrees(math.atan2(-ty, -tx))
        for k, da in enumerate((-35, -10, 15)):
            s += flame_strand((ex, ey), ang + side * 20 + da, 15 - k * 2, 3.2, bend=0.6 * side)
        # klauwen
        for k in (-1, 0, 1):
            keysC = [(fx, fy), (fx + k * 4 + tx * 3, fy + 4), (fx + k * 6 + side * nx * 1.5, fy + 8.5)]
            s += P(ribbon(catmull(keysC, 6), lambda u: 1.3 * (1 - u) + 0.15), fill=GOLD_LIGHT, stroke=GOLD_DARK, sw=0.35)
        return s

    out.append(leg(0.14, 1) + leg(0.37, -1) + leg(0.6, 1) + leg(0.82, -1))

    # --- rugvinnen: vloeiende vlamslierten naar achteren
    fins = ""
    for i in range(10, N - 14, 11):
        (x, y, tx, ty, nx, ny) = fr[i]
        wv = width(i / N)
        bx, by = x + nx * wv * 0.8, y + ny * wv * 0.8
        ang = math.degrees(math.atan2(ny * 0.75 - ty * 0.85, nx * 0.75 - tx * 0.85))
        L = 15 * (1 - 0.55 * i / N) + 4
        fins += flame_strand((bx, by), ang, L, 2.8 * (1 - 0.5 * i / N) + 0.8, bend=-0.55, hl=(i % 2 == 0))
    out.append(fins)

    # --- schaduw + lijf
    left = [(x + nx * width(i / N), y + ny * width(i / N)) for i, (x, y, tx, ty, nx, ny) in enumerate(fr)]
    right = [(x - nx * width(i / N), y - ny * width(i / N)) for i, (x, y, tx, ty, nx, ny) in enumerate(fr)]
    body = smooth(left[::2] + [left[-1]] + right[::-1][::2], close=True)
    out.append(P(body, fill="#1e0204", op=0.5, extra=' transform="translate(3,3.5)"'))
    out.append(P(body, fill=lin(RED_DARK, RED, 0, 0, W, 0)))
    # rondingslicht langs de rug
    hl_l = [(x + nx * width(i / N) * 0.85, y + ny * width(i / N) * 0.85) for i, (x, y, tx, ty, nx, ny) in enumerate(fr)]
    hl_r = [(x + nx * width(i / N) * 0.15, y + ny * width(i / N) * 0.15) for i, (x, y, tx, ty, nx, ny) in enumerate(fr)]
    out.append(P(smooth(hl_l[::2] + hl_r[::-1][::2], close=True), fill=RED_LIGHT, op=0.25))

    # --- schubben: dicht, verspringend, van staart naar kop (zodat ze over elkaar vallen)
    arc = [0.0]
    for j in range(1, len(spine)):
        arc.append(arc[-1] + math.hypot(spine[j][0] - spine[j - 1][0], spine[j][1] - spine[j - 1][1]))

    def frame_at_len(Ls):
        j = 0
        while j < len(arc) - 1 and arc[j + 1] < Ls:
            j += 1
        return j

    scales = []
    Ls = arc[-1] - 6
    row = 0
    while Ls > 10:
        j = frame_at_len(Ls)
        (x, y, tx, ty, nx, ny) = fr[j]
        wv = width(j / N)
        r = max(1.7, wv * 0.27)
        lo, hi = -0.22, 0.84                         # van de buikrand tot vlak bij de rug
        span = (hi - lo) * wv
        count = max(1, int(round(span / (r * 1.75))))
        step = span / count
        shift = 0.5 * step if row % 2 else 0.0
        for k in range(count + (1 if row % 2 else 0)):
            o = hi * wv - (k * step + shift)         # van rug naar buik
            if o < lo * wv - 0.1:
                continue
            ox, oy = x + nx * o, y + ny * o
            tip = (ox + tx * r * 1.3, oy + ty * r * 1.3)
            l = (ox + nx * r, oy + ny * r)
            rr_ = (ox - nx * r, oy - ny * r)
            d = (f"M{f(l[0])},{f(l[1])} Q{f(l[0]+tx*r*1.15)},{f(l[1]+ty*r*1.15)} {f(tip[0])},{f(tip[1])} "
                 f"Q{f(rr_[0]+tx*r*1.15)},{f(rr_[1]+ty*r*1.15)} {f(rr_[0])},{f(rr_[1])} Z")
            shade = "#c92a29" if k % 2 else "#d63530"
            scales.append(P(d, fill=shade, stroke=GOLD_LIGHT, sw=0.55))
            scales.append(P(f"M{f(ox+nx*r*0.55+tx*r*0.45)},{f(oy+ny*r*0.55+ty*r*0.45)} "
                            f"Q{f(ox+tx*r*1.0)},{f(oy+ty*r*1.0)} {f(ox-nx*r*0.55+tx*r*0.45)},{f(oy-ny*r*0.55+ty*r*0.45)}",
                            stroke="#ff8a6a", sw=0.45, extra=' stroke-opacity="0.7"'))
        row += 1
        Ls -= r * 1.05
    out.append("".join(scales))

    # --- gouden buik met gebogen platen
    b_out = [(x - nx * width(i / N) * 0.99, y - ny * width(i / N) * 0.99) for i, (x, y, tx, ty, nx, ny) in enumerate(fr)][3:-3]
    b_in = [(x - nx * width(i / N) * 0.3, y - ny * width(i / N) * 0.3) for i, (x, y, tx, ty, nx, ny) in enumerate(fr)][3:-3]
    out.append(P(smooth(b_out[::2] + b_in[::-1][::2], close=True), fill=lin("#fbe1a0", "#d9a03e", 0, 0, W, 0), stroke=GOLD_DARK, sw=0.6))
    plates = ""
    i = 6
    while i < N - 6:
        (x, y, tx, ty, nx, ny) = fr[i]
        wv = width(i / N)
        a = (x - nx * wv * 0.96, y - ny * wv * 0.96)
        b = (x - nx * wv * 0.33, y - ny * wv * 0.33)
        m = ((a[0] + b[0]) / 2 + tx * wv * 0.22, (a[1] + b[1]) / 2 + ty * wv * 0.22)
        plates += f"M{f(a[0])},{f(a[1])} Q{f(m[0])},{f(m[1])} {f(b[0])},{f(b[1])} "
        i += max(3, int(wv * 0.35))
    out.append(P(plates, stroke=GOLD_DARK, sw=0.75, extra=' stroke-opacity="0.85"'))
    # contour
    out.append(P(body, stroke=GOLD_LIGHT, sw=1.3))

    # --- staart: waaier van vlamslierten
    (x, y, tx, ty, nx, ny) = fr[-1]
    base_ang = math.degrees(math.atan2(ty, tx))
    tail = ""
    for k, (da, L, w) in enumerate([(-70, 22, 3.6), (-40, 30, 4.2), (-10, 34, 4.6), (20, 30, 4.2), (50, 24, 3.6), (80, 18, 3)]):
        tail += flame_strand((x, y), base_ang + da, L, w, bend=0.7 if k % 2 else -0.7)
    out.append(tail)

    # --- KOP (kijkt naar links, naar de plugin)
    head = []
    # manen: waaier van vloeiende lokken achter de kop
    mane_base = [(108, 136), (114, 146), (118, 158), (119, 170), (116, 182), (110, 192), (102, 198)]
    angs = [-75, -45, -18, 8, 32, 56, 80]
    for (b, a) in zip(mane_base, angs):
        head.append(flame_strand(b, a, 40, 5.4, bend=0.7))
    for (b, a) in zip(mane_base[1:], angs[1:]):
        head.append(flame_strand((b[0] - 3, b[1]), a - 14, 28, 4.2, bend=-0.6, col0="#e8742a", col1=ORANGE))
    # hoorns: taps toelopend gewei met zijtakken
    for keysH, branch in [([(100, 138), (106, 120), (118, 104), (132, 92)], [(112, 114), (122, 116), (130, 112)]),
                          ([(92, 140), (94, 124), (102, 108), (112, 96)], [(96, 120), (88, 112), (84, 102)])]:
        pts = catmull(keysH, 10)
        head.append(P(ribbon(pts, lambda t: 3.6 * (1 - 0.75 * t) + 0.3), fill=lin(GOLD_DARK, GOLD_LIGHT, keysH[0][0], keysH[0][1], keysH[-1][0], keysH[-1][1]), stroke=GOLD_DARK, sw=0.5))
        head.append(P(ribbon(catmull(branch, 8), lambda t: 2.0 * (1 - 0.8 * t) + 0.2), fill=GOLD_LIGHT, stroke=GOLD_DARK, sw=0.4))
        # ringen op het gewei
        for u in (0.2, 0.35, 0.5):
            x0, y0 = pts[int(u * (len(pts) - 1))]
            head.append(f'<circle cx="{f(x0)}" cy="{f(y0)}" r="1.1" fill="{GOLD_DARK}" fill-opacity="0.6"/>')
    # onderkaak
    head.append(P("M110,176 C98,181 82,186 64,186 C55,186 48,183 46,178 C56,178 70,176 84,171 C95,168 103,167 111,167 Z",
                  fill=lin(RED, RED_DARK, 46, 170, 110, 186), stroke=GOLD_LIGHT, sw=1.1))
    # tong (krul)
    head.append(P(ribbon(catmull([(96, 173), (82, 176), (66, 178), (56, 174), (52, 168)], 8), taper(1.8, 0.2, 0.9)), fill="#ff8a7a"))
    # kop
    skull = ("M117,151 C116,134 105,125 92,127 C84,128 78,132 72,137 C64,141 54,141 46,142 "
             "C37,143 32,150 35,157 C37,161 43,162 49,161 C60,161 72,163 84,167 C96,171 109,171 117,164 Z")
    head.append(P(skull, fill="#1e0204", op=0.45, extra=' transform="translate(2,2.5)"'))
    head.append(P(skull, fill=lin(RED_LIGHT, RED_DARK, 35, 130, 117, 168)))
    # snuitrug-licht
    head.append(P(brush([(98, 131), (84, 133), (70, 139), (52, 143), (40, 146)], 2.0, 0.3, 1.0), fill=RED_LIGHT, op=0.8))
    head.append(P(skull, stroke=GOLD_LIGHT, sw=1.3))
    # tanden
    teeth = ""
    for x in (52, 59, 66, 73, 80):
        teeth += f"M{x},162 Q{x+1.5},167 {x+2.6},169 Q{x+3.4},166 {x+5},162.5 Z "
    head.append(P(teeth, fill="#fff6e0", stroke=GOLD_DARK, sw=0.35))
    head.append(P("M86,166.5 Q88,172 89,177 Q90.5,172 92,167.5 Z", fill="#fff6e0", stroke=GOLD_DARK, sw=0.35))
    # neuskrul en wangkrul (penseel-spiralen)
    head.append(P(spiral_brush(44, 149, 5.5, 1.3, 1.4, a0=0.5), fill=GOLD_LIGHT))
    head.append(P(spiral_brush(101, 154, 8, 1.5, 1.5, a0=3.0, ccw=True), fill=GOLD_LIGHT))
    head.append(P(spiral_brush(60, 152, 4.5, 1.0, 1.3, a0=1.0), fill=GOLD, op=0.9))
    # wenkbrauw: drie vlammetjes
    for (bx, by, a, L) in [(74, 137, -150, 14), (80, 133, -140, 18), (88, 131, -130, 20)]:
        head.append(flame_strand((bx + 14, by + 2), a + 180 + 170, L, 2.6, bend=0.5, hl=False))
    # oog
    head.append(P("M76,142 C79,136 88,135 92,140 C89,146 80,147 76,142 Z", fill=lin(GOLD_LIGHT, "#e8a23a", 76, 138, 92, 146), stroke=GOLD_DARK, sw=0.8))
    head.append(f'<circle cx="83" cy="141.5" r="2.9" fill="#2a0505"/>')
    head.append(f'<circle cx="82" cy="140.4" r="1" fill="#ffffff"/>')
    # snorharen: lange vloeiende penseelstreken
    head.append(P(brush([(40, 153), (32, 168), (30, 188), (38, 206), (34, 224), (22, 236), (18, 248)], 1.8, 0.1, 1.0), fill=GOLD_LIGHT))
    head.append(P(brush([(46, 145), (36, 136), (28, 122), (30, 106), (24, 94), (16, 88)], 1.6, 0.1, 1.0), fill=GOLD_LIGHT))
    # baard
    for (b, a, L) in [((56, 185), 105, 24), ((64, 186), 92, 28), ((72, 185), 78, 24), ((80, 183), 64, 18)]:
        head.append(flame_strand(b, a, L, 3.2, bend=0.5))
    out.extend(head)

    # wolken voor het lijf (diepte)
    xiangyun(out, 46, 428, 12, op=0.97, tail=False)
    xiangyun(out, 60, 816, 14, op=0.97)
    seal(out)
    frame(out)
    return out

# ---------------------------------------------------------------- OX
def ox():
    out = []
    background(out)
    sun_disc(out, 80, 182, 66)

    def X(v, s):
        return 80 + s * (v - 80)

    # hoorns met kleurverloop en ringen
    for s in (-1, 1):
        d = (f"M{f(X(66,s))},146 C{f(X(52,s))},146 {f(X(29,s))},141 {f(X(25,s))},118 "
             f"C{f(X(23,s))},105 {f(X(29,s))},95 {f(X(38,s))},90 "
             f"C{f(X(34,s))},103 {f(X(36,s))},121 {f(X(48,s))},130 "
             f"C{f(X(56,s))},135 {f(X(64,s))},134 {f(X(70,s))},134 Z")
        out.append(P(d, fill="#1e0204", op=0.4, extra=' transform="translate(2,2.5)"'))
        out.append(P(d, fill=lin(CREAM, "#b98a4c", X(66, s), 140, X(38, s), 92), stroke=GOLD_DARK, sw=1.2))
        out.append(P(brush([(X(62, s), 142), (X(44, s), 138), (X(32, s), 124), (X(31, s), 106)], 1.4, 0.2, 1.0), fill="#ffffff", op=0.45))
        for (a, b) in [((35, 126), (42, 121)), ((29, 113), (36, 112)), ((30, 101), (37, 103))]:
            out.append(P(f"M{f(X(a[0],s))},{a[1]} Q{f(X((a[0]+b[0])/2,s))},{f((a[1]+b[1])/2+2)} {f(X(b[0],s))},{b[1]}", stroke=GOLD_DARK, sw=0.9))
        # oor
        e = (f"M{f(X(62,s))},152 C{f(X(50,s))},145 {f(X(35,s))},149 {f(X(28,s))},158 "
             f"C{f(X(39,s))},167 {f(X(54,s))},167 {f(X(63,s))},162 Z")
        out.append(P(e, fill=lin(RED_LIGHT, RED_DARK, X(30, s), 150, X(62, s), 165), stroke=GOLD_LIGHT, sw=1.1))
        out.append(P(brush([(X(60, s), 157), (X(50, s), 154), (X(40, s), 155), (X(33, s), 158)], 1.6, 0.2, 1.0), fill=GOLD_LIGHT, op=0.9))

    # kop
    head = ("M64,137 C70,131 90,131 96,137 C104,146 105,161 100,177 C98,189 98,201 100,213 "
            "C102,225 96,237 80,239 C64,237 58,225 60,213 C62,201 62,189 60,177 C55,161 56,146 64,137 Z")
    out.append(P(head, fill="#1e0204", op=0.45, extra=' transform="translate(2,3)"'))
    out.append(P(head, fill=lin(RED_LIGHT, RED_DARK, 60, 135, 100, 238)))
    out.append(P(brush([(80, 140), (80, 170), (80, 200), (80, 214)], 3.2, 0.3, 1.0), fill=RED_LIGHT, op=0.5))
    out.append(P(head, stroke=GOLD_LIGHT, sw=1.4))
    # haarlok op het voorhoofd
    for (b, a, L, bnd) in [((80, 136), -110, 16, 0.6), ((80, 136), -70, 16, -0.6), ((80, 136), -90, 12, 0.3)]:
        out.append(flame_strand(b, a, L, 3, bend=bnd, col0=RED_DARK, col1=RED_LIGHT, hl=True))
    peony(out, 80, 156, 12)
    # krullen op de wangen (penseel)
    out.append(P(spiral_brush(68, 196, 7, 1.4, 1.5, a0=0.0), fill=GOLD_LIGHT))
    out.append(P(spiral_brush(92, 196, 7, 1.4, 1.5, a0=math.pi, ccw=True), fill=GOLD_LIGHT))
    out.append(P(brush([(66, 186), (62, 200), (64, 214)], 1.0, 0.2, 1.0), fill=GOLD, op=0.8))
    out.append(P(brush([(94, 186), (98, 200), (96, 214)], 1.0, 0.2, 1.0), fill=GOLD, op=0.8))
    # ogen
    for s in (-1, 1):
        cx = 80 + s * 13
        out.append(P(f"M{f(cx-7.5)},176 C{f(cx-3)},169.5 {f(cx+3)},169.5 {f(cx+7.5)},176 C{f(cx+3)},181 {f(cx-3)},181 {f(cx-7.5)},176 Z",
                     fill=lin(GOLD_LIGHT, "#e8a23a", cx, 170, cx, 181), stroke=GOLD_DARK, sw=0.8))
        out.append(f'<circle cx="{f(cx)}" cy="176" r="2.8" fill="#2a0505"/>')
        out.append(f'<circle cx="{f(cx-1)}" cy="175" r="0.95" fill="#ffffff"/>')
        out.append(P(brush([(cx - 9 * s * -1, 168.5), (cx, 164.5), (cx + 9 * s * -1 * -1, 167.5)], 1.3, 0.3, 1.0) if False else
                     brush([(cx - 9, 168), (cx - 2, 164.5), (cx + 9, 167)], 1.3, 0.25, 1.0), fill=GOLD))
    # snuit
    out.append(f'<ellipse cx="80" cy="224.5" rx="20.5" ry="13.5" fill="{lin("#fbe7bd", "#cfa564", 80, 211, 80, 238)}" stroke="{GOLD_DARK}" stroke-width="1.2"/>')
    out.append(P("M66,218 Q80,212 94,218", stroke="#ffffff", sw=1.2, extra=' stroke-opacity="0.55"'))
    for s in (-1, 1):
        out.append(f'<ellipse cx="{80+s*8}" cy="225" rx="3.5" ry="4.6" fill="#6e0e12"/>')
        out.append(P(spiral_brush(80 + s * 8, 225, 6.5, 0.7, 0.6, a0=(math.pi if s < 0 else 0), ccw=s > 0), fill=GOLD_DARK, op=0.6))
    # neusring
    out.append(f'<circle cx="80" cy="242" r="9" fill="none" stroke="{GOLD_DARK}" stroke-width="3.8"/>')
    out.append(f'<circle cx="80" cy="242" r="9" fill="none" stroke="{lin(GOLD_LIGHT, GOLD_DARK, 71, 233, 89, 251)}" stroke-width="2.3"/>')

    # ---------- lopende ox in profiel, papercut
    oy = 486
    def Q(x, y):
        return f"{f(x)},{f(oy+y)}"
    legs = ""
    for (x0, x1, dx, back) in [(40, 50, -5, True), (55, 64, 4, False), (104, 113, -4, True), (116, 125, 5, False)]:
        col = lin("#8a1215", "#6a0b0e", 0, oy, 0, oy + 60) if back else lin(RED, RED_DARK, 0, oy + 20, 0, oy + 60)
        d = (f"M{Q(x0,20)} C{Q(x0+1,34)} {Q(x0+dx-1,44)} {Q(x0+dx,54)} L{Q(x0+dx-1,60)} L{Q(x1+dx+1,60)} L{Q(x1+dx,54)} "
             f"C{Q(x1+dx+1,44)} {Q(x1+2,32)} {Q(x1,20)} Z")
        legs += P(d, fill=col, stroke=GOLD_LIGHT, sw=0.9)
        legs += f'<rect x="{f(x0+dx-1.5)}" y="{f(oy+55)}" width="{f(x1-x0+3)}" height="5" rx="1.5" fill="{lin(GOLD_LIGHT, GOLD_DARK, 0, oy+55, 0, oy+60)}"/>'
    out.append(legs)
    # staart (vloeiend) met pluim
    out.append(P(brush([(31, oy - 2), (22, oy + 6), (17, oy + 22), (20, oy + 38)], 1.8, 0.1, 0.6), fill=RED_DARK, stroke=GOLD_LIGHT, sw=0.5))
    for a, L, bnd in ((80, 14, 0.6), (105, 15, -0.6), (95, 11, 0.2)):
        out.append(flame_strand((20, oy + 37), a, L, 3, bend=bnd))
    body = (f"M{Q(30,4)} C{Q(30,-8)} {Q(44,-13)} {Q(60,-13)} "
            f"C{Q(80,-13)} {Q(96,-19)} {Q(110,-19)} C{Q(118,-19)} {Q(124,-15)} {Q(128,-11)} "
            f"C{Q(134,-9)} {Q(140,-5)} {Q(144,3)} C{Q(148,11)} {Q(148,19)} {Q(144,23)} "
            f"C{Q(140,27)} {Q(132,26)} {Q(128,22)} C{Q(124,26)} {Q(120,32)} {Q(114,36)} "
            f"C{Q(96,38)} {Q(72,38)} {Q(56,34)} C{Q(44,32)} {Q(34,28)} {Q(30,18)} Z")
    out.append(P(body, fill="#1e0204", op=0.45, extra=' transform="translate(2.5,3)"'))
    out.append(P(body, fill=lin(RED_LIGHT, RED_DARK, 0, oy - 19, 0, oy + 38)))
    out.append(P(brush([(36, oy - 4), (60, oy - 10), (90, oy - 13), (112, oy - 15), (128, oy - 8)], 2.4, 0.2, 1.0), fill=RED_LIGHT, op=0.7))
    out.append(P(body, stroke=GOLD_LIGHT, sw=1.4))
    # hoorn, oor, oog, neus
    out.append(P(f"M{Q(130,-8)} C{Q(132,-21)} {Q(140,-29)} {Q(151,-27)} C{Q(143,-22)} {Q(138,-16)} {Q(136,-6)} Z",
                 fill=lin(CREAM, "#b98a4c", 130, oy - 8, 151, oy - 27), stroke=GOLD_DARK, sw=0.9))
    out.append(P(f"M{Q(126,-4)} C{Q(120,-11)} {Q(111,-11)} {Q(106,-6)} C{Q(113,-1)} {Q(120,0)} {Q(126,-2)} Z", fill=RED_DARK, stroke=GOLD_LIGHT, sw=0.8))
    out.append(f'<circle cx="136.5" cy="{oy+3}" r="2.1" fill="#2a0505"/><circle cx="135.8" cy="{oy+2.3}" r="0.7" fill="#fff"/>')
    out.append(P(brush([(131, oy - 1), (136, oy - 3.5), (141, oy - 1)], 0.9, 0.3, 1.0), fill=GOLD))
    out.append(f'<ellipse cx="144" cy="{oy+17}" rx="1.4" ry="2.2" fill="#6e0e12"/>')
    out.append(P(f"M{Q(137,21)} Q{Q(141,25)} {Q(146,21)}", stroke=GOLD, sw=0.9))
    # papercut-ornament in het lijf: pioenroos + rankende krullen + bladeren
    peony(out, 80, oy + 10, 14)
    out.append(P(brush([(94, oy + 12), (104, oy + 4), (114, oy + 6), (118, oy + 16)], 1.3, 0.2, 1.0), fill=GOLD_LIGHT))
    out.append(P(spiral_brush(112, oy + 13, 6, 1.1, 1.3, a0=-1.0), fill=GOLD_LIGHT))
    out.append(P(brush([(66, oy + 14), (56, oy + 22), (46, oy + 20), (40, oy + 12)], 1.3, 0.2, 1.0), fill=GOLD_LIGHT))
    out.append(P(spiral_brush(44, oy + 13, 5.5, 1.0, 1.3, a0=2.5, ccw=True), fill=GOLD_LIGHT))
    leaf(out, 96, oy + 2, -30, 14)
    leaf(out, 63, oy + 4, 210, 13, curl=-0.25)
    leaf(out, 98, oy + 22, 30, 11)
    for (x, y) in [(70, 28), (90, 28), (102, 26), (52, 26)]:
        out.append(f'<circle cx="{x}" cy="{oy+y}" r="1.4" fill="{RED_DEEP}"/>')

    # wolken, bloemen, ranken
    xiangyun(out, 42, 342, 16, op=0.95)
    peony(out, 118, 366, 18)
    leaf(out, 104, 378, 160, 15, curl=-0.12)
    leaf(out, 130, 382, 60, 13, curl=0.12)
    out.append(P(spiral_brush(100, 404, 7, 1.1, 1.5, a0=-1.2), fill=GOLD, op=0.9))
    xiangyun(out, 116, 622, 15, flip=True, op=0.95)
    peony(out, 42, 668, 20)
    leaf(out, 58, 682, 25, 15, curl=0.12)
    leaf(out, 28, 688, 130, 13, curl=-0.12)
    out.append(P(spiral_brush(58, 712, 7, 1.1, 1.5, a0=2.0, ccw=True), fill=GOLD, op=0.9))
    xiangyun(out, 92, 786, 17, op=0.97)

    seal(out)
    frame(out)
    return out

def write(name, parts):
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">\n'
           f'<defs>{"".join(defs)}</defs>\n' + "\n".join(parts) + "\n</svg>\n")
    open(name, "w").write(svg)
    return len(svg)

if __name__ == "__main__":
    outdir = sys.argv[1] if len(sys.argv) > 1 else "."
    d = dragon(); print("dragon.svg", write(f"{outdir}/dragon.svg", d), "bytes")
    defs.clear()
    o = ox(); print("ox.svg", write(f"{outdir}/ox.svg", o), "bytes")
