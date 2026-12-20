#!/usr/bin/env bash
# Build and run the sensor lambdas on this machine, isolated with bubblewrap: no
# network, no home directory, the repository read-only. Needs g++, bubblewrap and
# Python 3 with PyYAML from the system packages.
#
# Usage: tests/host/run.sh [seed] [rounds]
# Exit code: 0 all checks pass, 1 a check failed, 2 anything else: wrong arguments, the
# sandbox or build did not work, a sanitizer error, or the 600 s limit.
set -euo pipefail

seed=${1:-1} rounds=${2:-200000}
if [[ $# -gt 2 ]] || ! [[ ${seed} =~ ^[0-9]{1,9}$ && ${rounds} =~ ^[1-9][0-9]{0,8}$ ]]; then
  echo "usage: run.sh [seed] [rounds]: whole numbers of at most 9 digits, rounds at least 1" >&2
  exit 2
fi

self=$(realpath "${BASH_SOURCE[0]}") || exit 2
repo=$(realpath "${self%/*}/../..") || exit 2
packages=${PACKAGES_DIR:-${repo}/packages} # another copy, e.g. to test the tests
work=$(mktemp -d) || exit 2
trap 'rm -rf "${work}" || true' EXIT

rc=0
# --foreground: otherwise Ctrl-C does not reach the sandbox.
timeout --foreground 600 bwrap --unshare-all --die-with-parent --new-session --clearenv \
  --setenv PATH /usr/bin --setenv LC_ALL C.UTF-8 \
  --setenv ASAN_OPTIONS exitcode=99 --setenv UBSAN_OPTIONS exitcode=99:print_stacktrace=1 \
  --ro-bind /usr /usr --symlink usr/bin /bin --symlink usr/lib /lib \
  --symlink usr/lib64 /lib64 --proc /proc --dev /dev --tmpfs /tmp \
  --ro-bind "${repo}/tests/host" /src --ro-bind "${packages}" /packages \
  --bind "${work}" /work --chdir /work \
  /usr/bin/bash -s -- "${seed}" "${rounds}" <<'INSIDE' || rc=$?
set -euo pipefail
# The promises above: read-only sources, no home directory, only the loopback interface.
if [[ -w /src || -w /packages || -w /usr || -e /home || -e /root ]] ||
  ! grep -q '^ *lo:' /proc/net/dev || [[ $(grep -c : /proc/net/dev) != 1 ]]; then
  echo "the sandbox is not isolated"
  exit 2
fi
python3 -I /src/extract.py /packages > lambdas.inc || exit 2
flags=(-std=c++20 -Wall -Wextra -I/work -I/src /src/harness.cpp)
# The last two fill uninitialised variables differently; all results must agree. Without
# optimisation, because the compiler may otherwise remove such a variable.
g++ -O1 -g -fsanitize=address,undefined,float-cast-overflow,float-divide-by-zero \
  -fno-sanitize-recover=all "${flags[@]}" -o san & a=$!
g++ -O0 -w -ftrivial-auto-var-init=zero "${flags[@]}" -o zero & b=$!
g++ -O0 -w -ftrivial-auto-var-init=pattern "${flags[@]}" -o pattern & c=$!
wait "$a" && wait "$b" && wait "$c" || exit 2
rc=0
./zero "$@" > zero.txt & a=$!
./pattern "$@" > pattern.txt & b=$!
./san "$@" > san.txt || rc=$?
cat san.txt
wait "$a" || true
wait "$b" || true
tail -n 1 zero.txt | grep -q digest || { echo "FAIL  run did not finish"; exit 2; }
if ! cmp -s zero.txt pattern.txt; then
  echo "FAIL  uninitialised memory changes a result"
  diff zero.txt pattern.txt || true
  exit 2
fi
echo "ok    uninitialised memory does not change any result"
case ${rc} in 0 | 1) ;; *) echo "FAIL  sanitizer error or crash, see above"; exit 2 ;; esac
if ! cmp -s san.txt zero.txt; then
  echo "FAIL  the builds with and without sanitizers give different results"
  diff san.txt zero.txt || true
  exit 2
fi
[[ ${rc} == 0 ]] || exit 10 # not 1: bwrap and bash use that for their own errors
INSIDE
case ${rc} in
  0) ;;
  10) exit 1 ;;
  124) echo "run.sh: stopped at the 600 s limit" >&2; exit 2 ;;
  *) echo "run.sh: the tests did not run to the end (code ${rc})" >&2; exit 2 ;;
esac
