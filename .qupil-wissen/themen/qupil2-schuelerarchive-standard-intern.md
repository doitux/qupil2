# Qupil 2 – Getrennte Standard- und Internarchive für Schüler

Stand: 11.12.2026, Branch `feature/entwicklung`, Schritt 1a.1. Der Schritt
läuft ausschließlich auf einer geschützten V9-Testkopie. `Schema::Version`
bleibt produktiv 8, es gibt keine produktive V9-Migration, `Qupil-Sync2` bleibt
deaktiviert. Alle Tests verwenden synthetische Daten.

**Aktuelle Einordnung (11.12.2026):** 1a.1 ist auf der V9-Testkopie
implementiert und synthetisch geprüft; die drei Commits (`8b13f79`, `c09520e`,
`9e93476`) sind lokal und noch nicht gepusht. Für die verbindliche additive
Epoch-Architektur fehlen weiterhin: V9-Felder in `Schema::addedFields()`/
`catch_up`, ein produktiver V9-Migrationspfad und die geräteübergreifende
Archivpaar-Revision/Hash. Das Dokument belegt daher **keine** produktive
V9-Aktivierung. Verbindliche Quelle:
[Additive, epochfähige Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md).

## Zweck

Neue Schülerarchive werden als zwei getrennte Fassungen gespeichert:

- `student_archive.content`: Standardfassung für den späteren PDF-Export,
  ohne ausdrücklich private Inhalte. Das ist keine Datenschutzgarantie.
- `student_archive.internal_content`: vollständige interne Fassung für die
  Lehrkraft.
- `student_archive.format_version`: `0` für alte Archive, `2` für die neue
  getrennte Fassung (`DocumentService::StudentArchiveFormatVersion`).

Alte Qupil-1.x-/Qupil-2.0-Archive werden nicht umgeschrieben und nicht
automatisch in neue Archive eingebettet.

## Technische Umsetzung

- `Schema::entityForVersion()`/`entitiesForVersion()` liefern die
  V9-Entity-Sicht mit `internal_content` und `format_version`; die bisherige
  V8-Sicht `Schema::entity()` bleibt unverändert.
- `Store` verwendet auf einer geöffneten V9-Datenbank diese V9-Sicht, damit
  beide Archivfelder über den normalen Schreib-, Änderungslog- und
  Empfangspfad verarbeitet werden. Auf V8 bleibt der bisherige Pfad aktiv.
- `DocumentService` hat einen gemeinsamen Generator mit drei Modi:
  `Legacy` (unverändertes V8-Verhalten), `Standard` und `Internal`. Die
  öffentlichen Methoden sind `studentArchiveHtmlStandard()`,
  `studentArchiveHtmlInternal()` und weiterhin `studentArchiveHtml()` für V8.
- `archiveStudent()` erzeugt auf V9 beide Fassungen und schreibt sie in einer
  äußeren Transaktion. Danach werden `content`, `internal_content` und
  `format_version` innerhalb der Transaktion zurückgelesen und verglichen;
  erst dann wird committet. Ein Fehler beim Schreiben oder Prüfen rollt beide
  Fassungen zurück.
- `archiveHtml()` zeigt für neue V9-Archive die interne Fassung; für alte
  Archive bleibt `content` die Anzeige.
- `archiveEntry()` exportiert für neue V9-Archive `content` (Standardfassung);
  alte Archive laufen weiter über den bisherigen Legacy-Pfad.
- Ein vorhandenes Altarchiv mit `format_version < 2` wird von
  `archiveStudent()` auf V9 nicht still überschrieben. Eine ausdrückliche
  Sicherung/Export-/Rearchivierungsführung bleibt Schritt 1a.

## Inhaltsregeln

Standardfassung:

- Name, Instrument, Unterrichtszeiträume und Mitgliedschaften,
- freie Unterrichtsnotizen, Werke, Aktivitäten und Vorspielteilnahmen,
- Aufgaben mit Titel, Hinweisen, Status und aktuellem Rückmeldestand.

Nicht in der Standardfassung:

- Adresse, E-Mail, Telefon/Mobilnummer, Geburtstag,
- Elternnamen/-telefon/-notizen und freie Schüler-/Elternnotizfelder,
- Leihinstrument-/Bibliotheksdaten,
- Vorbereitungstexte (`plan`),
- Schülerfragen und Gelesen-Status,
- vollständige Rückmeldungsdetails/Historie (nur die aktuelle Zusammenfassung).

Die interne Fassung enthält alles aus der Standardfassung und zusätzlich die
internen Kontakt-, Eltern-, Notiz-, Leih-/Bibliotheks-, Vorbereitungs-,
Fragen- und vollständigen Rückmeldungsdetails. Technische Kopplungsgeheimnisse
(Token, Schlüssel, Passwörter) werden nicht in das Archiv übernommen.

## Tests

`tests/tst_archive.cpp` prüft mit synthetischen Daten:

- Schüler nur mit Aufgaben und ohne Notizen: beide Fassungen vollständig,
- umfangreiche Historie mit vielen Notizen, Werken und Aktivitäten,
- Ausschluss aller privaten Marker aus der Standardfassung und vollständige
  interne Fassung,
- atomarer Rollback bei einem erzwungenen Schreibfehler: bestehendes Archiv
  bleibt unverändert, kein Change-Log-Zuwachs; auch ein neues Archiv hinterlässt
  keine halbe Zeile,
- altes V9-Archiv bleibt lesbar und wird nicht still überschrieben,
- V8-Pfad erzeugt weiterhin genau die bisherige einfache Archivfassung ohne
  V9-Spalten.

Nachweise am 11.12.2026:

- Rot-Checkpoint `8b13f79`: neue Testdatei/CMake ohne die neuen
  Dokumentmethoden, Compile-Rot belegt.
- `tst_archive`: 7/7 bestanden.
- `tst_core`: 133/133 bestanden.
- `tst_tasks`: 12/12 bestanden.
- `tst_notes`: bestanden.
- Gezielter CTest `languagemanager`, `core`, `metronome`, `cutover`,
  `webdav_cutover`, `v9_webdav`, `notes`, `tasks`, `archive`: 9/9 bestanden.
- Ein vollständiger CTest wurde für diesen Teilschritt 1a.1 nicht ausgeführt;
  er ist für den abgeschlossenen Meilenstein 1a vorgesehen.

## Verbleibende Punkte für Schritt 1a

- PDF-Hinweis nach D-34/D-35 und die bestehende PDF-Aktion sind noch nicht
  abschließend geprüft; es gibt weiterhin keine PDF-Fassungswahl.
- Die ausdrückliche Sicherung/der Export eines Altarchivs vor einer erneuten
  Archivierung ist noch nicht als Oberfläche umgesetzt; der Kern verweigert
  das stille Überschreiben.
- Die V9-Felder sind noch nicht in `Schema::addedFields()`/`catch_up`; ein
  V8-Client hält sie im Änderungsprotokoll, wendet sie nach dem Update aber
  nicht automatisch an. Das ist Teil von M2.
- Die geräteübergreifende Zusammengehörigkeit von `content` und
  `internal_content` nach paralleler Synchronisation (gemeinsame
  Archivstand-ID/Hash) ist noch nicht implementiert; bei Unklarheit darf kein
  Vollständig-Status und keine Löschung entstehen.
- Keine produktive V9-Migration, keine echte Nutzerdatenverarbeitung und keine
  Plattform-/Gerätetests.
