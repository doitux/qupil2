# Qupil 2 – Harter V8-Sync-Riegel

Stand: 10.12.2026, Branch `feature/entwicklung`. Der Riegel ist Teil des
geschützten Testpfads. `Schema::Version` bleibt 8, `Qupil-Sync2` bleibt
deaktiviert, es gibt keine produktive V9-Migration und keine echte
Geräteaktivierung. Alle Tests verwenden ausschließlich synthetische Daten.

**Aktuelle Einordnung (11.12.2026):** Der `LegacySyncGuard` ist derzeit
**V8-only** und blockiert jede V9-/Übergangsdatenbank. Er ist noch **nicht**
auf die verbindliche additive Epoch-Architektur angepasst. Diese Anpassung ist
Teil von M1 und darf den Guard nicht umgehen, sondern muss seine Schutzfunktion
auf „erlaubter Epoch-/Migrationszustand“ erweitern. Verbindliche Quelle:
[Additive, epochfähige Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md).
Die hier dokumentierten V8-Schutzregeln bleiben bis zur geprüften Anpassung
wirksam.

## Zweck

Eine geschützte V9-Testdatenbank darf nicht mehr über die alten
V8-Synchronisierungspfade verändert werden:

- `FolderSync` (Nextcloud/WebDAV),
- `WifiSync` / `WifiSession` (WLAN).

Die Prüfung erfolgt vor dem Übertragen oder Anwenden von Änderungen anhand des
tatsächlichen lokalen Datenbankzustands. Unveränderte V8-Datenbanken
synchronisieren weiterhin wie bisher.

## Gemeinsame Prüfung

`src/core/LegacySyncGuard.h/.cpp` stellt
`LegacySyncGuard::check(Database &)` bereit. Die Prüfung ist rein lesend und
repariert nichts. Sie liest die gespeicherte `meta.schema_version` und alle
Meta-Schlüssel, vergleicht den geöffneten Schemastand und prüft Tabellen und
Spalten.

Der Riegel lässt nur eine unveränderte V8-Datenbank zu:

- Datenbank ist geöffnet,
- gespeicherte und geöffnete Schemaversion sind exakt 8 (`Schema::Version`),
- kein Meta-Schlüssel beginnt mit `v9_` (auch nicht teilweise oder mit anderer
  Groß-/Kleinschreibung),
- keine Tabelle `v8_change_archive`,
- keine Tabelle mit Präfix `v9_`,
- keine V9-Spalten aus `Schema::v9Columns()`:
  `student_archive.internal_content`, `student_archive.format_version`,
  `change_log.schema`.

Fehlende, ungültige oder widersprüchliche Schemaangaben sowie Lesefehler
werden fail-closed abgewiesen. Tabellen- und Spaltennamen werden
Groß-/Kleinschreibung-unabhängig verglichen.

## Einstiegspunkte

- `FolderSync::run()` prüft vor `checkKey()` und vor jedem Fernzugriff. Bei
  einer Sperre entstehen weder Remote-Ordner noch Dateien; der Status ist
  `FolderSync::Status::V9Protected`.
- `WifiSync::sync()` prüft vor dem ersten Frame. Es werden keine
  Versionsvektoren und keine Änderungen gesendet; der Status ist
  `WifiSync::Status::V9Protected`.
- `WifiSync::serve()` prüft nach dem Klartext-Gruß und der
  Protokollversion, aber vor Versionsvektoren oder Änderungen. Der Server
  sendet ausschließlich einen klaren Fehlerrahmen `protected`; ein alter
  Client ordnet ihn über `statusOf()` ebenfalls als `V9Protected` ein.
- Die Oberfläche zeigt dafür `sync.error.protected`; ein WLAN-Partner erhält
  den Zustand `problem = "protected"`.

Konfigurationsaufrufe wie `unlock()` oder `startOver()` übertragen keine
Änderungen und bleiben unverändert. Der Riegel greift an den Stellen, an denen
Änderungen übertragen oder angewendet würden.

## Tests

Der neue `tst_core`-Fall `legacySyncGuardBlocksV9AndTransitionStates` prüft:

- eine unveränderte V8-Datenbank wird zugelassen,
- eine mit `V9BaselineInitializer` initialisierte V9-Testkopie wird von
  `FolderSync` und von beiden WLAN-Richtungen abgewiesen,
- der Sperrfall erzeugt keine Remote-Ordner/-Dateien und keinen WLAN-Frame,
  der WLAN-Server sendet nur den Fehlerrahmen,
- ein vollständiger Datenbank-Snapshot (Fachdaten, aktive Historie,
  Feldzeiten, Meta, Archiv) bleibt vor und nach allen Sperrversuchen gleich,
- unvollständige Übergangszustände auf einer V8-Datenbank werden ebenfalls
  abgewiesen und getestet: einzelner `v9_state`-Schlüssel,
  `v8_change_archive`-Tabelle, einzelne V9-Spalte und fehlende
  `schema_version`.

Die vorhandenen V8-Regressionstests `folderSync` und `wifiPairAndSync` bleiben
unverändert und bestehen weiterhin.

Ergebnisse am 10.12.2026:

- Rot-Checkpoint `b308222`: Der neue Test scheiterte am noch nicht prüfenden
  Stub (`guard.allowed()` blieb true).
- Grün-Checkpoint `fd0c687`: Der neue Test bestand.
- `tst_core`: 131/131 bestanden.
- Gezielter CTest `languagemanager`, `core`, `metronome`, `cutover`,
  `webdav_cutover`, `v9_webdav`: 6/6 bestanden.
- Vollständiger CTest: 11/11 bestanden, 0 fehlgeschlagen (1193,18 s);
  `ui_test_phone` 590,81 s, `ui_test_wide` 593,52 s.

## Schutzwirkung

- Der lokale Legacy-Pfad wird vor dem ersten Lesen/Schreiben von
  Synchronisierungsdaten abgewiesen.
- Es entstehen keine Legacy-Uploads, keine lokalen Fachdaten- oder
  Historienänderungen und keine stillschweigende Erfolgsmeldung.
- Der Fehlerstatus ist typisiert und für beide Transporte eindeutig.

## Verbleibende Grenzen

- Der Riegel schützt nur die lokale Datenbank. Ein altes, noch nicht
  aktualisiertes Gerät kann weiterhin seine eigene V8-Datenbank
  synchronisieren. In der verbindlichen Epoch-Architektur werden solche
  Altänderungen nicht durch neuen Code am Schreiben gehindert; sie bleiben im
  alten Strom und werden nach dem Epoch-Wechsel nicht unkontrolliert
  angewendet. Der Widerruf aller alten App-Passwörter ist unter dem
  präzisierten Schutzmodell **kein allgemeiner Produktblocker** mehr, sondern
  eine optionale Strong-Mode-Maßnahme. Der lokale Freigabevertrag
  `V9OldDeviceBoundary` bleibt für den historischen Cutover-Testpfad ohne
  technisch verifizierten Widerruf gesperrt:
  [Altgeräte-Grenze](qupil2-altgeraete-grenze.md).
- Der Riegel ist keine Sandbox gegen direkte SQLite-Manipulation oder andere
  Code pfade außerhalb von `FolderSync` und `WifiSync`.
- Es gibt keine atomare Sperre gegen eine gleichzeitig laufende Migration. Eine
  produktive Migration ist derzeit nicht vorhanden und bleibt gesperrt.
- Die Prüfung wurde nur lokal unter Linux mit `QT_QPA_PLATFORM=offscreen`
  getestet; keine Android-, iOS-, Nextcloud-Schreib- oder Gerätetests.
- Keine produktive V9-Aktivierung, keine Änderung an `Schema::Version`, kein
  aktiver `Qupil-Sync2`-Bereich.
