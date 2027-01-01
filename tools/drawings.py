"""Generate review drawings from the actual STEP edges. Run with CadQuery 2.8."""
from pathlib import Path
from html import escape
import re
import cadquery as cq
from cadquery.occ_impl.exporters import svg

ROOT = Path(__file__).resolve().parents[1] / "v0"
OUT = ROOT / "preliminary" / "drawings"
# Principal view normal, material, feature schedule. All fits are proposals.
PARTS = {
    "back_plate": ("Y","6061-T6","4 × M10 on 100 square|Pin bore Ø15.6 / recess Ø24.4 × 5|M6 clearance Ø6.6 / recess Ø11 × 6.4|12 × M4 edge taps, depth 12"),
    "front_plate": ("Y","6061-T6","Ø72 through / 2 × Ø78 H7 seats|Seat depth 10 each face / web 4|4 × Ø8.5 / counterbore Ø14 × 9|Verify bearing stack and preload"),
    "clamp_plate": ("Y","6061-T6","4 × Ø10.5 on 100 square|Centres 14 from adjacent edges|Corner R12 / rear chamfer 1.5|Check upright and washer stack"),
    "motor_plate": ("X","6061-T6","Pilot Ø80.1 × 10.5 / bore Ø54|6007 seat Ø62 H7 × 14 opposite|4 × M6 depth 12 on Ø100 at 45°|Verify pilot and bolt circle first"),
    "end_plate": ("X","6061-T6","Ø32 through / Ø40 H7 × 14 seat|Wire pass Ø12 / deburr|4 × M8 depth 20 from edges|Check 6203 seat on shaft axis"),
    "shaft": ("Y","42CrMo4 +QT","Ø35 j6 / Ø17 j6 journals|Ø20 h6 slide / R2.5 shoulder|Socket Ø22 H7 × 45 / key 6|2 opposed 6 wide × 3.5 deep slots"),
    "drum": ("Y","6061-T6 · hard anodise","Bore Ø20.05 / key slots 6.05|Groove Ø3.2 tool / RH pitch 3.5|27.5 turns / flange Ø56|Rope Ø3.6 / recess Ø10 × 6"),
    "drum_nut": ("X","CuSn8","Bore Ø43.8 / thread RH pitch 3.5|3.6 turns / profile Ø2.9|4 × Ø4.5 on Ø55 at 45°|Counterbore Ø8 × 4.5"),
    "nut_bracket": ("X","6061-T6","Drum clearance Ø46|4 × M4 depth 12 on Ø55 at 45°|2 × M6 depth 14 on back edge|Check alignment with finished nut"),
    "swivel": ("Y","6061-T6","Ø60 h6 spigot / through bore Ø20|Pin seats Ø10 H7 / pitch 35|2 × M5 locks / 3 × M5 on Ø42|Polish slot and all rope edges"),
    "exit_ring": ("Z","6061-T6","Ø65 outside / Ø22 through|3 × Ø5.5 on Ø42 equally spaced|Check retaining face and end play|Verify ring screw engagement"),
    "spacer": ("Z","6061-T6","Ø65 outside / Ø60.1 bore|Width 4 nominal / faces parallel|Match to measured bearing stack|Check axial play before release"),
    "rack_pin": ("Y","1018 steel","Ø15.5 nominal / Ø24 head|Head depth 5 / tip chamfer 2|Check actual upright hole first|Confirm retention by M4 heads"),
    "roller": ("X","304 stainless · qty 2","Ø26 N7 through / two 6000 seats|Centre Ø32 / shoulder Ø34.7|Straight central land 4 wide|Polish the rope track"),
}
NORMAL = {"X":(1,0,0), "Y":(0,-1,0), "Z":(0,0,1)}
svg.DISCRETIZATION_TOLERANCE = .04

def view(shape, normal, cx, cy, width, height):
    raw = svg.getSVG(shape, {"projectionDir":NORMAL[normal],"showAxes":False})
    edges = re.findall(r'<path d="([^"]+)"', raw)
    pairs = re.compile(r'([-+.\deE]+),([-+.\deE]+)')
    # OCC's projected axes for these three normals. Use the exact solid extents
    # for labels rather than the sampled endpoints of arcs.
    b = shape.BoundingBox()
    nominal = {"X":(b.zlen,b.ylen), "Y":(b.zlen,b.xlen), "Z":(b.xlen,b.ylen)}[normal]
    if width > 500 and nominal[1] > nominal[0]*1.3:
        edges = [pairs.sub(lambda m: f'{m[2]},{-float(m[1])}', path) for path in edges]
        nominal = nominal[::-1]
    pts = [(float(x),float(y)) for path in edges for x,y in pairs.findall(path)]
    xs,ys = zip(*pts)
    w,h = max(xs)-min(xs),max(ys)-min(ys)
    assert abs(nominal[0]-w) < .15 and abs(nominal[1]-h) < .15, (normal, nominal, w, h)
    scale = min(width/w,height/h)
    x,y = cx-w*scale/2,cy-h*scale/2
    right,bottom = 2*cx-x,2*cy-y
    def coord(m):
        return f'{x+(float(m[1])-minx)*scale:.2f},{y+(maxy-float(m[2]))*scale:.2f}'
    minx,maxy = min(xs),max(ys)
    hidden = raw.split('<!-- solid lines -->')[0].count('<path')
    paths = [pairs.sub(coord,p) for p in edges]
    result = f'<path fill="none" stroke="#9cabb6" stroke-dasharray="4 4" d="{" ".join(paths[:hidden])}"/>'
    result += f'<path fill="none" stroke="#142d41" stroke-width="1.5" d="{" ".join(paths[hidden:])}"/>'
    result += f'''<g stroke="#147864" fill="none">
    <path d="M{x} {bottom+6}v34m0 -9H{right}m0 9v-34 M{x-6} {y}h-36m10 0V{bottom}m-10 0h36"/>
    <path stroke-width="2" d="M{x-5} {bottom+36}l10 -10 M{right-5} {bottom+36}l10 -10
    M{x-37} {y+5}l10 -10 M{x-37} {bottom+5}l10 -10"/></g>
    <g fill="#147864" text-anchor="middle" font-size="18">
    <text x="{cx}" y="{bottom+55}">{round(nominal[0],2):g}</text>
    <text transform="translate({x-43} {cy}) rotate(-90)">{round(nominal[1],2):g}</text></g>'''
    return result

def generate():
    OUT.mkdir(exist_ok=True,parents=True)
    for i,(name,(axis,material,features)) in enumerate(PARTS.items(),1):
        print(name,flush=True)
        shape = cq.importers.importStep(str(ROOT/'made-parts'/f'{name}.step')).val()
        assert shape.isValid()
        b = shape.BoundingBox()
        dims = ' × '.join(f'{round(x,2):g}' for x in (b.xlen,b.ylen,b.zlen))
        side = 'X' if axis == 'Y' else 'Y'
        notes = ''.join(f'<text x="54" y="{710+30*j}">{escape(t)}</text>' for j,t in enumerate(features.split('|')))
        page = f'''<svg xmlns="http://www.w3.org/2000/svg" width="420mm" height="297mm" viewBox="0 0 1260 891">
<rect width="1260" height="891" fill="white"/><g font-family="Arial, sans-serif" fill="#142d41">
<rect x="25" y="25" width="1210" height="841" stroke="#142d41" stroke-width="2" fill="none"/>
<text x="54" y="66" font-size="19" letter-spacing="3">ARGANO   /   V0     ·     MECHANICAL REVIEW     /     {i:02d}</text>
<text x="54" y="116" font-weight="bold" font-size="38">{name.replace('_',' ').title()}</text>
<text x="1200" y="65" text-anchor="end" fill="#aa4415" font-size="19" font-weight="bold">PRELIMINARY   /   DO NOT FABRICATE</text>
<text x="1200" y="111" text-anchor="end" font-size="21">{material}   ·   mm   ·   NTS</text>
<path stroke="#142d41" d="M25 140H1235 M25 630H1235 M630 630V817 M25 817H1235"/>
<g font-size="16" fill="#526475"><text x="54" y="174">VIEW ALONG {axis}</text><text x="845" y="174">VIEW ALONG {side}</text></g>
{view(shape,axis,432,373,663,342)}{view(shape,side,1022,373,286,342)}
<g font-size="18"><g font-weight="bold" fill="#147864"><text x="54" y="671">FEATURES AND PROPOSED FITS</text><text x="661" y="671">SHOP REVIEW</text></g>
{notes}
<text x="661" y="710">XYZ envelope   ·   {dims}</text>
<text x="661" y="740">Nominal model   ·   {name}.step</text>
<text x="661" y="770">Confirm tolerances, material and finish before quoting.</text>
<text x="661" y="800">Use the STEP for locations. Do not scale these views.</text>
<text x="54" y="842" font-size="15" fill="#526475">Separate view scales   /   dashed lines indicate hidden edges   /   all unspecified tolerances pending engineering review</text></g></g></svg>'''
        (OUT/f'{name}.svg').write_text(page+'\n')

if __name__ == '__main__':
    generate()
