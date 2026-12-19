"""NEMA17 Variant 2. Model in mm above the PCB, then turn roof-down for printing."""
import hashlib
import json
from itertools import product
from pathlib import Path

import cadquery as cq
import trimesh

HERE = Path(__file__).resolve().parent
OUT = HERE.parents[1] / "dist/assets/nema17-variant-2"
STEM = "NEMA17-variant-2-2mm-roof"
BOLTS = list(product((-15.5, 15.5), repeat=2))
ROOF = 2
CEILING = 8.2
HEIGHT = CEILING + ROOF
RIM = 0.25
WALL = 1.4
RADIUS = 8.9
SEAT = 5.6


def block(x0, x1, y0, y1, z0, z1):
    return cq.Solid.makeBox(x1 - x0, y1 - y0, z1 - z0, (x0, y0, z0))


def post(x, y, radius, start, end):
    return cq.Solid.makeCylinder(radius, end - start, (x, y, start))


def rounded_square(inset, start, end):
    return (cq.Workplane("XY", origin=(0, 0, start))
            .box(42 - 2 * inset, 42 - 2 * inset, end - start, centered=(True, True, False))
            .edges("|Z").fillet(RADIUS - inset).val())


def cover():
    shell = rounded_square(0, RIM, HEIGHT)
    inner = rounded_square(WALL, -1, CEILING)
    for x, y in BOLTS:
        # Keep a full boss behind each counterbore, necked down at the PCB
        # so the feet stay on the mounting pads and clear both sense resistors.
        inner = inner.cut(post(x, y, 4.2, 1.35, HEIGHT))
    shell = shell.cut(inner)
    for x, y in BOLTS:
        shell = shell.fuse(post(x, y, 2.55, 0, 1.5))
        # Two flat bridge steps close the counterbore in the roof-down print.
        # Leave opposing lands at the screw seat, then a square, then the bore.
        recess = post(x, y, 3.3, SEAT - 0.4, HEIGHT + 1)
        slot = block(x - 1.8, x + 1.8, y - 4, y + 4, SEAT - 0.2, HEIGHT)
        square = block(x - 1.8, x + 1.8, y - 1.8, y + 1.8, SEAT - 0.4, HEIGHT)
        shell = shell.cut(post(x, y, 3.3, SEAT, HEIGHT + 1))
        shell = shell.cut(recess.intersect(slot)).cut(square)
        shell = shell.cut(post(x, y, 1.8, -1, HEIGHT + 1))

    # All cuts open at the PCB for straight installation. Use the USB
    # shell extents, including the small overlap with the right screw boss.
    for x in (-6, 7):
        shell = shell.cut(block(x - 4.9, x + 4.9, 14, 22, -1, 3.7))
    for notch in [
        block(11.6, 22, -10.65, 2.25, -1, 6.05),  # PH header and plug
        block(16.45, 22, -12.95, -10, -1, 1.05),  # R_ISEN_A and solder
        block(-22, -7.75, -4.45, 8.45, -1, 3.5),  # BZ1
        block(3, 8.8, -22, -17.45, -1, 2.6),  # TVS body
        block(2.3, 9.5, -22, -17.45, -1, 0.85),  # TVS solder fillets
        block(10, 13, -19.9, -17, -1, 1.05),  # C_VM1/2, retain outer skin
    ]:
        shell = shell.cut(notch)
    return shell.clean()


def validate(shell):
    assert shell.isValid() and len(shell.Solids()) == 1
    parts = json.loads((HERE / "component-envelopes-v0.6.3.json").read_text())
    # GLB uses the board mid-plane. The 100 uF capacitor has no GLB body.
    # Use the footprint courtyard and the higher JLCPCB seated-height figure.
    parts.append(dict(name="C_MOTOR_BULK", min=[0.53, -4.15, 0.8], max=[9.87, 2.95, 8.5]))
    assert len({part["name"] for part in parts}) == 58
    for part in parts:
        x, y, _ = part["min"]
        X, Y, Z = part["max"]
        # Sweep downward in board coordinates to check the entire insertion.
        gap = 0.35
        swept = block(x - gap, X + gap, y - gap, Y + gap, -1, Z - 0.8 + gap)
        assert shell.intersect(swept).Volume() < 1e-7, part["name"]
    # Motor plug insertion and two USB cable shoulders outside the wall.
    for path in [
        block(14, 35, -9.6, 1.2, 0, 5.9),
        block(-12, 0, 21.3, 38, -1, 6),
        block(1, 13, 21.3, 38, -1, 6),
    ]:
        assert shell.intersect(path).Volume() < 1e-7
    for x, y in BOLTS:
        assert shell.intersect(post(x, y, 1.79, -1, HEIGHT + 1)).Volume() < 1e-7
        assert shell.intersect(post(x, y, 3.29, SEAT, HEIGHT + 1)).Volume() < 1e-7


if __name__ == "__main__":
    model = cover()
    validate(model)
    printed = model.rotate((0, 0, 0), (1, 0, 0), 180).translate((0, 0, HEIGHT))
    OUT.mkdir(parents=True, exist_ok=True)
    stl = OUT / (STEM + ".stl")
    step = OUT / (STEM + ".step")
    printed.exportStl(str(stl), tolerance=0.01, angularTolerance=0.05)
    printed.exportStep(str(step))
    mesh = trimesh.load_mesh(stl)
    assert mesh.is_volume and mesh.body_count == 1
    assert abs(mesh.volume - model.Volume()) < 1
    print(mesh.extents, mesh.volume)
    for path in (stl, step):
        print(path.name, hashlib.sha256(path.read_bytes()).hexdigest())
