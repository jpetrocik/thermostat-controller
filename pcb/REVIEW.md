# Final schematic and PCB review (2026-12-01)

Review of `Thermostat Millivolt.kicad_sch` and `Thermostat Millivolt.kicad_pcb` as saved on
2026-12-01 20:44. ERC and DRC were run with kicad-cli 10.0.8 on copies, with
`--severity-all --schematic-parity --refill-zones`. Datasheets are from `Datasheets/`.
Coordinates are board mm (board spans x 110-217, y 60-129; since 2026-12-02 y 60-117.71,
107 x 57.71 mm).

Status key: `[ ]` open, `[x]` fixed, `[-]` won't fix / accepted.

## ERC / DRC summary

Re-run 2026-12-03 after R22-R25 (kicad-cli 10.0.8, same options, on copies):
- ERC: 0 violations.
- DRC: 0 errors, 0 unconnected, 0 parity issues. 4 warnings: the 2 U2 antenna-notch
  `silk_edge_clearance` warnings (benign, as below) and `lib_footprint_mismatch` on U1
  (bottom thermal vias tented on `B.Mask`, R23) and U2 (ground-pad vias enlarged to
  0.3 mm drill, commit ec75a5b).

As first run 2026-12-01:
- ERC: 0 errors, 12 warnings. All 12 are `isolated_pin_label` / `single_global_label`
  on CALL_W, CALL_Y, CALL_G (U2 IO38-40) and W, Y, G (JP5.3-5). See R1.
- DRC: 0 errors, 0 unconnected. 2 `silk_edge_clearance` warnings: U2 silkscreen at the
  antenna notch (216.65, 78.8) and (216.65, 97.2). Benign; exclude them.
- Schematic parity: fails. See R2.

## Must fix before ordering

### [x] R1. W/Y/G output stage is missing from schematic and board
**Resolved 2026-12-01: millivolt only.** Schematic: CALL_W/Y/G and W/Y/G labels and their
wires deleted; no-connects on U2 IO38-40 and JP5.3-5 (ERC now 0 errors, 0 warnings).
Board: those pads moved to the `unconnected-(...)` nets, top "W Y G" labels and the
HEAT/COOL/FAN rows of the bottom wire chart deleted (MILLIVOLT row moved up). bom.csv,
TODO.txt and CLAUDE.md (now AGENTS.md) updated.

Original finding:
U8-U10 (AQY212GHAZ), D3-D5 (SMAJ40CA), LED4-6 and R14-R22 were removed from the
schematic in the KiCad save at 2026-12-01 15:36:41 (`.history` commit 7014ac5) and from
the board 16 s later (463bf8f). Still left behind:
- Global labels CALL_W/CALL_Y/CALL_G on U2 pins 31-33 and W/Y/G on JP5.3-5 (the ERC
  warnings).
- TODO.txt (W/Y/G outputs, call indicators, SMAJ40CA clamp items), CLAUDE.md ("W/Y/G
  through PhotoMOS relays", U8/U9/U10 constraint), bom.csv (D3-D5, LED4-6, R14-R22,
  U8-U10).
- Bottom silkscreen wire chart (HEAT/COOL/FAN rows).
- `Datasheets/G6RN-E Datasheet_EN.pdf` (Omron relay) suggests a relay was being considered.

Decide:
- Millivolt only: delete CALL_* and W/Y/G labels, no-connect IO38-40 and JP5.3-5, and
  update TODO.txt, CLAUDE.md, bom.csv and the silkscreen chart.
- Keep W/Y/G: restore from git HEAD (`git show HEAD:"pcb/Thermostat Millivolt.kicad_sch"`),
  re-sync and place. In HEAD the PhotoMOS pin 4 is on net R (JP5.2, before F1), so the
  loads are unfused by design. The R trace from JP5.2 must then be >= 1 mm, and the open
  TODO items (SMAJ40CA clamp vs 60 V, no overcurrent protection) still apply.

### [x] R2. SW1/SW2 references renamed on the board
**Resolved 2026-12-01.** References restored by "Update PCB from Schematic"; SW1/SW2 refs
moved below the switches and R7/R5/C1 moved down 0.9 mm (to y 117.9). Added F.SilkS text
"BOOT" (193.5, 100.0) and "ENABLE" (201.5, 100.0), 1.0 mm / 0.15 mm, matching the old
labels. Removed two stubs left by the C1 move: GND (203.5, 118.037), which DRC reported
as an unconnected item, and ENABLE (203.463, 116.0). Parity and DRC clean (only the U2
antenna-notch silk warnings remain).
Follow-up: R5/C1 (EN RC), C2/C3 (3V3 decoupling) and R6 moved next to U2 pins 3, 2 and 7
and routed (+3V3 0.5 mm, GND 0.4 mm spine C3-via-C2-U2.1 plus vias for C1/R6, EN and
TFT_BL 0.2 mm, all 45 deg). C3 aligned to x 207.7. C2 label fixed (moved, with an arrow).
Reference text cleared off vias/pads 2026-12-01 (R11/R6/R5/C1/C3 row to y 71.6, LED3, R13/R2, U2, R10, C14, C9).

Original finding:
On the board the footprints are referenced `ENABLE` (201.5, 107.5) and `BOOT`
(193.5, 107.5) instead of SW1/SW2. Parity reports SW1/SW2 missing and ENABLE/BOOT extra;
BOM and position files would carry the wrong references. Set the references back to
SW1/SW2 and add "ENABLE"/"BOOT" as user text on F.SilkS (or show the Value field).

### [x] R3. Bottom GND plane is nearly split by the JP4 -> U2 bus
**Resolved 2026-12-01.** Added top GND pour `GND_F` (same settings as `GND_B`), a top keepout
`U7_gap` between U7's pad rows, and 57 GND stitching vias (0.6/0.3): 22 fencing the bottom
cuts (bus band at y 84.5/88.0, ENABLE x 203.5, HEAT y 106) and 35 on a 10 mm grid. DRC clean.

**Originally deferred to the end of the review.** Thermal is not a driver: U1 loses ~0.45 W worst
case (0.7 A, ~32 V in, ~83% per TI Fig 8-4); at 52 C/W (TI Fig 8-3, 2-layer, 5 cm2) that
is a ~23 C rise. The 6 EP vias into the bottom pour are enough, so the TODO item "U1
thermal pad copper pour + vias" was removed. A top pour is only for ground continuity.

The only pour is GND on B.Cu (F.Cu has none). The bottom-layer TFT/touch bus runs from
JP4 (x ~117) to the via column at x ~189.3 and on under U2 to x ~204. The top band of the
plane (buck, bridge, JP5) joins the bottom band (U2 EP, display, JP7, SSR) only through:
- a ~2.8 mm strip between the left board edge and the JP4 pads (x 110.5-113.4), and
- a ~4 mm strip right of the RX/TX traces under U2 (x ~205.8-210.5, y 75-95).
TI LMR36510 layout item 5 and Espressif both want a solid ground. Fix: add a GND zone on
F.Cu (same settings as GND_B) and stitch vias along both sides of the bus and around the
board. This also gives U1 its top-side heat-spreading copper (TODO "U1 thermal pad copper
pour"). First add a rule area between U7's pad rows (and keep the U2 antenna keepout) so
the top pour stays out of them.

### [x] R4. Bridge DC- return is a 0.2 mm trace and one via
**Resolved 2026-12-01.** D1.2 now runs on a 0.6 mm F.Cu trace to three 0.6/0.3 mm GND
vias at (139.45, 76.35 / 77.25 / 78.15); old 0.2 mm trace, its 0.071 mm jog and the
single via at (139.5, 77.0) removed. DRC clean.

Original finding:
D1.2 (GND) at (139.45, 74.55) goes through a 0.2 mm, 2.4 mm trace to a single 0.3 mm via
at (139.5, 77.0). That path carries all the bridge current charging C13, including the
power-on inrush. Widen it to >= 0.5 mm with 2-3 vias, or route it on F.Cu directly to
C13.2 / the D2 anode GND trace.

### [x] R5. +3V3 runs 0.4-0.5 mm from the C (24 VAC) trace
**Resolved 2026-12-01.** The JP4/JP7 feed through the bridge area (R9 -> y 76/77.6 -> D1 ->
y 81) was removed; R9 keeps its sense link to L1. JP7/JP4 are now fed from the +3V3
run down x 186/188 (widened 0.4 -> 0.5 mm): (188, 114.5) -> y 121.4 under JP7 -> JP7.1,
then x 135.5 / y 81 to JP4.1, all 0.5 mm. R7 (rotated) gets a 0.4 mm branch. ~170 mm
from the output caps, ~50 mV drop at 270 mA. DRC clean.

Original finding:
The +3V3 feed to JP4/JP7 (143.6, 77.6) -> (140.2, 81.0) runs parallel to the C trace
(144.4, 78.5) -> (139.45, 83.45) for ~5 mm, passing between D1's pads. C swings ~-1 to
+41 V against GND; a solder bridge or contamination puts that on every 3.3 V part. Move
+3V3 >= 1 mm away or route it outside the AC/bridge area.

### [x] R6. HEAT via in U7's isolation gap
**Resolved 2026-12-01.** The AA28F datasheet (Toward 28 Series, p.134) gives only the land
pattern and 3750 Vrms I/O rating; it has no keepout between the pad rows, so the AGENTS.md
rule is a project convention. HEAT was rerouted anyway: via moved to (181.2, 106.0) below
the LED-side row, bottom run U2 via (201, 99) -> y 106. Removed a 0.05 mm bottom stub at
the new via. The bottom HEAT run along y 106 adds a cut to the GND pour (see R3). C2's
reference moved to (211.25, 74.25) with a silk arrow to C2.

Original finding:
The HEAT via is at (181.0, 99.0), the centre of U7, between the LED-side pads (y 103.35)
and the output-side pads (y 94.65). The bottom HEAT trace also runs along y = 99 under
U7 to (200.9, 99). This breaks the project rule "no copper between U7's pad rows". Move
the via below the LED-side row and route HEAT away from the gap.

## Should fix

### [x] R7. Trace chads
**Resolved 2026-12-01.** Rescanned after R2-R6; 20 chad segments deleted (redundant
TFT_CS overlap, dead-end stubs, jogs at pad/via centres) and 6 segments reshaped to close
mid-route jogs at exact angles (SCL into its via, SDA bottom, TX corner at (197.54, 67.54),
GND corner by C13 at (137.082, 63.918)). No segments < 0.3 mm or bends < 90 deg remain;
45 deg branch tees on +3V3 are intentional. DRC clean.

Original finding:
The DRC check "Track endpoint not centered on via" is ignored, which hides most of these.
- Acute hooks: MISO F.Cu (191.215, 88.600) -> (191.250, 88.635) -> back west; MOSI
  B.Cu (189.300, 86.130) -> (189.300, 86.090) -> 45 deg back.
- Overlapping duplicate: TFT_CS F.Cu (191.250, 84.825) -> (189.300, 84.825) overlaps
  (190.670, 84.820) -> (190.675, 84.825) -> (191.250, 84.825).
- Micro jogs (5-90 um) at the via column x ~189.3-191.25: TFT_CS B.Cu (189.300, 84.825),
  MOSI F.Cu (191.245, 86.090), SCL F.Cu (190.300, 89.910), SDA F.Cu (189.280, 91.170),
  SDA B.Cu (187.520, 89.435), TFT_RST F.Cu (195.050, 79.240), TFT_BL F.Cu
  (201.450, 79.190) and B.Cu (191.24-191.33, 82.6).
- Others: TH_TP 0.195 mm hook at U7.4 (183.54, 94.65); Net-(D1-+) 0.05 mm at D2
  (143.50, 69.95); GND (137.00, 64.00) -> (136.918, 63.918); GND C3 (205.71, 74.00);
  GND C1 (203.50, 118.04) and ENABLE (203.463, 116.0) [both removed with R2]; GND R2/LED3 (184.975, 110.025) and (182.475, 110.000);
  +3V3 C2 (207.740, 76.547); Net-(D1-Pad4) at F1 (139.545, 88.455); TX B.Cu
  (197.50, 67.50); Net-(LED1-A) (207.50, 105.975).
Turn the ignored check back on (temporarily) to find any remaining ones.

### [x] R21. Trace chads after the board shrink and GND pours (2026-12-02)
**Resolved 2026-12-02.** Rescanned with "Track endpoint not centered on via" enabled plus a
script (segments < 0.3 mm, bends < 90 deg, off-45, dangling, overlaps, near-miss ends, jogs
inside pads). Fixed:
- Vias: MISO B.Cu ended 0.235 mm short of its via (189.3, 88.635); TFT_CS B.Cu diagonal
  shifted 5 um onto its via (moving the via instead put it 0.197 mm from T_IRQ); MOSI, SCL,
  SDA vias moved 5-25 um so the F.Cu runs sit on the U2 pad centres (y 86.095 / 89.905 /
  91.175) and the B.Cu diagonals stay 45 deg.
- Bus corners: SDA, T_IRQ, TFT_BL, TFT_DC, T_CS, TFT_RST horizontals snapped onto their
  diagonals' end points (0.1-0.5 um splits).
- In-pad stubs: D2.1 (0.45 mm) and C13.1 (0.42 mm) removed; both Net-(D1-+) legs now leave
  the pad centres at 45 deg. C12.2 -> U1.1 GND and C10/C5 ends on exact pad centres.
- LED pads are +/-1.025 mm vs +/-1.0 mm for the resistors, so straight links were off by
  25-50 um. Footprints nudged: LED1 x +0.025 (and its GND via to (209.55, 108)), LED3
  y -0.025, F1 x -0.045 (F1.2 -> D1.4 exact 45 deg), R11 x -0.01 (+3V3 tee to 191.7025),
  R5 y +0.0375 (lines up with C1.1).
DRC (refilled, parity): 0 errors; only the U2 antenna-notch silk warnings. 0 track/via
centring warnings. Note: the board had been saved with GND_F/GND_B unfilled; refill (B)
before plotting.

### [-] R8. D2 land pattern vs ST Figure 14
**Checked 2026-12-01: no change (keep the hand-solder-friendly KiCad footprint).** The
original finding misread the pad orientation. KiCad `Diode_SMD:D_SMC` pads are 2.5 mm
along the axis x 3.3 mm across at +/-3.4 mm (gap 4.3 mm, overall 9.3 mm). ST SMC50J
Figure 14: 1.54 x 3.14 mm at +/-3.325 mm (gap 5.11 mm, overall 8.19 mm). KiCad's pads
fully contain ST's (2.15-4.65 mm vs 2.555-4.095 mm along the axis; 3.3 vs 3.14 mm
across), so the leads do not overhang.

### [x] R9. No clearance class for 24 VAC / valve nets
**Resolved 2026-12-01.** Added net class `24VAC` (clearance 0.6 mm per IPC-2221 B4 for 31-50 V,
default track 0.5 mm) assigned by pattern to C, R, Net-(D1-Pad4), Net-(D1-+), TH, TH_TP.
The GND pour now pulls back 0.6 mm around JP5.1/2/7/8. U1's VIN pins (pins 2, 3) are 0.3 mm from
its GND pad by package design, so `Thermostat Millivolt.kicad_dru` exempts U1 pad-to-pad
pairs (0.2 mm). DRC clean.

Original finding:
Only the Default net class exists (0.2 mm clearance). Measured:
- C, R, TH, TH_TP THT pads (JP5) to the bottom GND pour: 0.3-0.4 mm.
- C to +3V3: 0.4-0.5 mm (R5).
- R and TH_TP pads to the bottom TFT bus: 0.8-1.0 mm.
IPC-2221B B2 (external, uncoated) asks 0.6 mm for 31-50 V; the rail can see 64.5 V in a
D2 clamp, and TH/TH_TP sit ~40 V from board GND when C is earth-bonded. Add a "24VAC" net
class (0.5-0.6 mm clearance) for C, R, Net-(D1-Pad4), Net-(D1-+), TH, TH_TP and refill.

### [x] R10. Display stack height not checked against tall parts
**Resolved 2026-12-03** (from `../enclosure/NOTES.md`, LCD mechanical model in `../lcd/`, and R22).
JP5 is now the On Shore OSTTE080104 (8.4 mm) instead of the WAGO 250-208, and C13 is now
Rubycon `63ZLJ100M8X11.5` (100 uF 63 V, Ø8.0 x 11.5 mm, 8.5 mm max) laid horizontally (+Y)
instead of an upright 220 uF 63 V Ø10 mm can (16-20 mm tall in reality). With the LCD
seated by the Top's posts (11.335 mm above PCB top), LCD PCB clearance is 3.3 mm nominal
(2.8 mm min) to C13 (1.8 mm nominal to the LCD's back-side XPT2046 IC), 2.9 mm to the
OSTTE and 2.8 mm to the 1x4 serial header; JP4 socket 8.6 mm, buttons 7.8 mm, F1 2.69 mm.
The LCD module's SD socket must still be removed (it hits JP5).

Original finding (deferred 2026-12-01 until the LCD was measured):
Enclosure NOTES.md open item 3: the LCD is not measured yet. The display sits ~11 mm above
the board (8.6 mm socket + module header) and spans x ~112-209.5. JP5 (WAGO 250-208) is
13.2 mm tall at y 76-86. C13 is a generic 10 mm 3D model (~10 mm tall); a real 220 uF
63 V 10 mm radial is usually 16-20 mm tall. Draw the display outline on a user layer (or
add its 3D model) and check JP5, C13, SW1/SW2 (7.8 mm) and L1 clearance.

### [x] R11. Safety silkscreen still missing
**Resolved 2026-12-01.** Bottom silk NOTES list under the wire chart: (1) 24VAC from an
isolated transformer only; (2) board GND is not C, unplug 24VAC before USB if C is
earth-bonded. Top "MILLIVOLT ONLY" skipped (bottom chart covers it). Top C/R/TH/TH_TP
labels centred over their JP5 pins at y 91.5; R1/LED3 and R13/R2 references aligned.

- TODO open item: note at JP5 that the 24 VAC source must be isolated / that nothing
  earth-referenced (USB on JP6) may connect when C is earth-bonded.
- TODO open item: "MILLIVOLT ONLY" next to JP5.7/8 on the top side. It exists only in the
  bottom wire chart ("MILLIVOLT VALVE ONLY").
- Top labels "TH" and "TH_TP" at (175, 91.5) and (178.5, 91.5) overlap; also "R1R13".

## Minor

### [x] R12. Schematic fields
**Resolved 2026-12-01 (schematic).** C8/C12 Voltage 100V; LED2/LED3 Manufacturer,
Manufacturer Part and Supplier Part cleared; C2 100nF, C3 10uF. ERC 0/0. Board picks
these up on "Update PCB from Schematic".

- C8 and C12 have `Voltage = 50V`; bom.csv and TI (SNVSBD7B 8.2.1.2.5) require 100 V.
- LED2 (green) and LED3 (red) carry LED1's blue part (D-B080508B1-KS2, LCSC C108412).
- Value case: C2 "100nf", C3 "10uf".

### [x] R13. JP6 3V3 trace is 0.2 mm
**Resolved 2026-12-01.** Both JP6.1 segments widened to 0.5 mm. DRC clean; board synced
with the R12 schematic fields (0 parity issues).

JP6.1 (192.46, 65.0) -> (188.5, 71.06) is 0.2 mm, but JP6 is documented as a 3.3 V bench
power input. Widen it to 0.5 mm.

### [x] R14. Trace under L1
**Resolved 2026-12-01.** +3V3 now leaves L1.2 straight down to y 75.0 (1.1 mm below the
body): east 0.5 mm to (178.5, 75) then 45 deg to C10, with C10 -> C5 widened 0.4 -> 0.5 mm;
R9 sense link 0.4 mm at 45 deg to y 75. The SW trace into pad 1 clips the body edge by
~0.3 mm, accepted. DRC clean.

+3V3 at y = 72.95 runs ~3.5 mm under L1's body (x ~169-172.5) into pad 2. Eaton ELX1490:
"Traces or vias underneath the inductor is not recommended." Low impact (shielded part).

### [x] R15. Bottom traces under U2
**Resolved 2026-12-01 (reopened after skip).** Display bus vias for U2 pins 12/10/9/7/5 moved
left into a 45 deg staircase at 0.65 mm pitch, (194.64, 80.8) .. (197.24, 83.4), with matching
45 deg top stubs; bottom lanes run straight west from each via onto the original diagonals,
so the long JP4 traces are unchanged. RX/TX vertical runs moved from x 205.1/205.5 to 209.4/209.8 (module
antenna-side edge). The GND channel between the bus and RX/TX grows from ~1 mm to ~7 mm, so the
pour under the module now connects north as well as south. TFT_BL y 82.6 overlap merged.
Remaining: ENABLE B.Cu from (203.5, 92) south (via cannot exit between pads 37/38).

RX/TX (x ~205, y 67-94) and the end of the bus (y ~81-83, x 190-204) run on B.Cu under
the module. Keep as much solid GND under U2 as possible; this gets better with R3.

### [-] R16. Mounting hole copper keepout
**Accepted 2026-12-01, no change.** M3 screws go into heat-set inserts in the ASA base; the
base hangs on separate keyhole screws, so the hardware never reaches earth. Add the keepout
only if the board ever goes on metal standoffs or into a metal box.

H1-H4 are 3.2 mm NPTH; the GND pour comes to ~2.2 mm radius, under the 5.7 mm ISO7380
head. Fine with the ASA enclosure and heat-set inserts. If metal hardware is ever used
(board GND swings ~40 V against earth when C is earth-bonded), add a ~7 mm keepout on
both layers.

### [x] R17. LED1 drive
**Resolved 2026-12-01.** R8 100 -> 47 ohm (schematic, board value, BOM): ~2-9 mA, worst case
~15 mA at Vf 2.6 V, within the IO2 limit.

Blue LED1 from IO2 through R8 100 ohm at 3.3 V: (3.3 - ~2.9-3.2 V) / 100 = ~1-4 mA,
so brightness will vary part to part. Consider a lower-Vf colour or ~47 ohm.

### [x] R18. Touch IRQ pull-up
**Resolved 2026-12-01, no change.** Measured 10k T_IRQ -> VCC on the display module
(red 3.5" TFT SPI 480x320 V1.0). Firmware may also enable the IO5 pull-up (harmless).

T_IRQ (IO5) has no pull-up on this board; enable the GPIO internal pull-up in firmware
(or add a 10k footprint) unless the display module has one.

### [-] R19. SHT45 cable I/O
**Accepted 2026-12-01, no change.** Short internal cable; module press-fits in the base
at the inlet, not touchable; module has its own 10k pull-ups.

SCL/SDA go off-board on a cable to the enclosure edge with no ESD or series resistance.
Optional: 33-100 ohm series resistors and/or a low-capacitance ESD array at JP7.

### [x] R20. Firmware not ported to this board
**Resolved 2026-12-03 (firmware side).** `firmware/` now targets the ESP32-S3 N16R8 with the
schematic's pin map, SHT45, active-high LED and backlight PWM, heat control on IO41 and a task
watchdog. Builds; not yet run on hardware.

`firmware/` targets `esp32dev` with the old pin map: RELAY_PIN 14 (now SCL), touch
23/19/18/4, backlight 27, `LED_ON LOW` (LED1 on IO2 is now active-high), DHT sensor.
Tracked by the TODO firmware items; listed so the first flash isn't a surprise.

### [x] R22. C13 220 uF 63 V radial height vs LCD clearance (2026-12-03)
**Resolved 2026-12-03.** Real 220 uF 63 V Ø10 mm radial electrolytics are 16-20 mm tall
(KiCad's generic 3D model was 10.1 mm), colliding with the 11.335 mm LCD, and folding a
Ø10 mm can flat interfered with D2 or the LCD's back-side XPT2046 IC. Changed C13 to
Rubycon `63ZLJ100M8X11.5` (100 uF 63 V, 79 V surge, 8000 h @ 105 C, 500 mA @ 120 Hz,
Ø8.0 x 11.5 mm, P=3.50 mm; matches TI LMR36510 §8.4 20-100 uF recommendation) using custom
footprint `Thermostat Millivolt:Rubycon_ZLJ_D8.0mm_L11.5mm_P3.50mm_Horizontal` + 3D model,
placed at (129.0, 64.5) folding South (+Y) into the open channel for 3.3 mm nominal
(2.8 mm min) clearance to the LCD PCB.

### [x] R23. U1 thermal-via bottom tenting for stencil reflow (2026-12-03)
**Resolved 2026-12-03.** Removed `B.Mask` from U1's six 0.33 mm thermal-via pads (matching
U2) so PCBWay tents the bottom openings and solder paste does not wick through during
3D-stencil reflow.

### [x] R24. Missing CS and RESET silkscreen labels on JP4 (2026-12-03)
**Resolved 2026-12-03.** Restored `CS` (116.49, 77.425) and `RESET` (116.49, 79.965) on
`F.SilkS` beside JP4 pins 3 and 4.

### [x] R25. C5 / C10 DC-bias voltage rating in BOM (2026-12-03)
**Resolved 2026-12-03.** Upgraded C5 and C10 in `bom.csv` from 10 V to 25 V X7R 1206
(matching TI Fig 8-22) for higher effective output capacitance at 3.3 V.

## Trace widths

| Net | Width | Verdict |
|---|---|---|
| TH / TH_TP | 1.0 mm | OK, ~15 mOhm round trip plus 20-30 mOhm SSR |
| R, C, Net-(D1-Pad4), Net-(D1-+) | 0.5 mm | OK for ~65 mA avg, 500 mA fuse (R >= 1 mm if W/Y/G return, R1) |
| Net-(U1-SW) | 0.8 mm, short | OK |
| Net-(U1-BOOT), Net-(U1-VCC) | 0.5 / 0.4 mm | OK |
| +3V3 main (L1 -> C10/C5 -> U2) | 0.5 mm | OK (widened in R14) |
| +3V3 to JP7/JP4 (via x 186/188, y 121.4) | 0.5 mm | OK, ~50 mV drop at 270 mA (R5) |
| +3V3 to JP6 | 0.5 mm | OK (widened in R13) |
| GND D1.2 -> vias | 0.6 mm, 3 vias | OK (R4) |
| Signals | 0.2 mm | OK |
| Vias | 0.6 / 0.3 mm | OK |

## Checked and OK

- D1 DF06S: onsemi pinout 1 +, 2 -, 3/4 ~ matches; pads 1.5 x 1.3 mm at 5.1 mm pitch,
  8.9 mm row spacing match the onsemi land pattern (10.40 mm outer).
- U7 AA28F: pins 1 A, 2 K, 3 NC, 4/6 drain, 5 source; hookup A (pin 5 open) is a
  datasheet connection; R2 180 ohm gives ~10.7 mA (IF on max 3 mA, test 10 mA); 40 V
  load rating; pad rows 8.7 mm apart per the SMD6 land.
- U1 LMR36510ADDAR (400 kHz, PFM): matches TI Table 8-1 for 3.3 V (22 uH, RFBT 100k /
  RFBB 43.2k = 3.31 V, CIN 2.2 uF + 220 nF, COUT 2 x 22 uF minimum, CBOOT 100 nF,
  CVCC 1 uF). C12 220 nF is right at VIN/PGND; CBOOT, CVCC and the FB divider are
  within ~3-4 mm; SW node short. EN tied to VIN; PG unused.
- L1 Eaton HCM1A1104V3-220-R: Isat 4.6 A, well above 1 A.
- D2 SMC50J48A: cathode on the + rail, anode GND; KiCad D_SMC pads contain ST's land (R8).
- F1 in the R leg before the bridge; with C and board GND both earthed, the fault path
  through the bridge goes through F1.
- U2 ESP32-S3-WROOM-1: TFT SPI on IO MUX FSPI pins (CS 10, MOSI 11, SCK 12, MISO 13);
  strapping IO0 pulled up with BOOT button, IO3/45/46 left at defaults; EN 10k + 1 uF
  per Espressif; 3V3 has C2 100 nF + C3 10 uF within ~3 mm of pin 2; EP has 12 vias;
  antenna keepout rule area (x >= 210.5, y 64-112, both layers) in the footprint, with
  the antenna over the edge notch.
- JP4.9 (SDO) unconnected; touch and TFT share SCK/MOSI, MISO is touch T_DO only.
- JP5 On Shore OSTTE080104 (`Thermostat Millivolt:OnShore_OSTTE080104_1x08_P3.50mm_Horizontal`):
  1.1 mm drill, 2.0 mm pads, 3.5 mm pitch in one row match the OSTTE datasheet PCB layout
  (Ø1.10 holes for Ø0.90 pins, 3.5 mm pitch). Checked 2026-12-03.
- C13 polarity: "+" at the square pad, filled silk half on the negative side.
- No acute-angle (< 90 deg) trace corners other than the chads in R7; GND pour is one
  connected piece (islands removed).
