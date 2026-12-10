# Qupil 2 – V9-Synchronisation: Bausteine, Sequenzschutz und HTTP-Teststand

Stand: 10.12.2026, Branch `feature/entwicklung`. Dieser Stand ist ausschließlich
ein geschützter Testpfad. `Schema::Version` bleibt 8; es gibt keine produktive
V9-Aktivierung, keine echte Migration und keinen aktiven `Qupil-Sync2`-Bereich.
`Qupil-Sync2` bleibt deaktiviert.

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
Schema-Herkunft `-1` mit `UnexpectedSchema`. Die künftige V9-Aktivierung muss
deshalb ausdrücklich frische aktive Origins vergeben oder die alte lokale
V8-Historie aus dem aktiven `change_log` archivieren/entfernen. Dieser
Aktivierungsvertrag ist noch nicht implementiert und bleibt eine
Freigabevoraussetzung.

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
- `tst_core`: 115 bestanden, 0 fehlgeschlagen.
- Gezielter CTest `core`, `cutover`, `webdav_cutover`, `v9_webdav`: 4/4 bestanden.
- `tst_webdav_cutover`: 26 bestanden, 0 fehlgeschlagen (nach Auslagerung der
  gemeinsamen Testhilfe).
- Vollständiger CTest: 11/11 bestanden, 0 fehlgeschlagen (1190,70 s);
  `ui_test_phone` 590,38 s, `ui_test_wide` 593,12 s.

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
- A4-Gruppenbeitritt, persistentes Migrations-Gate, geprüfte gemeinsame
  V8-Ausgangsbasis, vollständige V8-Sicherung/Wiederherstellung, echte
  Nextcloud-/WLAN-Integration, serverseitige Unveränderlichkeit und
  Langzeit-Belastungstests fehlen weiterhin.

## Nächster konkreter Schritt

**Aktive V9-Origins beim Cutover initialisieren und testen.** Dabei muss
festgelegt und umgesetzt werden, ob nach der Migration frische aktive Origins
vergeben werden oder die alte lokale V8-`change_log` vor der V9-Aktivierung
archiviert wird. Der Test muss einen migrierten Bestand mit kontinuierlicher
neuer V9-Historie, unverändertem V8-Archiv und einem Worker-Lauf ohne
`SequenceGap` abdecken.
