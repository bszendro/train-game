#!/usr/bin/env python3
"""Throwaway prototype for the exact track system (see spec.md beside this file).

Holds the proposed piece set in exact arithmetic (8 rational coefficients, headings in steps of
7.5°), builds the proposed default
layout from one anchor piece, checks every declared connection by exact equality, and renders:

  drawings/pieces.svg    one panel per piece type, joints labelled with their exact coordinates
  drawings/layout.svg    the new default layout
  drawings/limit.svg     why a curved switch's C can't land on the concentric R2 circle in < 90°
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
# Exact numbers. Q4: a + b√2 + c√3 + d√6 with rational a, b, c, d (the field Q(√2, √3)).
# Q: x + y·γ with x, y in Q4 and γ = 2·cos 7.5° = √(2 + 2·cos 15°), so γ² = 2 + (√6 + √2)/2 is
# in Q4. That is 8 rational coefficients: enough for cos and sin of every multiple of 7.5°.
# 1, √2, √3, √6, γ, √2γ, √3γ, √6γ are linearly independent over Q (the field has degree 8), so
# two numbers are equal exactly when their eight coefficients are.


class Q4:
    __slots__ = ("v",)

    def __init__(self, a=0, b=0, c=0, d=0):
        self.v = (F(a), F(b), F(c), F(d))

    @staticmethod
    def of(x) -> "Q4":
        return x if isinstance(x, Q4) else Q4(x)

    def __add__(self, o):
        o = Q4.of(o)
        return Q4(*(x + y for x, y in zip(self.v, o.v)))

    __radd__ = __add__

    def __neg__(self):
        return Q4(*(-x for x in self.v))

    def __sub__(self, o):
        return self + (-Q4.of(o))

    def __mul__(self, o):
        a1, b1, c1, d1 = self.v
        a2, b2, c2, d2 = Q4.of(o).v
        return Q4(
            a1 * a2 + 2 * b1 * b2 + 3 * c1 * c2 + 6 * d1 * d2,
            a1 * b2 + b1 * a2 + 3 * c1 * d2 + 3 * d1 * c2,
            a1 * c2 + c1 * a2 + 2 * b1 * d2 + 2 * d1 * b2,
            a1 * d2 + d1 * a2 + b1 * c2 + c1 * b2,
        )

    __rmul__ = __mul__

    def __eq__(self, o):
        return self.v == Q4.of(o).v

    def __hash__(self):
        return hash(self.v)

    def __float__(self):
        a, b, c, d = self.v
        return float(a) + float(b) * math.sqrt(2) + float(c) * math.sqrt(3) + float(d) * math.sqrt(6)

    def is_zero(self):
        return not any(self.v)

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
    return Q4(a, s2 * b, s3 * c, s2 * s3 * d)


def inv4(x: Q4) -> Q4:
    """1/x, exact: multiply by the three conjugates, which makes the denominator rational."""
    y = _conj(x, -1, 1) * _conj(x, 1, -1) * _conj(x, -1, -1)
    n = x * y
    assert n.v[1] == n.v[2] == n.v[3] == 0 and n.v[0] != 0
    return y * (1 / n.v[0])


GAMMA2 = Q4(2, F(1, 2), 0, F(1, 2))   # γ² = 2 + (√2 + √6)/2 = 2 + 2·cos 15°


class Q:
    __slots__ = ("x", "y")

    def __init__(self, a=0, b=0, c=0, d=0):
        self.x, self.y = Q4(a, b, c, d), Q4()

    @staticmethod
    def pair(x, y) -> "Q":
        q = Q.__new__(Q)
        q.x, q.y = Q4.of(x), Q4.of(y)
        return q

    @staticmethod
    def of(v) -> "Q":
        return v if isinstance(v, Q) else Q.pair(v, 0)

    def __add__(self, o):
        o = Q.of(o)
        return Q.pair(self.x + o.x, self.y + o.y)

    __radd__ = __add__

    def __neg__(self):
        return Q.pair(-self.x, -self.y)

    def __sub__(self, o):
        return self + (-Q.of(o))

    def __rsub__(self, o):
        return Q.of(o) - self

    def __mul__(self, o):
        o = Q.of(o)
        return Q.pair(self.x * o.x + self.y * o.y * GAMMA2, self.x * o.y + self.y * o.x)

    __rmul__ = __mul__

    def __eq__(self, o):
        o = Q.of(o)
        return self.x == o.x and self.y == o.y

    def __hash__(self):
        return hash((self.x, self.y))

    def __float__(self):
        return float(self.x) + float(self.y) * math.sqrt(float(GAMMA2))

    @property
    def v(self):
        return self.x.v + self.y.v

    def __repr__(self):
        if self.y.is_zero():
            return repr(self.x)
        ys = repr(self.y)
        ys = f"({ys})γ" if any(ch in ys for ch in "+- ") else f"{ys}γ"
        return ys if self.x.is_zero() else f"{self.x!r} + {ys}"

    def denominators(self):
        return [c.denominator for c in self.v]


def inv(q) -> Q:
    """1/q, exact: (x + yγ)⁻¹ = (x − yγ) / (x² − y²γ²)."""
    q = Q.of(q)
    n = q.x * q.x - q.y * q.y * GAMMA2
    ni = inv4(n)
    return Q.pair(q.x * ni, -(q.y * ni))


SQ3 = Q(0, 0, 1, 0)
N = 48            # headings and rotations count in steps of 7.5°; a half turn is 24 steps
HALF_TURN = N // 2

# cos and sin of k·7.5°, k = 0..47, built by repeated exact rotation from cos 7.5° and sin 7.5°.
C15 = Q(0, F(1, 4), 0, F(1, 4))   # (√6 + √2) / 4
S15 = Q(0, F(-1, 4), 0, F(1, 4))  # (√6 − √2) / 4
C75 = Q.pair(0, F(1, 2))                        # cos 7.5° = γ/2
S75 = Q.pair(0, S15.x * inv4(GAMMA2))           # sin 7.5° = sin 15° / γ = sin 15°·γ / γ²
COS, SIN = [Q(1)], [Q(0)]
for _ in range(N - 1):
    c, s = COS[-1], SIN[-1]
    COS.append(c * C75 - s * S75)
    SIN.append(s * C75 + c * S75)
assert COS[2] == C15 and SIN[2] == S15
assert COS[12] == 0 and SIN[12] == 1 and COS[24] == -1 and SIN[24] == 0
assert COS[4] == SQ3 * F(1, 2) and SIN[4] == F(1, 2)
assert C75 * C75 + S75 * S75 == 1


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
BODY = 33               # a piece's body (ballast bed) width: neighbours at a joint must not overlap
STUB = 50               # buffer stop drawn length

assert float(D) > 66.98 and float(D) < 66.99
# tan 15° = 2 − √3, so (125, HALF) points exactly along 15°: 125·sin 15° == HALF·cos 15°.
assert Q(SLIP // 2) * SIN[2] == HALF * COS[2]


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
    def __init__(self, id, desc, joints, paths=(), states=(), stub=0, explicit=None):
        self.id = id
        self.desc = desc
        # joints: name -> ((Q x, Q y), heading in 7.5° steps, pointing out of the piece)
        self.joints = {n: ((Q.of(p[0]), Q.of(p[1])), h % N) for n, (p, h) in joints.items()}
        self.paths = {}  # (from, to) -> (segments, tightest radius)
        for a, b in paths:
            (pa, ha), (pb, hb) = self.joints[a], self.joints[b]
            # Travel enters at a against its outward heading, leaves at b along b's heading.
            self.paths[(a, b)] = fit(fpt(pa), math.radians(7.5 * ha + 180), fpt(pb), math.radians(7.5 * hb))
        for key, segs in (explicit or {}).items():
            radii = [g[2] for g in segs if g[0] == "A"]
            self.paths[key] = (segs, min(radii) if radii else math.inf)
        self.states = list(states)
        self.stub = stub


def straight(id, L):
    return PieceType(id, f"Straight, {L} mm", {"A": ((0, 0), 24), "B": ((L, 0), 0)}, [("A", "B")])


def curve(id, r, k, rname):
    """A plain curve of radius r through k·7.5°."""
    return PieceType(
        id, f"Curve, {rname} ≈ {float(r):.2f} mm, {7.5 * k:g}°",
        {"A": ((0, 0), 24), "B": ((r * SIN[k], r - r * COS[k]), k)}, [("A", "B")])


def counter(id, side):
    return PieceType(
        id, f"Counter curve {'left' if side > 0 else 'right'}, {SWITCH} mm along, 15°: "
        "brings a switch branch back parallel at the track spacing",
        {"A": ((0, 0), 24), "B": ((SWITCH, side * HALF), 2 * side)}, [("A", "B")])


def std_switch(id, side):
    return PieceType(
        id, f"Standard switch {'left' if side > 0 else 'right'}, {SWITCH} mm, 15°",
        {"A": ((0, 0), 24), "B": ((SWITCH, 0), 0), "C": ((SWITCH, side * HALF), 2 * side)},
        [("A", "B"), ("A", "C")], ["A→B", "A→C"])


def three_way(id):
    return PieceType(
        id, f"Three-way switch, {SWITCH} mm, 15° each side",
        {"A": ((0, 0), 24), "B": ((SWITCH, 0), 0), "C": ((SWITCH, HALF), 2),
         "D": ((SWITCH, -HALF), -2)},
        [("A", "B"), ("A", "C"), ("A", "D")], ["A→B", "A→C (left)", "A→D (right)"])


def crossing(id, slips):
    joints = {"A": ((0, 0), 24), "B": ((SLIP, 0), 0), "C": ((0, -HALF), 26), "D": ((SLIP, HALF), 2)}
    paths = [("A", "B"), ("C", "D")] + ([("A", "D"), ("C", "B")] if slips else [])
    return PieceType(
        id, ("Double slip" if slips else "Crossing") + f", {SLIP} mm, 15°", joints, paths,
        ["crossing: A↔B, C↔D", "branch: A↔D, C↔B"] if slips else [])


# The crossover between the loops in a loop end spans 75°: an inner switch on R1 and an outer
# switch on R2, each with a 45° through route, whose branches meet directly. Each branch is a
# single arc, with no straight: the inner one turns 22.5°, the outer one the remaining 52.5°. Work
# in the frame of a left-turning inner switch: root at the origin heading east, loops' centre
# O = (0, R1). The outer switch's root is on R2, 75° round, pointing back. Given the turn at the
# meeting point, the two arc radii XA and XB follow from one 2 × 2 linear system; with 22.5° the
# meeting point XP lands almost exactly half way across and half way round.
_XS, _XH, _XT = 10, 3, 6      # span, turn at the meeting point, through routes: in 7.5° steps
_OUTER_ROOT = (R2 * SIN[_XS], R1 - R2 * COS[_XS])
_u = (SIN[_XH], 1 - COS[_XH])                       # inner arc: XP = XA·u
_v = (SIN[_XS] - SIN[_XH], COS[_XH] - COS[_XS])     # outer arc: root = XP + XB·v
_det = inv(_u[0] * _v[1] - _u[1] * _v[0])
XA = (_OUTER_ROOT[0] * _v[1] - _v[0] * _OUTER_ROOT[1]) * _det
XB = (_u[0] * _OUTER_ROOT[1] - _OUTER_ROOT[0] * _u[1]) * _det
XP = (XA * _u[0], XA * _u[1])
assert XP[0] + XB * _v[0] == _OUTER_ROOT[0] and XP[1] + XB * _v[1] == _OUTER_ROOT[1]
_rel = rot(-(_XS + HALF_TURN), (XP[0] - _OUTER_ROOT[0], XP[1] - _OUTER_ROOT[1]))  # XP from outer root


def inner_curved_switch(id):
    """BWI, a right switch, for the inner loop: B = R1 45°; C = an arc of XA through 22.5°."""
    b = (R1 * SIN[_XT], -(R1 - R1 * COS[_XT]))
    return PieceType(
        id, f"Curved switch, right, inner: B = R1 45°; C = r{float(XA):.0f} 22.5°",
        {"A": ((0, 0), 24), "B": (b, -_XT), "C": ((XP[0], -XP[1]), -_XH)},
        [("A", "B"), ("A", "C")], ["A→B", "A→C"])


def outer_curved_switch(id):
    """BWO, a left switch, for the outer loop: B = R2 45°; C = an arc of XB through 52.5°."""
    b = (R2 * SIN[_XT], R2 - R2 * COS[_XT])
    return PieceType(
        id, f"Curved switch, left, outer: B = R2 45°; C = r{float(XB):.0f} 52.5°",
        {"A": ((0, 0), 24), "B": (b, _XT), "C": ((_rel[0], -_rel[1]), _XS - _XH)},
        [("A", "B"), ("A", "C")], ["A→B", "A→C"])


def buffer_stop(id):
    return PieceType(id, f"Buffer stop (drawn {STUB} mm)", {"A": ((0, 0), 24)}, [], ["dead end"], STUB)


CATALOG = {t.id: t for t in [
    straight("G250", 250),
    curve("R1-30", R1, 4, "R1"), curve("R1-15", R1, 2, "R1"),
    curve("R2-30", R2, 4, "R2"), curve("R2-15", R2, 2, "R2"),
    counter("GK15L", 1), counter("GK15R", -1),
    std_switch("W15L", 1), std_switch("W15R", -1),
    three_way("DW15"),
    crossing("DKW15", True), crossing("X15", False),
    inner_curved_switch("BWI"), outer_curved_switch("BWO"),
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


def default_layout():
    """The new default: Gleisplan.jpg's topology on the exact system, built counter-clockwise.

    Rows from top (inside the loops) to bottom: a (2D), b (D), c (0, inner loop), d (-D, outer
    loop), e (-2D). x = 0 is where both loops' west half circles meet the rows; x = 2000 the east.
    The loops are joined by a 75° crossover in each end: an inner switch (BWI) and an outer switch
    (BWO) whose branches meet directly. The east crossover is the west one turned by 75° about the
    loops' centre, so it uses the same two piece types, not mirror images.
    """
    L = Layout("default")
    # Row c, west to east. The anchor: the inner loop's west curved switch, root at the origin.
    L.anchor("BWI", (0, 0), 24, "bwi-west")           # root east; B and C curve away west
    L.attach("W15L", to=("bwi-west", "A"), pid="sw-c-west")    # root to root; C → row b
    L.chain(*["G250"] * 6)
    L.attach("DW15", joint="B", pid="three-way")      # root east; C → row d slip, D → row b
    L.attach("R1-30", to=("three-way", "A"))          # east end, inner: 0° → 30°
    L.attach("BWI", joint="B", pid="bwi-east")        # 30° → 75°, root up the curve
    L.attach("R1-15", to=("bwi-east", "A"))
    L.chain(*["R1-30"] * 3)                            # to the top
    L.chain(*["G250"] * 8)                             # top row, inner, westwards
    L.chain("R1-15", *["R1-30"] * 4)                   # west end, inner, down to the BWI's B
    L.connect((L.last, "B"), ("bwi-west", "B"))       # inner loop closes

    # West crossover: the outer switch's C meets the inner switch's C directly.
    L.attach("BWO", joint="C", to=("bwi-west", "C"), pid="bwo-west")   # root 75° up the curve
    L.attach("R2-30", to=("bwo-west", "B"))           # down to row d
    L.attach("W15R", pid="sw-d-west")                 # row d; C → row e
    L.chain(*["G250"] * 5)
    L.attach("DKW15", pid="slip")
    L.attach("G250", to=("slip", "B"))
    # East end: the west end's crossover turned by 75°; the outer switch's root is at row d.
    L.attach("BWO", pid="bwo-east")
    L.attach("R2-15", to=("bwo-east", "B"))
    L.chain(*["R2-30"] * 4)                            # to the top
    L.chain(*["G250"] * 8)                             # top row, outer
    L.chain("R2-15", *["R2-30"] * 3)                   # down the west end
    L.connect((L.last, "B"), ("bwo-west", "A"))       # outer loop closes
    L.connect(("bwo-east", "C"), ("bwi-east", "C"))   # east crossover meets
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
    a = math.radians(7.5 * h)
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
    a = math.radians(7.5 * k)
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
    a = math.radians(7.5 * (k + HALF_TURN))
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

    def save(self, path):
        with open(path, "w") as f:
            f.write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{self.w:.0f}" height="{self.h:.0f}" '
                    f'viewBox="0 0 {self.w:.2f} {self.h:.2f}">\n'
                    f'<rect width="100%" height="100%" fill="#f4f1ea"/>\n')
            f.write("\n".join(self.body))
            f.write("\n</svg>\n")


def draw_track(canvas, segs, sleepers=True, scale=1.0):
    """Ballast, sleepers and rails along each segment. Segments drawn at a scale other than 1:1
    pass it, so the widths scale with them."""
    pts_all = [sample(s) for s in segs]
    for pts in pts_all:
        canvas.poly([(x, y) for x, y, _, _ in pts], BALLAST, BODY * scale, 'stroke-linecap="butt"')
    if sleepers:
        for s in segs:
            L = seg_length(s)
            for x, y, tx, ty in sample(s, step=L / max(1, round(L / (15 * scale)))):
                nx, ny = -ty * 13 * scale, tx * 13 * scale
                canvas.line((x - nx, y - ny), (x + nx, y + ny), SLEEPER, 3 * scale)
    for pts in pts_all:
        for side in (-1, 1):
            g = side * GAUGE / 2 * scale
            canvas.poly([(x - g * ty, y + g * tx) for x, y, tx, ty in pts], RAIL, 1.6 * scale)


def joint_marker(canvas, p, h, name, colour="#c0392b", label=True):
    a = math.radians(7.5 * h)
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
        draw_track(sv, scaled, scale=sc)
        for s in scaled:
            png.track(s, scale=sc)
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
            sv.text((ox + 44, ty), f"y = {fmt_q(p[1])} ;  heading {7.5 * h:g}°", 11.5, "#222")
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
    for pid in L.order:
        draw_track(sv, segs_by_piece[pid])
        for s in segs_by_piece[pid]:
            png.track(s)
    # Piece boundaries (tick across every joint) and type labels.
    for pid in L.order:
        t, pos, k = L.pieces[pid]
        for j in t.joints:
            p, h = L.joint(pid, j)
            fp = fpt(p)
            a = math.radians(7.5 * h)
            n = (-math.sin(a), math.cos(a))
            sv.line((fp[0] - 17 * n[0], fp[1] - 17 * n[1]), (fp[0] + 17 * n[0], fp[1] + 17 * n[1]), "#fff", 2.2)
        if t.stub:
            seg = stub_segment(L, pid)
            e = seg[2]
            a = math.radians(7.5 * (k + HALF_TURN))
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


def render_limit(path_svg):
    """Why a curved switch can't put C on the concentric R2 circle within less than 90°."""
    r1, d = float(R1), float(D)
    r2 = r1 + d
    sv = Svg(-80, -260, 900, r1 + 140, margin=30)
    sv.text((-60, r1 + 110), "Getting from the R1 circle onto the R2 circle (same centre O), "
            "starting along the track at A", 18, "#111", "start", 'font-weight="bold"')
    for r, name in ((r1, "R1 = 356.5 (inner track)"), (r2, "R2 = R1 + D ≈ 410.1 (where C must land)")):
        pts = [(r * math.sin(a / 100), r1 - r * math.cos(a / 100)) for a in range(0, 158)]
        sv.poly(pts, "#2e86c1", 1.4, 'stroke-dasharray="7 5"')
        sv.text((r * math.sin(1.62) + 8, r1 - r * math.cos(1.62)), name, 12, "#2e86c1")
    sv.circle((0, r1), 4, "#2e86c1")
    sv.text((10, r1 - 4), "O", 14, "#2e86c1")
    colours = {2: "#7d3c98", 4: "#d35400", 6: "#1e8449"}
    y = -40
    for k in (2, 4, 6):
        phi = math.radians(15 * k)
        cpt = (r2 * math.sin(phi), r1 - r2 * math.cos(phi))
        rho = (r1 - r2 * math.cos(phi)) / (1 - math.cos(phi))
        lead = cpt[0] - rho * math.sin(phi)
        col = colours[k]
        if rho > 0:
            arc, _ = arc_from((lead, 0), 0, rho, phi)
            pts = [(0, 0), (lead, 0)] + [(x, yy) for x, yy, _, _ in sample(arc, 2)]
            sv.poly(pts, col, 4)
        sv.circle(cpt, 6, col)
        sv.text((cpt[0] + 10, cpt[1] - 14), f"C at {15 * k}°", 13, col, "start", 'font-weight="bold"')
        if rho > 0:
            msg = (f"C at {15 * k}°: straight {lead:.0f} mm, then a curve of radius {rho:.0f} mm"
                   + ("  — tighter than R1" if rho < r1 - 0.01 else "  — exactly R1: the gentlest that works"))
        else:
            msg = f"C at {15 * k}°: C lies *behind* the start line (y < 0); the route would have to bend right first"
        sv.text((-60, y), msg, 14, col)
        y -= 24
    sv.circle((0, 0), 5, "#111")
    sv.text((-30, 14), "A", 15, "#111", "start", 'font-weight="bold"')
    sv.text((-60, y - 6), "To end up D further out, a route has to curve less than the inner "
            "track for a while, then curve more to catch up. The gentlest possible", 13, "#333")
    sv.text((-60, y - 24), "route is a straight followed by one arc, and that arc has radius "
            "R1 − D·cos φ / (1 − cos φ), which only reaches R1 at φ = 90°.", 13, "#333")
    sv.save(path_svg)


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

    def disk(self, cx, cy, r, col):
        for y in range(int(cy - r), int(cy + r) + 1):
            for x in range(int(cx - r), int(cx + r) + 1):
                if 0 <= x < self.W and 0 <= y < self.H and (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                    i = 3 * (y * self.W + x)
                    self.buf[i:i + 3] = bytes(col)

    def track(self, seg, scale=1.0):
        pts = sample(seg, 1.5 / self.s)
        for x, y, _, _ in pts:
            X, Y = self.px((x, y))
            self.disk(X, Y, BODY / 2 * scale * self.s, (207, 200, 187))
        for x, y, tx, ty in pts:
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
    print(f"\nClearance at joints (body {BODY} mm): {'all clear' if ok else 'OVERLAPS'}")
    for tid, a, b, d in bad:
        print(f"  {tid}: neighbours at {a} and {b} overlap by {d:.2f} mm")
    L = default_layout()
    good, report = L.check()
    ok &= good
    print(f"\nDefault layout: {len(L.order)} pieces, {len(L.connections)} connections, all exact: {good}")
    for a, b, exact, gap, p in report:
        print(f"  {a[0]}.{a[1]} <-> {b[0]}.{b[1]}: exact={exact} gap={gap:.3g} mm at "
              f"({float(p[0]):.3f}, {float(p[1]):.3f})")
    print("  open joints:", L.open_joints())
    print("  global denominator of all joint coefficients:", L.denominator())

    render_pieces(os.path.join(OUT, "pieces.svg"), os.path.join(OUT, "pieces.png"))
    render_layout(L, os.path.join(OUT, "layout.svg"), os.path.join(OUT, "layout.png"),
                  "Proposed default layout on the exact 7.5° track system")

    render_limit(os.path.join(OUT, "limit.svg"))
    print(f"\nWrote {OUT}/pieces.svg, layout.svg, limit.svg (+ .png previews of the first two)")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
