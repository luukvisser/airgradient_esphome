<!--
Keep each section short. Do not delete a section: write "None" where it does
not apply, so a reader knows you thought about it.
-->

## What and why

<!-- What the change does and why it is needed, in a few sentences.
Link the issue it fixes ("Fixes #123"), or write "No issue". -->

## Type of change

<!-- Tick exactly one. -->

- [ ] Bug fix (non-breaking change that fixes a problem)
- [ ] New feature (non-breaking change that adds something)
- [ ] Breaking change (existing users must change something)
- [ ] Documentation only
- [ ] Tests, tooling or code quality (no change in behaviour)
- [ ] Dependency update

## Promise

<!-- What this change guarantees, one statement per line, and what it leaves
alone ("Only ...", "No other behaviour changes"). Reviewers judge the change
against these lines. -->

## Breaking change

<!-- Who is affected, what stops working, and what they must do instead.
Write "None" if nothing breaks for existing users. -->

## Tested

<!-- What you ran or measured, on which setup (firmware version, monitor model,
Home Assistant and ESPHome versions, platform), and the result. -->

## Not tested

<!-- What you did not test that could matter: the other monitor, other
Home Assistant or ESPHome versions, real hardware, other platforms.
Write "None" only if that is true. -->

## AI use

<!-- "None", or the agent and the exact model, what it did, and that you
reviewed every changed line yourself. -->

## Checklist

- [ ] One topic: separable changes are in their own pull request.
- [ ] `esphome config` passes locally for every device YAML changed.
- [ ] Host tests ran when a lambda in `packages/` changed (`tests/host/run.sh`).
- [ ] Display or LED images redrawn, or Home Assistant pictures retaken, where the
      `CONTRIBUTING.md` checklist asks for it.
- [ ] Commit messages follow the conventional format.
- [ ] I understand every changed line and can answer questions about it.
- [ ] No secrets, API keys or hardcoded IP addresses in the change or in this text.
