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

// From 100 µg/m³ on (99.95 rounds up to 100.0), the decimal would push a bold value into its label.
inline std::string format_pm(float val) { return format_sensor(val >= 99.95f ? "%.0f" : "%.1f", val); }

static const int AQ_HEADER_Y = 2;

inline void draw_header(esphome::display::Display &it, esphome::ESPTime current_time,
                        esphome::image::Image *icon_instead_of_date = nullptr) {
  using esphome::display::ImageAlign;
  using esphome::display::TextAlign;
  if (icon_instead_of_date != nullptr) {
    it.image(3, AQ_HEADER_Y, icon_instead_of_date, ImageAlign::TOP_LEFT, AQ_INK, AQ_PAPER);
  } else if (current_time.is_valid()) {
    it.strftime(3, AQ_HEADER_Y, montserrat_semibold_18, AQ_INK, AQ_T("%b %d", "%d.%m."), current_time);
  } else {
    it.print(3, AQ_HEADER_Y, montserrat_semibold_18, AQ_INK, "----");
  }
  if (current_time.is_valid()) {
    it.strftime(119, AQ_HEADER_Y, montserrat_semibold_18, AQ_INK, TextAlign::TOP_RIGHT, "%H:%M", current_time);
  } else {
    it.print(119, AQ_HEADER_Y, montserrat_semibold_18, AQ_INK, TextAlign::TOP_RIGHT, "--:--");
  }
}

inline void draw_row(esphome::display::Display &it, int y, const char *label, const std::string &value,
                     bool not_good) {
  using esphome::display::TextAlign;
  auto *font = not_good ? montserrat_bold_20 : montserrat_regular_20;
  it.print(4, y, font, AQ_INK, label);
  it.print(118, y, font, AQ_INK, TextAlign::TOP_RIGHT, value.c_str());
}

inline void draw_status(esphome::display::Display &it, const std::string &aqi_status) {
  it.print(61, 25, montserrat_semibold_24, AQ_INK, esphome::display::TextAlign::TOP_CENTER, aqi_status.c_str());
}

inline void draw_bottom_section(esphome::display::Display &it, const AQReadings &r, bool co2_not_good) {
  using esphome::display::TextAlign;
  it.line(8, 186, 114, 186, AQ_INK);
  auto *co2_font = co2_not_good ? montserrat_extrabold_14 : montserrat_semibold_14;
  it.print(4, 193, co2_font, AQ_INK, "CO2");
  // From 10000 ppm on, the unit would push a bold value into its label.
  const std::string co2 = format_sensor("%.0f", r.co2) + (r.co2 >= 10000 ? "" : " ppm");
  it.print(118, 193, co2_font, AQ_INK, TextAlign::TOP_RIGHT, co2.c_str());
  it.print(3, 216, montserrat_semibold_20, AQ_INK, format_sensor("%.1f°C", r.temp).c_str());
  it.print(119, 216, montserrat_semibold_20, AQ_INK, TextAlign::TOP_RIGHT, format_sensor("%.0f%%", r.hum).c_str());
}

inline void draw_detail_screen(esphome::display::Display &it, bool ventilate,
                               esphome::ESPTime current_time, const std::string &aqi_status,
                               const AQReadings &r) {
  const AQCauses causes = AQIAlgo::causes(r);
  it.fill(AQ_PAPER);
  draw_header(it, current_time, ventilate ? img_window_open_small : nullptr);
  draw_status(it, aqi_status);

  draw_row(it, 52, "PM1", format_pm(r.pm1), causes.pm1);
  draw_row(it, 73, "PM2.5", format_pm(r.pm25), causes.pm25);
  draw_row(it, 94, "PM4", format_pm(r.pm4), causes.pm4);
  draw_row(it, 115, "PM10", format_pm(r.pm10), causes.pm10);
  draw_row(it, 136, "VOC", format_sensor("%.0f", r.voc), causes.voc);
  draw_row(it, 157, "NOx", format_sensor("%.0f", r.nox), causes.nox);

  draw_bottom_section(it, r, causes.co2);
}

inline void draw_main_screen(esphome::display::Display &it, bool ventilate,
                             esphome::ESPTime current_time, const std::string &aqi_status,
                             const AQReadings &r) {
  using esphome::display::ImageAlign;
  using esphome::display::TextAlign;
  const AQCauses causes = AQIAlgo::causes(r);
  if (causes.count() > 1) {
    draw_detail_screen(it, ventilate, current_time, aqi_status, r);
    return;
  }

  it.fill(AQ_PAPER);
  draw_header(it, current_time);
  draw_status(it, aqi_status);

  // No icon while booting, so the checkmark never shows without data.
  if (AQIAlgo::has_data(r)) {
    it.image(61, 56, ventilate ? img_window_open : img_ok, ImageAlign::TOP_CENTER, AQ_INK, AQ_PAPER);
  }

  if (causes.co2) draw_row(it, 148, "CO2", format_sensor("%.0f", r.co2), true);
  if (causes.pm1) draw_row(it, 148, "PM1", format_pm(r.pm1), true);
  if (causes.pm25) draw_row(it, 148, "PM2.5", format_pm(r.pm25), true);
  if (causes.pm4) draw_row(it, 148, "PM4", format_pm(r.pm4), true);
  if (causes.pm10) draw_row(it, 148, "PM10", format_pm(r.pm10), true);
  if (causes.voc) draw_row(it, 148, "VOC", format_sensor("%.0f", r.voc), true);
  if (causes.nox) draw_row(it, 148, "NOx", format_sensor("%.0f", r.nox), true);

  // A bad CO2 value is already shown in bold below the icon.
  draw_bottom_section(it, r, false);
}
