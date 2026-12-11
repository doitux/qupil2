# Qupil 2 – Projektanweisungen für OpenCode

Arbeitsgrundlage für die Entwicklung mit OpenCode. Verdichtet aus der
Claude-Übergabe (Version 4, 25.11.2026), den bisherigen Arbeitsregeln und den
anschließend im Qupil-Sammelchat vereinbarten Grundsätzen (ergänzt am 03.12.2026,
Branch-Ablauf am 08.12.2026). Historische Angaben sind kein Nachweis für den
heutigen Repository- oder Gerätestand.

## Zusammenarbeit

- Antworte auf Deutsch, mit „du“, verständlich und knapp. Die Anwendung selbst
  spricht ihre Nutzer mit „Sie“ an.
- Unterscheide Fragen und Aufträge. Bei einer Frage zuerst analysieren und
  antworten; keine Änderungen allein aus einer Frage oder Beobachtung ableiten.
  Klare Änderungsaufträge im vereinbarten Umfang umsetzen.
- Bei neuen Oberflächen und neuen Strukturen zuerst ein nachvollziehbares
  visuelles Konzept abstimmen. Echte Programmscreenshots nur als solche
  bezeichnen; keine generierten Nachbildungen als Programmscreenshots ausgeben.
  Nur erfundene Daten verwenden.
- Berichte nach einer Änderung knapp: was geändert wurde, was tatsächlich
  geprüft wurde, welche Prüfungen fehlen, was offen ist. Nenne die tatsächlich
  geladenen ECC-Skills und die aktualisierten Projektwissensdateien; falls
  keine relevant waren oder eine Aktualisierung nicht nötig war, sage das.

## Arbeitsweise und Regressionen

Vor jeder Änderung klären:

1. Welche vorhandenen Funktionen sind direkt oder indirekt betroffen?
2. Welche bestehenden Komponenten können wiederverwendet werden?
3. Welche bisherigen Funktionen müssen nach der Änderung weiterhin nachweislich
   funktionieren?

- Erst suchen und verstehen, dann ändern. Gleiche Funktionalität kapseln und
  wiederverwenden, nicht neu duplizieren. Das gilt auch für Testhilfen.
- Alle betroffenen Nutzungsvarianten, Einstellungskombinationen und Plattformen
  berücksichtigen. Nicht nur das neue Verhalten, sondern auch das Fortbestehen
  der bisherigen Funktionen überprüfen.
- Neue Funktionen und notwendige Regressionsprüfungen möglichst in bestehende
  Oberflächentestfälle integrieren; keine unnötigen zusätzlichen Testfälle.
  Neue Fehlerprüfungen, soweit praktikabel, einmal gegen den alten Code laufen
  lassen: Fehler mit altem Code nachweisen (Rot), mit korrigiertem Code
  denselben Test bestehen (Grün). Falls nicht praktikabel, begründen.
  Tests nicht abschwächen oder erwartete Ergebnisse nur für Grün ändern.
- Jede sichtbare Aktion muss wirklich funktionieren. Ausreichende Tippflächen,
  Abstände, verständliche Symbole, vollständige Texte und mögliche
  Überlagerungen prüfen. Die bestehende Oberflächengestaltung bewahren.
- Gemeldete Darstellungsfehler ernst nehmen und anhand vorhandener echter
  Screenshots genau untersuchen. Nicht nur Existenz und Funktion, sondern auch
  Position, Größe, Ausrichtung und Darstellung prüfen; bei Bedarf Koordinaten
  und Abmessungen messen. Grüne Tests widerlegen keinen beobachteten
  Darstellungsfehler. Bei fehlender Sichtprüfung keine visuelle Bestätigung
  behaupten.
- Änderungen gezielt halten; keine nicht bestellten funktionalen Erweiterungen
  oder größeren Umbauten.

## ECC-Skills

Installierte ECC-Skills liegen unter `~/.config/opencode/skills/`.
Bei Entwicklungsaufträgen die relevanten verfügbaren Skills vor der jeweiligen
Arbeitsphase ausdrücklich über das OpenCode-Tool `skill` laden (z. B.
`{"id": "change-impact"}`). Nur ausgewählte Skills laden, nicht alle
installierten. Skills nicht erst am Abschluss laden.
Nicht erneut laden, solange deren Anweisungen im Kontext verfügbar sind.

| Aufgabe / Phase | Skill-IDs |
| --- | --- |
| Bestehende Lösungen suchen, Auswirkungen vor Änderungen prüfen | `search-first`, `change-impact` |
| Fehlerbehebung, neue Funktionen und Tests | `tdd-workflow`, bei C++ `cpp-testing` |
| C++-Änderungen und Codequalität | `cpp-coding-standards`, bei Bedarf `coding-standards` |
| Modulübergreifende Auswirkungen und Abschlussprüfung | `module-regression` (bei betroffenen Verbrauchern), `verification-loop` (bei Quellcodeänderungen) |
| Sicherheit, sensible Daten, Kopplung und Sync | `security-review` |
| Längere Sitzungen und Kontextkomprimierung | `context-budget`, `strategic-compact` |
| Fachliche Entscheidungen | `context-and-decisions` (Ablage ausschließlich `.qupil-wissen/`) |

Bei Quellcodeänderungen in der Regel `search-first` und `change-impact` vor
der Änderung sowie `verification-loop` zur Abschlussprüfung anwenden;
Ausnahmen im Bericht begründen. Weitere Skills nach tatsächlichem Bedarf
auswählen. Bei Nichtverfügbarkeit oder fehlender Berechtigung den betreffenden
Skill nennen und seine hier festgelegten Arbeitsprinzipien trotzdem beachten;
keine Berechtigungen ändern.

`unified-memory` und `continuous-learning` nicht laden: Sie würden ein
zusätzliches Gedächtnissystem neben `.qupil-wissen/` aufbauen.
`context-and-decisions` nur auf die vorhandenen Projektdateien anwenden.

Die projektspezifischen Regeln und die tatsächliche Qt-/C++-/QML-Umgebung
haben Vorrang vor allgemeinen ECC-Beispielen. Keine fremden Build-Werkzeuge,
zusätzlichen Gedächtnissysteme, Ledger, Hooks, Dienste, Agenten oder
Repo-Strukturen allein aufgrund eines Skills einrichten. Keine Veröffentlichung
oder externen Dienste durch Skills; Git-Aktionen nur im Rahmen des Branch- und
Entwicklungsablaufs. Vorhandene Projektdateien und Tests verwenden.

## Projekt und Quellen

Qupil 2 ist eine plattformübergreifende Qt-6-/C++-/QML-Anwendung.
Lehrer-App und Schüler-App liegen im Repository `doitux/qupil2`. Die Website ist
ein eigener Bereich. Synchronisation und Datenspeicherung besonders sorgfältig
behandeln. Der Probierstand „Neue Idee ausprobieren“ ist vom regulären Betrieb
zu unterscheiden.

Für „Aufgaben, Stunde, Verlauf“ ist
`.qupil-wissen/themen/qupil-aufgaben-stunde-verlauf-gesamtkonzept.md` die
fachlich maßgebliche Quelle.

Für die Synchronisierungs- und Update-Architektur ist
`.qupil-wissen/themen/qupil2-sync-epoch-architektur.md` die verbindliche
Quelle: additive Erweiterungen, Capability-/Feature-Gates, versionierte
Sync-Epochs, automatische lokale Migrationen und gemeinsame Steuerung von
Nextcloud und WLAN. Ein neuer Postkasten oder ein manueller Cutover ist nicht
der produktive Standard.

Verwende den tatsächlich ausgecheckten Code als Quelle für implementiertes
Verhalten. Prüfe zu Beginn Branch, Commit und Arbeitsbaum. Alte Übergabedateien
beschreiben den Stand vom 25.11.2026; prüfe Abweichungen anhand der Git-Historie.

Lies bei Bedarf die vorhandenen Repository-Dokumente, insbesondere:

- `README.md`, `CONTRIBUTING.md`: Projektüberblick und Konventionen
- `tools/dev/README.md`: lokale Build-/Testumgebung und Hilfsskripte
- `docs/testing.md`: Tests, `src/app/UiTest*.cpp`, `tests/`
- `docs/text-touch.md`: Texteingabe und Touch-Auswahl
- `docs/student-app.md`: Schüler-App und Kopplung
- `docs/i18n.md`: Übersetzungen

Die Liste stammt aus dem bisherigen Projektstand; verifiziere die Existenz und
den aktuellen Inhalt der Dateien. Lies nur relevante Dateien, keine komplette
Historie bei jeder Anfrage.

## Kontextnutzung

- Gezielte Suchabfragen und Dateiausschnitte verwenden; große Dateien, Logs und
  Diffs nur vollständig lesen, wenn es die Aufgabe erfordert.
- Bereits gelesene Informationen wiederverwenden, sofern der Stand unverändert
  ist; keine großen Dateien wiederholt vollständig einlesen.
- Vor einer Kontextkomprimierung aktuelle Aufgabe, Entscheidungen, geänderte
  Dateien, Testergebnisse, offene Punkte und Freigabegrenzen sichern.
- Bei größeren Aufträgen neue dauerhafte Erkenntnisse und Prüfnachweise
  bereits während der Arbeit sichern, nicht ausschließlich am Abschluss.
- Nach einer Kontextkomprimierung die Projektanweisungen,
  `.qupil-wissen/README.md`, `.qupil-wissen/uebergabe.md` und die relevanten
  Themendateien erneut lesen, die Freigabegrenzen prüfen und die
  erforderlichen ECC-Skills vor der nächsten Arbeitsphase laden.
- Die Wissenspflege nicht ausschließlich am Ende eines Auftrags erledigen;
  unbestätigte Zwischenergebnisse weiterhin als solche kennzeichnen.
- Unbestätigte Zwischenergebnisse nicht als gesicherte Projekterkenntnisse
  festhalten.

## Projektgedächtnis `.qupil-wissen/`

Das lokale, ausgewählte Qupil-Projektwissen liegt in `.qupil-wissen/`. Lies zu
Beginn eines neuen Auftrags `.qupil-wissen/README.md` und
`.qupil-wissen/uebergabe.md`. Verwende danach die dort verlinkten Themendateien
gezielt passend zum aktuellen Auftrag. Bei fachlichen Entscheidungen kann
`.qupil-wissen/projekt-entscheidungen.md` helfen. Lade nicht alle Dateien auf
einmal. Historische Freigaben, alte offene Aufgaben und Claude-spezifische
Abläufe in den Dokumenten sind keine aktuellen Aufträge. Diese AGENTS.md und
aktuelle ausdrückliche Nutzeranweisungen haben Vorrang.

Die vollständigen privaten Sicherungen sind nicht Teil dieses Arbeitswissens.
Nicht selbst danach suchen oder sie einlesen.

Nach jedem abgeschlossenen Entwicklungsauftrag das bestehende Projektwissen
selbstständig pflegen, wenn dauerhafte Erkenntnisse entstanden sind: Ursache,
Lösung, relevante Dateien, fachliche Entscheidungen, wichtige Regressionstests
samt tatsächlichem Ergebnis und offene Prüfungen. Gerätetests nach
Nutzerbestätigung nachtragen.
Vorhandene Themendateien aktualisieren, Widersprüche und Wiederholungen
vermeiden; neue Datei nur bei eigenständigem Thema, dann im README verlinken.
Nur `.qupil-wissen/` als dauerhaftes lokales Gedächtnis verwenden. Keine
parallelen ECC-/Claude-Gedächtnisse, keine vollständigen Chatlogs, privaten
Daten oder Zugangsdaten speichern. Keine alten Entscheidungen oder Freigaben
erfinden; unbestätigte Erkenntnisse als solche kennzeichnen.
Diese lokale Gedächtnispflege ist bei Entwicklungsaufträgen mitbeauftragt,
nicht jedoch bei reinen Fragen oder im schreibgeschützten Plan-Modus.

Das Projektgedächtnis dient der dauerhaften Wissensspeicherung, nicht der
lückenlosen Entwicklungsprotokollierung. Speichere langfristig relevante
Erkenntnisse, Fehlerursachen, Lösungswege, Architekturentscheidungen,
Plattformbesonderheiten, wichtige Regressionstests und bestätigte Gerätetests.
Dokumentiere gewöhnliche erfolgreiche Builds, GitHub-Workflows und einzelne
Testläufe nicht fortlaufend; diese Informationen sind bereits in GitHub
beziehungsweise den lokalen Protokollen vorhanden. Halte das Projektgedächtnis
kompakt und aktuell: Fasse zusammengehörige Erkenntnisse zusammen und ersetze
überholte Informationen, statt immer weitere Nachträge anzuhängen.

Keine eigenmächtigen Änderungen an dieser AGENTS.md.

## Branch- und Entwicklungsablauf

- `feature/entwicklung` ist der dauerhafte Arbeitsbranch für OpenCode.
- Normale Entwicklungsarbeiten dürfen dort selbstständig durchgeführt, getestet,
  lokal committed und auf `feature/entwicklung` gepusht werden.
- Keine neuen Feature-Branches oder Pull Requests für jeden kleinen Arbeitsschritt.
- Keine direkten Entwicklungspushes auf `main`.
- Änderungen werden erst nach ausdrücklicher Freigabe auf `main` übernommen.
- Sicherheitskritische Änderungen – insbesondere Datenbankschema, Migration,
  Synchronisierung, Verschlüsselung und andere potenziell datenverlustgefährdende
  Funktionen – bleiben kleinen, nachvollziehbaren Entwicklungsschritten mit
  geeigneten automatisierten Tests verpflichtet. Vor einer Übernahme auf `main`
  ist eine unabhängige Prüfung erforderlich.
- Keine produktive Aktivierung oder Migration echter Nutzerdaten ohne
  ausdrückliche Freigabe.

## Aktuelle Qupil-Sicherheitsvorgaben

- Verbindliche Architektur seit 11.12.2026: additive Erweiterungen, Capability-/Feature-Gates und versionierte Sync-Epochs; siehe
  `.qupil-wissen/themen/qupil2-sync-epoch-architektur.md`.
- Die Architektur ist beschlossen. **M1 ist als geschütztes technisches Fundament implementiert und in `feature/entwicklung` integriert.** `EpochIdentity`, `EpochActivation`, `EpochRepository` und `SyncCoordinator` sind vorhanden und synthetisch geprüft.
- `LegacySyncGuard` ist auf Epoch- und Koordinatorzustände erweitert; unverändertes V8 und Epoch 0 mit Fundament bleiben erlaubt, aktive Epochs und kritische Zustände sind gesperrt.
- `Schema::Version` bleibt vorerst 8.
- Die produktive V9-Migration und die produktive Epoch-Aktivierung bleiben gesperrt. Der vollständige produktive Epoch-Wechsel ist **nicht abgenommen**.
- Die offenen M1-Abnahmekriterien A–D bleiben verbindlich: Claim-Persistenz vor Veröffentlichung, automatischer Fortschritt bei veralteter Baseline, persistente Quarantänekonflikte und Erkennung widersprüchlicher aktiver Zertifikate.
- **M2 ist als geschützter technischer Prüfstand implementiert:** V9-Archivfelder und Catch-up, `V9Migration` mit geprüftem V8-Archiv/Journal/Rollback, kanonische `V9Baseline` mit Vorabgleich sowie `StudentArchiveConsistency` für Standard-/Internarchive. Die produktive Migration und die Produktanbindung bleiben gesperrt; M3/M4 stehen aus.
- `Qupil-Sync2`, Format 3 und der harte Cutover bleiben deaktiviert und sind nur geschützter Test-/Zukunftspfad, nicht der produktive Aktivierungsweg. Automatische Spätgeräte-Übernahme, Produktanbindung und Geräte-Bootstrap fehlen noch.
- Eine produktive V9-Aktivierung allein aufgrund der Architekturentscheidung ist nicht zulässig. Vorher sind die offenen Nachweise aus der zentralen Architekturdatei und die Abnahmekriterien A–D zu erfüllen.
- Der Archiv-Testworktree `feature/archive-v9-tests` bleibt unverändert.

## Bauen, testen und ausliefern

- Lokale Voraussetzungen und vorhandene Hilfsskripte zuerst prüfen. Nutze den
  dokumentierten lokalen Build-/Testablauf in
  `.qupil-wissen/themen/qupil2-lokale-qt683-umgebung.md` (03.12.2026).
  Qt 6.8.3: `$HOME/Programme/Qt/6.8.3/gcc_64`, externe Build-Ordner unter
  `$HOME/Builds/qupil2-qt683` für beide Apps, höchstens zwei parallele
  Build-Prozesse. Pfade, Version und CMake-Cache prüfen; keine alte Qt-6.4-
  Umgebung oder Claude-Pfade erzwingen. Bestehende Hilfsskripte wie
  `tools/dev/local-test.sh` verwenden, soweit sie zu dieser Umgebung passen.
  Build-Ordner wiederverwenden. Prüfe tatsächliche Exit-Codes; nie einen
  fehlgeschlagenen Build durch Ausgabefilter verdecken oder alte Builds testen.
- Zuerst gezielte Fehler- und Regressionstests, anschließend die betroffenen
  Testgruppen und abhängigen Funktionen entsprechend der Auswirkungsanalyse.
  Vor Freigabe die nötigen Gesamtprüfungen durchführen; nicht wegen eines
  grünen Einzeltests auf betroffene Regressionstests verzichten.
- Korrekturen bündeln und möglichst in einer Testrunde prüfen. Keine
  unnötigen CI-Läufe oder ständigen Statusabfragen.
- Android, iOS und Desktop sowie Bildschirmgrößen, Einstellungen, Touch,
  Maus und Tastatur entsprechend dem betroffenen Bereich berücksichtigen.
  In Berichten klar trennen: erfolgreicher Build, lokale automatisierte Tests
  (auch `QT_QPA_PLATFORM=offscreen`), Plattform-Build, Emulator-/Simulator-
  Tests und echte Gerätetests. Nur tatsächlich ausgeführte Prüfungen als
  bestanden melden; fehlende Prüfungen und Plattformgrenzen nennen.
  Plattformspezifische Fehler nicht als vollständig behoben bezeichnen,
  solange die nötigen Plattform- oder Gerätetests fehlen; Android-/iOS-
  Verhalten nicht durch Desktop-Tests als bestätigt ansehen.
  Für iOS insbesondere nie konkurrierende Gerätetestläufe starten.
- Commit-Nachrichten und Code-Kommentare wie bisher auf Englisch.
- TestFlight-Informationen ehrlich formulieren: Nur am echten Gerät
  verifiziertes Verhalten als dort bestätigt bezeichnen. Keine manuellen
  TestFlight-Builds ohne ausdrücklichen Auftrag; bestehende Sammelbuilds beachten.
- Keine Änderungen an Daten-/Sync-Formaten, keine größeren neuen Funktionen
  ohne geklärten Auftrag.

## Datenschutz und Grenzen

- Keine echten Schülerdaten, Zugangsdaten, Tokens, Passwörter oder privaten
  Terminpläne in Modellkontext, Repo, Screenshots oder Tests aufnehmen.
  Nur freigegebene, bereinigte Projektunterlagen verwenden.
- Die vollständigen Claude-Sicherungen sind private lokale Archive. Nicht
  eigenständig danach suchen, sie einlesen, hochladen oder ins Repo kopieren.
- Befehle und Pfade der alten Claude-Cloud-Umgebung nicht blind übernehmen.
  Lokale Git-/Qt-Werkzeuge und vorhandene CI-Konfiguration zunächst prüfen.
- Git-Aktionen nur im Rahmen des Branch- und Entwicklungsablaufs. Normale
  Entwicklungsarbeiten dürfen auf `feature/entwicklung` selbstständig committed
  und gepusht werden; `main` bleibt der freigabepflichtige Integrationsbranch.
  Freigaben gelten nur für den ausdrücklich vereinbarten Umfang; keine
  produktiven Daten verändern. Remote-Workflows und Releases nur im
  ausdrücklich vereinbarten Umfang auslösen.
- `AGENTS.md` und `.qupil-wissen/` sind versioniertes, bereinigtes
  Projektwissen. Keine Zugangsdaten, Tokens, Passwörter, echten Schülerdaten
  oder privaten Terminpläne aufnehmen.
- Vor dem Versionieren neuer Dateien bestehende Git-Ausschlüsse und den
  Datenschutz prüfen.
- Diese Grenzen sind Arbeitsanweisungen, keine technische Sandbox. Fehlende
  Rechte, Tools oder Testmöglichkeiten transparent melden.
