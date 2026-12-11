# Qupil 2 – V8-Migrationsarchiv: Format, Wiederherstellung und Grenzen

Stand: 10.12.2026, Branch `feature/entwicklung`. Der Baustein ist ein
geschützter Core-Testpfad. `Schema::Version` bleibt 8, die produktive V9-
Migration bleibt gesperrt, `Qupil-Sync2` bleibt deaktiviert. Es gibt keine UI,
keine produktive Wiederherstellungsaktivierung und keine echte Migration.
Alle Tests verwenden ausschließlich synthetische Daten.

**Aktuelle Einordnung (11.12.2026):** Das `V8MigrationArchive` ist für die
verbindliche additive Epoch-Architektur als **automatische lokale
Sicherung/Rollback** weiterhin nutzbar. Es ist aber keine alleinige
Freigabegrundlage und kein Nachweis einer gemeinsamen Geräte-Baseline.
Verbindliche Quelle:
[Additive, epochfähige Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md).
Die produktive Verdrahtung, die unabhängige Prüfung und die Verfügbarkeit
außerhalb des Geräts bleiben offen. M2 nutzt das Archiv im geschützten
Migrationsablauf `V9Migration`; Details:
[M2: V9-Integration und Migration](qupil2-m2-v9-migration.md).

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
  - öffnet das fertige Archiv erneut, stellt es in eine neue SQLite-Datei im
    privaten Arbeitsbereich wieder her und führt dort die vollständigen
    Read-only-Prüfungen aus,
  - meldet Erfolg erst nach diesem tatsächlichen Wiederherstellungsnachweis.
- `verify(archivePath, key)`
  - liest Header und alle Blöcke, prüft Dateilänge und Gesamt-SHA-256,
  - benötigt keinen Schreibzugriff und keine SQLite-Öffnung,
  - setzt `archiveVerified = true`, aber ausdrücklich **nicht**
    `restoreVerified`.
- `restore(archivePath, key, targetPath)`
  - schreibt ausschließlich in eine noch nicht vorhandene neue Datei,
  - prüft den entschlüsselten Inhalt und die wiederhergestellte SQLite-Datei
    read-only,
  - setzt `archiveVerified` und `restoreVerified`,
  - entfernt bei einem Fehler nur die von ihm neu angelegte Hauptdatei;
    fremde SQLite-Seitendateien bleiben unangetastet.
- `fileName(createdUtc, archiveId)` und `reasonText(reason)`.
- Ein expliziter 32-Byte-Schlüssel wird übergeben; es gibt keinen eingebauten
  Schlüssel und keine Passwortverwaltung. Der Schlüssel wird nicht gespeichert.

`Result::archiveVerified` und `Result::restoreVerified` unterscheiden damit
drei Stufen: authentifiziertes Archiv, gültige SQLite-Datei und tatsächlich
erfolgreich wiederhergestellte Datenbank. `create()` und `restore()` setzen
beide Flags; `verify()` setzt nur `archiveVerified`.

`CreateOptions.archiveId`, `createdUtc` und `privateDirectory` sind für Tests
und kontrollierte Werkzeuge gedacht. Ohne Angabe werden eine zufällige
16-Byte-ID, die aktuelle UTC-Zeit und
`QStandardPaths::AppDataLocation` verwendet.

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

Der private Arbeitsbereich liegt standardmäßig unter
`QStandardPaths::AppDataLocation` (dort, wo auch `main.cpp` den Datenordner
erwartet) und nicht unter dem allgemeinen System-Temp-Verzeichnis. Ein
Aufrufer kann mit `CreateOptions.privateDirectory` den App-Datenordner
explizit setzen. Das zufällige Unterverzeichnis wird mit
Eigentümer-Rechten angelegt; auf Linux/Unix wird geprüft, dass keine
Gruppen-/Andere-Rechte gesetzt sind. Auf Windows, Android und iOS wird die
Plattform-Sandbox/ACL als Schutzgrenze verwendet; dort werden keine
unerprüften POSIX-Rechte-Garantien behauptet. Fehlgeschlagene Löschvorgänge
werden als `CleanupFailed` gemeldet; fremde Dateien im privaten Bereich werden
nicht automatisch entfernt.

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

`restore()` öffnet die neue Datei mit `QIODevice::NewOnly` und übergibt die
Rechte `QFileDevice::ReadOwner | QFileDevice::WriteOwner` bereits an
`QFile::open(mode, permissions)`. Die Klartextdatei entsteht damit auf
Unix-Systemen von Anfang an ohne Gruppen-/Andere-Rechte; ein nachträgliches
`setPermissions()` öffnet dieses Zeitfenster nicht mehr. Auf Windows,
Android und iOS gelten die jeweiligen Plattform-ACLs/Sandbox-Regeln; dort
wird keine ungeprüfte POSIX-Garantie behauptet.

Ein vorhandenes Ziel oder ein vorhandenes SQLite-Seitenfile wird nie
überschrieben. Der Abbruch entfernt ausschließlich die von `restore()` neu
angelegte Hauptdatei. Erscheint während der Wiederherstellung ein SQLite-
Seitenfile, das von einem anderen Prozess stammen kann, wird die
Wiederherstellung mit `CleanupFailed` beendet; das Seitenfile bleibt
unangetastet. Nach dem Schreiben:

1. vollständige Länge und SHA-256 der Zieldatei prüfen,
2. Datei read-only öffnen und `PRAGMA integrity_check` ausführen,
3. erforderliche Tabellen und die exakten V8-Spalten (Name und Typ) prüfen;
   zusätzliche unbekannte Tabellen bleiben erlaubt,
4. `meta.schema_version = 8` und die ursprüngliche `device_id` prüfen,
5. V9-Aktivierungsmetadaten (`v9_*`) und V9-Spalten ablehnen,
6. Hauptdatei erneut hashen, um eine Veränderung durch die read-only Prüfung
   auszuschließen.

`create()` archiviert eine V8-Datenbank mit `v9_*`-Metadaten nicht, damit kein
scheinbar gültiges, aber nicht wiederherstellbares Archiv entsteht. Es prüft
den erzeugten Archivstand nicht nur kryptografisch, sondern stellt ihn vor der
Erfolgsmeldung tatsächlich in eine temporäre SQLite-Datei im privaten
Arbeitsbereich wieder her und führt dort `PRAGMA integrity_check`, die
V8-Strukturprüfung und die Geräte-ID-Prüfung aus. Ein fehlerhafter oder nicht
wiederherstellbarer Datenbankstand wird daher nicht als vollständig geprüft
gemeldet.

**Aktivierungsvertrag:** Für den späteren produktiven Übergang genügt weder
ein erfolgreicher `verify()` noch das bloße Vorhandensein eines Archivs. Jedes
Gerätearchiv muss vor der Aktivierung einen erfolgreichen
`restoreVerified`-Nachweis besitzen und außerhalb des gefährdeten Geräts
verfügbar und überprüfbar sein. Der lokale `create()`-Nachweis dieses
Core-Schritts ist eine Voraussetzung, ersetzt aber nicht die spätere
gerätebezogene Freigabe und Aufbewahrung.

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
Archivdatei und seine privaten Arbeitsdateien, soweit dies zuverlässig möglich
ist. Ein fehlgeschlagenes `restore()` entfernt ausschließlich die von ihm neu
angelegte Hauptdatei; fremde oder zwischenzeitlich entstandene SQLite-
Seitendateien werden nicht gelöscht. Bleiben solche Dateien zurück oder
scheitert eine Löschung, wird `CleanupFailed` gemeldet. Ein Prozessabbruch kann
dennoch eine unvollständige Datei hinterlassen; diese wird nie als erfolgreich
gemeldet und `verify()` lehnt sie ab.

## Grenzen und offene Anforderungen

- Keine `fsync`- oder Stromausfall-Garantie; die Datei wird geflusht und
  zurückgelesen, aber nicht als crash-durabel behauptet.
- Temporäre Klartext-SQLite-Kopien liegen in einem privaten Unterverzeichnis
  des App-Datenbereichs und werden nach Möglichkeit entfernt. Bei einem
  Prozessabbruch können Klartextreste zurückbleiben. Ein sicheres physisches
  Löschen auf SSDs oder Copy-on-Write-Dateisystemen wird nicht garantiert.
- Die Eigentümer-Rechteprüfung ist auf Linux/Unix implementiert und getestet;
  Windows-, Android- und iOS-Berechtigungen wurden in diesem Lauf nicht
  geprüft. Dort gilt die Plattform-Sandbox/ACL als Schutzgrenze.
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
  gesperrt bzw. spätere Schritte des historischen Cutover-Testpfads. Sie sind
  nicht der produktive Epoch-Weg.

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

## Nachbesserung 10.12.2026

Die unabhängige Prüfung führte zu folgenden gezielten Änderungen:

- `restore()` öffnet die Zieldatei mit `QFile::open(mode, permissions)` und
  legt sie damit auf Unix von Anfang an mit Eigentümer-Rechten an. Ein
  Testhaken prüft die Rechte unmittelbar nach dem Öffnen, bevor weitere
  Schreibzugriffe erfolgen.
- `create()` meldet Erfolg erst nach einer tatsächlichen Wiederherstellung in
  eine temporäre SQLite-Datei im privaten Arbeitsbereich samt Read-only-
  Prüfungen. `archiveVerified` und `restoreVerified` unterscheiden
  Archivintegrität und Wiederherstellbarkeit.
- Der private Arbeitsbereich liegt standardmäßig im App-Datenbereich, nicht
  im allgemeinen System-Temp. Ein nicht nutzbarer privater Bereich führt zu
  `TempDirectoryFailed`; fremde Dateien im Bereich bleiben unangetastet.
- `abortRestore()` löscht nur die neu angelegte Hauptdatei. Fremde SQLite-
  Seitendateien werden nicht entfernt; ein solcher Fund führt zu
  `CleanupFailed`.
- Der funktionale UI-Metronomfall wird über die Test-Eigenschaft
  `Metronome.muted` stummgeschaltet; Zeitmessung und Beat-Zähler laufen
  weiter. Die separate Hintergrund-Metronomphase bleibt absichtlich
  unmuted, damit der reale iOS-Audiotest nicht abgeschwächt wird.
- Der neue Test `tst_metronome::mutedKeepsTimingButIsSilent` belegt stumme
  Samples bei weiterlaufender Beat-Logik; `tst_core` enthält die neuen
  Berechtigungs-, Sidecar- und Privatbereichstests.

## Nachweise vom 10.12.2026

- `tst_core`: 125 bestanden, 0 fehlgeschlagen (nach den Nachbesserungen;
  private Restore-Zieldatei, Sidecar-Schutz und privater Arbeitsbereich neu
  geprüft).
- `tst_metronome`: 8 bestanden, 0 fehlgeschlagen; der neue Fall
  `mutedKeepsTimingButIsSilent` prüft stumme Samples bei weiterlaufender
  Zeit-/Beat-Logik.
- Gezielter CTest `core`, `metronome`, `cutover`, `webdav_cutover`,
  `v9_webdav`: 5/5 bestanden.
- Vollständiger CTest: 11/11 bestanden, 0 fehlgeschlagen (1201,89 s);
  `ui_test_phone` 594,53 s, `ui_test_wide` 597,82 s.
- Der ursprüngliche Test-vor-Implementierung-Stand ist als `db3b2c8`
  gesichert; die Nachbesserungs-RED-Tests als `8779271`, der korrigierte Stand
  als `fffb37d`.
