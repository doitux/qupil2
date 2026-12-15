# Qupil – Einstieg für Entwicklungsagenten

Diese Datei enthält keine eigenen Regeln. Verbindlich sind, in dieser Reihenfolge:

1. [.qupil-wissen/themen/qupil2-entwicklungsleitlinien.md](.qupil-wissen/themen/qupil2-entwicklungsleitlinien.md) – Sicherheitsgrenzen S1–S5, Rollen, Arbeitsweise bei jeder Änderung (§4.6), Prüfberichte (§4.7), Freigabegrenzen (§5.3)
2. [.qupil-wissen/themen/qupil2-roadmap-aufgaben.md](.qupil-wissen/themen/qupil2-roadmap-aufgaben.md) – aktueller Arbeitsplan
3. [.qupil-wissen/README.md](.qupil-wissen/README.md) – Überblick über das Projektwissen; fachlich maßgeblich ist das Gesamtkonzept D-01 bis D-36

Kurz vor jeder Änderung: `python3 -I tools/dev/check-rules.py`; vor „fertig“: `tools/dev/check-all.sh`.
Nur erfundene Daten in Tests, Bildern und Dokumenten. Keine Tokens, Passwörter oder Kopplungslinks im Repository.
