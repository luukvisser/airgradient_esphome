// Property checks and fuzzing for the sensor lambdas. Usage: harness [SEED] [ROUNDS]
#include "stubs.h"

#include <map>
#include <random>

#include "lambdas.inc"
#line 9 "harness.cpp"

static std::mt19937 rng;
static int rnd(int lo, int hi) { return lo + (int) (rng() % (uint32_t) (hi - lo + 1)); }
static float rndf(float lo, float hi) { return lo + (hi - lo) * (float) (rng() / 4294967295.0); }
// Often exactly a limit, where the mistakes are.
static float in(Range r) { return rnd(0, 9) == 0 ? r.lo : rnd(0, 9) == 0 ? r.hi : rndf(r.lo, r.hi); }

struct Result { long runs = 0, fails = 0; std::string first; };
static std::map<std::string, Result> results;
// Every output goes in here: builds that fill uninitialised memory differently must agree.
static uint64_t digest = 1469598103934665603ULL;
static void mix(const std::string &s) {
  for (unsigned char c : s) digest = (digest ^ c) * 1099511628211ULL;
}
static void mix(float f) { char b[32]; snprintf(b, sizeof(b), "%.9g", isnan(f) ? NAN : f); mix(std::string(b)); }

#define CHECK(name, cond, ...) \
  do { \
    Result &r_ = results[name]; \
    r_.runs++; \
    if (!(cond) && r_.fails++ == 0) { char b_[300]; snprintf(b_, sizeof(b_), __VA_ARGS__); r_.first = b_; } \
  } while (0)

static float get(std::optional<float> v) { float f = v.value(); mix(f); return f; }

// ---- S8 -------------------------------------------------------------------
enum Fault { NONE, SILENT, SHORT, CORRUPT, EXCEPTION, LEADING, LATE, LOST_REQUEST, FAULTS };
struct S8 {
  uint16_t hr1 = 0, hr32 = 0;
  std::vector<Fault> plan;  // fault per request; NONE when it runs out
  size_t requests = 0;
  int writes = 0, bad_requests = 0;
  std::vector<uint8_t> late;

  void handle(const uint8_t *q, size_t n) {
    auto &rx = uart_object.rx;
    rx.insert(rx.end(), late.begin(), late.end());  // the previous reply only arrives now
    late.clear();
    Fault f = requests < plan.size() ? plan[requests] : NONE;
    requests++;
    if (n != 8 || q[0] != 0xFE || crc16(q, 6) != (q[6] | (q[7] << 8))) { bad_requests++; return; }
    const int reg = (q[2] << 8) | q[3], val = (q[4] << 8) | q[5];
    if (q[1] == 6) writes++;
    std::vector<uint8_t> a;
    if (q[1] == 3 && val == 1 && (reg == 0 || reg == 31)) {
      const uint16_t v = reg ? hr32 : hr1;
      a = {0xFE, 3, 2, (uint8_t) (v >> 8), (uint8_t) v};
    } else if (q[1] == 6 && reg == 31) {
      if (f != LOST_REQUEST && f != EXCEPTION) hr32 = (uint16_t) val;
      a.assign(q, q + 6);
    } else { bad_requests++; return; }
    if (f == SILENT || f == LOST_REQUEST) return;
    if (f == EXCEPTION) a = {0xFE, (uint8_t) (q[1] | 0x80), 2};
    const uint16_t c = crc16(a.data(), (uint16_t) a.size());
    a.push_back((uint8_t) c);
    a.push_back((uint8_t) (c >> 8));
    if (f == SHORT) a.resize((size_t) rnd(0, (int) a.size() - 1));
    if (f == CORRUPT) a[(size_t) rnd(0, (int) a.size() - 1)] ^= (uint8_t) rnd(1, 255);  // CRC always sees one byte
    if (f == LEADING) a.insert(a.begin(), (uint8_t) rnd(0, 253));
    if (f == LATE) { late = a; return; }
    rx.insert(rx.end(), a.begin(), a.end());
  }
};

static std::string period_text(int h) {
  char b[40];
  if (h == 0) return "Paused";
  if (h % 24 == 0) snprintf(b, sizeof(b), "%d days", h / 24);
  else snprintf(b, sizeof(b), "%.1f days (%d h)", h / 24.0f, h);
  return b;
}

static void s8_reset(S8 &dev) {
  uart_object.rx.clear();
  for (int i = rnd(0, 20); i > 0; i--) uart_object.rx.push_back((uint8_t) rnd(0, 255));  // stale bytes
  uart_object.on_write = [&dev](const uint8_t *d, size_t n) { dev.handle(d, n); };
}

static void s8_sync_round() {
  S8 dev;
  static const int HOURS[] = {0, 24, 168, 180, 336, 720, 2160, 4320};
  const int hours = rnd(0, 4) == 0 ? -1 : HOURS[rnd(0, 7)];
  dev.hr32 = rnd(0, 2) == 0 && hours >= 0 ? (uint16_t) hours : rnd(0, 1) ? (uint16_t) HOURS[rnd(0, 7)] : (uint16_t) rnd(0, 65535);
  const uint16_t before = dev.hr32;
  for (int i = rnd(0, 4); i > 0; i--) dev.plan.push_back((Fault) rnd(0, FAULTS - 1));
  bool clean = true;
  for (Fault f : dev.plan) clean = clean && f == NONE;
  s8_reset(dev);
  auto &out = co2_abc_period_sensor;
  out.published.clear();
  bool truthful = true;
  out.on_publish = [&](const std::string &s) { truthful = truthful && s == period_text(dev.hr32); };

  int attempts = 0;
  for (s8_sync_init(); s8_sync_again() && attempts < 10; attempts++) s8_sync_step(hours);
  const bool failed = s8_sync_failed();
  for (auto &s : out.published) mix(s);
  mix((float) dev.hr32);

  std::string plan;
  for (Fault f : dev.plan) plan += to_string((int) f) + " ";
  const char *p = plan.c_str();
  CHECK("S8 sync: requests are valid", dev.bad_requests == 0, "hours=%d faults=%s", hours, p);
  CHECK("S8 sync: stops after 2 attempts", attempts <= 2, "attempts=%d", attempts);
  CHECK("S8 sync: published period is what the sensor holds", truthful, "hours=%d before=%u now=%u faults=%s", hours, before, dev.hr32, p);
  CHECK("S8 sync: success means the period is set", failed || hours < 0 || dev.hr32 == hours, "hours=%d now=%u faults=%s", hours, dev.hr32, p);
  CHECK("S8 sync: publishes once, only on success", out.published.size() == (failed ? 0u : 1u), "n=%zu failed=%d", out.published.size(), failed);
  CHECK("S8 sync: reading never writes", hours >= 0 || (dev.writes == 0 && dev.hr32 == before), "writes=%d", dev.writes);
  CHECK("S8 sync: no needless EEPROM write", !clean || dev.writes == (hours >= 0 && before != hours), "hours=%d before=%u writes=%d", hours, before, dev.writes);
  CHECK("S8 sync: works first time without faults", !clean || (!failed && attempts == 1), "hours=%d attempts=%d", hours, attempts);
  // A read-only sync does one request per attempt, so one fault leaves a clean retry.
  CHECK("S8 sync: one fault is recovered", dev.plan.size() != 1 || !failed, "hours=%d before=%u fault=%s", hours, before, p);
}

static void s8_calibration_round() {
  S8 dev;
  dev.hr1 = (uint16_t) rnd(0, 65535);
  const Fault f = (Fault) rnd(0, FAULTS - 1);
  dev.plan = {f};
  s8_reset(dev);
  co2_calibration_result.published.clear();
  s8_cal_result();
  const auto &got = co2_calibration_result.published;
  const std::string want = f != NONE ? "No response" : (dev.hr1 & 0x20) ? "OK" : "Skipped by sensor";
  for (auto &s : got) mix(s);
  CHECK("S8 calibration: result matches the reply", got.size() == 1 && got[0] == want, "fault=%d hr1=%04x want=%s", f, dev.hr1, want.c_str());
  CHECK("S8 calibration: request is valid", dev.bad_requests == 0 && dev.writes == 0, "fault=%d", f);
}

static void s8_options() {
  for (const auto &o : sensor_s8_co2_abc_interval_select) {
    const int want = std::stoi(o) * 24;
    co2_abc_interval_select.option = o;
    CHECK("S8 interval: option gives its hours", s8_hours_select(o) == want && s8_hours_switch() == want, "%s", o.c_str());
  }
}

static void s8_co2_round() {
  const float p = in(sensor_s8_co2_pressure_hpa), raw = (float) rnd(300, 10000), off = (float) rnd(-100, 100);
  co2_offset_number.state = off;
  co2_pressure_hpa.state = 1013.25f;
  CHECK("CO2: default pressure changes nothing", std::fabs(get(s8_co2_filter(raw)) - (raw + off)) < 0.01f, "raw=%g", raw);
  co2_pressure_hpa.state = NAN;
  CHECK("CO2: unknown pressure changes nothing", get(s8_co2_filter(raw)) == raw + off, "raw=%g", raw);
  co2_pressure_hpa.state = p;
  const float v = get(s8_co2_filter(raw));
  const double want = 400 + (raw - 400.0) / (1 + 0.016 * (p - 1013.25) / 10) + off;
  CHECK("CO2: 1.6 % per kPa above 400 ppm", std::fabs(v - want) < 0.05, "raw=%g p=%g got=%g want=%g", raw, p, v, want);
  CHECK("CO2: higher raw gives higher value", get(s8_co2_filter(raw + 1)) > v, "raw=%g p=%g", raw, p);
}

// ---- PM2.5 ----------------------------------------------------------------
// AirGradient's batch table, read on 2026-12-19; palas = do not apply the EPA formula.
// In the order users have it stored: ESPHome saves the position, so only add at the end.
struct Batch {
  const char *name;
  double factor;
  bool palas;
};
static const std::vector<Batch> PMS5003_TABLE = {
    {"None (manual)", 1, false},           {"PMS5003_20231030", 0.02838, false}, {"PMS5003_20231218", 0.03525, false},
    {"PMS5003_20240104", 0.02896, false},  {"PMS5003_20240826", 0.03863, false}, {"PMS5003_20250116", 0.02983, false},
    {"PMS5003_20250530", 0.02411, false},  {"PMS5003_20250720", 0.004629, true}, {"PMS5003_20251218", 0.016522, true},
    {"PMS5003_20260225", 0.004341, true},  {"PMS5003_20260410", 0.005152, true}, {"PMS5003_20260108", 0.014934, true},
    {"PMS5003_20260617", 0.00508, true}};
static const std::vector<Batch> PMS5003T_TABLE = {
    {"None (manual)", 1, false},           {"PMS5003T_20240417", 0.02799, false}, {"PMS5003T_20240518", 0.03394, false},
    {"PMS5003T_20240921", 0.03343, false}, {"PMS5003T_20241222", 0.0208, false},  {"PMS5003T_20250208", 0.02719, false},
    {"PMS5003T_20260408", 0.003964, true}, {"PMS5003T_20260923", 0.00449, true}};

struct Pm {
  const std::vector<Batch> &table;
  const std::vector<std::string> &options;
  const std::string &initial;
  void (*choose)(std::string);
  std::optional<float> (*pm25)();
  Range factor, intercept;
};
static const Pm PM[] = {
    {PMS5003_TABLE, sensor_pms5003_pm_2_5_batch_preset, sensor_pms5003_pm_2_5_batch_preset_default, pms_preset, pms_pm25, sensor_pms5003_pm_2_5_scaling_factor, sensor_pms5003_pm_2_5_intercept},
    {PMS5003T_TABLE, sensor_pms5003t_pm_2_5_batch_preset, sensor_pms5003t_pm_2_5_batch_preset_default, pmst_preset, pmst_pm25, sensor_pms5003t_pm_2_5_scaling_factor, sensor_pms5003t_pm_2_5_intercept}};

static bool close(double got, double want) { return isnan(want) ? isnan(got) : std::fabs(got - want) < 1e-4 * (1 + want); }

static void choose(const Pm &p, const std::string &name) {
  pm_2_5_scaling_factor.limits = p.factor;
  pm_2_5_intercept.limits = p.intercept;
  p.choose(name);
  pm_2_5_batch_preset.option = name;
}

static double mixed(double a, double b, double part) { return a + (b - a) * part; }
// Batch correction: the particle count up to 25, the raw value from 31, a mix in between.
static double corrected(double low, double raw) { return low <= 25 ? low : low >= 31 ? raw : mixed(low, raw, (low - 25) / 6); }
// EPA 2021 formula, written as its straight and curved parts with a transition in between.
// In the first part (x below 30) it never gives more than x, so that it starts at 0.
static double epa(double x, double h) {
  const double offset = 5.75 - 0.0862 * h, low = 0.524 * x + offset, mid = 0.786 * x + offset;
  const double high = 2.966 + 0.69 * x + 8.84e-4 * x * x;
  const double v = x < 30 ? (low > x ? x : low) : x < 50 ? mixed(low, mid, (x - 30) / 20) : x < 210 ? mid : x < 260 ? mixed(mid, high, (x - 210) / 50) : high;
  return v < 0 ? 0 : v;  // keeps a missing value
}

// The factor (x100) a preset sets, or that factor as the web UI shows it.
static bool own_factor(double set, const Batch &b) {
  return std::fabs(set - b.factor * 100) < 0.00005 || std::fabs(set - std::round(b.factor * 1e5) / 1000) < 0.00005;
}

// Any preset, with or without a factor or intercept typed over it, against the rules.
static void pm_rules_round() {
  const Pm &p = PM[rnd(0, 1)];
  const Batch &b = p.table[(size_t) rnd(0, (int) p.table.size() - 1)];
  choose(p, b.name);
  bool own = b.palas;  // the preset's own Palas values are in use
  if (rnd(0, 2) == 0) {
    const Batch &other = p.table[(size_t) rnd(0, (int) p.table.size() - 1)];
    // Any value, or a batch factor: exact, as the web UI shows it, or just beside those.
    const double f = other.factor * 100, shown = std::round(f * 1000) / 1000;
    const double typed[] = {in(p.factor), f, shown, f - 0.001, f + 0.001, shown - 0.001, shown + 0.001, f - 0.0002, f + 0.0002};
    pm_2_5_scaling_factor.state = (float) typed[rnd(0, 8)];
    own = own && own_factor(pm_2_5_scaling_factor.state, b);
  }
  if (rnd(0, 2) == 0) {
    pm_2_5_intercept.state = in(p.intercept);
    own = own && pm_2_5_intercept.state == 0;
  }
  static const float EDGE[] = {0, 30, 50, 210, 260};
  const float raw = pm_2_5_raw.state = rnd(0, 19) == 0 ? NAN : rnd(0, 3) == 0 ? EDGE[rnd(0, 4)] : rndf(0, 1000);
  const float count = pm_0_3um.state = rnd(0, 19) == 0 ? NAN : rnd(0, 9) == 0 ? 0 : (float) rnd(0, rnd(0, 1) ? 2000 : 65535);
  const float h = humidity_raw.state = rnd(0, 19) == 0 ? NAN : rndf(0, 100);
  const double s = pm_2_5_scaling_factor.state / 100.0, i = pm_2_5_intercept.state;
  const bool batch = s != 1 || i != 0;
  const double low = s * count + i, used = batch ? corrected(low, raw) : raw;
  const float got = get(p.pm25());
#define PM_CASE "%s x100=%g intercept=%g count=%g raw=%g h=%g got=%g", b.name, s * 100, i, count, raw, h, got
  if (batch && isnan(count)) {
    CHECK("PM2.5: unknown while batch correction has no particle count", isnan(got), PM_CASE);
  } else if (batch && low != 0 && std::fabs(low) < 1e-6) {
    return;  // rounding decides whether this is zero
  } else if (isnan(used)) {
    CHECK("PM2.5: unknown while the raw value it needs is missing", isnan(got), PM_CASE);
  } else if (used <= 0) {
    CHECK("PM2.5: zero or less reads 0", got == 0, PM_CASE);
  } else if (own) {
    CHECK("PM2.5: a Palas preset's own values get no EPA formula", close(got, used), PM_CASE);
  } else if (isnan(epa(used, h))) {
    CHECK("PM2.5: unknown while the EPA formula has no humidity", isnan(got), PM_CASE);
  } else if (b.palas) {
    CHECK("PM2.5: values typed over a Palas preset get the EPA formula", close(got, epa(used, h)), PM_CASE);
  } else {
    CHECK("PM2.5: all other values get the EPA formula", close(got, epa(used, h)), PM_CASE);
  }
  pm_2_5_batch_preset.option = "None (manual)";
}

static void pm_round() {
  const bool batch = rnd(0, 1);
  pm_2_5_scaling_factor.state = batch ? (rnd(0, 1) ? rndf(0.3f, 4.0f) : in(sensor_pms5003_pm_2_5_scaling_factor)) : 100.0f;
  pm_2_5_intercept.state = batch ? in(sensor_pms5003_pm_2_5_intercept) : 0.0f;
  static const float EDGE[] = {0, 30, 50, 210, 260};
  const float raw = rnd(0, 3) == 0 ? EDGE[rnd(0, 4)] : rndf(0, 1000);
  pm_2_5_raw.state = raw;
  pm_0_3um.state = (float) rnd(0, 65535);
  const float h = humidity_raw.state = rndf(0, 100);
  const float a = get(pms_pm25()), b = get(pmst_pm25());
  CHECK("PM2.5: PMS5003 and PMS5003T agree", a == b, "raw=%g h=%g %g/%g", raw, h, a, b);
  CHECK("PM2.5: finite and not negative", std::isfinite(a) && a >= 0, "raw=%g h=%g got=%g", raw, h, a);

  pm_2_5_scaling_factor.state = 100.0f;
  pm_2_5_intercept.state = 0.0f;
  const float v = get(pms_pm25());
  pm_2_5_raw.state = raw + 0.01f;
  const float w = get(pms_pm25());
  CHECK("PM2.5: rises smoothly with raw", w >= v - 1e-3f && w - v < 0.1f, "raw=%g h=%g %g -> %g", raw, h, v, w);
  pm_2_5_raw.state = 0.0f;
  pm_0_3um.state = 0.0f;
  const float zero = get(pms_pm25());
  CHECK("PM2.5: clean air (raw 0) reads 0", zero == 0.0f, "h=%.1f%% reads %.2f ug/m3", h, zero);
  pm_2_5_raw.state = NAN;
  CHECK("PM2.5: missing raw value stays missing", isnan(get(pms_pm25())) && isnan(get(pmst_pm25())), "h=%g", h);

  const float c = pm_2_5.state = rndf(0, 600);
  const float q = get(pm_aqi(pm_2_5.state));
  pm_2_5.state = c + 0.05f;
  CHECK("AQI: a whole number, not below 0", q >= 0 && q == std::floor(q), "pm=%g aqi=%g", c, q);
  CHECK("AQI: rises with PM2.5", get(pm_aqi(pm_2_5.state)) >= q, "pm=%g aqi=%g", c, q);
}

static void preset_checks(const Pm &p) {
  const auto &table = p.table;
  bool same = p.options.size() == table.size();
  for (size_t i = 0; same && i < table.size(); i++) same = p.options[i] == table[i].name;
  CHECK("PM2.5: batch presets keep their stored position", same, "%zu options, %zu expected", p.options.size(), table.size());
  for (const auto &b : table) {
    pm_2_5_scaling_factor.state = -1;
    pm_2_5_intercept.state = 5;
    choose(p, b.name);
    const double s = pm_2_5_scaling_factor.state / 100.0;
    CHECK("PM2.5: every batch preset has AirGradient's factor", pm_2_5_intercept.state == 0 && std::fabs(s / b.factor - 1) < 1e-5, "%s -> %g", b.name, s);
    const bool none = b.factor == 1;
    for (int count = 0; count <= 8000; count += 50)
      for (float h = 0; h <= 100; h += 10) {
        const double low = b.factor * count;
        pm_0_3um.state = count;
        humidity_raw.state = h;
        pm_2_5_raw.state = 120;  // used from 31, partly from 25, and without a preset
        const double used = none ? 120 : corrected(low, 120);
        const float got = get(p.pm25());
        const double want = b.palas || used == 0 ? used : epa(used, h);
        if (b.palas)
          CHECK("PM2.5: Palas preset is not corrected a second time", std::fabs(got - want) < 0.01, "%s count=%d h=%g got=%g want=%g", b.name, count, h, got, want);
        else
          CHECK("PM2.5: Plantower preset and manual get the EPA formula", std::fabs(got - want) < 0.01, "%s count=%d h=%g got=%g want=%g", b.name, count, h, got, want);
      }
  }
  // Over the whole change from count to raw, also when the two differ a lot.
  for (const auto &b : table) {
    if (b.factor == 1) continue;
    choose(p, b.name);
    humidity_raw.state = 50;
    for (float raw : {10.0f, 60.0f}) {
      pm_2_5_raw.state = raw;
      pm_0_3um.state = 0;
      float before = get(p.pm25());
      for (int count = 1; b.factor * count < 40; count++) {
        pm_0_3um.state = count;
        const float now = get(p.pm25());
        CHECK("PM2.5: no jump from the particle count to the raw value", std::fabs(now - before) < 0.5f, "%s raw=%g count=%d %g -> %g", b.name, raw, count, before, now);
        before = now;
      }
    }
  }
  for (const auto &b : table) {
    if (!b.palas) continue;
    choose(p, b.name);
    pm_0_3um.state = 1000;
    humidity_raw.state = 50;
    for (double base : {b.factor * 100, std::round(b.factor * 1e5) / 1000})
      for (double beside : {0.0, -0.0001, 0.0001, -0.001, 0.001}) {
        const double f = base + beside, x = f * 10;
        pm_2_5_scaling_factor.state = (float) f;
        const float got = get(p.pm25());
        CHECK("PM2.5: only a Palas factor, exact or in three decimals, skips EPA", close(got, own_factor(f, b) ? x : epa(x, 50)), "%s x100=%g got=%g", b.name, f, got);
      }
  }
  // A Palas preset still selected, but batch correction switched off by hand: raw plus EPA.
  pm_2_5_batch_preset.option = table.back().name;
  pm_2_5_scaling_factor.state = 100;
  pm_2_5_intercept.state = 0;
  pm_0_3um.state = 1000;
  pm_2_5_raw.state = 20;
  humidity_raw.state = 50;
  const float off = get(p.pm25());
  CHECK("PM2.5: factor set back to 100 gives raw with the EPA formula", std::fabs(off - 11.92) < 0.001, "%s got=%g", table.back().name, off);
  pm_2_5_batch_preset.option = "None (manual)";
}

static void pm_fixed() {
  static const float AQI[][2] = {{0, 0}, {9, 50}, {9.1f, 51}, {35.4f, 100}, {35.5f, 101}, {55.4f, 150}, {55.5f, 151}, {125.4f, 200}, {125.5f, 201}, {225.4f, 300}, {225.5f, 301}, {325.4f, 500}};
  for (auto &p : AQI) {
    pm_2_5.state = p[0];
    const float q = get(pm_aqi(pm_2_5.state));
    CHECK("AQI: exact EPA 2024 breakpoints", q == p[1], "pm=%g aqi=%g want=%g", p[0], q, p[1]);
  }
  for (size_t i = 0; i < 12; i += 2)
    for (float part = 0.01f; part < 0.995f; part += 0.01f) {
      const float pm = pm_2_5.state = AQI[i][0] + part * (AQI[i + 1][0] - AQI[i][0]);
      const double used = std::floor((double) pm * 10 + 0.001) / 10;  // EPA uses one decimal
      const double want = AQI[i][1] + (used - AQI[i][0]) / (AQI[i + 1][0] - AQI[i][0]) * (AQI[i + 1][1] - AQI[i][1]), q = get(pm_aqi(pm_2_5.state));
      CHECK("AQI: straight line inside each EPA band", std::fabs(q - want) < 0.501, "pm=%g aqi=%g want=%g", pm, q, want);
    }
  for (size_t i = 1; i < 11; i += 2)
    for (float more : {0.01f, 0.05f, 0.09f}) {
      pm_2_5.state = AQI[i][0] + more;
      const float q = get(pm_aqi(pm_2_5.state));
      CHECK("AQI: a value between two bands belongs to the lower one", q == AQI[i][1], "pm=%g aqi=%g want=%g", pm_2_5.state, q, AQI[i][1]);
    }
  // Worked out by hand: 301 + 199 / 99.9 * (PM2.5 - 225.5).
  static const float ABOVE[][2] = {{330, 509}, {500, 848}, {1000, 1844}};
  for (auto &p : ABOVE) {
    pm_2_5.state = p[0];
    CHECK("AQI: goes on above 500", get(pm_aqi(pm_2_5.state)) == p[1], "pm=%g aqi=%g want=%g", p[0], get(pm_aqi(pm_2_5.state)), p[1]);
  }
  pm_2_5.state = 325.1f;
  CHECK("AQI: the last band runs to 325.4", get(pm_aqi(pm_2_5.state)) == 499, "aqi=%g", get(pm_aqi(pm_2_5.state)));
  for (const Pm &p : PM) {
    // A new device: no batch correction, so raw 20 at 50 % humidity with the EPA formula.
    pm_2_5_batch_preset.option = p.initial;
    pm_2_5_scaling_factor.state = p.factor.initial;
    pm_2_5_intercept.state = p.intercept.initial;
    // 7 particles: no other factor, and no other intercept, gives the raw value of 20.
    pm_0_3um.state = 7;
    pm_2_5_raw.state = 20;
    humidity_raw.state = 50;
    CHECK("PM2.5: no batch preset on a new device", p.initial == "None (manual)", "got=%s", p.initial.c_str());
    CHECK("PM2.5: default settings give raw with the EPA formula", std::fabs(get(p.pm25()) - 11.92) < 0.001, "got=%g", get(p.pm25()));
    preset_checks(p);
  }
  // Fixed outcomes of the formula, worked out by hand.
  pm_2_5_batch_preset.option = "None (manual)";
  humidity_raw.state = 50;
  static const float EPA[][2] = {{0.5f, 0.5f}, {2, 2}, {4, 3.536f}, {20, 11.92f}, {40, 27.64f}, {100, 80.04f}, {235, 200.043f}, {300, 289.526f}};
  for (auto &e : EPA) {
    pm_2_5_raw.state = e[0];
    CHECK("PM2.5: known outcomes of the EPA formula", std::fabs(get(pms_pm25()) - e[1]) < 0.01f && std::fabs(get(pmst_pm25()) - e[1]) < 0.01f, "raw=%g want=%g got=%g/%g", e[0], e[1], get(pms_pm25()), get(pmst_pm25()));
  }
  humidity_raw.state = NAN;
  for (const Pm &p : PM) {
    pm_2_5_raw.state = 0;
    const float zero = get(p.pm25());
    pm_2_5_raw.state = 2;
    CHECK("PM2.5: without humidity 0 stays 0 and the rest is unknown", zero == 0 && isnan(get(p.pm25())), "raw 0: %g, raw 2: %g", zero, get(p.pm25()));
  }
  humidity_raw.state = 50;
  // With factor 1 and intercept 1 the count gives exactly 31 (30 + 1), where the raw value takes over.
  pm_2_5_intercept.state = 1;
  pm_0_3um.state = 30;
  pm_2_5_raw.state = 100;
  CHECK("PM2.5: exactly 31 uses the raw value", std::fabs(get(pms_pm25()) - 80.04f) < 0.01f && std::fabs(get(pmst_pm25()) - 80.04f) < 0.01f, "got=%g", get(pms_pm25()));
  // Up to 25 (24 + 1) the raw value is not used; above it (27 + 1) it is, so unknown raw gives unknown.
  pm_2_5_raw.state = NAN;
  for (const Pm &p : PM) {
    pm_0_3um.state = 24;
    const float at25 = get(p.pm25());
    pm_0_3um.state = 27;
    CHECK("PM2.5: the raw value counts only above 25", std::fabs(at25 - 14.54f) < 0.01f && isnan(get(p.pm25())), "raw unknown, at 25: %g want 14.54, at 28: %g want nan", at25, get(p.pm25()));
  }
  pm_2_5_raw.state = 100;
  pm_2_5_intercept.state = 0;
  pm_2_5.state = NAN;
  CHECK("AQI: missing PM2.5 gives a missing AQI", isnan(get(pm_aqi(pm_2_5.state))), "-");
}

// ---- Temperature and humidity ---------------------------------------------
static void climate_round() {
  const float x = rndf(0, 100), t = rndf(-40, 85);
  const auto defaults = [](Range hs, Range ho, Range ts, Range to) {
    humidity_scale.state = hs.initial;
    humidity_offset.state = ho.initial;
    temp_scale.state = ts.initial;
    temp_offset.state = to.initial;
  };
  defaults(sensor_sht40_humidity_scale, sensor_sht40_humidity_offset, sensor_sht40_temp_scale, sensor_sht40_temp_offset);
  CHECK("SHT40: defaults change nothing", get(sht_humidity(x)) == x && get(sht_temp(t)) == t, "x=%g t=%g", x, t);
  defaults(sensor_pms5003t_humidity_scale, sensor_pms5003t_humidity_offset, sensor_pms5003t_temp_scale, sensor_pms5003t_temp_offset);
  CHECK("PMS5003T: default temperature rises", get(pmst_temp(t + 0.1f)) > get(pmst_temp(t)), "t=%g", t);
  const auto limited = [](double v) { return std::min(100.0, std::max(0.0, v)); };
  CHECK("PMS5003T: AirGradient's humidity correction", std::fabs(get(pmst_humidity(x)) - limited(x * 1.259 + 7.34)) < 1e-3, "raw=%g", x);
  CHECK("PMS5003T: AirGradient's temperature correction", std::fabs(get(pmst_temp(t)) - (t < 10 ? t * 1.327 - 6.738 : t * 1.181 - 5.113)) < 1e-3, "raw=%g", t);
  humidity_scale.state = in(sensor_pms5003t_humidity_scale);
  humidity_offset.state = in(sensor_pms5003t_humidity_offset);
  float v = get(pmst_humidity(x));
  const auto want = [](double raw, const Number &scale, const Number &offset) { return raw * scale.state + offset.state; };
  CHECK("PMS5003T: humidity follows scale and offset", std::fabs(v - limited(want(x * 1.259 + 7.34, humidity_scale, humidity_offset))) < 1e-3, "raw=%g scale=%g offset=%g -> %g", x, humidity_scale.state, humidity_offset.state, v);
  CHECK("PMS5003T: humidity at most 100 %", v <= 100, "raw=%g -> %g", x, v);
  CHECK("PMS5003T: humidity not below 0 %", v >= 0, "raw=%g scale=%g offset=%g -> %g", x, humidity_scale.state, humidity_offset.state, v);
  humidity_scale.state = in(sensor_sht40_humidity_scale);
  humidity_offset.state = in(sensor_sht40_humidity_offset);
  v = get(sht_humidity(x));
  CHECK("SHT40: humidity follows scale and offset", std::fabs(v - limited(want(x, humidity_scale, humidity_offset))) < 1e-3, "raw=%g scale=%g offset=%g -> %g", x, humidity_scale.state, humidity_offset.state, v);
  CHECK("SHT40: humidity at most 100 %", v <= 100, "raw=%g scale=%g offset=%g -> %g", x, humidity_scale.state, humidity_offset.state, v);
  CHECK("Humidity: missing value stays missing", isnan(get(sht_humidity(NAN))) && isnan(get(pmst_humidity(NAN))), "-");
  CHECK("SHT40: humidity not below 0 %", v >= 0, "raw=%g scale=%g offset=%g -> %g", x, humidity_scale.state, humidity_offset.state, v);
  temp_scale.state = in(sensor_pms5003t_temp_scale);
  temp_offset.state = in(sensor_pms5003t_temp_offset);
  v = get(pmst_temp(t));
  CHECK("PMS5003T: temperature follows scale and offset", std::fabs(v - want(t < 10 ? t * 1.327 - 6.738 : t * 1.181 - 5.113, temp_scale, temp_offset)) < 1e-3, "raw=%g -> %g", t, v);
  temp_scale.state = in(sensor_sht40_temp_scale);
  temp_offset.state = in(sensor_sht40_temp_offset);
  v = get(sht_temp(t));
  CHECK("SHT40: temperature follows scale and offset", std::fabs(v - want(t, temp_scale, temp_offset)) < 1e-3, "raw=%g -> %g", t, v);
}

// ---- GO IAQS --------------------------------------------------------------
static float score(float pm, float c) { pm_2_5.state = pm; co2.state = c; return get(go_score()); }
static void go_fixed() {
  static const float PM[][2] = {{0, 10}, {10, 8}, {11, 7}, {25, 4}, {26, 3}, {100, 0}}, CO2[][2] = {{400, 10}, {800, 8}, {801, 7}, {1400, 4}, {1401, 3}, {5000, 0}};
  for (auto &p : PM)
    for (auto &c : CO2) {
      float want = std::min(p[1], c[1]);
      if (p[1] == c[1] && want <= 7) want = std::max(0.0f, want - 1);
      CHECK("GO IAQS: documented anchors", score(p[0], c[0]) == want, "pm=%g co2=%g got=%g want=%g", p[0], c[0], score(p[0], c[0]), want);
    }
  // Between the anchors: the nearest whole score on a straight line.
  static const float PM_MID[][2] = {{2, 10}, {3, 9}, {10.5f, 8}, {10.6f, 7}, {13, 7}, {14, 6}, {25.5f, 4}, {25.6f, 3}, {38, 3}, {39, 2}}, CO2_MID[][2] = {{499, 10}, {501, 9}, {800.5f, 8}, {800.6f, 7}, {900, 7}, {901, 6}, {1400.5f, 4}, {1400.6f, 3}, {2000, 3}, {2001, 2}};
  for (auto &p : PM_MID)
    CHECK("GO IAQS: between the anchors", score(p[0], 400) == p[1], "pm=%g got=%g want=%g", p[0], score(p[0], 400), p[1]);
  for (auto &c : CO2_MID)
    CHECK("GO IAQS: between the anchors", score(0, c[0]) == c[1], "co2=%g got=%g want=%g", c[0], score(0, c[0]), c[1]);
  CHECK("GO IAQS: unknown input gives unknown", isnan(score(NAN, 500)) && isnan(score(5, NAN)), "-");
}
static void go_round() {
  const float pm = rndf(0, 150), c = rndf(300, 6000), s = score(pm, c);
  CHECK("GO IAQS: whole score 0 to 10", s >= 0 && s <= 10 && s == std::floor(s), "pm=%g co2=%g score=%g", pm, c, s);
  CHECK("GO IAQS: worse air never scores better", score(pm + rndf(0, 5), c) <= s && score(pm, c + rndf(0, 200)) <= s, "pm=%g co2=%g score=%g", pm, c, s);
  go_iaqs_summary.published.clear();
  go_summary(s);
  CHECK("GO IAQS: summary fits the score", go_iaqs_summary.published == std::vector<std::string>{s >= 8 ? "Good" : s >= 4 ? "Moderate" : "Unhealthy"}, "score=%g", s);
}

// ---- Upload ---------------------------------------------------------------
// Strict parser for {"key":number} objects. An object inside it is read too: its keys come
// out as "outer.inner".
static bool parse_object(const std::string &j, size_t &i, const std::string &prefix, std::map<std::string, double> &out) {
  auto digits = [&] { size_t s = i; while (i < j.size() && isdigit((unsigned char) j[i])) i++; return i > s; };
  if (j[i++] != '{') return false;
  while (true) {
    if (j[i++] != '"') return false;
    const size_t k = i;
    while (i < j.size() && isalnum((unsigned char) j[i])) i++;
    const std::string key = prefix + j.substr(k, i - k);
    if (i == k || j.compare(i, 2, "\":") != 0 || out.count(key)) return false;
    i += 2;
    if (j[i] == '{') {
      if (!parse_object(j, i, key + ".", out)) return false;
    } else {
      const size_t n = i;
      if (j[i] == '-') i++;
      const bool zero = j[i] == '0';
      const size_t d = i;
      if (!digits() || (zero && i - d > 1)) return false;
      if (j[i] == '.' && (i++, !digits())) return false;
      out[key] = std::stod(j.substr(n, i - n));
    }
    if (j[i] == ',') { i++; continue; }
    return j[i++] == '}';
  }
}
static bool parse(const std::string &j, std::map<std::string, double> &out) {
  size_t i = 0;
  return parse_object(j, i, "", out) && i == j.size();
}
static void api_round() {
  struct Field { const char *key; Sensor *s; float lo, hi; bool whole; };
  static const Field FIELDS[] = {{"wifi", &wifi_dbm, -100, 0, true}, {"rco2", &co2, -100, 70000, true}, {"pm01", &pm_1_0, 0, 65535, true}, {"pm02", &pm_2_5_raw, 0, 65535, false}, {"pm10", &pm_10_0, 0, 65535, true}, {"pm003Count", &pm_0_3um, 0, 65535, true}, {"atmp", &temp_raw, -45, 130, false}, {"rhum", &humidity_raw, 0, 100, false}, {"tvocIndex", &voc, 0, 500, true}, {"noxIndex", &nox, 0, 500, true}};
  for (auto &f : FIELDS) f.s->state = rnd(0, 3) == 0 ? NAN : rndf(f.lo, f.hi);
  boot_count = rnd(0, 1) ? rnd(0, 1000) : INT32_MAX;
  const std::string j = api_body();
  mix(j);
  std::map<std::string, double> got;
  const bool ok = parse(j, got);
  CHECK("Upload: valid JSON", ok, "%s", j.c_str());
  size_t expected = 3;  // boot, resetReason, freeHeap
  bool right = got["boot"] == boot_count && got["resetReason"] == 1 && got["freeHeap"] == 150000;
  for (auto &f : FIELDS) {
    const bool wifi = f.s == &wifi_dbm, missing = isnan(f.s->state);
    if (missing && !wifi) { right = right && !got.count(f.key); continue; }
    expected++;
    const double v = missing ? -50 : f.whole ? std::trunc(f.s->state) : f.s->state;
    right = right && got.count(f.key) && std::fabs(got[f.key] - v) < 1e-5;
  }
  CHECK("Upload: right values, missing ones left out", right && got.size() == expected, "%s", j.c_str());
  std::map<std::string, double> boot;
  CHECK("Upload: boot ping is valid", parse(api_boot_body(), boot) && boot["wifi"] == -50 && boot["boot"] == boot_count, "%s", api_boot_body().c_str());
}

// ---- Dual-PM Open Air (O-1PPT) --------------------------------------------
static bool same(float a, float b) { return isnan(a) ? isnan(b) : a == b; }
static float maybe(float lo, float hi) { return rnd(0, 5) == 0 ? NAN : rndf(lo, hi); }

// The second PMS5003T must correct like the first, from its own readings and its own
// temperature/humidity settings, but with the first one's PM2.5 settings.
static void dual_sensor_round() {
  const Pm &p = PM[1];
  const Batch &b = p.table[(size_t) rnd(0, (int) p.table.size() - 1)];
  choose(p, b.name);
  if (rnd(0, 2) == 0) pm_2_5_scaling_factor.state = in(p.factor);
  if (rnd(0, 2) == 0) pm_2_5_intercept.state = in(p.intercept);
  static const float EDGE[] = {0, 30, 50, 210, 260};
  const float raw = rnd(0, 19) == 0 ? NAN : rnd(0, 3) == 0 ? EDGE[rnd(0, 4)] : rndf(0, 1000);
  const float count = rnd(0, 19) == 0 ? NAN : (float) rnd(0, 65535), h = maybe(0, 100);
  // Sensor 1 reads something else, so a lambda that reads the wrong sensor differs.
  pm_2_5_raw.state = rndf(0, 1000);
  pm_0_3um.state = (float) rnd(0, 65535);
  humidity_raw.state = rndf(0, 100);
  pm_2_5_raw_2.state = raw;
  pm_0_3um_2.state = count;
  humidity_raw_2.state = h;
  const float two = get(pmst2_pm25());
  pm_2_5_raw.state = raw;
  pm_0_3um.state = count;
  humidity_raw.state = h;
  pm_2_5_raw_2.state = rndf(0, 1000);
  pm_0_3um_2.state = (float) rnd(0, 65535);
  humidity_raw_2.state = rndf(0, 100);
  const float one = get(pmst_pm25());
  CHECK("Dual PM: sensor 2 corrects PM2.5 like sensor 1", same(one, two), "%s raw=%g count=%g h=%g sensor1=%g sensor2=%g", b.name, raw, count, h, one, two);
  pm_2_5_batch_preset.option = "None (manual)";

  const float x = maybe(0, 100), t = maybe(-40, 85);
  const float ts = in(sensor_pms5003t_temp_scale), to = in(sensor_pms5003t_temp_offset), hs = in(sensor_pms5003t_humidity_scale), ho = in(sensor_pms5003t_humidity_offset);
  temp_scale.state = ts + 0.1f, temp_offset.state = to + 0.5f, humidity_scale.state = hs + 0.1f, humidity_offset.state = ho + 0.5f;
  temp_scale_2.state = ts, temp_offset_2.state = to, humidity_scale_2.state = hs, humidity_offset_2.state = ho;
  const float t2 = get(pmst2_temp(t)), h2 = get(pmst2_humidity(x));
  temp_scale.state = ts, temp_offset.state = to, humidity_scale.state = hs, humidity_offset.state = ho;
  temp_scale_2.state = ts + 0.1f, temp_offset_2.state = to + 0.5f, humidity_scale_2.state = hs + 0.1f, humidity_offset_2.state = ho + 0.5f;
  const float t1 = get(pmst_temp(t)), h1 = get(pmst_humidity(x));
  CHECK("Dual PM: sensor 2 corrects temperature like sensor 1, with its own settings", same(t1, t2), "raw=%g scale=%g offset=%g sensor1=%g sensor2=%g", t, ts, to, t1, t2);
  CHECK("Dual PM: sensor 2 corrects humidity like sensor 1, with its own settings", same(h1, h2), "raw=%g scale=%g offset=%g sensor1=%g sensor2=%g", x, hs, ho, h1, h2);
}

// The averages: both sensors give the mean, one sensor gives that sensor's value.
static void dual_average_round() {
  struct Avg { Sensor *a, *b; std::optional<float> (*mean)(); float lo, hi; };
  static const Avg AVGS[] = {{&pm_1_0, &pm_1_0_2, avg_pm01, 0, 500}, {&pm_2_5, &pm_2_5_2, avg_pm25, 0, 500}, {&pm_10_0, &pm_10_0_2, avg_pm10, 0, 500}, {&temp, &temp_2, avg_temp, -40, 85}, {&humidity, &humidity_2, avg_humidity, 0, 100}};
  for (const Avg &v : AVGS) {
    v.a->state = maybe(v.lo, v.hi);
    v.b->state = maybe(v.lo, v.hi);
    const float got = get(v.mean()), a = v.a->state, b = v.b->state;
    const bool right = isnan(a) ? same(got, b) : isnan(b) ? same(got, a) : std::fabs(got - (a + b) / 2) < 1e-3f * (1 + std::fabs(got));
    CHECK("Dual PM: average of two, or the one that reports", right, "a=%g b=%g got=%g", a, b, got);
  }
}

// The upload: the mean of the raw values on top, each sensor's own under "channels".
static void dual_api_round() {
  struct Field { const char *key; Sensor *one, *two; float lo, hi; };
  static const Field FIELDS[] = {{"pm01", &pm_1_0, &pm_1_0_2, 0, 65535}, {"pm02", &pm_2_5_raw, &pm_2_5_raw_2, 0, 65535}, {"pm10", &pm_10_0, &pm_10_0_2, 0, 65535}, {"pm003Count", &pm_0_3um, &pm_0_3um_2, 0, 65535}, {"atmp", &temp_raw, &temp_raw_2, -45, 130}, {"rhum", &humidity_raw, &humidity_raw_2, 0, 100}};
  const bool one_off = rnd(0, 4) == 0, two_off = rnd(0, 4) == 0;
  for (auto &f : FIELDS) {
    f.one->state = one_off ? NAN : maybe(f.lo, f.hi);
    f.two->state = two_off ? NAN : maybe(f.lo, f.hi);
  }
  co2.state = 500;  // this monitor has no CO2 sensor: it must never be sent
  wifi_dbm.state = maybe(-100, 0);
  voc.state = maybe(0, 500);
  nox.state = maybe(0, 500);
  boot_count = rnd(0, 1000);
  const std::string j = api_dual_body();
  mix(j);
  std::map<std::string, double> got;
  CHECK("Dual PM upload: valid JSON", parse(j, got), "%s", j.c_str());
  size_t expected = 3 + 1 + !isnan(voc.state) + !isnan(nox.state);  // boot, resetReason, freeHeap, wifi
  bool right = got["boot"] == boot_count && got["resetReason"] == 1 && got["freeHeap"] == 150000 && !got.count("rco2") && !got.count("channels");
  right = right && got.count("wifi") && got["wifi"] == (isnan(wifi_dbm.state) ? -50 : std::trunc(wifi_dbm.state));
  right = right && isnan(voc.state) != got.count("tvocIndex") && isnan(nox.state) != got.count("noxIndex");
  size_t seen = 0;
  for (auto &f : FIELDS) {
    const float a = f.one->state, c = f.two->state, mean = isnan(a) ? c : isnan(c) ? a : (a + c) / 2;
    const std::string k1 = std::string("channels.1.") + f.key, k2 = std::string("channels.2.") + f.key;
    if (isnan(mean)) right = right && !got.count(f.key);
    else { expected++; right = right && got.count(f.key) && std::fabs(got[f.key] - mean) < 1e-3; }
    right = right && (isnan(a) ? !got.count(k1) : got.count(k1) && std::fabs(got[k1] - a) < 1e-3);
    right = right && (isnan(c) ? !got.count(k2) : got.count(k2) && std::fabs(got[k2] - c) < 1e-3);
    seen += !isnan(a) + !isnan(c);
  }
  CHECK("Dual PM upload: right values, a missing sensor or value left out", right && got.size() == expected + seen, "%s", j.c_str());
  CHECK("Dual PM upload: no channels object without values", (seen == 0) == (j.find("channels") == std::string::npos), "%s", j.c_str());
}

// Update this when you add or remove a check: a check that no longer runs must be noticed.
static const size_t CHECKS = 78;

int main(int argc, char **argv) {
  const unsigned long seed = argc > 1 ? strtoul(argv[1], nullptr, 10) : 1;
  const long rounds = argc > 2 ? atol(argv[2]) : 200000;
  rng.seed((uint32_t) seed);
  s8_options();
  pm_fixed();
  go_fixed();
  for (long i = 0; i < rounds; i++) {
    s8_sync_round();
    s8_calibration_round();
    s8_co2_round();
    pm_round();
    pm_rules_round();
    climate_round();
    go_round();
    api_round();
    dual_sensor_round();
    dual_average_round();
    dual_api_round();
  }
  int failed = 0;
  if (results.size() != CHECKS) {
    // Some checks need a rare combination, which few rounds may not reach.
    const bool enough = rounds >= 1000;
    failed += enough;
    printf("%s  only %zu of the %zu checks ran\n", enough ? "FAIL" : "note", results.size(), CHECKS);
  }
  for (auto &[name, r] : results) {
    failed += r.fails > 0;
    printf("%s  %s", r.fails ? "FAIL" : "ok  ", name.c_str());
    if (r.fails) printf("  (%ld of %ld; first: %s)", r.fails, r.runs, r.first.c_str());
    printf("\n");
  }
  printf("%zu checks, %d failed, seed %lu, %ld rounds, digest %016llx\n", results.size(), failed, seed, rounds, (unsigned long long) digest);
  return failed ? 1 : 0;
}
