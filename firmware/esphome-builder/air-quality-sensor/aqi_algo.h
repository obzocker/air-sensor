#pragma once
#include <cmath>
#include <cstdio>
#include <string>

// English by default, German when lang_de.h is included first.
#ifdef AQ_LANG_DE
#define AQ_T(en, de) de
#else
#define AQ_T(en, de) en
#endif

// What the main page shows below the icon (the HA text sensors keep the detailed action)
enum AQDisplayAction {
  AQ_DISPLAY_NONE = 0,  // also for "consider venting", purifier, too dry/humid
  AQ_DISPLAY_VENTILATE = 1,
  AQ_DISPLAY_KEEP_CLOSED = 2,  // outdoor air is worse
};

struct AQIAdvice {
  std::string status;
  std::string action;
  std::string reason;
  AQDisplayAction display = AQ_DISPLAY_NONE;
};

class AQIAlgo {
 public:
  static AQIAdvice get_advice(float co2, float pm25, float voc_index, float humidity,
                              float outdoor_co2, float outdoor_pm25) {
    // NaN: sensors still booting
    if (std::isnan(co2) || std::isnan(pm25) || std::isnan(voc_index) || std::isnan(humidity)) {
      return {AQ_T("Starting", "Startet"), AQ_T("No Data", "Keine Daten"),
              AQ_T("Please Wait...", "Bitte warten...")};
    }

    AQIAdvice advice;

    // Overall status (WHO 2021 based thresholds)
    if (co2 > 1500 || pm25 > 35) {
      advice.status = AQ_T("Poor", "Schlecht");
    } else if (co2 > 1000 || pm25 > 25) {
      advice.status = AQ_T("Fair", "Mäßig");
    } else if (co2 > 800 || pm25 > 15) {
      advice.status = AQ_T("Moderate", "Mittel");
    } else if (co2 > 600 || pm25 > 5) {
      advice.status = AQ_T("Good", "Gut");
    } else {
      advice.status = AQ_T("Excellent", "Sehr gut");
    }

    auto make_reason = [](const char *prefix, float val, const char *suffix) {
      char buf[64];
      std::snprintf(buf, sizeof(buf), AQ_T("%s at %.0f%s", "%s: %.0f%s"), prefix, val, suffix);
      return std::string(buf);
    };

    static const char *const ACT_URGENT_VENT = AQ_T("Urgent Vent", "Jetzt lüften");
    static const char *const ACT_PURIFIER = AQ_T("Run Purifier", "Luftreiniger");
    static const char *const ACT_VENTILATE = AQ_T("Ventilate", "Lüften");
    static const char *const ACT_TOO_DRY = AQ_T("Too Dry", "Zu trocken");
    static const char *const ACT_TOO_HUMID = AQ_T("Too Humid", "Zu feucht");
    static const char *const ACT_CONS_VENT = AQ_T("Cons. Vent", "Evtl. lüften");
    static const char *const ACT_NONE = AQ_T("No Actions", "Alles gut");
    static const char *const ACT_KEEP_CLOSED = AQ_T("Keep Closed", "Fenster zu");

    static const char *const PM_UNIT = AQ_T("ug/m3", "µg/m³");
    static const char *const HUMIDITY = AQ_T("Humidity", "Feuchte");
    static const char *const VOC_IDX = AQ_T("VOC Index", "VOC-Index");

    // Action and reason: the first matching rule wins
    if (co2 > 1500) {
      advice.action = ACT_URGENT_VENT;
      advice.reason = make_reason("CO2", co2, "ppm");
    } else if (pm25 > 35) {
      advice.action = ACT_PURIFIER;
      advice.reason = make_reason("PM", pm25, PM_UNIT);
    } else if (voc_index >= 150) {
      // Sensirion VOC Index is normal at 100. >=150 is Elevated/Actionable.
      advice.action = ACT_VENTILATE;
      advice.reason = make_reason(VOC_IDX, voc_index, "");
    } else if (pm25 > 25 && co2 > 1000) {
      advice.action = ACT_VENTILATE;
      advice.reason = AQ_T("PM & CO2 High", "PM & CO2 hoch");
    } else if (pm25 > 25) {
      advice.action = ACT_PURIFIER;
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

    // Don't advise venting when the outdoor air (from Home Assistant) is worse.
    // A missing outdoor value is NaN and compares false.
    const bool outdoor_is_worse = outdoor_pm25 > pm25 || outdoor_co2 > co2;
    const bool venting = advice.action == ACT_URGENT_VENT || advice.action == ACT_VENTILATE;
    if (outdoor_is_worse && (venting || advice.action == ACT_CONS_VENT)) {
      advice.action = pm25 > 15 ? ACT_PURIFIER : ACT_KEEP_CLOSED;
      advice.reason = AQ_T("Worse Outside", "Außen schlechter");
      advice.display = AQ_DISPLAY_KEEP_CLOSED;
    } else if (venting) {
      advice.display = AQ_DISPLAY_VENTILATE;
    }
    return advice;
  }
};
