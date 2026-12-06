# Qupil 2 – Technischer Architekturentwurf „Aufgaben, Stunde, Verlauf“  
## Kleine Schritte, historische Daten zuerst; Einstellung „Aufgaben verwenden“ nach D-36

**Stand:** 06.12.2026  
**Status:** **Nicht normativer Architekturentwurf – keine Implementierungsfreigabe.** Der Entwurf ist eine Planungsgrundlage und keine Entscheidung über Schema, Migration, UI oder Auslieferung.  
**Grundlage:** Branch `test/feedback-assignment`, HEAD `ca6355aa90e3c94e76cd9d4225c6f98ab8b498f4` (`ca6355a`), sauberer Arbeitsbaum bei der Erstellung.  
**Fachliche Quelle:** `qupil-aufgaben-stunde-verlauf-gesamtkonzept.md`, insbesondere D-01 bis D-36. Der technische Ist-Zustand steht in `qupil-aufgaben-stunde-verlauf-bestand-technik.md` und ist nicht normativ.  
**Herkunft dieser Fassung:** Der vorherige Architekturvorschlag lag zunächst nur als Chatantwort vor. Er wurde vor der D-36-Änderung nach `/tmp/opencode/qupil-aufgaben-backup-2026-12-06-vor-d36/chat-architekturvorschlag-2026-12-06.md` gesichert und mit dieser Fassung nachvollziehbar in das Projektwissen überführt.  
**Grenze:** Keine Implementierung, keine Migration, keine Quellcodeänderung, kein Commit, kein Push. Es wurden keine Builds oder Tests ausgeführt; alle Testaussagen sind Planung.

---

## 1. Kurzfazit

Die Zielarchitektur bleibt im Kern richtig:

- Unterrichtsbereiche, Unterrichtskarten und konkrete Stunden,
- dauerhafte Hauptaufgaben mit stabilen Punkten,
- Trennung von Arbeitsstand und veröffentlichtem Stand,
- unveränderliche Veröffentlichungen und nachvollziehbare Korrekturen,
- vollständiges internes Archiv und getrennte PDF-Fassungen,
- harter Löschschutz,
- eine allgemeine Einstellung „Aufgaben verwenden“, die ausschließlich die sichtbare Aufgabenoberfläche steuert und bei gekoppelten Schülern zwingend aktiv ist.

Angesichts der kleinen Beta-Gruppe empfehle ich aber deutliche Vereinfachungen:

1. **Historische Lehrerdaten sind unverzichtbar.** Beta-Schülerrückmeldungen und alte Beta-Apps sind verhandelbar.
2. **Keine dauerhafte Unterstützung alter Schüler-App-Versionen.** Ein koordiniertes Update und neue Kopplungen für die wenigen Testschüler sind einfacher und sicherer.
3. **Kein additiv erweitertes Booklet-Format 1.** Neue Schüler-App mit Format 2, alte App wird bewusst nicht mehr unterstützt.
4. **Keine Übernahme alter Beta-Rückmeldungsrunden.** Aufgaben und Punkte werden übernommen, die alten Rückmeldungen bleiben als Rohdaten im Archiv, die neuen Runden starten kontrolliert neu.
5. **Keine Quarantäne für alte Lehreränderungen.** Harte Sync-Sperre, alle drei Lehrergeräte werden vor der Umstellung koordiniert aktualisiert. Alte Geräte können danach nicht mehr mitschreiben.
6. **Gruppenmodell zunächst vereinfachen.** Gemeinsame Aufgabe mit Empfängern und individuellen Häkchen/Rückmeldungen; inhaltliche Varianten für einzelne Schüler kommen später.
7. **Veröffentlichungen pro Schüler, nicht pro Gruppe.** Das ist Datenschutz- und Konfliktsicherheit in einem und macht das Archiv einfacher.
8. **Zwei getrennte Snapshots:** ein öffentlicher Snapshot für das Schülerheft und ein interner Snapshot mit privaten Aufgaben/Punkten. Keine Laufzeitfilterung, keine versehentliche Übertragung.
9. **Eine einzige Sichtbarkeitsregel für Aufgaben:** `settings.tasksEnabled || student.isCoupled`. Die Einstellung ist eine synchrone allgemeine UI-Präferenz im bestehenden `setting`-Speicher, kein Aufgaben-, Veröffentlichungs- oder Archivzustand. Sie wird nicht pro Schüler oder Stunde gespeichert und erzeugt keine zweite Aufgabenlogik.

Der erste Schritt ist bewusst **kein neues Datenmodell**, sondern die Absicherung von Archiv und Löschen auf dem heutigen Schema. Die Einstellung „Aufgaben verwenden“ wird erst mit der neuen Aufgabenoberfläche wirksam; vorher würde sie nur eine Oberfläche ohne Aufgaben steuern und wäre irreführend.

---

## 2. Wichtiger Befund: Wie Qupil-1.x-Daten heute ankommen

### 2.1 Importweg

Qupil 2 erkennt eine Qupil-1.x-Datenbank, kopiert sie, importiert sie in eine frische Qupil-2-Datenbank und legt die Originaldatenbank zusätzlich unter `backups/qupil1-*.db` ab:

- `src/core/TakeOver.cpp`: Erkennung, Kopie, Import, Sicherung.
- `src/core/LegacyImporter.cpp`: eigentliche Übernahme.
- `src/core/Database.cpp`: Format-Erkennung.

Der Import ist **kein bloßes Umbenennen**. Er legt neue IDs an und übersetzt Beziehungen:

| Qupil 1.x | Qupil 2 |
|---|---|
| `pupil` | `student` |
| `pupilarchive` | `student_archive` (Name + gepackter HTML-Inhalt) |
| `lesson` | `lesson` |
| `pupilatlesson` | `membership` (Zeitraum, alter Lesson-Name) |
| `note` | `note` (HTML-Inhalt bleibt erhalten) |
| `piece` | `piece` (Gruppenkopien über neuen `group_key`) |
| `activity` | `activity` |
| `sheetmusiclibrary` | `library_item` |
| `recital`, `pieceatrecital`, `externalrecitalpiece` | `event`, `event_item`, `external_piece` |
| `recitalarchive` | `event_archive` |
| `reminder` | `reminder` |
| `config.xml` | `setting`, `instrument` |

Wichtige Details:

- Qupil-1.x-Notizen sind HTML. Beim Öffnen werden sie über `NoteFormat` in das kompakte Qupil-2-Format umgewandelt. Der Text und die wesentlichen Formatierungen bleiben erhalten; alte Archive werden über `ArchiveFormat` lesbar gemacht.
- Nicht lesbare Datumsangaben werden **nicht verworfen**, sondern als Text beibehalten. Das ist für historische Daten wichtig.
- Datensätze, deren Schüler oder Unterricht nicht mehr existiert, werden übersprungen und im Importbericht gezählt. Sie waren laut Importer-Kommentar auch in Qupil 1.x nicht mehr sichtbar. Das ist keine nachträgliche Erfindung, sondern eine dokumentierte Grenze.
- Das geprüfte Qupil-1.4.1-Schema hat **keine Planungs- und keine Aufgabentabellen**. „Planung“ kam mit Qupil 2 (Schema 5), „task“ mit Schema 8. Historische Qupil-1.x-Daten bestehen daher aus Notizen, Werken, Unterricht/Mitgliedschaften, Aktivitäten, Vorspielen, Bibliothek, Erinnerungen und Archiven. Falls es außerhalb der Datenbank alte Planungstexte gab, gibt es dafür keinen automatischen Importpfad; das muss anhand der echten Bestände geklärt werden.
- Alte `student_archive`-Einträge haben **keine verlässliche Schüler-ID** und **kein `archived_on`**. Sie bleiben als eigenständige Archivaufzeichnungen erhalten. Ein neues Schülerarchiv kann sie nicht ohne Weiteres zuordnen.

### 2.2 Was das heutige Schülerarchiv enthält – und was fehlt

`DocumentService::studentArchiveHtml()` liest heute:

- Stammdaten und Kontakte,
- Aktivitäten,
- Mitgliedschaften/Unterrichtszeiträume,
- Notizen,
- Werke.

Es fehlen:

- Aufgaben und Punkte,
- Rückmeldungen und frühere Runden,
- Planungen/Vorbereitungen,
- Schülerfragen und Gelesen-Status,
- Leihinstrument-/Bibliotheksinformationen,
- Vorspielteilnahmen,
- alte Qupil-1.x-Archive als Anhang.

Damit ist die zentrale Abnahmeanforderung heute **nicht erfüllt**, obwohl die meisten historischen Daten in den Tabellen liegen.

### 2.3 Was das für die Migration bedeutet

Die neue Schema-8-zu-Schema-9-Migration ist nur ein Teil. Entscheidend ist:

1. **Die vorhandenen importierten Qupil-1.x-Daten müssen im neuen Archiv vollständig erscheinen.**
2. **Die vorhandenen Qupil-2-Beta-Aufgaben müssen erhalten bleiben.**
3. **Alte Qupil-1.x-Archive müssen weiterhin lesbar bleiben.**
4. **Nichts darf umgeschrieben werden, was nicht sicher umgeschrieben werden kann.**

Deshalb lautet die Devise: **kopieren statt verschieben, alte Tabellen stehen lassen, Archiv aus alt und neu zusammensetzen.**

---

## 3. Neue Priorisierung der Kompatibilität

### 3.1 Unverzichtbar

- Sämtliche historischen Unterrichtsnotizen und Notizblöcke, auch HTML-Altnotizen.
- Unterrichtstermine, Mitgliedschaften, Zeiträume und alte Lesson-Namen.
- Werke einschließlich Zustand, Zeitraum und Vorspielreife.
- Planungen aus Qupil 2.
- Aufgaben der zwei Qupil-2-Betatester: Titel, Hinweise/Punkte, Reihenfolge, offen/geschlossen.
- Alte Qupil-1.x-Archive bleiben lesbar.
- Keine Erfindung nicht mehr vorhandener Daten.
- Geprüfte Backups und ein funktionierender Wiederherstellungsweg.
- Schutz privater Inhalte vor Schülerheft und Standard-PDF.

### 3.2 Verhandelbar

- Unterstützung alter Schüler-App-Versionen.
- Additive Erweiterung des alten Booklet-Formats.
- Übernahme bisheriger Beta-Schülerrückmeldungen in neue Runden.
- Quarantäne und Zusammenführung von Änderungen alter Lehrer-Apps.
- Inhaltliche Gruppen-Varianten für einzelne Schüler im ersten Release.
- Zeitpunkt der zwei PDF-Fassungen.
- Mehrgeräte-Löschauftrag im ersten Schritt.
- Blockweise „Nur für mich“-Markierungen in Notizen.

### 3.3 Entfällt bewusst

- Dual-Write in alte und neue Tabellen.
- Dauerhafte Pflege des alten Booklet-Formats 1.
- BUG-003-Adapter für neue Runden.
- Migration alter `feedback.history`-Einträge in aktive Übephasen.
- Komplexe Quarantäne alter Lehreränderungen.
- Parallele Unterstützung alter Beta-Apps.

**Begründung:** Drei Lehrkräfte, wenige Testschüler, kein regulärer Produktivbetrieb. Ein koordiniertes Update ist zumutbar. Historische Lehrerdaten sind dagegen nicht verhandelbar.

### 3.4 Beta-Rahmenbedingungen

- Qupil 2.0 ist noch nicht regulär veröffentlicht. Es gibt derzeit drei Lehrkräfte in der Beta, davon zwei mit bisherigen Aufgaben; die Schüler-App wird nur testweise verwendet.
- Die bisherigen Beta-Schülerrückmeldungen müssen nicht aufwendig kompatibel gehalten werden. Sie bleiben als Rohdaten im Archiv, werden aber nicht in neue Übephasen übernommen.
- Sämtliche noch vorhandenen historischen Unterrichtsdaten, teilweise aus über zehn Jahren Qupil-1.x-Nutzung, müssen erhalten bleiben und auch in neu erstellten Schülerarchiven erscheinen.
- Alte Lehrer- und Schüler-App-Versionen müssen nicht dauerhaft parallel unterstützt werden. Ein koordiniertes Update ist möglich.
- In dieser Planung werden keine echten Daten umgestellt. Jede spätere Migration beginnt mit Sicherung, Trockenlauf und ausdrücklicher Freigabe.

---

## 4. Architektur: Was unverändert bleibt

Diese Teile halte ich weiterhin für richtig und empfehle sie unverändert:

### 4.1 Unterrichtsbereich, Unterrichtskarte, konkrete Stunde

- **Unterrichtsbereich** = Lehrkraft, Fach/Instrument, Unterrichtsform, ggf. konkrete Gruppe.
- **Unterrichtskarte** = ein oder mehrere bewusst verbundene Termine innerhalb dieses Bereichs.
- **Konkrete Stunde** = einzelnes Ereignis mit eigener, datumsunabhängiger Identität.

Eine Karte besitzt ihre eigenen Aufgaben, Punkte, Veröffentlichungen, Rückmeldungen und historischen Stunden. Andere Karten bleiben unberührt.

### 4.2 Dauerhafte Hauptaufgaben und stabile Punkte

- Hauptaufgabe mit stabiler Identität über mehrere Stunden.
- Punkte mit eigener Identität, unabhängig von Text und Position.
- Vier Zustände: geplant, aktiv, pausiert, abgeschlossen.
- Einzelne Häkchen, kein „Alle abhaken“.
- Inhaltliche Weiterentwicklung als neuer Punkt.

### 4.3 Arbeitsstand und veröffentlichter Stand

- Lehrkraft arbeitet auf dem **Arbeitsstand**.
- Schüler sieht nur den **veröffentlichten Stand**.
- „Speichern“ veröffentlicht nicht.
- „Stunde abschließen“ erzeugt eine Veröffentlichung.
- Korrekturen erzeugen eine weitere Veröffentlichung, keine neue Übephase.

Das ist die Grundlage für D-10, D-25 und D-31.

### 4.4 Unveränderliche Veröffentlichungen und Korrekturen

- Veröffentlichungen werden nicht nachträglich überschrieben.
- Korrekturen sind zusätzliche Veröffentlichungen mit Zeitpunkt und Bezug auf das Original.
- Frühere Stände bleiben rekonstruierbar, soweit sie dokumentiert wurden.

### 4.5 Internes Archiv und Löschschutz

- Internes Vollarchiv bleibt vollständig.
- Standardfassung enthält keine ausdrücklich privaten Inhalte.
- Privatfassung ist deutlich gekennzeichnet.
- Ohne nachweisbar erfolgreiche Archivierung wird nicht gelöscht.
- Bei nicht sicher beendeter Entkopplung bleibt der Schüler bestehen.

### 4.6 Bestehende Funktionen bleiben erhalten

- freie Notizen und Notizblöcke,
- bestehende Planung,
- Werke und Vorspiele,
- Erinnerungen,
- Einzel- und Gruppenunterricht,
- verbundene Unterrichtstage,
- Kartenmenüs,
- Kopplung und Sync,
- bestehende Archive.

### 4.7 Einstellung „Aufgaben verwenden“ (D-36)

Die Einstellung ist bewusst **keine neue Aufgabenlogik**, sondern eine einzige Sichtbarkeitsregel:

```text
tasksAvailable(student) = settings.tasksEnabled || student.isCoupled
```

- `settings.tasksEnabled` ist eine allgemeine, dauerhafte Lehrkraftpräferenz mit Standard `true`.
- Sie gehört in den bestehenden allgemeinen Einstellungsbereich und wird im vorhandenen `setting`-Speicher abgelegt (bevorzugt als synchronisierter Schlüssel, z. B. `tasks_enabled`, über `DataService::setting()`/`setSetting()`), nicht in `task`, `coupling` oder einer neuen Schülertabelle.
- `student.isCoupled` ist die bestehende aktive Kopplung. Sie hat Vorrang: Bei gekoppelten Schülern ist `tasksAvailable` immer `true`. Solange eine Entkopplung nach D-33 aussteht und die Serverfreigabe nicht sicher aufgehoben ist, gilt die Kopplung bis zur sicheren Aufhebung als aktiv.
- Die Regel wird an **allen** Aufgaben-Einstiegen, Aufgabenkarten, Aufgabenabschnitten, Aufgabenzählern und Aufgabenaktionen verwendet. Ein bloßes `visible: false` genügt nicht; auch programmatische Einstiege und Aktionen müssen dieselbe Prüfung verwenden.
- Veröffentlichungs-, Übephasen-, Rückmeldungs-, Sync- und Archivlogik rufen diese Regel **nicht** auf. Sie bleiben fachlich unverändert.
- Es gibt keine schülerspezifische Übersteuerung. Wird die Einstellung in einem Schülerkontext angezeigt, wird die Anzeige aus `isCoupled` abgeleitet: Ein, gesperrt, mit Hinweis. Der globale Wert bleibt unverändert.
- Das Umschalten schreibt nur die Präferenz. Es werden keine Aufgaben, Punkte, Zustände, Veröffentlichungen, Phasen, Rückmeldungen, Notizen, Verläufe oder Archive verändert.
- Das interne Archiv und die PDF-Fassungen bleiben vollständig; sie sind Dokumentationsfunktionen, keine Aufgabenoberfläche. Die Einstellung ist kein Vertraulichkeitsfilter und keine Archivfilterung.

Damit gibt es genau **eine** Aufgabenverfügbarkeitsregel und keine zweite Aufgabenlogik. D-22 bleibt gültig: Es gibt weiterhin keinen Nutzungstypenzwang und Aufgaben bleiben ohne Kopplung nutzbar, solange die allgemeine Einstellung Ein ist. D-36 ersetzt ausschließlich den früheren Ausschluss eines solchen Schalters. Die frühere Probierstand-Regel `useTasks || s.coupled || s.tasks.some(t => t.state !== "done")` wird nicht übernommen; insbesondere entfällt die Ausnahme für vorhandene nicht erledigte Aufgaben.

---

## 5. Was vereinfacht oder verschoben wird

| Bisheriger Vorschlag | Neue Empfehlung | Grund |
|---|---|---|
| Booklet-Format 1 additiv erweitern | **Format 2**, koordiniertes Update | Weniger Code, keine alten Fehlerpfade, Testschüler können neu koppeln |
| Alte Schüler-Rückmeldungen migrieren | **Rohdaten erhalten, Runden neu starten** | Ausdrücklich verhandelbar; spart komplexe Übergangsphasen |
| Quarantäne alter Lehreränderungen | **Harte Sync-Sperre, keine Quarantäne** | Drei Geräte, koordiniertes Update; alte Geräte schreiben nicht mehr mit |
| Gruppenmodell mit gemeinsamen Aufgaben, Empfängern und Varianten | **Gemeinsame Aufgabe + Empfänger + individuelle Zustände; Varianten später** | D-12-Kern bleibt, UI/DB wird kleiner |
| Kanonisches Werk sofort einführen | **`piece` bleibt in frühen Schritten unverändert**, Werk-Verknüpfung später | Historische Werke werden nicht angefasst |
| Ein Snapshot mit `private`-Flags | **Öffentlicher und interner Snapshot getrennt** | Kein Filterfehler-Risiko im Schülerpfad |
| Deterministische Publikations-ID, „neuester gewinnt“ | **Eindeutige, unveränderliche Veröffentlichungen pro Schüler; Konfliktstatus** | Paralleler Abschluss darf nichts still überschreiben |
| Mehrgeräte-Löschauftrag sofort | **Schritt 1 lokaler Löschschutz, Schritt 6 dauerhafter Job** | Kleiner, sicherer Einstieg |
| Zwei PDF-Fassungen sofort | **Schritt 6**, Schritt 1 nur vollständiges internes Archiv | Priorität ist Datenbewahrung, nicht PDF-Komfort |
| Blockweise private Notizen sofort | **Erst ganze Notiz privat**, Blockmarker später | Weniger Editor-Komplexität |
| Lehrer/Fach-Felder sofort | **Ein Bereich pro Unterricht zunächst**, Felder später | Keine erfundenen Lehrer-/Fachdaten |
| Schalter pro Schüler oder Stunde | **Eine allgemeine Einstellung**, Sichtbarkeit aus Kopplung abgeleitet | Keine zweite Aufgabenlogik, keine schülerspezifische Übersteuerung |

---

## 6. Technische Prüfstellen

### 6.1 Paralleler Stundenabschluss auf zwei Geräten

**Problem:** Wenn zwei Geräte dieselbe Stunde offline abschließen, dürfen ihre unveränderlichen Veröffentlichungen nicht durch „neuester Wert gewinnt“ überschrieben werden.

**Empfehlung: Veröffentlichungen pro Schüler, append-only, mit Konfliktstatus.**

Jede Veröffentlichung ist eine eigene Zeile mit eigener ID:

- `publication.id` = neue UUID, keine deterministische ID pro Stunde.
- `publication.session_id`, `student_id`, `card_id`, `kind`, `at`,
- `status`: `canonical`, `conflict`, `superseded`,
- `public_snapshot`, `internal_snapshot`,
- `corrects_id` bei Korrekturen.

Ablauf:

1. Beim Abschluss prüft das Gerät, ob für diese Stunde und diesen Schüler bereits eine **kanonische** Veröffentlichung existiert.
2. Wenn ja: nichts tun. Wiederholtes Klicken erzeugt keine zweite Veröffentlichung.
3. Wenn nein: neue Veröffentlichung anlegen, zunächst `canonical`.
4. Schließen zwei Geräte offline dieselbe Stunde ab, entstehen zwei Veröffentlichungen mit unterschiedlichen IDs.
5. Beim Sync werden beide **aufbewahrt**. Qupil vergleicht die öffentlichen Snapshots:
   - inhaltlich gleich → eine wird `superseded`, die andere bleibt `canonical`;
   - inhaltlich verschieden → beide werden `conflict`. Es wird **keine** stillschweigend ausgewählt.
6. Der Lehrer sieht einen Konflikt und wählt eine Fassung. Die andere bleibt als `superseded` in der Historie.
7. Solange der Konflikt offen ist, sieht der Schüler weiterhin die **letzte bestätigte** Veröffentlichung, nicht eine der beiden neuen.
8. Rückmeldungen zu einer später verworfenen Fassung bleiben erhalten, werden aber nicht als aktive Runde gewertet.

Damit gilt:

- Keine Veröffentlichung wird überschrieben.
- Kein „neuester Wert gewinnt“ auf Snapshot-Inhalten.
- Der Konflikt ist sichtbar und auflösbar.
- Der Schüler bekommt nie versehentlich eine unbestätigte Fassung.

**Korrekturen** folgen demselben Prinzip: neue Zeile, `kind = correction`, `corrects_id`, niemals Überschreiben. Zwei parallele Korrekturen werden genauso als Konflikt behandelt.

**Übephase:** Ich empfehle, die **Veröffentlichung pro Schüler als Übephase** zu verwenden. Die Rückmeldung wird über `publication_id` + `task_id` + `student_id` zugeordnet. Damit entfällt eine separate Phasentabelle. Eine normale Veröffentlichung ist die Runde; eine Korrektur ist keine neue Runde.

### 6.2 Enthalten Veröffentlichungen private Aufgaben und Punkte?

**Klare Antwort: Nein – nicht im öffentlichen Snapshot.**

Jede Veröffentlichung hat zwei getrennte, unveränderliche Snapshot-Felder:

| Feld | Inhalt | Verwendung |
|---|---|---|
| `public_snapshot` | Nur Aufgaben und Punkte, die dieser Schüler sehen darf. Keine privaten Einträge, keine fremden Schüler. | Schülerheft, Standard-PDF |
| `internal_snapshot` | Alle Aufgaben und Punkte dieses Schülers, einschließlich privater. | Internes Lehrerarchiv, Verlauf, Privat-PDF |

Wichtig:

- Die Filterung passiert **beim Schreiben** der Veröffentlichung, nicht erst beim Anzeigen.
- Der Schülerpfad liest ausschließlich `public_snapshot`. Er kennt keine `private`-Flags, die er falsch interpretieren könnte.
- Private Notizen und Vorbereitungstexte sind gar nicht Teil der Aufgaben-Snapshots. Das interne Archiv liest sie aus `note`/`plan`; das Standard-PDF filtert sie über die Notiz-Sichtbarkeit.
- Da Veröffentlichungen **pro Schüler** angelegt werden, enthält eine Zeile nie Daten anderer Gruppenmitglieder.
- Wird eine Aufgabe später privat, bleibt der alte öffentliche Snapshot historisch korrekt; der neue öffentliche Snapshot enthält sie nicht mehr. Der interne Snapshot dokumentiert die Änderung.
- Tests müssen beweisen: private Aufgabe/Punkt kommt weder im Booklet noch im Standard-PDF noch in einem fremden Schüler-Snapshot vor.

Das ist bewusst etwas mehr Speicher, aber deutlich sicherer als ein gemeinsamer Snapshot mit nachträglicher Filterung.

### 6.3 Genügt die Einstellung als dauerhafte UI-Präferenz?

**Ja.** Die Einstellung „Aufgaben verwenden“ kann vollständig als allgemeine, dauerhafte UI-Präferenz gespeichert werden. Die tatsächliche Aufgabenverfügbarkeit wird bei jeder Anzeige und Aktion aus dieser Präferenz und der bestehenden Schülerkopplung abgeleitet:

```text
tasksAvailable(student) = tasksEnabled || student.isCoupled
```

Das genügt, weil die Einstellung keine fachliche Aufgabe hat außer „diese Oberfläche zeigen oder nicht zeigen“. Sie muss insbesondere nicht wissen, welche Aufgaben existieren, in welchem Zustand sie sind, ob sie privat sind oder zu welcher Übephase sie gehören. Alle diese Fragen bleiben in der bestehenden Aufgaben-, Veröffentlichungs- und Rückmeldungslogik.

**Speicherung:** Der vorhandene `setting`-Speicher ist ausreichend. Er ist bereits für allgemeine, geräteübergreifende Einstellungen vorgesehen (`src/core/Schema.cpp`, `setting`; `DataService::setting()`/`setSetting()`). Ein Schlüssel wie `tasks_enabled` mit Fallback `true` genügt. Es ist keine Schemaänderung, keine Migration und keine neue Schülertabelle erforderlich. Die Präferenz wird nicht in `task`, `coupling`, `student` oder einer Stundenzeile dupliziert.

**Synchronisation:** Die Einstellung darf wie andere allgemeine Lehrkraft-Einstellungen über den normalen `setting`-Sync mitlaufen. Ein gleichzeitiges Umschalten auf zwei Lehrergeräten ist kein Datenkonflikt; es geht höchstens eine Präferenzentscheidung verloren und wird bewusst neu gesetzt. Es braucht dafür keinen Konfliktstatus und keine Veröffentlichungslogik.

**Was ausdrücklich nicht gespeichert wird:**

- kein Schalter pro Schüler,
- kein Schalter pro Unterrichtsstunde,
- kein Aufgabenstatus „ausgeblendet“,
- keine Änderung an `task.closed`, `feedback`, `assigned` oder einer Übephase,
- keine Markierung im Schülerheft oder in der Schüler-App.

**Vorrang der Kopplung:** `student.isCoupled` ist eine bestehende Eigenschaft und wird nur gelesen. Die Kopplung selbst ruft keine Veröffentlichungs-, Übephasen- oder Rückmeldungsfunktion auf. Wird ein Schüler neu gekoppelt, ändert sich ausschließlich die abgeleitete Sichtbarkeit. Eine vorher ausgeblendete Aufgabe bleibt im selben Zustand und wird nicht ohne ausdrücklichen Stundenabschluss veröffentlicht oder mit einer neuen Übephase versehen.

**Schülerbezogener Einstellungskontext:** Wird die Einstellung dort angezeigt, zeigt die UI für gekoppelte Schüler Ein, gesperrt und mit Hinweis. Das ist eine Darstellung von `isCoupled`, kein gespeicherter Schülerwert. Der globale Wert bleibt unverändert, damit die Einstellung für nicht gekoppelte Schüler weiter wirkt.

**Keine Hintertür:** Die Prüfung darf nicht nur `visible: false` sein. Jeder Aufgaben-Einstieg und jede Aufgabenaktion muss dieselbe Funktion verwenden, damit ein Tastaturweg, ein Deep Link oder ein alter QML-Aufruf die ausgeblendete Oberfläche nicht bedienen kann. Während der Übergangszeit verwenden alte und neue Aufgabenoberfläche dieselbe Regel; bei gekoppelten Schülern ist sie ohnehin immer wahr.

**Was unberührt bleibt:** Veröffentlichung, Übephasen, Rückmeldungen, Punkte, Häkchen, Verlauf, Notizen, Vorbereitung, Werke, Erinnerungen, Sync, internes Archiv und PDF-Fassungen. Die Einstellung ist kein Vertraulichkeitsfilter. Sie darf das interne Archiv nicht kürzen und keine privaten Inhalte sichtbar machen. Aufgabenbezogene Verlaufszeilen werden bei ausgeblendeter Oberfläche nicht gerendert; die Daten bleiben erhalten. Die konkrete Darstellung eines dann nur noch ausgeblendete Aufgaben enthaltenden Verlaufseintrags bleibt `O-11`.

**Ergebnis:** Die gewählte Lösung ist ausreichend und erzeugt keine zweite Aufgabenlogik. Sie ist eine einzige abgeleitete Sichtbarkeitsregel vor der vorhandenen Aufgabenoberfläche. Die Risiken entstehen nur, wenn diese Regel versehentlich in die Publikations-, Phasen- oder Archivlogik eindringt oder wenn neben ihr ein zweiter, schülerspezifischer Schalter eingeführt wird.

---

## 7. Strategie zur Bewahrung der über zehn Jahre alten Daten

### 7.1 Bestand aufnehmen, ohne echte Daten zu offenbaren

Vor jeder Migration:

- Zähle pro Tabelle: Schüler, Unterricht, Mitgliedschaften, Notizen, Werke, Aktivitäten, Vorspiele, Aufgaben, Planungen, Archive.
- Ermittle Datumsbereiche (früheste/letzte Note, Werk, Aufgabe).
- Prüfe `meta.imported_from`, `imported_revision`, `imported_at`, `imported_copy`: Wurde Qupil 1.x tatsächlich importiert? Existiert die Sicherungskopie?
- Prüfe, ob es Notizen/PDFs gibt, die nur in alten `student_archive`-Einträgen liegen.
- Der Bericht enthält nur Zahlen, Datumsbereiche und Hashes – keine Namen und keine Notiztexte.

### 7.2 Sicherung und Wiederherstellung

Vor jeder echten Migration:

1. Datenbank schließen, WAL/SHM berücksichtigen.
2. Vollständige Kopie der Qupil-2-Datenbank anlegen, z. B. `backups/before-practice-model-<Zeitstempel>.db`.
3. `PRAGMA integrity_check` ausführen.
4. Kopie read-only öffnen und Tabellenzahlen vergleichen.
5. SHA-256 der Sicherung notieren.
6. Sicherung zusätzlich außerhalb des App-Ordners ablegen.
7. Die vorhandene Qupil-1.x-Sicherung `backups/qupil1-*.db` mit sichern.
8. Wiederherstellung an einem separaten Profil testen: Sicherung zurückkopieren, alte App-Version öffnen, Zahlen prüfen.

Zusätzlich: Vor der Migration für jeden Schüler ein **vollständiges Archiv/PDF** mit dem verbesserten Archivgenerator erzeugen. Das ist die menschenlesbare Rückfallkopie, auch wenn die Datenbank einmal nicht mehr geöffnet werden kann.

### 7.3 Kopieren statt verschieben

Die Migration darf historische Tabellen nicht umschreiben:

- `note`, `piece`, `membership`, `activity`, `event`, `student_archive` bleiben inhaltlich unangetastet.
- Neue Tabellen bekommen Kopien/Verweise.
- `note`/`plan` erhalten nur zusätzliche Verknüpfungen (`session_id`); der Inhalt bleibt.
- `piece` erhält später nur zusätzliche Felder; Titel/Komponist bleiben.
- `task` bleibt als Altbestand erhalten; neue Aufgaben werden kopiert.
- Die neue Archivgenerierung liest **alte und neue Tabellen** und dedupliziert über `legacy_task_id`/Original-IDs.

Damit bleibt bei einem Fehler der alte Bestand vollständig nutzbar.

### 7.4 Alte Qupil-1.x-Archive

- Alte `student_archive`-Einträge bleiben unverändert erhalten.
- `ArchiveFormat` macht sie lesbar; die Konvertierung ist eine Darstellungsänderung, keine Inhaltslöschung. Vorher wird eine Sicherung angelegt.
- Ein neues Schülerarchiv kann alte Archive nur aufnehmen, wenn eine verlässliche Zuordnung möglich ist. Da der Import keine Schüler-ID mitgibt, empfehle ich:
  - exakte Namensübereinstimmung nur bei **eindeutigem** Treffer automatisch verknüpfen,
  - bei mehreren gleichnamigen Altarchiven **nicht** automatisch verknüpfen, sondern im Archiv als „weitere gleichnamige Altarchive vorhanden“ nennen,
  - alte Archive in der Archivliste weiterhin separat öffnen können.
- Kein Datum erfinden: Wenn `archived_on` leer ist, heißt es „Datum unbekannt“.

### 7.5 Migrationstests mit langen Verläufen

Neue Fixtures mit erfundenen Daten:

- **Qupil-1.x-Langzeitfixture:** 2014–2026, mehrere Schüler, zwei Einzelunterrichte, eine Gruppe, über 200 Notizen, 30 Werke, beendete Mitgliedschaften, Aktivitäten, Vorspiele, Bibliothek, Erinnerungen, zwei alte Archive.
- **Qupil-2-Beta-Fixture:** Schema 8 mit Planungen, Aufgaben, Hinweisen, offenen/geschlossenen Aufgaben, verbundenen Unterrichtstagen, Gruppenkopien und alten Feedback-Rohdaten.
- **Messy-Fixture:** die vorhandenen `LegacyFixture::messyData()`-Fälle mit kaputten Daten, unlesbaren Daten, verwaisten Datensätzen.

Abnahmeprüfungen:

- Importzahlen und Datumsbereiche stimmen.
- Alle Notiztexte, Werk-Titel und Aufgabentitel sind im neuen Archiv als Textmenge enthalten.
- Alte Archive bleiben lesbar; Textproben bleiben erhalten.
- Keine fremden Schülerdaten im Archiv eines Schülers.
- Keine erfundenen Daten.
- Migration ist idempotent; zweiter Lauf erzeugt keine Duplikate.
- Alte Tabellen sind nach der Migration unverändert.
- Sicherung lässt sich wiederherstellen; Zahlen stimmen.

Für echte Daten: **Trockenlauf auf einer Kopie** mit datenneutralem Bericht, dann erst die echte Migration nach ausdrücklicher Freigabe.

---

## 8. Kleinschrittige Implementierungsplanung

Die Reihenfolge folgt deinem Vorschlag. Der einzige technische Eingriff in die Reihenfolge: **Schritt 1 bleibt ohne Schemaänderung**. Die neuen Tabellen kommen in einem strukturellen Schritt, aber die Datenmigration und die UI-Aktivierung bleiben getrennt.

**Warum ein struktureller Schema-Schritt statt vieler kleiner Schema-Versionen?**  
Bei nur drei Lehrergeräten ist jede zusätzliche Schema-Version eine weitere koordinierte Update-Runde und ein weiteres Einweg-Risiko. Ein leeres strukturelles Gerüst in Schema 9 ist harmlos; die historischen Tabellen werden nicht angefasst. Die eigentliche Migration und Nutzung erfolgt trotzdem schrittweise. Wenn ihr lieber mehrere Schema-Versionen wollt, ist das möglich; ich empfehle aber die geringere Anzahl koordinierter Updates.

---

### Schritt 1 – Bestehende Daten sichtbar machen, Archiv und Löschen absichern

**Noch kein neues Datenmodell. Keine echte Datenmigration.**

#### Was konkret implementiert wird

1. **Archivgenerator erweitern** (`DocumentService::studentArchiveHtml`):
   - Notizen und Notizblöcke,
   - Unterricht/Mitgliedschaften,
   - Werke,
   - Aktivitäten,
   - Aufgaben der Beta-Tester (Titel, Punkte/Hinweise, offen/geschlossen, Roh-Rückmeldungen),
   - Planungen/Vorbereitungen,
   - Schülerfragen und Gelesen-Status,
   - Leihinstrument- und Bibliotheksinformationen,
   - Vorspielteilnahmen,
   - Stammdaten/Kontakte,
   - alte Qupil-1.x-Archive als klar gekennzeichneter Anhang, wenn eindeutig zuordenbar.
2. **Archivierung ehrlich machen:**
   - `archiveStudent()` meldet Fehler,
   - vorhandenes Archiv wird nur bei erfolgreichem Update als erfolgreich gemeldet,
   - Zurücklesen und Hash-/Größenprüfung.
3. **Löschablauf aus QML in C++ verlagern:**
   - `archiveAndDelete(studentId)`:
     1. Archiv erzeugen,
     2. Erfolg prüfen,
     3. Kopplung beenden,
     4. nur bei bestätigtem Erfolg löschen,
     5. sonst Zustand „Entkopplung ausstehend“ oder Fehler.
   - Lokaler Wiederholungszustand in `meta` (noch keine neue Tabelle).
   - Kein Erfolgstoast vor bestätigtem Abschluss.
4. **Löschkaskade reparieren:**
   - `deleteStudent()` berücksichtigt Aufgaben, Pläne, Notizen, Werke, Kopplung, Erinnerungen, Bibliotheksausleihen.
   - `endMembership()` prüft Aufgaben als erhaltenswerten Inhalt.
5. **Direktes Löschen absichern:**
   - Entweder auch über den Archiv-/Löschablauf führen oder klar als „ohne Archiv“ kennzeichnen und nur nach ausdrücklicher Bestätigung zulassen. Empfehlung: alle Löschwege über den geschützten Ablauf.

#### Was danach getestet und ausprobiert werden kann

- Ein Schüler mit **nur Aufgaben und ohne Notizen** bekommt ein vollständiges Archiv.
- Ein Schüler mit zehn Jahren Notizen/Werken/Unterricht bekommt ein vollständiges Archiv.
- Ein Qupil-1.x-Altarchiv bleibt lesbar.
- Archivfehler → kein Löschen, verständliche Meldung.
- Kopplung nicht erreichbar → Schüler bleibt, „Entkopplung ausstehend“, späterer Wiederholungsversuch.
- Löschfehler → kein Erfolgstoast, Schüler bleibt.

#### Welche bisherigen Funktionen unverändert bleiben müssen

- Notizen, Planung, Werke, Aufgaben, Erinnerungen, Kopplung, Sync, PDF-Einzelausgabe.
- Keine Schemaänderung, keine neue Aufgabenlogik, keine neue Schüler-App.

#### Welche Altdaten geprüft werden

- Alle aktuellen Tabellen: Notizen, Werke, Unterricht, Aufgaben, Planungen, Fragen, Bibliothek, alte Archive.
- Qupil-1.x-Importzahlen und Datumsbereiche.
- Alte `student_archive`-Einträge: lesbar, Text erhalten, kein Datum erfunden.

#### Automatisierte und manuelle Tests

- Unit-/UI-Tests: Archivinhalt, Aufgaben-only, Archivfehler, Löschfehler, Kopplungsfehler.
- Fixture mit langem Verlauf.
- Manuell auf einer **Kopie** echter Daten: ein Archiv erzeugen, PDF öffnen, mit alten Daten vergleichen.
- Keine echten Daten in automatisierten Tests.

#### Wann echte Datenmigration erforderlich?

**Keine.** Nur Codeänderungen. Vor Tests mit echten Daten: Sicherung und Kopie.

#### Rückfall

- Build zurücknehmen; Daten bleiben unverändert, außer der Nutzer hat bewusst gelöscht.
- Vorher Sicherung; bei Bedarf Datenbank zurückkopieren.

---

### Schritt 2 – Unterrichtskarten und konkrete Stunden einführen

**Erste Schema- und Datenmigration. Danach noch keine neue Aufgaben-/Phasenlogik.**

#### Was konkret implementiert wird

1. **Schema 9 strukturell:**
   - `teaching_area`, `teaching_card`, `card_unit`, `lesson_session`,
   - `note.session_id`, `plan.session_id`,
   - optional reservierte Felder für spätere Schritte (z. B. `note.visibility`, `main_task.variant_of`), aber noch nicht benutzt.
2. **Datenmigration:**
   - Ein Bereich/eine Karte pro bestehendem Unterricht,
   - `shared_key`-Verbindungen werden zu einer gemeinsamen Karte,
   - konkrete Stunden aus vorhandenen Notiz-, Plan- und Aufgabendaten,
   - Notizen/Pläne werden mit `session_id` verknüpft; Inhalte bleiben unverändert.
3. **Neue Karten-/Stunden-UI hinter einem lokalen Feature-Flag.**
   - Verbinden/Trennen über Karten.
   - Terminverschiebung erhält die Stundenidentität.
   - Alte Notiz-/Plan-UI bleibt vollständig nutzbar.

#### Was danach getestet und ausprobiert werden kann

- Montag/Donnerstag verbinden und trennen.
- Eine Stunde verschieben; Notiz und Vorbereitung bleiben.
- Zwei Stunden am selben Tag getrennt dokumentieren.
- Alte Notizen und Planungen erscheinen weiterhin.
- Werke, Aufgaben, Kopplung und Sync unverändert.

#### Welche bisherigen Funktionen unverändert bleiben müssen

- Notizeditor, Planeditor, Werke, Aufgaben (alt), Kopplung, Erinnerungen, Vorspiele, PDF.
- Die neue Karten-UI darf die alte Notizführung nicht verdrängen.

#### Welche Altdaten geprüft werden

- Qupil-1.x-Unterricht und Mitgliedschaften, auch beendete.
- Qupil-1.x-Notizen und Werke.
- Qupil-2-Planungen.
- Verbundene Unterrichtstage (`shared_key`).
- Datumsbereiche und unlesbare Datumsangaben.

#### Automatisierte und manuelle Tests

- Migrationstest mit langem Verlauf.
- Kartenverbindung/-trennung, Datumskorrektur, zwei Stunden am selben Tag.
- Notiz speichern, Planung speichern, alte Inhalte sichtbar.
- Manuell: einen typischen Schüler mit zwei Unterrichtstagen öffnen.

#### Wann echte Datenmigration erforderlich?

**Ja, erste echte Migration.** Vorher: Schritt 1 abgeschlossen, vollständiges Archiv, Sicherung, Trockenlauf, alle Lehrergeräte aktualisiert.

#### Rückfall

- Sicherung vor Schema 9 zurückspielen, alte App-Version öffnen.
- Feature-Flag aus; alte Tabellen bleiben vollständig.
- Nach Schema 9 ist ein Downgrade ohne Sicherung nicht möglich; deshalb Sicherung verpflichtend.

---

### Schritt 3 – Dauerhafte Hauptaufgaben, Punkte und Einstellung „Aufgaben verwenden“

**Noch keine Veröffentlichung, keine Übephasen, keine neue Schüler-App. Die Einstellung ist eine reine UI-Präferenz und wird hier eingeführt, weil es nun eine neue Aufgabenoberfläche gibt, die sie steuern kann.**

#### Was konkret implementiert wird

1. Neue Tabellen (im strukturellen Schema bereits angelegt):
   - `main_task`, `task_recipient`, `task_point`, `point_state`.
2. **Datenmigration der Beta-Aufgaben:**
   - `task.title` → `main_task.title`,
   - `task.hints` → `task_point` (jede Zeile ein Punkt),
   - `task.position` → Reihenfolge,
   - `task.closed` → Empfängerzustand „erledigt“,
   - `kind` bleibt,
   - Gruppenkopien mit gleichem `group_key` werden eine gemeinsame Aufgabe mit mehreren Empfängern; bei abweichenden Texten entstehen getrennte Aufgaben (später Varianten).
3. **Beta-Rückmeldungen:**
   - **nicht** in neue Runden übernehmen.
   - Rohdaten bleiben in `task.feedback` und werden im Archiv als „Rückmeldung aus der Beta, nicht in neue Runden übernommen“ ausgewiesen.
4. **Neue Aufgaben-/Punkt-UI hinter Flag:**
   - Punkte hinzufügen, bearbeiten, sortieren, einzeln abhaken,
   - „dran“,
   - Pause/Wiederaufnahme,
   - Privatheit für Aufgabe/Punkt,
   - Gruppen: individuelle Zustände und Häkchen.
5. **Werke bleiben unverändert.** Eine Aufgaben-Werk-Verknüpfung kommt später; historische Werke werden nicht angefasst.
6. **Allgemeine Einstellung „Aufgaben verwenden“ (D-36):**
   - Schalter im allgemeinen Einstellungsbereich, Standard Ein, Speicherung über den vorhandenen `setting`-Speicher (kein neues Schema, keine Migration),
   - eine gemeinsame Funktion `tasksAvailable(student) = tasksEnabled || student.isCoupled`,
   - alle alten und neuen Aufgaben-Einstiege und -Aktionen verwenden diese Funktion; keine zweite Sichtbarkeitsregel,
   - bei gekoppelten Schülern ist die Aufgabenoberfläche immer verfügbar; ein schülerbezogener Kontext zeigt Ein, gesperrt und mit Hinweis,
   - Umschalten schreibt nur die Präferenz und verändert keine Aufgaben-, Veröffentlichungs-, Übephasen-, Rückmeldungs- oder Archivdaten,
   - das interne Archiv und die PDF-Ausgabe bleiben unverändert vollständig.

#### Was danach getestet und ausprobiert werden kann

- Jonas’ lange Aufgabe mit mehreren Punkten.
- Mia: viele kleine Aufgaben, einzelne Häkchen, keine „Alle abhaken“-Funktion.
- Gruppe: gemeinsame Aufgabe, individuelle Häkchen/Zustände.
- Pause/Wiederaufnahme; kein automatisches Wiederaufnehmen.
- Private Aufgabe/Punkt: im Arbeitsstand sichtbar, nicht im Schülerheft (Schülerheft noch alt).
- Alte Aufgaben bleiben im Altbestand und im Archiv sichtbar.
- „Aufgaben verwenden“ Ein/Aus bei einem nicht gekoppelten Schüler mit vorhandenen laufenden, pausierten und abgeschlossenen Aufgaben: vollständiges Ausblenden, unveränderte Daten, Wiederanzeige des vorherigen Stands.
- Gekoppelter Schüler bei allgemeiner Einstellung Aus: Aufgabenoberfläche bleibt, schülerbezogener Schalter ist Ein/gesperrt und erklärt den technischen Zwang.
- Neue Kopplung: Aufgabenoberfläche erscheint, aber keine Veröffentlichung und keine neue Übephase.

#### Welche bisherigen Funktionen unverändert bleiben müssen

- Notizen, Planung, Werke, Erinnerungen, Kopplung, Sync.
- Alte Aufgaben-UI und Booklet bleiben zunächst funktionsfähig; die neue UI ist opt-in. Beide verwenden für die Sichtbarkeit dieselbe D-36-Regel.
- Keine Änderung an historischen Werken.
- Notiz- und Vorbereitungsablauf bleiben ohne Aufgabe und unabhängig von der Einstellung nutzbar.

#### Welche Altdaten geprüft werden

- Beta-Aufgaben: Titel, Hinweise, Reihenfolge, offen/geschlossen, Gruppenkopien.
- Beta-Feedback: Rohdaten vorhanden, nicht als aktive Runde.
- Qupil-1.x-Werke: unverändert.
- Keine Qupil-1.x-Aufgaben (Schema kennt keine).

#### Automatisierte und manuelle Tests

- Migration: Anzahl Aufgaben/Punkte, Textvergleich, Gruppenkopien, Positionen.
- Identität: Textänderung/Umordnen ändert keine IDs.
- Häkchen einzeln setzen/entfernen; Aufgabe schließt nicht automatisch.
- Gruppe: individuelle Zustände, gemeinsame Aufgabe.
- Privatheit: Filterung im späteren Booklet vorbereiten.
- D-36: Standard Ein; Aus bei nicht gekoppeltem Schüler blendet alle Aufgabenbedienelemente auch bei vorhandenen Aufgaben aus; Daten, IDs, Zustände, Rückmeldungen und Verläufe bleiben unverändert; Wiedereinschalten zeigt denselben Stand; gekoppelter Schüler bleibt verfügbar; schülerbezogener Schalter ist Ein/gesperrt mit Hinweis; neues Koppeln erzeugt keine Veröffentlichung und keine Übephase; Notizablauf bleibt unverändert; Archiv/PDF bleiben vollständig.
- Manuell: zwei Beta-Testdatensätze öffnen und mit alten Aufgaben vergleichen; einen nicht gekoppelten Schüler mit vorhandenen Aufgaben ein- und ausschalten.

#### Wann echte Datenmigration erforderlich?

**Ja, Aufgabenmigration.** Keine neue Schema-Version, aber Datenkopie. Vorher Sicherung; alte `task`-Tabelle bleibt unangetastet. Für die Einstellung selbst ist keine Inhaltsmigration erforderlich: Der Schlüssel `tasks_enabled` wird beim ersten Lesen mit Fallback `true` gelesen und erst beim bewussten Umschalten geschrieben.

#### Rückfall

- Sicherung vor Aufgabenmigration zurückspielen.
- Feature-Flag aus; alte Aufgaben-UI weiter nutzen.
- Neue Tabellen können notfalls geleert und die Migration erneut ausgeführt werden; die alten Daten bleiben.

---

### Schritt 4 – Stundenabschluss, Veröffentlichungen, Übephasen und Historie

**Noch keine neue Schüler-App. Zuerst nur Lehrer-seitig prüfen.**

#### Was konkret implementiert wird

1. **Veröffentlichung pro Schüler:**
   - `publication` mit `session_id`, `student_id`, `card_id`, `kind`, `at`, `status`, `public_snapshot`, `internal_snapshot`, `corrects_id`.
2. **Übephase = Veröffentlichung:**
   - Rückmeldung wird über `publication_id` + `task_id` + `student_id` gespeichert.
   - Keine separate Phasentabelle.
3. **Stundenabschluss:**
   - Statusänderungen zuerst,
   - aktive sichtbare Aufgaben ermitteln,
   - pro Schüler eine Veröffentlichung erzeugen,
   - keine Veröffentlichung für geplante/pausierte/private/erledigte Aufgaben,
   - idempotent bei lokal bereits vorhandener Veröffentlichung.
4. **Konfliktstrategie** wie in Abschnitt 6.1.
5. **Cutover-Veröffentlichung nur für bereits tatsächlich veröffentlichte Beta-Aufgaben** (insbesondere gekoppelte Schüler, deren Aufgaben im Schülerheft standen):
   - einmalig pro Karte/Schüler,
   - enthält nur den bereits veröffentlichten Stand, keine unveröffentlichten Entwürfe und keine privaten Inhalte,
   - keine Rückmeldungsrunde,
   - für nicht gekoppelte Schüler sowie für ausgeblendete oder unveröffentlichte Aufgaben wird **keine** Cutover-Veröffentlichung erzeugt; sie bleiben Arbeitsstand,
   - ab dem nächsten echten Abschluss beginnt eine neue Runde.
   - Damit löst weder die Migration noch eine spätere Kopplung eine Erstveröffentlichung aus, die nach D-25 einen ausdrücklichen Stundenabschluss benötigt.
6. **Historie/Korrektur:**
   - Verlauf aus Veröffentlichungen,
   - Korrektur als neue Veröffentlichung ohne neue Runde,
   - Original bleibt.
7. **Lehrer-Vorschau des Schülerhefts** aus `public_snapshot`, noch keine neue Schüler-App.
8. **D-36 bleibt außerhalb der Publikationslogik.** Der Stundenabschluss liest weder `tasks_enabled` noch eine Sichtbarkeitsregel. Eine ausgeblendete Aufgabe wird nicht veröffentlicht, weil sie ausgeblendet ist; eine sichtbare Aufgabe wird nicht allein dadurch veröffentlicht, dass die Einstellung Ein ist. Maßgeblich bleiben D-10, D-25 und D-31.

#### Was danach getestet und ausprobiert werden kann

- Stunde abschließen; Veröffentlichung und Historie entstehen.
- Zweiter Abschluss derselben Stunde: keine zweite Runde.
- Pausierte Aufgabe: keine neue Runde; wieder aufgenommene: neue Runde.
- Gruppe mit Abwesenheit: alle aktiven Mitglieder erhalten ihre Veröffentlichung.
- Private Aufgabe/Punkt: nicht im öffentlichen Snapshot.
- Korrektur: Original bleibt, keine neue Runde.
- Zwei Geräte offline: Konflikt statt stiller Überschreibung (im Test mit zwei Stores).
- Schülerheft-Vorschau zeigt nur `public_snapshot`.
- D-36: Eine ausgeblendete Aufgabe bleibt unveröffentlicht; das Einschalten der Einstellung veröffentlicht sie nicht; das Koppeln eines Schülers veröffentlicht sie nicht und startet keine Übephase; nur der ausdrückliche Stundenabschluss nach D-10/D-25/D-31 verändert den veröffentlichten Stand.

#### Welche bisherigen Funktionen unverändert bleiben müssen

- Notizen, Planung, Werke, Erinnerungen, Kopplung, Sync.
- Alte Aufgaben-UI und altes Booklet bleiben, solange Schritt 5 nicht freigegeben ist.
- Keine Änderung an historischen Daten.

#### Welche Altdaten geprüft werden

- Beta-Aufgaben und Cutover-Stand.
- Rohdaten alter Beta-Rückmeldungen.
- Qupil-1.x-Notizen/Werke/Unterricht.
- Keine Migration alter Feedback-Runden.

#### Automatisierte und manuelle Tests

- D-10/D-11/D-26/D-31-Fälle.
- Zwei-Stores-Konflikt, identische Snapshots, Korrektur.
- Privat-/Öffentlich-Trennung.
- Historie und Originalstand.
- D-36: Umschalten und Koppeln lösen keine Veröffentlichung, keine neue Übephase und keinen Feedback-Reset aus; der veröffentlichte Stand und die Rückmeldungszuordnung bleiben unverändert.
- Manuell: eine Stunde abschließen, Verlauf prüfen, zwei Geräte simulieren.

#### Wann echte Datenmigration erforderlich?

**Keine neue Inhaltsmigration.** Cutover-Veröffentlichungen werden erzeugt; alte Rückmeldungen bleiben Rohdaten. Vorher Sicherung.

#### Rückfall

- Feature-Flag aus; altes Booklet und alte Aufgaben-UI weiter nutzen.
- Veröffentlichungen bleiben ungenutzt; keine Datenverluste.
- Bei Bedarf Sicherung zurückspielen.

---

### Schritt 5 – Schüler-App kontrolliert umstellen

**Nur wenige Testschüler. Kein Dauerbetrieb alter Versionen.**

#### Was konkret implementiert wird

1. **Booklet-Format 2** mit:
   - Karten,
   - Aufgaben und Punkten,
   - Veröffentlichungs-ID als `assigned`,
   - getrennten öffentlichen Daten.
2. **Neue Schüler-App „Das läuft“:**
   - Liste nach Karten,
   - Punkte,
   - aktuelle Rückmeldung,
   - pausiert/erledigt nachrangig.
3. **Neue Kopplungen für die Testschüler:**
   - alte Kopplung beenden,
   - neuer Ordner/neuer Link/neuer Schlüssel,
   - alte App kann nicht mehr auf das neue Heft zugreifen.
4. **Alte Feedback-Dateien werden ignoriert.** Keine Übernahme in neue Runden.
5. **Mindestversion:** neue Schüler-App mit Format 2. Koordiniertes Update der Testgeräte.
6. **D-36 beim Kopplungswechsel:** Eine neue Kopplung schaltet nur die abgeleitete Aufgabenverfügbarkeit ein. Sie darf keine Veröffentlichung erzeugen, keine bestehende Aufgabe neu veröffentlichen und keine Übephase starten. Die erste neue Runde entsteht erst durch den nächsten ausdrücklichen Stundenabschluss.

#### Was danach getestet und ausprobiert werden kann

- Ein Testschüler scannt den neuen Link und sieht „Das läuft“.
- Punkte und Rückmeldungen erscheinen richtig.
- Alte App zeigt „App aktualisieren“ oder kann den neuen Link nicht lesen.
- Keine privaten Inhalte im Heft.
- Rückmeldung wird der richtigen Veröffentlichung zugeordnet.
- Fehlerfall: altes Feedback wird nicht übernommen.
- Ein zuvor nicht gekoppelter Schüler mit ausgeblendeter, noch unveröffentlichter Aufgabe wird gekoppelt; die Aufgabenoberfläche erscheint, aber die Aufgabe bleibt unveröffentlicht und ohne neue Übephase, bis ein ausdrücklicher Stundenabschluss erfolgt.
- Ein bereits veröffentlichter Stand eines gekoppelten Beta-Schülers wird durch die Cutover-Veröffentlichung erhalten; unveröffentlichte Entwürfe und private Inhalte gelangen nicht in den öffentlichen Snapshot.

#### Welche bisherigen Funktionen unverändert bleiben müssen

- Alle Lehrerdaten, Notizen, Planungen, Werke, Aufgaben, Historie.
- Kopplung für nicht migrierte Testschüler bleibt zunächst alt.
- Keine Änderung an historischen Daten.

#### Welche Altdaten geprüft werden

- Keine historischen Schülerdaten für die App.
- Nur Testdaten und die neue Veröffentlichung.
- Alte Rückmeldungen bleiben im Archiv, nicht im neuen Heft.

#### Automatisierte und manuelle Tests

- `tst_booklet`, `tst_studentapp`, `tst_teacherside` mit Format 2.
- Fake-Nextcloud.
- Echte Geräte: ein iPhone/ein Android-Gerät, ein Testschüler.
- Manuell: neuer Link, neue Runde, Rückmeldung, Echo.
- Klare Abbruchbedingung: bei Problemen zurück zur alten Kopplung.

#### Wann echte Datenmigration erforderlich?

**Keine Datenmigration.** Nur Kopplungswechsel für die wenigen Testschüler.

#### Rückfall

- Alte Kopplung und alter Link bleiben bestehen, bis die neue App nachweislich funktioniert.
- Bei Problemen: alte Lehrer-Datenbank/alten Build zurück, Testschüler wieder mit altem Link verbinden.
- Alte Rückmeldungen müssen nicht gerettet werden; sie bleiben im Archiv.

---

### Schritt 6 – PDF-Varianten, sichere Entkopplung, vollständige Regression

#### Was konkret implementiert wird

1. **Notiz-Sichtbarkeit:**
   - `note.visibility` (normal/„Nur für mich“),
   - optional `private_blocks` für spätere Blockmarkierungen.
2. **Zwei PDF-Fassungen:**
   - Standard aus `public_snapshot` und normalen Notizen,
   - Privat aus `internal_snapshot`, privaten Notizen und Vorbereitungstexten,
   - Kennzeichnung „LEHRERINTERN – MIT PRIVATEN NOTIZEN“ auf Titelseite und jeder Seite,
   - Dateiname erkennbar,
   - jede private Textstelle gekennzeichnet,
   - Standard-Export mit Hinweis auf ältere unmarkierte Notizen.
3. **Dauerhafter Löschauftrag:**
   - `deletion_job` mit Zuständen,
   - `coupling.end_state` für „Entkopplung ausstehend“,
   - Wiederholung bei Verbindung,
   - Mehrgeräte-Sync,
   - Schreibschutz während offener Löschung.
4. **D-36 bleibt aus dem PDF- und Archivfilter heraus.** Die Einstellung darf das interne Archiv nicht kürzen und keine Aufgaben aus der Standard- oder Privatfassung entfernen. Sie ist weder ein Vertraulichkeitsfilter noch ein Ersatz für die Notizmarkierung „Nur für mich“.
5. **Vollständige Regression** und Freigabe.

#### Was danach getestet und ausprobiert werden kann

- Zwei PDF-Fassungen für einen Schüler mit privaten und normalen Notizen.
- Private Aufgabe/Punkt nur im internen Archiv/Privat-PDF.
- Löschung mit Cloud-Ausfall: Schüler bleibt, Status sichtbar, späterer Erfolg.
- Löschung auf zweitem Gerät sichtbar.
- „Aufgaben verwenden“ Aus verändert weder das interne Archiv noch die PDF-Fassungen; beim Wiedereinschalten ist der Aufgabenstand unverändert.
- Alle bisherigen Funktionen.

#### Welche bisherigen Funktionen unverändert bleiben müssen

- Alle historischen Daten und Archive.
- Notizen, Planung, Werke, Aufgaben, Kopplung, Sync.
- Alte Archive bleiben lesbar.

#### Welche Altdaten geprüft werden

- Alte Notizen: standardmäßig normal, keine nachträgliche Einzelfreigabe.
- Alte Archive: `format_version = 0`, keine erfundene Filterung.
- Alle Langzeit-Fixtures erneut.

#### Automatisierte und manuelle Tests

- PDF-Inhalt, Filterung, Seitenkennzeichnung, Dateiname.
- D-36: Aus kürzt weder internes Archiv noch PDF; private Inhalte bleiben nur in der Privatfassung; Aufgabenstand nach Ein/Aus unverändert.
- Löschzustände, Retry, Mehrgeräte.
- Vollständige `ctest`-Suite, UI-Tests, QML-Smoke.
- Android/iOS/Desktop: PDF teilen, speichern, Drucken.
- Manuell: echte Geräte, echte Nextcloud, ein Testschüler.

#### Wann echte Datenmigration erforderlich?

**Ja, aber nur strukturell:** neue Archiv-/Löschfelder. Keine Inhaltsumschreibung. Alte Notizen/Archive bleiben.

#### Rückfall

- Sicherung vor Schema-Änderung.
- Feature-Flag für PDF-Fassungen.
- Alter Löschweg bleibt bis zur Abnahme; danach alter Weg entfernt.
- Bei Problemen: Sicherung zurück, alte App.

---

## 9. Kleinster sinnvoller erster Implementierungsschritt

### Ziel

**Historische Daten sichtbar machen und Löschen sicher machen – ohne neues Datenmodell.**

### Umfang

1. `studentArchiveHtml()` um alle vorhandenen Daten erweitern:
   - Aufgaben der Beta-Tester,
   - Planungen,
   - Fragen/Gelesen-Status,
   - Bibliothek/Leihinstrumente,
   - Vorspielteilnahmen,
   - alte Qupil-1.x-Archive als Anhang, wenn eindeutig.
2. `archiveStudent()` prüft Erfolg und meldet Fehler.
3. C++-Ablauf `archiveAndDelete()`:
   - Archiv → prüfen → Kopplung beenden → löschen,
   - bei Fehler kein Löschen,
   - lokaler Wiederholungszustand.
4. Löschkaskade reparieren:
   - Aufgaben, Pläne, Notizen, Werke, Kopplung, Erinnerungen, Ausleihen.
5. Direktes Löschen über denselben Schutz führen oder klar kennzeichnen.

### Abnahmekriterien

1. **Aufgaben-only:** Ein Schüler ohne freie Notizen, aber mit Aufgaben und Punkten, erhält ein Archiv mit allen Aufgaben, Punkten, Reihenfolgen und offen/geschlossen.
2. **Langzeit:** Ein Schüler mit zehn Jahren Notizen, Werken, Unterricht und Aktivitäten erhält ein Archiv, in dem alle vorhandenen Notizdaten, Werk-Titel und Unterrichtszeiträume vorkommen.
3. **Altes Archiv:** Ein Qupil-1.x-Archiv bleibt lesbar; Textproben bleiben erhalten; kein Datum wird erfunden.
4. **Archivfehler:** Wird das Schreiben des Archivs simuliert zum Fehlschlagen gebracht, bleibt der Schüler bestehen; es erscheint keine Erfolgsmeldung.
5. **Kopplungsfehler:** Kann die Kopplung nicht beendet werden, bleibt der Schüler bestehen; Zustand „Entkopplung ausstehend“; späterer Wiederholungsversuch.
6. **Löschfehler:** Schlägt das Löschen fehl, bleibt der Schüler bestehen; keine irreführende Rücknavigation.
7. **Sicherung:** Vor dem Test mit echten Daten existiert eine geprüfte Sicherung; die Wiederherstellung wurde an einem separaten Profil getestet.
8. **Keine Schemaänderung:** Alte App, Sync und alle bisherigen Funktionen bleiben unverändert.
9. **Keine echten Daten in Tests:** Alle automatisierten Tests verwenden erfundene Daten.
10. **Manuell:** Ein echtes Altarchiv und ein neues Archiv werden geöffnet und stichprobenartig verglichen.

### Was ausdrücklich noch nicht enthalten ist

- keine Unterrichtskarten,
- keine neuen Aufgaben/Phasen,
- keine Einstellung „Aufgaben verwenden“ (sie wird erst mit der neuen Aufgabenoberfläche in Schritt 3 wirksam),
- keine Schüler-App-Änderung,
- keine PDF-Fassungswahl,
- keine Schema-Migration.

Das ist der kleinste Schritt mit dem größten unmittelbaren Schutz für die historischen Daten.

---

## 10. Test- und Migrationsstrategie im Überblick

### 10.1 Automatisierte Tests

| Bereich | Testinhalt |
|---|---|
| Archiv | Aufgaben-only, Langzeitverlauf, alte Archive, fremde Schüler, Privatfilter |
| Löschen | Archivfehler, Kopplungsfehler, Löschfehler, Wiederholung, Kaskade |
| Migration | Qupil-1.x-Langzeitfixture, Qupil-2-Beta-Fixture, Messy-Daten, Idempotenz |
| Karten/Stunden | Verbinden/Trennen, Datumskorrektur, zwei Stunden am selben Tag |
| Aufgaben/Punkte | Identität, Reihenfolge, Häkchen, Pause, Gruppe, Privatheit |
| Veröffentlichung | Abschluss, Wiederholung, Gruppe/Abwesenheit, Korrektur, Konflikt |
| Privatsphäre | `public_snapshot` ohne private Inhalte, `internal_snapshot` vollständig, keine fremden Schüler |
| Schüler-App | Format 2, Karten, Punkte, Rückmeldung, altes Feedback wird ignoriert |
| PDF | Standard/Privat, Kennzeichnung, Dateiname, alte Archive |
| Einstellung „Aufgaben verwenden“ | Standard Ein; Aus bei nicht gekoppeltem Schüler mit vorhandenen Aufgaben; gekoppelter Vorrang; gesperrte Ein-Anzeige mit Hinweis; neue Kopplung ohne Veröffentlichung/Phase; Daten-, Notiz-, Archiv- und PDF-Unverändertheit |
| Bestand | Notizen, Planung, Werke, Erinnerungen, Vorspiele, Kopplung, Kartemenüs |

### 10.2 Manuelle Tests

- **Vor Migration:** Archiv eines Langzeit-Schülers öffnen, mit alten Daten vergleichen.
- **Nach Migration:** dieselben Stichproben erneut; Notiztexte, Werk-Titel, Aufgabentitel.
- **Schüler-App:** ein iPhone, ein Android-Gerät, ein Testschüler, echte Nextcloud.
- **Aufgaben verwenden:** Auf Desktop und Mobilgerät bei einem nicht gekoppelten Schüler mit vorhandenen Aufgaben Ein/Aus schalten; Sichtbarkeit, unveränderte Daten, Verlauf und Archiv vergleichen. Bei einem gekoppelten Schüler prüfen, dass die Aufgabenoberfläche bleibt und der schülerbezogene Schalter Ein/gesperrt mit Hinweis zeigt.
- **Löschen:** Cloud abschalten, Löschung versuchen, Zustand prüfen, Verbindung wiederherstellen.
- **PDF:** Standard und Privat auf Desktop, Android, iOS öffnen/teilen/drucken.
- **Altgeräte:** Ein altes Lehrer-Gerät darf nach der Umstellung nicht mehr synchronisieren; Warnung prüfen.

### 10.3 Red/Grün

- Für die heutigen Archiv-/Löschfehler zuerst einen Test schreiben, der mit dem alten Code rot ist.
- Für D-36 zuerst die historische Probierstand-Regel als Rotfall sichern: Ein nicht gekoppelter Schüler mit einer laufenden oder pausierten Aufgabe bleibt bei „Aus“ sichtbar. Mit der neuen Regel muss dieselbe Situation ausgeblendet sein, ohne dass sich Aufgaben-, Verlaufs- oder Archivdaten ändern. Der Test darf nicht nur die Sichtbarkeit prüfen, sondern auch IDs, Zustände, Rückmeldungen, Verlauf und Archivinhalt vor/nach dem Umschalten vergleichen.
- Für Migrationen: Fixture mit altem Schema; der Test prüft die neue Migration. Ein „roter Test gegen alten Code“ ist hier nicht sinnvoll, weil die neue Struktur dort fehlt. Das wird im Bericht begründet.
- Keine Tests abschwächen, nur um grün zu werden.

### 10.4 Build-/Testumgebung

Nach der dokumentierten Umgebung:

- Qt 6.8.3,
- Build-Ordner `$HOME/Builds/qupil2-qt683/teacher` und `/student`,
- `ctest` mit `QT_QPA_PLATFORM=offscreen`,
- höchstens zwei parallele Build-Prozesse.

In diesem Planungsschritt wurden **keine** Builds oder Tests ausgeführt.

---

## 11. Noch zu bestätigende Entscheidungen

| Nr. | Entscheidung | Empfehlung |
|---|---|---|
| E-01 | Schüler-App-Format 2 und koordiniertes Update | Ja; alte App nicht mehr unterstützen |
| E-02 | Neue Kopplungen für Testschüler | Ja; alte Kopplung beenden, neuer Link/Key |
| E-03 | Beta-Rückmeldungen nur als Rohdaten erhalten | Ja; neue Runden starten neu |
| E-04 | Cutover-Veröffentlichung für bestehende Beta-Aufgaben | Ja; ein dokumentierter „Stand bei Umstellung“ |
| E-05 | Gruppen-Varianten erst später | Ja; zunächst gemeinsame Aufgabe + Empfänger + individuelle Zustände |
| E-06 | Werke in frühen Schritten unverändert lassen | Ja; Werk-Verknüpfung später |
| E-07 | Direktes Löschen ohne Archiv | Nur über geschützten Ablauf oder klar als Sonderfall |
| E-08 | Alte Archive als Anhang im neuen Archiv | Nur bei eindeutiger Namenszuordnung; sonst separat lesbar |
| E-09 | Standard-PDF und Schülerfragen | Eher nein; Fragen/Gelesen-Status nur intern/Privat-PDF |
| E-10 | Mehrgeräte-Löschauftrag | Schritt 6; Schritt 1 lokaler Schutz |
| E-11 | Konfliktlösung bei zwei Veröffentlichungen | Beide aufbewahren; Lehrer wählt; bis dahin letzte bestätigte Fassung |
| E-12 | Bereichsfelder Lehrkraft/Fach | Zunächst ein Bereich pro Unterricht; Felder später |
| E-13 | Blockweise private Notizen | Erst ganze Notiz; Blockmarker später |
| E-14 | Alte `task`-Tabelle | Dauerhaft als Altbestand behalten, nicht löschen |
| E-15 | Speicherung von „Aufgaben verwenden“ | Allgemeine, synchronisierte UI-Präferenz im bestehenden `setting`-Speicher; Standard Ein; keine Schemaänderung, keine Schülertabelle |
| E-16 | Aufgabenverfügbarkeit | Eine Regel `tasksEnabled || student.isCoupled`; gekoppelte Schüler zwingend verfügbar; keine schülerspezifische Übersteuerung |
| E-17 | Auswirkung auf Publikation/Archiv | Keine; die Einstellung wird weder in der Veröffentlichungs-, Übephasen- noch in der Archiv-/PDF-Logik gelesen |

---

## 12. Was ausdrücklich nicht geändert wird

- Keine Quellcodeänderung in diesem Schritt.
- Keine Migration.
- Keine Commits, kein Push.
- Keine echten Schülerdaten in Modellkontext, Tests oder Berichten.
- Keine Aussage über bereits bestandene Geräte-, Nextcloud- oder Plattformtests.

---

## 13. Empfohlener nächster Schritt

1. **Diesen vereinfachten Plan freigeben**, insbesondere E-01 bis E-05 sowie E-15 bis E-17.
2. **Schritt 1 umsetzen:** Archivvollständigkeit und Löschschutz auf dem heutigen Schema.
3. Danach **auf einer Kopie echter Daten** prüfen:
   - Wird ein Langzeit-Schüler vollständig archiviert?
   - Bleibt ein Altarchiv lesbar?
   - Bricht der Löschablauf bei Fehlern wirklich ab?
4. Erst wenn Schritt 1 abgenommen ist, **Schema 9 und Schritt 2** beginnen.
5. In **Schritt 3** die Einstellung „Aufgaben verwenden“ mit der neuen Aufgabenoberfläche abnehmen: nicht gekoppelt/Aus blendet vollständig aus, gekoppelt bleibt zwingend verfügbar, Umschalten und Koppeln verändern keine Daten, keine Veröffentlichung und keine Übephase.
6. Vor der ersten echten Schema-Migration: Sicherung, Trockenlauf, koordiniertes Update aller drei Lehrergeräte.

**Leitsatz:**  
Historische Lehrerdaten werden kopiert und archiviert, nicht umgebaut. Beta-Kompatibilität wird bewusst reduziert. Jeder Schritt muss für sich testbar, verständlich und rückfallfähig sein.