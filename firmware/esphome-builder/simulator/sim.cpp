#include "esphome_mock.h"

AQ_MOCK_FONT(montserrat_semibold_14)
AQ_MOCK_FONT(montserrat_semibold_18)
AQ_MOCK_FONT(montserrat_semibold_20)
AQ_MOCK_FONT(montserrat_semibold_24)
AQ_MOCK_FONT(montserrat_extrabold_14)
AQ_MOCK_FONT(montserrat_regular_20)
AQ_MOCK_FONT(montserrat_bold_20)
AQ_MOCK_IMAGE(img_ok)
AQ_MOCK_IMAGE(img_window_open)
AQ_MOCK_IMAGE(img_window_open_small)

#include "../air-quality-sensor/aqi_algo.h"
#include "../air-quality-sensor/display_renderer.h"

int main() {
  ESPTime now;
  now.valid = true;
  now.tm.tm_year = 2026 - 1900;
  now.tm.tm_mon = 11;
  now.tm.tm_mday = 3;
  now.tm.tm_hour = 14;
  now.tm.tm_min = 37;

  display::Display it;
  char name[64];
  int page;
  float co2, pm1, pm25, pm4, pm10, voc, nox, temp, hum;
  while (std::scanf("%63s %d %f %f %f %f %f %f %f %f %f", name, &page, &co2, &pm1, &pm25, &pm4, &pm10, &voc,
                    &nox, &temp, &hum) == 11) {
    const AQIAdvice advice = AQIAlgo::get_advice(co2, pm25, voc, hum);
    std::printf("scene\t%s\t%s\t%s\t%s\n", name, advice.status.c_str(), advice.action.c_str(),
                advice.reason.c_str());
    const AQReadings readings{temp, hum, pm1, pm25, pm4, pm10, co2, voc, nox};
    if (page == 0) {
      draw_main_screen(it, advice.ventilate, now, advice.status, readings);
    } else {
      draw_detail_screen(it, advice.ventilate, now, advice.status, readings);
    }
  }
}
