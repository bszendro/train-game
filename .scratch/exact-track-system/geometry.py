#!/usr/bin/env python3
"""Throwaway prototype for the exact track system (see spec.md beside this file).

Holds the proposed piece set in exact arithmetic (4 rational coefficients, headings in steps of
15°), builds the proposed default layout from one anchor piece, checks every declared connection
by exact equality, checks the pieces' bodies (ballast beds) for clearance, and renders:

  drawings/pieces.svg    one panel per piece type, joints labelled with their exact coordinates
  drawings/layout.svg    the new default layout
  drawings/*.png         rough raster previews of the same (no text), for a quick look

Run: python3 .scratch/exact-track-system/geometry.py
Stdlib only. Exits non-zero if any connection is not exact.
"""
from __future__ import annotations

import math
import os
import struct
import sys
import zlib
from fractions import Fraction as F
from functools import reduce

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "drawings")


# ---------------------------------------------------------------------------------------------
# Exact numbers. Q: a + b√2 + c√3 + d√6 with rational a, b, c, d: the field Q(√2, √3), which holds
# cos and sin of every multiple of 15°. 1, √2, √3 and √6 are linearly independent over Q, so two
# numbers are equal exactly when their four coefficients are.


class Q:
    __slots__ = ("v",)

    def __init__(self, a=0, b=0, c=0, d=0):
        self.v = (F(a), F(b), F(c), F(d))

    @staticmethod
    def of(x) -> "Q":
        return x if isinstance(x, Q) else Q(x)

    def __add__(self, o):
        o = Q.of(o)
        return Q(*(x + y for x, y in zip(self.v, o.v)))

    __radd__ = __add__

    def __neg__(self):
        return Q(*(-x for x in self.v))

    def __sub__(self, o):
        return self + (-Q.of(o))

    def __rsub__(self, o):
        return Q.of(o) - self

    def __mul__(self, o):
        a1, b1, c1, d1 = self.v
        a2, b2, c2, d2 = Q.of(o).v
        return Q(
            a1 * a2 + 2 * b1 * b2 + 3 * c1 * c2 + 6 * d1 * d2,
            a1 * b2 + b1 * a2 + 3 * c1 * d2 + 3 * d1 * c2,
            a1 * c2 + c1 * a2 + 2 * b1 * d2 + 2 * d1 * b2,
            a1 * d2 + d1 * a2 + b1 * c2 + c1 * b2,
        )

    __rmul__ = __mul__

    def __eq__(self, o):
        return self.v == Q.of(o).v

    def __hash__(self):
        return hash(self.v)

    def __float__(self):
        a, b, c, d = self.v
        return float(a) + float(b) * math.sqrt(2) + float(c) * math.sqrt(3) + float(d) * math.sqrt(6)

    def is_zero(self):
        return not any(self.v)

    def denominators(self):
        return [c.denominator for c in self.v]

    def __repr__(self):
        terms = []
        for coef, root in zip(self.v, ("", "√2", "√3", "√6")):
            if coef == 0:
                continue
            s = str(coef) if coef.denominator == 1 else f"({coef})"
            if root:
                s = (root if coef == 1 else "-" + root if coef == -1 else s + root)
            terms.append(s)
        if not terms:
            return "0"
        out = terms[0]
        for t in terms[1:]:
            out += " - " + t[1:] if t.startswith("-") else " + " + t
        return out


def _conj(x, s2, s3):
    a, b, c, d = x.v
    return Q(a, s2 * b, s3 * c, s2 * s3 * d)


def inv(x) -> Q:
    """1/x, exact: multiply by the three conjugates, which makes the denominator rational."""
    x = Q.of(x)
    y = _conj(x, -1, 1) * _conj(x, 1, -1) * _conj(x, -1, -1)
    n = x * y
    assert n.v[1] == n.v[2] == n.v[3] == 0 and n.v[0] != 0
    return y * (1 / n.v[0])


SQ3 = Q(0, 0, 1, 0)
STEP = 15         # degrees per heading step
N = 24            # headings and rotations count in steps of 15°; a half turn is 12 steps
HALF_TURN = N // 2

# cos and sin of k·15°, k = 0..23, built by repeated exact rotation from cos 15° and sin 15°.
C15 = Q(0, F(1, 4), 0, F(1, 4))   # (√6 + √2) / 4
S15 = Q(0, F(-1, 4), 0, F(1, 4))  # (√6 − √2) / 4
COS, SIN = [Q(1)], [Q(0)]
for _ in range(N - 1):
    c, s = COS[-1], SIN[-1]
    COS.append(c * C15 - s * S15)
    SIN.append(s * C15 + c * S15)
assert COS[6] == 0 and SIN[6] == 1 and COS[12] == -1 and SIN[12] == 0
assert COS[2] == SQ3 * F(1, 2) and SIN[2] == F(1, 2)
assert C15 * C15 + S15 * S15 == 1


def rot(k: int, p):
    x, y = p
    k %= N
    return (COS[k] * x - SIN[k] * y, SIN[k] * x + COS[k] * y)


def fpt(p):
    return (float(p[0]), float(p[1]))


# ---------------------------------------------------------------------------------------------
# Design constants. Free (rational) choices first, then what follows from them exactly.

R1 = Q(F(713, 2))       # 356.5 mm, as Fleischmann's 6120
BASE = 250              # the base length: straights, switches, counter curves and the slip
SLIP = BASE             # double slip / crossing length: its diagonal joints lie at ±125 along x
HALF = Q(SLIP // 2) * (2 - SQ3)   # half the track spacing: 125·tan 15° = 125(2 − √3) ≈ 33.494
D = HALF * 2                      # track spacing: 250(2 − √3) = 500 − 250√3 ≈ 66.987
R2 = R1 + D                       # ≈ 423.49, concentric with R1
SWITCH = BASE           # standard switch and counter curve length along the track
BODY = F(164, 5)         # 32.8 mm: a piece's body (ballast bed) width, the same for every piece
STUB = 50               # buffer stop drawn length

assert float(D) > 66.98 and float(D) < 66.99
# tan 15° = 2 − √3, so (125, HALF) points exactly along 15°: 125·sin 15° == HALF·cos 15°.
assert Q(SLIP // 2) * SIN[1] == HALF * COS[1]


# ---------------------------------------------------------------------------------------------
# Floating-point path fitting. Only joints are exact; a path is whatever simple curve fits
# between its two joints: a line, an arc, an arc then a line, or two arcs (a biarc).

def norm_angle(a):
    while a <= -math.pi:
        a += 2 * math.pi
    while a > math.pi:
        a -= 2 * math.pi
    return a


def seg_line(p0, p1):
    return ("L", p0, p1)


def seg_arc(c, r, a0, sweep):
    return ("A", c, r, a0, sweep)


def arc_from(p, th, r, sweep):
    n = 1 if sweep > 0 else -1
    c = (p[0] - n * r * math.sin(th), p[1] + n * r * math.cos(th))
    a0 = th - n * math.pi / 2
    end = (c[0] + r * math.cos(a0 + sweep), c[1] + r * math.sin(a0 + sweep))
    return seg_arc(c, r, a0, sweep), end


def arc_through(p, t, q):
    """The arc leaving p with unit tangent t and passing through q."""
    n = (-t[1], t[0])
    v = (q[0] - p[0], q[1] - p[1])
    vn = v[0] * n[0] + v[1] * n[1]
    if abs(vn) < 1e-12:
        return seg_line(p, q), math.inf
    rs = (v[0] ** 2 + v[1] ** 2) / (2 * vn)
    c = (p[0] + rs * n[0], p[1] + rs * n[1])
    a0 = math.atan2(p[1] - c[1], p[0] - c[0])
    a1 = math.atan2(q[1] - c[1], q[0] - c[0])
    sw = a1 - a0
    if rs > 0:
        while sw <= 0:
            sw += 2 * math.pi
    else:
        while sw >= 0:
            sw -= 2 * math.pi
    return seg_arc(c, abs(rs), a0, sw), abs(rs)


def fit(p0, th0, p1, th1):
    """Segments from p0 (travelling at th0) to p1 (arriving at th1), and the tightest radius."""
    phi = norm_angle(th1 - th0)
    dx, dy = p1[0] - p0[0], p1[1] - p0[1]
    x = dx * math.cos(th0) + dy * math.sin(th0)
    y = -dx * math.sin(th0) + dy * math.cos(th0)
    if abs(phi) < 1e-12:
        if abs(y) < 1e-9:
            return [seg_line(p0, p1)], math.inf
    else:
        n = 1 if phi > 0 else -1
        a = abs(phi)
        # Arc of radius R through phi, then a straight of t:  R sin a + t cos phi = x,
        # n R (1 - cos a) + t sin phi = y.
        for order in ("arc-line", "line-arc"):
            if order == "arc-line":
                m = [[math.sin(a), math.cos(phi)], [n * (1 - math.cos(a)), math.sin(phi)]]
            else:
                m = [[math.sin(a), 1.0], [n * (1 - math.cos(a)), 0.0]]
            det = m[0][0] * m[1][1] - m[0][1] * m[1][0]
            if abs(det) < 1e-12:
                continue
            r = (x * m[1][1] - m[0][1] * y) / det
            t = (m[0][0] * y - x * m[1][0]) / det
            if r > 0 and t > -1e-9:
                t = max(t, 0.0)
                if order == "arc-line":
                    arc, e = arc_from(p0, th0, r, phi)
                    segs = [arc] + ([seg_line(e, p1)] if t > 1e-9 else [])
                else:
                    s = (p0[0] + t * math.cos(th0), p0[1] + t * math.sin(th0))
                    arc, _ = arc_from(s, th0, r, phi)
                    segs = ([seg_line(p0, s)] if t > 1e-9 else []) + [arc]
                return segs, r
    # Biarc with equal tangent lengths.
    t0 = (math.cos(th0), math.sin(th0))
    t1 = (math.cos(th1), math.sin(th1))
    v = (dx, dy)
    vt = v[0] * (t0[0] + t1[0]) + v[1] * (t0[1] + t1[1])
    tt = t0[0] * t1[0] + t0[1] * t1[1]
    vv = dx * dx + dy * dy
    if abs(1 - tt) < 1e-12:
        dd = vv / (4 * (v[0] * t1[0] + v[1] * t1[1]))
    else:
        dd = (-vt + math.sqrt(vt * vt + 2 * (1 - tt) * vv)) / (2 * (1 - tt))
    pm = ((p0[0] + dd * t0[0] + p1[0] - dd * t1[0]) / 2, (p0[1] + dd * t0[1] + p1[1] - dd * t1[1]) / 2)
    s1, r1 = arc_through(p0, t0, pm)
    s2r, r2 = arc_through(p1, (-t1[0], -t1[1]), pm)
    s2 = reverse_seg(s2r)
    return [s1, s2], min(r1, r2)


def reverse_seg(s):
    if s[0] == "L":
        return ("L", s[2], s[1])
    _, c, r, a0, sw = s
    return ("A", c, r, a0 + sw, -sw)


def sample(seg, step=2.0):
    """Points (x, y, tx, ty) along a segment."""
    if seg[0] == "L":
        (x0, y0), (x1, y1) = seg[1], seg[2]
        L = math.hypot(x1 - x0, y1 - y0)
        n = max(1, int(L / step))
        tx, ty = (x1 - x0) / L, (y1 - y0) / L
        return [(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, tx, ty) for i in range(n + 1)]
    _, c, r, a0, sw = seg
    n = max(2, int(abs(sw) * r / step))
    out = []
    for i in range(n + 1):
        a = a0 + sw * i / n
        sg = 1 if sw > 0 else -1
        out.append((c[0] + r * math.cos(a), c[1] + r * math.sin(a), -sg * math.sin(a), sg * math.cos(a)))
    return out


def seg_length(seg):
    if seg[0] == "L":
        return math.dist(seg[1], seg[2])
    return abs(seg[4]) * seg[2]


# ---------------------------------------------------------------------------------------------
# Piece types: exact joints first; paths fitted between them.


class PieceType:
    def __init__(self, id, desc, joints, paths=(), states=(), stub=0, explicit=None, trims=None):
        self.id = id
        self.desc = desc
        # joints: name -> ((Q x, Q y), heading in 15° steps, pointing out of the piece)
        self.joints = {n: ((Q.of(p[0]), Q.of(p[1])), h % N) for n, (p, h) in joints.items()}
        self.paths = {}  # (from, to) -> (segments, tightest radius)
        for a, b in paths:
            (pa, ha), (pb, hb) = self.joints[a], self.joints[b]
            # Travel enters at a against its outward heading, leaves at b along b's heading.
            self.paths[(a, b)] = fit(fpt(pa), math.radians(STEP * ha + 180), fpt(pb), math.radians(STEP * hb))
        for key, segs in (explicit or {}).items():
            radii = [g[2] for g in segs if g[0] == "A"]
            self.paths[key] = (segs, min(radii) if radii else math.inf)
        self.states = list(states)
        self.stub = stub
        # joint -> path whose body is trimmed by the strip ahead of that joint (see end_face_check)
        self.trims = dict(trims or {})


def straight(id, L):
    return PieceType(id, f"Straight, {L} mm", {"A": ((0, 0), HALF_TURN), "B": ((L, 0), 0)}, [("A", "B")])


def curve(id, r, k, rname):
    """A plain curve of radius r through k·15°."""
    return PieceType(
        id, f"Curve, {rname} ≈ {float(r):.2f} mm, {STEP * k:g}°",
        {"A": ((0, 0), HALF_TURN), "B": ((r * SIN[k], r - r * COS[k]), k)}, [("A", "B")])


def counter(id, side):
    return PieceType(
        id, f"Counter curve {'left' if side > 0 else 'right'}, {SWITCH} mm along, 15°: "
        "brings a switch branch back parallel at the track spacing",
        {"A": ((0, 0), HALF_TURN), "B": ((SWITCH, side * HALF), side)}, [("A", "B")])


def std_switch(id, side):
    return PieceType(
        id, f"Standard switch {'left' if side > 0 else 'right'}, {SWITCH} mm, 15°",
        {"A": ((0, 0), HALF_TURN), "B": ((SWITCH, 0), 0), "C": ((SWITCH, side * HALF), side)},
        [("A", "B"), ("A", "C")], ["A→B", "A→C"])


def three_way(id):
    return PieceType(
        id, f"Three-way switch, {SWITCH} mm, 15° each side",
        {"A": ((0, 0), HALF_TURN), "B": ((SWITCH, 0), 0), "C": ((SWITCH, HALF), 1),
         "D": ((SWITCH, -HALF), -1)},
        [("A", "B"), ("A", "C"), ("A", "D")], ["A→B", "A→C (left)", "A→D (right)"])


def crossing(id, slips):
    joints = {"A": ((0, 0), HALF_TURN), "B": ((SLIP, 0), 0), "C": ((0, -HALF), HALF_TURN + 1), "D": ((SLIP, HALF), 1)}
    paths = [("A", "B"), ("C", "D")] + ([("A", "D"), ("C", "B")] if slips else [])
    return PieceType(
        id, ("Double slip" if slips else "Crossing") + f", {SLIP} mm, 15°", joints, paths,
        ["crossing: A↔B, C↔D", "branch: A↔D, C↔B"] if slips else [])


# The crossover between the loops in a loop end spans 60° and is built Fleischmann's way: from a
# mirror pair of curved switches, joined outer B to inner C. A→B is an R1 arc through 30°; A→C is
# a straight lead of D, then the same R1 arc, so C is B moved D along the root's axis. On the inner
# loop the switch's root sits at the row and B carries the loop round; its C leads out. The mirror
# switch sits 60° up the outer loop, root pointing up, and the outer loop runs through its C route.
# The crossover route is lead + R1 60°: the inner R1 circle moved D along the rows. With θ = 30°
# and lead = D the outer loop meets the row and the 90° point exactly where the concentric R2 loop
# would (checked in default_layout), so only the 30°–90° stretch leaves the R2 circle.
# Its two routes are the same circle moved D, so their bodies only part about 34° round: at B the
# C route's body still crosses B's end face. As on Fleischmann's 6174/6175, the C route's body is
# trimmed where it enters the strip ahead of B (see end_face_check), so a plain piece fits at B.
CS_TURN = 2               # 30°, in 15° steps


def curved_switch(id, side):
    """BW30L (side +1) / BW30R (−1): B = R1 30°; C = a straight of D, then R1 30°."""
    b = (R1 * SIN[CS_TURN], side * (R1 - R1 * COS[CS_TURN]))
    return PieceType(
        id, f"Curved switch {'left' if side > 0 else 'right'}: B = R1 30°; C = {float(D):.1f} straight + R1 30°",
        {"A": ((0, 0), HALF_TURN), "B": (b, side * CS_TURN), "C": ((b[0] + D, b[1]), side * CS_TURN)},
        [("A", "B"), ("A", "C")], ["A→B", "A→C"], trims={"B": ("A", "C")})


def buffer_stop(id):
    return PieceType(id, f"Buffer stop (drawn {STUB} mm)", {"A": ((0, 0), HALF_TURN)}, [], ["dead end"], STUB)


CATALOG = {t.id: t for t in [
    straight("G250", 250),
    curve("R1-30", R1, 2, "R1"), curve("R1-15", R1, 1, "R1"),
    curve("R2-30", R2, 2, "R2"), curve("R2-15", R2, 1, "R2"),
    counter("GK15L", 1), counter("GK15R", -1),
    std_switch("W15L", 1), std_switch("W15R", -1),
    three_way("DW15"),
    crossing("DKW15", True), crossing("X15", False),
    curved_switch("BW30L", 1), curved_switch("BW30R", -1),
    buffer_stop("P"),
]}


# ---------------------------------------------------------------------------------------------
# Layouts: one anchor piece; every other piece attaches one of its joints to a placed joint.


class Layout:
    def __init__(self, name):
        self.name = name
        self.pieces = {}   # id -> (type, (Q x, Q y) position, k rotation)
        self.order = []
        self.connections = []  # ((pid, joint), (pid, joint), declared?)
        self._n = 0
        self.last = None

    def _id(self, pid):
        if pid is None:
            self._n += 1
            pid = f"_{self._n}"
        return pid

    def anchor(self, type_id, pos, k, pid=None):
        pid = self._id(pid)
        self.pieces[pid] = (CATALOG[type_id], (Q.of(pos[0]), Q.of(pos[1])), k % N)
        self.order.append(pid)
        self.last = pid
        return pid

    def joint(self, pid, j):
        t, pos, k = self.pieces[pid]
        p, h = t.joints[j]
        rp = rot(k, p)
        return (pos[0] + rp[0], pos[1] + rp[1]), (h + k) % N

    def attach(self, type_id, joint="A", to=None, pid=None):
        """Attach `joint` of a new piece to `to` = (piece, joint), by default (last piece, B)."""
        to = to or (self.last, "B")
        t = CATALOG[type_id]
        wp, wh = self.joint(*to)
        lp, lh = t.joints[joint]
        k = (wh + HALF_TURN - lh) % N
        rp = rot(k, lp)
        pid = self._id(pid)
        self.pieces[pid] = (t, (wp[0] - rp[0], wp[1] - rp[1]), k)
        self.order.append(pid)
        self.connections.append(((pid, joint), to, False))
        self.last = pid
        return pid

    def chain(self, *type_ids):
        for t in type_ids:
            self.attach(t)
        return self.last

    def connect(self, a, b):
        self.connections.append((a, b, True))

    def check(self):
        """Exact check of every connection; returns the declared ones with their (zero) gap."""
        ok, report = True, []
        for a, b, declared in self.connections:
            (pa, ha), (pb, hb) = self.joint(*a), self.joint(*b)
            exact = pa[0] == pb[0] and pa[1] == pb[1] and (ha + HALF_TURN) % N == hb
            gap = math.dist(fpt(pa), fpt(pb))
            if declared or not exact:
                report.append((a, b, exact, gap, pa))
            ok &= exact
        return ok, report

    def open_joints(self):
        used = {x for a, b, _ in self.connections for x in (a, b)}
        return [(pid, j) for pid in self.order for j in self.pieces[pid][0].joints if (pid, j) not in used]

    def denominator(self):
        ds = []
        for pid in self.order:
            for j in self.pieces[pid][0].joints:
                p, _ = self.joint(pid, j)
                ds += p[0].denominators() + p[1].denominators()
        return reduce(lambda x, y: x * y // math.gcd(x, y), ds, 1)


GLOBAL_DENOMINATOR = 8


def catalog_denominator():
    """LCM of the denominators of every catalogue joint, turned to each of the N headings.

    A placed joint is the anchor plus a sum of such vectors, so this bounds every layout's denominator.
    """
    ds = [1]
    for t in CATALOG.values():
        for j in t.joints.values():
            for k in range(N):
                p = rot(k, j[0])
                ds += p[0].denominators() + p[1].denominators()
    return reduce(lambda x, y: x * y // math.gcd(x, y), ds, 1)


def default_layout():
    """The new default: Gleisplan.jpg's topology on the exact system, built counter-clockwise.

    Rows from top (inside the loops) to bottom: a (2D), b (D), c (0, inner loop), d (-D, outer
    loop), e (-2D). x = 0 is where both loops' west half circles meet the rows; x = 2000 the east.
    The loops are joined by a 60° crossover in each end, Fleischmann's way: a curved switch at the
    end of row c on the inner loop, whose C meets the B of its mirror image 60° up the outer loop.
    The east end is the west end mirrored about x = 1000, so each end uses one BW30L and one BW30R.
    """
    L = Layout("default")
    # Row c, west to east. The anchor: the inner loop's west curved switch, root at the origin.
    L.anchor("BW30R", (0, 0), HALF_TURN, "cs-west-inner")    # root east; B and C curve away west
    L.attach("W15L", to=("cs-west-inner", "A"), pid="sw-c-west")    # root to root; C → row b
    L.chain(*["G250"] * 6)
    L.attach("DW15", joint="B", pid="three-way")      # root east; C → row d slip, D → row b
    L.attach("BW30L", to=("three-way", "A"), pid="cs-east-inner")   # root to root, as in the west
    L.chain(*["R1-30"] * 5)                            # east end, inner, to the top
    L.chain(*["G250"] * 8)                             # top row, inner, westwards
    L.chain(*["R1-30"] * 5)                            # west end, inner, down to the switch's B
    L.connect((L.last, "B"), ("cs-west-inner", "B"))  # inner loop closes

    # West crossover: the outer switch's B meets the inner switch's C; its root points up the loop.
    L.attach("BW30L", joint="B", to=("cs-west-inner", "C"), pid="cs-west-outer")
    L.attach("R2-30", to=("cs-west-outer", "C"))      # the outer loop leaves through C, to row d
    L.attach("W15R", pid="sw-d-west")                 # row d; C → row e
    L.chain(*["G250"] * 5)
    L.attach("DKW15", pid="slip")
    L.attach("G250", to=("slip", "B"))
    # East end, the west one mirrored: R2-30 up from row d, the outer switch entered at C.
    L.attach("R2-30")
    L.attach("BW30R", joint="C", pid="cs-east-outer")
    L.attach("R1-30", to=("cs-east-outer", "A"))      # 60° → 90° on R1, about a moved centre
    L.chain(*["R2-30"] * 3)                            # back on the concentric R2, to the top
    L.chain(*["G250"] * 8)                             # top row, outer
    L.chain(*["R2-30"] * 3)                            # down the west end to the 90° point
    L.attach("R1-30", pid="r1-west-outer")            # 90° → 60° on R1, to the switch's root
    L.connect((L.last, "B"), ("cs-west-outer", "A"))  # outer loop closes
    L.connect(("cs-east-outer", "B"), ("cs-east-inner", "C"))   # east crossover meets
    L.connect(("slip", "D"), ("three-way", "C"))      # row c's three-way into row d's slip

    # Row b: from sw-c-west's branch, a counter curve back to parallel, then a switch to row a.
    L.attach("GK15L", joint="B", to=("sw-c-west", "C"))
    L.attach("W15L", to=(L.last, "A"), pid="sw-b")
    L.chain(*["G250"] * 3)
    L.attach("GK15R", pid="b-last")
    L.connect(("b-last", "B"), ("three-way", "D"))

    # Row a: a siding from row b's switch, ending in a counter curve and a buffer stop.
    L.attach("GK15L", joint="B", to=("sw-b", "C"))
    L.attach("G250", to=(L.last, "A"))
    L.chain("G250")
    L.attach("GK15L")
    L.attach("P")

    # Row e: a siding from row d's switch; its switch branches into the slip.
    L.attach("GK15R", joint="B", to=("sw-d-west", "C"))
    L.attach("G250", to=(L.last, "A"))
    L.chain("G250", "G250")
    L.attach("W15L", pid="sw-e")
    L.connect(("sw-e", "C"), ("slip", "C"))
    L.chain("G250", "G250")
    L.attach("P")
    return L


def on_circle_check(L, centre, radius, pids):
    """Exact: every joint of these pieces lies on the circle (|P - O|² = r²)."""
    r2 = radius * radius
    for pid in pids:
        for j in L.pieces[pid][0].joints:
            p, _ = L.joint(pid, j)
            dx, dy = p[0] - centre[0], p[1] - centre[1]
            if not (dx * dx + dy * dy == r2):
                return False, (pid, j)
    return True, None


# ---------------------------------------------------------------------------------------------
# Clearance at joints. Real pieces have bodies (a ballast bed BODY wide, ending square to the
# track), so the pieces attached to two neighbouring joints of one piece must not overlap. Model
# each neighbour as a rectangle BODY wide and BODY long, starting at its joint, and check every
# pair of joints of every piece type. The bound this enforces: a joint h to the side of another,
# turned by θ, clears it when h ≥ (BODY/2)(1 + cos θ).

def neighbour_box(p, h):
    a = math.radians(STEP * h)
    t, n = (math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))
    x, y = fpt(p)
    w = BODY / 2
    return [(x + u * t[0] + v * n[0], y + u * t[1] + v * n[1]) for u, v in ((0, -w), (BODY, -w), (BODY, w), (0, w))]


def overlap_depth(P, R):
    """How far two convex polygons overlap (separating axis theorem); <= 0 means they don't."""
    depth = math.inf
    for poly in (P, R):
        for i in range(len(poly)):
            (x0, y0), (x1, y1) = poly[i], poly[(i + 1) % len(poly)]
            ax = (y0 - y1, x1 - x0)
            n = math.hypot(*ax)
            ax = (ax[0] / n, ax[1] / n)
            pp = [q[0] * ax[0] + q[1] * ax[1] for q in P]
            rr = [q[0] * ax[0] + q[1] * ax[1] for q in R]
            depth = min(depth, min(max(pp), max(rr)) - max(min(pp), min(rr)))
    return depth


def clearance_check():
    """(ok, [(type id, joint, joint, overlap mm)]) over every pair of joints of every piece type."""
    bad = []
    for t in CATALOG.values():
        js = list(t.joints.items())
        for i in range(len(js)):
            for j in range(i + 1, len(js)):
                (n1, (p1, h1)), (n2, (p2, h2)) = js[i], js[j]
                d = overlap_depth(neighbour_box(p1, h1), neighbour_box(p2, h2))
                if d > 1e-9:
                    bad.append((t.id, n1, n2, d))
    return not bad, bad


# End faces. A piece's body ends square at each joint. That end face must be clear of the bodies of
# the piece's other routes, so the pieces attached there fit against a clean end. The one exception
# is declared per piece type (PieceType.trims): the body of that route is trimmed by the strip
# ahead of the joint, BODY wide and TRIM_LEN long, where the neighbour at the joint goes.

TRIM_LEN = 80.0


def face_segment(p, h):
    a = math.radians(STEP * h)
    n = (-math.sin(a), math.cos(a))
    w = float(BODY) / 2
    return (p[0] - w * n[0], p[1] - w * n[1]), (p[0] + w * n[0], p[1] + w * n[1])


def strip_polygon(p, h, length=TRIM_LEN):
    """The strip ahead of a joint (p, heading h out of the piece): BODY wide, `length` long."""
    a = math.radians(STEP * h)
    t, n = (math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))
    w = float(BODY) / 2
    return [(p[0] + u * t[0] + v * n[0], p[1] + u * t[1] + v * n[1])
            for u, v in ((0, -w), (length, -w), (length, w), (0, w))]


def in_convex(poly, q):
    sgn = 0
    for i in range(len(poly)):
        (x0, y0), (x1, y1) = poly[i], poly[(i + 1) % len(poly)]
        c = (x1 - x0) * (q[1] - y0) - (y1 - y0) * (q[0] - x0)
        if c != 0:
            if sgn and (c > 0) != (sgn > 0):
                return False
            sgn = c
    return True


def end_face_check():
    """(ok, rows): for each piece type, joint and route not ending there, the clearance between the
    joint's end face and that route's body (negative = the body crosses the face), and whether it
    is a declared trim. ok when every crossing is a declared trim."""
    rows, ok = [], True
    w = float(BODY) / 2
    for t in CATALOG.values():
        for j, (p, h) in t.joints.items():
            f0, f1 = face_segment(fpt(p), h)
            for key, (segs, _) in t.paths.items():
                if j in key:
                    continue
                c = min(_seg_dist((x, y), f0, f1) for s in segs for x, y, _, _ in sample(s, 0.2)) - w
                trimmed = t.trims.get(j) == key
                if c <= 0 and not trimmed:
                    ok = False
                if trimmed and c > 0:
                    ok = False          # a declared trim that isn't needed
                rows.append((t.id, j, key, c, trimmed))
    return ok, rows


def trim_extent(t, j):
    """How deep the trimmed route's body reaches into the strip ahead of j, and how far along."""
    key = t.trims[j]
    p, h = t.joints[j]
    P = fpt(p)
    a = math.radians(STEP * h)
    td, n = (math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))
    w = float(BODY) / 2
    depth, reach = 0.0, 0.0
    for s in t.paths[key][0]:
        for x, y, tx, ty in sample(s, 0.25):
            for i in range(-66, 67):
                o = w * i / 66
                qx, qy = x - o * ty, y + o * tx
                al = (qx - P[0]) * td[0] + (qy - P[1]) * td[1]
                la = (qx - P[0]) * n[0] + (qy - P[1]) * n[1]
                if 0 <= al <= TRIM_LEN and abs(la) < w:
                    depth, reach = max(depth, w - abs(la)), max(reach, al)
    return depth, reach


def trim_neighbours(L):
    """In a layout, for every trimmed joint: how far the attached piece's body strays out of the
    strip on the trimmed route's side, within the strip's length (must be 0)."""
    attached = {a: b[0] for a, b, _ in L.connections}
    attached.update({b: a[0] for a, b, _ in L.connections})
    out = []
    w = float(BODY) / 2
    for pid in L.order:
        t = L.pieces[pid][0]
        for j, key in t.trims.items():
            if (pid, j) not in attached:
                continue
            p, h = L.joint(pid, j)
            P = fpt(p)
            a = math.radians(STEP * h)
            td, n = (math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))
            # The side of the strip the trimmed route lies on.
            route = [q for s in path_segments(L, pid, {key})[0] for q in sample(s, 2)]
            side = 1 if sum((x - P[0]) * n[0] + (y - P[1]) * n[1] for x, y, _, _ in route) > 0 else -1
            worst = -math.inf
            for s in piece_world_segments(L, attached[(pid, j)]):
                for x, y, tx, ty in sample(s, 0.5):
                    for o in (-w, w):
                        qx, qy = x - o * ty, y + o * tx
                        al = (qx - P[0]) * td[0] + (qy - P[1]) * td[1]
                        if 0 <= al <= TRIM_LEN:
                            la = side * ((qx - P[0]) * n[0] + (qy - P[1]) * n[1])
                            worst = max(worst, la - w)
            out.append((pid, j, attached[(pid, j)], worst))
    return out


def piece_trim_strips(L, pid):
    """World strip polygons of a placed piece's trims."""
    t = L.pieces[pid][0]
    out = []
    for j in t.trims:
        p, h = L.joint(pid, j)
        out.append(strip_polygon(fpt(p), h))
    return out


def band_quads(segs, near=None, reach=150.0, step=3.0):
    """A body BODY wide along the segments, as small convex quads; only within `reach` of `near`."""
    quads = []
    for s in segs:
        pts = sample(s, step)
        for (x0, y0, tx0, ty0), (x1, y1, tx1, ty1) in zip(pts, pts[1:]):
            if near and min(math.dist((x0, y0), near), math.dist((x1, y1), near)) > reach:
                continue
            w = BODY / 2
            quads.append([(x0 - w * ty0, y0 + w * tx0), (x1 - w * ty1, y1 + w * tx1),
                          (x1 + w * ty1, y1 - w * tx1), (x0 + w * ty0, y0 - w * tx0)])
    return quads


def _seg_dist(p, a, b):
    ax, ay = b[0] - a[0], b[1] - a[1]
    L2 = ax * ax + ay * ay
    t = 0 if L2 == 0 else max(0.0, min(1.0, ((p[0] - a[0]) * ax + (p[1] - a[1]) * ay) / L2))
    return math.dist(p, (a[0] + t * ax, a[1] + t * ay))


def quad_gap(P, R):
    """Distance between two convex quads; negative (the overlap depth) if they overlap."""
    d = overlap_depth(P, R)
    if d > 1e-9:
        return -d
    best = math.inf
    for A, B in ((P, R), (R, P)):
        for p in A:
            for i in range(4):
                best = min(best, _seg_dist(p, B[i], B[(i + 1) % 4]))
    return best


def neighbour_gaps(L):
    """In a layout: for every piece and every pair of its joints, the gap between the bodies of the
    two pieces attached there (their whole paths, within 150 mm of the joint). Square ends."""
    attached = {}
    for a, b, _ in L.connections:
        attached[a] = b[0]
        attached[b] = a[0]
    out = []
    for pid in L.order:
        t = L.pieces[pid][0]
        js = [j for j in t.joints if (pid, j) in attached]
        for i in range(len(js)):
            for k in range(i + 1, len(js)):
                n1, n2 = attached[(pid, js[i])], attached[(pid, js[k])]
                if n1 == n2:
                    continue
                q1 = band_quads(piece_world_segments(L, n1), fpt(L.joint(pid, js[i])[0]))
                q2 = band_quads(piece_world_segments(L, n2), fpt(L.joint(pid, js[k])[0]))
                box = lambda q: (min(x for x, _ in q), min(y for _, y in q), max(x for x, _ in q), max(y for _, y in q))
                g = math.inf
                for a in q1:
                    ba = box(a)
                    for b in q2:
                        bb = box(b)
                        if bb[0] - ba[2] > g or ba[0] - bb[2] > g or bb[1] - ba[3] > g or ba[1] - bb[3] > g:
                            continue
                        g = min(g, quad_gap(a, b))
                out.append((g, pid, js[i], n1, js[k], n2))
    return sorted(out)


def outer_loop_spacing(L, centre, pids):
    """Smallest distance from the inner loop's R1 circle to these pieces' paths, minus nothing."""
    best = (math.inf, None)
    for pid in pids:
        for s in piece_world_segments(L, pid):
            for x, y, _, _ in sample(s, 1.0):
                d = math.dist((x, y), centre) - float(R1)
                best = min(best, (d, (x, y)))
    return best


# ---------------------------------------------------------------------------------------------
# Rendering.

BALLAST, RAIL, SLEEPER = "#cfc8bb", "#3b3b3b", "#7a5c3e"
GAUGE = 16.5


def piece_world_segments(L, pid):
    t, pos, k = L.pieces[pid]
    out = []
    for segs, _ in t.paths.values():
        for s in segs:
            out.append(transform_seg(s, fpt(pos), k))
    return out


def transform_seg(s, pos, k):
    a = math.radians(STEP * k)
    ca, sa = math.cos(a), math.sin(a)

    def tp(p):
        return (pos[0] + ca * p[0] - sa * p[1], pos[1] + sa * p[0] + ca * p[1])

    if s[0] == "L":
        return ("L", tp(s[1]), tp(s[2]))
    _, c, r, a0, sw = s
    return ("A", tp(c), r, a0 + a, sw)


def stub_segment(L, pid):
    t, pos, k = L.pieces[pid]
    (p, h) = t.joints["A"]
    wp = fpt(pos)
    a = math.radians(STEP * (k + HALF_TURN))
    return ("L", wp, (wp[0] + t.stub * math.cos(a), wp[1] + t.stub * math.sin(a)))


class Svg:
    def __init__(self, minx, miny, maxx, maxy, margin=60):
        self.minx, self.maxy, self.m = minx, maxy, margin
        self.w, self.h = maxx - minx + 2 * margin, maxy - miny + 2 * margin
        self.body = []

    def P(self, p):
        return (p[0] - self.minx + self.m, self.maxy - p[1] + self.m)

    def poly(self, pts, stroke, width, extra=""):
        d = " ".join(f"{x:.2f},{y:.2f}" for x, y in (self.P(p) for p in pts))
        self.body.append(f'<polyline points="{d}" fill="none" stroke="{stroke}" '
                         f'stroke-width="{width}" {extra}/>')

    def line(self, a, b, stroke, width, extra=""):
        (x1, y1), (x2, y2) = self.P(a), self.P(b)
        self.body.append(f'<line x1="{x1:.2f}" y1="{y1:.2f}" x2="{x2:.2f}" y2="{y2:.2f}" '
                         f'stroke="{stroke}" stroke-width="{width}" {extra}/>')

    def circle(self, c, r, fill, extra=""):
        x, y = self.P(c)
        self.body.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="{r}" fill="{fill}" {extra}/>')

    def text(self, p, s, size=12, fill="#222", anchor="start", extra=""):
        x, y = self.P(p)
        s = s.replace("&", "&amp;").replace("<", "&lt;")
        self.body.append(f'<text x="{x:.2f}" y="{y:.2f}" font-family="Helvetica, Arial, sans-serif" '
                         f'font-size="{size}" fill="{fill}" text-anchor="{anchor}" {extra}>{s}</text>')

    def raw(self, s):
        self.body.append(s)

    def clip_out(self, polys):
        """A clip path that hides the given polygons (world coordinates); returns its id."""
        Svg._clips = getattr(Svg, "_clips", 0) + 1
        cid = f"trim{Svg._clips}"
        d = f"M-100000,-100000 H100000 V100000 H-100000 Z "
        for poly in polys:
            d += "M" + " L".join(f"{x:.2f},{y:.2f}" for x, y in (self.P(q) for q in poly)) + " Z "
        self.body.append(f'<clipPath id="{cid}"><path d="{d}" clip-rule="evenodd"/></clipPath>')
        return cid

    def save(self, path):
        with open(path, "w") as f:
            f.write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{self.w:.0f}" height="{self.h:.0f}" '
                    f'viewBox="0 0 {self.w:.2f} {self.h:.2f}">\n'
                    f'<rect width="100%" height="100%" fill="#f4f1ea"/>\n')
            f.write("\n".join(self.body))
            f.write("\n</svg>\n")


LAYERS = ("ballast", "sleepers", "rails")


def draw_track(canvas, segs, sleepers=True, scale=1.0, layers=LAYERS):
    """Ballast, sleepers and rails along each segment. Segments drawn at a scale other than 1:1
    pass it, so the widths scale with them. A layout draws one layer of every piece at a time, so
    no piece's ballast covers another's rails."""
    pts_all = [sample(s) for s in segs]
    if "ballast" in layers:
        for pts in pts_all:
            canvas.poly([(x, y) for x, y, _, _ in pts], BALLAST, BODY * scale, 'stroke-linecap="butt"')
    if sleepers and "sleepers" in layers:
        for s in segs:
            L = seg_length(s)
            for x, y, tx, ty in sample(s, step=L / max(1, round(L / (15 * scale)))):
                nx, ny = -ty * 13 * scale, tx * 13 * scale
                canvas.line((x - nx, y - ny), (x + nx, y + ny), SLEEPER, 3 * scale)
    for pts in pts_all if "rails" in layers else []:
        for side in (-1, 1):
            g = side * GAUGE / 2 * scale
            canvas.poly([(x - g * ty, y + g * tx) for x, y, tx, ty in pts], RAIL, 1.6 * scale)


def joint_marker(canvas, p, h, name, colour="#c0392b", label=True):
    a = math.radians(STEP * h)
    d = (math.cos(a), math.sin(a))
    n = (-d[1], d[0])
    canvas.line((p[0] - 18 * n[0], p[1] - 18 * n[1]), (p[0] + 18 * n[0], p[1] + 18 * n[1]), colour, 2.2)
    tip = (p[0] + 22 * d[0], p[1] + 22 * d[1])
    canvas.line(p, tip, colour, 1.6)
    l1 = (tip[0] - 7 * d[0] + 4 * n[0], tip[1] - 7 * d[1] + 4 * n[1])
    l2 = (tip[0] - 7 * d[0] - 4 * n[0], tip[1] - 7 * d[1] - 4 * n[1])
    canvas.line(tip, l1, colour, 1.6)
    canvas.line(tip, l2, colour, 1.6)
    if label:
        lp = (p[0] + 34 * d[0], p[1] + 34 * d[1] - 4)
        canvas.text(lp, name, 13, colour, "middle", 'font-weight="bold"')


def bounds(points, pad=0):
    xs = [p[0] for p in points]
    ys = [p[1] for p in points]
    return min(xs) - pad, min(ys) - pad, max(xs) + pad, max(ys) + pad


def fmt_q(q):
    return f"{q!r}  (≈ {float(q):.3f})"


def render_pieces(path_svg, path_png):
    types = list(CATALOG.values())
    cols, cw, ch = 3, 760, 620
    rows = (len(types) + cols - 1) // cols
    sv = Svg(0, -rows * ch, cols * cw, 0, margin=20)
    png = Raster(cols * cw, rows * ch, 0.5, origin=(0, -rows * ch))
    for i, t in enumerate(types):
        ox, oy = (i % cols) * cw, -(i // cols) * ch
        # Frame and caption.
        sv.raw(f'<rect x="{ox + 20 + 6}" y="{-oy + 20 + 6}" width="{cw - 12}" height="{ch - 12}" '
               f'fill="#fbfaf6" stroke="#bbb" rx="8"/>')
        sv.text((ox + 24, oy - 34), t.id, 22, "#111", "start", 'font-weight="bold"')
        sv.text((ox + 24, oy - 56), t.desc, 12.5, "#333")
        # Piece origin placed so the drawing sits in the upper part of the panel.
        segs = [s for segs, _ in t.paths.values() for s in segs]
        pts = [(0.0, 0.0)] + [fpt(p) for p, _ in t.joints.values()]
        for s in segs:
            pts += [(x, y) for x, y, _, _ in sample(s, 10)]
        bx0, by0, bx1, by1 = bounds(pts)
        scale_box = (cw - 160, 260)
        sc = min(2.0, scale_box[0] / max(1, bx1 - bx0), scale_box[1] / max(1, by1 - by0))
        cx = ox + 80 - bx0 * sc
        cy = oy - 110 - 260 / 2 - ((by0 + by1) / 2) * sc

        def P(p, _cx=cx, _cy=cy, _sc=sc):
            return (_cx + p[0] * _sc, _cy + p[1] * _sc)

        scaled = [scale_seg(s, cx, cy, sc) for s in segs]
        if t.stub:
            scaled.append(("L", P((0, 0)), P((-t.stub, 0))))
        strips = [[P(q) for q in strip_polygon(fpt(t.joints[j][0]), t.joints[j][1])] for j in t.trims]
        draw_piece(sv, png, scaled, strips, scale=sc)
        if t.stub:
            a, b = P((-t.stub + 4, -14)), P((-t.stub + 4, 14))
            sv.line(a, b, "#b03a2e", 6)
        for n, (p, h) in t.joints.items():
            joint_marker(sv, P(fpt(p)), h, n)
            png.dot(P(fpt(p)), 4, (192, 57, 43))
        # Joint table.
        ty = oy - 400
        sv.text((ox + 24, ty), "Joint   x   ;   y   ;   heading out", 12, "#555", "start", 'font-weight="bold"')
        for n, (p, h) in t.joints.items():
            ty -= 18
            sv.text((ox + 24, ty), f"{n}:  x = {fmt_q(p[0])}", 11.5, "#222")
            ty -= 15
            sv.text((ox + 44, ty), f"y = {fmt_q(p[1])} ;  heading {STEP * h:g}°", 11.5, "#222")
        radii = [r for _, r in t.paths.values() if r != math.inf]
        if radii:
            ty -= 20
            sv.text((ox + 24, ty), f"tightest path radius ≈ {min(radii):.0f} mm"
                    + (f"   (drawing scale {sc:.2f})" if sc < 1 else ""), 11.5, "#555")
    sv.save(path_svg)
    png.save(path_png)


def scale_seg(s, cx, cy, sc):
    if s[0] == "L":
        return ("L", (cx + s[1][0] * sc, cy + s[1][1] * sc), (cx + s[2][0] * sc, cy + s[2][1] * sc))
    _, c, r, a0, sw = s
    return ("A", (cx + c[0] * sc, cy + c[1] * sc), r * sc, a0, sw)


def draw_piece(sv, png, segs, strips, scale=1.0, layers=LAYERS):
    """Draw one piece's track; a trimmed piece is clipped by the strips ahead of its trimmed joints."""
    if strips:
        sv.raw(f'<g clip-path="url(#{sv.clip_out(strips)})">')
    draw_track(sv, segs, scale=scale, layers=layers)
    if strips:
        sv.raw("</g>")
    if png is not None:
        mask = (lambda q: any(in_convex(s, q) for s in strips)) if strips else None
        for s in segs:
            png.track(s, scale=scale, mask=mask, layers=layers)


def draw_layout_track(sv, png, L, segs_by_piece=None):
    """Every piece of a layout, one layer at a time."""
    for layer in LAYERS:
        for pid in L.order:
            segs = segs_by_piece[pid] if segs_by_piece else piece_world_segments(L, pid)
            draw_piece(sv, png, segs, piece_trim_strips(L, pid), layers=(layer,))


def render_layout(L, path_svg, path_png, title, labels=True, extra=None):
    segs_by_piece = {}
    pts = []
    for pid in L.order:
        t = L.pieces[pid][0]
        segs = piece_world_segments(L, pid)
        if t.stub:
            segs.append(stub_segment(L, pid))
        segs_by_piece[pid] = segs
        for s in segs:
            pts += [(x, y) for x, y, _, _ in sample(s, 20)]
    bx0, by0, bx1, by1 = bounds(pts, 40)
    sv = Svg(bx0, by0 - 160, bx1, by1 + 60)
    png = Raster(bx1 - bx0, by1 - by0, 0.4, origin=(bx0, by0))
    sv.text((bx0, by1 + 30), title, 26, "#111", "start", 'font-weight="bold"')
    draw_layout_track(sv, png, L, segs_by_piece)
    # Piece boundaries (tick across every joint) and type labels.
    for pid in L.order:
        t, pos, k = L.pieces[pid]
        for j in t.joints:
            p, h = L.joint(pid, j)
            fp = fpt(p)
            a = math.radians(STEP * h)
            n = (-math.sin(a), math.cos(a))
            sv.line((fp[0] - 17 * n[0], fp[1] - 17 * n[1]), (fp[0] + 17 * n[0], fp[1] + 17 * n[1]), "#fff", 2.2)
        if t.stub:
            seg = stub_segment(L, pid)
            e = seg[2]
            a = math.radians(STEP * (k + HALF_TURN))
            n = (-math.sin(a), math.cos(a))
            sv.line((e[0] - 15 * n[0], e[1] - 15 * n[1]), (e[0] + 15 * n[0], e[1] + 15 * n[1]), "#b03a2e", 6)
        if labels:
            # Label at the middle of the piece's first path (or its joint).
            segs = segs_by_piece[pid]
            ss = sample(segs[0], 2)
            x, y, tx, ty = ss[len(ss) // 2]
            ang = -math.degrees(math.atan2(ty, tx))
            if ang > 90:
                ang -= 180
            if ang < -90:
                ang += 180
            X, Y = sv.P((x, y))
            sv.raw(f'<text x="{X:.1f}" y="{Y:.1f}" transform="rotate({ang:.1f} {X:.1f} {Y:.1f})" '
                   f'font-family="Helvetica, Arial, sans-serif" font-size="10" fill="#fff" '
                   f'text-anchor="middle" dominant-baseline="central" '
                   f'style="paint-order:stroke" stroke="#222" stroke-width="2.4">{t.id}</text>')
    ok, report = L.check()
    for a, b, exact, gap, p in report:
        fp = fpt(p)
        colour = "#1e8449" if exact else "#c0392b"
        sv.circle(fp, 9, "none", f'stroke="{colour}" stroke-width="3"')
        png.ring(fp, 10, (30, 132, 73) if exact else (192, 57, 43))
    if extra:
        extra(sv, png)
    y = by0 - 40
    sv.text((bx0, y), "Green rings: connections declared in the map (loop closures, crossovers, "
            "slip/three-way links), each checked by exact equality.", 14, "#1e8449")
    y -= 22
    sv.text((bx0, y), f"All {len([r for r in report])} exact: {ok}.  Every other joint is placed by "
            "attaching it to an already placed joint, from one anchor piece.", 14, "#333")
    y -= 22
    sv.text((bx0, y), f"Track spacing D = {D!r} ≈ {float(D):.3f} mm;  R1 = {float(R1)} mm;  "
            f"R2 = R1 + D = {R2!r} ≈ {float(R2):.3f} mm", 14, "#333")
    sv.save(path_svg)
    png.save(path_png)
    return ok, report


def band_outline(seg_list):
    """Closed outlines of a body BODY wide along each path (square ends), one per path."""
    out = []
    for segs in seg_list:
        pts = [p for s in segs for p in sample(s, 1.0)]
        w = BODY / 2
        left = [(x - w * ty, y + w * tx) for x, y, tx, ty in pts]
        right = [(x + w * ty, y - w * tx) for x, y, tx, ty in pts]
        out.append(left + right[::-1] + left[:1])
    return out


def closest_points(A, B):
    """The closest pair of points between two sets of outline polylines (dense samples)."""
    def dense(polys):
        res = []
        for poly in polys:
            for p, q in zip(poly, poly[1:]):
                n = max(1, int(math.dist(p, q) / 0.25))
                res += [(p[0] + (q[0] - p[0]) * i / n, p[1] + (q[1] - p[1]) * i / n) for i in range(n)]
        return res
    a, b = dense(A), dense(B)
    best = (math.inf, None, None)
    for p in a:
        for q in b:
            d = (p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2
            if d < best[0]:
                best = (d, p, q)
    return math.sqrt(best[0]), best[1], best[2]


def path_segments(L, pid, keys=None):
    t, pos, k = L.pieces[pid]
    return [[transform_seg(s, fpt(pos), k) for s in segs]
            for key, (segs, _) in t.paths.items() if keys is None or key in keys]


def trim_inset(L, switch, region, target, scale):
    """Draw a magnified detail of `switch`'s B end into the layout drawing: the strip ahead of B
    (dashed), where the switch's C route body is trimmed so the piece attached at B fits."""
    t = L.pieces[switch][0]
    (x0, y0), (x1, y1) = region
    depth, reach = trim_extent(t, "B")

    def draw(sv, png):
        sub = Svg(sv.minx, sv.maxy - (sv.h - 2 * sv.m), sv.minx + sv.w - 2 * sv.m, sv.maxy, sv.m)
        draw_layout_track(sub, None, L)
        p, h = L.joint(switch, "B")
        strip = strip_polygon(fpt(p), h)
        sub.poly(strip + strip[:1], "#c0392b", 0.8, 'stroke-dasharray="3 2"')
        for j in ("B", "C"):
            p, h = L.joint(switch, j)
            f0, f1 = face_segment(fpt(p), h)
            sub.line(f0, f1, "#fff", 1.4)
        sx, sy = sv.P((x0, y1))
        tx, ty = sv.P(target)
        ex, ey = sv.P((x1, y0))
        w, hh = (ex - sx) * scale, (ey - sy) * scale
        sv.raw(f'<clipPath id="inset"><rect x="{tx:.1f}" y="{ty:.1f}" width="{w:.1f}" height="{hh:.1f}"/></clipPath>')
        sv.raw(f'<g clip-path="url(#inset)"><rect x="{tx:.1f}" y="{ty:.1f}" width="{w:.1f}" height="{hh:.1f}" fill="#f4f1ea"/>'
               f'<g transform="translate({tx - scale * sx:.2f},{ty - scale * sy:.2f}) scale({scale})">'
               + "\n".join(sub.body) + "</g></g>")
        sv.raw(f'<rect x="{tx:.1f}" y="{ty:.1f}" width="{w:.1f}" height="{hh:.1f}" fill="none" stroke="#555" stroke-width="1.5"/>')
        sv.poly([(x0, y0), (x1, y0), (x1, y1), (x0, y1), (x0, y0)], "#555", 1.5, 'stroke-dasharray="6 4"')
        lx, ly = sv.P((x1, y1))
        sv.raw(f'<line x1="{lx:.1f}" y1="{ly:.1f}" x2="{tx:.1f}" y2="{ty + hh:.1f}" stroke="#555" stroke-width="1" stroke-dasharray="3 3"/>')
        notes = [f"Detail ×{scale:g} of the west inner curved switch ({t.id}) at its B end. Its two routes are the same R1 circle moved D, "
                 "so their bodies only part about 34° round.",
                 f"So the C route's body is trimmed where it enters the strip ahead of B (red, dashed; {float(BODY):g} mm wide): "
                 f"at most {depth:.1f} mm deep, and gone {reach:.0f} mm past B.",
                 "Any plain piece attached at B, a straight or a curve bending away from C, fits in that strip. "
                 "Every other end of every piece is clear without a trim."]
        for i, s in enumerate(notes):
            sv.raw(f'<text x="{tx:.1f}" y="{ty - 54 + 17 * i:.1f}" font-family="Helvetica, Arial, sans-serif" font-size="13" fill="#222">{s}</text>')
    return draw


# A tiny raster preview writer (no text), so the drawings can be checked without an SVG renderer.

class Raster:
    def __init__(self, w_mm, h_mm, px_per_mm, origin=(0, 0)):
        self.s = px_per_mm
        self.ox, self.oy = origin
        self.W, self.H = int(w_mm * px_per_mm) + 2, int(h_mm * px_per_mm) + 2
        self.buf = bytearray(b"\xf4\xf1\xea" * (self.W * self.H))
        self.h_mm = h_mm

    def px(self, p):
        return ((p[0] - self.ox) * self.s, (self.h_mm - (p[1] - self.oy)) * self.s)

    def disk(self, cx, cy, r, col, mask=None):
        for y in range(int(cy - r), int(cy + r) + 1):
            for x in range(int(cx - r), int(cx + r) + 1):
                if 0 <= x < self.W and 0 <= y < self.H and (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                    if mask and mask((x / self.s + self.ox, self.h_mm - y / self.s + self.oy)):
                        continue
                    i = 3 * (y * self.W + x)
                    self.buf[i:i + 3] = bytes(col)

    def track(self, seg, scale=1.0, mask=None, layers=LAYERS):
        pts = sample(seg, 1.5 / self.s)
        for x, y, _, _ in pts if "ballast" in layers else []:
            X, Y = self.px((x, y))
            self.disk(X, Y, float(BODY) / 2 * scale * self.s, (207, 200, 187), mask)
        for x, y, tx, ty in pts if "rails" in layers else []:
            for side in (-1, 1):
                g = side * GAUGE / 2 * scale
                X, Y = self.px((x - g * ty, y + g * tx))
                self.disk(X, Y, max(0.6, 0.9 * self.s), (59, 59, 59))

    def dot(self, p, r, col):
        X, Y = self.px(p)
        self.disk(X, Y, r, col)

    def ring(self, p, r_mm, col):
        X, Y = self.px(p)
        R = r_mm * self.s + 3
        for i in range(90):
            a = 2 * math.pi * i / 90
            self.disk(X + R * math.cos(a), Y + R * math.sin(a), 1.5, col)

    def save(self, path):
        raw = b"".join(b"\x00" + bytes(self.buf[3 * self.W * y:3 * self.W * (y + 1)]) for y in range(self.H))
        def chunk(tag, data):
            return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))
        with open(path, "wb") as f:
            f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", self.W, self.H, 8, 2, 0, 0, 0))
                    + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


# ---------------------------------------------------------------------------------------------

def main():
    os.makedirs(OUT, exist_ok=True)
    print(f"D (track spacing) = {D!r} ≈ {float(D):.4f}")
    print(f"R2 = {R2!r} ≈ {float(R2):.4f}")
    print("\nPiece types (tightest fitted radius per path):")
    for t in CATALOG.values():
        rs = ", ".join(f"{a}→{b}: {'straight' if r == math.inf else f'{r:.1f}'}"
                       for (a, b), (_, r) in t.paths.items())
        print(f"  {t.id:6} {rs}")

    ok, bad = clearance_check()
    print(f"\nBody width {float(BODY):g} mm. Neighbours at two joints of one piece (body-long boxes): "
          f"{'all clear' if ok else 'OVERLAPS'}")
    for tid, a, b, d in bad:
        print(f"  {tid}: neighbours at {a} and {b} overlap by {d:.2f} mm")
    good, rows = end_face_check()
    ok &= good
    print(f"End faces clear of the piece's other routes' bodies: {'yes' if good else 'NO'}; "
          "tightest per piece type:")
    seen = {}
    for tid, j, key, c, trimmed in rows:
        if trimmed:
            continue
        if tid not in seen or c < seen[tid][2]:
            seen[tid] = (j, key, c)
    for tid, (j, key, c) in seen.items():
        print(f"  {tid:6} end {j} vs route {key[0]}→{key[1]}: {c:+.2f} mm")
    for tid, j, key, c, trimmed in rows:
        if trimmed:
            depth, reach = trim_extent(CATALOG[tid], j)
            print(f"  {tid:6} end {j} vs route {key[0]}→{key[1]}: {c:+.2f} mm, trimmed: the route's body "
                  f"enters the strip ahead of {j} by up to {depth:.2f} mm, until {reach:.1f} mm past {j}")
    L = default_layout()
    good, report = L.check()
    ok &= good
    print(f"\nDefault layout: {len(L.order)} pieces, {len(L.connections)} connections, all exact: {good}")
    for a, b, exact, gap, p in report:
        print(f"  {a[0]}.{a[1]} <-> {b[0]}.{b[1]}: exact={exact} gap={gap:.3g} mm at "
              f"({float(p[0]):.3f}, {float(p[1]):.3f})")
    print("  open joints:", L.open_joints())
    d = L.denominator()
    ok &= GLOBAL_DENOMINATOR % d == 0
    print(f"  global denominator of all joint coefficients: {d} (divides {GLOBAL_DENOMINATOR}: "
          f"{GLOBAL_DENOMINATOR % d == 0})")
    d = catalog_denominator()
    ok &= d == GLOBAL_DENOMINATOR
    print(f"  every catalogue joint at all {N} headings: denominator {d}, so any layout anchored on the "
          f"1/{GLOBAL_DENOMINATOR} mm grid stays on it: {d == GLOBAL_DENOMINATOR}")

    render_pieces(os.path.join(OUT, "pieces.svg"), os.path.join(OUT, "pieces.png"))
    gaps = neighbour_gaps(L)
    print("\nBody gaps between the pieces attached at two joints of one piece, tightest per piece type:")
    seen = set()
    for g, pid, j1, n1, j2, n2 in gaps:
        tid = L.pieces[pid][0].id
        if tid not in seen:
            seen.add(tid)
            print(f"  {tid:6} {j1}/{j2}: {g:6.2f} mm  ({pid})")
    ok &= gaps[0][0] > 0
    tn = trim_neighbours(L)
    print("Pieces attached at trimmed joints stay inside the strip on the trimmed side: "
          + ", ".join(f"{pid}.{j} ({L.pieces[n][0].id}): {w:+.2f}" for pid, j, n, w in tn))
    ok &= all(w <= 1e-6 for *_, w in tn)
    # The outer loop leaves the concentric R2 circle between 30° and 90° in each end; it must stay
    # a body width clear of the inner loop. Its tightest point is the outer switch's root.
    d_min = math.inf
    for pid, keys in (("cs-west-outer", {("A", "C")}), ("r1-west-outer", None)):
        for segs in path_segments(L, pid, keys):
            for s in segs:
                for x, y, _, _ in sample(s, 1.0):
                    d_min = min(d_min, math.dist((x, y), (0.0, float(R1))) - float(R1))
    print(f"\nOuter loop's west end, 30°–90°: at least {d_min:.2f} mm outside R1, "
          f"where the concentric R2 is {float(D):.2f} (the east end is its mirror image)")
    ok &= d_min > BODY
    inset = trim_inset(L, "cs-west-inner", ((-300, -10), (-80, 130)), (180, 610), 3.2)
    render_layout(L, os.path.join(OUT, "layout.svg"), os.path.join(OUT, "layout.png"),
                  "Proposed default layout on the exact track system", extra=inset)

    print(f"\nWrote {OUT}/pieces.svg, layout.svg (+ .png previews)")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
