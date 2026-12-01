# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with the hardware in this `pcb/` directory.

## What this is

The KiCad hardware project for the thermostat-controller repo (firmware lives in `../firmware`; this directory has no build system): a thermostat controller for an old millivolt (thermopile/valve) gas furnace. An ESP32-S3 drives a TFT display with touch and an SCD40 CO2/temperature sensor, and switches the furnace through a solid-state relay. It is powered from a 24VAC transformer.
## Files

- `Thermostat Millivolt.kicad_sch`: the single flat schematic (no hierarchical sheets). This is where most work happens.
- `Thermostat Millivolt.kicad_pcb`: board layout. It lags the schematic, because the schematic has been reworked since it was last saved. Re-sync with "Update PCB from Schematic" before layout work.
- `Thermostat Millivolt.pretty/`: project footprint library (`fp-lib-table`, referenced via `$(KIPRJMOD)`).
- `Thermostat_Custom.kicad_sym`: custom symbols, currently the AA28F SSR. `sym-lib-table` references it via `$(KIPRJMOD)`.
- `TODO.txt`: the running design-review checklist, grouped by display/backlight, power, furnace output, I/O and sensor accuracy. Read it before changing the circuit. It records decisions already made, such as the full-bridge DF06S, LMR36510 buck, no LDO, and SSR hookup "A". Tick or add items there when a decision changes.
- `bom.csv`: hand-maintained BOM with part numbers, ratings and notes. It is not auto-generated, so update it when parts change.
- `Datasheets/`: reference PDFs for the chosen parts.

Generated, local and backup files are ignored by `pcb/.gitignore` (`fp-info-cache`, `*.kicad_prl`, `*.lck`, `.history/`, `*-backups/`, `_restore_backup_*/`, `*.bak`, reports). Git is the version history, so don't create or commit backup copies of project files.

## Working with the project

- There are no build, lint or test commands. Validation is KiCad's ERC (schematic) and DRC (board). The `mcp__kicad__*` tools (`run_erc`, `run_drc`, `list_schematic_components`, `export_bom`, and others) or `kicad-cli` can run these.
- KiCad holds `~*.lck` files while the project is open in the GUI. Editing the `.kicad_sch` on disk while KiCad has it open risks overwriting or conflicting. Check with the user, or use the reload tools afterward.
- ERC is clean, with `four_way_junction` enabled as a warning. `footprint_filter` stays ignored because JP5 uses a generic `Conn_01x08` symbol with TerminalBlock footprints.

## Design constraints that cross files

- 24VAC enters on JP5 (WAGO 250-208, standard thermostat wiring): JP5.1 = C, JP5.2 = R, then W, Y, G on JP5.3-5, JP5.6 spare, millivolt TH/TH_TP on JP5.7-8. It may be a standalone transformer (millivolt furnace) or the furnace's own 24VAC (standard HVAC). Board GND is the bridge DC negative, not C. If C is earth-bonded (common on furnace transformers), board GND swings against earth, so nothing earth-referenced (such as a PC on JP6 USB) may be connected while powered that way.
- Rail voltages and ratings drive several parts together. Rectified 24VAC peaks at about 40V (26-30VAC unloaded). C8 and C12 are 100V, the TVS D2 (SMC50J48A) clamps at 61.7-64.5V, under U1's 65V rating, and C13 is 63V with a surge rating of at least 72V. Re-check all of these together when changing any one.
- U7 (AA28F SSR) is wired as hookup "A": TH (JP5.7) is pin 6, TH_TP (JP5.8) is pin 4, and pin 5 is no-connect. Its footprint is the project's `Toward_AA28F_SMD-6`, built to the datasheet land pattern. KiCad's SMDIP-6 does not match. Keep copper out between its pad rows.
- W/Y/G are switched from R by PhotoMOS U8/U9/U10 (AQY212GHAZ, 60V abs max), each with an SMAJ40CA TVS across the output. Changing the 24VAC input spec or the TVS means re-checking the clamp against 60V.
- The display is a 3.5" ILI9488 SPI module with XPT2046 touch. The 1A buck budget (about 700mA worst case) assumes it, so a larger display backlight can break it. Leave JP4.9 (display SDO) unconnected, because it does not tri-state and would fight touch MISO.
