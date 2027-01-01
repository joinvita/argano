"""Preliminary A6 drive cabinet space study. Millimetres, origin at lower rear left."""
from pathlib import Path
from itertools import combinations

# x, y (depth from rear), z, width, depth, height, colour
BOXES = {
    "Backplate": (15, 15, 15, 420, 3, 470, "gray"),
    "A6 size C": (300, 18, 165, 55, 174, 170, "steelblue"),
    "Isolator and protection allowance": (40, 18, 315, 180, 110, 110, "orange"),
    "EMI filter allowance": (40, 18, 170, 140, 95, 95, "slategray"),
    "Earth and terminals allowance": (40, 18, 45, 180, 65, 75, "seagreen"),
    "Cable duct allowance": (235, 18, 45, 30, 65, 410, "lightgray"),
    "External resistor allowance": (480, 60, 110, 50, 110, 280, "firebrick"),
}
SIZE = 450, 280, 500
WALL = 2


def overlaps(a,b):
    return all(a[i] < b[i]+b[i+3] and b[i] < a[i]+a[i+3] for i in range(3))


def validate(boxes):
    for name,b in boxes.items():
        if name.startswith("External"):
            assert b[0] > SIZE[0]
        else:
            assert all(WALL <= b[i] < b[i]+b[i+3] <= SIZE[i]-WALL for i in range(3)), name
    for a,b in combinations(boxes,2):
        assert not overlaps(boxes[a],boxes[b]), (a,b)
    x,y,z,w,d,h,_ = boxes["A6 size C"]
    assert (w,d,h) == (55,174,170)
    keep = (x-20,y,z-50,w+40,d,h+100)
    for i in range(3):
        assert keep[i] >= WALL and keep[i]+keep[i+3] <= SIZE[i]-WALL
    for name,b in boxes.items():
        if name != "A6 size C":
            assert not overlaps(keep,b), name


def layout():
    lines = ['''<svg xmlns="http://www.w3.org/2000/svg" width="1040" height="670" viewBox="0 0 1040 670">
    <rect width="1040" height="670" fill="white"/>
    <g font-family="Arial,sans-serif" fill="#142d41">
    <text x="40" y="46" font-size="26" font-weight="bold">Argano   /   Drive cabinet</text>
    <text x="40" y="78" font-size="17">Front view, door removed   ·   450 W × 500 H × 280 D   ·   mm</text>
    <text x="1000" y="44" text-anchor="end" fill="#a14318" font-size="16">PRELIMINARY   /   DO NOT FABRICATE</text>
    <rect x="40" y="110" width="450" height="500" fill="#e1e7eb" stroke="#142d41" stroke-width="3"/>''']
    for i,(name,(x,y,z,w,d,h,color)) in enumerate(BOXES.items(),1):
        cx,cy = x+40+w/2,610-z-h/2
        if i == 1: cx,cy = 80,146
        lines.append(f'''<rect x="{x+40}" y="{610-z-h}" width="{w}" height="{h}" fill="{color}" fill-opacity=".38" stroke="#18344b"/>
        <circle cx="{cx}" cy="{cy}" r="13" fill="#142d41"/><text x="{cx}" y="{cy+5}" font-size="15" text-anchor="middle" fill="white">{i}</text>
        <text x="620" y="{i*63+80}" font-size="18" font-weight="bold">{i}   {name}</text>
        <text x="642" y="{i*63+103}" font-size="16">{w} W × {h} H × {d} D</text>''')
    x,_,z,w,_,h,_ = BOXES["A6 size C"]
    lines.append(f'''<rect x="{x+20}" y="{560-z-h}" width="{w+40}" height="{h+100}" fill="none" stroke="#934222" stroke-width="2" stroke-dasharray="6 4"/>
    <text x="620" y="595" font-size="16" fill="#934222">Dashed line   /   drive clearance envelope</text>
    <text x="40" y="646" font-size="16">The resistor block is detached. Its mounting, thermal clearance and guarding need separate review.</text></g></svg>''')
    return '\n'.join(lines)+'\n'


def generate():
    import cadquery as cq
    validate(BOXES)
    def box(x,y,z,w,d,h):
        return cq.Solid.makeBox(w,d,h,(x,y,z))
    w,d,h = SIZE
    cabinet = cq.Assembly(name="Layout only - not for fabrication")
    shell = box(0,0,0,w,d-WALL,h).cut(box(WALL,WALL,WALL,w-2*WALL,d,h-2*WALL))
    cabinet.add(shell,name="Open shell",color=cq.Color(.66,.7,.74))
    cabinet.add(box(0,d-WALL,0,w,WALL,h),name="Door envelope",color=cq.Color(.4,.6,.7,.18))
    for name,b in BOXES.items():
        cabinet.add(box(*b[:6]),name=name,color=cq.Color(*{"gray":(.5,.5,.5),"steelblue":(.2,.4,.7),"orange":(.9,.6,.1),"slategray":(.3,.4,.5),"seagreen":(.2,.6,.5),"lightgray":(.8,.8,.8),"firebrick":(.8,.2,.1)}[b[-1]]))
    path = Path(__file__).resolve().parents[1]/"v0"/"preliminary"/"drive_box.step"
    cabinet.export(str(path))
    path.with_suffix(".svg").write_text(layout())
    # Round-trip all nine solids, including the detached external allowance.
    solids = cq.importers.importStep(str(path)).solids().vals()
    assert len(solids) == len(BOXES)+2 and all(s.isValid() for s in solids)
    for a,b in combinations(solids,2):
        assert a.intersect(b).Volume() < 1e-5

if __name__ == "__main__":
    generate()
