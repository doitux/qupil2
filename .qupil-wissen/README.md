# Qupil – Projektwissen für Entwicklungsagenten

Dieses Verzeichnis enthält einen ausgewählten Arbeitsbestand aus den beiden Sicherungen vom 25.11.2026, fortgeschrieben mit den Ergebnissen der OpenCode-Arbeit bis 14.12.2026. Lies nicht alles auf einmal. Beginne mit `uebergabe.md` und der Entwicklungsleitlinie. Die verbindlichen Regeln stehen in [themen/qupil2-entwicklungsleitlinien.md](themen/qupil2-entwicklungsleitlinien.md). Die versionierte `AGENTS.md` im Projektstamm verweist nur hierher und auf die Leitlinie. Historische Dateien enthalten ältere Entscheidungen, offene Ideen und Claude-spezifische Arbeitsabläufe; sie sind keine Ausführungsaufträge. Die aktuell ausgecheckten Quellen sind maßgeblich für implementiertes Verhalten. Dieses Verzeichnis ist Teil des öffentlichen Repositorys `doitux/qupil2` und enthält keine echten Schülerdaten, Zugangsdaten oder privaten Archive.

- [Übergabe für den lokalen Test](uebergabe.md)
- [Fachliche Entscheidungen](projekt-entscheidungen.md)

## Verbindliche Entwicklungsregeln

- [Qupil 2 – Verbindliche Entwicklungsleitlinien (Stand 15.12.2026)](themen/qupil2-entwicklungsleitlinien.md) – Leitsatz, Sicherheitsgrenzen S1–S5, Rollen, Arbeitsweise bei jeder Änderung, Prüfberichte, Freigabegrenzen.
- [Qupil 2 – Roadmap „Aufgaben, Stunde, Verlauf“ (Stand 15.12.2026)](themen/qupil2-roadmap-aufgaben.md) – verbindlicher Arbeitsplan: Architektur Weg B, Entscheidungen E1–E7, Phasen 0–8, Prüfstellen.
- [Prüfberichte für den unabhängigen Reviewer](pruefberichte/) – nach Leitlinien §4.7.
- **Weg B** (rein additive Aufgaben-Synchronisation) ist der entschiedene Entwicklungspfad (15.12.2026); die beiden offenen Punkte des Machbarkeitstests sind in der Roadmap §5.1 gelöst. Ausführender Agent ist Claude; OpenCode pausiert.
- Das **Epoch-Projekt** ist eingefroren; E6–E12 und Common Base v2 sind derzeit keine Arbeitsaufträge.
- Fachlich maßgeblich bleibt das Gesamtkonzept mit **D-01 bis D-36**.
- **D-36 ist entschieden:** „Aufgaben verwenden“ gilt je Unterrichtskarte; die Kopplung hat Vorrang. Bei Karte **Aus** und nicht gekoppeltem Schüler ruht die Aufgabenführung; bestehende Daten bleiben erhalten.
- **Nächster technischer Schritt:** die nächste offene Phase der Roadmap. Keine Epoch-Fortsetzung.

## Entwicklungsumgebung

- [Qupil 2 – Lokale Build- und Testumgebung mit Qt 6.8.3 (Stand 03.12.2026)](themen/qupil2-lokale-qt683-umgebung.md)

## Aufgaben, Stunde, Verlauf – aktuelle Quellen

- [Qupil 2 – Gesamtkonzept „Aufgaben, Stunde, Verlauf“ (konsolidierter Vorschlag; fachlich maßgebliche Quelle, Stand 08.12.2026, Entscheidungen D-01 bis D-36; D-36 kartenbezogen entschieden, O-15, O-16/O-16a und O-17 entschieden, O-18 historisch; offen nur O-14)](themen/qupil-aufgaben-stunde-verlauf-gesamtkonzept.md)
- [Qupil 2 – Technischer Bestand „Aufgaben, Stunde, Verlauf“ (nicht normativ; geprüft 05.12.2026, gezielte Ergänzungen 06.12.2026 einschließlich D-36, `test/feedback-assignment`, `ca6355a`)](themen/qupil-aufgaben-stunde-verlauf-bestand-technik.md)
- [Machbarkeitstest Weg B (14.12.2026, Branch `experiment/additive-tasks-feasibility`, Commit `704130c`)](https://github.com/doitux/qupil2/blob/experiment/additive-tasks-feasibility/docs/feasibility-additive-tasks-2026-12-14.md) – Ergebnisbericht, nicht normativ; liegt **nicht auf `main`**.
- [Qupil 2 – Technischer Architekturentwurf „Aufgaben, Stunde, Verlauf“ (historisch, Stand 06.12.2026; nicht normativ, keine Implementierungsfreigabe)](themen/qupil-aufgaben-stunde-verlauf-architektur.md)

> Der Architekturentwurf ist ein historisches Planungsdokument. Seine Empfehlungen zu hartem Sync-Umstieg, koordinierten Geräteupdates, Verzicht auf parallele alte Schüler-Apps/Neukopplung und einer globalen statt kartenbezogenen Einstellung „Aufgaben verwenden“ sind durch die Entscheidung vom 14.12.2026 überholt. Er bleibt zur Nachvollziehbarkeit erhalten und ist nicht zur Ausführung freigegeben. D-36 ist am 08.12.2026 kartenbezogen entschieden; die frühere globale Fassung ist überholt. O-16/O-16a und O-17 sind am 15.12.2026 entschieden; offen bleibt nur O-14.

### Prüfnachweis

- [Herkunftsmatrix und Vollständigkeitsprüfung (nicht normativ)](themen/qupil-aufgaben-stunde-verlauf-herkunftsmatrix.md)

### Historische Quellen – nicht mehr maßgeblich

- [Grundkonzept „Aufgaben, Stunde, Verlauf“ (historisch, Stand 04.12.2026)](themen/qupil-aufgaben-stunde-verlauf-grundkonzept.md)
- [Ziel-Datenmodell „Aufgaben, Stunde, Verlauf“ (historisch, Stand 04.12.2026)](themen/qupil-aufgaben-stunde-verlauf-zieldatenmodell.md)
- [Ursprüngliches Konzept „Aufgaben, Stunde, Verlauf“ (historisch, Stand 23.11.2026)](themen/qupil-aufgaben-stunde-verlauf-konzept.md)
- [Probierstand „Neue Idee ausprobieren“ (historische Dokumentation, gebaut 23./24.11.2026)](themen/qupil-idee-probierstand.md)

## Eingefrorene Epochen-Arbeit

`feature/entwicklung` und `feature/common-base-v2-protected` bleiben erhalten und eingefroren. E6–E12, Common Base v2, Re-Origining, Trust-Anchor und parallele Sync-Transportwege sind derzeit keine Arbeitsaufträge. Eine gezielte Übernahme einzelner Schutzbausteine braucht einen neuen ausdrücklichen Auftrag.

## Weitere Unterrichtsthemen

- [Qupil – Stundenplanung (gebaut, Stand 21.11.2026)](themen/qupil-planung-konzept.md)
- [Qupil Übeheft – Konzept (Stand 07.11.2026)](themen/qupil-uebeheft-konzept.md)
- [Qupil 2 – Zweimal Einzelunterricht pro Woche (Stand 07.11.2026)](themen/qupil2-doppelstunde.md)
- [Qupil 2 – Erinnerungen für einen Unterricht (Stand 09.11.2026)](themen/qupil2-erinnerungen.md)

## Bedienung, Gestaltung und Plattformen

- [Qupil 2 – Android: Fenster, Systemleisten, Neustart, Entwürfe (Stand 05.11.2026, abends)](themen/qupil2-android-fenster.md)
- [Qupil 2 – Textbearbeitung per Finger: Regeln, Umsetzung, Tests (Plan vom 11.11.2026, umgesetzt; iOS vorerst aus; Nachtrag 24./25.11.2026 und 03.12.2026: Griffe auf dem Wort)](themen/qupil2-editor-touch-plan.md)
- [Qupil 2 – Sprachen und Dark Mode (Stand 15.10.2026)](themen/qupil2-i18n-darkmode.md)
- [Qupil 2 – Klänge, Metronom und Lautstärke auf iPad/iPhone (Stand 10.11.2026)](themen/qupil2-lautstaerke-ios.md)
- [Qupil 2 – neues Logo und App-Icon (Stand 19.10.2026)](themen/qupil2-logo.md)
- [Qupil 2 – Grundsätze für eine aufgeräumte Oberfläche (Stand 20.11.2026)](themen/qupil2-oberflaeche-grundsaetze.md)
- [Qupil 2 – Arbeitsprinzipien: Was antippbar aussieht, reagiert (25.11.2026)](themen/qupil2-regel-antippbar.md)
- [Qupil 2 – Tastatur und Eingabefenster (Konzept, Stand 24.11.2026)](themen/qupil2-tastatur-und-eingabefenster.md)
- [Qupil 2 – Text auswählen per Finger im Notiz-Editor (Stand 10.11.2026, abends; überholt am 11.11.)](themen/qupil2-textauswahl-touch.md)

## Schüler-App und Synchronisation

- [Qupil 2 – Geräte nennen ihre Version beim Sync; Geräteliste aufräumen (Stand 19.11.2026, main e55d6c2)](themen/qupil2-geraeteversionen.md)
- [Qupil 2 – Übeheft (Schüler-App und Lehrer-Seite): Stand](themen/qupil2-schueler-app.md)
- [Qupil 2 – Stand November 2026 (Sync und Funktionen, zuletzt 05.11.2026)](themen/qupil2-stand-sync-und-funktionen.md)
- [Qupil 2 – Zurücksetzen auf einem Gerät; Mac-App und iPad-App auf dem Mac (Stand 19.11.2026)](themen/qupil2-zuruecksetzen.md)
- [Qupil – Übergabe Schüler-App „Qupil – Musik üben“ (Stand 25.11.2026, mittags)](themen/uebergabe-schueler-app.md)
- [Qupil 2 – Ältere Kopie auf neueren Daten (Stand 03.11.2026)](themen/qupil2-aeltere-kopie.md)

## Tests und Auslieferung

- [Qupil 2 – Auto-Fix-Protokoll](themen/qupil2-autofix-protokoll.md)
- [Qupil 2 – TestFlight: Regeln für beide Apps (seit 25.11.2026)](themen/qupil2-testflight-beide-apps.md)
- [Qupil 2 – Automatische Tests (Stand 07.11.2026)](themen/qupil2-tests.md)
- [Qupil 2 – Regel für den TestFlight-Testtext (seit 11.11.2026)](themen/qupil2-testtext-regel.md)

## Umfang und Datenschutz

Die Originalarchive wurden nicht verändert. Dieses Paket enthält eine Auswahl von Themen-Dateien, eine gekürzte Übergabe und eine Auswahl aus dem fachlichen Gedächtnis. Einzelne persönliche Namensnennungen und Einladungslinks wurden ersetzt. Das private Gedächtnis im Wortlaut, das alte vollständige Übergabedokument, persönliche Aufgabenlisten, Unterlagen zur Account-/Store-Verwaltung, die ausführliche TestFlight-Verwaltungsdatei, Website-/Hosting-Unterlagen, Virtuoso-Kommunikation sowie Videos, Bilder, PDFs, Skripte und Patches sind nicht enthalten. Die Arbeitsregeln aus `preferences.md` sind in der Entwicklungsleitlinie und der lokalen `AGENTS.md` verdichtet.

Diese Auswahl ist keine Garantie für vollständige Anonymität. Der Bestand ist öffentlich; beim Ergänzen keine echten Schülerdaten, Zugangsdaten, Kopplungslinks oder privaten Archive aufnehmen.
