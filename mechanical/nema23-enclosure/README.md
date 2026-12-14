# NEMA23 rear enclosure · Rev S controller

Use this enclosure for the [v1.5.0 WAGO-style PCB](https://tscircuit.com/imrishabh18/nema-23-stepper-controller-wago?version=1.5.0#pcb)
with the **WJ250B 3.5 mm pitch** motor terminal. The earlier Rev N board with
the 2.54 mm KF208RA uses the [R2 cover and R1 tray](../../dist/assets/nema23-enclosure/)
and [their original assembly instructions](https://github.com/tscircuit/motorcontrol/tree/73542393b2bdec1e0e8772adab5c13cb0a07c525/mechanical/nema23-enclosure).

![Rev S enclosure showing the spring clamp bay, two USB-C openings, assembly order, populated board and ribbed roof](../../docs/nema23-enclosure/rev-s.webp)

## Choose a cover

The [3MF print plate](../../dist/assets/nema23-rev-s/tscircuit-nema23-rev-s-print-plate.3mf)
pairs the plain cover with the inset spacer. The [individual STEP and STL files](../../dist/assets/nema23-rev-s/)
use assembly coordinates. Print one cover flat roof down and the spacer motor face down.

| Cover | Roof | Clearance above the modeled capacitor |
| --- | --- | --- |
| Plain | 2 mm smooth | 2.0 mm |
| Grid | 2 mm with 0.60 mm wide, 0.70 mm deep diagonal ribs and 8 mm square openings | At least 1.3 mm |

Both use the full USB surround and inset spacer of the [NEMA17 single shell](../nema17-flat-top-enclosure/)
and the [2 mm roof options](https://github.com/tscircuit/motorcontrol/pull/80).
The NEMA23 shell follows the scalloped 56 × 56 mm board. It measures
**60.2 × 60.45 × 30.1 mm** assembled, measured from the motor rear face.
The Ø10 mm NJCON 2210631013R00 has a 16.5 mm height envelope in the published
3D model. The roof accommodates that height, including over the grid.

## Assemble and check the first print

1. With USB at the top, verify **50 mm horizontal × 32 mm vertical** M3 rear
   screw spacing. The spacer has Ø6.6 × 3.5 mm underside reliefs for a dry fit
   over existing heads and a Ø24 mm center opening. Check the rear shaft and
   screw seating against the [reference motor](https://github.com/tscircuit/modelprinter/blob/v0.0.36/tests/nema23-rear-profile.test.ts).
2. Place the unplugged PCB on the four sleeves, terminal toward the motor
   leads. The PCB underside sits 8 mm above the motor. Check the solder tails
   against the 1.6 mm spacer floor.
3. Offset the cover **1 mm toward USB** and lower it over the board until
   the receptacles line up with the openings. Hold the feet about 0.2 mm
   above the PCB, slide the cover back toward the terminal, then seat it.
   Check both cables seat fully. The flat landing is 0.39 mm ahead of the
   socket mouths. The two 9.94 × 4.51 mm openings include the assembly lift.
4. Fit replacement screws through the cover, PCB and spacer. Each Ø3.7 mm
   bore has a Ø6.8 mm head pocket with a 0.6 mm entry chamfer. Head seats
   are 15 mm above the motor face. Measure the original seating depth and
   engagement to select the screw length. Verify the stack clamps before
   the screws bottom out.
5. Check access to the four [WJ250B](https://www.lcsc.com/product-detail/C8455.html)
   tabs and angled wire entries through the 19.25 mm wide open bay. Its
   sides clear both the model and the footprint outline, which differ by
   0.25 mm in X. Check BOOT, RUN and both LEDs through the roof openings.

This is a fit-test design. The CAD checks cover 149 component envelopes, the
drop and slide, solder tails, fasteners, terminal access and 12.7 × 7.8 mm
cable overmolds. The smallest seated clearance is 0.44 mm at the USB opening.
Physical fit, cable seating, an added heatsink and operating temperature need
a hardware check. The optional bottom encoder is unpopulated.

## Rebuild

Use Python 3.12 from this directory. The builder uses the checked-in
`board-v1.5.0.json` and writes validated exports to `models/`.

```sh
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
.venv/bin/python build-cad.py
```

To regenerate the input from the pinned release, run in an empty temporary
directory with tsci 0.0.3323 (CLI 0.1.2500) and a copy of `extract-board.py`.
The preparation step expresses four rectangular JSCAD boxes as cuboids for
the GLB exporter. The original circuit supplies the file hash, placements and
hole coordinates.

```sh
curl -fsSL 'https://api.tscircuit.com/package_files/download?package_file_id=3326c8bb-4c96-497c-b8cd-342e5a9a976c' -o board.circuit.json
python3 extract-board.py --prepare board.circuit.json > models.circuit.json
tsci export models.circuit.json -f glb -o board.glb
python3 extract-board.py board.circuit.json board.glb > board-v1.5.0.json
```

The release supplies 143 fitted meshes. For the two USB-C receptacles the
extractor locates each mouth 2.60 mm beyond the forward stake centers using
the [GCT USB4105 drawing](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/5492/USB4105.pdf).
It uses footprint envelopes for the comparator and both ESD arrays and a
2.5 × 2.5 × 1.5 mm allowance for the ferrite. The illustration colors the
terminal for visibility and simplifies the unmeshed components.
