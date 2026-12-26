#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

// English by default, German when lang_de.h is included first.
#ifdef AQ_LANG_DE
#define AQ_T(en, de) de
#else
#define AQ_T(en, de) en
#endif

// Ordered from best to worst
enum AQLevel { AQ_EXCELLENT, AQ_GOOD, AQ_MODERATE, AQ_FAIR, AQ_POOR };

inline const char *aq_level_name(AQLevel level) {
  switch (level) {
    case AQ_POOR:
      return AQ_T("Poor", "Schlecht");
    case AQ_FAIR:
      return AQ_T("Fair", "Mäßig");
    case AQ_MODERATE:
      return AQ_T("Moderate", "Mittel");
    case AQ_GOOD:
      return AQ_T("Good", "Gut");
    default:
      return AQ_T("Excellent", "Sehr gut");
  }
}

// Tier limits of the Home Assistant air-quality-card (KadenThomp36), so display and card agree:
// a value that reaches a limit is Good, Moderate, Fair, Poor. NaN counts as Excellent.
inline AQLevel aq_level(float value, const float (&limits)[4]) {
  int level = AQ_EXCELLENT;
  while (level < AQ_POOR && value >= limits[level]) level++;
  return AQLevel(level);
}

static const float AQ_CO2_LIMITS[4] = {600, 800, 1000, 1500};
static const float AQ_PM1_LIMITS[4] = {5, 15, 25, 35};
static const float AQ_PM25_LIMITS[4] = {5, 15, 25, 35};
static const float AQ_PM4_LIMITS[4] = {10, 25, 37.5, 50};
static const float AQ_PM10_LIMITS[4] = {15, 45, 75, 150};
static const float AQ_VOC_INDEX_LIMITS[4] = {100, 150, 250, 400};
static const float AQ_NOX_INDEX_LIMITS[4] = {5, 20, 150, 300};

struct AQReadings {
  float temp, hum, pm1, pm25, pm4, pm10, co2, voc, nox;
};

struct AQLevels {
  AQLevel co2, pm1, pm25, pm4, pm10, voc, nox;

  explicit AQLevels(const AQReadings &r)
      : co2(aq_level(r.co2, AQ_CO2_LIMITS)),
        pm1(aq_level(r.pm1, AQ_PM1_LIMITS)),
        pm25(aq_level(r.pm25, AQ_PM25_LIMITS)),
        pm4(aq_level(r.pm4, AQ_PM4_LIMITS)),
        pm10(aq_level(r.pm10, AQ_PM10_LIMITS)),
        voc(aq_level(r.voc, AQ_VOC_INDEX_LIMITS)),
        nox(aq_level(r.nox, AQ_NOX_INDEX_LIMITS)) {}

  AQLevel worst() const { return std::max({co2, pm1, pm25, pm4, pm10, voc, nox}); }
};

struct AQCauses {
  bool co2 = false;
  bool pm1 = false;
  bool pm25 = false;
  bool pm4 = false;
  bool pm10 = false;
  bool voc = false;
  bool nox = false;
  int count() const { return co2 + pm1 + pm25 + pm4 + pm10 + voc + nox; }
};

struct AQIAdvice {
  std::string status;
  std::string action;
  std::string reason;
  bool ventilate = false;  // the display shows an open window
};

class AQIAlgo {
 public:
  static AQIAdvice get_advice(const AQReadings &r) {
    if (!has_data(r)) {
      return {AQ_T("Starting", "Startet"), AQ_T("No Data", "Keine Daten"),
              AQ_T("Please Wait...", "Bitte warten...")};
    }

    const AQLevels levels(r);
    const char *status = aq_level_name(levels.worst());

    static const char *const PM_UNIT = AQ_T("ug/m3", "µg/m³");
    const struct {
      const char *name;
      float value;
      const char *unit;
      AQLevel level;
    } pollutants[] = {
        {"CO2", r.co2, "ppm", levels.co2},
        {"PM2.5", r.pm25, PM_UNIT, levels.pm25},
        {"PM10", r.pm10, PM_UNIT, levels.pm10},
        {"PM4", r.pm4, PM_UNIT, levels.pm4},
        {"PM1", r.pm1, PM_UNIT, levels.pm1},
        {AQ_T("NOx Index", "NOx-Index"), r.nox, "", levels.nox},
        {AQ_T("VOC Index", "VOC-Index"), r.voc, "", levels.voc},
    };
    auto reason_at = [&](AQLevel level) -> std::string {
      for (const auto &p : pollutants) {
        if (p.level >= level) return make_reason(p.name, p.value, p.unit);
      }
      return "";
    };

    const std::string urgent = reason_at(AQ_POOR);
    if (!urgent.empty()) return {status, AQ_T("Urgent Vent", "Jetzt lüften"), urgent, true};

    static const char *const VENTILATE = AQ_T("Ventilate", "Lüften");
    if (levels.pm25 >= AQ_FAIR && levels.co2 >= AQ_FAIR) {
      return {status, VENTILATE, AQ_T("PM & CO2 High", "PM & CO2 hoch"), true};
    }
    const std::string elevated = reason_at(AQ_FAIR);
    if (!elevated.empty()) return {status, VENTILATE, elevated, true};
    // Sensirion calls a VOC index from 150 on actionable.
    if (levels.voc >= AQ_MODERATE) {
      return {status, VENTILATE, make_reason(AQ_T("VOC Index", "VOC-Index"), r.voc, ""), true};
    }

    if (r.hum < 30 || r.hum >= 60) {
      return {status, r.hum < 30 ? AQ_T("Too Dry", "Zu trocken") : AQ_T("Too Humid", "Zu feucht"),
              make_reason(AQ_T("Humidity", "Feuchte"), r.hum, "%")};
    }

    const std::string moderate = reason_at(AQ_MODERATE);
    if (!moderate.empty()) return {status, AQ_T("Cons. Vent", "Evtl. lüften"), moderate};

    return {status, AQ_T("No Actions", "Alles gut"), AQ_T("Optimal Air", "Optimale Luft")};
  }

  // NaN: sensors still booting
  static bool has_data(const AQReadings &r) {
    return !std::isnan(r.co2) && !std::isnan(r.pm25) && !std::isnan(r.voc) && !std::isnan(r.hum);
  }

  static AQCauses causes(const AQReadings &r) {
    if (!has_data(r)) return {};
    const AQLevels l(r);
    return {l.co2 >= AQ_MODERATE, l.pm1 >= AQ_MODERATE,  l.pm25 >= AQ_MODERATE, l.pm4 >= AQ_MODERATE,
            l.pm10 >= AQ_MODERATE, l.voc >= AQ_MODERATE, l.nox >= AQ_MODERATE};
  }

 private:
  static std::string make_reason(const char *name, float value, const char *unit) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), AQ_T("%s at %.0f%s", "%s: %.0f%s"), name, value, unit);
    return buf;
  }
};
