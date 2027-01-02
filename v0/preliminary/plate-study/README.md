# Lightweight plate study

**Keep the original [front and back plates](../../made-parts/). Do not fabricate these candidates.**
The goal was 20% off the pair with no loss of strength or stiffness. All three
front variants show greater compliance than the original. The ribbed pair meets
the mass goal but fails the stiffness criterion. The separate swivel and shaft
tests in [mechanics](../../../docs/mechanics.md) do not qualify these plates.

## Results

Mass from nominal STEP volume at 2,700 kg/m³. Savings refer only to these two plates.

| Design | Front kg | Back kg | Pair kg | Saved |
|---|---:|---:|---:|---:|
| Original | 1.620 | 2.118 | 3.737 | — |
| [Pocket front](front-pocket.step) / [back](back-pocket.step) | 1.150 | 1.561 | 2.711 | 27.5% |
| [Ribbed front](front-ribbed.step) / [back](back-ribbed.step) | 1.293 | 1.684 | 2.978 | 20.3% |
| [Flanged front](front-flanged.step) / [back](back-flanged.step) | 1.384 | 1.719 | 3.103 | 17.0% |

The pocket design leaves 6 mm of front skin and 2 mm on the back extension.
Ribbed adds three internal webs per front pocket and two rear rails. Flanged
uses broader internal reinforcements and taller rear rails. These features
extend beyond the stock envelope. Clearance to the moving drum, covers,
rack in both orientations, fasteners and tooling has not been established.
Machining radii at rib roots and pocket floors still need design work.

Maximum displacement in mm at the finer mesh settings, followed by peak
element stress in MPa for the same case. X is along the motor, Y normal
to the plate, Z across its height. Values are rounded.

| Case | Original | Pocket | Ribbed | Flanged |
|---|---:|---:|---:|---:|
| Front X | 0.0125 / 14.7 | 0.0219 / 16.1 | 0.0168 / 17.8 | 0.0148 / 16.2 |
| Front Y | 0.0507 / 52.4 | 0.0770 / 52.1 | 0.0651 / 58.6 | 0.0612 / 58.5 |
| Front Z | 0.0325 / 25.4 | 0.0497 / 31.0 | 0.0464 / 31.3 | 0.0398 / 34.3 |
| Back X | 1.336 / 104.0 | 1.370 / 104.5 | 1.091 / 114.7 | 0.796 / 104.1 |
| Back Y | 0.786 / 67.3 | 0.808 / 64.5 | 0.650 / 71.0 | 0.476 / 64.9 |
| Back Z | 0.309 / 98.8 | 0.347 / 96.8 | 0.420 / 100.0 | 0.405 / 100.9 |
| Back tail | 0.632 / 20.1 | 1.076 / 23.8 | 0.501 / 22.4 | 0.363 / 21.6 |

For the ribbed front under axial load, maximum displacement rose 28% on both
meshes. On the finer mesh compliance increased 26% and the 99th-percentile
stress rose from 11.32 to 13.40 MPa. The back rails improved compliance
in all four cases, but maximum movement under Z loading increased 36%
and the X case peak stress rose 10%. The next iteration should concentrate
on the back extension, tracking both twist and clearance, and retain the
original bearing bridge until its load path can be improved.

## How to read the comparison

[All cases](comparison.csv) use the same material and load assumptions for each
geometry. Linear elastic, isotropic 6061-T6, E = 69 GPa, Poisson ratio 0.33.
Gmsh meshes the STEP solids with four-node tetrahedra. The maximum edge-size
settings are 6 mm for both plates, then 4 mm for the front and 5 mm for the back, with curvature refinement. The solver uses constant
element strain, a sparse direct solve, and checks the free-degree residual.
The comparison uses three independent 2,589 N static load directions (264 kg
equivalent) and a separate rear extension load. For 100 kg equivalent, linear
displacements and stresses scale by 100/264 in the three rope cases.

- Front plate fixed at the four frame bolt bores. X and Z load the two 78 mm
  seats in opposing directions, with reaction fractions 4.793 and −3.793
  from the nominal exit at Y = −114.1 mm and bearing centres at −61 and −47.
  Y loads the annular shoulder at −56 mm.
- Back plate fixed at the four rack bolt bores. Frame bolt forces represent
  the resultant and moment at the exit with a nominal 163.1 mm lever arm.
  Tail is a separate 100 N flexure probe on the inner face beyond X = −350 mm.
  It is an exploratory load, not a measured motor reaction.
- Forces are divided equally among selected nodes of each patch. Exact nodal
  load centroids vary with mesh. Maximum displacement includes free edges.
  Compliance is force dotted with displacement, so compare only like loads.
  Lower compliance means stiffer response. Stress columns show volume-weighted
  99th percentile and maximum element von Mises stress. Neither is an allowable.

The mesh comparison is a screening check. Thin skins and bending can be too
stiff with linear tetrahedra, and peak stresses at ideal fixed supports can be
mesh dependent. No convergence or strength certification is claimed. The models
omit bolt preload, rack contact, bearing fit, joint flexibility, motor torque,
combined loads, fatigue and impacts. Require an assembled contact model,
locally refined higher-order meshes, independent review and physical tests
before replacing the originals. The original design is also unvalidated.

## Reproduce from the repository root

Use a separate environment with Python 3.12. The STEP exports stay in this
directory. The script never writes to the build parts or assembly.

```sh
uv venv --python 3.12 /tmp/argano-study
. /tmp/argano-study/bin/activate
uv pip install gmsh==5.0.0 numpy==2.6.0 scipy==1.18.1 cadquery-ocp-novtk==8.0.1.2.0
python tools/plate_study.py --size 6 --export > /tmp/plates6.csv
python tools/plate_study.py --part front --size 4 > /tmp/plates4.csv
python tools/plate_study.py --part back --size 5 > /tmp/plates5.csv
awk 'FNR==1 && NR!=1 {next} {print}' /tmp/plates6.csv /tmp/plates4.csv /tmp/plates5.csv > v0/preliminary/plate-study/comparison.csv
python -m unittest discover -s tools
```
