# Qupil – Orientierung für den OpenCode-Test

Quellen: die beiden Claude-Sicherungen vom 25.11.2026, insbesondere die Übergabe Version 4 und die thematischen Projektdateien. Dies ist eine gekürzte Arbeitsorientierung und keine vollständige Wiederherstellung des Claude-Chats.

## Projekt

Qupil 2 ist der Qt-6-/C++-/QML-Rewrite von Qupil 1.4.1 für Desktop (Linux, Windows, macOS) und Mobilgeräte (Android, iOS). Lehrer-App und Schüler-App liegen in `doitux/qupil2`. Die Schüler-App heißt „Qupil – Musik üben“; die Website ist ein separates Projekt. Synchronisation per WLAN und Nextcloud. Private Unterrichtsnotizen werden nicht an Schüler übermittelt.

## Arbeitsstand

Die alte Übergabe nennt für den 25.11.2026 den Lehrer-TestFlight-Build 61 (8afbfc1) und den Probierstand „Neue Idee ausprobieren“. Der Probierstand verwendet erfundene Daten im Arbeitsspeicher; die vollständige Umstellung der realen Aufgabenverwaltung ist nicht beschlossen. Der Checkout ist für das tatsächlich implementierte Verhalten maßgeblich. Alle historischen Buildnummern und Commit-Angaben in den Themen-Dateien zuerst gegen das Repo prüfen.

## Aktueller Cutover-Sicherheitsbefund (09.12.2026)

- **Produktanforderung:** Qupil 2 muss mit einem gewöhnlichen, vorhandenen Nextcloud-Zugang bei einem beliebigen kompatiblen Hosting-Anbieter funktionieren – ohne eigene Serverkomponente, Nextcloud-App, Administratorrechte, zusätzliche Konten oder Infrastruktur beim Endnutzer. Die lokale Podman-Instanz ist nur Entwicklungsumgebung.
- Der reale sequenzielle Nextcloud-Lauf schrieb P0 (337 Byte, `prepared`) und P1 (338 Byte, `committed`) in derselben Sekunde. Der ETag blieb gleich (`bbb2f1b2…`), obwohl sich der Inhalt änderte. Ursache ist die Wiederverwendung des alten ETags im Nextcloud-Filecache bei unveränderter sekundengenauer `storage_mtime`, nicht die gzip-Repräsentation und nicht eine gleiche Dateigröße.
- Sabre vergleicht `If-Match` mit demselben gecachten Node-ETag. Ein veraltetes `If-Match` kann daher erfolgreich sein; das Rücklesen des Koordinators bestätigt nur den Nachzustand und ist keine atomare CAS-Garantie. Auch mit frischem ETag ist `If-Match` hier kein CAS, weil die Precondition vor der Methode geprüft und unter der späteren Schreibsperre nicht erneut validiert wird. Der D-Test wurde nicht ausgeführt; weitere Schreib-, Konkurrenz- und Fault-Injection-Tests sind gesperrt.
- `If-None-Match: *` ist aus dem installierten Sabre-/Nextcloud-Code nicht als atomar belegbar: Die Precondition wird vor der Methode geprüft, der Create danach; Nextclouds Sperren sind keine CAS-Semantik, und bei ObjectStore ist auch `MKCOL` nicht atomar. Die sequenzielle 412-Antwort beweist keine Parallel-Atomarität. Das bleibt eine offene notwendige Garantie.
- Ein neuer Ordner ist nur logische Trennung. Produktkompatibel für die Altgeräte-Grenze ist der Widerruf der alten gerätespezifischen App-Passwörter aus Login Flow v2 und die erneute Verbindung nur der aktualisierten Geräte; das ist eine gewöhnliche Nextcloud-Selbstbedienungsfunktion ohne Zusatzkonto. Ob das für alle Zielgeräte und Wiederherstellungsfälle reicht, ist zu prüfen.
- **Status:** keine produktive Integration; `Schema::Version = 8`, keine V9-Migration, `Qupil-Sync2` deaktiviert. Für eine produktive Integration bleibt eine Architektur-/Protokollentscheidung mit Nachweis der Sicherheitsgarantien erforderlich; der geschützte Testpfad ist davon getrennt.

## V9-Sync- und V8-Archiv-Teststand (10.12.2026)

- Der netzwerkfreie `V9SyncWorker` und der verschlüsselte Datei-/HTTP-Pfad sind im geschützten Testpfad implementiert und synthetisch geprüft. Details: [V9-Synchronisation: Bausteine, Sequenzschutz und HTTP-Teststand](themen/qupil2-v9-sync-bausteine.md).
- `V8MigrationArchive` ist als Core-Baustein implementiert und synthetisch geprüft: vollständiges verschlüsseltes V8-Archiv je Gerät, unabhängige Prüfung und Wiederherstellung in eine neue Testdatei mit unveränderter Geräteidentität. `create()` führt vor der Erfolgsmeldung einen tatsächlichen Wiederherstellungsnachweis aus; `verify()` allein belegt nur die kryptografische Integrität. Details und Grenzen: [V8-Migrationsarchiv](themen/qupil2-v8-migrationsarchiv.md).
- `V9BaselineInitializer` initialisiert auf einer separaten V9-Testkopie frische aktive Origins: alte V8-Historie nach `v8_change_archive`, alte Origins geschlossen, neue Änderungen ab Sequenz 1/Schema 9. Zwei-Geräte-Konvergenz und Rollback bei Commit-Fehler sind synthetisch geprüft. Details: [Geschützte V9-Baseline-Initialisierung](themen/qupil2-v9-baseline-initializer.md).
- Der lokale harte V8-Sync-Riegel ist als gemeinsame `LegacySyncGuard`-Prüfung vor `FolderSync` und `WifiSync` umgesetzt: V9- und erkennbare Übergangszustände werden vor jedem Datentransfer mit `V9Protected` abgewiesen, ohne lokale oder Remote-Änderungen. Unveränderte V8-Datenbanken synchronisieren weiter. Details: [Harter V8-Sync-Riegel](themen/qupil2-v8-sync-riegel.md).
- Der Altgeräte-Freigabevertrag `V9OldDeviceBoundary` prüft je Gerät ein verifiziertes und wiederhergestelltes V8-Archiv, ausdrückliche Offline-Entscheidungen, getrennte V9-Origins/-Wurzel/-Schlüssel und bleibt beim externen Nextcloud-Passwortwiderruf bewusst gesperrt: `releaseAllowed` ist immer false, weil WebDAV keinen Widerrufsnachweis liefert. `FolderSync::unlock()`/`startOver()` sind auf geschützten Datenbanken ebenfalls gesperrt. Details: [Altgeräte-Grenze](themen/qupil2-altgeraete-grenze.md).
- Schritt 1a.1 trennt auf der geschützten V9-Testkopie neue Schülerarchive in `content` (Standardfassung) und `internal_content` (vollständige interne Fassung), `format_version = 2`; alte Archive bleiben Format 0 und lesbar. `archiveStudent()` schreibt beide Fassungen atomar und prüft sie zurück; V8 bleibt unverändert. Details: [Getrennte Standard- und Internarchive](themen/qupil2-schuelerarchive-standard-intern.md). Offen sind PDF-Hinweis/Fassungswahl, die Sicherung vor einer erneuten Archivierung und die geräteübergreifende Archivstand-Prüfung.
- **Aktivierungsvertrag:** Jedes Gerätearchiv muss vor dem produktiven Übergang einen erfolgreichen `restoreVerified`-Nachweis besitzen und außerhalb des gefährdeten Geräts verfügbar und überprüfbar sein. Eine automatische Aufnahme zurückkehrender Offline-Geräte gibt es nicht.
- `Schema::Version` bleibt 8; keine produktive V9-Aktivierung, keine echte Migration, `Qupil-Sync2` deaktiviert. Die Baseline-Initialisierung ist nur ein Core-Testpfad.
- Der Worker verwendet direkt `WebDavFolder`; eine zusätzliche V9-WebDAV-Adapterklasse fehlt nicht.
- Offener Aktivierungsvertrag: aktive V9-Origins müssen frisch beginnen; die alte lokale V8-`change_log` ist für die Testkopie archiviert. Der lokale harte V8-Sync-Riegel ist umgesetzt; die geräteübergreifende Sperre bleibt eine separate Freigabevoraussetzung.
- Prüfnachweis: `tst_core` 133/133, `tst_archive` 7/7, `tst_tasks` 12/12, `tst_metronome` 8/8, `tst_v9_webdav` 9/9, `tst_webdav_cutover` 26/26; gezielter CTest 9/9. Der vollständige CTest bleibt dem abgeschlossenen Meilenstein 1a vorbehalten (zuletzt vor 1a.1: 11/11 in 1193,09 s). Die Test-vor-Implementierung-Struktur ist in Git belegt; die neuen Archivtests scheiterten vor der Implementierung geschlossen am Stub, die Nachbesserungs-RED-Tests an den fehlenden Berechtigungs-/Sidecar-/Privatbereichs-/Restore-Nachweisen und am hörbaren Metronom. Details in den Themendokumenten.
- Reale Nextcloud-Schreibtests bleiben nach dem ETag-/CAS-Befund vom 09.12.2026 gesperrt; der letzte reale Prüfstand ist rein lesend beziehungsweise sequenziell und nicht als Parallelitätsnachweis geeignet.

### Nächste Reihenfolge (verbindlich, 10.12.2026)

1. **2e.3f.14 – `V8MigrationArchive`:** am 10.12.2026 implementiert und synthetisch geprüft. Offen bleiben unabhängige Prüfung, produktive Verdrahtung, Gerätetests und der Nachweis der Verfügbarkeit außerhalb des Geräts.
2. **2e.3f.15 – frische V9-Origins:** am 10.12.2026 für die geschützte Testkopie implementiert und synthetisch geprüft. Alte V8-Historie liegt in `v8_change_archive`; neue Änderungen beginnen bei Sequenz 1/Schema 9. Offen bleiben produktive Aktivierung, geräteübergreifende Baseline-Authentifizierung und Gerätetests.
3. **Harter V8-Sync-Riegel:** am 10.12.2026 für die lokale Datenbank umgesetzt und synthetisch geprüft. Details: [Harter V8-Sync-Riegel](themen/qupil2-v8-sync-riegel.md).
4. **Altgeräte-Grenze:** am 10.12.2026 als lokaler Freigabevertrag und `unlock`-/`startOver`-Riegel umgesetzt und synthetisch geprüft. Details: [Altgeräte-Grenze](themen/qupil2-altgeraete-grenze.md). Offen bleiben der tatsächliche externe Widerruf der alten App-Passwörter, die geräteübergreifende Freigabe, die weitere Absicherung des Aktivierungsvertrags und die produktive Aktivierung.

Die synthetische Wiederherstellbarkeit ist belegt. Für den späteren produktiven Übergang müssen die Archive zusätzlich nachweislich außerhalb des gefährdeten Geräts verfügbar und überprüfbar sein; eine Sicherung von Gerät A ersetzt niemals die von Gerät B.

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
