# SPDX-License-Identifier: GPL-3.0-only
"""Dimensioned workshop sheets for the 5 kg test rig. Only needs Python.

python3 tools/rig_drawings.py
The numbers are the nominal sizes of the parts in v0/test-rig/parts. test_rig.py compares some of them with those STEP files.
"""
from html import escape
from math import cos, pi, sin
from pathlib import Path

OUT = Path(__file__).resolve().parents[1] / "v0/test-rig/drawings"
INK, DIM = "#142d41", "#147864"


class View:
    """A view at (cx, cy) on the sheet, in part millimetres, v up."""
    def __init__(self, sheet, cx, cy, scale):
        self.s, self.cx, self.cy, self.k = sheet, cx, cy, scale
    def p(self, u, v): return self.cx + u*self.k, self.cy - v*self.k
    def path(self, pts, close=True, hatch=False, dash=False, width=1.8):
        d = "M" + "L".join(f"{x:.1f},{y:.1f}" for x, y in (self.p(*q) for q in pts)) + ("Z" if close else "")
        self.s.add(f'<path d="{d}" fill="{"url(#h)" if hatch else "none"}" stroke="{INK}" stroke-width="{width}"{" stroke-dasharray=\"6 4\"" if dash else ""}/>')
    def box(self, u0, v0, u1, v1, **o): self.path([(u0, v0), (u1, v0), (u1, v1), (u0, v1)], **o)
    def circle(self, u, v, d, dash=False):
        x, y = self.p(u, v)
        self.s.add(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{d/2*self.k:.1f}" fill="none" stroke="{INK}" stroke-width="1.6"{" stroke-dasharray=\"6 4\"" if dash else ""}/>')
        r = d/2 + 2.5
        self.axis(u-r, v, u+r, v); self.axis(u, v-r, u, v+r)
    def axis(self, *q):
        (a, b), (c, d) = self.p(q[0], q[1]), self.p(q[2], q[3])
        self.s.add(f'<path d="M{a:.1f},{b:.1f}L{c:.1f},{d:.1f}" stroke="#8a97a3" stroke-dasharray="12 3 3 3" fill="none"/>')
    def dim(self, a, b, at, text=None, up=False):
        """Distance between part coordinates a and b. `at` is the sheet coordinate of the dimension line."""
        t = text or f"{abs(b-a):g}"
        if up:
            y0, y1 = self.p(0, a)[1], self.p(0, b)[1]; m = (y0+y1)/2
            self.s.add(f'<path d="M{at},{y0:.1f}V{y1:.1f}M{at-5},{y0+5:.1f}l10,-10M{at-5},{y1+5:.1f}l10,-10M{at-9},{y0:.1f}h18M{at-9},{y1:.1f}h18" stroke="{DIM}" fill="none"/>'
                       f'<text transform="translate({at-7},{m:.1f}) rotate(-90)" text-anchor="middle" fill="{DIM}" font-size="15">{escape(t)}</text>')
        else:
            x0, x1 = self.p(a, 0)[0], self.p(b, 0)[0]; m = (x0+x1)/2
            self.s.add(f'<path d="M{x0:.1f},{at}H{x1:.1f}M{x0-5:.1f},{at+5}l10,-10M{x1-5:.1f},{at+5}l10,-10M{x0:.1f},{at-9}v18M{x1:.1f},{at-9}v18" stroke="{DIM}" fill="none"/>'
                       f'<text x="{m:.1f}" y="{at-7}" text-anchor="middle" fill="{DIM}" font-size="15">{escape(t)}</text>')
    def note(self, u, v, x, y, text, end=False):
        a, b = self.p(u, v)
        lines = text.split("|")
        self.s.add(f'<path d="M{a:.1f},{b:.1f}L{x},{y}" stroke="{DIM}" fill="none"/><circle cx="{a:.1f}" cy="{b:.1f}" r="2.5" fill="{DIM}"/>')
        for i, t in enumerate(lines):
            self.s.add(f'<text x="{x+(-5 if end else 5)}" y="{y+5+18*i}" text-anchor="{"end" if end else "start"}" fill="{DIM}" font-size="15">{escape(t)}</text>')


class Sheet:
    def __init__(self, number, name, title, material, notes):
        self.name, self.out = name, []
        self.head = f'''<svg xmlns="http://www.w3.org/2000/svg" width="420mm" height="297mm" viewBox="0 0 1260 891">
<defs><pattern id="h" width="7" height="7" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><path d="M0,0V7" stroke="#9cabb6"/></pattern></defs>
<rect width="1260" height="891" fill="white"/><g font-family="Arial, sans-serif" fill="{INK}">
<rect x="25" y="25" width="1210" height="841" stroke="{INK}" stroke-width="2" fill="none"/>
<text x="54" y="62" font-size="17" letter-spacing="2">ARGANO  /  5 KG TEST RIG  /  {number:02d}</text><text x="54" y="104" font-size="32" font-weight="bold">{escape(title)}</text>
<text x="1205" y="62" text-anchor="end" font-size="17" fill="#aa4415" font-weight="bold">NEVER BUILT. FOR THE 5 KG RIG ONLY</text>
<text x="1205" y="100" text-anchor="end" font-size="19">{escape(material)}</text><path d="M25,122H1235M25,722H1235" stroke="{INK}"/>'''
        self.notes = notes
    def add(self, s): self.out.append(s)
    def view(self, *a): return View(self, *a)
    def label(self, x, y, t): self.add(f'<text x="{x}" y="{y}" font-size="15" fill="#526475">{escape(t)}</text>')
    def save(self):
        rows = "".join(f'<text x="{54+640*(i//4)}" y="{750+26*(i%4)}" font-size="14">{escape(t)}</text>' for i, t in enumerate(self.notes))
        foot = f'<text x="54" y="856" font-size="13" fill="#526475">mm. Untoleranced sizes ISO 2768-m. Break all edges 0.3. STEP: parts/{self.name}.step. CERN-OHL-S-2.0, github.com/joinvita/argano</text>'
        (OUT/f"{self.name}.svg").write_text(self.head + "\n".join(self.out) + rows + foot + "</g></svg>\n")


DRUM = dict(length=59.5, flange=64, core=41.6, inner=5, outer=10.5, bore=22, bore_deep=35, key=6, key_r=13.8, pitch=3.3, turns=12)
ANGLE = dict(leg=120, thick=10, root=13)
GEARBOX_BRACKET = dict(long=140, axis=65, pilot=80.1, circle=100)
EXIT_BRACKET = dict(long=100, height=88, hole=24.1)
BUSH = dict(flange=48, body=24, bore=12, length=16)
BOARD = dict(x=400, y=1000, t=24, exits=(100, 200, 400, 700))


def drum():
    s = Sheet(1, "drum", "Two-layer drum", "EN AW-6082-T6 or 6061-T6  ·  1 off  ·  turn, then broach the keyway", [
        "Key fit: gearbox shaft Ø22 +0.009/−0.004, key 6 −0.012/−0.042, standing 2.5 above the shaft.",
        "Groove: helix, pitch 3.3, 12 turns, tool R1.6, 0.8 deep. First groove centre 7.8 from the left.",
        "The groove ends at the rope hole. Blend the hole into the groove: no edge may touch the rope.",
        "Polish the groove crests and both inside flange faces. A rope that snags here ruins the test.",
        "Runout of the core to the bore 0.05. Do not anodise the bore.",
        "Axial seat: the web rests on the shaft end. Screw M8×25 8.8, washer."])
    v = s.view(400, 420, 7.2); L = 59.5
    s.label(54, 150, "SECTION  (gearbox side on the left)")
    for m in (1, -1):
        keyed = 13.8 if m == 1 else 11
        v.path([(0, m*keyed), (35, m*keyed), (35, m*4.25), (45, m*4.25), (45, m*11), (L, m*11)] +
               ([(L, m*32)] if m == 1 else [(L, m*16.5), (53.5, m*16.5), (53.5, m*19.6), (49, m*19.6), (49, m*23.4), (53.5, m*23.4), (53.5, m*26.5), (L, m*26.5), (L, m*32)]) +
               [(49, m*32), (49, m*20.8), (5, m*20.8), (5, m*32), (0, m*32)], hatch=True)
        groove = []
        for i in range(12):
            c = 7.8 + 3.3*i + (1.65 if m == 1 else 0)
            groove.append([(c+1.6*cos(a*pi/12)*.87, m*(20.8-.8*sin(a*pi/12))) for a in range(13)])
        for g in groove: v.path(g, close=False, width=1)
    v.axis(-5, 0, L+5, 0)
    v.dim(0, 5, 165); v.dim(5, 49, 165); v.dim(49, L, 165); v.dim(0, L, 690, "59.5")
    v.dim(0, 35, 668, "35 ±0.1"); v.dim(35, 45, 668); v.dim(53.5, L, 668, "6")
    v.dim(-32, 32, 340, "Ø64", up=True); v.dim(-11, 11, 385, "Ø22 H7", up=True)
    v.note(27, 20.4, 960, 170, "Core Ø41.6 before grooving,|Ø40 at the groove's bottom")
    v.note(40, 4.25, 960, 250, "Ø8.5 through")
    v.note(52, 11, 960, 300, "Ø22 × 14.5 deep, for the M8 head")
    v.note(51, -21.5, 960, 490, "Rope hole Ø3.8, 21.5 from the axis")
    v.note(56, -26.5, 960, 540, "Recess Ø10 × 6 deep, for the knot")
    v.note(17, 13.8, 960, 380, "Keyway 6 P9 × 35 long,|24.8 +0.1 across bore and keyway")
    s.save()


def angle_profile(v):
    a = [(0, 0), (120, 0), (120, 10), (23, 10)] + [(23-13*sin(t*pi/12), 23-13*cos(t*pi/12)) for t in range(1, 7)] + [(10, 120), (0, 120)]
    v.path(a, hatch=True)


def gearbox_bracket():
    s = Sheet(2, "gearbox_bracket", "Gearbox bracket", "S235JR equal angle EN 10056, 120 × 120 × 10  ·  1 off", [
        "Cut 140 long from the same bar as the exit bracket: buy 260 or more.",
        "The pilot hole centres the gearbox (Ø80 −0.010/−0.029). It should slide in by hand.",
        "Measure your gearbox's pilot and bolt circle before drilling.",
        "Pilot hole square to the upright's outside face within 0.1. That face must be flat and free of scale.",
        "Use 10 thick only: 12 thick would leave just 0.5 to the drum.",
        "No paint on the gearbox face, nor at the earth wire's M10 screw."])
    s.label(54, 150, "FROM THE GEARBOX SIDE")
    f = s.view(290, 620, 3.3)
    f.box(-70, 0, 70, 120); f.circle(0, 65, 80.1); f.axis(-74, 65, 74, 65)
    for u in (-35.36, 35.36):
        for w in (-35.36, 35.36): f.circle(u, 65+w, 6)
    f.dim(-70, 70, 690, "140"); f.dim(-35.36, 35.36, 655, "70.7"); f.dim(0, 65, 50, "65 ±0.1", up=True)
    f.note(28.3, 93.3, 560, 200, "Ø80.1 +0.05/0 through"); f.note(37.5, 101, 560, 165, "4 × M6 through, on Ø100 at 45°")
    e = s.view(570, 620, 2.2); angle_profile(e); e.dim(0, 120, 655); e.dim(0, 120, 850, "120", up=True); e.dim(0, 10, 690, "10"); s.label(600, 340, "SECTION OF THE BAR")
    t = s.view(880, 460, 2.5); s.label(880, 232, "THE FOOT, FROM ABOVE  (upright on the left)")
    t.box(0, -70, 120, 70); t.box(0, -70, 10, 70, hatch=True)
    for x in (35, 102):
        for y in (-57, 57): t.circle(x, y, 10.5)
    for y in (-25, 25): t.circle(88, y, 4)
    t.dim(0, 35, 660); t.dim(35, 102, 660); t.dim(0, 88, 690); t.dim(-57, 57, 1205, "114", up=True); t.dim(-25, 25, 1060, "50", up=True)
    t.note(35, 60, 905, 262, "4 × Ø10.5"); t.note(88, 25, 1130, 262, "2 × M4")
    s.save()


def exit_bracket():
    s = Sheet(3, "exit_bracket", "Exit bracket", "S235JR equal angle EN 10056, 120 × 120 × 10  ·  1 off", [
        "Cut 100 long from the same bar as the gearbox bracket.",
        "The foot points away from the drum: the bush flange and the stop ball sit on the foot's side.",
        "Hole height 88 puts the exit 23 above the shaft axis, where the rope leaves the drum.",
        "Break the edges of the Ø24.1 hole 0.5."])
    f = s.view(300, 620, 3.6); s.label(54, 150, "FROM THE USER'S SIDE")
    f.box(-50, 0, 50, 120); f.box(-50, 0, 50, 10, hatch=True); f.circle(0, 88, 24.1)
    for u in (-18, 18): f.circle(u, 88, 4)
    f.dim(-50, 50, 690, "100"); f.dim(-18, 18, 655, "36"); f.dim(0, 88, 85, "88", up=True)
    f.note(8, 96, 520, 200, "Ø24.1 +0.1/0"); f.note(18, 88, 520, 290, "2 × M4 through")
    e = s.view(570, 620, 2); angle_profile(e); e.dim(0, 120, 655); e.dim(0, 10, 690, "10"); s.label(570, 340, "SECTION OF THE BAR")
    t = s.view(1000, 260, 2.9); s.label(880, 232, "THE FOOT, FROM ABOVE  (upright at the top)")
    t.box(-50, -120, 50, 0); t.box(-50, -10, 50, 0, hatch=True)
    for u in (-32, 32): t.circle(u, -55, 10.5)
    t.dim(-32, 32, 660, "64"); t.dim(-55, 0, 1190, "55", up=True); t.note(-32, -58, 900, 560, "2 × Ø10.5")
    s.save()


def exit_bush():
    s = Sheet(4, "exit_bush", "Exit bush", "POM-C (acetal), white or natural  ·  1 off, make 2  ·  turned", [
        "The flange sits on the user's side, so the stop ball pushes it against the steel.",
        "Polish the bore and both rounded mouths. The rope slides over them on every rep.",
        "It is a wear part: look for grooves after every session and replace it at 0.5 mm."])
    v = s.view(400, 420, 9.5); s.label(54, 150, "SECTION  (drum side on the left)")
    for m in (1, -1):
        v.path([(0, m*12), (10, m*12), (10, m*24), (16, m*24), (16, m*12)] +
               [(10+6*cos(a*pi/12), m*(12-6*sin(a*pi/12))) for a in range(1, 7)] + [(5-5*sin(a*pi/12), m*(11-5*cos(a*pi/12))) for a in range(0, 7)], hatch=True)
        v.axis(7, m*18, 19, m*18); v.path([(10, m*15.75), (16, m*15.75)], False); v.path([(10, m*20.25), (16, m*20.25)], False)
    v.axis(-4, 0, 20, 0)
    v.dim(0, 10, 690); v.dim(10, 16, 690, "6"); v.dim(-24, 24, 620, "Ø48", up=True); v.dim(-12, 12, 350, "Ø24 0/−0.1", up=True); v.dim(-6, 6, 385, "Ø12", up=True)
    v.note(14.2, 7.8, 760, 380, "R6 on the user's side"); v.note(1.5, 7.5, 760, 320, "R5 on the drum's side"); v.note(13, 18, 760, 240, "2 × Ø4.5 through, 36 apart")
    s.save()


def base_board():
    s = Sheet(5, "base_board", "Base board", "Birch plywood, 24 thick  ·  1 off", [
        "All 12 holes: Ø10.5 through, then M10 tee nuts from below, set flush so the board lies flat.",
        "Screws M10×35 with a washer: they must not stick out underneath.",
        "Use the real brackets as drilling templates.",
        "Mark the distances on the board: they are what the winding test compares."])
    s.label(54, 150, "FROM ABOVE  (drawn lying on its side: the drum end is on the left)")
    v = s.view(150, 420, .95)   # u along the board from the drum end, v across it. Shaft axis at u = 120, rope at v = 79.5
    v.box(0, -200, 1000, 200)
    v.axis(120, -215, 120, 215); v.axis(-15, 79.5, 1015, 79.5)
    for u in (63, 177):
        for w in (75, 142): v.circle(u, w, 10.5)
    for d in BOARD["exits"]:
        for w in (47.5, 111.5): v.circle(120+d+55, w, 10.5)
        v.axis(120+d, 20, 120+d, 190)
        v.note(120+d, 190, 150+.95*(120+d)+6, 212, f"exit {d}")
    v.dim(0, 1000, 690, "1000"); v.dim(-200, 200, 75, "400", up=True); v.dim(0, 120, 655, "120 to the shaft axis")
    for d, y in zip(BOARD["exits"], (500, 530, 560, 590)): v.dim(120, 175+d, y, f"{d+55}")
    v.dim(63, 177, 470, "114"); v.dim(40, 75, 118, "35", up=True); v.dim(75, 142, 118, "67", up=True); v.dim(-200, 40, 118, "240 to the bracket's gearbox face", up=True)
    v.dim(47.5, 111.5, 1085, "64", up=True); v.dim(-200, 79.5, 1130, "279.5 to the rope", up=True)
    s.save()


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    for make in (drum, gearbox_bracket, exit_bracket, exit_bush, base_board): make()
