# ESPHome Builder firmware (SEN66 + 2.13" e-paper)

"The Everything Bagel" firmware, adapted for the ESPHome Builder in Home Assistant and for
ESPHome 2026.11 or newer (tested with 2026.11.1 on a XIAO ESP32-C6).

`air-quality-sensor.yaml` is the device config; `air-quality-sensor/` holds the C++ headers and
icons it includes.

Settings in the `substitutions:` at the top of the YAML:

- `language` selects German (`de`, default) or English (`en`) for the display texts and the values
  of the three "AQI ..." text sensors. German uses `02.12.` and a decimal comma, English `Dec 02`
  and a decimal point. Entity names in Home Assistant stay the same.
- `show_detail_page: "true"` alternates main and detail page every 15 s.
  With `"false"` (default) there is no alternation and the main page is redrawn when the minute changes; it still turns into the detail page while several readings are not good.

## Installing with the ESPHome Builder

1. Copy the folder `air-quality-sensor/` (four C++ headers, three PNG icons) into the ESPHome config
   folder, next to the device YAML files: `/homeassistant/esphome/` (File editor / Studio Code
   Server add-on) or `/config/esphome/` (older installs, Samba share).
2. In the ESPHome Builder, open the device, choose **Edit** and paste `air-quality-sensor.yaml`.
   Adjust `name`, `friendly_name`, `wifi.ap.ssid` and the `!secret` names to your device.
   **Save**, then **Install → Wirelessly**.

## Display

- **Main page:** date and time, status, icon, then CO2, temperature (one decimal) and humidity.
  The icon shows the advice:
  - Open window: ventilate.
    That is any reading that is *Fair* / *Mäßig* or worse, or VOC index ≥ 150.
    There is no outdoor sensor, so high PM2.5 is assumed to come from indoors (cooking, candles); with smoke outside, keep the window closed.
  - Otherwise a checkmark.
    Too dry, too humid and "consider venting" advice appears only in the Home Assistant sensor "AQI Recommended Action".

  A reading that is not good is shown in bold below the icon.
  Not good means *Moderate* / *Mittel* or worse, see [Levels](#levels).
  The page's text is set in Montserrat semi-bold for readability on e-paper.
- **Detail page:** status, PM1/2.5/4/10, VOC and NOx, with the main page's bottom section (CO2, temperature, humidity).
  Rows are regular, readings that are not good bold, including the CO2 row.
  While ventilating is advised, a small open-window icon takes the place of the date.
  The page replaces the main page while more than one reading is not good, and alternates with it when `show_detail_page` is `"true"`.
- PM values from 100 µg/m³ on are shown without a decimal, and CO2 from 10000 ppm on without its unit, so they fit next to their label in bold.
- Each reading shows `--` until it arrives.
  Status, icon and bold readings wait for CO2, PM2.5, VOC and humidity.
  Until the clock is synced, date and time show `----` and `--:--`.

## Levels

The levels are the defaults of the Home Assistant [air-quality-card](https://github.com/KadenThomp36/air-quality-card) (v2.14.0), so the display and the card agree.
A reading has a level from the given value on; the status is the worst level of all readings.

| Reading | Good / Gut | Moderate / Mittel (bold) | Fair / Mäßig (bold) | Poor / Schlecht (bold) |
|---|---|---|---|---|
| CO2 (ppm) | 600 | 800 | 1000 | 1500 |
| PM1, PM2.5 (µg/m³) | 5 | 15 | 25 | 35 |
| PM4 (µg/m³) | 10 | 25 | 37.5 | 50 |
| PM10 (µg/m³) | 15 | 45 | 75 | 150 |
| VOC index | 100 | 150 | 250 | 400 |
| NOx index | 5 | 20 | 150 | 300 |

- The card only counts the sensors configured in it, so add all of them.
- If the card overrides thresholds (`co2_thresholds` etc.), change the limits in `aqi_algo.h` to match.
- On a single reading the card says *Elevated* / *Erhöht* where its overall status says *Fair* / *Akzeptabel*.
- The German names differ from the card's: its *Ausgezeichnet*, *Mäßig* and *Akzeptabel* are *Sehr gut*, *Mittel* and *Mäßig* on the display.

## Simulator

`simulator/simulate.py` renders the pages for a set of example readings to PNG files, without a device.
It compiles the real `aqi_algo.h` and `display_renderer.h` against a small mock of the ESPHome display API (`simulator/esphome_mock.h`), via the `ziglang` package, so no system compiler is needed.
It draws the result with the fonts, glyph sets and icons from the YAML:

```sh
uv run simulator/simulate.py            # both languages, writes simulator/out/
uv run simulator/simulate.py --lang de
```

It warns about glyphs missing from a font, text that runs off the display and texts closer than 3 px to each other.
The example readings are the `SCENES` list in `simulate.py`.

## Changes compared to `The Everything Bagel/`

- Display driver migrated from the deprecated `waveshare_epaper` (to be removed in ESPHome 2027.5.0)
  to `epaper_spi` (`model: waveshare-2.13in-v3`). `epaper_spi` uses real colours (white = paper,
  black = ink), so the renderer's colours are swapped and icons get an explicit white background.
  `full_update_every: 30` does a full refresh on every 30th update and partial refreshes in between.
- Only the script `refresh_display` updates the display, and it waits for a running refresh to
  finish; this fixes the `epaper_spi` error "Display already in state ...".
- The advice is recalculated when the CO2 value arrives. The SEN66 publishes CO2 last, so the advice
  uses the readings of one measurement instead of mixing in the previous one.
- Images use `image: - platform: file` instead of the `defaults:`/`images:` block.
- SEN66 keys renamed: `voc` → `voc_index`, `nox` → `nox_index` (the old keys are no longer accepted).
- Larger date/time, CO2 on the main page, purifier icon removed.
- Action texts below the icon removed; readings that are not good are shown in bold instead, on the detail page when there are several.
  The Material Symbols icon fonts are no longer needed.
- No air purifier advice and no outdoor sensors: high PM2.5 also advises ventilating.
- The XIAO ESP32-C6 external-antenna switch (GPIO3/GPIO14) is not included; add it back only
  if an external antenna is connected.
