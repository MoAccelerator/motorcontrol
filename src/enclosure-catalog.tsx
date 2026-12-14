export type EnclosurePart = {
  id: "top" | "bottom" | "plain" | "grid" | "plain-2mm" | "grid-2mm"
    | "top-clearance" | "bottom-20mm" | "bottom-20.15mm" | "gauge";
  title: string;
  stl: string;
  step?: string;
  notes: string;
  height_mm: number;
  footprint_mm?: readonly [number, number];
};
export type EnclosureCatalog<Pitch extends number | readonly [number, number] = number> = {
  revision: string;
  status: string;
  board_revision: string;
  footprint_mm: readonly [number, number];
  mounting_pitch_mm: Pitch;
  print_plate?: string;
  assembly_step?: string;
  additional_print_plates?: readonly { title: string; file: string }[];
  parts: readonly EnclosurePart[];
  sha256: Record<string, string>;
};

export const nema14EnclosureCatalog: EnclosureCatalog = {
  revision: "r5",
  status: "Fit-test draft. Physical fit unverified.",
  board_revision: "2.0.0-dev.11",
  footprint_mm: [35.2, 35.2],
  mounting_pitch_mm: 26,
  parts: [
    {
      id: "top",
      title: "Flat top cover with USB-C braces and WAGO access",
      stl: "tscircuit-nema14-wago-top-r5.stl",
      step: "tscircuit-nema14-wago-top-r5.step",
      notes: "Two flush USB-C plug collars, an open WAGO service bay, and four equal-depth Ø6.4 mm screw pockets.",
      footprint_mm: [38.25, 38.25],
      height_mm: 13.55,
    },
    {
      id: "bottom",
      title: "Bottom housing with WAGO pin relief",
      stl: "tscircuit-nema14-wago-bottom-r2.stl",
      step: "tscircuit-nema14-wago-bottom-r2.step",
      notes: "3.5 mm deep WAGO pin pocket, Ø22.6 mm center opening and four Ø6.2 mm bolt holes.",
      height_mm: 5.8,
    },
  ],
  sha256: {
    "tscircuit-nema14-wago-top-r5.stl":
      "3950c5d4227e44804184e94f950704d8606c70066107f683888878314438802e",
    "tscircuit-nema14-wago-top-r5.step":
      "03d5baff10a21c012a499a93d5640c7e734364ec5212f56bac673b013d8d7d62",
    "tscircuit-nema14-wago-bottom-r2.stl":
      "a61e4fd7f3ef5ec6872272e5f3ea574f24e3ee1ea56e8f4b2e931b54b140b04e",
    "tscircuit-nema14-wago-bottom-r2.step":
      "b614225fbcb16744b877e7127d93c58fa728f5d8ecd4a517f19d880e5160751f",
  },
};

// Exports from mechanical/nema17-flat-top-enclosure/build-cad.py (CadQuery).
export const nema17SingleShellCatalog: EnclosureCatalog = {
  revision: "r5",
  status: "Fit-test draft. Physical fit unverified.",
  board_revision: "1.0.58",
  footprint_mm: [45.3, 46.32],
  mounting_pitch_mm: 31,
  assembly_step: "tscircuit-nema17-single-shell-assembly-r5.step",
  parts: [
    {
      id: "top",
      title: "Cover with enclosed USB-C openings",
      stl: "tscircuit-nema17-single-shell-cover-r5.stl",
      step: "tscircuit-nema17-single-shell-cover-r5.step",
      notes: "The four M3 pockets have chamfered openings. Their flat seats sit 10.6 mm above the motor face for 45 mm bolts. Each indicator has a Ø3 mm side hole and a Ø1.5 mm top hole. Print with the flat outer face down.",
      height_mm: 14.15,
    },
    {
      id: "bottom",
      title: "Low motor-side spacer",
      stl: "tscircuit-nema17-single-shell-tray-r3.stl",
      step: "tscircuit-nema17-single-shell-tray-r3.step",
      notes: "The four sleeves support the underside of the PCB. Fits the r4 and r5 covers. Print with the motor face down.",
      footprint_mm: [42.3, 42.32],
      height_mm: 3.4,
    },
  ],
  sha256: {
    "tscircuit-nema17-single-shell-assembly-r5.step":
      "79d40c787b00158bd6842f146bdd35d24fd70745922e14ebaa6136be0247287e",
    "tscircuit-nema17-single-shell-cover-r5.step":
      "8404c0408c960723581caaa853bc36f6367b13d951e70c22c307ed6387e22d22",
    "tscircuit-nema17-single-shell-cover-r5.stl":
      "3d357a910a1d7a07aff4e54ab6e860ae319ca19de256adb93c3b688eed18c754",
    "tscircuit-nema17-single-shell-tray-r3.step":
      "e1dacb5cfcc4d180d911430609f039db74b15b1f531734609f46874ad8ca58d1",
    "tscircuit-nema17-single-shell-tray-r3.stl":
      "129372d442c9592d9a75687f94c1b310e1f7516c1fee4ae407b0bb5a90c71f94",
  },
};

export const nema17ThinRoofCatalog: EnclosureCatalog = {
  revision: "r2",
  status: "Fit-test draft. Physical fit unverified.",
  board_revision: "1.0.58",
  footprint_mm: [42, 42],
  mounting_pitch_mm: 31,
  parts: [
    {
      id: "plain",
      title: "Plain cover with 0.54 mm roof",
      stl: "NEMA17-PCB-chamfer-0.54mm-roof-plain.stl",
      notes: "Smooth underside.",
      height_mm: 9.3,
    },
    {
      id: "grid",
      title: "Grid-reinforced cover with 0.54 mm roof",
      stl: "NEMA17-PCB-chamfer-0.54mm-roof-grid.stl",
      notes: "Diagonal ribs are 0.60 mm wide and 2.16 mm deep, with 8 mm square openings.",
      height_mm: 9.3,
    },
    {
      id: "plain-2mm",
      title: "Plain cover with 2 mm roof",
      stl: "NEMA17-PCB-chamfer-2.00mm-roof-plain.stl",
      notes: "Smooth underside.",
      height_mm: 9.3,
    },
    {
      id: "grid-2mm",
      title: "Grid-reinforced cover with 2 mm roof",
      stl: "NEMA17-PCB-chamfer-2.00mm-roof-grid.stl",
      notes: "Diagonal ribs are 0.60 mm wide and 0.70 mm deep, with 8 mm square openings.",
      height_mm: 9.3,
    },
  ],
  sha256: {
    "NEMA17-PCB-chamfer-0.54mm-roof-plain.stl":
      "99938ba5f92fd8e77912ac8d7dc52e7fc86c2aba19ffddb2cd41023787a690af",
    "NEMA17-PCB-chamfer-0.54mm-roof-grid.stl":
      "89b9e5c94df11c803225e5bbc50f5b671041cb7cde2f837f469b406b06adc7ba",
    "NEMA17-PCB-chamfer-2.00mm-roof-plain.stl":
      "cc57591d6e35b212cc840678fa0ce4b6bc610d74269fb93d87133775ed8f585b",
    "NEMA17-PCB-chamfer-2.00mm-roof-grid.stl":
      "42ed0e59f9ba5cebd8d53511c0392163e6379e53b9d14b582795de926b11ff15",
  },
};

export const nema23EnclosureCatalog: EnclosureCatalog<readonly [number, number]> = {
  revision: "r2",
  status: "Fit-test draft. Physical fit unverified.",
  board_revision: "1.4.27",
  footprint_mm: [60.2, 60.2],
  mounting_pitch_mm: [50, 32],
  print_plate: "tscircuit-nema23-wago-print-plate-r2.3mf",
  parts: [
    {
      id: "top",
      title: "Flat cover",
      stl: "tscircuit-nema23-wago-cover-r2.stl",
      step: "tscircuit-nema23-wago-cover-r2.step",
      notes: "Open spring-clamp bay, two USB-C openings and recessed M3 screw seats. Print with the flat outer face down.",
      height_mm: 17.3,
    },
    {
      id: "bottom",
      title: "Motor-side tray",
      stl: "tscircuit-nema23-wago-tray-r1.stl",
      step: "tscircuit-nema23-wago-tray-r1.step",
      notes: "Supports the PCB 8 mm above the motor, with space for solder tails and a Ø24 mm center opening. Print with the motor face down.",
      height_mm: 9.5,
    },
  ],
  sha256: {
    "tscircuit-nema23-wago-cover-r2.stl":
      "f30ced0607fa390150cab559cd6d6ab913512c5bb8e378dd7d8ee571772202ac",
    "tscircuit-nema23-wago-cover-r2.step":
      "6f5de8f4bdd8ba1b9551b7f1538119207978874cb985420ba524de497593bd20",
    "tscircuit-nema23-wago-tray-r1.stl":
      "d94f34e833e2bd064a55481f3df7c094bc84efc194300ac4f0d1670a957ef087",
    "tscircuit-nema23-wago-tray-r1.step":
      "61406320e76bb4ec8840bb4f8c7c78f5d2a8ddcfef2df2f264091a26ee5e9fa5",
    "tscircuit-nema23-wago-print-plate-r2.3mf":
      "b1e4d6802eb03354716ef0347599c969a02cd455e456da13c34032d1c0d8e14e",
  },
};

export const nema8EnclosureCatalog: EnclosureCatalog = {
  revision: "r7",
  status: "Fit-test draft. Physical fit unverified.",
  board_revision: "1.0.62",
  footprint_mm: [23, 23],
  mounting_pitch_mm: 15.4,
  print_plate: "nema8-print-plate-r7.3mf",
  additional_print_plates: [
    {
      title: "Cover and 20.00 mm carrier",
      file: "nema8-print-plate-20.00mm-r7.3mf",
    },
    {
      title: "Cover and 20.15 mm carrier",
      file: "nema8-print-plate-20.15mm-r7.3mf",
    },
  ],
  assembly_step: "nema8-enclosure-assembly-r7.step",
  parts: [
    {
      id: "top",
      title: "Flat cover · flush USB mouths",
      stl: "nema8-cover-r7.stl",
      step: "nema8-cover-r7.step",
      notes: "Solid roof over the RGB LED. Check that your actual USB plugs seat fully.",
      height_mm: 11.51,
    },
    {
      id: "top-clearance",
      title: "Flat cover · extra USB clearance",
      stl: "nema8-cover-clearance-r7.stl",
      step: "nema8-cover-clearance-r7.step",
      notes: "Same flat outline, 0.66 mm lower. USB shells project 0.66 mm above the face.",
      height_mm: 10.85,
    },
    {
      id: "bottom",
      title: "Carrier · 20.30 mm motor",
      stl: "nema8-carrier-r7.stl",
      step: "nema8-carrier-r7.step",
      notes: "Measure the motor across the two grip faces. Nominal 0.12 mm deflection per side.",
      height_mm: 11.3,
    },
    {
      id: "bottom-20mm",
      title: "Carrier · 20.00 mm motor",
      stl: "nema8-carrier-20.00mm-r7.stl",
      step: "nema8-carrier-20.00mm-r7.step",
      notes: "For a measured 20.00 mm rear housing. Uses the same cover and screws.",
      height_mm: 11.3,
    },
    {
      id: "bottom-20.15mm",
      title: "Carrier · 20.15 mm motor",
      stl: "nema8-carrier-20.15mm-r7.stl",
      step: "nema8-carrier-20.15mm-r7.step",
      notes: "For a measured 20.15 mm rear housing. Uses the same cover and screws.",
      height_mm: 11.3,
    },
    {
      id: "gauge",
      title: "USB and insert fit gauge",
      stl: "nema8-fit-coupon-r7.stl",
      step: "nema8-fit-coupon-r7.step",
      notes: "Check both USB plugs on the unpowered board before printing the lid. Includes four insert and screw pilot sizes.",
      height_mm: 7.46,
      footprint_mm: [19.6, 21.349746],
    },
  ],
  sha256: {
    "nema8-carrier-20.00mm-r7.step": "1f10d0ff37a1fb3f7d98c27ccb65396c8da7b64dedf4dab579da281836d8c83c",
    "nema8-carrier-20.00mm-r7.stl": "ab91ce6b3bfbae70371fee9bd8e7437c99e92effd6f68d8edb53dbca64ce432c",
    "nema8-carrier-20.15mm-r7.step": "6a4449dcc9a3984e21fc9d935dae32636bced6fd13cf4cc00cf22e3966c93000",
    "nema8-carrier-20.15mm-r7.stl": "17e7dedaaf90c983cdd94e73f6dfd176a49aa42821c600931cebd7646ba8c976",
    "nema8-carrier-r7.step": "2729f28b08a23b1cf00a7ec6585f856e264074a733bdec2bf6222b0aab0ee22c",
    "nema8-carrier-r7.stl": "64913d8f2d4bb4b4965a40f35777f055ac7035d90565fd29e7650655d8f24a34",
    "nema8-cover-clearance-r7.step": "068a31849adc507071a421288eb4e79ab34fafbaed0237f972d0f838cb557de2",
    "nema8-cover-clearance-r7.stl": "1d0b07823292794bf79498895c48cbdd2ec4e55b0ddb2a15e642bc1c052a43bd",
    "nema8-cover-r7.step": "bb725343b87a87fadd066d8f49fb04ccad3b551a8a20de36e991a266151b122f",
    "nema8-cover-r7.stl": "69894ba3fcc24c57ce0c8307b28b2473e9436719d718c1ca2f9cd5601da34d00",
    "nema8-enclosure-assembly-r7.step": "0fc1dde409ae25ee905c1aa1de66b8700cec48e58018342e8ec094abeb88c08f",
    "nema8-fit-coupon-r7.step": "8175b44ffbe8ca8fe504507ad0929282dcbc908b76d24e1d51f31579c2d8b44f",
    "nema8-fit-coupon-r7.stl": "48d73e87162c78c4424dfc4277904647cecab2bcdfa5902dd623d41de2a6a8f0",
    "nema8-print-plate-20.00mm-r7.3mf": "e25deba15fbb75ed29aaed13ed197eede710b93a63b97d22f4feff009e43fc74",
    "nema8-print-plate-20.15mm-r7.3mf": "b8fec5595305d9348cf3048aef711c1d4c1ffc2575a860689dc994596de8c0e5",
    "nema8-print-plate-r7.3mf": "966421922abdfa078eea11bd8b7d4bf604dff7f5ecebf78520981d0bec086a1e",
  },
};

export const enclosureCatalogs = {
  "nema8-enclosure": nema8EnclosureCatalog,
  "nema17-single-shell": nema17SingleShellCatalog,
  "nema17-thin-roof": nema17ThinRoofCatalog,
  "nema14-enclosure": nema14EnclosureCatalog,
  "nema23-enclosure": nema23EnclosureCatalog,
};
