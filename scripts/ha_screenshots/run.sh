#!/usr/bin/env bash
# Takes pictures of the AirGradient ONE in Home Assistant, without a monitor.
# See README.md in this folder.
#
#   run.sh             replace the pictures in docs/images/home-assistant
#   run.sh FOLDER      put them in FOLDER
set -euo pipefail
export LC_ALL=C
unset CDPATH
stop() { echo "$1" >&2; exit 1; }
[[ $# -eq 0 || ( $# -eq 1 && -n $1 && $1 != -* ) ]] || stop "Usage: run.sh [FOLDER]"
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
esphome=$(sed -n 's/^ *"esphome==\(.*\)",$/\1/p' "$repo/pyproject.toml")
[ -n "$esphome" ] || stop "No esphome==X pin found in pyproject.toml"
homeassistant=${HA_VERSION:-2026.12.0}
playwright=1.62.0
work=${XDG_CACHE_HOME:-$HOME/.cache}/airgradient-ha-screenshots
images=${1:-$repo/docs/images/home-assistant}
case $repo$work$images in *:*) stop "Docker cannot use a folder with : in its path" ;; esac
mkdir -p "$work" "$images"

# A second run waits here, because both use the same build folder.
exec 9>"$work/lock"
flock -n 9 || { echo "Waiting for another run"; flock 9; }

# Another build folder has another lock, so it needs other names too.
name=airgradient-ha-screenshots-$(cksum <<<"$work" | cut -d" " -f1)
cleanup() { # setsid: a second Ctrl-C does not reach docker
  setsid -w docker rm -fv "$name-ha" "$name-monitor" "$name-tool" >/dev/null 2>&1 || true
  setsid -w docker network rm "$name" >/dev/null 2>&1 || true
}
trap 'trap "" INT TERM HUP; cleanup' EXIT
trap 'exit 130' INT TERM HUP
cleanup # what a killed run left behind
# --init and TINI_KILL_PROCESS_GROUP make Ctrl-C stop the build too.
tool=(docker run --rm --init -e TINI_KILL_PROCESS_GROUP=1 --name "$name-tool"
  --user "$(id -u):$(id -g)" -e HOME=/tmp -v "$work:/work" -w /work)

echo "Building the simulated monitor"
# shellcheck disable=SC2016 # $1 is for the shell in the container
"${tool[@]}" -v "$repo:/repo:ro" --entrypoint bash "ghcr.io/esphome/esphome:$esphome" -euc '
  rm -rf src components pictures failed.png
  mkdir src pictures
  cp -r /repo/airgradient-one.yaml /repo/packages src/
  cp -r /repo/scripts/ha_screenshots/components .
  esphome config src/airgradient-one.yaml > resolved.yaml || {
    cat resolved.yaml >&2 # says what is wrong
    exit 1
  }
  python3 /repo/scripts/ha_screenshots/simulate.py resolved.yaml monitor.yaml "$1" > count
  esphome -q compile monitor.yaml' bash "$esphome"
"${tool[@]}" "mcr.microsoft.com/playwright:v$playwright-noble" \
  npm install --silent --no-save --no-audit --no-fund "playwright-core@$playwright"

echo "Starting Home Assistant $homeassistant"
# --internal: the containers have no internet. Without --rm their logs stay after a
# crash; cleanup removes them.
docker network create --internal "$name" >/dev/null
docker run -d --name "$name-monitor" --network "$name" --network-alias monitor \
  --user "$(id -u):$(id -g)" -e HOME=/tmp -v "$work:/work:ro" \
  --entrypoint /work/.esphome/build/airgradient-one/.pioenvs/airgradient-one/program \
  "ghcr.io/esphome/esphome:$esphome" >/dev/null
docker run -d --name "$name-ha" --network "$name" --network-alias homeassistant \
  "ghcr.io/home-assistant/home-assistant:$homeassistant" >/dev/null

echo "Taking the pictures"
"${tool[@]}" --network "$name" -v "$here:/scripts:ro" \
  "mcr.microsoft.com/playwright:v$playwright-noble" \
  timeout 600 node /scripts/shots.js "$(cat "$work/count")" || {
  [ $? -ne 124 ] || echo "Stopped after 10 minutes" >&2
  docker logs --tail 15 "$name-monitor" >&2 || true
  docker logs --tail 15 "$name-ha" >&2 || true
  stop "No pictures made; see the messages above"
}
cp "$work"/pictures/*.png "$images/" # only when all of them are there
echo "Pictures are in $images"
