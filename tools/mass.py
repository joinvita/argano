# SPDX-License-Identifier: GPL-3.0-only
"""Mass budget for the rack unit. Run with uv run --with cadquery-ocp-novtk tools/mass.py."""
from pathlib import Path
from OCP.STEPControl import STEPControl_Reader
from OCP.IFSelect import IFSelect_RetDone
from OCP.BRepGProp import BRepGProp
from OCP.GProp import GProp_GProps

ROOT = Path(__file__).resolve().parents[1] / "v0"
# Nominal kg/m³. Printed parts are solid equivalents, not slicer predictions.
DENSITY = {"6061-T6":2700, "42CrMo4":7850, "CuSn8":8800, "304":8000,
           "1018":7850, "ASA":1070, "PETG":1270}


def mass(path, material):
    reader = STEPControl_Reader()
    if reader.ReadFile(str(path)) != IFSelect_RetDone or not reader.TransferRoots():
        raise ValueError(path)
    props = GProp_GProps()
    BRepGProp.VolumeProperties_s(reader.OneShape(), props, 1e-6)
    if not props.Mass() > 0:
        raise ValueError(path)
    return props.Mass()*1e-9*DENSITY[material]


def parts(folder):
    result = {}
    for line in (folder / "README.md").read_text().splitlines():
        if line.startswith("| `"):
            _, name, qty, material, *_ = [col.strip() for col in line.split("|")]
            name = name.strip("`")
            result[name] = int(qty)*mass(folder/(name+".step"), material.split()[0].rstrip(","))
    if not result or set(result) != {p.stem for p in folder.glob("*.step")}:
        raise ValueError(f"Check part inventory in {folder}")
    return result


if __name__ == "__main__":
    for group in ("made-parts", "printed-parts"):
        items = parts(ROOT/group)
        print(group, f"{sum(items.values()):.3f} kg")
        for name, kg in sorted(items.items(), key=lambda pair: -pair[1]):
            print(f"  {name:20} {kg:.3f} kg")
    print("Excludes bought parts. Printed masses assume solid material.")
