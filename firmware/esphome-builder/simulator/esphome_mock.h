#pragma once
// Every draw call is written to stdout as one tab-separated line for simulate.py.
#include <cstdint>
#include <cstdio>
#include <ctime>

namespace esphome {

struct Color {
  uint8_t r, g, b;
  Color(uint8_t r, uint8_t g, uint8_t b) : r(r), g(g), b(b) {}
  int ink() const { return r + g + b < 384 ? 1 : 0; }
};

namespace font {
struct Font {
  const char *id;
};
}  // namespace font

namespace image {
struct Image {
  const char *id;
};
}  // namespace image

struct ESPTime {
  std::tm tm{};
  bool valid = false;
  bool is_valid() const { return valid; }
};

namespace display {

// Same values as ESPHome.
enum class TextAlign {
  TOP_LEFT = 0x00,
  CENTER_LEFT = 0x01,
  BASELINE_LEFT = 0x02,
  BOTTOM_LEFT = 0x04,
  TOP_CENTER = 0x08,
  CENTER = 0x09,
  BASELINE_CENTER = 0x0A,
  BOTTOM_CENTER = 0x0C,
  TOP_RIGHT = 0x10,
  CENTER_RIGHT = 0x11,
  BASELINE_RIGHT = 0x12,
  BOTTOM_RIGHT = 0x14,
};

enum class ImageAlign {
  TOP_LEFT = 0x00,
  CENTER_LEFT = 0x01,
  BOTTOM_LEFT = 0x02,
  TOP_CENTER = 0x04,
  CENTER = 0x05,
  BOTTOM_CENTER = 0x06,
  TOP_RIGHT = 0x08,
  CENTER_RIGHT = 0x09,
  BOTTOM_RIGHT = 0x0A,
};

class Display {
 public:
  void fill(Color color) { std::printf("fill\t%d\n", color.ink()); }

  void line(int x1, int y1, int x2, int y2, Color color) {
    std::printf("line\t%d\t%d\t%d\t%d\t%d\n", x1, y1, x2, y2, color.ink());
  }

  void print(int x, int y, font::Font *font, Color color, TextAlign align, const char *text) {
    std::printf("text\t%d\t%d\t%s\t%d\t%d\t%s\n", x, y, font->id, color.ink(), int(align), text);
  }

  void print(int x, int y, font::Font *font, Color color, const char *text) {
    print(x, y, font, color, TextAlign::TOP_LEFT, text);
  }

  void strftime(int x, int y, font::Font *font, Color color, TextAlign align, const char *format,
                ESPTime time) {
    char buf[64];
    std::strftime(buf, sizeof(buf), format, &time.tm);
    print(x, y, font, color, align, buf);
  }

  void strftime(int x, int y, font::Font *font, Color color, const char *format, ESPTime time) {
    strftime(x, y, font, color, TextAlign::TOP_LEFT, format, time);
  }

  void image(int x, int y, image::Image *image, ImageAlign align, Color color_on, Color color_off) {
    std::printf("image\t%d\t%d\t%s\t%d\t%d\t%d\n", x, y, image->id, int(align), color_on.ink(),
                color_off.ink());
  }
};

}  // namespace display
}  // namespace esphome

using namespace esphome;

#define AQ_MOCK_FONT(name) \
  esphome::font::Font name##_mock{#name}; \
  esphome::font::Font *name = &name##_mock;

#define AQ_MOCK_IMAGE(name) \
  esphome::image::Image name##_mock{#name}; \
  esphome::image::Image *name = &name##_mock;
