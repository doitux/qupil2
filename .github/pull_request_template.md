<!-- Guidelines: .qupil-wissen/themen/qupil2-entwicklungsleitlinien.md, "Arbeitsweise bei jeder Änderung" (German) -->

## What should work afterwards?

## Impact
- **What depends on it?** (pages, data, sync, student app, older devices)
- **Which fixed rules apply?** (e.g. TextTouch, tappable means it reacts, nothing private leaves the device)
- **Which test proves it?** (test/case name; for data paths: red first, then green)

## Safety boundaries
<!-- Tick only what is really affected. If anything is ticked, go through checklist S1–S5 in the guidelines. -->
- [ ] S1 student data · [ ] S2 migration · [ ] S3 lesson completions · [ ] S4 private content · [ ] S5 cloud data
- [ ] None affected

## Checked
- [ ] `tools/dev/check-all.sh` green (rules, build, tests without UI)
- [ ] affected UI cases in phone and wide layout, screenshots looked at
- [ ] Review report for the reviewer (asks for the whole new code in depth, holds "Abgleich mit den Leitlinien", names the open points of the phase) (only at critical points, see guidelines)
- [ ] `docs/` updated in the same PR if documented behaviour changed; `.qupil-wissen` for new decisions (guidelines §4.5)

## Not checked / not part of this change
