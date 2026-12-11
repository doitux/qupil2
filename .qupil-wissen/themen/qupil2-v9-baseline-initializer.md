# Qupil 2 – Geschützte V9-Baseline-Initialisierung

Stand: 10.12.2026, Branch `feature/entwicklung`. Der Baustein ist ein
geschützter Core-Testpfad. `Schema::Version` bleibt 8, `Qupil-Sync2` bleibt
deaktiviert, es gibt keine produktive V9-Migration und keine echte
Geräteaufnahme. Alle Tests verwenden ausschließlich synthetische Daten.

**Aktuelle Einordnung (11.12.2026):** Der `V9BaselineInitializer` gehört zum
**harten Cutover-Test-/Zukunftspfad**, nicht zum produktiven Epoch-Weg. Die
verbindliche Architektur sind additive Erweiterungen mit Feature-Gates und
versionierten Sync-Epochs:
[Additive, epochfähige Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md).
Der Baustein bleibt als geschützter Test-/Zukunftsbaustein erhalten und ist
keine produktive Aktivierungsfreigabe.

## Zweck

`V9BaselineInitializer` initialisiert auf einer **separaten V9-Testkopie** nach
der geschützten V8→V9-Testmigration frische aktive V9-Origins. Die alte
kompakte V8-Historie bleibt vollständig erhalten, wird aber aus der aktiven
`change_log` entfernt. Neue lokale Änderungen beginnen mit Schema 9 und
Sequenz 1.

Der Baustein öffnet oder migriert keine Datenbank. Der Aufrufer muss:

1. eine synthetische V8-Testdatenbank bereitstellen,
2. davon ein vollständiges `V8MigrationArchive` mit erfolgreichem
   `restoreVerified`-Nachweis erstellen,
3. eine separate V8-Arbeitskopie anlegen,
4. diese Kopie über den geschützten Testpfad als Schema 9 öffnen,
5. erst dann `initialize()` aufrufen.

Originaldatenbank und Archiv werden vom Initializer nicht verändert.

## Schnittstelle

`src/core/V9BaselineInitializer.h`:

```cpp
static Result initialize(Database &v9TestCopy,
                         const V8MigrationArchive::Result &archiveProof,
                         const Options &options);
```

`Options`:

- `groupId` und `historyId`: erforderlich, nicht leer, ohne Zeilenumbrüche.
- `baselineId`: optional; leer bedeutet `v8-<sha256>` aus der V8-Historie.
- `newDeviceId`: optional; leer erzeugt eine neue UUIDv7. Eine alte V8-Origin
  wird abgelehnt.
- `activeOrigins`: optional; leer bedeutet nur die neue lokale Origin.
  Andernfalls muss die lokale neue Origin enthalten sein. Alte V8-Origins sind
  verboten. Weitere neue Origins werden nur ausdrücklich aufgenommen; es gibt
  keine automatische Offline-Geräteaufnahme.

Der `archiveProof` muss `ok`, `archiveVerified` und `restoreVerified` tragen,
Schema 8 und die alte Geräte-ID der Testkopie nennen. `verify()` allein genügt
nicht.

`Result` liefert unter anderem `v8BaselineHash`, `baselineId`,
`newDeviceId`, `activeOrigins`, `closedV8Origins`, `archivedRows` und
`nextLocalSequence = 1`.

## Ablauf

1. Prüft Schema 9, gespeicherte `schema_version`, Archivnachweis und
   Archiv-Geräte-ID.
2. Lehnt eine bereits initialisierte Datenbank, vorhandene `v9_*`-Metadaten,
   eine vorhandene `v8_change_archive`-Tabelle oder bereits vorhandene
   V9-Änderungen in `change_log` ab.
3. Liest alle alten Origins aus `origin`; jede Change-Log- und
   Field-Clock-Zeile muss eine Origin-ID besitzen.
4. Berechnet den Baseline-Hash aus:
   - allen alten Origin-IDs (sortiert),
   - allen alten `change_log`-Zeilen als `origin_id, seq, time, entity,
     row_id, data, schema`,
   - allen alten `field_clock`-Zeilen als `origin_id, entity, row_id, field,
     time`.
   Die Reihenfolge ist kanonisch sortiert; Längen werden kollisionsfrei
   eingebunden.
5. Öffnet eine Transaktion.
6. Kopiert die vollständige alte Historie in die separate Tabelle
   `v8_change_archive` (`origin_id`, `origin_num`, `seq`, `time`, `entity`,
   `row_id`, `data`, `schema`).
7. Leert die aktive `change_log`.
8. Vergibt die neue lokale V9-Origin über
   `Database::resetDeviceId(newDeviceId)`. Die alte `origin`-Tabelle und alle
   `field_clock`-Zeilen bleiben erhalten; alte Origins werden nur geschlossen,
   nicht gelöscht.
9. Schreibt den provisorischen V9-Kontext:
   `v9_format_version=3`, `v9_schema_version=9`, `v9_group_id`,
   `v9_history_id`, `v9_baseline_id`, `v9_state=v9_active`,
   `v9_active_origins`, `v9_closed_v8_origins` und `v9_baseline_hash`.
10. Validiert den Kontext über `V9HistoryContextProvider::read()` und
    committet. Bei jedem Fehler wird zurückgerollt.

Danach liefert `Store::create()` die erste lokale V9-Änderung mit
`seq = 1` und `schema = 9`. Die alte V8-Historie ist nicht mehr Teil der
aktiven V9-Historie, bleibt aber in `v8_change_archive` und im
wiederherstellbaren V8-Archiv erhalten.

## `v8_change_archive`

Die Tabelle liegt in der geschützten Testdatenbank und enthält die alten
Change-Log-Zeilen mit aufgelöster Origin-ID und dem alten Schema-Wert `-1`.
Sie ist ausdrücklich **keine** aktive V9-Historie und wird vom V9-Sync-Worker
nicht gesendet. Tombstones und unbekannte Felder/Entitäten bleiben als
`data`-JSON unverändert.

Die alte `origin`-Tabelle bleibt vollständig erhalten. Die geschlossenen
Origins werden im V9-Kontext geführt; ein alter V8-Origin in einem aktiven
V9-Paket wird vom Gate als `ClosedV8Origin` abgelehnt.

## Baseline und mehrere Geräte

Zwei Testkopien derselben V8-Ausgangsbasis ergeben denselben
`v8BaselineHash` und dieselbe abgeleitete `v9_baseline_id`. Für einen
Zwei-Geräte-Test werden beide neuen Origins ausdrücklich in
`Options.activeOrigins` eingetragen. Das ist eine kontrollierte Test-
Baseline, kein automatischer Gerätebeitritt und keine A4-Authentifizierung.
Die beiden Geräte konvergieren anschließend über den bestehenden
`V9SyncWorker`; alte V8-Origins bleiben in beiden Kontexten geschlossen.

## Tests

Die fünf neuen `tst_core`-Tests:

1. `v9BaselineInitializationKeepsV8History`
   - kompaktierte V8-Historie mit echter Sequenzlücke,
   - vollständige Kopie nach `v8_change_archive`,
   - Erhalt von Origins, `field_clock`, Fachdaten, Tombstone und unbekannter
     Änderung,
   - neue Änderung mit Schema 9/Sequenz 1,
   - Alter-Origin-Ablehnung im Gate,
   - erneute Wiederherstellung des unveränderten V8-Archivs.
2. `v9BaselineRejectsOldOriginsInActiveSync`
   - alte V8-Origin in der aktiven `change_log`,
   - `V9SyncWorker` endet mit `UnexpectedOrigin`, kein Upload.
3. `v9BaselineTwoDevicesConverge`
   - zwei Kopien, gemeinsamer Baseline-Hash,
   - beide neuen Origins ausdrücklich aktiv,
   - Änderungen ab Sequenz 1/Schema 9,
   - Datenkonvergenz in beide Richtungen,
   - gleiche Geschäftsdaten und identische V8-Archivhistorie.
4. `v9BaselineRejectsInvalidProofAndStates`
   - fehlender Restore-Nachweis,
   - alte Origin in der aktiven Liste,
   - leere Gruppen-ID,
   - doppelte Initialisierung,
   - fehlende Origin-Identität in der alten Historie.
5. `v9BaselineFailureLeavesV8AndArchive`
   - erzwungener Commit-Fehler nach dem Kopieren/Löschen,
   - Rollback der Arbeitskopie,
   - Originaldatenbank und V8-Archiv bytegleich,
   - keine `v8_change_archive`-Tabelle und keine V9-Metadaten nach dem
     Wiederöffnen.

Ergebnisse am 10.12.2026:

Ein konkreter Rot-Grün-Fall war die Doppelinitialisierung: Der erste Lauf
lieferte `ArchiveMismatch`, weil der alte Archivnachweis vor dem
`AlreadyInitialized`-Check geprüft wurde. Nach der Reihenfolgekorrektur
bestand der Test mit `AlreadyInitialized`; die übrigen neuen Baseline-Tests
waren beim ersten Lauf grün. Der Baustein selbst war vorher nicht vorhanden,
daher gibt es für ihn keinen separaten Kompilier-RED-Stand.

- Implementierungsstand: Commit `ea243cb`.
- `tst_core`: 131/131 bestanden (nach dem zusätzlichen Sync-Riegel-Test).
- Gezielter CTest `languagemanager`, `core`, `metronome`, `cutover`,
  `webdav_cutover`, `v9_webdav`: 6/6 bestanden.
- Vollständiger CTest nach dem Sync-Riegel: 11/11 bestanden, 0
  fehlgeschlagen (1193,18 s); `ui_test_phone` 590,81 s,
  `ui_test_wide` 593,52 s.

## Grenzen

- Der Initializer vertraut auf den übergebenen `V8MigrationArchive::Result`.
  Der Aufrufer muss das Archiv tatsächlich erstellt und den
  `restoreVerified`-Nachweis erhalten haben; der Initializer wiederholt die
  Wiederherstellung nicht.
- Der harte V8-Sync-Riegel ist seit 10.12.2026 als gemeinsame
  `LegacySyncGuard`-Prüfung vor `FolderSync` und `WifiSync` implementiert und
  synthetisch getestet. Details und Grenzen:
  [Harter V8-Sync-Riegel](qupil2-v8-sync-riegel.md). Er schützt die lokale
  Datenbank; ein altes Gerät kann weiterhin seine eigene V8-Datenbank
  synchronisieren.
- Keine automatische Aufnahme zurückkehrender Offline-Geräte, keine
  A4-Gruppenauthentifizierung, keine produktive Migration und keine
  UI-Aktivierung.
- Die Geräte-ID-Vergabe per `Database::resetDeviceId(forcedId)` ist ein
  kontrollierter Test-/Baseline-Pfad; sie ist keine allgemeine
  Wiederherstellungsidentität.
- Keine echten Nutzerdaten, keine echten Nextcloud-Zugriffe, keine
  Plattform- oder Gerätetests.
- Keine `fsync`-/Stromausfall-Garantie für die Testkopien.
- Nach einem Fehler ist die Datenbankdatei zwar zurückgerollt, aber das
  `Database`-Objekt kann bereits die neue Geräte-ID/Sequenz im Speicher
  tragen. Die Arbeitskopie muss verworfen oder geschlossen und neu geöffnet
  werden; der Fehlertest prüft genau dieses Wiederöffnen.

## Nächster Schritt

Im historischen Cutover-Testpfad ist der lokale harte V8-Sync-Riegel umgesetzt
([Harter V8-Sync-Riegel](qupil2-v8-sync-riegel.md)); die weitere Absicherung
des Aktivierungsvertrags und die geräteübergreifende Sperre bleiben dort offen.
Für den produktiven Weg gelten die Meilensteine M1–M4 der
[Additiven, epochfähigen Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md);
dieser Baseline-Initializer ist dafür nicht erforderlich.
