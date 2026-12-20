#pragma once
// Fake OLED and LED strip: keep the pixels in memory so render.yaml can write
// them to a file. Everything drawn comes from ESPHome and packages/*.yaml.
#include <algorithm>
#include <cstdio>
#include <string>
#include "esphome/components/display/display_buffer.h"
#include "esphome/components/light/addressable_light.h"
#include "esphome/core/time.h"

namespace esphome::preview {

class Oled : public display::DisplayBuffer {
 public:
  void setup() override { this->init_internal_(128 * 64); }
  void update() override { this->do_update_(); }
  void fill(Color color) override { std::fill_n(this->buffer_, 128 * 64, color.is_on()); }
  display::DisplayType get_display_type() override { return display::DISPLAY_TYPE_BINARY; }
  void set_contrast(float contrast) {}
  void save(const std::string &name) {
    FILE *file = fopen(("/work/out/oled_" + name + ".pgm").c_str(), "wb");
    fprintf(file, "P5 128 64 1\n");
    fwrite(this->buffer_, 1, 128 * 64, file);
    fclose(file);
  }

 protected:
  void draw_absolute_pixel_internal(int x, int y, Color color) override {
    if (x >= 0 && y >= 0 && x < 128 && y < 64)
      this->buffer_[y * 128 + x] = color.is_on();
  }
  int get_width_internal() override { return 128; }
  int get_height_internal() override { return 64; }
};

class Strip : public light::AddressableLight {
 public:
  Strip() { this->accessor_ = &this->buffer_; }
  int32_t size() const override { return 11; }
  void write_state(light::LightState *state) override {}
  void clear_effect_data() override {}
  light::LightTraits get_traits() override {
    auto traits = light::LightTraits();
    traits.set_supported_color_modes({light::ColorMode::RGB});
    return traits;
  }
  // Index 0 is the left LED.
  void save(const std::string &name) {
    FILE *file = fopen(("/work/out/led_" + name + ".ppm").c_str(), "wb");
    fprintf(file, "P6 11 1 255\n");
    fwrite(this->colors_, 1, sizeof(this->colors_), file);
    fclose(file);
  }

 protected:
  uint8_t colors_[11 * 3]{};
  uint8_t effects_[11]{};
  light::CorrectedBufferColorAccessor buffer_{this->colors_, this->effects_, {0, 1, 2}, &this->correction_};
};

// Always the same time, so the clock page gives the same image on every run.
struct Clock {
  ESPTime now() const {
    ESPTime time{};
    time.hour = 10;
    time.minute = 24;
    time.day_of_week = time.day_of_month = time.day_of_year = time.month = 1;
    time.year = 2026;
    return time;
  }
};

}  // namespace esphome::preview
