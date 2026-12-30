# SpinDex Carrier Board

One board for the whole sensor: the M5Stack StampS3 is soldered flat onto it, and the IR LED, IR receiver and comparator sit on the board itself. It replaces the bought FC-51 module and the jumper wires.

![Carrier board, top and underside](carrier-board.png)

KiCad 10, 2 layers, 1.6 mm, 65.4 x 35.2 mm. ERC, DRC and schematic parity are all clean. **It has not been built yet**, so order a small batch first.

## It needs its own enclosure base

Print `3d-files/spindex_bottom_pcb.stl` instead of `spindex_bottom.stl`. The lid and spacer are unchanged.

| The board in its base | USB-C opening |
|---|---|
| ![Carrier board in the base](../../3d-files/spindex_bottom_pcb_board.png) | ![USB-C opening](../../3d-files/spindex_bottom_pcb_usb.png) |

| Where | `spindex_bottom.stl` | `spindex_bottom_pcb.stl` |
|---|---|---|
| Between the cradle's rails | 18.0 mm | 20.8 mm, for the 20.4 mm board |
| USB-C opening | for a StampS3 lying directly on the cradle | same shape, 1.7 mm higher |
| Screw post | upright, at 15 degrees to the board | square to the board, with a shoulder that carries it. Same 3.0 mm hole, about 8 mm deep |

The board follows the 15 degree slope of the cradle, and its rectangular cutout fits over the wall that stops the StampS3 sliding back. In the 3D models the board clears the base by at least 0.2 mm and the lid by 0.5 mm. **The base has not been printed yet.**

## Circuit

- **Power:** from the StampS3's own USB-C port and 3.3 V regulator.
- **IR LED (D1):** R1 (100R) sets about 20 mA.
- **IR receiver (Q1):** a phototransistor with a daylight-blocking black lens, R2 (47k) as its load. `PHOTO` drops when a bright bar reflects light. C3 (10 nF) filters noise, with a delay of about 0.5 ms against bars that last tens of milliseconds.
- **Comparator (U2, LM393):** compares `PHOTO` with the threshold from RV1. R7 (12k) keeps the threshold below about 1.7 V, inside the LM393's input range at 3.3 V. R8 (4.7M) adds about 30 mV of hysteresis, so a slow edge isn't counted twice. C4 (100 pF) makes that hysteresis act at once.
- **Output:** to `G1`, high on dark and low on bright. Same pin and polarity as the FC-51, so the firmware is unchanged.
- **Raw signal:** `PHOTO` also goes to `G2` (an analogue input) through R9 (1k). The firmware doesn't use it yet. It allows a signal-strength reading later.
- **Test pads:** `3V3`, `GND`, `PHOTO` and `VREF` on the top side.
- **Status LED (D2):** lit while a bright bar is seen. Only visible with the lid off.

`EN` and `G0` are left open. The wired version never had external pull-ups on them either.

## Layout

- All SMD parts except RV1 are on top. RV1 is on the underside, so it can be turned through the hole in the enclosure floor.
- No copper, tracks or vias under the module's antenna (rule area `ANTENNA`). Power, ground and `G1` pass beside it.
- Ground pour on both layers with stitching vias, thermal reliefs on the hand-soldered pads, teardrops on pads and vias.

## Assembly

1. SMD parts on top, then RV1 on the underside.
2. StampS3: line up the pads, tack two corners, then solder the rest. Only `G1`, `G2`, `GND` and `3V3` are connected, the others just hold it. Then check with a meter for bridges between `3V3` and `G46`, and between `G1` and `G2`. A bridge to `G46` can stop the boot button from working.
3. D1 and Q1 go in from the **underside**, on long leads. Form the leads so the bodies sit in the two 5 mm holes in the enclosure floor, about 3 to 4 mm further out than the pads. Trim the joints on top to 1.5 mm or less, the lid is close.
4. Put the board in the base: USB end first, with the other end lifted, then lower it over the wall and the post. Fasten it with a screw that fits the 3.0 mm hole, at most 8 mm into the post, and a washer of 9 mm or more. The hole in the board is 6.8 mm, so a normal M3 washer is too small.
5. Set RV1: measure `VREF` and `PHOTO` against `GND`. Put `VREF` halfway between the `PHOTO` readings over a dark and a bright bar. The turning direction may be opposite to the FC-51.

**Polarity:** the pads are marked. D1: `A` is the long lead, `K` the flat side. Q1: `C` is the collector, normally the short lead on the flat side. Check that against the datasheet of the part you buy.

## Bill of materials

| Ref | Part | Package |
|---|---|---|
| U1 | M5Stack StampS3 (S007, without pin headers) | castellated |
| U2 | LM393 | SOIC-8 |
| D1 | Everlight IR333-A, 940 nm | 5 mm, through-hole |
| Q1 | Everlight PT334-6B | 5 mm, through-hole |
| RV1 | Bourns TC33X-2-103E, 10k | SMD |
| D2 | Yellow-green LED, about 2 V | 0805 |
| R1 | 100R | 0805 |
| R2 | 47k | 0805 |
| R3, R9 | 1k | 0805 |
| R4 | 10k | 0805 |
| R7 | 12k | 0805 |
| R8 | 4.7M | 0805 |
| C1 | 10 uF, 10 V or more | 0805 |
| C2 | 100 nF | 0805 |
| C3 | 10 nF | 0805 |
| C4 | 100 pF, C0G | 0805 |

LCSC numbers are in the schematic and in `fabrication/carrier-board-bom.csv`.

## Not verified yet

- Detection range and threshold on a real platter. On the first board, measure `PHOTO` over a bright bar: it should fall below about 1 V. If a dark bar also pulls it that low, lower R2 (and R8 with it, about 100 times R2).
- Bluetooth range with the module on this board.

## Files

- `carrier-board.kicad_pro`, `.kicad_sch`, `.kicad_pcb`: the project
- `spindex.kicad_sym`, `spindex.pretty`, `spindex.3dshapes`: its own symbols, footprints and 3D models
- The StampS3 pad positions and 3D model come from [M5Stack's M5_Hardware](https://github.com/m5stack/M5_Hardware) (MIT)

## Ordering from JLCPCB

Everything is in `fabrication/`:

| File | Use |
|---|---|
| `carrier-board-gerbers.zip` | Upload as the board. 2 layers, 1.6 mm, defaults otherwise |
| `carrier-board-jlcpcb-bom.csv` | PCB Assembly, BOM file |
| `carrier-board-jlcpcb-cpl.csv` | PCB Assembly, CPL (placement) file |
| `carrier-board-bom.csv` | Full parts list, including what is soldered by hand |
| `carrier-board-schematic.pdf` | Schematic |

Choose assembly of the **top side** only. JLCPCB then fits the 0805 parts and U2. U1, RV1, D1 and Q1 are soldered by hand and have to be bought separately.

Before paying, look at JLCPCB's placement preview: U2's dot must be at the corner marked with the small triangle, and D2's cathode at the closed end of its outline (towards the middle of the board). Their part rotations don't always match KiCad's.

To make the Gerbers again after a change, from this folder:

```sh
kicad-cli pcb export gerbers -o fab/ -l F.Cu,B.Cu,F.Mask,B.Mask,F.Paste,B.Paste,F.SilkS,B.SilkS,Edge.Cuts carrier-board.kicad_pcb
kicad-cli pcb export drill --excellon-separate-th -o fab/ carrier-board.kicad_pcb
```
