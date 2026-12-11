# Qupil 2 – M2: Additive V9-Integration und automatische Migration

Stand: 11.12.2026, Arbeitsbranch `feature/m2-v9-migration` auf Basis von
`feature/entwicklung` bei `8db672e`; Implementierungsstand `2df1884`.

Status: **M2 als geschütztes technisches Fundament implementiert und synthetisch
geprüft; nicht produktiv aktiviert.** `Schema::Version` bleibt 8. Die
produktive V9-Migration, die produktive Epoch-Aktivierung, `Qupil-Sync2`,
Format 3 und der harte Cutover bleiben gesperrt. M2 ist noch nicht nach
`feature/entwicklung` integriert.

## 1. Additive V9-Felder und Catch-up

- `Schema::addedFields()` enthält jetzt die V9-Archivfelder
  `internal_content`, `format_version`, `archive_revision`,
  `archive_pair_id`, `archive_content_hash` und `archive_internal_hash`
  (Version 9).
- `Database::migrate()` sucht Added-Fields in der versionierten
  `Schema::entityForVersion(entity, added.version)`-Sicht, nicht mehr
  ausschließlich in der V8-Sicht. Added-Fields oberhalb des Ziel-Schemas
  werden übersprungen. Die spätere V9-Spaltenbundle-Migration bleibt
  idempotent (`addColumnIfMissing`); es gibt keine doppelten ALTER-Schritte.
- `Store::catchUp()` läuft auf der geöffneten V9-Datenbank mit der
  V9-Entitätssicht und zieht die Felder aus dem Änderungsprotokoll nach.
- Ein V8-Client kann unbekannte V9-Felder im bestehenden Format 2 weiterhin
  im `change_log.data` behalten und an andere Geräte weiterreichen. Format 2
  transportiert keinen `schema`-Ursprung; das ist eine bewusste
  Protokollgrenze. Nach der V9-Migration werden die Felder durch
  `catchUp()` angewendet.
- `change_log.schema` bleibt V9-only. V9 schreibt lokale Änderungen mit
  Schema 9; historische V8-Zeilen behalten `-1`. Der alte V8-Transport ist
  auf einer V9-Datenbank durch `LegacySyncGuard` gesperrt.
- `Store::heldBack()`/`recountHeldBack()` verwenden das tatsächliche
  Datenbankschema statt fest `Schema::Version`, damit die Anzeige auch auf
  V9 korrekt bleibt.

## 2. Automatische lokale Migration

`V9Migration` (`src/core/V9Migration.h/.cpp`) ist der geschützte
Migrationsablauf. Er ist noch nicht an AppController/UI angeschlossen.

Ablauf:

1. Voraussetzungen: offene V8-Datenbank, kein aktiver Sync/Koordinatorzustand,
   keine V9-Spalten/-Metadaten.
2. Lokalen Migration Archive Key laden oder einmalig erzeugen
   (`v8-migration.key`, nur Eigentümerrechte). Der Schlüssel steht nie im
   Journal.
3. Vollständiges, verschlüsseltes V8-Archiv mit `V8MigrationArchive::create()`
   erstellen; `archiveVerified` und `restoreVerified` müssen beide gesetzt sein.
4. Atomares Journal `v9-migration.json` mit Stufe `prepared` schreiben.
5. Datenbank schließen und als geschützte V9-Datenbank öffnen (SQLite-
   Transaktion; vorhandene WAL-/Neben-Dateien werden von SQLite berücksichtigt).
6. `Store::catchUp()` für empfangene V9-Felder ausführen.
7. `V9BaselineInitializer::initialize()` mit dem Archivnachweis ausführen.
8. V9-Kontext und Fingerabdruck prüfen; Journal auf `active` setzen.

Sicherheit:

- Der echte V8-Bestand bleibt im geprüften Archiv erhalten.
- Bei einem Fehler nach dem V9-Schema wird der V8-Bestand aus dem Archiv
  wiederhergestellt, sofern kein Test-Failpoint den Zwischenzustand absichtlich
  stehen lässt.
- `recover()` löst `prepared`, `v9_schema`, `active` und unterbrochene
  Rollbacks auf. Ein aktiver V9-Kontext wird nur akzeptiert, wenn das Archiv
  authentifiziert ist und zur alten Geräte-ID gehört; sonst wird V8
  wiederhergestellt.
- `rollback()` prüft vor der Wiederherstellung einen kanonischen
  Post-Migrations-Fingerabdruck. Neue V9-Nutzerdaten führen zu
  `NewDataPresent`; es wird nichts überschrieben.
- SQLite-WAL-Änderungen werden über `VACUUM INTO` im Archiv gesichert; die
  Wiederherstellung entfernt erst nach dem Schließen die zugehörigen
  Seitendateien.
- Die Migration erzeugt eine neue aktive V9-Origin; der alte V8-Ursprung bleibt
  als geschlossener Origin und im `v8_change_archive` erhalten. Die lokale
  Geräteakte/der Datenbestand bleibt erhalten; die aktive Sync-Identität wird
  bewusst neu aufgebaut.

## 3. Kanonische Baseline und Vorabgleich

`V9Baseline::capture()` berechnet einen reproduzierbaren Snapshot:

- alle synchronisierten Entitätszeilen einschließlich `deleted`-Tombstones und
  aller Felder,
- den vollständigen Versionsvektor,
- Schema- und Sync-Format,
- Änderungen unbekannter Entitäten/Felder, die noch im `change_log` gehalten
  werden,
- bei V9 zusätzlich den `v8_baseline_hash` des Archivs.

Gerätelokale Metadaten, Geräte-ID, Uhr, Origin-Nummerierung, `field_clock` und
die lokale `device`-Tabelle werden nicht gehasht. Zwei Geräte mit gleichem
fachlichem und synchronisationstechnischem Bestand ergeben denselben
`dataHash`; unterschiedliche oder unvollständige Bestände ergeben einen
anderen Snapshot.

`V9Baseline::preflight()` liefert `Equal`, `Missing`, `Different` oder
`Invalid`. Nur `Equal` erlaubt einen verbindlichen Epoch-Vorschlag. Ein
gewöhnlicher, noch nicht veröffentlichter Versuch wird nach normaler
Synchronisierung erneut geprüft und kann dann fortgesetzt werden. Die
vollständige Gerätekoordination und Produktanbindung bleiben M3.

## 4. Schülerarchive: gemeinsame Revision und Hash

`StudentArchiveConsistency` ergänzt Format 2 um:

- `archive_revision` (monoton je Archivierung),
- `archive_content_hash` (BLAKE2b-256 der gepackten Standardfassung),
- `archive_internal_hash` (Hash der gepackten internen Fassung),
- `archive_pair_id` (Revision + beide Hashes).

`DocumentService::archiveStudent()` schreibt alle Paar-Felder in derselben
Transaktion, liest sie zurück und prüft die Konsistenz. `archiveHtml()` und
`archiveEntry()` geben eine unvollständige oder gemischte Paarung nicht als
vollständiges Archiv aus und exportieren sie nicht. Alte Archive mit
`format_version = 0` bleiben auf dem bisherigen Pfad lesbar.

`internal_content` bleibt ausschließlich in der Lehrkraft-Datenbank. M2 baut
keinen Schülertransport dafür; die spätere Trennung über Gate/eigenen
verschlüsselten Bereich bleibt verbindlich.

## 5. Tests

Neu bzw. erweitert in `tst_core` und `tst_archive`:

- V8-Client erhält V9-Archivfelder über Format 2, hält sie im Log und reicht
  sie weiter; V9-Catch-up wendet sie an.
- `change_log.schema` und Format-2-Grenze.
- Automatische Migration mit bestehender Archivhistorie, nicht gesendeten
  lokalen Änderungen und gehaltenen unbekannten Änderungen.
- Vollständige V8-Sicherung, Wiederherstellung, alter Geräte-ID und
  Geschäftsdaten.
- Rollback vor neuen Daten; Rollback wird bei neuen V9-Daten verweigert.
- Fehler nach Archiv, nach V9-Open und nach Initializer; Recovery.
- Migration mit WAL-Änderungen.
- Gleiche/unterschiedliche/missing Baseline; Wiederholung nach Konvergenz;
  gehaltene unbekannte Änderungen ändern die Baseline.
- Archivpaar nach V9-Sync und Catch-up; gemischte Fassung wird erkannt.
- V8-Pfad, alte Archive und bestehende M1-/V9-Schutztests bleiben erhalten.

Ergebnis am 11.12.2026:

- `tst_core` 141/141
- `tst_archive` 8/8
- `tst_epoch` 25/25
- gezielter CTest `languagemanager`, `core`, `epoch`, `cutover`,
  `webdav_cutover`, `v9_webdav`, `metronome`, `notes`, `tasks`, `archive`,
  `qml_smoke`: 11/11 in 10,49 s
- `qupil` baut erfolgreich

Nicht ausgeführt: vollständige UI-Suite, Android/iOS-Builds, echte
Nextcloud-/WLAN-Schreibversuche und Gerätetests.

## 6. Grenzen und offene Anforderungen

- Keine produktive Aktivierung; `V9Migration` ist nicht an AppController/UI
  angeschlossen.
- **A – Claim-Persistenz vor Veröffentlichung:** M2 liefert keine
  Produktveröffentlichung. Die Core-Schnittstelle verlangt weiterhin
  `EpochActivation::save()` vor dem Veröffentlichen; Crash-/Wiederanlauftests
  des Veröffentlichungsablaufs bleiben M3.
- **B:** Kanonische Baseline und Preflight sind vorhanden. Die tatsächliche
  Gerätekoordination (wer veröffentlicht wann) bleibt M3.
- **C:** Quarantänekonflikte sind seit M1 persistent; der Import/Produktpfad
  bleibt M3.
- **D:** Der Vergleich mehrerer aktiver Zertifikate derselben Epoch bleibt
  M3-Produktanbindung.
- Reale Nextcloud-/WLAN-Schreibversuche, Geräte-/Plattformtests und die
  unabhängige Prüfung stehen aus.
- Die Migration verändert die aktive Sync-Origin bewusst; der alte V8-Bestand
  bleibt archiviert/geschlossen. Eine spätere Produktanbindung muss den
  Geräte-Bootstrap und die Mitgliedschaft aus M3 berücksichtigen.
