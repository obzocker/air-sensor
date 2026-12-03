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

// WHO 2021 based thresholds; the level rises above each limit: Good, Moderate, Fair, Poor
inline AQLevel aq_level(float value, const float (&limits)[4]) {
  int level = AQ_EXCELLENT;
  while (level < AQ_POOR && value > limits[level]) level++;
  return AQLevel(level);
}

inline AQLevel aq_co2_level(float co2) {
  static const float LIMITS[4] = {600, 800, 1000, 1500};
  return aq_level(co2, LIMITS);
}

inline AQLevel aq_pm25_level(float pm25) {
  static const float LIMITS[4] = {5, 15, 25, 35};
  return aq_level(pm25, LIMITS);
}

// Sensirion VOC Index is normal at 100. >=150 is Elevated/Actionable.
static const float AQ_VOC_ELEVATED = 150;

// The index is relative to the room's recent history, so it can only raise the status to Moderate.
// The SEN66 reports it in 0.1 steps; rounded like the display, a shown 150 always counts.
inline AQLevel aq_voc_level(float voc_index) {
  return std::round(voc_index) >= AQ_VOC_ELEVATED ? AQ_MODERATE : AQ_EXCELLENT;
}

struct AQReadings {
  float temp, hum, pm1, pm25, pm4, pm10, co2, voc, nox;
};

struct AQCauses {
  bool co2 = false;
  bool pm25 = false;
  bool voc = false;
  int count() const { return co2 + pm25 + voc; }
};

struct AQIAdvice {
  std::string status;
  std::string action;
  std::string reason;
  bool ventilate = false;  // the display shows an open window
};

class AQIAlgo {
 public:
  static AQIAdvice get_advice(float co2, float pm25, float voc_index, float humidity) {
    if (!has_data(co2, pm25, voc_index, humidity)) {
      return {AQ_T("Starting", "Startet"), AQ_T("No Data", "Keine Daten"),
              AQ_T("Please Wait...", "Bitte warten...")};
    }

    AQIAdvice advice;
    advice.status = aq_level_name(std::max({aq_co2_level(co2), aq_pm25_level(pm25), aq_voc_level(voc_index)}));

    auto make_reason = [](const char *prefix, float val, const char *suffix) {
      char buf[64];
      std::snprintf(buf, sizeof(buf), AQ_T("%s at %.0f%s", "%s: %.0f%s"), prefix, val, suffix);
      return std::string(buf);
    };

    static const char *const ACT_URGENT_VENT = AQ_T("Urgent Vent", "Jetzt lüften");
    static const char *const ACT_VENTILATE = AQ_T("Ventilate", "Lüften");
    static const char *const ACT_TOO_DRY = AQ_T("Too Dry", "Zu trocken");
    static const char *const ACT_TOO_HUMID = AQ_T("Too Humid", "Zu feucht");
    static const char *const ACT_CONS_VENT = AQ_T("Cons. Vent", "Evtl. lüften");
    static const char *const ACT_NONE = AQ_T("No Actions", "Alles gut");

    static const char *const PM_UNIT = AQ_T("ug/m3", "µg/m³");
    static const char *const HUMIDITY = AQ_T("Humidity", "Feuchte");
    static const char *const VOC_IDX = AQ_T("VOC Index", "VOC-Index");

    // Action and reason: the first matching rule wins
    if (co2 > 1500) {
      advice.action = ACT_URGENT_VENT;
      advice.reason = make_reason("CO2", co2, "ppm");
    } else if (pm25 > 35) {
      advice.action = ACT_URGENT_VENT;
      advice.reason = make_reason("PM2.5", pm25, PM_UNIT);
    } else if (aq_voc_level(voc_index) >= AQ_MODERATE) {
      advice.action = ACT_VENTILATE;
      advice.reason = make_reason(VOC_IDX, voc_index, "");
    } else if (pm25 > 25 && co2 > 1000) {
      advice.action = ACT_VENTILATE;
      advice.reason = AQ_T("PM & CO2 High", "PM & CO2 hoch");
    } else if (pm25 > 25) {
      advice.action = ACT_VENTILATE;
      advice.reason = make_reason("PM2.5", pm25, PM_UNIT);
    } else if (co2 > 1000) {
      advice.action = ACT_VENTILATE;
      advice.reason = make_reason("CO2", co2, "ppm");
    } else if (humidity < 30 || humidity > 60) {
      advice.action = humidity < 30 ? ACT_TOO_DRY : ACT_TOO_HUMID;
      advice.reason = make_reason(HUMIDITY, humidity, "%");
    } else if (co2 > 800) {
      advice.action = ACT_CONS_VENT;
      advice.reason = make_reason("CO2", co2, "ppm");
    } else if (pm25 > 15) {
      advice.action = ACT_CONS_VENT;
      advice.reason = make_reason("PM2.5", pm25, PM_UNIT);
    } else {
      advice.action = ACT_NONE;
      advice.reason = AQ_T("Optimal Air", "Optimale Luft");
    }

    advice.ventilate = advice.action == ACT_URGENT_VENT || advice.action == ACT_VENTILATE;
    return advice;
  }

  // NaN: sensors still booting
  static bool has_data(float co2, float pm25, float voc_index, float humidity) {
    return !std::isnan(co2) && !std::isnan(pm25) && !std::isnan(voc_index) && !std::isnan(humidity);
  }

  static AQCauses causes(const AQReadings &r) {
    if (!has_data(r.co2, r.pm25, r.voc, r.hum)) return {};
    return {aq_co2_level(r.co2) >= AQ_MODERATE, aq_pm25_level(r.pm25) >= AQ_MODERATE, aq_voc_level(r.voc) >= AQ_MODERATE};
  }
};
