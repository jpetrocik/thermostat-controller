# AGENTS.md

Guidance for coding agents working with the hardware in this `pcb/` directory.

## What this is

The KiCad hardware project for the thermostat-controller repo (firmware lives in `../firmware`; this directory has no build system): a thermostat controller for an old millivolt (thermopile/valve) gas furnace. An ESP32-S3 drives a TFT display with touch and reads an SHT45 temperature/humidity module (on JP7 by cable; the module's onboard 10k resistors are the only I2C pull-ups). It switches the millivolt valve through a solid-state relay; it is millivolt only, with no W/Y/G outputs. It is powered from a 24VAC transformer.

## Files

- `Thermostat Millivolt.kicad_sch`: the single flat schematic (no hierarchical sheets). This is where most work happens.
- `Thermostat Millivolt.kicad_pcb`: board layout. Its parts match the schematic. After any schematic change, re-sync with "Update PCB from Schematic" before layout work.
- `Thermostat Millivolt.pretty/`: project footprint library (`fp-lib-table`, referenced via `$(KIPRJMOD)`).
- `Thermostat_Custom.kicad_sym`: custom symbols, currently the AA28F SSR. `sym-lib-table` references it via `$(KIPRJMOD)`.
- `TODO.txt`: the running design-review checklist, grouped by display/backlight, power, furnace output, I/O and sensor accuracy. Read it before changing the circuit. It records decisions already made, such as the full-bridge DF06S, LMR36510 buck, no LDO, and SSR hookup "A". Tick or add items there when a decision changes.
- `bom.csv`: hand-maintained BOM with part numbers, ratings and notes. It is not auto-generated, so update it when parts change.
- `Datasheets/`: reference PDFs for the chosen parts.

Generated, local and backup files are ignored by `pcb/.gitignore` (`fp-info-cache`, `*.kicad_prl`, `*.lck`, `.history/`, `*-backups/`, `_restore_backup_*/`, `*.bak`, reports). Git is the version history, so don't create or commit backup copies of project files.

## Working with the project

- There are no build, lint or test commands. Validation is KiCad's ERC (schematic) and DRC (board). Run them with a KiCad MCP server (e.g. its `run_erc` / `run_drc` tools), if your agent has one, or with `kicad-cli`.
- KiCad holds `~*.lck` files while the project is open in the GUI. Editing the `.kicad_sch` on disk while KiCad has it open risks overwriting or conflicting. Check with the user, or use the reload tools afterward.
- ERC is clean, with `four_way_junction` enabled as a warning. `footprint_filter` stays ignored because JP5 uses a generic `Conn_01x08` symbol with TerminalBlock footprints.

## Design constraints that cross files

- 24VAC enters on JP5 (On Shore OSTTE080104 screw terminal, standard thermostat wiring): JP5.1 = C, JP5.2 = R, then W, Y, G on JP5.3-5, JP5.6 spare, millivolt TH/TH_TP on JP5.7-8. It may be a standalone transformer (millivolt furnace) or the furnace's own 24VAC (standard HVAC). Board GND is the bridge DC negative, not C. If C is earth-bonded (common on furnace transformers), board GND swings against earth, so nothing earth-referenced (such as a PC on JP6 USB) may be connected while powered that way.
- Rail voltages and ratings drive several parts together. Rectified 24VAC peaks at about 40V (26-30VAC unloaded). C8 and C12 are 100V, the TVS D2 (SMC50J48A) clamps at 61.7-64.5V, under U1's 65V rating, and C13 (Rubycon 63ZLJ100M8X11.5, 100uF 63V, 79V surge, 8x11.5mm laid horizontally +Y) clears the LCD by 3.3mm. Re-check all of these together when changing any one.
- Net class `24VAC` (0.6 mm clearance, in the `.kicad_pro`) covers C, R, Net-(D1-Pad4), Net-(D1-+), TH and TH_TP by name pattern; renaming those nets drops them out of it. `Thermostat Millivolt.kicad_dru` exempts only U1's own pad-to-pad gaps (VIN to its GND pad). Write units (`0.2mm`) in rules there.
- U7 (AA28F SSR) is wired as hookup "A": TH (JP5.7) is pin 6, TH_TP (JP5.8) is pin 4, and pin 5 is no-connect. Its footprint is the project's `Toward_AA28F_SMD-6`, built to the datasheet land pattern. KiCad's SMDIP-6 does not match. Keep copper out between its pad rows.
- JP5.3-5 (W/Y/G) are unconnected terminals and IO38-40 are spare. The PhotoMOS W/Y/G stage was removed (millivolt only); it is in git history (commit e9b073a) if it is ever needed again.
- The display is a 3.5" ILI9488 SPI module with XPT2046 touch. The 1A buck budget (about 700mA worst case) assumes it, so a larger display backlight can break it. T_IRQ (IO5) relies on the module's own 10k pull-up (measured). Leave JP4.9 (display SDO) unconnected, because it does not tri-state and would fight touch MISO.
- The display plugged into JP4 covers almost the whole board, with its underside 11 mm above the board top. Parts under it must stay below that with margin: JP5 is the OSTTE (8.4 mm, wire entry parallel to the board, facing the wire cutout) because the WAGO 250-208 (13.1 mm, 45° top entry) hit it, and the module's SD socket has to be removed. The LCD mechanical model is in `../lcd/`.
