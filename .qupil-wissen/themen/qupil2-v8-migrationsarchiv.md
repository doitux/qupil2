# Qupil 2 – V8-Migrationsarchiv: Format, Wiederherstellung und Grenzen

Stand: 10.12.2026, Branch `feature/entwicklung`. Der Baustein ist ein
geschützter Core-Testpfad. `Schema::Version` bleibt 8, die produktive V9-
Migration bleibt gesperrt, `Qupil-Sync2` bleibt deaktiviert. Es gibt keine UI,
keine produktive Wiederherstellungsaktivierung und keine echte Migration.
Alle Tests verwenden ausschließlich synthetische Daten.

## Zweck

`V8MigrationArchive` erstellt je Gerät ein vollständiges, verschlüsseltes
Archiv der V8-Datenbank, prüft ein vorhandenes Archiv unabhängig und stellt es
in eine neue, separate SQLite-Testdatei wieder her. Die Wiederherstellung
behält die ursprüngliche Geräte-ID, alle Origins und die vollständige Historie.
Sie führt kein `TakeOver`, keine neue Geräte-ID, keine Gruppenaufnahme und
keinen Synchronisierungslauf aus.

Der Baustein ist noch nicht produktiv verdrahtet. Vor einem späteren
produktiven Übergang muss zusätzlich die überprüfbare Verfügbarkeit der
Archive außerhalb des gefährdeten Geräts sichergestellt werden.

## Schnittstelle

`src/core/V8MigrationArchive.h`:

- `create(Database &, directory, key, CreateOptions = {})`
  - nur für eine geöffnete Datenbank mit Schema 8,
  - erzeugt eine neue Datei exklusiv mit `QIODevice::NewOnly`,
  - meldet Erfolg erst nach Schließen, erneutem Öffnen und vollständiger
    Verifikation.
- `verify(archivePath, key)`
  - liest Header und alle Blöcke, prüft Dateilänge und Gesamt-SHA-256,
  - benötigt keinen Schreibzugriff und keine SQLite-Öffnung.
- `restore(archivePath, key, targetPath)`
  - schreibt ausschließlich in eine noch nicht vorhandene neue Datei,
  - prüft den entschlüsselten Inhalt und die wiederhergestellte SQLite-Datei
    read-only,
  - entfernt eine unvollständige Zieldatei bei einem Fehler.
- `fileName(createdUtc, archiveId)` und `reasonText(reason)`.
- Ein expliziter 32-Byte-Schlüssel wird übergeben; es gibt keinen eingebauten
  Schlüssel und keine Passwortverwaltung. Der Schlüssel wird nicht gespeichert.

`CreateOptions.archiveId` und `CreateOptions.createdUtc` sind für Tests und
kontrollierte Werkzeuge gedacht. Ohne Angabe werden eine zufällige 16-Byte-ID
und die aktuelle UTC-Zeit verwendet.

## Dateiname und äußere Form

Dateiname:

```text
v8m-<UTC-Zeitstempel>-<32 Hex-Zeichen Archiv-ID>.qv8a
```

Beispielformat: `v8m-20261210T120000Z-0123456789abcdef0123456789abcdef.qv8a`.
Die Geräte-ID steht nicht im Dateinamen.

Äußere, unverschlüsselte Struktur (Big-Endian, kanonisch):

| Feld | Größe |
| --- | --- |
| Magic `QV8A` | 4 Byte |
| Formatversion `1` | 1 Byte |
| Headerlayout `1` | 1 Byte |
| reserviert `0` | 2 Byte |
| Länge des versiegelten Headers | 4 Byte |
| versiegelter Header | 40 Byte + Klartext-Header |
| Datenblöcke | je 40 Byte + Blockklartext |

Es gibt keine Längenpräfixe pro Datenblock. Die erwartete Blocklänge ergibt
sich ausschließlich aus dem authentifizierten Header. Dadurch werden
zusätzliche, fehlende oder vertauschte Blöcke über die exakte Dateilänge und
die AEAD-Zusatzdaten abgelehnt.

## Klartext-Header (verschlüsselt und authentifiziert)

Der Header ist mit `Crypto::seal()` (XChaCha20-Poly1305) versiegelt. Seine
Zusatzdaten sind `qupil-v8m-archive-header-v1` plus die exakten 12 Byte des
äußeren Präfixes.

Kanonischer Klartext:

| Feld | Größe |
| --- | --- |
| Magic `Q8MH` | 4 Byte |
| Headerlayout `1` | 1 Byte |
| Schema `8` | 1 Byte |
| Sync-Format `2` | 1 Byte |
| reserviert `0` | 1 Byte |
| Archiv-ID (16 Zufallsbytes) | 16 Byte |
| Erstellungszeit (Millisekunden seit Epoche, UTC) | 8 Byte |
| Blockgröße (1 MiB) | 4 Byte |
| Blockanzahl | 4 Byte |
| Länge der ursprünglichen SQLite-Kopie | 8 Byte |
| SHA-256 der ursprünglichen SQLite-Kopie | 32 Byte |
| Länge der Geräte-ID | 2 Byte |
| Geräte-ID (UTF-8) | 1–256 Byte |

Die Klartextlänge des Headers ist auf 64 KiB begrenzt; der versiegelte Header
damit auf 64 KiB + 40 Byte. Die Gesamtdatei ist auf 8 GiB begrenzt. Alle
untrusted Längen werden vor einer Speicherallokation geprüft.

## Blockverschlüsselung

Jeder Datenblock enthält höchstens 1 MiB Klartext. Die Zusatzdaten binden:

```text
qupil-v8m-archive-block-v1
+ Archiv-ID (16 Byte)
+ SHA-256 des Klartext-Headers (32 Byte)
+ Blockindex (4 Byte)
+ erwartete Klartextlänge (4 Byte)
+ Gesamtlänge der ursprünglichen Kopie (8 Byte)
```

Damit sind Headerkontext, Blockposition und erwartete Länge kryptografisch
gebunden. Ein falscher Schlüssel, ein manipulierter Header, ein vertauschter
Block, ein fehlender Block und zusätzliche Daten werden kontrolliert
abgelehnt. `Crypto::seal()` verwendet für jeden Block einen neuen
24-Byte-Nonce; die vorhandene Monocypher-/`Crypto`-Schicht wird
wiederverwendet. Es wurde keine neue Kryptografiebibliothek eingeführt.

## Vollständige V8-Sicherung

`create()` verwendet `Database::backupTo()` mit `VACUUM INTO` ausschließlich
auf einem eindeutig zugeordneten Pfad in einem privaten `QTemporaryDir`.
Vorhandene Sicherungen werden nicht als Ziel verwendet; `backupTo()` kann
seinen Zielpfad löschen, deshalb ist der Pfad eigens dafür reserviert.

Die logische Sicherung enthält alle Tabellen und Datensätze, Tombstones, das
vollständige `change_log`, `field_clock`, `origin`, `meta`, zusätzliche
unbekannte Tabellen sowie bereits bestätigte WAL-Änderungen. Es gibt keine
Historienkompaktierung und keine Datenbereinigung. `VACUUM INTO` liefert eine
konsistente logische Momentaufnahme, keine bitgenaue Originaldatei.

Belegt durch Tests:

- Hauptdatei und WAL der Quelldatenbank bleiben vor und nach der Archivierung
  bytegleich; die logische Datenbank ist unverändert.
- Eine Änderung, die nur im WAL steht, ist im Archiv und nach der
  Wiederherstellung vorhanden.
- Zusätzliche Tabellen, leere gültige Tabellen und unbekannte
  zurückgehaltene Änderungen bleiben erhalten.

## Wiederherstellung und Verifikation

`restore()` schreibt in eine neue Datei mit `QIODevice::NewOnly` und setzt
deren Rechte auf Eigentümer lesen/schreiben. Ein vorhandenes Ziel oder ein
vorhandenes SQLite-Seitenfile wird nie überschrieben. Nach dem Schreiben:

1. vollständige Länge und SHA-256 der Zieldatei prüfen,
2. Datei read-only öffnen und `PRAGMA integrity_check` ausführen,
3. erforderliche Tabellen und die exakten V8-Spalten (Name und Typ) prüfen;
   zusätzliche unbekannte Tabellen bleiben erlaubt,
4. `meta.schema_version = 8` und die ursprüngliche `device_id` prüfen,
5. V9-Aktivierungsmetadaten (`v9_*`) und V9-Spalten ablehnen,
6. Hauptdatei erneut hashen, um eine Veränderung durch die read-only Prüfung
   auszuschließen.

`create()` archiviert eine V8-Datenbank mit `v9_*`-Metadaten nicht, damit kein
scheinbar gültiges, aber nicht wiederherstellbares Archiv entsteht.

Die Wiederherstellung kopiert die Geräte-ID und alle Origins unverändert. Sie
ruft weder `resetDeviceId()` noch `TakeOver` auf und schreibt keine
`ask_before_joining`-/`restored_from`-Metadaten. Eine spätere produktive
Wiederherstellung mit neuer Identität und ausdrücklicher Wiederaufnahme der
Synchronisierung bleibt ein separater Schritt.

## Fehler- und Manipulationsverhalten

Kontrolliert abgelehnt werden unter anderem:

- falscher Schlüssel oder beschädigter Header,
- manipulierte, vertauschte, fehlende oder überzählige Blöcke,
- abgeschnittene Archive und zusätzliche Bytes,
- falsche Headerlängen, Blockgrößen, Blockanzahlen, Geräte-ID-Längen und
  Gesamtlängen,
- eine Datei, die zwar entschlüsselbar ist, aber keine gültige V8-SQLite-
  Datenbank enthält.

Ein fehlgeschlagenes `create()` entfernt die von ihm neu angelegte
Archivdatei, soweit dies zuverlässig möglich ist. Ein fehlgeschlagenes
`restore()` entfernt die neu angelegte Zieldatei und deren Seitenfiles,
soweit dies zuverlässig möglich ist. Ein Prozessabbruch kann dennoch eine
unvollständige Datei hinterlassen; diese wird nie als erfolgreich gemeldet und
`verify()` lehnt sie ab.

## Grenzen und offene Anforderungen

- Keine `fsync`- oder Stromausfall-Garantie; die Datei wird geflusht und
  zurückgelesen, aber nicht als crash-durabel behauptet.
- Temporäre Klartext-SQLite-Kopien liegen in einem privaten temporären
  Verzeichnis und werden nach Möglichkeit entfernt. Bei einem Prozessabbruch
  können Klartextreste zurückbleiben. Ein sicheres physisches Löschen auf SSDs
  oder Copy-on-Write-Dateisystemen wird nicht garantiert.
- Die anfängliche Obergrenze von 8 GiB gilt für die Archivdatei; die
  ursprüngliche Kopie muss wegen des Block- und Header-Overheads etwas kleiner
  sein.
- Der Baustein ist noch nicht unabhängig geprüft, nicht produktiv verdrahtet
  und nicht auf Android/iOS oder echten Geräten getestet. Die lokalen Tests
  laufen mit Qt 6.8.3 und `QT_QPA_PLATFORM=offscreen` auf Linux.
- Eine produktive Migration muss weiterhin verhindern, dass während des
  Übergangs neue Änderungen unbemerkt entstehen. Eine umfassende Sperr- oder
  Übergangsarchitektur ist nicht Teil dieses Schritts.
- Vor dem produktiven Übergang müssen die Archive nachweislich außerhalb des
  gefährdeten Geräts verfügbar und überprüfbar sein. Eine Sicherung von Gerät A
  ersetzt niemals die Sicherung von Gerät B; abweichende Offline-Bestände
  dürfen nicht stillschweigend verworfen werden.
- Eine geräteübergreifende Migration ist nicht implementiert. Jedes Archiv
  bleibt einer Geräte-Datenbank zugeordnet.
- `Qupil-Sync2`, V9-Origins und der harte V8-Sync-Riegel bleiben unverändert
  gesperrt bzw. spätere Schritte.

## Testzuordnung A–K

| Test | Inhalt |
| --- | --- |
| A | Vollständige V8-Datenbank mit allen fachlichen Tabellen sichern, wiederherstellen und logisch vergleichen. |
| B | Tombstone, historische Änderungen und alte Origin sichern und wiederherstellen. |
| C | Unbekannte Entität und unbekanntes Feld bleiben im `change_log` erhalten. |
| D | Nur im WAL bestätigte Änderung ist im Archiv und nach der Wiederherstellung vorhanden. |
| E | Zwei Archive desselben Geräts; das erste bleibt bytegleich. Zusätzlich zwei Geräte A/B. |
| F | Vorhandener Archivname und vorhandenes Wiederherstellungsziel werden nie überschrieben; Seitenfile-Ziel wird abgelehnt. |
| G | Falscher Schlüssel wird bei `verify` und `restore` abgelehnt; falsche Schlüssellänge bei `create`. |
| H | Manipulierter Header/Block, vertauschte/fehlende/überzählige Blöcke, Kürzung, Zusatzdaten, ungültige Headerlängen und falsche Prüfsumme werden abgelehnt. |
| I | Simulierter Schreibfehler (Test-Schreiblimit) und nicht schreibbares Verzeichnis werden kontrolliert behandelt; unvollständige Ziele werden entfernt. |
| J | Hauptdatei und WAL der Quelle bleiben bytegleich; logischer Snapshot unverändert; keine TakeOver-/V9-Metadaten. |
| K | Bestehende Core-, Cutover-, WebDAV- und V9-Regressionstests bleiben erhalten. |

Zusätzlich geprüft: leere gültige Tabellen, zusätzliche unbekannte
SQLite-Tabellen, ungültige Geräte-ID-Länge, V9-Datenbank als Quelle,
read-only SQLite-Prüfung ohne Veränderung der Zieldatei und fehlende
Freigabe einer unvollständigen Datenbank.

## Nachweise vom 10.12.2026

- `tst_core`: 123 bestanden, 0 fehlgeschlagen (vorher 115; acht neue
  Archivtests).
- Gezielter CTest `core`, `cutover`, `webdav_cutover`, `v9_webdav`: 4/4
  bestanden.
- Vollständiger CTest: 11/11 bestanden, 0 fehlgeschlagen (1199,56 s);
  `ui_test_phone` 593,32 s, `ui_test_wide` 596,93 s.
- Der Test-vor-Implementierung-Stand ist als lokaler Commit `db3b2c8`
  gesichert; die Tests scheiterten vor der Implementierung am Stub. Der
  implementierte Stand ist Commit `28f4a27`.
