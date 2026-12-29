# SpinDex Carrier Board

One board for the whole sensor: the M5Stack StampS3 is soldered flat onto it, and the IR LED, IR receiver and comparator sit on the board itself. It replaces the bought FC-51 module and the jumper wires.

![Carrier board, top and underside](carrier-board.png)

KiCad 10, 2 layers, 1.6 mm, 65.4 x 35.2 mm. ERC, DRC and schematic parity are all clean. **It has not been built yet**, so order a small batch first.

## It does not fit the current enclosure base yet

The board follows the 15 degree slope of the existing StampS3 cradle, and uses the existing sensor holes, trimmer hole and screw post. Two things in `3d-files/spindex_bottom.stl` need changing before it goes in:

| Where | Now | Needed |
|---|---|---|
| Cradle between the two rails | 18.0 mm wide | at least 20.8 mm (the board is 20.4 mm there, so the solder pads stay reachable) |
| USB-C opening | sized for a StampS3 lying directly on the cradle | about 1.7 mm higher (board thickness plus solder) |

Checked against the STLs, everything else clears, including the lid. The post meets the board at 15 degrees, so the screw needs a small wedge-shaped washer.

## Circuit

- **Power:** from the StampS3's own USB-C port and 3.3 V regulator.
- **IR LED (D1):** R1 (100R) sets about 20 mA.
- **IR receiver (Q1):** a phototransistor with a daylight-blocking black lens, R2 (10k) as its load. `PHOTO` drops when a bright bar reflects light.
- **Comparator (U2, LM393):** compares `PHOTO` with the threshold from RV1. R7 keeps the threshold below 1.65 V, inside the LM393's input range at 3.3 V. R8 (1M) adds about 30 mV of hysteresis, so a slow edge isn't counted twice.
- **Output:** to `G1`, high on dark and low on bright. Same pin and polarity as the FC-51, so the firmware is unchanged.
- **Status LED (D2):** lit while a bright bar is seen. Only visible with the lid off.

`EN` and `G0` are left open. The wired version never had external pull-ups on them either.

## Layout

- All SMD parts except RV1 are on top. RV1 is on the underside, so it can be turned through the hole in the enclosure floor.
- No copper, tracks or vias under the module's antenna (rule area `ANTENNA`). Power, ground and `G1` pass beside it.
- Ground pour on both layers with stitching vias, thermal reliefs on the hand-soldered pads, teardrops on pads and vias.

## Assembly

1. SMD parts on top, then RV1 on the underside.
2. StampS3: line up the pads, tack two corners, then solder the rest. Only `G1`, `GND` and `3V3` are connected, the others just hold it.
3. D1 and Q1 go in from the **underside**, on long leads. Form the leads so the bodies sit in the two 5 mm holes in the enclosure floor, about 3 to 4 mm further out than the pads. Trim the joints on top to 1.5 mm or less, the lid is close.

**Polarity:** the pads are marked. D1: `A` is the long lead, `K` the flat side. Q1: `C` is the collector, normally the short lead on the flat side. Check that against the datasheet of the part you buy.

## Bill of materials

| Ref | Part | Package |
|---|---|---|
| U1 | M5Stack StampS3 (S007, without pin headers) | castellated |
| U2 | LM393 | SOIC-8 |
| D1 | Everlight IR333-A, 940 nm | 5 mm, through-hole |
| Q1 | Everlight PT334-6B | 5 mm, through-hole |
| RV1 | Bourns TC33X-2-103E, 10k | SMD |
| D2 | Green LED | 0805 |
| R1 | 100R | 0805 |
| R2, R4, R7 | 10k | 0805 |
| R3 | 1k | 0805 |
| R8 | 1M | 0805 |
| C1 | 10 uF, 10 V or more | 0805 |
| C2 | 100 nF | 0805 |

## Not verified yet

- Detection range and threshold on a real platter. R1 and R2 are the parts to change if the signal is too weak or too strong.
- Bluetooth range with the module on this board.

## Files

- `carrier-board.kicad_pro`, `.kicad_sch`, `.kicad_pcb`: the project
- `spindex.kicad_sym`, `spindex.pretty`, `spindex.3dshapes`: its own symbols, footprints and 3D models
- The StampS3 pad positions and 3D model come from [M5Stack's M5_Hardware](https://github.com/m5stack/M5_Hardware) (MIT)

Order files, from this folder:

```sh
kicad-cli pcb export gerbers -o fab/ -l F.Cu,B.Cu,F.Mask,B.Mask,F.Paste,B.Paste,F.SilkS,B.SilkS,Edge.Cuts carrier-board.kicad_pcb
kicad-cli pcb export drill -o fab/ carrier-board.kicad_pcb
```
