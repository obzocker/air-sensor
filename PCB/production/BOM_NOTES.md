# BOM notes

LCSC part changes in `jlcpcb_air_quality_bom.csv` and the matching `LCSC Part no.` fields in
`ePaperBreakout.kicad_sch` / `ePaperBreakout.kicad_pcb`, compared with the original
FeatureNAB/air-sensor files.

## C1, C2, C3, C7–C13: C96446 (10 µF) → C15849 (1 µF)

- Before: C96446, Samsung CL10A106MA8NRNC, 10 µF 25 V X5R ±20 % 0603
- After: C15849, Samsung CL10A105KB8NNNC, 1 µF 50 V X5R ±10 % 0603

Both are JLCPCB Basic parts. The schematic value of these capacitors is "1uF 25V", but the LCSC
part number pointed to a 10 µF part. None of the three reference designs for this display uses 10
µF on these nets; nearly all positions are 1 µF:

| Net (FPC pin) | Ref. | Good Display (25 V) | Seeed | Waveshare |
|---|---|---|---|---|
| VSH2 (5) | C1 | 1 µF | 1 µF | 1 µF |
| pin 4 | C2 | NC | 1 µF | 1 µF |
| 3V3 | C3 | 1 µF (VCI) | 1 µF | 100 nF |
| VDD (18) | C7 | 1 µF | 1 µF | 1 µF |
| VPP (19) | C8 | none | 1 µF | 1 µF |
| VSH1 (20) | C9 | 1 µF | 1 µF | 1 µF |
| VGH (21) | C10 | 1 µF | 1 µF | 1 µF |
| VSL (22) | C11 | 1 µF | 1 µF | 1 µF |
| VGL (23) | C12 | 1 µF | 1 µF | 1 µF |
| VCOM (24) | C13 | 1 µF | 1 µF | 1 µF |

This board is a near-copy of Seeed's ePaper Breakout Board: same reference designators and the
same C4/C5/C6, D1–D3 (B0540W), L1 (10 µH), Q1 (Si1304BDL), R3 (0.47 Ω) and R4 (10 kΩ).

Not tested on hardware, but 10 µF could cause slower rise and discharge of the high-voltage rails
(power-on timeouts, residual voltage on the panel after power-off), higher inrush on 3V3, and a
capacitance on the controller's VDD regulator output other than the 1 µF the datasheet specifies.
C15849's 50 V rating gives more margin than the 25 V Good Display specifies on the ±15–20 V rails.

L1 and R3 match Seeed's breakout and were left unchanged; Good Display's reference circuit uses
47 µH and a 2.2 Ω RESE resistor.

Sources (checked 2026-11-22):
- Good Display GDEY0213B74 datasheet, p. 29 "Reference Circuit":
  https://files.seeedstudio.com/wiki/Other_Display/213-epaper/GDEY0213B74.pdf
  (linked from Seeed's display datasheet https://files.seeedstudio.com/Bazaar/product_pdf/104990845.pdf)
- Seeed ePaper Breakout Board Eagle schematic (`epaperIO.sch`):
  https://files.seeedstudio.com/wiki/eInk/xiao-expansion/epaperIO.zip
  (from https://wiki.seeedstudio.com/XIAO-eInk-Expansion-Board)
- Waveshare 2.13inch e-Paper HAT schematic:
  https://files.waveshare.com/upload/5/57/2.13inch_e-Paper_HAT_Schematic.pdf

## R1, R2: C2907034 (0603) → C2906869 (0402)

The footprint is 0402, but the part number pointed to the 0603 version, which JLCPCB flagged as
unsolderable (FeatureNAB/air-sensor#4). C2906869 is FOJAN FRC0402F4701TS, 4.7 kΩ ±1 % 0402.

## Applied only in the JLCPCB order (not in these files)

- C6: ordered as C14663 (YAGEO CC0603KRX7R9BB104, 100 nF 50 V X7R 0603, Basic), because
  C5969204 (100 nF 100 V) had only 7 in stock on 2026-11-22. C6 decouples 3V3.
- Placement rotations: those in `jlcpcb_air_quality_positions.csv` don't match JLCPCB's part
  models, so these offsets were applied in JLCPCB's placement viewer:
  - C4 +180° (from the file's 270° to KiCad's 90°, for correct tantalum polarity)
  - D1/D2/D3 +180° (diodes reversed)
  - J3/J4 −90°, Q1 −90°
  - J2 +180°; its model still sits ~1.5–2 mm off, left for JLCPCB's engineers to fix
