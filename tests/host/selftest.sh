#!/usr/bin/env bash
# Checks that run.sh notices mistakes: every case must give the documented exit code and
# the expected message. Mistakes are made in a copy of packages/ and tests/host/.
set -euo pipefail

unset PACKAGES_DIR
self=$(realpath "${BASH_SOURCE[0]}")
repo=$(realpath "${self%/*}/../..")
run=${repo}/tests/host/run.sh
work=$(mktemp -d)
trap 'rm -rf "${work}"' EXIT
bad=0

expect() { # description, exit code, text in the output, command...
  local what=$1 want=$2 text=$3 rc=0
  shift 3
  "$@" > "${work}/out" 2>&1 || rc=$?
  if [[ ${rc} == "${want}" ]] && grep -qF -- "${text}" "${work}/out"; then
    echo "ok    ${what}"
  else
    echo "FAIL  ${what}: exit ${rc}, expected ${want} with: ${text}"
    tail -n 3 "${work}/out"
    bad=1
  fi
}

mistake() { # description, exit code, text in the output, file, text that occurs once, replacement
  rm -rf "${work}/repo"
  mkdir -p "${work}/repo/tests"
  cp -r "${repo}/packages" "${work}/repo/packages"
  cp -r "${repo}/tests/host" "${work}/repo/tests/host"
  python3 -I - "${work}/repo/$4" "$5" "$6" << 'EDIT'
import sys

path, old, new = sys.argv[1:]
text = open(path, encoding="utf-8").read()
if text.count(old) != 1:
    sys.exit(f"selftest.sh: {old!r} occurs {text.count(old)} times in {path}")
open(path, "w", encoding="utf-8").write(text.replace(old, new))
EDIT
  expect "$1" "$2" "$3" "${work}/repo/tests/host/run.sh" 1 2000
}

pms=packages/sensor_pms5003.yaml pmst=packages/sensor_pms5003t.yaml sht=packages/sensor_sht40.yaml
aqi=packages/sensor_pm25_aqi.yaml host=tests/host

expect "the real packages pass" 0 " 0 failed" "${run}" 1 2000
expect "rounds that are not a number" 2 "usage:" "${run}" 1 abc
expect "zero rounds" 2 "usage:" "${run}" 1 0
expect "a seed that is not a number" 2 "usage:" "${run}" x 10
expect "an argument too many" 2 "usage:" "${run}" 1 10 10
expect "no packages folder" 2 "did not run to the end" env PACKAGES_DIR="${work}/missing" "${run}" 1 10
expect "no temporary folder" 2 "mktemp" env TMPDIR="${work}/missing" "${run}" 1 10

mistake "a Palas preset ignores the intercept" 1 "FAIL  PM2.5: values typed over a Palas" \
  "${pms}" 'if (palas && intercept == 0.0)' 'if (palas)'
mistake "a Palas factor as the web UI shows it" 1 "FAIL  PM2.5: only a Palas factor" \
  "${pmst}" ' || fabsf(factor - shown) < 0.00005f' ''
mistake "a missing particle count" 1 "FAIL  PM2.5: unknown while batch" \
  "${pmst}" 'if (batch && isnan(pm_0_3um_raw))' 'if (false)'
mistake "the two PM2.5 lambdas differ" 1 "FAIL  PM2.5: PMS5003 and PMS5003T agree" \
  "${pmst}" 'return result < 0.0 ? 0.0 : result;' 'return result < 0.0 ? 0.0 : result * 1.5;'
mistake "a jump at zero" 1 "FAIL  PM2.5: rises smoothly with raw" \
  "${pms}" 'result = std::min(result, pm_2_5_calibrated);' ''
mistake "a jump at zero on the Open Air" 1 "FAIL  PM2.5: known outcomes" \
  "${pmst}" 'result = std::min(result, pm_2_5_calibrated);' ''
mistake "a jump from the count to the raw value" 1 "FAIL  PM2.5: no jump from the particle count" \
  "${pms}" '- 25.0) / 6.0;' '- 25.0) / 12.0;'
mistake "no change from the count to the raw value on the Open Air" 1 "FAIL  PM2.5: no jump from the particle count" \
  "${pmst}" 'pm_2_5_calibrated_low < 31.0' 'false'
mistake "the raw value already counts at 25" 1 "FAIL  PM2.5: the raw value counts only above 25" \
  "${pms}" 'pm_2_5_calibrated_low <= 25.0' 'pm_2_5_calibrated_low < 25.0'
mistake "the raw value already counts at 25 on the Open Air" 1 "FAIL  PM2.5: the raw value counts only above 25" \
  "${pmst}" 'pm_2_5_calibrated_low <= 25.0' 'pm_2_5_calibrated_low < 25.0'
mistake "unknown humidity at zero" 1 "FAIL  PM2.5: without humidity" \
  "${pmst}" 'if (pm_2_5_calibrated <= 0) {' 'if (pm_2_5_calibrated < 0) {'
mistake "a renamed setting" 2 "expected exactly one" \
  "${sht}" $'\n    id: humidity_scale\n' $'\n    id: humidity_scale_renamed\n'
mistake "a filter after a tested lambda" 2 "humidity has a filter that is not tested" \
  "${sht}" '0.0f, 100.0f);' $'0.0f, 100.0f);\n      - offset: 5'
mistake "a filter on the particle count" 2 "pm_0_3um has a filter that is not tested" \
  "${pms}" $'    update_interval: $pm_update_interval\n' $'        - multiply: 2\n    update_interval: $pm_update_interval\n'
mistake "a filter on the AQI" 2 "pm_2_5_aqi has a filter that is not tested" \
  "${aqi}" $'    filters:\n      - lambda: |-\n' $'    filters:\n      - multiply: 2\n      - lambda: |-\n'
mistake "an AQI that follows the wrong sensor" 2 "does not follow pm_2_5" \
  "${aqi}" $'    source_id: pm_2_5\n' $'    source_id: pm_2_5_raw\n'
mistake "an AQI that is not rounded" 1 "FAIL  AQI: a whole number" \
  "${aqi}" 'return round((100.0' 'return ((100.0'
mistake "a filter on the raw temperature" 2 "temp_raw has a filter that is not tested" \
  "${pmst}" $'      id: temp_raw\n' $'      id: temp_raw\n      filters:\n        - offset: 2\n'
mistake "a default that switches batch correction on" 1 "FAIL  PM2.5: default settings" \
  "${pms}" 'initial_value: 100.0' 'initial_value: 2.838'
mistake "a default factor that is not 1" 1 "FAIL  PM2.5: default settings" \
  "${pmst}" 'initial_value: 100.0' 'initial_value: 200.0'
mistake "a default intercept" 1 "FAIL  PM2.5: default settings" \
  "${pms}" $'max_value: 10.0\n    step: 0.1\n    initial_value: 0.0' $'max_value: 10.0\n    step: 0.1\n    initial_value: 10.0'
mistake "a batch preset on a new device" 1 "FAIL  PM2.5: no batch preset" \
  "${pmst}" 'initial_option: "None (manual)"' 'initial_option: "PMS5003T_20241222"'
mistake "a filter on the raw temperature of the SHT40" 2 "temp_raw has a filter that is not tested" \
  "${sht}" $'      id: temp_raw\n' $'      id: temp_raw\n      filters:\n        - offset: 2\n'
mistake "a GO IAQS deduction when the scores differ" 1 "FAIL  GO IAQS: documented anchors" \
  packages/sensor_go_iaqs.yaml 'pm25_score == co2_score && ' ''
mistake "a GO IAQS score that jumps at an anchor" 1 "FAIL  GO IAQS: between the anchors" \
  packages/sensor_go_iaqs.yaml '(int)round(8.0f - (pm25 - 10.0f))' '7'
while read -r setting low high value wrong; do
  for sensor in "${sht}|SHT40: defaults change nothing" "${pmst}|PMS5003T: AirGradient's"; do
    limits=$'    id: '"${setting}"$'\n    min_value: '"${low}"$'\n    max_value: '"${high}"$'\n    step: 0.01\n    initial_value: '
    mistake "a default ${setting} in ${sensor%%|*}" 1 "FAIL  ${sensor#*|}" \
      "${sensor%%|*}" "${limits}${value}" "${limits}${wrong}"
  done
done << 'DEFAULTS'
temp_scale 0.5 2.0 1.0 1.1
temp_offset -10.0 10.0 0.0 1.0
humidity_scale 0.5 2.0 1.0 1.1
humidity_offset -20.0 20.0 0.0 1.0
DEFAULTS
mistake "a preset that is not restored" 2 "pm_2_5_batch_preset is not restored" \
  "${pms}" $'initial_option: "None (manual)"\n    restore_value: true' $'initial_option: "None (manual)"\n    restore_value: false'
mistake "a number that overflows" 2 "FAIL  sanitizer error" \
  "${pms}" 'double result = 0.0;' 'double result = 0.0; int big = 2147483647; big += (int) scaling + 1; if (big < 5) return big;'
mistake "a variable without a value" 2 "FAIL  uninitialised memory" \
  "${pms}" 'double result = 0.0;' 'double result = 0.0; float u; if (humidity > 200) u = 1; if (u != 0) return 1;'
mistake "builds that give different results" 2 "with and without sanitizers" \
  "${host}/harness.cpp" 'rng.seed((uint32_t) seed);' $'\n#ifdef __SANITIZE_ADDRESS__\nrng.seed(8);\n#else\nrng.seed(9);\n#endif\n'
pmst2=packages/sensor_pms5003t_2.yaml avg=packages/sensor_pm25_dual_avg.yaml api2=packages/airgradient_api_dual_pm.yaml
mistake "the second PM sensor reads the first one's particle count" 1 "FAIL  Dual PM: sensor 2 corrects PM2.5" \
  "${pmst2}" 'const double pm_0_3um_raw = id(pm_0_3um_2).state;' 'const double pm_0_3um_raw = id(pm_0_3um).state;'
mistake "the second PM sensor differs from the first" 1 "FAIL  Dual PM: sensor 2 corrects PM2.5" \
  "${pmst2}" 'return result < 0.0 ? 0.0 : result;' 'return result < 0.0 ? 0.0 : result * 1.5;'
mistake "the second PM sensor uses the first one's temperature offset" 1 "FAIL  Dual PM: sensor 2 corrects temperature" \
  "${pmst2}" '+ id(temp_offset_2).state;' '+ id(temp_offset).state;'
mistake "the second PM sensor uses the first one's humidity offset" 1 "FAIL  Dual PM: sensor 2 corrects humidity" \
  "${pmst2}" '+ id(humidity_offset_2).state;' '+ id(humidity_offset).state;'
mistake "a timeout filter that publishes a value" 2 "humidity_raw_2 has a timeout filter" \
  "${pmst2}" $'        - timeout: $pm_dead_after\n    update_interval: $pm_update_interval' $'        - timeout:\n            timeout: $pm_dead_after\n            value: 0\n    update_interval: $pm_update_interval'
mistake "a timeout filter of 0 seconds" 2 "humidity_raw_2 has a timeout filter" \
  "${pmst2}" $'        - timeout: $pm_dead_after\n    update_interval: $pm_update_interval' $'        - timeout: 0s\n    update_interval: $pm_update_interval'
mistake "a timeout time that is a tagged text" 2 "humidity_raw_2 has a timeout filter" \
  "${pmst2}" $'        - timeout: $pm_dead_after\n    update_interval: $pm_update_interval' $'        - timeout: !lambda $pm_dead_after\n    update_interval: $pm_update_interval'
mistake "a timeout time that is a secret" 2 "humidity_raw_2 has a timeout filter" \
  "${pmst2}" $'        - timeout: $pm_dead_after\n    update_interval: $pm_update_interval' $'        - timeout: !secret $pm_dead_after\n    update_interval: $pm_update_interval'
mistake "two timeout filters" 2 "pm_1_0_2 has more than one timeout filter" \
  "${pmst2}" $'        - timeout: $pm_dead_after\n    pm_10_0:' $'        - timeout: $pm_dead_after\n        - timeout: $pm_dead_after\n    pm_10_0:'
mistake "a filter on the PM10.0 of the first sensor" 2 "pm_10_0 has a filter that is not tested" \
  "${pmst}" $'        - throttle_average: $pm_publish_interval\n    pm_0_3um:' $'        - throttle_average: $pm_publish_interval\n        - multiply: 2\n    pm_0_3um:'
mistake "a filter on the PM1.0 of the second sensor" 2 "pm_1_0_2 has a filter that is not tested" \
  "${pmst2}" $'        - timeout: $pm_dead_after\n    pm_10_0:' $'        - timeout: $pm_dead_after\n        - multiply: 2\n    pm_10_0:'
mistake "an average that gives up when sensor 1 is missing" 1 "FAIL  Dual PM: average" \
  "${avg}" $'id(temp_2).state;\n      if (isnan(a)) return b;' $'id(temp_2).state;\n      if (isnan(a)) return NAN;'
mistake "an upload with an empty channel object, which the strict parser refuses" 1 "FAIL  Dual PM upload: valid JSON" \
  "${api2}" 'if (c.empty()) return;' ''
mistake "an upload that does not average" 1 "FAIL  Dual PM upload: right values" \
  "${api2}" 'return (a + b) / 2.0f;' 'return a;'
mistake "an upload that truncates the mean of the two particle counts" 1 "FAIL  Dual PM upload: right values" \
  "${api2}" 'to_string(pm01);' 'to_string((int)pm01);'
mistake "an upload that truncates a channel value" 1 "FAIL  Dual PM upload: right values" \
  "${api2}" 'c += std::string("\"") + name + "\":" + to_string(v);' 'c += std::string("\"") + name + "\":" + to_string((int)v);'
mistake "a temperature setting of the second sensor that is not restored" 2 "temp_offset_2 is not restored" \
  "${pmst2}" $'    id: temp_offset_2\n    min_value: -10.0\n    max_value: 10.0\n    step: 0.01\n    initial_value: 0.0\n    restore_value: true' $'    id: temp_offset_2\n    min_value: -10.0\n    max_value: 10.0\n    step: 0.01\n    initial_value: 0.0\n    restore_value: false'
mistake "a dual-PM check that is not called" 1 "checks ran" \
  "${host}/harness.cpp" $'    dual_average_round();\n' ''
mistake "a group of checks that is not called" 1 "checks ran" \
  "${host}/harness.cpp" $'    climate_round();\n' ''
mistake "a sandbox with the host's network" 2 "the sandbox is not isolated" \
  "${host}/run.sh" '--unshare-all' '--unshare-all --share-net'
mistake "a sandbox that can write to the packages" 2 "the sandbox is not isolated" \
  "${host}/run.sh" "--ro-bind \"\${packages}\"" "--bind \"\${packages}\""
mistake "a sandbox with a home directory" 2 "the sandbox is not isolated" \
  "${host}/run.sh" '--tmpfs /tmp' '--tmpfs /tmp --tmpfs /home'
mistake "a sandbox that can write to the tests" 2 "the sandbox is not isolated" \
  "${host}/run.sh" "--ro-bind \"\${repo}/tests/host\"" "--bind \"\${repo}/tests/host\""
mistake "a sandbox with root's home directory" 2 "the sandbox is not isolated" \
  "${host}/run.sh" '--tmpfs /tmp' '--tmpfs /tmp --tmpfs /root'
mistake "a run over the time limit" 2 "stopped at the 600 s limit" \
  "${host}/run.sh" '--foreground 600' '--foreground 1'
exit "${bad}"
