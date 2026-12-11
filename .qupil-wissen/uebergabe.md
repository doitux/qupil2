# Qupil – Orientierung für den OpenCode-Test

Quellen: die beiden Claude-Sicherungen vom 25.11.2026, insbesondere die Übergabe Version 4 und die thematischen Projektdateien. Dies ist eine gekürzte Arbeitsorientierung und keine vollständige Wiederherstellung des Claude-Chats.

## Projekt

Qupil 2 ist der Qt-6-/C++-/QML-Rewrite von Qupil 1.4.1 für Desktop (Linux, Windows, macOS) und Mobilgeräte (Android, iOS). Lehrer-App und Schüler-App liegen in `doitux/qupil2`. Die Schüler-App heißt „Qupil – Musik üben“; die Website ist ein separates Projekt. Synchronisation per WLAN und Nextcloud. Private Unterrichtsnotizen werden nicht an Schüler übermittelt.

## Arbeitsstand

Die alte Übergabe nennt für den 25.11.2026 den Lehrer-TestFlight-Build 61 (8afbfc1) und den Probierstand „Neue Idee ausprobieren“. Der Probierstand verwendet erfundene Daten im Arbeitsspeicher; die vollständige Umstellung der realen Aufgabenverwaltung ist nicht beschlossen. Der Checkout ist für das tatsächlich implementierte Verhalten maßgeblich. Alle historischen Buildnummern und Commit-Angaben in den Themen-Dateien zuerst gegen das Repo prüfen.

## Verbindliche Synchronisierungsarchitektur (11.12.2026)

- **Entscheidung:** Qupil erhält eine **additive, epochfähige Synchronisierungsarchitektur mit automatischen lokalen Migrationen**. Additive Erweiterungen sind der Standard; Capability-/Feature-Gates halten neue Funktionen zurück, bis die aktiven Geräte kompatibel sind; inkompatible Änderungen werden über versionierte Sync-Epochs automatisch gesteuert. Maßgebliche Datei: [Additive, epochfähige Synchronisierungsarchitektur](themen/qupil2-sync-epoch-architektur.md).
- **Produktanforderung:** Nach der ersten öffentlichen Veröffentlichung dürfen auch größere Updates keine manuelle Datenbankmigration, Passwortrotation, erneute Nextcloud-Anmeldung oder koordinierte technische Geräteaktion verlangen. Der Nutzer installiert nur App-Updates; neue Funktionen warten sichtbar, bis die erforderlichen Geräte kompatibel sind.
- **Einmaliger Bootstrap:** Vor der öffentlichen Veröffentlichung werden alle tatsächlich verwendeten Geräte der drei Pilotnutzer auf den epochfähigen Build gebracht. Die erste öffentliche Version enthält den Mechanismus. Danach gibt es keine öffentliche V8-Basis. Ein verlorenes Pilotgerät wird ausgeschlossen und archiviert.
- **Alte Clients:** Unveränderte V8-Clients können nicht durch neuen Code auf anderen Geräten am Schreiben gehindert werden. Sie schreiben in den alten Strom; neue Clients wenden alte Schreibvorgänge nach dem Epoch-Wechsel nicht mehr auf den aktiven Epoch an. Die Altänderungen bleiben erhalten und werden beim Update eines Altgeräts kontrolliert importiert.
- **Kein CAS:** Die Architektur setzt keine atomare WebDAV-Neuerstellung und kein ETag-Compare-and-Swap voraus. Die Epoch-Aktivierung muss ohne diese Garantie fail-closed funktionieren.
- **Historischer ETag-Befund (09.12.2026, weiterhin gültig):** Der reale sequenzielle Nextcloud-Lauf schrieb P0 (`prepared`) und P1 (`committed`) in derselben Sekunde; der ETag blieb gleich. Sabre prüft `If-Match` vor der Methode und validiert ihn unter der Schreibsperre nicht erneut. `If-None-Match: *` ist nicht als atomar belegbar. Deshalb bleibt der alte Cutover-Weg blockiert; die neue Architektur darf nicht auf diesen Garantien aufbauen.
- **Status:** Architektur beschlossen; **M1 ist als geschütztes technisches Fundament in `feature/entwicklung` integriert**. Der vollständige produktive Epoch-Wechsel ist **nicht abgenommen**; die verbindlichen Abnahmekriterien A–D bleiben offen. `Schema::Version` bleibt 8; keine produktive V9-Migration; `Qupil-Sync2` deaktiviert. Die bisherigen V9-Testbausteine bleiben geschützter Test-/Zukunftspfad, nicht produktiver Aktivierungsweg. Details: [M1: Epoch- und Capability-Fundament](themen/qupil2-m1-epoch-fundament.md).

## V9-/Archiv-Teststand und 1a.1

- Der netzwerkfreie `V9SyncWorker` und der verschlüsselte Datei-/HTTP-Pfad sind im geschützten Testpfad implementiert und synthetisch geprüft. Sie sind **nicht** der produktive Epoch-Weg. Details: [V9-Synchronisation: Bausteine, Sequenzschutz und HTTP-Teststand](themen/qupil2-v9-sync-bausteine.md).
- `V8MigrationArchive` ist als Core-Baustein implementiert und synthetisch geprüft: vollständiges verschlüsseltes V8-Archiv je Gerät, unabhängige Prüfung und Wiederherstellung in eine neue Testdatei mit unveränderter Geräteidentität. `create()` führt vor der Erfolgsmeldung einen tatsächlichen Wiederherstellungsnachweis aus; `verify()` allein belegt nur die kryptografische Integrität. Es ist für automatische Sicherung/Rollback nutzbar, aber keine alleinige Freigabe. Details: [V8-Migrationsarchiv](themen/qupil2-v8-migrationsarchiv.md).
- `V9BaselineInitializer` initialisiert auf einer separaten V9-Testkopie frische aktive Origins. Der Baustein gehört zum harten Cutover-Test-/Zukunftspfad, nicht zum produktiven Epoch-Weg. Details: [Geschützte V9-Baseline-Initialisierung](themen/qupil2-v9-baseline-initializer.md).
- Der lokale harte V8-Sync-Riegel ist als gemeinsame `LegacySyncGuard`-Prüfung vor `FolderSync` und `WifiSync` umgesetzt. M1 hat ihn auf Epoch-/Koordinatorzustände erweitert: unverändertes V8 und Epoch 0 mit Fundament bleiben erlaubt, aktive Epochs sowie `migrating`, `epoch_switch` und `conflict` sind gesperrt. Details: [Harter V8-Sync-Riegel](themen/qupil2-v8-sync-riegel.md).
- Der Altgeräte-Freigabevertrag `V9OldDeviceBoundary` bleibt für den harten Cutover-Testpfad erhalten; `releaseAllowed` ist weiterhin immer false. Unter dem präzisierten Schutzmodell ist der Widerruf aller alten App-Passwörter **kein allgemeiner Produktblocker** mehr, sondern eine optionale Strong-Mode-Maßnahme. Details: [Altgeräte-Grenze](themen/qupil2-altgeraete-grenze.md).
- Schritt 1a.1 trennt auf der geschützten V9-Testkopie neue Schülerarchive in `content` (Standardfassung) und `internal_content` (vollständige interne Fassung), `format_version = 2`; alte Archive bleiben Format 0 und lesbar. `archiveStudent()` schreibt beide Fassungen atomar und prüft sie zurück; V8 bleibt unverändert. Details: [Getrennte Standard- und Internarchive](themen/qupil2-schuelerarchive-standard-intern.md).
- **1a.1-Grenzen:** Die V9-Felder sind noch nicht in `Schema::addedFields()`/`catch_up`; ein V8-Client hält sie zwar im Log, wendet sie nach dem Update aber nicht automatisch an. Die geräteübergreifende Archivstand-Prüfung (gemeinsame Revision/Hash) fehlt. Die produktive V9-Migration ist noch `allowProtectedMigration`-Testpfad. Diese Punkte sind M2.
- **Aktivierungsvertrag des alten Cutover-Testpfads:** Jedes Gerätearchiv müsste dort einen erfolgreichen `restoreVerified`-Nachweis besitzen und außerhalb des gefährdeten Geräts verfügbar sein. Das ist **nicht** der produktive Epoch-Bootstrap.
- **M1 integriert (11.12.2026, Korrekturrunde):** EdDSA-Geräteidentität mit lokaler Schlüsseldatei, signierte content-addressed Vorschläge/Claims unter `Qupil/epochs/<n>/activation/`, **genau ein Vorschlag je Gerät und Epoch**, **eine persistierte Zusage je Gerät und Epoch**, deterministischer Gewinner, vollständige erwartete Gerätemenge, Baseline-/Versionsvektor-/Capability-Prüfung, fail-closed-Konflikte, getrennte Ströme mit persistenter Quarantäne (Konfliktdetails inklusive beider Änderungen), gemeinsamer `SyncCoordinator` mit transaktional persistiertem Schutzstatus und Lease-Eigentümerschaft, angepasster `LegacySyncGuard`, `store.json`-Layoutschutz gegen teilweise gelöschte Nextcloud-Bestände sowie additive `caps`/`epoch`-Felder in Nextcloud und WLAN. **Kein Produktpfad aktiviert einen Epoch.** Der Bootstrap der erwarteten Gerätemenge, die kanonische Baseline-Berechnung, der WLAN-Claim-Austausch und die M3-Konfliktoberfläche bleiben offen. Details: [M1: Epoch- und Capability-Fundament](themen/qupil2-m1-epoch-fundament.md).
- **Git-Stand:** M1 wurde per Fast-Forward von `3c159ea` auf `af4c90b` in `feature/entwicklung` integriert und nach GitHub gepusht; die Dokumentation dieser Integration ist auf `feature/entwicklung` enthalten. Der Prüfbranch `feature/m1-epoch-foundation` bleibt auf `af4c90b` erhalten. `main` bleibt unverändert. Kein Merge nach `main`.
- **Verbindlich offen nach M1 (nicht abgenommen):**
  - **A – Zusage vor Veröffentlichung dauerhaft speichern:** Claim darf den lokalen Ablauf erst nach nachweislicher Persistenz verlassen; Crash-/Wiederanlauftests vor/nach Persistenz und Veröffentlichung. Zuordnung M3, ggf. Core-Anpassung in M2.
  - **B – Automatischer Fortschritt bei veralteter Baseline:** normaler Updatevorgang muss trotz Offline-Geräten und zeitversetzter Synchronisierung fortschreiten; keine dauerhafte Sackgasse, sichere Blockade nur bei echten Widersprüchen. Zuordnung M2 (Baseline/Abgleich) und M3 (Ablauf).
  - **C – Quarantänekonflikt auch bei fehlgeschlagenem Import sichern:** Grund, Quell-Epoch und beide Fassungen müssen einen Neustart überleben, auch wenn `append()` fehlschlägt. Zuordnung M3.
  - **D – Widersprüchliche aktive Zertifikate erkennen:** mehrere sichtbar werdende Zertifikate derselben Epoch vergleichen; unterschiedliche gültige Zertifikate sind Konflikt, kein stilles Akzeptieren. Zuordnung M3.
  Details und Abnahmekriterien: [M1: Epoch- und Capability-Fundament](themen/qupil2-m1-epoch-fundament.md), Abschnitt 5.
- Prüfnachweis: `tst_epoch` 25/25 Qt-Einträge (23 Fälle, 5× stabil), `tst_core` 133/133, `tst_archive` 7/7, `tst_tasks` 12/12, `tst_metronome` 8/8, `tst_v9_webdav` 9/9, `tst_webdav_cutover` 26/26, `qml_smoke` bestanden; gezielter CTest 11/11 (einschließlich `languagemanager`, `cutover`, `notes`). `qupil` baut erfolgreich. Der vollständige UI-Testlauf wurde für M1 nicht wiederholt (kein UI-Verhalten geändert). Reale Nextcloud-Schreibtests bleiben nach dem ETag-/CAS-Befund gesperrt.

### Nächste Reihenfolge (verbindlich, 11.12.2026)

1. **M1 – Epoch-/Capability-Fundament:** Geräteschlüssel und signierte, content-addressed Epoch-Aktivierungsdateien; erwartete aktive Gerätemenge; Baseline-Vergleich; fail-closed-Aktivierung; `caps` in Nextcloud und WLAN; gemeinsamer Sync-Koordinator; angepasster `LegacySyncGuard`; Mixed-Version-Tests. **Als geschütztes Fundament in `feature/entwicklung` integriert (`af4c90b`); produktiver Epoch-Wechsel nicht abgenommen; A–D offen.**
2. **M2 – Additive V9-Integration und automatische Migration:** V9-Felder in `addedFields()`/`catch_up`; produktiver V9-Migrationspfad mit Sicherung/Rollback; kanonische Baseline und Abgleich vor dem Epoch-Wechsel; Archivpaar-Revision/Hash; Tests mit altem Client + neuem Client; **Abnahmekriterium B vorbereiten, ggf. A-Core-Schnittstelle.** **Noch nicht implementiert.**
3. **M3 – Feature-Gates und Spätgeräte:** Geräte-Bootstrap/Mitgliedschaft, UI-Zustände, Geräteübersicht, Wartezustände, Produktanbindung mit persistierten Claims vor Veröffentlichung, Zertifikatsvergleich, Quarantäne/Import später Altänderungen, keine stillen Merges, **Abnahmekriterien A, C, D und B-Ablauf**. **Noch nicht implementiert.**
4. **M4 – V9/V10/V11-Aktivierung und Produktionsreife:** V9-Archivfelder, Karten/Stunden, Aufgabenblock hinter Gate; Gerätetests und unabhängige Prüfung. **Noch nicht implementiert.**

Die synthetische Wiederherstellbarkeit des V8-Archivs ist belegt. Im historischen Cutover-Testpfad müssten Archive zusätzlich außerhalb des gefährdeten Geräts verfügbar und überprüfbar sein; eine Sicherung von Gerät A ersetzt niemals die von Gerät B. In der produktiven Epoch-Architektur dienen die automatischen Sicherungen dem lokalen Rollback und der Nachvollziehbarkeit, nicht als geräteübergreifende Freigabe.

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
