# Qupil 2 – V9-Synchronisation: Bausteine, Sequenzschutz und HTTP-Teststand

Stand: 10.12.2026, Branch `feature/entwicklung`. Dieser Stand ist ausschließlich
ein geschützter Testpfad. `Schema::Version` bleibt 8; es gibt keine produktive
V9-Aktivierung, keine echte Migration und keinen aktiven `Qupil-Sync2`-Bereich.
`Qupil-Sync2` bleibt deaktiviert.

**Aktuelle Einordnung (11.12.2026):** Diese Bausteine sind ein **geschützter
Test-/Zukunftspfad** für einen harten Cutover, nicht der produktive
Entwicklungsweg. Verbindlich ist die additive, epochfähige Architektur:
[Additive, epochfähige Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md).
Die Testbefunde und Grenzen bleiben als Untersuchung erhalten; eine
Aktivierung von `Qupil-Sync2` oder Format 3 folgt daraus nicht.

## Bausteine

| Baustein | Aufgabe |
| --- | --- |
| `V9HistoryGate` | Prüft Format 3, Schema 9, Gruppe, History, Baseline, Zustand sowie aktive und geschlossene Origins; akzeptiert in der aktiven Historie nur Schema 9. |
| `V9HistoryContextProvider` | Liest und validiert den lokalen V9-Kontext aus Meta-Schlüsseln. |
| `V9BatchEnvelopeCodec` | Kanonische Batch-Bytes und Content-Hash. |
| `V9BatchTransportPayload` | Verschlüsselter Transport-Payload mit erwartetem Gruppen-/History-/Baseline-Kontext. |
| `V9BatchFileAdapter` | Dateien unter `<root>/changes/<origin>/<first>_<last>_<contentHash>_<uploadId>.bin`; prüft alle sichtbaren Dateien vor der Anwendung, vergleicht Same-Seq-Inhalte und liest jeden Upload zurück. |
| `V9ReceiveService` | Prüf-vor-Anwenden-Pfad für empfangene Pakete. |
| `V9SyncWorker` | Lokale Voraussetzungen, Empfang vor Upload, vollständiges Sammeln der aktiven Historie, Batch-Hash-Deduplizierung, Upload fehlender Batches, typisiertes Ergebnis. |
| `V8MigrationArchive` | Vollständiges verschlüsseltes V8-Archiv je Gerät, unabhängige Archivprüfung und geprüfte Wiederherstellung in eine neue Testdatei. Noch nicht produktiv verdrahtet. |
| `V9BaselineInitializer` | Initialisiert auf einer separaten V9-Testkopie frische aktive Origins, archiviert die alte V8-Historie in `v8_change_archive` und beginnt neue Änderungen bei Schema 9/Sequenz 1. |
| `LegacySyncGuard` | Sperrt `FolderSync` (inklusive `unlock`/`startOver`) und `WifiSync` vor jedem Datentransfer, wenn die lokale Datenbank nicht unverändert V8 ist (V9-Metadaten, Archivtabelle, V9-Spalten, unvollständige/widersprüchliche Schemaangaben). |
| `V9OldDeviceBoundary` | Prüft den lokalen Altgeräte-Freigabevertrag: verifizierte/wiederhergestellte Gerätearchive, ausdrückliche Offline-Entscheidungen, getrennte V9-Origins/Wurzel/Schlüssel. Der externe Nextcloud-Widerruf bleibt unverifiziert und die Freigabe immer gesperrt. |

`V9SyncWorker` nimmt einen vorhandenen `RemoteFolder *`. Der lokale HTTP-Test
verwendet deshalb direkt `WebDavFolder`; eine zusätzliche
`V9WebDavBatchAdapter`-Klasse wäre nur eine Weiterleitung und wurde nicht
gebaut.

## Ablauf eines Worker-Laufs

1. Store, Datenbank, Schema 9, 32-Byte-Gruppenschlüssel und lokalen V9-Kontext prüfen.
2. Geschlossene oder unbekannte Origins mit Änderungszeilen ablehnen.
3. Alle sichtbaren Remote-Dateien über den Datei-Adapter empfangen, prüfen und
   erst danach über `V9ReceiveService` anwenden.
4. Bei Empfangsfehler oder Same-Seq-Konflikt sofort beenden; keine Uploads.
5. Die tatsächlichen lokalen Logzeilen aller aktiven Origins in 2.000er-Blöcken
   sammeln. Der Versionsvektor allein gilt nicht als Vollständigkeitsnachweis.
6. Kanonische Batch-Hashes bilden und bereits verifizierte Remote-Hashes abziehen.
7. Nur fehlende Batches hochladen; jeder Upload wird zurückgelesen und geprüft.
8. Ergebnis mit Dateizahl, empfangenen Paketen, angewendeten Änderungen sowie
   neuen und bereits vorhandenen Batches zurückgeben.

Es gibt kein `remoteMax`-Überspringen. Eine verspätet sichtbare Datei wird in
einem späteren Lauf erneut geprüft.

## Sequenzlücken und Origin-Initialisierung

Die aktive, nicht kompaktierte V9-Historie wird pro Origin als lückenlose Folge
ab Sequenz 1 geprüft. Eine Folge wie `1, 2, 4` führt zu
`V9SyncWorker::Reason::SequenceGap`; es werden keine eigenen unvollständigen
Batches hochgeladen. Der Test
`v9SyncWorkerRejectsInnerSequenceGap` deckt diesen Fall ab.

Geschlossene V8-Origins mit Zeilen im aktiven `change_log` werden bereits vor
der Lückenprüfung als `UnexpectedOrigin` abgelehnt. Alte, kompaktierte
V8-Lücken werden daher nicht als V9-Verlust umgedeutet. Die V8-Historie muss
außerhalb der aktiven V9-Historie archiviert bleiben.

**Wichtiger Befund:** Eine neue lokale Datenbank beginnt über
`Database::nextLocalSeq()` bei Sequenz 1. Eine aus V8 migrierte Datenbank setzt
`m_localSeq` beim Öffnen jedoch auf das Maximum der vorhandenen lokalen
`change_log`-Zeilen. Würde nach der Migration dieselbe Origin aktiv bleiben,
träfe die strenge Prüfung auf die alten V8-Zeilen: bei einer kompaktierten,
lückenhaften Historie mit `SequenceGap`, bei vorhandenen Zeilen mit
Schema-Herkunft `-1` mit `UnexpectedSchema`.

`V9BaselineInitializer` löst diesen Punkt für die geschützte Testkopie: Die
alte V8-Historie wird vollständig nach `v8_change_archive` kopiert und aus der
aktiven `change_log` entfernt; alte Origins werden geschlossen, die neue lokale
Origin erhält Sequenz 1. Details:
[Geschützte V9-Baseline-Initialisierung](qupil2-v9-baseline-initializer.md).
Der lokale harte V8-Sync-Riegel ist umgesetzt
([Harter V8-Sync-Riegel](qupil2-v8-sync-riegel.md)); die produktive
Aktivierung und die geräteübergreifende Sperre bleiben offen.

## Baseline-Initialisierung

`V9BaselineInitializer` arbeitet nur auf einer bereits als Schema 9 geöffneten
Testkopie und verlangt einen `V8MigrationArchive::Result` mit
`archiveVerified` und `restoreVerified`. Es kopiert die alte `change_log` nach
`v8_change_archive`, leert die aktive Historie, schließt alle alten Origins,
vergibt eine neue lokale Origin und schreibt den V9-Kontext. Die erste neue
Änderung hat Schema 9 und Sequenz 1. Zwei Geräte derselben V8-Baseline erhalten
denselben Baseline-Hash; zusätzliche aktive Origins müssen ausdrücklich
übergeben werden, es gibt keine automatische Offline-Aufnahme.

Details, Tests und Grenzen:
[Geschützte V9-Baseline-Initialisierung](qupil2-v9-baseline-initializer.md).

## HTTP-/WebDAV-Teststand

`tests/tst_v9_webdav.cpp` führt zwei geschützte V9-Testdatenbanken über zwei
getrennte `WebDavFolder`-Instanzen gegen einen ausschließlich lokalen
HTTP-Server auf `127.0.0.1`. Der Server liegt als gemeinsame Testhilfe in
`tests/TestHttpServer.h` und wird auch vom Cutover-WebDAV-Test verwendet.

Geprüfte Methoden und Antworten:

- `MKCOL`: 201, 405 (bereits vorhanden). 409 (übergeordneter Ordner fehlt)
  ist im Testserver abgebildet, wird vom Adapter aber nicht ausgelöst, weil er
  die Elternordner zuerst anlegt.
- `PROPFIND` mit `Depth: 1`: 207 mit Verzeichnis selbst, Dateien und
  Unterverzeichnissen; 404 für einen fehlenden Änderungsordner; 500; 401;
  fehlerhafte XML-Antwort.
- `PUT`: 201, 204 (direkter WebDAV-Vertragstest), 503, sowie ein bestätigter
  PUT ohne tatsächlich gespeicherte Datei (Rückleseprüfung schlägt fehl).
- `GET`: 200, 404, 500; veränderter Ciphertext wird kryptografisch abgelehnt.
- URL-kodierte Pfade mit Leerzeichen in Ordnern und Dateinamen werden über
  `WebDavFolder` korrekt gelesen und geschrieben.

Geprüfte V9-Fälle:

- Zwei-Geräte-Roundtrip und Konvergenz von Daten, Feldzeiten, Historien,
  Origins/Sequenzen und Geräteidentitäten.
- Kryptografische Prüfung des gespeicherten Payloads und Übereinstimmung des
  Content-Hash im Dateinamen.
- Zwei wiederholte Sync-Runden mit neuen Worker- und WebDavFolder-Objekten:
  keine neuen PUTs, keine erneute Anwendung, gleiche Dateizahl.
- Fehlende Datei nach sichtbarem PROPFIND-Eintrag, GET-500, PROPFIND-500,
  401, fehlerhaftes XML, manipulierte Bytes und manipulierter Dateiname.
- Verspätete Sichtbarkeit, unterbrochener/unbestätigter Upload mit späterer
  Wiederholung, fremde Gruppe bei gleichem Schlüssel und Same-Seq-Konflikt
  vor jeder Anwendung.

Testergebnisse am 10.12.2026:

- `tst_v9_webdav`: 9 bestanden (7 Testfälle plus `initTestCase`/`cleanupTestCase`).
- `tst_core`: 130 bestanden, 0 fehlgeschlagen (fünf neue
  Baseline-Initialisierungstests).
- `tst_metronome`: 8 bestanden, 0 fehlgeschlagen.
- Gezielter CTest `core`, `metronome`, `cutover`, `webdav_cutover`,
  `v9_webdav`: 5/5 bestanden.
- `tst_webdav_cutover`: 26 bestanden, 0 fehlgeschlagen (nach Auslagerung der
  gemeinsamen Testhilfe).
- Vollständiger CTest: 11/11 bestanden, 0 fehlgeschlagen (1194,25 s);
  `ui_test_phone` 591,27 s, `ui_test_wide` 594,24 s.

### Testnachweise je Baustein

Die Zähler sind kumulativ; die vollständigen CTest-Läufe hatten zunächst 10, ab
dem HTTP-Test 11 Einträge. Die Protokolle liegen nur als lokale, nicht versionierte Prüfprotokolle vor,
sind nicht versioniert und wurden nicht als dauerhafte Testressource gesichert.
Die Zuordnung folgt Commit-Zeitfenstern und der Testreihenfolge; die Logs sind
keine signierten Commit-Artefakte.

| Commit-/Phase | Baustein | Beleg |
| --- | --- | --- |
| `7c84f97`, `56c4dca`, `d3517bf` | History Gate | `tst_core` 75/75; CTest 10/10 (1202,44 s) |
| `39055a1`, `9751ca3` | Context Provider | `tst_core` 81/81; CTest 10/10 (1194,95 s) |
| `af36441`, `6419058` | Receive Service | `tst_core` 85/85; CTest 10/10 (1195,32 s) |
| `93a162f`, `4d43be9` | Batch Envelope Codec | `tst_core` 92/92; CTest 10/10 (1205,14 s) |
| `4193390`, `9972678` | Batch Transport Payload | `tst_core` 99/99; CTest 10/10 (1190,39 s) |
| `1d8e990`, `d9c6928` | Batch File Adapter | `tst_core` 106/106; CTest 10/10 (1190,59 s) |
| `c060cc2`, `5e10520` | Sync Worker | `tst_core` 114/114; CTest 10/10 (1190,23 s) |
| `cda1507`, `1ff28ec`, `8e68ac7` | Sequenzlücke + HTTP/WebDAV | `tst_core` 115/115; `tst_v9_webdav` 9/9; `tst_webdav_cutover` 26/26; CTest 11/11 (1190,70 s) |
| `db3b2c8`, `28f4a27` | V8-Migrationsarchiv | `tst_core` 123/123; gezielter CTest 4/4; CTest 11/11 (1199,56 s) |
| `8779271`, `fffb37d` | Nachbesserung: private Ziele, Restore-Nachweis, stummes Metronom | `tst_core` 125/125; `tst_metronome` 8/8; gezielter CTest 5/5; CTest 11/11 (1201,89 s) |
| `ea243cb` | V9-Baseline-Initialisierung | `tst_core` 130/130; gezielter CTest 5/5; CTest 11/11 (1194,25 s) |
| `b308222`, `fd0c687` | Harter V8-Sync-Riegel | `tst_core` 131/131; gezielter CTest 6/6; CTest 11/11 (1193,18 s) |
| `6429d8a`, `02925d3` | Altgeräte-Grenze | `tst_core` 133/133; CTest 11/11 (1193,09 s) |

Die Test-Commits enthalten bewusst nicht implementierte Stubs; die exakten
Rot-Läufe der einzelnen Bausteine wurden überwiegend nicht als Log gesichert.
Ein konkreter Rotfall ist belegt: Am 10.12.2026 um 14:27:32 akzeptierte der
Datei-Adapter eine Datei unter einer falschen Origin; der Test
`v9FileAdapterRejectsManipulatedFileNameAndContent` schlug fehl. Nach der
Korrektur der Origin-Prüfung bestanden `tst-file3-…` und der vollständige
`tst_core` um 14:28. Der Lückentest wurde zusammen mit der Korrektur eingeführt;
gegen den alten Stand war er wegen des damals fehlenden Enums
`Reason::SequenceGap` nicht unverändert kompilierbar.

### Reale Nextcloud-Prüfung

Der reale Prüfstand ist im lokalen Bericht 2e.3e und in der Architekturdatei
dokumentiert; die Rohausgaben sind nicht versioniert.

- Reale sequenzielle Schreibversuche auf einer lokalen Nextcloud 35.0.3
  schrieben P0 (`prepared`, 337 Byte) und P1 (`committed`, 338 Byte) in
  derselben Sekunde. Der ausgelieferte ETag blieb trotz Inhaltsänderung gleich.
- Ursache ist die ETag-Wiederverwendung des Nextcloud-Scanners bei gleicher
  sekundengenauer `storage_mtime`, nicht die gzip-Repräsentation.
- `Accept-Encoding: identity` lieferte den kanonischen 34-stelligen ETag; der
  Qt-Standard mit gzip lieferte 39 Zeichen mit `-gzip`. Der Adapter sendet
  seither identity und lehnt unerwartete Content-Encodings sowie `-gzip`-ETags
  fail-closed ab.
- Sabre prüft `If-Match` und `If-None-Match` vor der Methode; die spätere
  Schreibsperre validiert die Precondition nicht erneut. Ein atomares CAS ist
  damit auf diesem Stack nicht belegt. Parallele reale Schreibzugriffe wurden
  nicht getestet und bleiben gesperrt.
- Die sequenziellen Schreibzugriffe A–D wurden nach der identity-Korrektur
  nicht erneut ausgeführt. Es gibt keinen realen V9-Nextcloud- oder
  V9-WLAN-Nachweis; die V9-HTTP-Tests laufen ausschließlich gegen
  `127.0.0.1`.

## Lokale, nicht versionierte Vorarbeiten (10.12.2026)

Die folgenden Untersuchungen liegen nur als lokale, nicht versionierte
Arbeitsstände vor. Sie sind synthetisch, nicht Teil des Repositories und keine
versionierten Tests. Sie
dürfen nicht als implementiertes oder freigegebenes Verhalten gelesen werden.

- **Baseline-Drill:** Eine V8-Datenbank wurde kompaktiert, ihr Change-Log in
  eine separate `v8_change_archive`-Tabelle kopiert, die aktive Historie geleert,
  geschlossene Origins und ein Baseline-Hash gespeichert und eine neue
  Geräte-Origin vergeben. Neue V9-Änderungen begannen bei Sequenz 1/Schema 9;
  der V8-Archivbestand blieb erhalten. Zwei Geräte von derselben Baseline
  konvergierten. Ein naives Ersetzen einer abweichenden V8-Sicherung verlor
  deren zusätzliche Änderung; ein kontrollierter Join mit einer neuen
  V9-Änderung erhielt sie. Ein späteres V8-`FolderSync`-Ereignis konnte den
  V9-Wert trotz vorhandenem Gate noch überschreiben, weil `FolderSync` den
  V9-Gate-Pfad nicht benutzt. Das belegt den fehlenden harten Sync-Riegel.
- **FolderSync-/RemoteMax-Drill:** Zwei verschiedene V8-Payloads für dieselbe
  `(origin, seq)` führten zu divergenten lokalen Werten; `remoteMax` und
  Batch-Grenzen übersprangen spätere oder sparse Änderungen. Das stützt die
  V9-Entscheidung, tatsächliche Logzeilen zu sammeln, Same-Seq vorher zu prüfen
  und kein `remoteMax` zu verwenden.
- **Concurrency-/Crash-Drill:** Gleichzeitige `Store::applyRemote()`-Aufrufe
  konnten in SQLite-Busy-Fehler laufen; ein Retry war möglich. Ein harter
  Prozessabbruch hinterließ eine WAL, die Datenbank öffnete danach mit
  `PRAGMA integrity_check = ok`. Unterschiedliche Same-Seq-Payloads wurden
  nicht als Konflikt erkannt; eine Seite konnte fehlschlagen, die andere
  anwenden. Das ist ein V8-Grenzfall, kein V9-Nachweis.
- **Archiv-/Backup-Drill:** V8-Backup, Kompaktierung und Wiederherstellung
  ergaben logisch gleiche Tabellen; unterbrochene oder beschädigte Backups
  wurden abgelehnt. Synthetisch, nicht versioniert.
- **A4-Gruppenmodell:** Das lokale Python-Modell zeigte für drei Geräte in E1
  Konvergenz, für E1/E2 eine Gruppentrennung, für `MIGRATING` eine Blockade
  beider Transporte und für eine wiederhergestellte Sicherung keine
  automatische Gruppenaufnahme. Es ist nur ein Modell; es gibt keine
  C++-Implementierung und keinen Test.

## Wissens- und Prüflücken

- Vor der Kontextkomprimierung war der Stand 2e.3f.9–12 nicht in einer eigenen
  Wissensdatei gesichert; die Architekturdatei enthielt nur Teilaspekte. Die
  Rekonstruktion stützt sich auf Git, lokale Logs und Gesprächszusammenfassung.
  Ein vollständiger Verlust einzelner Zwischenentscheidungen ist nicht
  auszuschließen.
- Die meisten exakten Rot-Läufe der V9-Bausteine fehlen als Log. Die
  Test-vor-Implementierung-Struktur und Stub-Kommentare sind vorhanden, aber
  kein vollständiger TDD-Nachweis für jeden Baustein.
- Die Zeitmessung für 2e.3f.12 begann mit einer Näherung; 2e.3f.13 wurde exakt
  erfasst. Nach der Komprimierung wurde die Zeiterfassung für 2e.3f.13
  weitergeführt (Start 15:24:13, Ende 15:59:57).
- Es fehlen reale V9-Nextcloud-, V9-WLAN-, Plattform-, Geräte-, Parallel- und
  Langzeit-Belastungstests. Die Baseline-/A4-Erkenntnisse sind Prototypen.

## Verbleibende Grenzen

- Ein gewöhnliches WebDAV-PUT ist kein atomisches Create-only. Zufällige
  Upload-ID, Content-Hash und Rückleseprüfung verhindern keine spätere
  Überschreibung durch einen anderen Prozess.
- PROPFIND kann unvollständig oder vorübergehend veraltet sein; ein
  PROPFIND-404 auf den Änderungsordner wird derzeit als leer behandelt.
- Ein erfolgreicher Lauf beweist nur die Verarbeitung der sichtbaren Dateien,
  nicht die Veröffentlichung aller Offline-Geräte.
- Empfangsprüfung und lokale Anwendung sind keine gemeinsame
  prozessübergreifende Transaktion. Eine atomare beziehungsweise serialisierte
  Konfliktsicherung bei parallelen Schreibern bleibt offen.
- A4-Gruppenbeitritt, persistentes Migrations-Gate und eine geprüfte
  gemeinsame V8-Ausgangsbasis fehlen weiterhin. Die vollständige
  V8-Sicherung/Wiederherstellung ist als Core-Baustein vorhanden, aber noch
  nicht produktiv verdrahtet und nicht unabhängig geprüft.
- Echte Nextcloud-/WLAN-Integration, serverseitige Unveränderlichkeit und
  Langzeit-Belastungstests fehlen weiterhin.

## Historische Reihenfolge des V9-Testpfads (nicht mehr verbindlich)

Diese Reihenfolge galt für den geschützten V8→V9-Cutover-Testpfad bis
10.12.2026. Sie ist durch die Architekturentscheidung vom 11.12.2026 **als
produktiver Entwicklungsweg ersetzt**. Verbindlich sind jetzt M1–M4 aus
[Additive, epochfähige Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md).
Die folgenden Punkte bleiben als Test-/Zukunftspfad dokumentiert. Vor jeder
Veränderung oder Neuinitialisierung historischer Datenbestände muss deren
vollständige Wiederherstellbarkeit nachgewiesen sein.

1. **2e.3f.14 – V8MigrationArchive:** vollständiges verschlüsseltes
   V8-Migrationsarchiv je Gerät mit geprüfter Wiederherstellung. Am
   10.12.2026 implementiert und synthetisch geprüft; produktive Verdrahtung und
   unabhängige Prüfung stehen noch aus. Details:
   [V8-Migrationsarchiv](qupil2-v8-migrationsarchiv.md).
2. **2e.3f.15 – frische V9-Origins:** am 10.12.2026 für die geschützte
   Testkopie implementiert und synthetisch geprüft. Details:
   [Geschützte V9-Baseline-Initialisierung](qupil2-v9-baseline-initializer.md).
   Offen bleiben produktive Aktivierung, geräteübergreifende
   Baseline-Authentifizierung und Gerätetests.
3. **Harter V8-Sync-Riegel:** am 10.12.2026 als lokale
   `LegacySyncGuard`-Prüfung vor `FolderSync` und `WifiSync` umgesetzt und
   synthetisch getestet. Details:
   [Harter V8-Sync-Riegel](qupil2-v8-sync-riegel.md).
4. **Altgeräte-Grenze:** am 10.12.2026 als lokaler Freigabevertrag
   `V9OldDeviceBoundary` und als `unlock`-/`startOver`-Riegel umgesetzt und
   synthetisch getestet. Details:
   [Altgeräte-Grenze](qupil2-altgeraete-grenze.md). Der externe
   Nextcloud-Passwortwiderruf und die geräteübergreifende Freigabe bleiben
   offen.

### V8MigrationArchive – implementiert, nicht produktiv

Der Core-Baustein ist vorhanden. Er erstellt je Gerät ein vollständiges,
verschlüsseltes V8-Archiv, prüft es unabhängig und stellt es in eine neue
Testdatei wieder her, ohne die Geräteidentität zu ändern. `create()` führt vor
der Erfolgsmeldung zusätzlich einen tatsächlichen Wiederherstellungsnachweis
im privaten Arbeitsbereich aus; `verify()` allein belegt nur die
kryptografische Archivintegrität. Die Wiederherstellbarkeit ist damit
synthetisch nachgewiesen. Es gibt weiterhin keine produktive
UI-/Aktivierungsintegration, keine unabhängige Prüfung, keine Gerätetests und
keinen Nachweis der Crash-Durabilität. **Aktivierungsvertrag:** Jedes
Gerätearchiv muss vor dem produktiven Übergang einen erfolgreichen
`restoreVerified`-Nachweis besitzen und außerhalb des gefährdeten Geräts
verfügbar und überprüfbar sein. Das Format und die Grenzen stehen im
Themendokument.

Im historischen Cutover-Testpfad bleiben die V9-Origins und der harte
V8-Sync-Riegel spätere Schritte. Für die verbindliche produktive Architektur
sind sie nicht der Weg; dort gelten additive Erweiterungen, Feature-Gates und
Epochs. Das V8-Migrationsarchiv kann als automatische Sicherung/Rollback
genutzt werden, ist aber keine alleinige Freigabegrundlage.
