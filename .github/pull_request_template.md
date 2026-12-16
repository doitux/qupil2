<!-- Leitlinien: .qupil-wissen/themen/qupil2-entwicklungsleitlinien.md, "Arbeitsweise bei jeder Änderung" -->

## Was soll danach funktionieren?

## Auswirkung
- **Was hängt daran?** (Seiten, Daten, Sync, Schüler-App, ältere Geräte)
- **Welche festen Regeln gelten?** (z. B. TextTouch, antippbar heißt reagiert, nichts Privates nach außen)
- **Welcher Test beweist es?** (Test-/Fallname; bei Datenpfaden: erst rot, dann grün)

## Sicherheitsgrenzen
<!-- Nur ankreuzen, was wirklich betroffen ist. Bei einem Kreuz: Checkliste S1–S5 aus den Leitlinien durchgehen. -->
- [ ] S1 Schülerdaten · [ ] S2 Migration · [ ] S3 Stundenabschlüsse · [ ] S4 Private Inhalte · [ ] S5 Cloud-Daten
- [ ] Keine betroffen

## Geprüft
- [ ] `tools/dev/check-all.sh` grün (Regeln, Bau, Tests ohne UI)
- [ ] betroffene UI-Fälle in Handy- und Breitformat, Bilder angesehen
- [ ] Prüfbericht für den Reviewer (nur an kritischen Stellen, siehe Leitlinien)
- [ ] `docs/` im selben PR nachgezogen, wenn sich beschriebenes Verhalten geändert hat; `.qupil-wissen` bei neuen Entscheidungen (Leitlinien §4.5)

## Nicht geprüft / nicht Teil dieser Änderung
