# BOM notes

Changes to `jlcpcb_air_quality_bom.csv` (and the matching `LCSC Part no.` fields in
`ePaperBreakout.kicad_sch` / `ePaperBreakout.kicad_pcb`) that differ from the original
FeatureNAB/air-sensor files, with the reasoning behind them.

## C1, C2, C3, C7–C13: C96446 (10 µF) → C15849 (1 µF)

| | Before | After |
|---|---|---|
| LCSC part | C96446 – Samsung CL10A106MA8NRNC | **C15849 – Samsung CL10A105KB8NNNC** |
| Value | **10 µF** 25 V X5R ±20 % 0603 | **1 µF** 50 V X5R ±10 % 0603 |
| JLCPCB library | Basic | Basic |

**Why:** the schematic value of these capacitors has always been **"1uF 25V"**, but the
attached LCSC part number pointed to a **10 µF** part. Only the part number was wrong; the
design intent was 1 µF. All available reference designs for this display use 1 µF on these
rails, and none uses 10 µF:

| Net (FPC pin) | Ref. | Good Display GDEY0213B74 reference circuit | Seeed ePaper Breakout Board | Waveshare 2.13" e-Paper HAT |
|---|---|---|---|---|
| VSH2 (5) | C1 | 1 µF / 25 V | 1 µF | 1 µF |
| pin 4 | C2 | NC on this panel | 1 µF | 1 µF |
| 3V3 | C3 | 1 µF / 25 V (VCI) | 1 µF | 100 nF |
| VDD (18) | C7 | 1 µF / 25 V | 1 µF | 1 µF |
| VPP (19) | C8 | – (no capacitor shown) | 1 µF | 1 µF |
| VSH1 (20) | C9 | 1 µF / 25 V | 1 µF | 1 µF |
| VGH (21) | C10 | 1 µF / 25 V | 1 µF | 1 µF |
| VSL (22) | C11 | 1 µF / 25 V | 1 µF | 1 µF |
| VGL (23) | C12 | 1 µF / 25 V | 1 µF | 1 µF |
| VCOM (24) | C13 | 1 µF / 25 V | 1 µF | 1 µF |

This board is a near-copy of Seeed's ePaper Breakout Board (same reference designators and the
same C4/C5/C6, D1–D3 B0540W, L1 10 µH, Q1 Si1304BDL, R3 0.47 Ω, R4 10 kΩ), which uses 1 µF
0603 for all of C1, C2, C3 and C7–C13.

Possible downsides of 10 µF on these rails, none verified on hardware: slower rise and
discharge of the high-voltage rails (booster/power-on timeouts, longer residual voltage on
the panel after power-off), higher inrush from the 3V3 rail, and operation outside the
datasheet's specified capacitance on the controller's VDD regulator output. C15849's 50 V
rating also gives more margin than the 25 V specified by Good Display on the ±15–20 V rails.

Sources (checked 2026-11-22):
- Good Display GDEY0213B74 datasheet, p. 29 "Reference Circuit":
  https://files.seeedstudio.com/wiki/Other_Display/213-epaper/GDEY0213B74.pdf
  (linked from Seeed's display datasheet https://files.seeedstudio.com/Bazaar/product_pdf/104990845.pdf)
- Seeed ePaper Breakout Board Eagle schematic (`epaperIO.sch`):
  https://files.seeedstudio.com/wiki/eInk/xiao-expansion/epaperIO.zip
  (from https://wiki.seeedstudio.com/XIAO-eInk-Expansion-Board)
- Waveshare 2.13inch e-Paper HAT schematic:
  https://files.waveshare.com/upload/5/57/2.13inch_e-Paper_HAT_Schematic.pdf

Note: Good Display's reference circuit uses a 47 µH inductor and a 2.2 Ω RESE resistor, while
this board (like Seeed's breakout) uses 10 µH (L1) and 0.47 Ω (R3). These were left unchanged.

## R1, R2: C2907034 (0603) → C2906869 (0402)

The footprint is 0402, but the part number pointed to the 0603 version, which JLCPCB flagged as
unsolderable (FeatureNAB/air-sensor#4). C2906869 is FOJAN FRC0402F4701TS, 4.7 kΩ ±1 % 0402.

## Applied only in the JLCPCB order (not in these files)

- **C6:** C5969204 (100 nF 100 V, only 7 in stock on 2026-11-22) replaced in the order by
  **C14663** (YAGEO CC0603KRX7R9BB104, 100 nF 50 V X7R 0603, Basic). C6 decouples 3V3.
- **Placement rotations:** `jlcpcb_air_quality_positions.csv` uses KiCad orientations, which do
  not match JLCPCB's part models for several parts. Corrected in JLCPCB's placement viewer:
  C4 +180° (tantalum was reversed; the hand-edited 270° is wrong, KiCad's 90° is right),
  D1/D2/D3 +180° (diodes reversed), J3/J4 −90°, Q1 −90°, J2 +180° (J2 still shows a ~1.5–2 mm
  model offset that JLCPCB's engineers need to adjust).
