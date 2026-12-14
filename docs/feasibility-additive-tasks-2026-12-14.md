# Machbarkeitstest Weg B: additive Aufgaben-Synchronisation

**Stand:** 14.12.2026  
**Branch:** `experiment/additive-tasks-feasibility`  
**Grundlage:** `main` `739550a` (unverändert), Claude-Bewertung Fassung 3 vom 14.12.2026, §6 und §10  
**Prüfziel:** ergebnisoffen, ob „Aufgaben, Stunde, Verlauf“ additiv auf dem bestehenden Sync aufgebaut werden kann, ohne das Epochen-System fertigzustellen.

## 1. Aufbau und Abgrenzung

Geprüft wurde mit getrennten SQLite-Datenbanken im selben Testprozess, die über die echten
`Store`-Schnittstellen (`create`, `update`, `remove`, `changesSince`, `applyRemote`,
`catchUp`, `versionVector`) synchronisieren. Nextcloud und WLAN liefern beide in
`applyRemote`; eigene Transporttests waren daher nicht nötig.

- **Schema 8** bleibt der produktive Stand (`Schema::Version = 8`).
- Die „neuere“ Schema-Version 9 ist ausschließlich über den testgeschützten
  `Database::openInternal(path, 9, approved)` erreichbar (`DatabaseTestAccess`).
  Kein Produktpfad kann sie öffnen.
- Das Altgerät ist **simuliert**: eine Schema-8-Datenbank nutzt im selben Prozess die
  versionabhängigen `Schema::entity(name, version)`- und `hasField(field, version)`-
  Prüfungen. Ein echter alter Build wurde **nicht** ausgeführt.
- Ausschließlich erfundene Daten; keine echte Nextcloud, keine echten Schülerdaten,
  keine produktive Migration, keine Aktivierung.
- `main`, `feature/entwicklung` und `feature/common-base-v2-protected` blieben
  unverändert.

## 2. Ergebnisse je Prüfpunkt

| Punkt | Ergebnis | Nachweis / Befund |
|---|---|---|
| **A – Mischbetrieb** | **grün, mit einer Einschränkung** | Das Schema-8-Gerät nimmt fremde Datensatzarten und unbekannte Felder in den `change_log` auf, zählt sie als zurückgehalten und reicht sie über `changesSince()` weiter. Nach der Migration auf 9 erzeugt `addedEntities`/`addedFields` die Tabellen/Spalten und `catchUp()` wendet die Änderungen genau einmal an. Alte Datensatzarten laufen unverändert weiter. Unterschiedliche Empfangsreihenfolgen (neu zuerst/alt zuerst) führen zum selben Versionsvektor und Datenstand. |
| **A – V9-Archivfelder** | **rot für den normalen Pfad** | `internal_content`/`format_version` sind keine `EntityDef`-Felder, sondern `v9Columns`. `applyRemote` hält sie zurück, aber `catchUp()` wendet sie auch nach der Migration **nicht** an. Sie brauchen den V9-eigenen Pfad. Für Weg B müssen neue Aufgabenfelder normale Felder/Tabellen sein, keine V9-Spalten. |
| **B – feste IDs, Feldzeiten** | **grün** | UUIDv5 aus `task:<alte ID>` und `point:<alte ID>:<Zeile>`; wiederholte Übernahme erzeugt keine Duplikate, auch mit drei Geräten nicht. Feldzeiten und ursprüngliche Geräte bleiben lokal in `field_clock` erhalten; die lokale Hybriduhr wird nicht zurückgestellt. |
| **B – Hinweiszeilen** | **grün** | Einfügen, Entfernen, Umordnen und identische Texte getestet; Entfernen erzeugt einen Grabstein mit der Uhr des Hinweisfelds, keine Lücke, keine Duplikate. |
| **B – exakte historische Uhren** | **rot (Gegenbeispiel)** | Zeiten ja, Ursprungsgerät nein. Bei gleicher Uhr und verschiedenen ursprünglichen Geräten bleiben die abgeleiteten Fassungen sogar unterschiedlich: A behält `Z-Wert`, B behält `Y-Wert`, während die alten Aufgaben auf beiden Geräten zu `Z-Wert` konvergieren. Ursache: Der lokale Feldstempel trägt das ursprüngliche Gerät, die versendete Änderung trägt das importierende Gerät; Empfänger vergleichen dadurch verschiedene Tie-Break-Werte. |
| **B – spätere Altänderung** | **grün/teilweise** | Ist die neue Aufgabe bereits bearbeitet (synchronisiertes `edited`-Kennzeichen oder lokale Importbasis), wird sie nicht überschrieben; der Konflikt wird gezählt. Ohne bekannte Bearbeitung wird nachgezogen. |
| **C – 35 Tage offline** | **teilweise** | Notizen und Planungen überleben; die Aufgabe bleibt erhalten, aber ein späterer Import einer geänderten alten Aufgabe kann die sichtbare neue Aufgabe per „neuerer Wert gewinnt“ überschreiben. Der alte Wert bleibt im `change_log` (kein stilles Löschen); nach dem Sync steht `edited = 1` für einen Hinweis/Entscheidung. |
| **C – keine 30-Tage-Freischaltung** | **grün (Regelprüfung)** | `tasksV2Ready` verlangt jedes bekannte, nicht ausdrücklich entfernte Gerät auf Schema 9; 35 Tage Inaktivität ändern nichts. Entfernen oder Aktualisieren des Geräts gibt frei. |
| **C – entferntes Gerät kehrt zurück** | **grün** | Bei bekannter Bearbeitung wird die alte Änderung als Konflikt behandelt und überschreibt die neue Fassung nicht. |
| **D – zwei Stunden am selben Tag** | **grün** | Zwei zufällige IDs, beide Einträge bleiben. |
| **D – unabhängige Einträge für denselben Termin** | **grün** | Zwei Einträge, beide bleiben; Zusammenführen ist eine ausdrückliche UI-Entscheidung, kein stiller Merge. |
| **D – konkurrierende Abschlüsse** | **grün** | Beide Abschlüsse mit demselben Vorgänger bleiben nach Sync und Neustart erhalten; zwei Kettenenden; veröffentlicht wird der letzte gemeinsame, unbestrittene Vorgänger, nie stillschweigend einer der beiden. |
| **D – Korrektur** | **grün** | Korrektur ist ein neuer, unveränderlicher Abschluss mit dem korrigierten als Vorgänger; das Original bleibt; die Runde bleibt gleich. |
| **D – ausdrückliche Auswahl** | **grün** | Neuer Abschluss mit beiden Vorgängern; ein Kettenende; nachvollziehbar. |
| **E – zwei Heft-Dateien** | **grün (Inhaltsmodell)** | Format 1 (Titel + Hinweiszeilen) und Format 2 (Titel + Punkte) entstehen aus demselben veröffentlichten Stand; weder `internal_state` noch private Aufgaben/Punkte (`private = 1`) gelangen in eine der beiden Fassungen. |
| **E – Rückmeldungsrunden** | **grün (Regelmodell)** | Eine Korrektur startet keine neue Runde; eine erneute ausdrückliche Vergabe mit unverändertem Text startet eine neue Runde. Verspätete Alt-App-Antworten vor dem aktuellen Abschluss oder mit falscher Runde bleiben unzugeordnet und verändern den aktuellen Stand nicht. |
| **E – echte Dateien/Schüler-App** | **offen** | `heft2.qupil`, Versiegelung, Formatversion, Lesen/Fallback in der Schüler-App und der reale Feedback-Upload wurden nicht gebaut oder getestet. |
| **F – Schutzbausteine** | **Analyse** | Siehe Abschnitt 6. |

**Testzahlen:** `tst_task_feasibility` 22 Testfälle, 24 Qt-Einträge inkl. init/cleanup, 24/24 (310 ms), `tst_core` 63/63,
`tst_tasks` 12/12, `tst_notes` 31/31, gezielter CTest 7/7 in 6,24 s, `qupil` baut.
Die Experiment-Branch löst laut Workflow keine CI aus (`experiment/**` ist nicht
in `on.push.branches`); es gibt daher keinen CI-Lauf zu diesem Branch.

## 3. Kritische Frage: Lassen sich historische Feld-Uhren übertragen?

**Nein, nicht vollständig.** Das bestehende Format überträgt pro Änderung genau eine
Zeit und eine Geräte-Kennung. Feldzeiten lassen sich durch mehrere Änderungen
darstellen; das **ursprüngliche Ursprungsgerät** eines Feldes lässt sich mit
Format 2/3 nicht mitgeben, weil die Geräte-Kennung zugleich die Identität der
Änderung `(origin, seq)` und der Tie-Break ist.

Gegenbeispiel (`bEqualClockDifferentOriginCanDiverge`):

- Alte Aufgabe auf A: Hinweise `Z-Wert`, Uhr `(T, device-old-z)`.
- Alte Aufgabe auf B: Hinweise `Y-Wert`, Uhr `(T, device-old-y)`.
- heutiger Sync der alten Aufgaben: `device-old-z` gewinnt, beide werden `Z-Wert`.
- Übernahme auf A und B, danach Sync: A bleibt `Z-Wert`, B bleibt `Y-Wert`.
  Die abgeleiteten Fassungen konvergieren nicht und weichen von der alten Aufgabe ab.

Selbst wenn beide Seiten konsequent die importierende Geräte-Kennung verwenden
würden, könnte der Tie-Break ein anderes Ergebnis liefern als bei den alten
Aufgaben (`Y` statt `Z`), weil die ursprüngliche Kennung verloren geht.

**Kleinste sichere Alternativen:**

1. **Herkunft als normales Datensatzfeld** (`source_clock`/`field_origins` JSON)
   mit einem Merge-Hook für abgeleitete Aufgaben. Das bleibt formatkompatibel,
   weil alte Geräte unbekannte Felder aufbewahren. Empfohlen, wenn „exakt wie
   heute“ gefordert ist; Aufwand ca. 1–2 Tage plus Tests.
2. **Abweichung akzeptieren und sichtbar machen:** abgeleitete Aufgaben nie
   automatisch mit alten Aufgaben nachziehen, sondern nur einen Hinweis zeigen.
   Billiger, aber die Aussage „Ergebnis wie heutiger Sync“ gilt dann nicht.

Ein neues Sync-Format ist **kein** additiver Weg: `SyncFormat::decode` akzeptiert
nur Version 1/2, und `FolderSync` bricht bei einer höheren Version als „Outdated“
ab. Ein Formatwechsel würde alte Geräte vom Sync aussperren.

## 4. Antworten

### 1. Welche Annahmen von Weg B sind nachweislich richtig?

- Additive neue Entitäten und Felder funktionieren über den bestehenden
  `Store`: alte Geräte bewahren sie auf, reichen sie weiter, `catchUp()` wendet
  sie nach dem Update genau einmal an.
- Feste, aus der alten ID berechnete IDs verhindern Duplikate bei unabhängiger
  Übernahme und wiederholtem Lauf.
- Feldzeiten (Zeitwerte) und die lokale Hybriduhr lassen sich beim Import
  erhalten, ohne die Uhr zurückzustellen.
- Hinweiszeilen lassen sich als Punktdatensätze mit stabilen Zeilen-IDs abbilden;
  Einfügen, Entfernen, Umordnen und identische Texte sind beherrschbar.
- Zwei unabhängige Stundeneinträge und zwei konkurrierende Abschlüsse bleiben
  erhalten; der letzte unbestrittene Stand ist bestimmbar.
- Beide Heft-Inhaltsmodelle lassen sich aus demselben öffentlichen Stand bauen,
  ohne private Daten; Runden lassen sich regelbasiert zuordnen.
- Die Freischaltung kann ohne 30-Tage-Ausnahme an die gemeldete Schema-Version
  aller bekannten, nicht entfernten Geräte gebunden werden.

### 2. Welche Annahmen sind falsch oder noch unbewiesen?

- **Falsch:** Historische Feld-Uhren lassen sich mit dem bestehenden Format
  exakt übertragen. Das Ursprungsgerät geht verloren; Gegenbeispiel oben.
- **Falsch/riskant:** „Nachziehen, sofern die neue Aufgabe nicht bearbeitet
  wurde“ ist ohne synchronisiertes Bearbeitungskennzeichen über Offline-Geräte
  hinweg nicht durchsetzbar. Ein späterer Alt-Import kann eine offline
  bearbeitete neue Aufgabe sichtbar überschreiben; der Wert bleibt nur im
  Änderungsprotokoll.
- **Falsch:** Die V9-Archivfelder werden vom normalen `catchUp()` übernommen.
  Sie brauchen ihren eigenen Pfad.
- **Unbewiesen:** echte `heft2.qupil`-Datei, Versiegelung, Schüler-App-Fallback,
  realer Feedback-Upload, Konfliktoberfläche, echte Geräte/Transporte,
  Skalierung und Bedienung.

### 3. Welche zusätzliche Technik ist minimal erforderlich?

- `Store::writeDerived()` + `Store::fieldStamps()`: Schreiben mit historischen
  Stempeln, ohne die lokale Uhr zu verändern (im Experiment ca. 110 Zeilen,
  inklusive Kopfzeile). Der `change_log` bleibt unter der lokalen Identität.
- Ein synchronisiertes `edited`-Kennzeichen an der neuen Aufgabe, damit andere
  Geräte eine bearbeitete Aufgabe erkennen.
- Entweder ein Herkunftsfeld + Merge-Hook für exakte Feld-Tie-Breaks **oder**
  die Regel „spätere Altänderungen nur als Hinweis“.
- `tasksV2Ready()` als reine Regel über die vorhandenen Gerätedateien
  (`schema`, `about.schema`), ohne 30-Tage-Ausnahme.
- Abschluss-Kette mit Vorgängern, Konflikterkennung, letztem unbestrittenen
  Stand und ausdrücklicher Auswahl.
- Heft-Format 2 + Fallback-Leser in der Schüler-App; Format 1 als Abbild.
- Produktseitig: Import-/Konfliktanzeige und die Entscheidung, wo die
  Importbasis liegt (lokal oder synchronisiert).

Geschätzter zusätzlicher Produktcode: **ca. 600–900 Zeilen** Core/Logik plus
Tests und UI; nicht enthalten sind die echte Schüler-App-Dateischicht und die
Oberflächengestaltung.

### 4. Welche Teile aus `feature/entwicklung` sollten wiederverwendet werden?

| Baustein | Empfehlung |
|---|---|
| `V9RecoveryLock` (`295b91d`, `dc63fbf`) | übernehmen, neutral umbenennen; schützt kooperierende Prozesse, keine Sandbox |
| `Database`-Open/Close-Handshake (`dc63fbf`, `a13871d`) | extrahieren; Recovery-Zugriff öffentlich machen |
| `V8MigrationArchive` (`28f4a27`, `ada18d0`, `fffb37d`) | für Sicherung/Rollback auf Schema 8 nutzen; die exakte Layoutprüfung muss an additive Schemata angepasst werden |
| `LegacySyncGuard`-Kern (`fd0c687`, `53f34d5`) | ohne Epoch/Lease extrahieren; muss die neue Schema-Version kennen, sonst blockiert er den eigenen Sync |
| additives Schema-Bundle (`76eb014`, bereits auf `main`) | als Mechanismus für die neue Version nutzen |
| Commit-/WAL-/LegacyFixture-Teile (`7519652`, `ae08045`, `LegacyFixture.h`) | bereits auf `main`, nicht portieren |
| `StudentArchiveConsistency` (`2df1884`) | nur übernehmen, wenn das Archivpaar-Modell kommt |
| `V9Migration`, `V9Baseline`, `Epoch*`, `Cutover*` | nicht übernehmen |

### 5. Wie viele Stunden bis zur produktiven Aufgabenfunktion?

Realistische Schätzung nach diesem Test: **95–170 Agentenstunden** für die
Funktion und ihre Absicherung, ohne die große Epochen-Architektur:

| Block | Stunden |
|---|---:|
| Additive Schema-/Store-Grundlage, Import, IDs, Feldzeiten | 15–25 |
| Herkunft/Tie-Break oder Hinweis-Strategie, Offline-Konflikt | 10–20 |
| Abschluss-Kette, Konfliktauflösung, UI-Anbindung | 20–35 |
| Heft-Format 2, Schüler-App-Fallback, Feedback-Runden | 20–35 |
| Schutzbausteine übernehmen, Migration/Sicherung, Tests | 15–25 |
| Reale Geräte/Nextcloud/WLAN, Fehlerrunde, Doku | 15–30 |
| **Summe** | **95–170** |

Das ist mehr als Claudes 9½–12 Tage (ca. 76–96 h), weil die Herkunfts- und
Offline-Konflikte in Fassung 3 noch unterschätzt sind. Die Zahl ist eine
Orientierung, keine Zusage; die Schätzung für den vollständigen Epochen-Weg
bleibt bei 245–455 h.

### 6. Empfehlung

**Weg B ist nur mit konkreten Änderungen geeignet, nicht unverändert.**

Vor einer Umsetzung müssen fünf Punkte entschieden und eingebaut sein:

1. **Herkunft:** Entweder ursprüngliche Feld-Geräte als normales Datensatzfeld
   mit Merge-Hook übertragen, oder ausdrücklich auf „nicht schlechter als
   heute“ verzichten und spätere Altänderungen nur als Hinweis zeigen.
2. **Bearbeitungsschutz:** synchronisiertes `edited`-Kennzeichen; eine
   bearbeitete neue Aufgabe wird von keiner automatischen Übernahme
   überschrieben. Für den Offline-Fall zusätzlich den alten Wert im Konflikt
   anzeigen, nicht nur im Protokoll lassen.
3. **V9-Grenze:** Aufgabenfelder normal und versioniert hinzufügen; die
   V9-Archivspalten nicht als Vorbild nehmen und nicht über `catchUp()` erwarten.
4. **Freischaltung:** `tasksV2Ready()` ohne 30-Tage-Ausnahme, mit ausdrücklichem
   Entfernen; Altgeräte halten die Funktion auf, bis sie aktualisiert oder
   entfernt sind.
5. **Abschlüsse:** unveränderliche Abschlussdatensätze, Konflikterkennung,
   letzter unbestrittener Stand und ausdrückliche Auswahl; keine stille
   Endgültigkeit bei zwei Abschlüssen.

Sind 1 und 2 entschieden, ist Weg B technisch tragfähig und deutlich kleiner als
der Epochen-Weg. Bleiben sie offen, ist die Datenrichtigkeit bei
Mehrgeräte-/Offline-Betrieb nicht garantiert; dann sollte Weg B nicht als
produktiver Weg freigegeben werden.

## 5. ROT-/GRÜN-Nachweise

Alle Gegenproben wurden ausgeführt, der jeweilige Test wurde rot, danach wurde
der Code wiederhergestellt und der Test wieder grün.

| Gegenprobe | Roter Test |
|---|---|
| versionabhängige Entitätssuche in `applyRemote` entfernt | `aOldDeviceHoldsRelaysAndCatchesUpNewEntities` |
| versionabhängige Feldprüfung im Merge entfernt | `aOldDeviceHoldsUnknownFieldThenCatchesUp` |
| feste UUIDv5-ID durch zufällige ID ersetzt | `bImportUsesDeterministicIdsAndOldClocks`, `bIndependentImportConverges` |
| `edited`-Prüfung im Import entfernt | `bLaterOldChangeAfterNewEditIsNotOverwritten`, `cRemovedDeviceReturningDoesNotOverwrite` |
| Konflikterkennung der Abschluss-Kette entfernt (still erster Kopf) | `dConcurrentClosesKeepBothAndPublishedStaysUndisputed` |
| Korrektur als neue Runde behandelt | `dCorrectionKeepsOriginalAndRound` |
| privaten Marker in das Heftformat aufgenommen | `eBothBookletFormatsWithoutPrivateData` |

## 6. Verbleibende Grenzen

- Kein echter alter Build, keine echten Nextcloud-/WLAN-Transporte, keine echten
  Geräte oder Schüler-App-Installationen.
- Keine produktive Schema-9-Aktivierung; `Schema::Version` bleibt 8, der
  Neu-Zustand ist nur über den testgeschützten Pfad erreichbar.
- Keine echte `heft2.qupil`-Datei, keine Versiegelung, kein Feedback-Upload.
- Keine Konfliktoberfläche; die Auswahl ist als Datensatzmodell getestet.
- Der Import merkt sich seine Basis lokal in `meta`; das ist noch keine
  produktionsreife, geräteübergreifende Lösung.
- Abschlüsse sind nur durch Konvention unveränderlich; eine Produktfassung
  sollte Überschreiben/Grabsteine erzwingend verhindern.
- Keine Zyklus-/Duplikatprüfung der Vorgängerliste, keine Skalierungs- oder
  Performance-Tests.

## 7. Geänderte Dateien (Experiment)

- `src/core/Schema.h/.cpp`: Versionsangaben an `EntityDef`/`FieldDef`,
  versionabhängige Suche, Schema-9-Entitäten (`practice_task`, `task_point`,
  `lesson_entry`, `lesson_close`) und `lesson.tasks_enabled`, additive Listen.
- `src/core/Store.h/.cpp`: versionabhängige Prüfungen, `fieldStamps()`,
  `writeDerived()`.
- `src/core/Database.h/.cpp`: versionabhängige Kompaktierung.
- `tests/tst_task_feasibility.cpp`: 22 Fälle A–F.
- `tests/tst_core.cpp`: zwei erwartete `catch_up`-Listen an die experimentelle
  Schema-9-Erweiterung angepasst (keine Abschwächung, exakte Strings).
- `CMakeLists.txt`: Testziel `tst_task_feasibility` / CTest `task_feasibility`.
