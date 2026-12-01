#pragma once
#include <cmath>
#include <cstdio>
#include <string>
#include "aqi_algo.h"

// 122 x 250 px portrait layout for the 2.13" e-paper (`epaper_spi`).
// ESPHome declares the YAML font and image ids in main.cpp before including this header.

static const Color AQ_PAPER = Color(255, 255, 255);
static const Color AQ_INK = Color(0, 0, 0);

// Formats a value; "--" while the sensor boots (NaN). German uses a decimal comma.
inline std::string format_sensor(const char *format, float val) {
  if (std::isnan(val)) {
    return "--";
  }
  char buf[32];
  std::snprintf(buf, sizeof(buf), format, val);
  std::string out(buf);
#ifdef AQ_LANG_DE
  for (auto &c : out) {
    if (c == '.') c = ',';
  }
#endif
  return out;
}

static const int AQ_HEADER_Y = 2;

inline void draw_header(esphome::display::Display &it, esphome::ESPTime current_time) {
  using esphome::display::TextAlign;
  if (current_time.is_valid()) {
    it.strftime(3, AQ_HEADER_Y, montserrat_18, AQ_INK, AQ_T("%b %d", "%d.%m."), current_time);
    it.strftime(119, AQ_HEADER_Y, montserrat_18, AQ_INK, TextAlign::TOP_RIGHT, "%H:%M", current_time);
  } else {
    it.print(3, AQ_HEADER_Y, montserrat_18, AQ_INK, "----");
    it.print(119, AQ_HEADER_Y, montserrat_18, AQ_INK, TextAlign::TOP_RIGHT, "--:--");
  }
}

// display_action is one of the AQ_DISPLAY_* values (see aqi_algo.h).
inline void draw_main_screen(esphome::display::Display &it, int display_action,
                             esphome::ESPTime current_time, const std::string &aqi_status,
                             const std::string &aqi_reason, float temp, float hum, float co2) {
  using esphome::display::ImageAlign;
  using esphome::display::TextAlign;
  it.fill(AQ_PAPER);
  draw_header(it, current_time);

  it.print(61, 25, montserrat_24, AQ_INK, TextAlign::TOP_CENTER, aqi_status.c_str());

  auto *icon = img_ok;
  const char *action = nullptr;
  switch (display_action) {
    case AQ_DISPLAY_VENTILATE:
      icon = img_window_open;
      action = AQ_T("Ventilate", "Jetzt lüften");
      break;
    case AQ_DISPLAY_KEEP_CLOSED:
      icon = img_window_closed;
      action = AQ_T("Stay Closed", "Fenster zu");
      break;
    default:
      break;
  }

  // No icon until the first CO2 reading, so the checkmark never shows without data.
  if (!std::isnan(co2)) {
    it.image(61, 56, icon, ImageAlign::TOP_CENTER, AQ_INK, AQ_PAPER);
  }
  if (action != nullptr) {
    it.print(61, 140, montserrat_20, AQ_INK, TextAlign::TOP_CENTER, action);
    // The CO2 row below already shows the reading.
    if (!aqi_reason.starts_with("CO2")) {
      it.print(61, 164, montserrat_14, AQ_INK, TextAlign::TOP_CENTER, aqi_reason.c_str());
    }
  }

  it.line(8, 186, 114, 186, AQ_INK);

  it.print(4, 193, montserrat_14, AQ_INK, "CO2");
  it.print(118, 193, montserrat_14, AQ_INK, TextAlign::TOP_RIGHT, (format_sensor("%.0f", co2) + " ppm").c_str());

  it.print(4, 216, montserrat_20, AQ_INK, format_sensor("%.1f°C", temp).c_str());
  it.print(118, 216, montserrat_20, AQ_INK, TextAlign::TOP_RIGHT, format_sensor("%.0f%%", hum).c_str());
}

inline void draw_detail_screen(esphome::display::Display &it, esphome::ESPTime current_time,
                               float temp, float hum, float pm1, float pm25, float pm4,
                               float pm10, float co2, float voc, float nox) {
  using esphome::display::TextAlign;
  it.fill(AQ_PAPER);
  draw_header(it, current_time);

  auto row = [&it](int y, const char *label, const std::string &value) {
    it.print(4, y, montserrat_20, AQ_INK, label);
    it.print(119, y, montserrat_20, AQ_INK, TextAlign::TOP_RIGHT, value.c_str());
  };

  row(26, "PM1", format_sensor("%.1f", pm1));
  row(48, "PM2.5", format_sensor("%.1f", pm25));
  row(70, "PM4", format_sensor("%.1f", pm4));
  row(92, "PM10", format_sensor("%.1f", pm10));

  it.line(8, 117, 114, 117, AQ_INK);

  it.print(4, 122, thermometer, AQ_INK, "\U0000e1ff");
  it.print(119, 122, montserrat_20, AQ_INK, TextAlign::TOP_RIGHT, format_sensor("%.1f °C", temp).c_str());
  it.print(4, 148, droplet, AQ_INK, "\U0000f87e");
  it.print(119, 148, montserrat_20, AQ_INK, TextAlign::TOP_RIGHT, format_sensor("%.0f  %%", hum).c_str());

  it.line(8, 174, 114, 174, AQ_INK);

  row(179, "CO2", format_sensor("%.0f", co2));
  row(202, "VOC", format_sensor("%.0f", voc));
  row(225, "NOx", format_sensor("%.0f", nox));
}
