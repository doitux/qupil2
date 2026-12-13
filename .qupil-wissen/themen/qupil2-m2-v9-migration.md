# Qupil 2 – M2: Additive V9-Integration und automatische Migration

Stand: 12.12.2026, `feature/entwicklung`; M2 per Fast-Forward von
`8db672e` auf `adc4942` integriert, anschließend reiner Dokumentationscommit.
Basisimplementierung `2df1884`, Sicherheitskorrekturen (Baseline-IDs und
Snapshot, Recovery/Rollback, Sync-Lease, Archivformat), zweite gezielte
Nachbesserung (Active-Recovery mit neuen Daten, archivgebundene
Restore-Identität, unabhängiger Zwei-Geräte-Baseline-Test) und abschließende
Rollback-Härtung für den ursprünglichen Post-Fingerabdruck.

Status: **M2 als geschütztes technisches Fundament in `feature/entwicklung`
integriert und synthetisch geprüft; nicht produktiv aktiviert.**
`Schema::Version` bleibt 8. Die produktive V9-Migration, die produktive
Epoch-Aktivierung, `Qupil-Sync2`, Format 3 und der harte Cutover bleiben
gesperrt. Der Branch `feature/m2-v9-migration` bleibt auf `adc4942` erhalten.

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

1. Offene V8-Datenbank, freie Migration und sauberen V8-Zustand prüfen
   (`LegacySyncGuard` ohne Lease).
2. Eigene kritische `Migrating`-Lease über
   `SyncCoordinator::beginCritical()` erwerben und persistent setzen. Danach
   prüft `LegacySyncGuard` mit genau dieser Lease erneut. Normale V8-Syncs
   bleiben blockiert; nur eine gültige, selbst gehaltene Migrations-Lease
   passiert den Guard.
3. Lokalen Archive Key laden oder einmalig erzeugen (`v8-migration.key`, nur
   Eigentümerrechte). Der Schlüssel steht nie im Journal.
4. Journal `v9-migration.json` (Version 2) mit Stufe `prepared`,
   `migrationId`, Koordinator-Session, Live-Pfad und alter Geräte-ID schreiben.
5. Vollständiges, verschlüsseltes V8-Archiv mit `V8MigrationArchive::create()`
   erstellen; `archiveVerified` und `restoreVerified` müssen beide gesetzt sein.
   Archivpfad im Journal ergänzen.
6. Additiven Marker `migration/v9_id` in die V8-Datenbank schreiben. Er bindet
   einen späteren unfertigen V9-Zustand an genau dieses Journal. Danach die
   Datenbank als geschützte V9-Datenbank öffnen.
7. V9-Schema-Fingerabdruck bilden, Journal auf `v9_schema` setzen und
   `Store::catchUp()` ausführen. Danach den Fingerabdruck aktualisieren.
8. `V9BaselineInitializer::initialize()` mit dem Archivnachweis ausführen.
9. V9-Kontext, Baseline-ID, neue Geräte-ID und Post-Fingerabdruck prüfen;
   Journal auf `active` setzen, Marker entfernen und die Lease freigeben.

Sicherheit und Wiederanlauf:

- `recover()` löst `prepared`, `v9_schema`, `active`, `rolling_back` und
  `rolled_back` auf. Journal v2 verlangt absolute Live-Pfade, Migration-ID und
  Koordinator-Session; unbekannte oder unvollständige Journale werden nicht
  stillschweigend interpretiert.
- Ein vorhandener Live-Bestand wird nur ersetzt, wenn sein Fingerabdruck zum
  Journal passt. Eine aktive V9-Datenbank ohne passenden
  Post-Migrations-Fingerabdruck wird nie automatisch auf V8 zurückgerollt.
- Eine fehlende Live-Datenbank wird nur wiederhergestellt, wenn ein im Journal
  gebundener, erhaltener V8-Backup-Bestand existiert. Fehlende Hauptdatei mit
  vorhandenen SQLite-Nebendateien, unlesbare Zustände und fremde Geräte-IDs
  gelten als unsicher.
- Der geplante Backup-Pfad wird vor dem Verschieben der Live-Datenbank ins
  Journal geschrieben; der Restore-Pfad wird vor dem Schreiben gebunden. Ein
  unterbrochener Dateitausch kann deshalb fortgesetzt werden, ohne den alten
  V9-Bestand oder einen vorhandenen Restore-Bestand zu überschreiben.
- Ein vorhandener Restore-Bestand wird nur wiederverwendet, wenn seine
  Hauptdatei byte-identisch zum authentifizierten Archiv-Snapshot ist
  (Länge und SHA-256 aus dem Archivkopf) und keine SQLite-Nebendatei daneben
  liegt. Schema und Geräte-ID allein genügen nicht. Ein unbekannter,
  veränderter oder mit Sidecar versehener Bestand am gebundenen Pfad wird
  nicht gelöscht; stattdessen wird eine neue, authentifizierte Restore-Kopie
  an einem eindeutigen Pfad erzeugt. Ohne prüfbares Archiv wird nicht
  wiederhergestellt.
- `recover()` im Journalzustand `active` akzeptiert einen gesunden aktiven
  V9-Bestand auch mit regulär hinzugekommenen Nutzerdaten. Der aktuelle
  Fingerabdruck wird weiterhin gebildet und der Kontext geprüft, aber eine
  Abweichung vom ursprünglichen Post-Fingerabdruck ist kein Migrationsfehler
  mehr. `Result.newDataSinceMigration` meldet den Unterschied. Der
  Journalwert selbst bleibt unverändert; `rollback()` verweigert deshalb bei
  neuen Daten weiterhin `NewDataPresent`.
- `rollback()` erwirbt ebenfalls eine eigene kritische Migrations-Lease und
  verlangt den erwarteten Fingerabdruck sowie den im Journal gespeicherten
  Post-Fingerabdruck. Beide müssen formal gültige SHA-256-Werte (32 Byte)
  sein. Ein fehlender, nicht kanonisch kodierter oder falsch langer
  Journal-Fingerabdruck führt zu `JournalUnreadable`; ein fehlender oder
  ungültiger erwarteter Fingerabdruck zu `InvalidArgument`. Der Rollback
  verlangt aktuellen = erwarteten = ursprünglichen Fingerabdruck. Neue
  V9-Nutzerdaten führen zu `NewDataPresent`; es wird nichts überschrieben.
  Der ursprüngliche Post-Fingerabdruck wird bei Recovery und Rollback nie
  aktualisiert oder durch einen aktuellen Wert ersetzt.
- Nach einer Wiederherstellung wird der im Archiv gespeicherte
  `migrating`-Koordinatorzustand nur dann auf `Idle` gesetzt, wenn seine
  Session exakt zur Journal-Session gehört. Eine noch im selben Prozess
  gehaltene, passende Migrations-Lease wird dabei beendet; fremde oder
  widersprüchliche Zustände bleiben gesperrt.
- SQLite-WAL-Änderungen werden über `VACUUM INTO` im Archiv gesichert; die
  Wiederherstellung berücksichtigt die zugehörigen Seitendateien.
- Die Migration erzeugt eine neue aktive V9-Origin; der alte V8-Ursprung bleibt
  als geschlossener Origin und im `v8_change_archive` erhalten. Die lokale
  Geräteakte/der Datenbestand bleibt erhalten; die aktive Sync-Identität wird
  bewusst neu aufgebaut.

## 3. Kanonische Baseline und Vorabgleich

`V9Baseline::capture()` berechnet einen reproduzierbaren Snapshot:

- alle synchronisierten Entitätszeilen einschließlich `id`,
  `deleted`-Tombstones und aller Felder,
- den vollständigen Versionsvektor,
- Schema- und Sync-Format,
- Änderungen unbekannter Entitäten/Felder, die noch im `change_log` gehalten
  werden,
- bei V9 zusätzlich den `v8_baseline_hash` des Archivs.

Die Aufnahme läuft in einer einzigen SQLite-Lesetransaktion. Versionsvektor,
Entitätszeilen und gehaltene Änderungen stammen deshalb aus demselben
Snapshots; ein paralleler Schreiber kann keinen gemischten Zustand erzeugen.
Der Digest trägt den versionierten Marker `qupil-v9-baseline-v2`. Die
Aufnahme der Datensatz-IDs ist Teil des Vertrags; zwei ansonsten gleiche
Bestände mit vertauschten IDs ergeben verschiedene Digests.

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
vollständiges Archiv aus und exportieren sie nicht.

Nur `format_version = 0` gilt als Altarchiv und bleibt auf dem bisherigen Pfad
lesbar. Format 2 wird nur mit vollständig gültigem Paar angezeigt oder
exportiert. Negative Werte, Format 1 und alle anderen Formate sind
`Unsupported` und werden weder angezeigt noch exportiert. `archiveStudent()`
überschreibt Altarchive mit Inhalt und unbekannte Formate nicht; ein
beschädigtes Format-2-Paar kann durch eine bewusste neue Archivierung repariert
werden. `event_archive` bleibt unverändert.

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

Korrekturrunde:

- Baseline-Digest enthält Datensatz-IDs; zwei gleiche Bestände mit anderen IDs
  sind verschieden (Rot vor der Korrektur, Grün danach).
- Konsistenter Baseline-Snapshot: Ein paralleler Schreiber während der Aufnahme
  ändert den laufenden Snapshot nicht. Der Test wurde mit vorübergehend
  entfernter Lesetransaktion als Rot nachgewiesen.
- Recovery verweigert fehlende Live-Datenbank, fremden Live-Pfad und eine
  aktive V9-Datenbank mit neuen Daten und beschädigtem Kontext; die Daten
  bleiben erhalten.
- Unterbrochener Dateitausch: gebundener Backup- und Restore-Pfad, erhaltener
  V9-Backup-Bestand und ein vorhandener gültiger Restore-Bestand werden
  wiederverwendet; ein unbekannter Bestand am Restore-Pfad bleibt unverändert.
- Automatischer Rollback während gehaltener Migrations-Lease räumt Journal und
  Koordinatorzustand auf. Der Test war mit der alten, nicht
  lease-fähigen Aufräumroutine Rot.
- Migrations-Lease: Während der Migration ist der Koordinator persistent
  `migrating`; die eigene Lease passiert `LegacySyncGuard`, eine zweite
  kritische Anfrage, ein normaler Sync und der Guard ohne Lease werden
  blockiert. Nach Erfolg und nach Fehlern ist die Lease freigegeben.
- Archivformate: 0 bleibt lesbar, 1 und negative Werte werden weder angezeigt
  noch exportiert (Rot vor der Korrektur, Grün danach); Format 2 bleibt nur
  mit gültigem Paar sichtbar.
- Active-Recovery mit neuen V9-Daten: unveränderter Bestand, Bestand mit neuen
  Daten und beschädigter Kontext werden unterschieden. Der neue Bestand
  bleibt erhalten, der Wiederanlauf gelingt, `newDataSinceMigration` ist
  gesetzt und `rollback()` bleibt verweigert. Gegen `fabc721` war der
  Wiederanlauf rot.
- Restore-Identität: Eine V8-Kopie mit passender Geräte-ID, aber abweichendem
  fachlichem Inhalt wird nicht mehr als Restore-Bestand akzeptiert; die Kopie
  bleibt unverändert, das Live-System wird aus dem Archiv wiederhergestellt.
  Eine archiv-identische Kopie wird ohne Veränderung wiederverwendet. Ein
  Sidecar oder ein fehlendes Archiv führt zum sicheren Stopp; alle
  vorhandenen Dateien bleiben erhalten. Gegen `fabc721` war die
  Inhaltsprüfung rot.
- Zwei unabhängige V8-Geräte mit eigenen Geräte-IDs konvergieren über den
  normalen `FolderSync`-Transport und liefern anschließend dieselbe kanonische
  Baseline (Digest, Datenhash und Versionsvektor).
- Rollback-Fingerabdruck: Nach einer Migration mit neuen V9-Daten wird der
  `postFingerprint` im `active`-Journal kontrolliert entfernt. `recover()`
  verweigert danach `RecoveryUnsafe`, `rollback()` mit dem aktuellen
  Fingerabdruck `JournalUnreadable`; V9 und alle neuen Daten bleiben erhalten.
  Auch nicht kanonisches Base64 und ein 31-Byte-Wert werden abgelehnt; ein
  formal gültiger, aber abweichender 32-Byte-Wert führt zu `NewDataPresent`.
  Gegen `8f7af43` war der fehlende Fingerabdruck rot: `rollback()` führte den
  Rollback aus.

Ergebnis am 12.12.2026 (abschließender Korrekturstand):

- `tst_core` 157/157
- `tst_archive` 9/9
- `tst_epoch` 25/25
- gezielter CTest `languagemanager`, `core`, `epoch`, `cutover`,
  `webdav_cutover`, `v9_webdav`, `metronome`, `notes`, `tasks`, `archive`,
  `qml_smoke`: 11/11 in 13,14 s
- `qupil` baut erfolgreich

Nicht ausgeführt: vollständige UI-Suite, Android/iOS-Builds, echte
Nextcloud-/WLAN-Schreibversuche und Gerätetests.

## 6. Geschützte Integration in `feature/entwicklung`

- Ausgangspunkt: `feature/entwicklung` bei `8db672e` (M1 integriert).
- Freigegebener M2-Stand: `feature/m2-v9-migration` bei `adc4942`.
- Integration: Fast-Forward ohne Merge-Commit auf `adc4942`; keine Force-Pushes,
  keine Änderung an `main` oder geschützten Testbranches.
- GitHub Actions für `adc4942`: **Desktop erfolgreich** (Linux, macOS, Windows,
  TestFlight-Textlänge) und **Mobile erfolgreich** (iOS-Buildcheck, Android
  arm64-v8a); Nightly-Publish wurde erwartungsgemäß übersprungen.
- Regressionen auf dem integrierten `feature/entwicklung`: `tst_core` 157/157,
  `tst_archive` 9/9, `tst_epoch` 25/25, gezielter CTest 11/11 in 12,31 s;
  `qupil` baut.
- Schutzgrenzen bleiben: keine Produktanbindung von `V9Migration`, keine
  automatische Migration echter Nutzerdaten, keine produktive
  Epoch-Aktivierung, keine Aktivierung von `Qupil-Sync2`/Format 3, keine
  Änderung an `Schema::Version` (8), V8-Schutzmechanismen unverändert.
- Der M2-Branch und die vorhandenen geschützten Testbranches bleiben erhalten;
  fremde Worktrees wurden nicht verändert.

## 7. Grenzen und offene Anforderungen

- Keine produktive Aktivierung; `V9Migration` ist nicht an AppController/UI
  angeschlossen.
- Ein Absturz im sehr kleinen Fenster nach dem persistenten Setzen der
  `Migrating`-Lease, aber vor dem Schreiben des Journals, wird bewusst nicht
  automatisch geraten: Der nächste Start behandelt den Zustand als Konflikt.
  Es gehen keine Daten verloren; eine spätere Produktanbindung muss diesen
  Fall über den Koordinator sichtbar machen.
- Journalversion 1 wird nicht mehr akzeptiert. Es gibt keine produktiven
  v1-Journale; der geschützte Prüfstand wird bewusst auf v2 umgestellt.
- Eine spätere Produktanbindung muss `V9Migration::recover()` vor dem normalen
  Öffnen und vor `SyncCoordinator::recover()` aufrufen. Sonst wird der
  persistente `migrating`-Zustand eines abgebrochenen Laufs als Koordinator-
  Konflikt behandelt, bevor die Migration ihren Journalzustand auflösen kann.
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

## 8. Recovery-Exklusivität (12.12.2026)

**Status: implementiert, synthetisch geprüft, nicht produktiv aktiviert**
(Code/Tests: `295b91d`; plattformgerechte Testkorrektur: `949fd02` und
Windows-Fail-closed-Nachweis; Open/Close-Handshake: `dc63fbf`; Cleanup
fehlgeschlagener Öffnungen: `a13871d`).

Das bisherige `recover()` konnte einen V9-Bestand zwischen der semantischen
Prüfung und dem Dateiaustausch ersetzen, obwohl lokale `Store`-/Sync-Schreiber
unabhängig vom Migrationsablauf weiterlaufen konnten. Die Prüfungen waren
außerdem mehrere getrennte Abfragen ohne gemeinsame Transaktion. Diese Lücke
ist geschlossen:

- **Ein konsistenter Lesevorgang:** `semanticV8Digest()` und
  `v9ExtrasAreDefault()` laufen in einer gemeinsamen
  `BEGIN IMMEDIATE`-Transaktion. Damit sind Nutzdaten, Tombstones, Origins,
  `change_log`, Versionvektor, Field-Clocks und V9-only-Felder aus demselben
  SQLite-Snapshot. `PRAGMA data_version` wird auf derselben Verbindung vor und
  nach dem Digest gelesen und ist ein zusätzlicher Indikator, kein alleiniger
  Exklusivitätsnachweis.
- **Prozessweite Sperre:** `V9RecoveryLock` hält eine `QLockFile`-Sperre neben
  der Live-Datenbank (`<db>.recovery-lock`) vom ersten Journalzugriff bis nach
  dem endgültigen Dateiaustausch. Sie gilt auch für `migrate()` und
  `rollback()`. Eine Sperre eines beendeten lokalen Prozesses wird von
  `QLockFile` als veraltet erkannt und nach einem Absturz wieder aufgeräumt.
- **Schutz der eigenen Zugriffspfade:** `Database::open()` verweigert eine
  Datenbank, deren Recovery-Sperre ein anderer Thread/Prozess hält.
  `Database::transaction()` verweigert `Store`- und Sync-Schreibvorgänge
  während einer fremden Recovery. Zusätzlich registriert `Database` offene
  lokale Verbindungen und aktive Transaktionen; `recover()`/`rollback()`
  verweigern den Start, solange eine lokale Verbindung zur Live-Datei offen ist.
- **Finale Revalidierung:** Unmittelbar vor dem Verschieben der Live-Datei wird
  der Nachweis erneut geprüft: bei aktiven V9-Daten über den Fingerabdruck, bei
  unfertigen V9-Daten mit Fingerabdruck über denselben Wert und im
  Fingerabdruck-freien Absturzfenster über den vollständigen semantischen
  Digest. Abweichungen führen zu `NewDataPresent`; Live-Datei, Backup, Archiv
  und Journal bleiben erhalten.
- **Grenzen:** `QLockFile` wirkt nur gegen kooperative Qupil-Prozesse. Eine
  fremde SQLite-Verbindung, die `Database`/`Store` umgeht, wird durch die
  Schreibsperre während des Digests und die finale Revalidierung erkannt,
  solange sie vor der Revalidierung committet. Das verbleibende Zeitfenster
  zwischen letzter Revalidierung und Dateiumbenennung ist ohne plattformweit
  erzwungene Einzelinstanz nicht vollständig ausschließbar. Auf Windows kann
  eine bereits vor Recovery geöffnete fremde SQLite-Verbindung das Umbenennen
  der Live-Datei blockieren; Recovery bricht dann fail-closed mit
  `RollbackFailed` ab, Live-DB, Journal und Restore-Kopie bleiben erhalten, und
  ein erneuter Lauf nach dem Schließen der Verbindung setzt fort. Die
  produktive Anbindung muss `recover()` deshalb vor jedem `Database::open()`
  und vor `SyncCoordinator::recover()` aufrufen und den
  Einzelinstanz-/Startup-Vertrag sicherstellen. `Schema::Version` bleibt 8.

Neue Tests in `tst_core`:

- offene lokale Datenbankverbindung blockiert Recovery; nach dem Schließen
  gelingt derselbe Lauf;
- ein zweiter Qupil-Prozess kann die Live-Datenbank während Recovery weder
  öffnen noch über einen normalen `Store` beschreiben;
- ein roher SQLite-Schreibversuch während des Digests wird durch die
  `BEGIN IMMEDIATE`-Sperre abgewiesen;
- ein roher Schreibvorgang nach dem Digest, aber vor dem Austausch, wird durch
  die finale Revalidierung erkannt; der V9-Bestand bleibt erhalten;
- eine nach einem simulierten Prozessabsturz zurückbleibende Recovery-Sperre
  wird als veraltet entfernt und der Wiederanlauf gelingt.

Rot/Grün-Nachweis: Mit vorübergehend deaktivierter Verbindungsprüfung,
deaktivierter finaler Revalidierung und `BEGIN` statt `BEGIN IMMEDIATE` waren
die drei neuen Schutzprüfungen rot (Recovery lief trotz offener Verbindung,
trotz rohem Schreibvorgang bzw. ließ den Schreibvorgang während des Digests zu).
Mit der endgültigen Implementierung sind sie grün.

### 8.1 Open/Close-Handshake und Lock-Lebensdauer (13.12.2026)

Die Registrierung einer Datenbank war bisher erst am Ende des Öffnens
abgeschlossen; `close()` entfernte sie vor dem eigentlichen SQLite-Schließen
und der Clock-Persistenz. Beide Fenster sind durch einen gemeinsamen
Zustandsvertrag geschlossen:

- `Database` führt die Phasen `Opening`, `Open` und `Closing` unter einem
  gemeinsamen Mutex. Die `Opening`-Registrierung erfolgt vor dem ersten
  Datenbankzugriff. Nach der Registrierung prüft der Öffner die
  Recovery-Sperre erneut; ein bereits laufendes Recovery lässt ihn abbrechen.
  Ein Recovery prüft die Registrierung erst nach dem Erwerb seiner Sperre und
  verweigert jede öffnende, offene oder schließende Verbindung.
- Nach dem SQLite-`open()` und nochmals vor der Freigabe als `Open` wird die
  Recovery-Sperre erneut geprüft. Akquiriert Recovery währenddessen, schließt
  der Öffner vor Schema-/Metadatenschreibvorgängen.
- `close()` markiert die Verbindung als `Closing`, persistiert die Clock,
  schließt SQLite und entfernt die Registrierung erst danach. Recovery sieht
  eine laufende Schließung nicht als frei.
- `Database::transaction()`, `setMeta()` und `exec()` prüfen die
  Recovery-Sperre. Ein abgewiesener Schreibbeginn wird mit Pfad geloggt.
  `migrate()` verweigert zusätzlich eine bereits aktive eigene Transaktion und
  eine Datenbank, die sich noch im Öffnen/Schließen befindet. Fremde offene
  Verbindungen und Transaktionen werden über das Recovery-Gate abgewiesen.
- `V9RecoveryLock` verwendet `setStaleLockTime(0)`. Eine laufende Recovery wird
  nicht allein durch Dateialter entwertet. `QLockFile` erkennt einen beendeten
  lokalen Prozess weiterhin über PID/Hostname; auf einem fremden Host oder
  einem nicht kooperativen Netzwerkdateisystem bleibt eine manuelle
  Bereinigung als dokumentierte Grenze.

Neue deterministische Tests:

- Öffnung, die vor der Registrierung pausiert und während einer laufenden
  Recovery fortgesetzt wird, muss abbrechen;
- Recovery erkennt eine bereits registrierte, noch nicht vollständig geöffnete
  Verbindung;
- Öffnung während einer aktiven Recovery-Sperre wird abgewiesen;
- Schließung bleibt bis nach Clock-Persistenz und SQLite-Schließen sichtbar;
  Recovery wird währenddessen abgewiesen, danach gelingt der Lauf;
- `migrate()` verweigert eine eigene aktive Transaktion, ohne Journal/Archiv
  anzulegen und ohne Nutzdaten zu verändern;
- `migrate()` verweigert eine fremde aktive Transaktion;
- eine länger als 31 Sekunden gehaltene aktive Recovery-Sperre wird nicht
  überholt; nach dem Beenden des Halters gelingt der Wiederanlauf.

Rot/Grün: Wird die Schließung vorzeitig aus der Registry entfernt, schlägt der
Schließungstest rot fehl. Wird die Eigen-Transaktionsprüfung entfernt, beginnt
`migrate()` trotz offener Transaktion und der Test wird rot. Wird die
Post-Registrierungsprüfung des Öffnens entfernt, kann der Öffner die laufende
Recovery überholen; der Test läuft in die Überlappung. Mit dem
Zustandsvertrag sind diese Tests grün.

### 8.2 Cleanup fehlgeschlagener Öffnungen (13.12.2026, `a13871d`)

Nach der `Opening`-Registrierung konnten zwei erreichbare frühe Fehlerpfade
die Registrierung stehen lassen: eine nicht lesbare Bestandsversion
(`schemaVersionForProtectedOpen() < 0`) und eine neuere Datenbankversion als
die Zielversion. Der dritte genannte Pfad (nicht freigegebene geschützte
Migration) liegt bereits vor `beginOpenAccess()` und ist nach der
Registrierung nicht erreichbar.

Ein kleiner RAII-Cleanup nach `beginOpenAccess()` schließt bei jedem
`openInternal() == false` über den vorhandenen `close()`-Pfad. Damit wird eine
tatsächlich offene SQLite-Verbindung vor dem Entfernen der Registrierung
geschlossen; alle späteren Fehlerpfade bleiben unverändert. Tests:

- neuere Datenbankversion: Öffnen schlägt fehl, `hasOpenConnection()` ist
  false, das Recovery-Gate ist frei, dasselbe `Database`-Objekt öffnet
  anschließend eine gültige V8-Datei;
- unlesbare/nicht-Qupil-Version: gleiches Verhalten;
- ROT vor der Korrektur: beide Tests scheiterten an einem zurückbleibenden
  `Opening`-Eintrag.

Ergebnis am 13.12.2026:

- `tst_core` 174/174
- `tst_epoch` 36/36
- `tst_archive` 9/9
- gezielter CTest 11/11 in 45,12 s (inklusive 31-Sekunden-Lock-Lebensdauertest)
- `qupil` baut erfolgreich

Nicht ausgeführt: vollständige UI-Suite, Android-/iOS-Builds, echte
Nextcloud-/WLAN-Schreibversuche und Gerätetests.
