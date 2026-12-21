# Instructions for coding agents

This repository holds ESPHome firmware for the AirGradient ONE and Open Air: one YAML
per device, the shared packages under `packages/`, and the tooling that validates,
tests, builds and publishes them. It is a fork of MallocArray/airgradient_esphome. Human
contributors: start at `README.md` and `CONTRIBUTING.md`.

`CONTRIBUTING.md` has the repository layout, the YAML and naming conventions, the commit
format and the pull-request checklist. `CLAUDE.md` has the formatting tooling
(pre-commit hooks, yamlfmt, prettier, ruff). This file adds only what an agent needs on
top of those.

## Commands

    uvx pre-commit run --all-files              # hooks: whitespace, yamlfmt, prettier, ruff
    esphome config airgradient-one.yaml         # validate a device config
    esphome config airgradient-open-air.yaml    #   (run all three when devices change)
    esphome config airgradient-open-air-o-1ppt.yaml
    tests/host/run.sh                           # host tests of the sensor lambdas
    tests/host/selftest.sh                      # checks that run.sh notices mistakes
    scripts/render_previews/run.sh /tmp/preview # redraw display and LED images (Docker)
    scripts/ha_screenshots/run.sh               # retake the Home Assistant pictures (Docker)

Run the hooks and the checks that cover your change before you say it is done. CI runs
the hooks, `esphome config` for every device and the host tests.

## Rules

- **Conventional commits**: `type: short description`, subject under 72 characters
  (`feat`, `fix`, `refactor`, `docs`, `ci`, `chore`). See `CONTRIBUTING.md`.
- **ESPHome custom tags are valid YAML** (`!include`, `!lambda`, `!secret`, `!extend`).
  Never "fix" or reformat them away; yamlfmt and `check-yaml --unsafe` handle them.
- **YAML is formatted with yamlfmt, Markdown with prettier** — not the other way round:
  prettier cannot parse ESPHome tags.
- **Re-stage auto-fixed files** after the hooks run; they fix whitespace, EOF newlines
  and formatting in place.
- **Pictures follow the code.** A display page or LED mode changed: redraw with
  `scripts/render_previews/run.sh`. An entity of the ONE changed: retake with
  `scripts/ha_screenshots/run.sh`. Both need Docker.
- **Firmware behavior changes** need `esphome config` for every device, and the host
  tests when a lambda in `packages/` changed. `tests/host/README.md` lists what the host
  tests do not cover; say so in the pull request.
- **No secrets, API keys or hardcoded IP addresses** in any tracked file; credential
  fields stay commented out.
- **Releases are tagged `<slug>/vX.Y.Z`** (see "Cutting a release" in
  `CONTRIBUTING.md`). Do not bump versions, push tags or publish anything unless the
  user asks.
- **One topic per pull request, English everywhere.** The pull-request template asks
  which agent and model prepared it; answer that section.
