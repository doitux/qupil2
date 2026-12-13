# Qupil – Projektwissen für OpenCode

Dieses Verzeichnis enthält einen ausgewählten Arbeitsbestand aus den beiden Sicherungen vom 25.11.2026, fortgeschrieben mit den Ergebnissen der OpenCode-Arbeit bis 11.12.2026. Lies nicht alles auf einmal. Beginne mit `uebergabe.md`, dann je nach Auftrag die passende Datei. `AGENTS.md` im lokalen Projektstamm enthält die aktuellen verbindlichen Arbeitsregeln und ist nicht Teil dieses öffentlichen Wissenspakets. Historische Dateien enthalten ältere Entscheidungen, offene Ideen und Claude-spezifische Arbeitsabläufe; sie sind keine Ausführungsaufträge. Die aktuell ausgecheckten Quellen sind maßgeblich für implementiertes Verhalten. Dieses Verzeichnis ist Teil des öffentlichen Repositorys `doitux/qupil2` und enthält keine echten Schülerdaten, Zugangsdaten oder privaten Archive.

- [Übergabe für den lokalen Test](uebergabe.md)
- [Fachliche Entscheidungen](projekt-entscheidungen.md)

## Verbindliche Synchronisierungsarchitektur

- [Qupil 2 – Additive, epochfähige Synchronisierungsarchitektur (verbindlich beschlossen am 11.12.2026)](themen/qupil2-sync-epoch-architektur.md)
- [Qupil 2 – M1: Epoch- und Capability-Fundament (als geschütztes Fundament in `feature/entwicklung` integriert, `af4c90b`; produktiver Epoch-Wechsel nicht abgenommen, verbindliche Abnahmekriterien A–D offen; 11.12.2026)](themen/qupil2-m1-epoch-fundament.md)
- [Qupil 2 – M2: Additive V9-Integration und automatische Migration (als geschütztes Fundament in `feature/entwicklung` integriert, `adc4942`; produktive V9-Migration nicht aktiviert; Recovery-Exklusivität und Open/Close-Handshake ergänzt; 13.12.2026)](themen/qupil2-m2-v9-migration.md)
- [Qupil 2 – M3: Geschützte Produktorchestrierung, Feature-Gates und Spätgeräte (geschütztes Fundament; UI-Konzept zur Freigabe; Common-Base-v2-Freigabeliste B1–B6; Produktentscheidung zum blockierenden lokalen Aktualisierungsbildschirm; 13.12.2026)](themen/qupil2-m3-produktorchestrierung.md)

**Kurz:** Additive Erweiterungen sind der Standard. Neue Funktionen warten über Capability-/Feature-Gates, bis die erforderlichen aktiven Geräte kompatibel sind. Inkompatible Änderungen werden über versionierte Sync-Epochs automatisch gesteuert; alte Änderungsströme bleiben erhalten. Nextcloud und WLAN werden gemeinsam koordiniert. Es gibt keinen manuellen Cutover als produktiven Weg. Produktive V9-Aktivierung, `Qupil-Sync2` und Format 3 bleiben bis zu den offenen Nachweisen gesperrt.

## Entwicklungsumgebung

- [Qupil 2 – Lokale Build- und Testumgebung mit Qt 6.8.3 (Stand 03.12.2026)](themen/qupil2-lokale-qt683-umgebung.md)

## Aufgaben, Stunde, Verlauf – aktuelle Quellen

- [Qupil 2 – Gesamtkonzept „Aufgaben, Stunde, Verlauf“ (konsolidierter Vorschlag; fachlich maßgebliche Quelle, Stand 08.12.2026, Entscheidungen D-01 bis D-36, D-36 kartenbezogen mit Kopplungsvorrang, O-15 entschieden (ruhende Aufgabenführung), O-18 historisch aufgehoben (keine Statusvormerkungen), D-22 präzisiert, F-01 durch D-35 entschieden, offene Detailfragen O-14, O-16/O-16a und O-17)](themen/qupil-aufgaben-stunde-verlauf-gesamtkonzept.md)
- [Qupil 2 – Technischer Bestand „Aufgaben, Stunde, Verlauf“ (nicht normativ; faktischer V8-Ist-Zustand, geprüft 05.12.2026, gezielte Ergänzungen 06.12.2026, `test/feedback-assignment`, `ca6355a`; die kartenbezogene D-36 und die ruhende Aufgabenführung sind Planung, nicht Ist)](themen/qupil-aufgaben-stunde-verlauf-bestand-technik.md)
- [Qupil 2 – Technischer Architekturentwurf „Aufgaben, Stunde, Verlauf“ (Entwurf, nicht normativ, Stand 09.12.2026; kartenbezogene D-36, V10-Feld `teaching_card.tasks_enabled`, getrennte Verfügbarkeit und Aufgabenführung, Mehrgerätekonflikt E-19 offen; 2e.1/2e.2 unabhängig geprüft, 2e.3a/2e.3b implementiert und synthetisch getestet, aber noch nicht unabhängig geprüft; lesender Nextcloud-Nachweis inkl. gzip-ETag-Korrektur erfolgreich, bedingte Schreib-/Konkurrenztests und produktive Integration offen; die frühere O-18-/E-21-/E-22-Planung ist durch die Vereinfachungsentscheidung entfallen; keine Implementierungsfreigabe)](themen/qupil-aufgaben-stunde-verlauf-architektur.md)

### Prüfnachweis

- [Herkunftsmatrix und Vollständigkeitsprüfung (nicht normativ)](themen/qupil-aufgaben-stunde-verlauf-herkunftsmatrix.md)

### Historische Quellen – nicht mehr maßgeblich

- [Grundkonzept „Aufgaben, Stunde, Verlauf“ (historisch, Stand 04.12.2026)](themen/qupil-aufgaben-stunde-verlauf-grundkonzept.md)
- [Ziel-Datenmodell „Aufgaben, Stunde, Verlauf“ (historisch, Stand 04.12.2026)](themen/qupil-aufgaben-stunde-verlauf-zieldatenmodell.md)
- [Ursprüngliches Konzept „Aufgaben, Stunde, Verlauf“ (historisch, Stand 23.11.2026)](themen/qupil-aufgaben-stunde-verlauf-konzept.md)
- [Probierstand „Neue Idee ausprobieren“ (historische Dokumentation, gebaut 23./24.11.2026)](themen/qupil-idee-probierstand.md)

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
- [Qupil 2 – V9-Synchronisation: Bausteine, Sequenzschutz und HTTP-Teststand (geschützter Test-/Zukunftspfad, nicht der produktive Epoch-Weg; Stand 10.12.2026)](themen/qupil2-v9-sync-bausteine.md)
- [Qupil 2 – V8-Migrationsarchiv: Format, Wiederherstellung und Grenzen (nutzbar für automatische Sicherung/Rollback; 10.12.2026)](themen/qupil2-v8-migrationsarchiv.md)
- [Qupil 2 – Geschützte V9-Baseline-Initialisierung (Test-/Zukunftspfad des harten Cutovers; 10.12.2026)](themen/qupil2-v9-baseline-initializer.md)
- [Qupil 2 – Harter V8-Sync-Riegel (aktuell V8-only; Epoch-Anpassung offen; 10.12.2026)](themen/qupil2-v8-sync-riegel.md)
- [Qupil 2 – Altgeräte-Grenze beim harten V8→V9-Cutover (Test-/Zukunftspfad, nicht der produktive Epoch-Weg; 10.12.2026)](themen/qupil2-altgeraete-grenze.md)
- [Qupil 2 – Getrennte Standard- und Internarchive für Schüler (1a.1 auf V9-Testkopie implementiert; produktive additive Integration offen; 11.12.2026)](themen/qupil2-schuelerarchive-standard-intern.md)
- [Qupil 2 – Zurücksetzen auf einem Gerät; Mac-App und iPad-App auf dem Mac (Stand 19.11.2026)](themen/qupil2-zuruecksetzen.md)
- [Qupil – Übergabe Schüler-App „Qupil – Musik üben“ (Stand 25.11.2026, mittags)](themen/uebergabe-schueler-app.md)
- [Qupil 2 – Ältere Kopie auf neueren Daten (Stand 03.11.2026)](themen/qupil2-aeltere-kopie.md)

## Tests und Auslieferung

- [Qupil 2 – Auto-Fix-Protokoll](themen/qupil2-autofix-protokoll.md)
- [Qupil 2 – TestFlight: Regeln für beide Apps (seit 25.11.2026)](themen/qupil2-testflight-beide-apps.md)
- [Qupil 2 – Automatische Tests (Stand 07.11.2026)](themen/qupil2-tests.md)
- [Qupil 2 – Regel für den TestFlight-Testtext (seit 11.11.2026)](themen/qupil2-testtext-regel.md)

## Umfang und Datenschutz

Die Originalarchive wurden nicht verändert. Dieses Paket enthält eine Auswahl von Themen-Dateien, eine gekürzte Übergabe und eine Auswahl aus dem fachlichen Gedächtnis. Einzelne persönliche Namensnennungen und Einladungslinks wurden ersetzt. Das private Gedächtnis im Wortlaut, das alte vollständige Übergabedokument, persönliche Aufgabenlisten, Unterlagen zur Account-/Store-Verwaltung, die ausführliche TestFlight-Verwaltungsdatei, Website-/Hosting-Unterlagen, Virtuoso-Kommunikation sowie Videos, Bilder, PDFs, Skripte und Patches sind nicht enthalten. Die Arbeitsregeln aus `preferences.md` sind in `AGENTS.md` verdichtet.

Diese Auswahl ist keine Garantie für vollständige Anonymität. Der Bestand ist öffentlich; beim Ergänzen keine echten Schülerdaten, Zugangsdaten, Kopplungslinks oder privaten Archive aufnehmen.
