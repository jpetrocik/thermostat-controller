# Thermostat (millivolt furnace) enclosure: design notes

Design file: `enclosure.sc` (same folder). PCB model: `Thermostat Millivolt.step` (plus `Thermostat Millivolt.stl`; KiCad export, origin at the board's bottom-left corner, inserted as component "Thermostat Millivolt", linked for Update Links).

## Requirements
- Two pieces: **Base** (wall-mounted, holds PCB) and **Cover** (snaps onto base, holds LCD).
- PCB is fastened to the base with M3 heat-set inserts. The inserts are 4 mm tall, 4.5 mm OD, and 3.9 mm at their narrowest.
- Base hangs on 2 × #6 pan-head screws through keyholes and sits flat on the wall.
- Convection: air enters at the bottom, passes over the SHT45 sensor and exits at the top. The base sides are low (no higher than the top of the PCB) except at the snaps.
- The SHT45 module (Teyleten Robot) press-fits into the base at the air inlet (bottom).
- The cover holds an LCD whose pins plug into the 14-pin female header on the left of the PCB.
- Material: ASA. Walls 1.5–2 mm. Rounded corners. Smaller is better.

## Orientation on the wall (PCB coordinates)
- Top = large electrolytic cap (y ≈ 60 on rev 2). Bottom = 4-pin JST near the origin. Left = 14-pin socket (x = 4.5).
- Model axes: X right, Y up the wall, Z out of the wall. Z = 0 is the back of the PCB, and the wall surface is Z = −7.

## Current PCB (rev 2, exported 2026-12-01)
- Board 107 × 69 × 1.51 mm, corner at the origin (exported with `--user-origin 110x129mm`).
- Mounting holes Ø3.2 at (4.5, 4.5), (102.5, 4.5), (4.5, 64.5), (96.0, 64.5).
- HVAC wire hole Ø17.6 at (55, 28).
- Antenna notch in the right edge: x 100.5–107, y 30–52. The antenna sits in the notch and no longer overhangs.
- Parts in model space: pin socket JP4 at x 4.5 (y 45.5 centre), cap C13 (22.5, 60.1), JST JP7 (25.5, 10.6), buttons SW2 (83.5, 21.5) and SW1 (91.5, 21.5).
- Model z −2.0 … 14.7: back-side leads 2.0 mm; terminal block top 14.7 mm from the board back (13.2 above the surface).
- F1 has no 3D model in the KiCad library, so it is missing from the export.

## Previous PCB (rev 1), measured from the old STEP file
- Board 110 × 80 × 1.51 mm, corner at the origin.
- Mounting holes Ø3.2 at (4.5, 4.5), (105.5, 4.5), (4.5, 75.5), (105.5, 75.5).
- HVAC wire hole Ø17.6 at (55, 39).
- ESP32 antenna overhangs the right edge to x = 116.25 (y 43–61).
- Back-side leads protrude up to 2.0 mm (JST); the OSTTE terminal block's pins are 3.8 mm long, so 2.2 mm below the board unless trimmed.
- Tallest parts above the board surface: cap 10.1 mm, pin socket 8.6 mm, OSTTE terminal block 8.4 mm (replaced the 13.2 mm WAGO 250-208, 2026-12-02), buttons 7.8 mm.
- **Plan: shrink the PCB while keeping the same basic layout.** Re-import the STEP afterwards and adjust the parameters below.

## Base, first pass (done, unsaved at time of writing)
Component "Base", body "Base". Volume 33,954 mm³. Bbox x −4.5…119.25, y −20.5…84.5, z −7…13.5. No interference with the PCB.

| Feature | Value / parameter |
|---|---|
| Wall / floor | `wall` 2, `floor_t` 2, outer corner radius `r_out` 6 |
| Inner clearance to PCB | `gap` 2.5 (room for the snap arms), right side `ant` 7.25 (antenna) |
| Sensor bay below PCB | `bay` 18.5 |
| PCB standoff above floor | `stand` 5 (3 mm clearance under the leads) |
| Rim height | `rim` 1.5 (= top of PCB) |
| Bosses | `boss_d` 8, insert hole `ins_d` 4.0 × `ins_depth` 5, `hole_in` 4.5 |
| Wire hole in floor | `wire_d` 17.6 at (`wire_x` 55, `wire_y` 39) |
| Keyholes (#6) | at x = `key_x` 30 and 30 + `key_sp` 55, y = `key_y` 40; head hole `key_head` 8, slot `key_shank` 4, `key_travel` 9 upward; rear head pocket `key_pocket` 3, lip `key_lip` 2 |
| Sensor frame | `sens_w` × `sens_h` = 14 × 11 (**placeholder**), at x = `sens_x` 40, frame `sens_fr` 1.2, `sens_ht` 3, cable notch toward the PCB |
| Vents | 12 notches in the bottom rim and 12 in the top rim: `vent_w` 3, `vent_p` 5, from `vent_x0` 30 |
| Snap arms | 6 arms: 2 per long side at x = `snap_x1` 15 / `snap_x2` 100, 1 per short side at y = `snap_y` 32. Arm `arm_t` 1.5 × `arm_w` 10, `snap_h` 12 above the rim, hook `barb` 0.8 × `barb_h` 2.5, 0.7 lead-in chamfer |

Snap concept: flexible hooks are on the base and the cover has matching windows. The cover's outer walls are flush with the base and rest on the base rim. To release, push each hook in through its window with a small screwdriver.

## Open items
1. SHT45 module size (L × W × thickness) and the side its pins/cable leave from. Update `sens_w`/`sens_h` and the notch.
2. PCB size reduction, then re-import and re-fit the parameters. Shrink `bay` once the sensor size is known.
3. Measure the LCD panel (outline, thickness, viewing area, pin header position and height). This sets the cover height and the final `snap_h`.
4. Cover design: LCD mount aligned with the 14-pin socket, snap windows, top and bottom vents, button and LED access (buttons at x ≈ 81, y ≈ 44.6 and 59.5).
5. Print-test the insert pocket diameter (`ins_d`) and the snap fit in ASA.

## 2026-12-02 — Resize to new PCB, Top, vents, keyholes

### PCB
- Re-exported STEP from KiCad (board origin, no copper/pads/vias); old linked component deleted,
  `Thermostat Millivolt.step` re-inserted with structure kept.
- Board: 107 x 57.71 x 1.6 mm at origin (x 0..107, y 0..57.71).
- Holes (M3): (4.5,4.5), (102.5,4.5), (4.5,53.21), (96,53.21). Wire hole Ø17.6 at (55,16.71).

### Base (resized)
- 120.75 x 82.71 mm, z -7..13.5.
- Params: pcb_w 107, pcb_h 57.71, wire_y 16.71, key_x 28.5, key_y 29, vent_x0 28.5,
  snap_x1 13.5, snap_x2 98.5, snap_y 20.85.
- Top-right hole is asymmetric: Bosses pattern is now one row; new BossTop/InsertHoleTop/BossesTop
  driven by hole_tr_x = 96.
- Keyholes: plain openings in the 2 mm floor (Ø8 entry at y 29, Ø4 slot to y 38).
  KeyPad and KeyPocket suppressed. Assumes +y side up when wall mounted.

### Top (new)
- No LCD window. Sits on the base rim, z 1.5..18.6; interior 15 mm above the board top (lcd_clr).
- Same outline as the Base, r 6 corners, 2 mm walls; roof thickness follows `wall` (not top_t).
- 6 snap windows matching the base barbs, 0.2 mm play (snap_clr).
- 12 vent slots on each of the -y and +y walls, aligned with the base vents, 10 mm tall (vent_top_h).
  Airflow: in at the sensor-bay side (-y), out at +y.

### Printing (POC)
- 3MF export, Base on its bottom, Top upside down on its roof.
- 0.4 mm nozzle, 0.2 mm layers, 4 perimeters/wall loops, 20-25% infill.
- Tune snap fit with barb (0.8) or snap_clr (0.2) if needed.

### Pending
- LCD dimensions (2026-12-03): window + mount in Top; check lcd_clr.
- Temp sensor module (Fri 2026-12-04): bay pocket is a 14 x 11 x 3 placeholder at sens_x 40.

## LCD mount in the Top (2026-12-02)
- The Top carries the LCD: 4 posts through the LCD's 3.2 mm corner holes (shoulder Ø4.5 seats on the LCD PCB top, Ø2.9 pin sticks out 1.2 mm below it and is melted over). Closing the lid plugs the LCD header into JP4 blind.
- The posts set the LCD height, not JP4: the header body stops `hdr_float` (0.3) above the socket top. `lcd_clr` is now derived (15.885) from `lcd_seat`, `hdr_float`, `lcd_pcb_t`, `lcd_stack`, `bezel_gap`, `lip_t`; roof top at z 19.485.
- Bezel: `lip_t` 0.6 lip, `bezel_gap` 0.15 above the touch panel. The lip must never touch: the window is inside the resistive panel's touch area, so pressure there causes phantom touches. Window = active area + `win_m` 0.5 (74.44 x 49.96); pocket = LCD outline + `lcd_fit` 0.2, 1.4 deep.
- LCD position parameters: drawing (x, y) of the LCD maps to (`lcd_x1` - y, `lcd_y1` - x) in the enclosure.
- The LCD module's SD socket must be removed (its back silk says so); with it, it hits JP5 and JP7.
