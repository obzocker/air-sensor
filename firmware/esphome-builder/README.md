# ESPHome Builder firmware (SEN66 + 2.13" e-paper)

"The Everything Bagel" firmware, adapted for the ESPHome Builder in Home Assistant and for
ESPHome 2026.11 or newer (tested with 2026.11.1 on a XIAO ESP32-C6).

`air-quality-sensor.yaml` is the device config; `air-quality-sensor/` holds the C++ headers and
icons it includes.

Settings in the `substitutions:` at the top of the YAML:

- `language` selects German (`de`, default) or English (`en`) for the display texts and the values
  of the three "AQI ..." text sensors. German uses `02.12.` and a decimal comma, English `Dec 02`
  and a decimal point. Entity names in Home Assistant stay the same.
- `show_detail_page: "true"` alternates main and detail page every 15 s. With `"false"` (default)
  only the main page is shown, redrawn when the minute changes.

## Installing with the ESPHome Builder

1. Copy the folder `air-quality-sensor/` (four C++ headers, three PNG icons) into the ESPHome config
   folder, next to the device YAML files: `/homeassistant/esphome/` (File editor / Studio Code
   Server add-on) or `/config/esphome/` (older installs, Samba share).
2. In the ESPHome Builder, open the device, choose **Edit** and paste `air-quality-sensor.yaml`.
   Adjust `name`, `friendly_name`, `wifi.ap.ssid` and the `!secret` names to your device.
   **Save**, then **Install → Wirelessly**.
3. Optional: set `entity_id` of `ha_outdoor_pm25` / `ha_outdoor_co2` to your own outdoor sensors.
   If those entities don't exist, the advice uses indoor values only.

## Display

- **Main page:** date and time, status, icon, CO2, temperature (one decimal) and humidity.
  Below the icon, an action and its reason appear only when needed (a CO2 reason is left out
  because CO2 has its own row):
  - *Ventilate* / *Jetzt lüften* (open window icon): CO2 > 1500 ppm regardless of PM2.5, or
    PM2.5 ≤ 35 µg/m³ with CO2 > 1000 ppm or VOC index ≥ 150.
  - *Stay Closed* / *Fenster zu* (closed window icon): ventilating or "consider venting" would be
    advised, but an outdoor sensor reports a higher PM2.5 or CO2 value than indoors.
  - Otherwise the icon is a checkmark. Purifier, too dry, too humid and "consider venting" advice
    appears only in the Home Assistant sensor "AQI Recommended Action".
- **Detail page** (optional): PM1/2.5/4/10, temperature, humidity, CO2, VOC and NOx.
- Until the first readings arrive, values show as `--` and no icon is drawn; until the clock is
  synced, date and time show `----` and `--:--`.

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
- Larger date/time, CO2 on the main page, `closed_window.png` added, purifier icon removed.
- The XIAO ESP32-C6 external-antenna switch (GPIO3/GPIO14) is not included; add it back only
  if an external antenna is connected.
