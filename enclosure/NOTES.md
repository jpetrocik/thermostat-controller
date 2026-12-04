# Thermostat (millivolt furnace) enclosure: design notes

Status as of 2026-12-02. Base and Top are designed. Top reprinted in ASA with the LCD mount.
PCB not yet fabricated (final review, then order).

## Files
- `enclosure.sc`: SolidCraft design with components Base, Top, "Thermostat Millivolt" (PCB) and
  "LCD MSP3520". Both imported models are stored inside the .sc.
- `Base.3mf`, `Top.3mf`: print exports, each laid on its print face.
- STEP files (`*.step`) are git-ignored local copies. SolidCraft can only import from this folder.
  - Board: export from `../pcb` (`kicad-cli pcb export step`, board origin).
  - LCD: `../lcd/.../make_board.py`, then its kicad-cli export.
  - To update a model, delete the old component first, then insert the new STEP. Re-inserting
    over the old one doesn't work (SolidCraft bug).
    - Board: insert at the origin.
    - LCD: matrix `[0,1,0,2.5, -1,0,0,57.025, 0,0,1,12.635]`, then move up by `hdr_float`.

## Requirements
- Two pieces:
  - **Base**: wall-mounted, holds the PCB.
  - **Top**: snaps onto the Base and carries the LCD.
- PCB fastened to the Base with M3 heat-set inserts (4 mm tall, 4.5 mm OD).
- Base hangs on 2 × #6 pan-head screws through keyholes and sits flat on the wall.
- Convection airflow: in at the bottom (-y) past the SHT45 sensor, out at the top (+y).
- SHT45 module (Teyleten Robot) press-fits into the Base at the air inlet.
- Material: ASA. 2 mm walls, r 6 corners.

## Coordinates
- X right, Y up the wall, Z out of the wall.
- Z = 0 is the PCB back. The wall surface is z −7.
- Board: 107 × 57.71 × 1.6 at the origin (STEP body 1.51 thick). `pcb_t` 1.6.
- From KiCad: x = KiCad x − 110, y = 117.71 − KiCad y.

## PCB (rev 2, JP5 = OSTTE)
- Mounting holes Ø3.2 at (4.5, 4.5), (102.5, 4.5), (4.5, 53.21), (96, 53.21).
- HVAC wire hole Ø17.6 at (55, 16.71). The ESP32 antenna sits in the right-edge notch.
- Tallest parts above the board top:

  | Part | Height |
  |---|---|
  | Pin socket JP4 | 8.6 |
  | Terminal block JP5 (On Shore OSTTE080104) | 8.4 |
  | Cap C13 (Rubycon 63ZLJ100M8X11.5, Ø8 × 11.5 laid flat) | 8.0 (8.5 max) |
  | Buttons | 7.8 |

- Back-side leads: up to 2.2 mm (OSTTE pins 3.8 long, unless trimmed). That leaves about 2.8 mm
  above the Base floor.
- JP5 is a screw terminal with wire entry parallel to the board, facing -y toward the wire hole.
  It replaced the WAGO 250-208 (13.2 mm tall, 45° entry), which hit the LCD.
  Wire JP5 before closing the Top: the screws are under the LCD.
- F1 has no 3D model, so it is missing from the board STEP.

## Base
- 120.75 × 82.71, z −7 … 13.5 (x −4.5 … 116.25, y −20.5 … 62.21).

| Feature | Parameters |
|---|---|
| Wall / floor / corners | `wall` 2, `floor_t` 2, `r_out` 6 |
| Clearance to PCB | `gap` 2.5 (snap arms); right side `ant` 7.25 (antenna) |
| Sensor bay below PCB | `bay` 18.5 |
| PCB standoff | `stand` 5; rim `rim` 1.5 |
| Bosses | `boss_d` 8, insert hole `ins_d` 4.0 × `ins_depth` 5, `hole_in` 4.5; top-right boss at `hole_tr_x` 96 (asymmetric, own features BossTop/InsertHoleTop/BossesTop) |
| Wire hole | `wire_d` 17.6 at (`wire_x` 55, `wire_y` 16.71) |
| Keyholes (#6) | plain floor openings at x `key_x` 28.5 and +`key_sp` 55, y `key_y` 29; Ø`key_head` 8 entry, `key_shank` 4 slot, `key_travel` 9 up. KeyPad/KeyPocket suppressed. +y side up on the wall |
| Sensor frame | **placeholder** 14 × 11 (`sens_w` × `sens_h`) at `sens_x` 40, frame `sens_fr` 1.2, `sens_ht` 3, cable notch toward the PCB |
| Vents | 12 notches in each of the -y and +y rims: `vent_w` 3, `vent_p` 5, from `vent_x0` 28.5 |
| Snap arms | 6: 2 per long side at x `snap_x1` 13.5 / `snap_x2` 98.5, 1 per short side at y `snap_y` 20.85; arm `arm_t` 1.5 × `arm_w` 10, `snap_h` 12 above the rim, barb `barb` 0.8 × `barb_h` 2.5, lead-in chamfer |

- Snap concept: the hooks are on the Base and the windows are in the Top.
- The Top's walls are flush with the Base and rest on its rim.
- To release, push each hook in through its window with a small screwdriver.

## Top
- Same outline as the Base. Sits on the rim, z 1.5 … 19.485.
- Walls and roof are 2 mm. The roof follows `wall`; `top_t` only sets the block height.
- 6 snap windows matching the Base barbs (`snap_clr` 0.2).
- 12 vent slots per -y/+y wall, aligned with the Base vents, `vent_top_h` 10 tall.

### LCD mount
The LCD is a Hosyond 3.5" MSP3520 (ILI9488 + XPT2046). Its mechanical model is in `../lcd/`.

- **The Top carries the LCD.** 4 posts go through the LCD's Ø3.2 corner holes:
  - a Ø4.5 shoulder (`post_d`) seats on the LCD PCB top;
  - a Ø2.9 pin (`stake_d`) sticks out 1.2 (`stake_len`) below the PCB and is melted over
    (heat-staked).
  - There's no room for heat inserts or clips.
- **Closing the Top plugs the LCD header into JP4 blind.** The posts set the LCD height, not the
  socket: the header body stops `hdr_float` 0.3 above the JP4 socket top.
- **Bezel:**
  - Lip: `lip_t` 0.6, `bezel_gap` 0.15 above the touch panel.
  - The lip must never touch the panel. The window lies inside the resistive panel's touch area,
    so pressure there causes phantom touches.
  - Window: active area + `win_m` 0.5 = 74.44 × 49.96, through the roof.
  - Pocket: LCD outline + `lcd_fit` 0.2, 1.4 deep under the lip.
- `lcd_clr` (15.885) is derived:
  `lcd_seat` 11.035 + `hdr_float` + `lcd_pcb_t` 1.6 + `lcd_stack` 4.2 + `bezel_gap` + `lip_t` − `top_t`.
- LCD position: a point (x, y) on the LCD drawing maps to (`lcd_x1` − y, `lcd_y1` − x) in the
  enclosure. `lcd_x1` 100.5, `lcd_y1` 57.025.
- **The LCD module's SD socket must be removed.** It hangs 3 mm below the LCD and hits JP5 and JP7.
- Clearances checked:

  | Pair | Gap |
  |---|---|
  | LCD PCB to C13 (Ø8.0 nom / 8.5 max laid flat) | 3.3 (2.8 min; ~1.8 to LCD back ICs) |
  | LCD PCB to OSTTE | 2.9 |
  | LCD PCB to 1×4 serial header (3V3/RX/TX/GND) | 2.8 |
  | Lip to touch panel | 0.15 |
  | Pocket wall to LCD | 0.2 |
  | Header to socket | 0.3 |

## Printing (ASA, Bambu Studio)
- Base on its bottom; Top on its roof. The lip is the first 3 layers on the bed.
- 0.4 nozzle, 0.20 layers (the 0.6 lip = exactly 3 layers), supports off, 4 wall loops (solid melt
  pins), 10 bottom shell layers (solid roof), monotonic bottom surface, elephant foot 0.15.
- Brim 3–5 mm, outer only.
- Dark filament, so the backlight doesn't glow through the 0.6 mm lip.
- Shrink compensation: XY 100.6 % (filament shrinkage or object scale), Z 100 %. Without it, the
  0.2 pocket clearance and the 92 mm post spacing (±0.15 slack) fail.
- Cooling: none for the first 3 layers; fan 10–15 % min, 30–40 % max; overhangs 50–60 %;
  auxiliary fan 0; chamber closed.
- Melt the posts at about 240–260 °C with a flat iron tip, into Ø5 heads.

## Open items
1. **SHT45 module (planned 2026-12-04):** size (L × W × thickness) and pin/cable side. Update
   `sens_w`/`sens_h`/notch, then shrink `bay`.
2. **After the ASA Top print:** check the pin fit in the LCD holes (`stake_d` 2.8 if tight), the post
   spacing against shrink, the blind JP4 mating, and light leak at the bezel.
3. **Snap fit:** tune `barb` (0.8) or `snap_clr` (0.2) after printing.
4. **Insert pocket:** print-test `ins_d` in ASA.
