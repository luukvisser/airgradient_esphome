#!/usr/bin/env bash
# Checks that run.sh notices mistakes: every case must give the documented exit code and
# the expected message. Mistakes are made in a copy of packages/ and tests/host/.
set -euo pipefail

unset PACKAGES_DIR
repo=$(realpath "$(dirname "$(realpath "${BASH_SOURCE[0]}")")/../..")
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
host=tests/host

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
mistake "unknown humidity at zero" 1 "FAIL  PM2.5: without humidity" \
  "${pmst}" 'if (pm_2_5_calibrated <= 0) {' 'if (pm_2_5_calibrated < 0) {'
mistake "a renamed setting" 2 "expected exactly one" \
  "${sht}" $'\n    id: humidity_scale\n' $'\n    id: humidity_scale_renamed\n'
mistake "a filter after a tested lambda" 2 "humidity has a filter that is not tested" \
  "${sht}" '0.0f, 100.0f);' $'0.0f, 100.0f);\n      - offset: 5'
mistake "a filter on the particle count" 2 "pm_0_3um has a filter that is not tested" \
  "${pms}" $'    update_interval: $pm_update_interval\n' $'        - multiply: 2\n    update_interval: $pm_update_interval\n'
mistake "a preset that is not restored" 2 "pm_2_5_batch_preset is not restored" \
  "${pms}" $'initial_option: "None (manual)"\n    restore_value: true' $'initial_option: "None (manual)"\n    restore_value: false'
mistake "a number that overflows" 2 "FAIL  sanitizer error" \
  "${pms}" 'double result = 0.0;' 'double result = 0.0; int big = 2147483647; big += (int) scaling + 1; if (big < 5) return big;'
mistake "a variable without a value" 2 "FAIL  uninitialised memory" \
  "${pms}" 'double result = 0.0;' 'double result = 0.0; float u; if (humidity > 200) u = 1; if (u != 0) return 1;'
mistake "builds that give different results" 2 "with and without sanitizers" \
  "${host}/harness.cpp" 'rng.seed((uint32_t) seed);' $'\n#ifdef __SANITIZE_ADDRESS__\nrng.seed(8);\n#else\nrng.seed(9);\n#endif\n'
mistake "a group of checks that is not called" 1 "checks ran" \
  "${host}/harness.cpp" $'    climate_round();\n' ''
mistake "a sandbox with the host's network" 2 "the sandbox is not isolated" \
  "${host}/run.sh" '--unshare-all' '--unshare-all --share-net'
mistake "a sandbox that can write to the packages" 2 "the sandbox is not isolated" \
  "${host}/run.sh" "--ro-bind \"\${packages}\"" "--bind \"\${packages}\""
mistake "a sandbox with a home directory" 2 "the sandbox is not isolated" \
  "${host}/run.sh" '--tmpfs /tmp' '--tmpfs /tmp --tmpfs /home'
mistake "a run over the time limit" 2 "stopped at the 600 s limit" \
  "${host}/run.sh" '--foreground 600' '--foreground 1'
exit "${bad}"
