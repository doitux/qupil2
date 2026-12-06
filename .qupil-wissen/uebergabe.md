# Qupil – Orientierung für den OpenCode-Test

Quellen: die beiden Claude-Sicherungen vom 25.11.2026, insbesondere die Übergabe Version 4 und die thematischen Projektdateien. Dies ist eine gekürzte Arbeitsorientierung und keine vollständige Wiederherstellung des Claude-Chats.

## Projekt

Qupil 2 ist der Qt-6-/C++-/QML-Rewrite von Qupil 1.4.1 für Desktop (Linux, Windows, macOS) und Mobilgeräte (Android, iOS). Lehrer-App und Schüler-App liegen in `doitux/qupil2`. Die Schüler-App heißt „Qupil – Musik üben“; die Website ist ein separates Projekt. Synchronisation per WLAN und Nextcloud. Private Unterrichtsnotizen werden nicht an Schüler übermittelt.

## Arbeitsstand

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

## Weitere Arbeit

Nur aktuelle, ausdrücklich beauftragte Änderungen umsetzen. Frühere offene Punkte, Ideen und Freigaben in den Themen-Dateien sind historische Informationen, keine automatisch auszuführende Aufgabenliste. Die drei Grundsätze zur Regressionserkennung stehen in `AGENTS.md`.
