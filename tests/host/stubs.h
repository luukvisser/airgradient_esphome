// Small stand-ins for the ESPHome objects the lambdas use. Only what they call.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <optional>
#include <string>
#include <vector>

using std::isnan;
using std::to_string;

template<class T> T &id(T &v) { return v; }

struct Range {
  float lo, hi;
  float initial = NAN;  // the value on a new device
};
struct Sensor {
  float state = NAN;
};
struct Number {
  float state = NAN;
  Range limits{-INFINITY, INFINITY};
  struct Call {
    Number *n;
    float v = NAN;
    Call &set_value(float x) { v = x; return *this; }
    // Like ESPHome: a value outside the limits is refused and the old one stays.
    void perform() { if (v >= n->limits.lo && v <= n->limits.hi) n->state = v; }
  };
  Call make_call() { return Call{this}; }
};
struct TextSensor {
  std::vector<std::string> published;
  std::function<void(const std::string &)> on_publish;
  void publish_state(const std::string &s) {
    published.push_back(s);
    if (on_publish) on_publish(s);
  }
};
struct Select {
  std::string option;
  std::string current_option() const { return option; }
};

// ESPHome's UART contract: read_array waits ~100 ms; when fewer than len bytes
// arrived it returns false, leaves the buffer alone and keeps the bytes queued.
struct Uart {
  std::deque<uint8_t> rx;
  std::function<void(const uint8_t *, size_t)> on_write;
  size_t available() const { return rx.size(); }
  bool read_byte(uint8_t *b) { return read_array(b, 1); }
  bool read_array(uint8_t *d, size_t n) {
    if (rx.size() < n) return false;
    for (size_t i = 0; i < n; i++) { d[i] = rx.front(); rx.pop_front(); }
    return true;
  }
  void write_byte(uint8_t) {}  // only the wake-up byte
  void write_array(const uint8_t *d, size_t n) { on_write(d, n); }
  void flush() {}
};

// Modbus CRC-16, bit by bit.
inline uint16_t crc16(const uint8_t *d, uint16_t n) {
  uint16_t c = 0xFFFF;
  while (n--) {
    c ^= *d++;
    for (int i = 0; i < 8; i++) c = (c & 1) ? (c >> 1) ^ 0xA001 : c >> 1;
  }
  return c;
}

// Formats the message, so the sanitizers see every log argument.
__attribute__((format(printf, 1, 2))) inline void fake_log(const char *f, ...) {
  char buf[256];
  va_list a;
  va_start(a, f);
  vsnprintf(buf, sizeof(buf), f, a);
  va_end(a);
}
#define ESP_LOGE(tag, ...) fake_log(__VA_ARGS__)
#define ESP_LOGW(tag, ...) fake_log(__VA_ARGS__)
#define ESP_LOGI(tag, ...) fake_log(__VA_ARGS__)

inline void delay(uint32_t) {}
constexpr int MALLOC_CAP_8BIT = 0;
inline int esp_reset_reason() { return 1; }
inline size_t heap_caps_get_free_size(int) { return 150000; }

// Named after the ids in the YAML.
inline Sensor co2, pm_0_3um, pm_1_0, pm_2_5, pm_2_5_raw, pm_10_0, humidity_raw, temp_raw, voc, nox, wifi_dbm;
// The second PMS5003T of the dual-PM Open Air, and the published values the averages read.
inline Sensor pm_0_3um_2, pm_1_0_2, pm_2_5_2, pm_2_5_raw_2, pm_10_0_2, humidity_raw_2, temp_raw_2;
inline Sensor temp, humidity, temp_2, humidity_2;
inline Number co2_pressure_hpa, co2_offset_number, pm_2_5_scaling_factor, pm_2_5_intercept;
inline Number temp_scale, temp_offset, humidity_scale, humidity_offset;
inline Number temp_scale_2, temp_offset_2, humidity_scale_2, humidity_offset_2;
inline TextSensor co2_calibration_result, co2_abc_period_sensor, go_iaqs_summary;
inline Select co2_abc_interval_select, pm_2_5_batch_preset;
inline Uart uart_object;
inline Uart *senseair_co2_uart = &uart_object;
inline bool co2_abc_sync_ok = false;
inline int co2_abc_sync_attempt = 0;
inline int boot_count = 0;
