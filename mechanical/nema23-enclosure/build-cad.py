"""Motor-mounted enclosure for imrishabh18/nema-23-stepper-controller-wago v1.5.0.

Millimeters in assembly coordinates. Z=0 is the motor rear face. USB faces +Y.
Run this file to check the fit and write the parts and print plate to models/.
"""

import json
from math import pi, sqrt
from pathlib import Path

import cadquery as cq
import trimesh

HERE = Path(__file__).resolve().parent
BOARD = json.loads((HERE / "board-v1.5.0.json").read_text())
BOUNDS = BOARD["bounds_from_pcb_top_mm"]
PREFIX = "tscircuit-nema23-rev-s"
HOLES = [(x, y) for x, y, diameter in BOARD["rear_holes_mm"]]
PCB_BOTTOM = 8.0  # published board-to-motor gap
PCB_TOP = PCB_BOTTOM + BOARD["pcb_size_mm"][2]
FLOOR = 1.6
EDGE_GAP, WALL = 0.45, 1.65
OUTER = EDGE_GAP + WALL
SLIDE, LIFT = 1.0, 0.2
SKIRT = 0.3  # leave the spacer bearing on the motor
USB_FACE = 29.35
ROOF, RIB = 2.0, 0.7
CEILING = PCB_TOP + BOUNDS["C_BULK"][5] + 2.0
TOP = CEILING + ROOF
BORE_D, HEAD_D, SEAT = 3.7, 6.8, 15.0  # M3 screw, seat measured from motor
USB_PORTS = ("J_USB_A", "J_USB_B")
INDICATORS = ("D_PWR", "D_STATUS")
BUTTONS = ("SW_BOOT", "SW_RUN")


def box(x0, y0, z0, x1, y1, z1):
    return cq.Solid.makeBox(x1 - x0, y1 - y0, z1 - z0, cq.Vector(x0, y0, z0))


def cylinder(x, y, z0, z1, diameter):
    return cq.Solid.makeCylinder(diameter / 2, z1 - z0, cq.Vector(x, y, z0))


def profile(offset, z0, z1, rear=0):
    """The three tangent arcs in each quadrant of the release's rear-outline.ts."""
    path = cq.Workplane("XY", origin=(0, 0, z0)).moveTo(-16.5, 28 + offset)
    outer_radius, inner_radius = 2.5 + offset, 5.0 - offset
    dr, di = outer_radius / sqrt(2), inner_radius / sqrt(2)
    for side in range(4):

        def xy(x, y, quadrant=side):
            # Extend the two -Y corners so the cover can slide onto the USB noses.
            return ((x, y), (y, -x - rear), (-x, -y - rear), (-y, x))[quadrant]

        path = (
            path.lineTo(*xy(16.5, 28 + offset))
            .threePointArc(xy(16.5 + dr, 25.5 + dr), xy(19 + offset, 25.5))
            .lineTo(*xy(19 + offset, 24))
            .threePointArc(xy(24 - di, 24 - di), xy(24, 19 + offset))
            .lineTo(*xy(25.5, 19 + offset))
            .threePointArc(xy(25.5 + dr, 16.5 + dr), xy(28 + offset, 16.5))
        )
    return path.close().extrude(z1 - z0)


def center(name):
    x0, y0, _, x1, y1, _ = BOUNDS[name]
    return (x0 + x1) / 2, (y0 + y1) / 2


def usb_opening(name):
    x, _ = center(name)
    height = BOUNDS[name][5]
    z = PCB_TOP + (height - LIFT) / 2
    return (
        cq.Workplane("XZ", origin=(x, 32, z))
        .rect(9.94, height + 1 + LIFT)
        .extrude(5)
        .edges("|Y")
        .fillet(0.65)
        .val()
    )


def wire_exit():
    x0, y0, _, x1, _, _ = BOUNDS["J_MOTOR"]
    # The skirt drops over preinstalled leads. Leave the entire roof, its
    # internal ribs and a continuous band of wall above the terminal intact.
    slot = box(x0 - 1.75, y0 - 10, -1, x1 + 2, y0 + 3, CEILING - 1.6)
    return cq.Workplane(obj=slot).edges("|Y and >Z").fillet(1.2).val()


def build_tray():
    tray = profile(-0.1, 0, FLOOR).faces("<Z").edges().chamfer(0.35).val()
    tray = tray.cut(cylinder(0, 0, -1, FLOOR + 1, 24))
    for x, y in HOLES:
        tray = tray.fuse(cylinder(x, y, FLOOR - 0.1, PCB_BOTTOM, 8.7))
        tray = tray.cut(cylinder(x, y, -1, PCB_BOTTOM + 1, BORE_D))
        tray = tray.cut(cylinder(x, y, -1, 3.5, 6.6))
    # Trim the sleeves to follow the board scallops inside the full-height shell.
    return tray.intersect(profile(-0.1, -1, PCB_BOTTOM + 1).val()).clean()


def roof_grid():
    # Same diagonal 8 mm openings and 0.60 mm ribs as the NEMA17 2 mm grid.
    slab = profile(EDGE_GAP + 0.1, CEILING - RIB, CEILING + 0.1, SLIDE).val()
    holes = []
    for i in range(-5, 6):
        for j in range(-5, 6):
            x, y = 8.6 * i, 8.6 * j
            cutter = box(x - 4, y - 4, CEILING - 1, x + 4, y + 4, CEILING + 1)
            holes.append(cutter.rotate((0, 0, 0), (0, 0, 1), 45))
    return slab.cut(*holes)


def build_cover(grid):
    cover = profile(OUTER, SKIRT, TOP, SLIDE).faces(">Z").edges().chamfer(0.5).val()
    cover = cover.cut(profile(EDGE_GAP, 0, CEILING, SLIDE).val())
    if grid:
        cover = cover.fuse(roof_grid())
    # Flat landing just ahead of both mouths for the cable overmolds.
    cover = cover.cut(box(-32, USB_FACE, 0, 32, 32, TOP + 1))
    for x, y in HOLES:
        cover = cover.fuse(cylinder(x, y, PCB_TOP, PCB_TOP + 2.1, 6.2))
        cover = cover.fuse(cq.Solid.makeCone(3.1, 4.3, 1.2, cq.Vector(x, y, PCB_TOP + 2.0)))
        cover = cover.fuse(cylinder(x, y, PCB_TOP + 3.2, CEILING + 0.1, 8.6))
        cover = cover.cut(cylinder(x, y, PCB_TOP - 1, TOP + 1, BORE_D))
        cover = cover.cut(cylinder(x, y, SEAT, TOP + 1, HEAD_D))
        cover = cover.cut(cq.Solid.makeCone(HEAD_D / 2, HEAD_D / 2 + 0.6, 0.6,
                                             cq.Vector(x, y, TOP - 0.6)))
    for name in USB_PORTS:
        cover = cover.cut(usb_opening(name))
    cover = cover.cut(wire_exit())
    for name in INDICATORS + BUTTONS:
        cover = cover.cut(cylinder(*center(name), CEILING - RIB - 1, TOP + 1,
                                   2.6 if name in INDICATORS else 3.6))
    return cover.clean()


def component(name):
    x0, y0, z0, x1, y1, z1 = BOUNDS[name]
    if name == "C_BULK":  # round aluminum can in index.circuit.tsx
        return cylinder(*center(name), PCB_TOP + z0, PCB_TOP + z1, x1 - x0)
    return box(x0, y0, PCB_TOP + z0, x1, y1, PCB_TOP + z1)


def check(tray, cover, grid):
    def no_overlap(a, b, description):
        volume = a.intersect(b).Volume()
        if volume > 1e-5:
            raise ValueError(f"{description}: {volume:.4f} mm³ overlap")

    for part in (tray, cover):
        assert part.isValid() and len(part.Solids()) == 1
        no_overlap(part, profile(0, PCB_BOTTOM, PCB_TOP).val(), "PCB laminate")
    no_overlap(tray, cover, "spacer")
    # In the cover frame the board rises with a 1 mm offset away from USB,
    # slides toward the ports and rises the last 0.2 mm onto the feet.
    no_overlap(cover, profile(0, -1, PCB_TOP - LIFT, SLIDE).val(), "spacer and PCB slide")
    for name, (x0, y0, _, x1, y1, height) in BOUNDS.items():
        high = PCB_TOP + height - LIFT
        no_overlap(cover, box(x0, y0 - SLIDE, -1, x1, y1 - SLIDE, high), name + " drop")
        no_overlap(cover, box(x0, y0 - SLIDE, PCB_TOP - LIFT, x1, y1, high), name + " slide")
    case = cq.Compound.makeCompound([tray, cover])
    clearances = {name: case.distance(component(name)) for name in BOUNDS}
    closest = min(clearances, key=clearances.get)
    if clearances[closest] < 0.4:
        raise ValueError(f"Only {clearances[closest]:.3f} mm to {closest}")
    for name, x, y in BOARD["through_hole_pins_mm"]:
        no_overlap(tray, cylinder(x, y, PCB_BOTTOM - 3.5, PCB_BOTTOM, 2.4), name + " solder tail")
    for x, y in HOLES:
        no_overlap(case, cylinder(x, y, -1, TOP + 1, BORE_D - 0.02), "screw shank")
        no_overlap(cover, cylinder(x, y, SEAT, TOP + 1, HEAD_D - 0.02), "head and tool")
        no_overlap(tray, cylinder(x, y, -1, 3.0, 5.5), "reference motor screw head")
    for name in USB_PORTS:
        x, _ = center(name)
        # Check the lip setback and the plug nose from the mouth to the landing.
        mouth = BOUNDS[name][4]
        assert 0 <= USB_FACE - mouth <= 0.45
        no_overlap(case, box(x - 4.2, mouth, PCB_TOP + 0.3,
                             x + 4.2, USB_FACE + 1, PCB_TOP + 3.1), name + " plug nose")
        y = USB_FACE + 0.01
        z = PCB_TOP + 1.73
        no_overlap(case, box(x - 6.35, y, z - 3.9, x + 6.35, y + 20, z + 3.9), name + " plug")
    x0, y0, _, x1, y1, height = BOUNDS["J_MOTOR"]
    # The user opens the clamps before fitting the shell. Check the space
    # over the unpressed tabs and sweep the leads through the drop and slide.
    no_overlap(case, box(x0, y0, PCB_TOP + height, x1, y1, CEILING - RIB - 0.01),
               "terminal headroom")
    no_overlap(cover, box(x0, y0 - 20 - SLIDE, -1, x1, y0 + 1, PCB_TOP + height + 3),
               "prewired terminal installation")
    # A sideways slot must never open through the 2 mm roof over the clamp.
    roof = box(x0 - 1.75, -28 - OUTER - SLIDE + 0.51, CEILING, x1 + 2, y1 + 1.75, TOP)
    if roof.cut(cover).Volume() > 1e-5:
        raise ValueError("Missing roof above motor terminal")
    for name in INDICATORS + BUTTONS:
        no_overlap(
            cover, cylinder(*center(name), PCB_TOP + BOUNDS[name][5], TOP + 1, 2), name + " access"
        )
    print(f"{len(BOUNDS)} component envelopes, closest {closest}: {clearances[closest]:.2f} mm")
    print(
        f"Motor face to roof {TOP:.1f} mm; clearance over C_BULK {CEILING - (RIB if grid else 0) - PCB_TOP - BOUNDS['C_BULK'][5]:.1f} mm"
    )


def export_part(name, solid):
    path = HERE / "models" / f"{PREFIX}-{name}"
    for ext in (".step", ".stl"):
        cq.exporters.export(solid, str(path.with_suffix(ext)), tolerance=0.025, angularTolerance=0.12)
    mesh = trimesh.load_mesh(path.with_suffix(".stl"))
    assert mesh.is_volume and mesh.body_count == 1, name
    return mesh


def export_print_plate(tray, cover):
    plate = trimesh.Scene()
    for mesh, name, x in ((tray, "tray", 50), (cover, "cover", 120)):
        if name == "cover":
            mesh.apply_transform(trimesh.transformations.rotation_matrix(pi, [1, 0, 0]))
        mesh.apply_translation([x, 85, -mesh.bounds[0, 2]])
        mesh.units = "mm"
        plate.add_geometry(mesh, node_name=name, geom_name=name)
    plate.export(HERE / "models" / f"{PREFIX}-print-plate.3mf")


if __name__ == "__main__":
    (HERE / "models").mkdir(exist_ok=True)
    tray = build_tray()
    plain = build_cover(grid=False)
    check(tray, plain, grid=False)
    spacer_mesh = export_part("spacer", tray)
    cover_mesh = export_part("plain", plain)
    export_print_plate(spacer_mesh, cover_mesh)
    grid = build_cover(grid=True)
    check(tray, grid, grid=True)
    export_part("grid", grid)
