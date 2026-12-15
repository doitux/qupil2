# Qupil – Orientierung für den OpenCode-Test

Quellen: die beiden Claude-Sicherungen vom 25.11.2026, insbesondere die Übergabe Version 4 und die thematischen Projektdateien. Dies ist eine gekürzte Arbeitsorientierung und keine vollständige Wiederherstellung des Claude-Chats.

## Projekt

Qupil 2 ist der Qt-6-/C++-/QML-Rewrite von Qupil 1.4.1 für Desktop (Linux, Windows, macOS) und Mobilgeräte (Android, iOS). Lehrer-App und Schüler-App liegen in `doitux/qupil2`. Die Schüler-App heißt „Qupil – Musik üben“; die Website ist ein separates Projekt. Synchronisation per WLAN und Nextcloud. Private Unterrichtsnotizen werden nicht an Schüler übermittelt.

## Verbindliche Entwicklungsregeln (14.12.2026)

Maßgeblich sind die [Entwicklungsleitlinien](themen/qupil2-entwicklungsleitlinien.md) und der [Projektwissen-Einstieg](README.md).

- **Leitsatz:** Qupil ist eine Anwendung für den Musikunterricht, kein Selbstzweck für technische Architektur. Die einfachste Lösung, die die beschlossenen Funktionen zuverlässig erfüllt, hat Vorrang. Fortschritt wird an nutzbaren Funktionen gemessen, nicht an Architekturbausteinen oder Testzahlen.
- **Fünf Sicherheitsgrenzen S1–S5:** kein Verlust vollständiger Schülerakten oder wesentlicher historischer Daten; keine beschädigende Migration ohne geprüfte Sicherung und Abbruchweg; kein unbemerkter Verlust historischer Stundenabschlüsse; keine privaten Lehrerinhalte in Schülerübertragungen; fehlerhafte Cloud-Daten dürfen lokale Daten nicht automatisch löschen oder ersetzen.
- **Fachlich maßgeblich:** das Gesamtkonzept mit **D-01 bis D-36**, insbesondere `themen/qupil-aufgaben-stunde-verlauf-gesamtkonzept.md`. **D-36 ist am 08.12.2026 kartenbezogen entschieden:** „Aufgaben verwenden“ gilt je Unterrichtskarte; die Kopplung hat Vorrang. Bei Karte **Aus** und nicht gekoppeltem Schüler ruht die Aufgabenführung; bestehende Aufgaben, Notizen und historische Daten bleiben erhalten. Offen sind nur die Detailfragen O-14, O-16/O-16a und O-17.
- **Technische Richtung:** Der rein additive **Weg B** ist für „Aufgaben, Stunde, Verlauf“ der bevorzugte Entwicklungspfad. Er ist synthetisch teilweise bestätigt, aber **nicht produktionsreif und nicht endgültig freigegeben**.
- **Epoch-Projekt:** `feature/entwicklung` und `feature/common-base-v2-protected` sind eingefroren und bleiben erhalten. E6–E12, Common Base v2, Re-Origining, Trust-Anchor und parallele Sync-Transportwege sind derzeit **keine Arbeitsaufträge**.
- **Freigabegrenzen:** `Schema::Version` bleibt produktiv 8; keine produktive Migration echter Daten, keine Epoch-Aktivierung, keine Änderung echter Nextcloud-Bestände, keine Veröffentlichung/TestFlight-Auslieferung ohne ausdrücklichen Auftrag.

## Arbeitsstand (14.12.2026)

- `main`: `739550a`
- `feature/entwicklung`: `5cad769` (eingefroren)
- `feature/common-base-v2-protected`: `5168fce` (eingefroren)
- `experiment/additive-tasks-feasibility`: `704130c` (Machbarkeitstest Weg B; erhalten)
- `feature/aufgaben-additiv`: Funktionsmeilensteine im Testmodus (persistente Testdatenbank, Reset, additive Aufgaben/Punkte und Stundenabschluss mit unveränderlichem Unterrichtsverlauf in Schema 9 nur im Testpfad); nicht auf `main`.

Der Machbarkeitstest hat 22 Testfälle A–F ausgeführt. Bestätigt sind insbesondere additive neue Entitäten/Felder über den bestehenden Sync, das Aufbewahren und Weiterreichen unbekannter Änderungen, das Nachziehen nach einem Schema-Update, deterministische IDs für die Beta-Übernahme, das Modell einer unveränderlichen Abschluss-Kette und die inhaltliche Trennung zwischen altem und neuem Schülerheft.

Offen beziehungsweise als fehlerhaft nachgewiesen sind die exakte Weitergabe der ursprünglichen Feld-Herkunft, der Schutz offline bearbeiteter neuer Aufgaben vor späteren Alt-Importen, die Sonderbehandlung der bestehenden V9-Archivspalten, echte Schülerheft-Dateien/Verschlüsselung/Feedback-Transport/Geräteprüfungen und die produktive Benutzeroberfläche.

Bericht: `docs/feasibility-additive-tasks-2026-12-14.md` auf dem Branch `experiment/additive-tasks-feasibility`, **nicht auf `main`**. Der nächste technische Schritt ist eine ausdrückliche Entscheidung zur Feld-Herkunft und zum Bearbeitungsschutz; danach die kleinste nutzbare Aufgabenfunktion. Keine eigenständige Fortsetzung des Epochen-Unterbaus.

Die alte Übergabe nennt für den 25.11.2026 den Lehrer-TestFlight-Build 61 (8afbfc1) und den Probierstand „Neue Idee ausprobieren“. Der Probierstand verwendet erfundene Daten im Arbeitsspeicher; die vollständige Umstellung der realen Aufgabenverwaltung ist nicht beschlossen. Der Checkout ist für das tatsächlich implementierte Verhalten maßgeblich. Alle historischen Buildnummern und Commit-Angaben in den Themen-Dateien zuerst gegen das Repo prüfen.

## Lokale Arbeitsumgebung

`tools/dev/README.md` beschreibt die vorhandenen Hilfsprogramme. Vor einem Build installierte Qt-/CMake-Version und aktuelle Voraussetzungen prüfen. Die alte Referenzumgebung nutzte Qt 6.4, CI Qt 6.8. Vorhandene Tests: `tests/`, `src/app/UiTest*.cpp`, `docs/testing.md`. Für Schüler-App siehe `tools/dev/student-test.sh`, `docs/student-app.md`. Für Übersetzungen siehe `docs/i18n.md` und `tools/i18n/`. Für Texteingabe siehe `docs/text-touch.md`. Existenz und Inhalt der Dateien überprüfen. Keine alten absoluten Claude-Pfade übernehmen.

## Gelernt aus früheren Änderungen

- Build-Exit-Code immer prüfen, damit nicht versehentlich ein alter Build getestet wird. Vorhandene lokale Testskripte bevorzugen.
- Bei Touch-Eingabe und Bildschirmtastatur die Unterschiede zwischen Android, iOS und Desktop sowie physische Tastaturen beachten.
- Auf iOS kann schon das Abfragen von `canPaste` eine Rückfrage zur Zwischenablage auslösen.
- Android: `QAccessible::setActive(true)` kann laut früherer Übergabe hängen.
- Bei Tests und Testdaten darf keine echte Synchronisation ausgelöst werden.
- TestFlight-Informationen nur mit tatsächlich geprüften Aussagen versehen; Release-Automatisierung nicht ohne Auftrag starten oder ändern.
- Modulübergreifende Änderungen brauchen eine kurze Auswirkungsprüfung: was hängt daran, was muss unverändert bleiben, welche Tests beweisen das.

## Weitere Arbeit

Nur aktuelle, ausdrücklich beauftragte Änderungen umsetzen. Frühere offene Punkte, Ideen und Freigaben in den Themen-Dateien sind historische Informationen, keine automatisch auszuführende Aufgabenliste. Die verbindlichen Arbeitsregeln und die fünf Sicherheitsgrenzen stehen in den [Entwicklungsleitlinien](themen/qupil2-entwicklungsleitlinien.md). Die Epochen-Roadmap ist derzeit kein Arbeitsauftrag.
