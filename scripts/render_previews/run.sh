#!/usr/bin/env bash
# Draws every display page and LED mode with the code in packages/, without a
# monitor. See README.md in this folder.
#
#   run.sh             redraw the images in docs/images
#   run.sh FOLDER      draw into FOLDER; readings can be set, e.g. CO2=1400
set -euo pipefail
export LC_ALL=C
unset CDPATH
stop() { echo "$1" >&2; exit 1; }
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
version=$(sed -n 's/^ *"esphome==\(.*\)",$/\1/p' "$repo/pyproject.toml")
[ -n "$version" ] || stop "No esphome==X pin found in pyproject.toml"
work=${XDG_CACHE_HOME:-$HOME/.cache}/airgradient-render
args=()
readings=()
if [ $# -gt 0 ]; then
  [[ $# -eq 1 && -n $1 && $1 != -* ]] || stop "Usage: run.sh [FOLDER]"
  for name in CO2 PM25 TEMP HUMIDITY VOC NOX LED_BRIGHTNESS LED_FADE; do
    [ -n "${!name+set}" ] || continue
    case $name in
      LED_*) valid='^([0-9]|[1-9][0-9]|100)$' what="a whole number from 0 to 100" ;;
      *) valid='^(-?[0-9]+(\.[0-9]+)?|nan)$' what="a plain number such as 6.4, or nan" ;;
    esac
    [[ ${!name} =~ $valid ]] || stop "$name must be $what, not '${!name}'"
    readings+=(-e "$name=${!name}")
  done
  mkdir -p "$1"
  images=$(cd "$1" && pwd)
  args=(overview)
else
  images=$repo/docs/images
fi
case $repo$work$images in *:*) stop "Docker cannot use a folder with : in its path" ;; esac
mkdir -p "$work"

# --init and TINI_KILL_PROCESS_GROUP make Ctrl-C stop the build too.
# In the container:
# - The lock makes a second run wait, because both use the same build folder.
# - The build (.esphome) is kept, so a next run only compiles what changed.
# - sed removes the web server settings: the host platform has no web server.
docker run --rm --init -e TINI_KILL_PROCESS_GROUP=1 \
  --user "$(id -u):$(id -g)" -e HOME=/tmp "${readings[@]}" \
  -v "$repo:/repo:ro" -v "$work:/work" -v "$images:/images" \
  --entrypoint bash "ghcr.io/esphome/esphome:$version" -euc '
    exec 9>/work/lock
    flock 9
    if [ $# -gt 0 ]; then rm -f /images/overview.png /images/{display,led}/*.png; fi
    mkdir -p /work/src /work/out
    cd /work/src
    rm -rf packages components /work/out/*
    cp -r /repo/scripts/render_previews/{render.yaml,draw.py,components} /repo/packages .
    sed -i -zE "s/\n *web_server:(\n *sorting_[a-z_]+: [^\n]*)+//g" packages/*.yaml
    esphome -q compile render.yaml
    timeout 60 .esphome/build/render-previews/.pioenvs/render-previews/program
    python3 draw.py /work/out packages /images "$@"' bash "${args[@]}"
echo "Images are in $images"
