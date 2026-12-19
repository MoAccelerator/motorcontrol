# NEMA17 Variant 2

One 42 × 42 × 10.2 mm cover for the [CH32X035 / SS8812T board v0.6.3](https://tscircuit.com/seveibar/nema17-usb-stepper?version=0.6.3#pcb).
[STL and STEP](../../dist/assets/nema17-variant-2/) are both oriented with the flat 2 mm roof on the bed. No spacer is included.

## Fit

Lower the cover straight onto the unplugged PCB with the two USB openings aligned.
The four Ø5.1 mm feet land on the mounting pads at 31 mm pitch. The Ø3.6 mm
bores and Ø6.6 mm counterbores take M3 screws. The head seats remain 5.6 mm
above the PCB. Check bolt length against the actual motor and board stack.

The 1.4 mm wall stops 0.25 mm above the board. The corners use an 8.9 mm radius.
The USB slots are 9.8 × 3.7 mm on 13 mm centers. The PH opening is 12.9 × 6.05 mm.
The wall steps down beside the header to clear R_ISEN_A. Other local cuts
clear BZ1 and D_MOTOR_TVS, including a shallow step for solder. An inside
recess leaves a continuous outer wall by C_VM1 and C_VM2. The roof over
the status LED is solid. Use translucent material for visibility.

The CAD checks a straight installation with a 0.35 mm margin around 57 component
boxes from the board GLB and one capacitor envelope. The GLB omits C_MOTOR_BULK.
[JLCPCB C19271225](https://jlcpcb.com/partdetail/RS-VT1V101MCRE54/C19271225)
lists a 5.4 mm package and 7.7 mm maximum seated height. The check reserves the
full 9.34 × 7.1 mm courtyard to 7.7 mm, leaving 0.5 mm under the roof.

## Print and verify

The counterbores use two 0.2 mm bridge steps. A support-free Bambu Studio
slice for a P2S with a 0.6 mm nozzle, PC, 0.18 mm layers and a 0.30 mm first
layer showed the two bridge directions and the low rim. Check these layers
if changing profiles. On the first print, check that all four feet seat
without rocking, that both cables and the motor plug fully engage and that
the buzzer and edge components clear. Physical fit remains unverified.

## Rebuild from the repository root

Use Python 3.12 with the existing enclosure dependencies and a graph library
for the STL connectivity check.

```sh
python3 -m venv .venv-enclosure
.venv-enclosure/bin/pip install -r mechanical/nema17-flat-top-enclosure/requirements.txt networkx
.venv-enclosure/bin/python mechanical/nema17-variant-2/build-cad.py
```

Update the hashes in `src/enclosure-catalog.tsx` after exporting (STEP includes
a timestamp). Run `npm run build:assets` and `python3 -m unittest discover -s tests`.

To refresh the component boxes, use v0.6.3 `dist/index/circuit.json`
(SHA-256 `572cf7b70817c82c8dc5092b8104d8505c9324011f6f3311432044bda2ebf912`).
Run `tsci export board.circuit.json -f glb`, then run the
[envelope extractor](../nema17-flat-top-enclosure/extract-envelopes.py)
on the resulting GLB. The checked-in JSON is sorted by reference, one box per
line. Its Z origin is the board mid-plane, 0.8 mm below the component face.
