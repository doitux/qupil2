# Qupil 2 – Technischer Architekturentwurf „Aufgaben, Stunde, Verlauf“
## Kleine Schritte, historische Daten zuerst; Einstellung „Aufgaben verwenden“ nach D-36

**Stand:** 09.12.2026 (Dokumentkopf ursprünglich 08.12.2026; Statusnachtrag zu 2e.1/2e.2/2e.3a/2e.3b am 09.12.2026).\
**Status:** **Nicht normativer Architekturentwurf – keine produktive Implementierungsfreigabe.** Der Entwurf ist eine Planungsgrundlage und keine Entscheidung über Schema, Migration, UI oder Auslieferung.\
**Fassung:** Nach der Architekturprüfung und dem Drei-Punkte-Sicherheitsnachtrag vom 06.12.2026; am 08.12.2026 an die kartenbezogene D-36 und die Entscheidung zu O-15 angepasst (Einstellung je Unterrichtskarte, Kopplungsvorrang, ruhende Aufgabenführung). Mit der Vereinfachungsentscheidung vom 08.12.2026 entfallen die frühere O-18-Planung, Statusvormerkungen und die technischen Punkte E-21/E-22; offen bleiben die Detailfragen O-14, O-16/O-16a und O-17 sowie der Mehrgerätekonflikt E-19.\
**Grundlage:** Branch `feature/entwicklung`; für diesen Vereinfachungsnachtrag am 08.12.2026 geprüft auf HEAD `10704effe595b5048cd6724a287880e823c413fb` (`10704ef`). Der Architekturentwurf wurde ursprünglich auf `781a8d1b21cf9164868de1ed92f07ffc9e756962` (`781a8d1`) erstellt. Die technischen Ist-Aussagen wurden am geprüften Commit `ca6355a` (`test/feedback-assignment`) erhoben und am 08.12.2026 für die geänderten Aussagen am V8-Stand von `feature/entwicklung` gegengeprüft.\
**Fachliche Quelle:** `qupil-aufgaben-stunde-verlauf-gesamtkonzept.md`, insbesondere D-01 bis D-36. Der technische Ist-Zustand steht in `qupil-aufgaben-stunde-verlauf-bestand-technik.md` und ist nicht normativ.\
**Herkunft dieser Fassung:** Der vorherige Architekturvorschlag lag zunächst nur als Chatantwort vor. Er wurde vor der D-36-Änderung in einer lokalen, nicht versionierten Arbeitskopie gesichert und mit dieser Fassung nachvollziehbar in das Projektwissen überführt.\
**Grenze (ursprünglicher Dokumentationsstand 08.12.2026):** Keine Implementierung, keine Migration, keine Quellcodeänderung. Der Dokumentationsstand wird separat gepflegt. Es wurden keine Builds oder Tests ausgeführt; alle Testaussagen waren zu diesem Zeitpunkt Planung. Fachkonzept und Architekturentwurf wurden am 08.12.2026 dokumentarisch konsolidiert; die historischen Quelldateien bleiben unverändert.\
**Nachtrag 09.12.2026:** Die isolierten Bausteine 2e.1 (Cutover-Steuerungskern) und 2e.2 (lokale Manifest-Persistenz) sind implementiert, automatisiert getestet und unabhängig geprüft. Mit 2e.3a ist zusätzlich die netzwerkfreie Koordinationslogik für konkurrierende Geräte hinter einem bedingten Transportvertrag umgesetzt. 2e.3b ergänzt den isolierten WebDAV-Adapter und seine synthetischen HTTP-Tests; eine reale Nextcloud-Prüfung, die eigentliche Sync-Sperre, die produktive Mehrgerätekoordination und die produktive Migration stehen weiterhin aus. Das Gesamtmodell bleibt ein nicht normativer Architekturentwurf ohne produktive Implementierungsfreigabe. Die historischen Angaben zum Stand 08.12.2026 bleiben als damaliger Dokumentationsstand erhalten.

> **Verbindliche Architekturentscheidung (11.12.2026):** Die technische Synchronisierungs- und Update-Architektur ist neu festgelegt: additive Erweiterungen, Capability-/Feature-Gates und versionierte Sync-Epochs mit automatischen lokalen Migrationen. Der frühere harte V8→V9-Cutover mit `Qupil-Sync2`, Format 3 und Token-Widerruf ist **nicht mehr der produktive Entwicklungsweg**. Die Abschnitte 2d/2e, die alte „zwingende technische Anforderung vor V9“, die alten Cutover-Gefahrenfälle und die frühere „Nächste Reihenfolge“ bleiben als historische Untersuchung/Testpfad erhalten. Maßgeblich sind die fachlichen Entscheidungen D-01–D-36 und die zentrale Architekturdatei [Additive, epochfähige Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md).

---

## 1. Kurzfazit

Die Zielarchitektur bleibt im Kern richtig:

- Unterrichtsbereiche, Unterrichtskarten und konkrete Stunden,
- dauerhafte Hauptaufgaben mit stabilen Punkten,
- Trennung von Arbeitsstand und veröffentlichtem Stand,
- unveränderliche Veröffentlichungen und nachvollziehbare Korrekturen,
- vollständiges internes Archiv und getrennte PDF-Fassungen,
- harter Löschschutz,
- eine Einstellung „Aufgaben verwenden“ je Unterrichtskarte, die Aufgabenverfügbarkeit und künftige Aufgabenführung steuert und bei gekoppelten Schülern zwingend aktiv ist.

Angesichts der kleinen Beta-Gruppe empfehle ich aber deutliche Vereinfachungen:

1. **Historische Lehrerdaten sind unverzichtbar.** Beta-Schülerrückmeldungen und alte Beta-Apps sind verhandelbar.
2. **Keine dauerhafte Unterstützung alter Schüler-App-Versionen.** App-Updates erfolgen nacheinander; neue Funktionen warten über Capability-/Feature-Gates. Kein manueller Cutover und keine koordinierte Geräteaktion.
3. **Kein additiv erweitertes Booklet-Format 1.** Neue Schüler-App mit Format 2, alte App wird bewusst nicht mehr unterstützt.
4. **Keine Übernahme alter Beta-Rückmeldungsrunden.** Aufgaben und Punkte werden übernommen, die alten Rückmeldungen bleiben als Rohdaten im Archiv, die neuen Runden starten kontrolliert neu.
5. **Alte Lehreränderungen bleiben erhalten.** Verbindlich sind additive Erweiterungen, Capability-/Feature-Gates und versionierte Sync-Epochs. Alte Clients dürfen in ihrem alten Strom weiterschreiben; neue Clients wenden diese Änderungen nach dem Epoch-Wechsel nicht unkontrolliert auf den aktiven Bestand an und importieren sie beim Update kontrolliert. Es gibt keinen manuellen Cutover als produktiven Weg. Siehe [Additive, epochfähige Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md).
6. **Gruppenmodell von Anfang an tragfähig.** Gemeinsame Aufgabe mit Empfängern, individuellen Häkchen/Rückmeldungen und gezielten Varianten für einzelne Schüler. Die Varianten-UI darf klein bleiben; die Datenmodell-Unterstützung darf nicht fehlen.
7. **Veröffentlichungen pro Schüler, nicht pro Gruppe.** Das ist Datenschutz- und Konfliktsicherheit in einem und macht das Archiv einfacher.
8. **Zwei getrennte Snapshots:** ein öffentlicher Snapshot für das Schülerheft und ein interner Snapshot mit privaten Aufgaben/Punkten. Keine Laufzeitfilterung, keine versehentliche Übertragung.
9. **Eine gespeicherte Kartenpräferenz, zwei getrennte abgeleitete Folgen:** `tasksAvailable(studentId, cardId)` steuert die Aufgabenoberfläche, `taskGuidanceActive(studentId, cardId)` die Fortschreibung bei einem ausdrücklichen Stundenabschluss. Beide folgen derzeit `card.tasksEnabled || isCoupled(studentId)`. Karte **Aus** und nicht gekoppelt blendet die Oberfläche aus und lässt die Aufgabenführung ruhen; Kopplung aktiviert beides. Die Einstellung ist eine synchronisierte Eigenschaft der Unterrichtskarte in Schema V10, kein Aufgaben-, Veröffentlichungs- oder Archivzustand; eine allgemeine Voreinstellung liefert nur Startwerte für neue Karten. Eine ausstehende Entkopplung zählt bis zur sicheren Aufhebung als gekoppelt.
10. **Drei Veröffentlichungsarten:** `normal`, `correction` und `cutover`. Nur `normal` erzeugt eine Übephase (`feedback_round`); Korrektur und Cutover erzeugen keine neue Runde.
11. **Archiv und PDF getrennt:** `student_archive.content` ist die Standardfassung für den PDF-Export, `student_archive.internal_content` die vollständige interne Fassung. „Standard“ bedeutet hier nur „ohne ausdrücklich private Inhalte“, nicht „datenschutzgeprüft“. Das erfordert bereits in Schritt 1a eine kleine Schemaänderung.
12. **Historische Daten zuerst und getrennt testen:** zwei verbindliche Testwege (Qupil 1.x und Qupil-2-Beta mit importierten Qupil-1.x-Daten), schnelle Regressionstests und separate große synthetische Belastungstests.

Der erste Schritt ist **kein neues Aufgaben-Datenmodell**, aber auch **nicht schemafrei**: Schritt 1a erweitert `student_archive` um `internal_content` und `format_version`, damit das interne Archiv vollständig gespeichert werden kann, ohne dass die bestehende PDF-Ausgabe ungeprüft interne Inhalte exportiert. Die kartenbezogene Einstellung wird mit der Karten-UI in Schritt 2 gespeichert und mit der neuen Aufgabenoberfläche in Schritt 3 wirksam. Ein **sichtbarer produktiver Schalter** darf erst angeboten werden, nachdem die Unterdrückung von Aufgabenveröffentlichung, Übephase und Rückmeldungsrunde bei ruhender Aufgabenführung in Schritt 4 durchgängig umgesetzt und getestet ist.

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

`DocumentService::studentArchiveHtml()` erzeugt heute **eine** HTML-Fassung aus den Live-Daten. `archiveStudent()` speichert sie in `student_archive.content`; `archiveHtml()` liest sie für die Anzeige; `archiveEntry()` erzeugt daraus genau eine PDF. Eine Trennung zwischen internem Vollarchiv und PDF-Standardfassung gibt es nicht.

Die heutige Fassung liest:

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
- Erinnerungen,
- alte Qupil-1.x-Archive als gesonderte historische Aufzeichnung.

Damit ist die zentrale Abnahmeanforderung heute **nicht erfüllt**, obwohl die meisten historischen Daten in den Tabellen liegen.

### 2.3 Was das für die Migration bedeutet

Die neue Migration ist nur ein Teil. Entscheidend ist:

1. **Die vorhandenen importierten Qupil-1.x-Daten müssen im neuen Archiv vollständig erscheinen.**
2. **Die vorhandenen Qupil-2-Beta-Aufgaben müssen vollständig erhalten bleiben.**
3. **Alte Qupil-1.x- und Qupil-2.0-Altarchive bleiben unverändert lesbar.** Ihre bisherigen Inhalte gelten nicht rückwirkend als datenschutzgeprüfte Standardfassung.
4. **Nichts darf umgeschrieben werden, was nicht sicher umgeschrieben werden kann.**
5. **Das interne Archiv muss vor einem Löschen nachweislich vollständig gespeichert sein.**

Deshalb lautet die Devise: **kopieren statt verschieben, alte Tabellen stehen lassen, internes Archiv und PDF-Standardfassung getrennt speichern, alte Archive separat lesbar halten.**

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
- Ausmaß der Varianten-Oberfläche im ersten Release; die Datenmodell-Unterstützung für Gruppen-Varianten ist dagegen nicht verhandelbar.
- Zeitpunkt der zwei PDF-Fassungen; die Trennung von Standard- und Internarchiv beginnt bereits in Schritt 1a.
- Mehrgeräte-Löschauftrag im ersten Schritt.
- Blockweise „Nur für mich“-Markierungen in Notizen.

### 3.3 Entfällt bewusst

- Dual-Write in alte und neue Tabellen.
- Dauerhafte Pflege des alten Booklet-Formats 1.
- BUG-003-Adapter für neue Runden.
- Migration alter `feedback.history`-Einträge in aktive Übephasen.
- Komplexe Quarantäne alter Lehreränderungen.
- Parallele Unterstützung alter Beta-Apps.

**Begründung:** Drei Lehrkräfte, wenige Testschüler, kein regulärer Produktivbetrieb. Für den damaligen Beta-Rahmen war ein koordiniertes Update zumutbar; für die öffentliche Architektur gilt diese Annahme nicht mehr. Dort sind App-Updates nacheinander, Feature-Gates und Epochs verbindlich. Historische Lehrerdaten bleiben nicht verhandelbar.

### 3.4 Beta-Rahmenbedingungen

- Qupil 2.0 ist noch nicht regulär veröffentlicht. Es gibt derzeit drei Lehrkräfte in der Beta, davon zwei mit bisherigen Aufgaben; die Schüler-App wird nur testweise verwendet.
- Die bisherigen Beta-Schülerrückmeldungen müssen nicht aufwendig kompatibel gehalten werden. Sie bleiben als Rohdaten im Archiv, werden aber nicht in neue Übephasen übernommen.
- Sämtliche noch vorhandenen historischen Unterrichtsdaten, teilweise aus über zehn Jahren Qupil-1.x-Nutzung, müssen erhalten bleiben und auch in neu erstellten Schülerarchiven erscheinen.
- Alte Lehrer- und Schüler-App-Versionen müssen nicht dauerhaft parallel unterstützt werden. Updates erfolgen nacheinander; neue Funktionen warten über Gates. Ein manueller Cutover ist nicht erforderlich.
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
- „Stunde abschließen“ erzeugt bei aktiver Aufgabenführung eine **normale** Veröffentlichung.
- Korrekturen erzeugen eine **Korrektur-Veröffentlichung**, keine neue Übephase.
- Eine Cutover-Veröffentlichung entsteht nur manuell bei nachweislich bereits veröffentlichtem Bestand und erzeugt keine Übephase.

Das ist die Grundlage für D-10, D-25 und D-31.

### 4.4 Unveränderliche Veröffentlichungen und Korrekturen

- Veröffentlichungen werden nicht nachträglich überschrieben.
- `publication.kind` unterscheidet `normal`, `correction` und `cutover`.
- Nur `normal` erzeugt eine Übephase (`feedback_round`).
- Korrekturen sind zusätzliche Veröffentlichungen mit Zeitpunkt und Bezug auf das Original.
- Frühere Stände bleiben rekonstruierbar, soweit sie dokumentiert wurden.
- Parallele Veröffentlichungen werden nicht durch „neuester Wert gewinnt“ ersetzt; beide bleiben erhalten und werden als Konflikt behandelt.

### 4.5 Internes Archiv und Löschschutz

- `student_archive.content` ist die **Standardfassung für den PDF-Export** (ohne ausdrücklich private Inhalte; keine Datenschutzgarantie).
- `student_archive.internal_content` ist die **vollständige interne Fassung**.
- Standard- und Internfassung werden atomar gespeichert; ein teilweise aktualisierter Eintrag gilt nicht als erfolgreich.
- Eine lokale Transaktion allein garantiert noch nicht, dass beide Fassungen nach paralleler Synchronisation zusammengehören. Nach Sync muss nachweislich feststehen, dass `content` und `internal_content` zu demselben Archivstand gehören (z. B. über eine gemeinsame Archivstand-ID/Revision und Hash). Bei Unklarheit gilt das Archiv nicht als vollständig bestätigt und darf nicht Grundlage einer Löschung sein. Die genaue technische Lösung bleibt Teil der Implementierung.
- `archiveHtml()` zeigt die interne Fassung für die Lehrkraft; `archiveEntry()` exportiert die Standardfassung.
- Die Standard-PDF enthält weiterhin den Hinweis nach D-34/D-35, dass ältere unmarkierte freie Notizen vertrauliche Inhalte enthalten können; sie ist nicht automatisch zur ungeprüften Weitergabe geeignet.
- Alte Qupil-1.x- und Qupil-2.0-Altarchive bleiben unverändert lesbar und gelten nicht rückwirkend als datenschutzgeprüfte Standardfassung.
- Ohne nachweisbar vollständig gespeichertes **internes** Archiv wird nicht gelöscht.
- Bei nicht sicher beendeter Entkopplung bleibt der Schüler bestehen.

**Feldumfang der Standard-PDF:** Die Standardfassung ist kein pauschal weitergabefähiger Datensatz. Sie enthält nur den für den dokumentierten Unterrichtsverlauf vorgesehenen Ausschnitt:

- Name, Instrument und Unterrichtszeiträume,
- dokumentierte Stunden/Notizen, Werke, Aufgaben, Punkte und aktuelle Rückmeldungen,
- Aktivitäten und Vorspielteilnahmen, soweit sie zum Unterrichtsverlauf gehören.

Nicht automatisch enthalten sind:

- Adresse, E-Mail, Telefon/Mobilnummer,
- Namen/Telefonnummern der Eltern,
- freie Schüler- und Elternnotizfelder (`student.notes`, `father_note`, `mother_note`),
- Leihinstrument-/Bibliotheks- und sonstige Verwaltungsdaten,
- Vorbereitungstexte, Schülerfragen/Gelesen-Status und vollständige Rückmeldungshistorie.

Diese Felder gehören in das interne Archiv bzw. die Privatfassung, solange keine ausdrückliche, getrennt dokumentierte Freigabe für die Standard-PDF erfolgt. Der D-34/D-35-Hinweis bleibt unabhängig davon verpflichtend. Fremde Schülerdaten, fremde Aufgaben/Rückmeldungen/Gruppenunterlagen und technische Kopplungsgeheimnisse erscheinen in keiner PDF-Fassung.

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

### 4.7 Einstellung „Aufgaben verwenden“ je Unterrichtskarte (D-36)

Die Einstellung ist bewusst **keine neue Aufgabenlogik**, sondern eine gespeicherte Kartenpräferenz mit zwei getrennten, abgeleiteten Folgen. Sie werden als C++-Funktionen bereitgestellt, damit QML, Stundenabschluss und programmatische Einstiege nicht auseinanderlaufen:

```text
tasksAvailable(studentId, cardId)       = card.tasksEnabled || isCoupled(studentId)
taskGuidanceActive(studentId, cardId)   = card.tasksEnabled || isCoupled(studentId)
```

- `teaching_card.tasks_enabled` ist eine synchronisierte Eigenschaft der Unterrichtskarte (`INTEGER NOT NULL DEFAULT 1`). Sie wird zusammen mit `teaching_card` in Schema V10 angelegt.
- Jede Karte hat genau einen gespeicherten Wert. Bewusst verbundene Termine bilden eine Karte und teilen ihn; eine Karte kann nicht gleichzeitig zwei verschiedene Einstellungen besitzen.
- Eine allgemeine Voreinstellung für **neu angelegte** Karten kann erhalten bleiben und liefert den Startwert. Sie ist nicht die wirksame Regel und überschreibt keine vorhandenen Kartenwerte. Der bisherige Standard **Ein** bleibt.
- Die erstmalige V10-Migration muss einen Anfangswert setzen. Empfohlen ist, den bisherigen allgemeinen Standard beziehungsweise die vorhandene allgemeine Präferenz als Startwert zu verwenden (Fallback Ein); vorhandene individuelle Kartenwerte gibt es zu diesem Zeitpunkt noch nicht. Die endgültige Migrationsentscheidung bleibt `O-17`.
- `isCoupled(studentId)` ist die **Sicherheitsfrage**: Der Schüler gilt als gekoppelt, solange die Kopplung nicht sicher beendet ist. Eine ausstehende Entkopplung nach D-33 zählt ausdrücklich als gekoppelt.
- Die Kopplung ist ein **abgeleiteter Vorrang** für **beide** Folgen, kein gespeicherter Schüler- oder Kartenwert. Sie überschreibt `tasks_enabled` nicht; nach sicherer Entkopplung gilt wieder der gespeicherte Kartenwert.
- **`tasksAvailable` steuert ausschließlich die Oberfläche:** Aufgaben-Einstiege, Aufgabenkarten, Aufgabenabschnitte, Aufgabenzähler und Aufgabenaktionen. Ein bloßes `visible: false` genügt nicht; auch programmatische Einstiege und Aktionen müssen dieselbe Prüfung verwenden.
- **`taskGuidanceActive` steuert ausschließlich die Fortschreibung:** ob ein ausdrücklicher Stundenabschluss für diesen Schüler auf dieser Karte eine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde erzeugen darf. Die Funktion wird nicht für die Sichtbarkeit von Bedienelementen verwendet.
- Beide Funktionen haben derzeit denselben Wahrheitswert, bleiben aber getrennte Begriffe und Aufrufstellen. `taskGuidanceActive` darf nicht aus `tasksAvailable` abgeleitet oder durch eine UI-Prüfung ersetzt werden. Es entsteht **kein zusätzliches gespeichertes Pausierungskennzeichen** und keine neue Aufgabenstatusart. Das Aussetzen ist ausschließlich abgeleitet; es wird kein Aufgabenstatus zusätzlich gespeichert oder synchronisiert.
- Ist `taskGuidanceActive` **false**, bleibt der ausdrückliche Stundenabschluss für die tatsächliche Stunde und ihre Notizen möglich, erzeugt aber keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde. Es gibt keine zusätzliche Warnung oder Bestätigung. Vorhandene Aufgaben und echte Status, Veröffentlichungen, Rückmeldungen, Häkchen, Verläufe und Archive bleiben unverändert; Aufgaben werden nicht automatisch pausiert.
- Bei ruhender Führung werden keine Statusänderungen aus einer früheren Vorbereitung ausgeführt. Es gibt keine gespeicherte Statusvormerkung. Das Umschalten, das Speichern der Vorbereitung, der Abschluss, das Wiedereinschalten, Koppeln/Entkoppeln und die Synchronisation ändern keinen Aufgabenstatus.
- Beim Wiedereinschalten erscheinen dieselben IDs, Inhalte und Zustände. Ausgefallene Übephasen werden nicht nachgeholt; das Einschalten allein erzeugt keine Veröffentlichung oder Runde. Erst ein späterer ausdrücklicher Stundenabschluss kann bei aktiver Führung wieder eine Phase erzeugen.
- Für den Booklet-Dienst wird zusätzlich eine engere Funktion `couplingCanPublish(studentId)` benötigt: Nur eine aktive, nicht ausstehende Kopplung darf ein neues Schülerheft schreiben, und zwar ausschließlich aus einem bereits veröffentlichten Stand. Die Kopplung selbst ruft keine Veröffentlichungs-, Übephasen- oder Rückmeldungsfunktion auf und macht den aktuellen Arbeitsstand nicht zur Veröffentlichung.
- Bei einer Gruppenkarte ist `tasks_enabled` eine gemeinsame Kartenpräferenz; `tasksAvailable` und `taskGuidanceActive` werden für jedes Mitglied getrennt bestimmt. Gekoppelte Mitglieder werden normal fortgeschrieben, nicht gekoppelte Mitglieder bei Karte Aus nicht. Die gemischte Darstellung und die Aufteilung einer gemeinsamen Gruppenveröffentlichung bleiben `O-16`/`O-16a`.
- Das Umschalten schreibt nur die Karteneigenschaft. Es werden keine Aufgaben, Punkte, Zustände, Veröffentlichungen, Phasen, Rückmeldungen, Notizen, Verläufe, Archiv- oder PDF-Daten verändert.
- Das interne Archiv und die PDF-Fassungen bleiben vollständig; sie sind Dokumentationsfunktionen, keine Aufgabenoberfläche. Die Einstellung ist kein Vertraulichkeitsfilter und keine Archivfilterung.

**Bestehender Code-Befund:** Der aktuelle V8-Stand kennt weder `teaching_card` noch eine kartenbezogene Einstellung. `DataService::setting()`/`setSetting()` stellen den vorhandenen allgemeinen Einstellungsspeicher bereit, der als Quelle einer allgemeinen Voreinstellung dienen kann. `DataService::isCoupled()` prüft heute nur `ended = ''`; `BookletService::endCoupling()` markiert die Kopplung ohne Nextcloud lokal als beendet. Beides ist mit D-33/D-36 nicht vereinbar und muss in Schritt 1b/6 korrigiert werden. Bis dahin ist die geplante Behandlung ausstehender Entkopplungen eine technische Anforderung, keine bereits funktionierende Schutzmaßnahme.

Damit gibt es genau **eine gespeicherte Kartenpräferenz** und **zwei getrennte abgeleitete Verwendungen**, aber keine zweite Aufgabenlogik. D-22 bleibt gültig: Es gibt weiterhin keinen Nutzungstypenzwang und Aufgaben bleiben ohne Kopplung nutzbar, solange die jeweilige Karte Ein ist. D-36 ersetzt den früheren globalen Schalter. Die frühere Probierstand-Regel `useTasks || s.coupled || s.tasks.some(t => t.state !== "done")` wird nicht übernommen; insbesondere entfällt die Ausnahme für vorhandene nicht erledigte Aufgaben. Verbinden und Trennen von Karten mit unterschiedlichen Einstellungen bleibt `O-14`; bis zu einer Entscheidung darf keine Einstellung stillschweigend gewinnen.

---

## 5. Was vereinfacht oder verschoben wird

| Bisheriger Vorschlag | Neue Empfehlung | Grund |
|---|---|---|
| Booklet-Format 1 additiv erweitern | **Format 2**, App-Updates nacheinander, kein manueller Cutover | Weniger Code, keine alten Fehlerpfade, Testschüler können neu koppeln |
| Alte Schüler-Rückmeldungen migrieren | **Rohdaten erhalten, Runden neu starten** | Ausdrücklich verhandelbar; spart komplexe Übergangsphasen |
| Quarantäne alter Lehreränderungen | **Alter Strom bleibt als Quarantäne/Import erhalten; produktiv sind additive Gates und Epochs** | Kein manueller Cutover; alte Clients schreiben nur in ihren Strom; neue Clients importieren kontrolliert |
| Gruppenmodell mit gemeinsamen Aufgaben, Empfängern und Varianten | **Gemeinsame Aufgabe + Empfänger + individuelle Zustände; Varianten im Datenmodell von Anfang an, UI zunächst klein** | D-12/D-26 dürfen nicht stillschweigend gestrichen werden |
| Kanonisches Werk sofort einführen | **`piece` bleibt in frühen Schritten unverändert**, Werk-Verknüpfung später | Historische Werke werden nicht angefasst |
| Ein Snapshot mit `private`-Flags | **Öffentlicher und interner Snapshot getrennt** | Kein Filterfehler-Risiko im Schülerpfad |
| Deterministische Publikations-ID, „neuester gewinnt“ | **Eindeutige, unveränderliche Veröffentlichungen pro Schüler; Konfliktstatus** | Paralleler Abschluss darf nichts still überschreiben |
| Mehrgeräte-Löschauftrag sofort | **Schritt 1b lokaler Löschschutz, Schritt 6 dauerhafter Job** | Kleiner, sicherer Einstieg |
| Zwei PDF-Fassungen sofort | **Schritt 1a trennt Standard- und Internarchiv; Fassungswahl in Schritt 6** | Kein ungeprüfter PDF-Export internen Inhalts |
| Blockweise private Notizen sofort | **Erst ganze Notiz privat**, Blockmarker später | Weniger Editor-Komplexität |
| Lehrer/Fach-Felder sofort | **Ein Bereich pro Unterricht zunächst**, Felder später | Keine erfundenen Lehrer-/Fachdaten |
| Schalter pro Schüler oder Stunde | **Eine Einstellung je Unterrichtskarte**, wirksame Verfügbarkeit und Aufgabenführung je Schüler aus Kartenwert und Kopplung abgeleitet | Keine zweite Aufgabenlogik, keine schülerspezifische Übersteuerung |

---

## 6. Technische Prüfstellen

### 6.1 Veröffentlichungen, Übephasen und paralleler Stundenabschluss

**Problem:** Wenn zwei Geräte dieselbe Stunde offline abschließen, dürfen ihre unveränderlichen Veröffentlichungen nicht durch „neuester Wert gewinnt“ überschrieben werden. Außerdem darf nicht jede Veröffentlichungsart eine neue Übephase auslösen.

**Empfehlung: Veröffentlichungen pro Schüler, append-only, mit Konfliktstatus; Übephasen nur aus normalen Veröffentlichungen und nur bei aktiver Aufgabenführung.**

Jede Veröffentlichung ist eine eigene Zeile mit eigener ID:

- `publication.id` = neue UUID, keine deterministische ID pro Stunde.
- `publication.session_id`, `student_id`, `card_id`, `kind`, `at`,
- `status`: `canonical`, `conflict`, `superseded`,
- `public_snapshot`, `internal_snapshot`,
- `corrects_id` bei Korrekturen.

`publication.kind` hat genau drei Werte:

| `kind` | Auslöser | Neue Übephase? |
|---|---|---|
| `normal` | ausdrücklicher Abschluss einer tatsächlich gehaltenen Stunde **bei aktiver Aufgabenführung** | **Ja**, je aktiver schülersichtbarer Aufgabe |
| `correction` | ausdrückliche sachliche Korrektur nach einem Abschluss | **Nein** |
| `cutover` | nur manuelle Übernahme eines nachweislich bereits veröffentlichten Stands | **Nein** |

Zusätzlich gibt es eine kleine Tabelle `feedback_round`:

- `id`
- `publication_id`
- `card_id`
- `student_id`
- `task_id`
- `started_at`
- `seq`

**Rundenregel:**

1. Nur eine `publication.kind = normal` erzeugt `feedback_round`-Zeilen.
2. Pro aktiver, schülersichtbarer Aufgabe des Schülers entsteht genau eine Runde.
3. Geplante, pausierte, erledigte, zurückgezogene und private Aufgaben erhalten keine neue Runde.
4. `correction` und `cutover` erzeugen **keine** Runde.
5. `feedback` verweist auf `feedback_round`, nicht direkt auf die Veröffentlichung.
6. Vor jeder normalen Veröffentlichung wird `taskGuidanceActive(studentId, cardId)` geprüft. Ist sie **false**, entstehen für diesen Schüler auf dieser Karte keine neue Aufgabenveröffentlichung und keine `feedback_round`; der Stundenabschluss selbst und die Notizhistorie bleiben möglich.

Ablauf beim Abschluss:

**Vorabprüfung:** Für jeden Schüler und jede Karte wird `taskGuidanceActive` geprüft. Ist sie **false**, entfällt der aufgabenbezogene Teil des Abschlusses; es entstehen keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde.
1. Das Gerät prüft, ob für diese Stunde und diesen Schüler bereits eine **kanonische normale** Veröffentlichung existiert.
2. Wenn ja: nichts tun. Wiederholtes Klicken, Öffnen oder Speichern erzeugt keine zweite Veröffentlichung und keine zweite Runde.
3. Wenn nein: neue normale Veröffentlichung anlegen, zunächst `canonical`.
4. Schließen zwei Geräte offline dieselbe Stunde ab, entstehen zwei Veröffentlichungen mit unterschiedlichen IDs.
5. Beim Sync werden beide **aufbewahrt**. Qupil vergleicht **öffentlichen und internen Snapshot, die historisch relevanten Metadaten** (mindestens `session_id`, `student_id`, `card_id`, `kind`, `at`, `corrects_id`) **sowie zugehörige Runden/Rückmeldungen und sonstige historisch relevante Verweise**:
   - nur wenn alle diese Informationen inhaltlich gleich sind, wird eine Fassung `superseded` und die andere bleibt `canonical`;
   - unterscheiden sich `internal_snapshot`, Metadaten, Runden/Rückmeldungen oder sonstige historisch relevante Verweise, obwohl `public_snapshot` gleich ist, werden beide als `conflict` behandelt und zur Klärung angezeigt;
   - inhaltlich verschiedene öffentliche Snapshots führen ebenfalls zu `conflict`. Es wird **keine** stillschweigend ausgewählt.
6. Der Lehrer sieht einen Konflikt und wählt eine Fassung. Die andere bleibt als `superseded` in der Historie.
7. Solange der Konflikt offen ist, sieht der Schüler weiterhin die **letzte bestätigte** Veröffentlichung, nicht eine der beiden neuen.
8. Runden und Rückmeldungen zu einer später verworfenen Fassung bleiben als historische Daten erhalten, werden aber nicht als aktive Runde gewertet.

Damit gilt:

- Keine Veröffentlichung wird überschrieben.
- Kein „neuester Wert gewinnt“ auf Snapshot-Inhalten.
- Der Konflikt ist sichtbar und auflösbar.
- Der Schüler bekommt nie versehentlich eine unbestätigte Fassung.
- Eine Korrektur oder ein Cutover startet nie eine neue Rückmeldungsrunde.

**Korrekturen** folgen demselben Prinzip: neue Zeile, `kind = correction`, `corrects_id`, niemals Überschreiben. Zwei parallele Korrekturen werden genauso als Konflikt behandelt. Sie aktualisieren den aktuellen Schülerstand, erzeugen aber keine neue `feedback_round`; vorhandene Runden und Rückmeldungen bleiben der ursprünglichen normalen Veröffentlichung zugeordnet.

**Cutover** ist kein automatischer Migrationsschritt. Ohne nachweislich bereits veröffentlichten Stand wird keine `cutover`-Veröffentlichung erzeugt. Ein manueller Cutover erzeugt ebenfalls keine `feedback_round`; die erste neue Runde entsteht erst beim nächsten normalen Stundenabschluss.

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

### 6.3 Genügt die kartenbezogene Einstellung für Verfügbarkeit und Fortschreibung?

**Ja.** Die Einstellung „Aufgaben verwenden“ wird als synchronisierte Eigenschaft der Unterrichtskarte gespeichert. Aus ihr werden zwei getrennte Folgen abgeleitet: die Aufgabenoberfläche und die Berechtigung, bei einem ausdrücklichen Stundenabschluss die Aufgabenführung fortzuschreiben. Die Regeln werden als C++-Funktionen bereitgestellt, damit QML, Stundenabschluss und programmatische Einstiege nicht auseinanderlaufen:

```text
tasksAvailable(studentId, cardId)       = card.tasksEnabled || isCoupled(studentId)
taskGuidanceActive(studentId, cardId)   = card.tasksEnabled || isCoupled(studentId)
```

Das genügt, weil die Einstellung keine fachliche Aufgabe hat außer „diese Oberfläche auf dieser Karte zeigen oder nicht zeigen“ und „die künftige Aufgabenführung auf dieser Karte fortschreiben oder aussetzen“. Sie muss insbesondere nicht wissen, welche Aufgaben existieren, in welchem Zustand sie sind, ob sie privat sind oder zu welcher Übephase sie gehören. Alle diese Fragen bleiben in der bestehenden Aufgaben-, Veröffentlichungs- und Rückmeldungslogik.

**Speicherung:** `teaching_card.tasks_enabled` wird in Schema V10 zusammen mit `teaching_card` angelegt (`INTEGER NOT NULL DEFAULT 1`). Eine allgemeine Voreinstellung kann im vorhandenen `setting`-Speicher liegen und den Startwert neuer Karten liefern; sie ist nicht die wirksame Regel. Die Einstellung wird nicht in `task`, `coupling`, `student`, `lesson_session` oder einer Stundenzeile dupliziert. Ein Schemawechsel ist damit Teil von V10, nicht von V11; V11 bleibt den Aufgaben- und Veröffentlichungsentitäten vorbehalten. **Es gibt kein zusätzliches gespeichertes Pausierungskennzeichen und keinen neuen Aufgabenstatus. Das Aussetzen ist ausschließlich abgeleitet; es wird kein Aufgabenstatus zusätzlich gespeichert oder synchronisiert.**

**Migration:** Die V10-Migration setzt für jede bestehende Karte einen Anfangswert. Empfohlen ist der bisherige allgemeine Standard beziehungsweise die vorhandene allgemeine Präferenz (Fallback Ein). Es gibt zu diesem Zeitpunkt noch keine individuellen Kartenwerte, die überschrieben werden könnten. Die endgültige Festlegung bleibt `O-17`.

**Synchronisation:** Die Karteneigenschaft läuft im normalen Feld-Sync der Karte mit. Die Felduhr löst **nur den Kartenwert** deterministisch. Sie löst nicht den Fall, dass ein anderes Gerät die Änderung noch nicht kannte und unter dem alten Wert bereits eine normale Aufgabenveröffentlichung und Rückmeldungsrunde erzeugt hat. Dieser Mehrgerätefall ist kein gewöhnlicher Feldkonflikt und wird in §6.4 und `E-19` behandelt. Der Sync der Karteneinstellung verändert keinen Aufgabenstatus. Verbinden und Trennen von Karten mit unterschiedlichen Einstellungen bleibt `O-14`.

**Was ausdrücklich nicht gespeichert wird:**

- kein Schalter pro Schüler,
- kein Schalter pro Unterrichtsstunde,
- kein globaler wirksamer Schalter neben dem Kartenwert,
- kein zusätzliches Pausierungs- oder Aussetzungskennzeichen an der Aufgabe,
- kein Aufgabenstatus „ausgeblendet“ oder „ruhend“,
- keine Änderung an `task.closed`, `feedback`, `assigned` oder einer Übephase,
- keine Markierung im Schülerheft oder in der Schüler-App.

**Vorrang der Kopplung:** `isCoupled(studentId)` ist die Sicherheitsfrage: Der Schüler gilt als gekoppelt, solange die Kopplung nicht sicher beendet ist. Eine ausstehende Entkopplung nach D-33 zählt ausdrücklich als gekoppelt. Für den Booklet-Dienst wird zusätzlich `couplingCanPublish(studentId)` benötigt; nur eine aktive, nicht ausstehende Kopplung darf ein neues Schülerheft schreiben, und zwar ausschließlich aus einem bereits veröffentlichten Stand. Die Kopplung selbst ruft keine Veröffentlichungs-, Übephasen- oder Rückmeldungsfunktion auf und macht den aktuellen Arbeitsstand nicht zur Veröffentlichung. Wird ein Schüler neu gekoppelt, ändert sich ausschließlich die abgeleitete Verfügbarkeit und Aufgabenführung; der gespeicherte Kartenwert bleibt unverändert. Das Ausblenden ändert nur die Oberfläche; eine Aufgabe bleibt im selben Zustand und wird ausschließlich nach den fachlichen Regeln veröffentlicht oder mit einer neuen Übephase versehen.

**Bestehender Code-Befund:** `DataService::isCoupled()` prüft heute nur `ended = ''`; `BookletService::endCoupling()` markiert die Kopplung ohne Nextcloud lokal als beendet. Beides ist mit D-33/D-36 nicht vereinbar. Die geplante Behandlung ausstehender Entkopplungen ist eine technische Anforderung, keine bereits funktionierende Schutzmaßnahme.

**Schülerbezogener Einstellungskontext:** Wird die Einstellung dort angezeigt, zeigt die UI für gekoppelte Schüler Ein, gesperrt und mit Hinweis. Das ist eine Darstellung von `isCoupled`, kein gespeicherter Schülerwert. Der Kartenwert bleibt unverändert, damit die Einstellung nach einer sicheren Entkopplung wieder wirkt.

**Gruppenkarte:** Die gespeicherte Einstellung ist gemeinsam; Verfügbarkeit und Aufgabenführung werden für jedes Mitglied getrennt bestimmt. Die gemeinsame Lehreroberfläche darf Aufgaben nicht vollständig verbergen, die für ein gekoppeltes Mitglied zwingend verfügbar sind; gekoppelte Mitglieder dürfen bei einem Abschluss nicht ausgesetzt werden, nicht gekoppelte Mitglieder dürfen nicht in eine neue Aufgabenrunde hineingezogen werden. Die genaue Darstellung und die Aufteilung einer gemeinsamen Gruppenveröffentlichung bleiben `O-16`/`O-16a`.

**Keine Hintertür:** Die Verfügbarkeitsprüfung darf nicht nur `visible: false` sein. Jeder Aufgaben-Einstieg und jede Aufgabenaktion muss `tasksAvailable` verwenden. Die Fortschreibung darf nicht über eine UI-Prüfung oder eine vorhandene Aufgabe erraten werden; der Stundenabschluss muss `taskGuidanceActive` an der zentralen Stelle prüfen. Während der Übergangszeit verwenden alte und neue Aufgabenoberfläche dieselbe Verfügbarkeitsregel; bei gekoppelten Schülern ist sie ohnehin immer wahr.

**Was unberührt bleibt:** Veröffentlichung bestehender Stände, Rückmeldungen, Punkte, Häkchen, Verlauf, Notizen, Vorbereitung, Werke, Erinnerungen, Sync, internes Archiv und PDF-Fassungen. Die Einstellung ist kein Vertraulichkeitsfilter. Sie darf das interne Archiv nicht kürzen und keine privaten Inhalte sichtbar machen. Aufgabenbezogene Verlaufszeilen werden bei ausgeblendeter Oberfläche nicht gerendert; die Daten bleiben erhalten. Die konkrete Darstellung eines dann nur noch ausgeblendete Aufgaben enthaltenden Verlaufseintrags bleibt `O-11`.

**Ergebnis:** Die kartenbezogene Lösung ist ausreichend. Sie erzeugt keine zweite Aufgabenlogik, sondern eine gespeicherte Präferenz mit zwei getrennten abgeleiteten Verwendungen. Die Risiken entstehen nur, wenn `tasksAvailable` und `taskGuidanceActive` vermischt werden, wenn die Fortschreibung an der falschen Stelle geprüft wird, wenn ein zweiter Schalter eingeführt wird oder wenn beim Verbinden/Trennen von Karten eine Einstellung stillschweigend gewinnt.

### 6.4 Mehrgerätefall: Karteneinstellung und Aufgabenveröffentlichung (E-19)

**Szenario:** Gerät A schaltet eine Karte für einen nicht gekoppelten Schüler offline auf **Aus**. Gerät B kennt diese Änderung noch nicht und schließt ebenfalls offline eine Stunde ab. Gerät B erzeugt dabei eine neue normale Aufgabenveröffentlichung und Rückmeldungsrunde. Danach synchronisieren beide Geräte.

**Was bereits greift:**

- Die Karteneinstellung wird als Feld mit Felduhr synchronisiert; der Kartenwert selbst wird deterministisch zusammengeführt.
- Veröffentlichungen sind append-only und werden nicht durch „neuerter Wert gewinnt“ überschrieben.
- Zwei parallele Abschlüsse derselben Stunde können als Konflikt erkannt und aufbewahrt werden.
- Eine `normal`-Veröffentlichung erzeugt nur bei aktiver Aufgabenführung eine Runde.
- Das Booklet schreibt keine unbestätigte Fassung.

**Was fehlt:**

- Die Felduhr kennt keine Beziehung zwischen der Kartenänderung und einer auf einem anderen Gerät gleichzeitig erzeugten Veröffentlichung.
- Nach dem Sync kann die Karte **Aus** sein, während eine unter dem alten Wert erzeugte Veröffentlichung und Runde weiter existieren.
- Es gibt noch keine ausdrückliche Regel, ob diese Veröffentlichung als historischer Stand, als Konflikt oder als zu unterdrückender Stand zu behandeln ist.
- Es gibt kein Metadatum, das angibt, welchen Kartenwert das erzeugende Gerät beim Abschluss gesehen hat.
- Ein Zwei-Geräte-Test ist in `docs/testing.md` geplant, aber noch nicht implementiert oder ausgeführt; eine UI für diesen Fall fehlt.

**Risiko:** Nach dem Sync kann die Karte **Aus** sein, obwohl auf einem anderen Gerät eine tatsächliche Lehreraktion zu einer neuen Veröffentlichung/Runde geführt hat. Stilles Verwerfen würde diese Aktion löschen; stilles Behalten könnte den Notizbetrieb unterlaufen. Deshalb muss der Fall sichtbar und entscheidbar bleiben.

**Optionen:**

1. **Erhalten und ausdrücklich als Konflikt kennzeichnen:** Veröffentlichung und Runde bleiben erhalten; der Lehrer sieht den Zusammenhang „unter altem Kartenwert erzeugt“; der Schüler bleibt bis zur Entscheidung auf dem letzten bestätigten Stand; keine automatische Löschung. Das ist die vorsichtigste Variante.
2. **Veröffentlichung als `conflict` führen und Entscheidung verlangen:** Stärkere Sperre, aber die Runde darf nicht stillschweigend als kanonisch gelten. Der Lehrer muss entscheiden, ob der Stand historisch bleibt oder durch eine Korrektur ersetzt wird.
3. **`guidance_epoch` oder beobachteten Kartenwert an der Veröffentlichung speichern:** Erleichtert die automatische Klassifikation, benötigt aber eine zusätzliche V11-Struktur und eine eigene Migrationsentscheidung.
4. **Veröffentlichung stillschweigend verwerfen oder als konfliktfrei bestätigen:** Nicht zulässig; das würde eine tatsächlich erfolgte lokale Aktion löschen oder verschweigen.

**Empfehlung:** Option 1 oder 2, auf keinen Fall Option 4. Die genaue technische Lösung ist `E-19` und bleibt offen. Bis zur Entscheidung gilt: keine Veröffentlichung und keine Runde stillschweigend löschen, überschreiben oder als konfliktfrei bestätigen. Die lokale Wirkung auf Gerät A ist sofort; die Wirkung auf Gerät B ist erst nach der Synchronisation bekannt.

### 6.5 O-16a: gemeinsame Gruppenveröffentlichung und bestehendes Modell

Das bestehende Modell veröffentlicht **pro Schüler**: `publication.student_id`, getrennte öffentliche und interne Snapshots, eigene Runden und Rückmeldungen je Schüler. §6.2 schließt fremde Gruppenmitglieder aus dem jeweiligen Snapshot aus.

Eine echte gemeinsame Gruppenveröffentlichung mit **einem gemeinsamen öffentlichen Snapshot** würde damit mehrere Schülerdaten in einer Zeile vermischen. Sie würde Datenschutz und Datenminimierung, Konfliktlösung, Abwesenheit, individuelle Kopplungszustände, individuelle Rückmeldungen und die Booklet-Ausgabe grundlegend verändern. Diese Option ist mit dem bestehenden Modell nicht ohne eine ausdrückliche Architektur- und Sicherheitsentscheidung vereinbar.

Verträglich bleibt eine **Gruppenaktion**, die je Schüler getrennte Veröffentlichungen und Runden erzeugt, atomar und idempotent. Eine Gruppenveröffentlichung als gemeinsamer Umschlag mit getrennten Schüler-Payloads wäre allenfalls eine technische Bündelung, kein gemeinsamer Snapshot.

**Empfehlung:** Das bestehende Pro-Schüler-Modell beibehalten; `O-16a` bleibt offen. Keine gemeinsame Gruppenveröffentlichung mit einem gemeinsamen Snapshot ohne grundlegende Neubewertung von Datenschutz, Konflikt und Booklet.

### 6.6 Statusentscheidungen in der Stunde (frühere O-18-Planung entfernt)

**Die frühere O-18-Planung ist durch die Vereinfachungsentscheidung vom 08.12.2026 aufgehoben.** Es gibt keine gesonderte Verwaltung vorgemerkter Statusänderungen, keine zurückgehaltenen Vormerkungen, keine Entität `pending_status_change` und keine Zustände `pending`/`held`/`applied`/`discarded`.

Statusänderungen werden nur durch eine bewusste Aufgabenbearbeitung getroffen; direkte Aufgabenbearbeitungen bleiben möglich, sind aber keine Vormerkungen in der Vorbereitung. Die Vorbereitung kann freie private Hinweise wie „Tonleiter eventuell pausieren“ enthalten; diese sind kein maschinenlesbarer Statusauftrag. Beim Abschluss werden die tatsächlich getroffenen Statusentscheidungen nach D-31 berücksichtigt; danach werden die aktiven sichtbaren Aufgaben ermittelt. Bei ruhender Aufgabenführung (Karte Aus, nicht gekoppelt) entstehen keine Veröffentlichung, Übephase oder Runde; es werden keine Statusänderungen nachgeholt.

Die früheren technischen Punkte E-21/E-22 betrafen ausschließlich diese entfallene Funktion und sind keine aktuellen Anforderungen. Der Mehrgerätekonflikt E-19 zwischen Karteneinstellung und echter Aufgabenveröffentlichung bleibt bestehen und wird in §6.4 behandelt.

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

**Reihenfolge vor und nach V9:**

1. **Vor V9:** vollständige Sicherung der bestehenden **V8**-Datenbank einschließlich WAL/SHM und der vorhandenen Qupil-1.x-Backups; `PRAGMA integrity_check`; read-only-Prüfung; SHA-256; Wiederherstellung in einem separaten Profil testen.
2. **V9 zuerst auf einer isolierten Datenbankkopie erproben.** Noch keine echte Migration der produktiven Datenbank.
3. **Auf der isolierten V9-Kopie** vollständige Standard- und Internarchive erzeugen, zurücklesen und inhaltlich prüfen. Diese Archive sind der Nachweis, dass der verbesserte Generator mit den vorhandenen Daten funktioniert.
4. **Erst danach** die echte V9-Migration freigeben – und nur, wenn der Schutz vor alten Lehrergeräten nachweislich funktioniert und getestet ist.
5. **Nach V9 und vor jeder Löschung** für den betroffenen Schüler vollständige interne Archive erzeugen und prüfen. Ohne diese Prüfung ist keine Löschung erlaubt.

Alte Archivaufzeichnungen dürfen dabei weder stillschweigend überschrieben noch als bereits datenschutzgeprüft behandelt werden. Die Archivierung vor V9 ist keine Voraussetzung für die V8-Sicherung; die V8-Sicherung ist die Voraussetzung für den V9-Test auf einer Kopie.

Der Core-Baustein `V8MigrationArchive` (2e.3f.14) ist am 10.12.2026 implementiert und synthetisch geprüft. Er sichert die vollständige logische V8-Datenbank einschließlich WAL, Historie und unbekannter Tabellen, verschlüsselt sie blockweise und stellt sie in eine neue Testdatei wieder her. Er ist nicht produktiv verdrahtet, nicht unabhängig geprüft und ersetzt weder die spätere Übergangssperre noch den Nachweis, dass die Archive außerhalb des gefährdeten Geräts verfügbar sind. Details: [V8-Migrationsarchiv](qupil2-v8-migrationsarchiv.md).

### 7.3 Kopieren statt verschieben

Die Migration darf historische Tabellen nicht umschreiben:

- `note`, `piece`, `membership`, `activity`, `event`, `student_archive` bleiben inhaltlich unangetastet.
- Neue Tabellen bekommen Kopien/Verweise.
- `note`/`plan` erhalten nur zusätzliche Verknüpfungen (`session_id`); der Inhalt bleibt.
- `piece` erhält später nur zusätzliche Felder; Titel/Komponist bleiben.
- `task` bleibt als Altbestand erhalten; neue Aufgaben werden kopiert.
- Die neue Archivgenerierung liest **alte und neue Tabellen** und dedupliziert über `legacy_task_id`/Original-IDs.

Damit bleibt bei einem Fehler der alte Bestand vollständig nutzbar.

### 7.4 Alte Qupil-1.x- und Qupil-2.0-Altarchive

- Alte `student_archive`-Einträge bleiben unverändert erhalten.
- Die V9-Migration schreibt keine bestehenden `student_archive`-Inhalte um. Alte Einträge erhalten `format_version = 0`, kein `internal_content` und bleiben lesbar.
- Erst eine ausdrückliche neue Archivierung erzeugt eine getrennte Standard-/Internfassung. Vor einer erneuten Archivierung eines bestehenden Eintrags wird der alte Inhalt gesichert bzw. exportiert; kein stilles Überschreiben.
- `ArchiveFormat` macht sie lesbar; die Konvertierung ist eine Darstellungsänderung, keine Inhaltslöschung. Vorher wird eine Sicherung angelegt.
- Ihre bisherigen Inhalte gelten **nicht rückwirkend** als datenschutzgeprüfte Standardfassung. Sie können private oder fremde Inhalte enthalten.
- Eine automatische Zuordnung alter Archive zu einem Schüler allein anhand von Namensgleichheit findet **nicht** statt. Namensgleichheit ist kein verlässlicher Bezug.
- Alte Archive bleiben eigenständige, lesbare Archivaufzeichnungen. Ein neues Schülerarchiv enthält sie nicht automatisch.
- Eine spätere Zuordnung ist nur durch ausdrückliche manuelle Bestätigung mit belastbarer Evidenz zulässig.
- Kein Datum erfinden: Wenn `archived_on` leer ist, heißt es „Datum unbekannt“.
- Beim Anzeigen/Exportieren eines Altarchivs erscheint ein Hinweis, dass keine Zuordnung und keine Trennung in Standard/Privat verifiziert ist.
- `archiveHtml()` rendert alte Archive read-only; das Erzeugen eines neuen Archivs darf nicht als Nebenwirkung ein altes Archiv umschreiben.

### 7.5 Verbindliche historische Testwege und Belastungstests

Es sind zwei Testwege verbindlich:

**Testweg A – Qupil 1.x → Qupil 2 → Migration → Archiv**

1. Synthetische Qupil-1.x-Datenbank mit dem echten 1.4.1-Schema (`LegacyFixture`).
2. Import über `TakeOver`/`LegacyImporter` in eine frische Qupil-2-Datenbank.
3. Neue Migration auf das Zielmodell.
4. Vollständiges Schülerarchiv erzeugen.

**Testweg B – Qupil-2.0-Beta mit importierten Qupil-1.x-Daten und späteren Qupil-2-Daten**

1. Synthetische Qupil-1.x-Datenbank importieren.
2. Auf der importierten Qupil-2-Datenbank zusätzliche Qupil-2.0-Daten anlegen: neue Notizen, Planungen, Aufgaben mit Hinweisen/Feedback, Gruppenaufgaben, verbundene Unterrichtstage, Werke, Vorspiele, Aktivitäten, Bibliothek, Erinnerungen, Kopplung/Fragen, neue Archive.
3. Neue Migration auf das Zielmodell.
4. Vollständiges Schülerarchiv erzeugen.

Testweg B ist der wichtigste, weil er der tatsächlichen produktiven Nutzung entspricht.

**Fixtures mit erfundenen Daten:**

- **Qupil-1.x-Langzeitfixture:** 2014–2026, mehrere Schüler, zwei Einzelunterrichte, eine Gruppe, über 200 Notizen, 30 Werke, beendete Mitgliedschaften, Aktivitäten, Vorspiele, Bibliothek, Erinnerungen, zwei alte Archive.
- **Qupil-2-Beta-Fixture:** Schema 8 mit importierten Qupil-1.x-Daten und anschließenden Qupil-2-Daten, Planungen, Aufgaben, offenen/geschlossenen Aufgaben, verbundenen Unterrichtstagen, Gruppenkopien und alten Feedback-Rohdaten.
- **Messy-Fixture:** die vorhandenen `LegacyFixture::messyData()`-Fälle mit kaputten Daten, unlesbaren Daten, verwaisten Datensätzen.

**Abnahmeprüfungen:**

- Importzahlen und Datumsbereiche stimmen.
- Inhalte, Zuordnungen und Datumsangaben stimmen: Notiztexte, Werk-Titel/Komponisten, Aufgabentexte, Mitgliedschaftszeiträume, Aktivitäten, Vorspiele, Bibliothek, Fragen/Gelesen-Status.
- Alte und neue Archive bleiben getrennt und lesbar; Textproben bleiben erhalten; keine automatische Namenszuordnung.
- Keine fremden Schülerdaten im Archiv eines Schülers.
- Keine erfundenen Daten.
- Migration ist idempotent; zweiter Lauf erzeugt keine Duplikate.
- Alte Tabellen sind nach der Migration in ihren Inhaltsfeldern unverändert.
- Sicherung lässt sich wiederherstellen; Zahlen, Datensatzinhalte und Zuordnungen stimmen.
- Standardfassung und interne Fassung sind getrennt; die Standard-PDF enthält keine internen Inhalte.
- Vor einem Löschen ist die interne Fassung nachweislich gespeichert, zurückgelesen und gegen die relevanten Quelldaten abgeglichen.

**Große synthetische Belastungstests, getrennt von schnellen Regressionstests:**

- 1.000 Schüler, 100.000 Notizen, dazu Werke, Aufgaben, Planungen, Unterrichtszuordnungen und Archive.
- Eigener Testlauf/Testlabel, nicht im normalen schnellen `ctest`.
- Prüfung auf Absturz, Speicherverbrauch, Tabellenzahlen und referenzielle Zuordnung.
- **Nicht nur Stichproben und Gesamtzahlen:** vollständige Schlüsselmengen und Hashes der relevanten Inhalte, gezielte Inhalts- und Zuordnungsprüfungen über alle Datumsbereiche, unveränderte Originaltabellen, Sicherung/Wiederherstellung.
- Keine echten Schülerdaten.

**Fehlerfälle, Wiederholungen, Sicherung und Wiederherstellung:**

- fehlende Tabellen/Spalten, unlesbare Daten, verwaiste Datensätze, gleichnamige Schüler/Archive, abweichende Gruppenkopien, defektes JSON, Schreibfehler, Kopplungsfehler, Löschfehler, Migrationsabbruch,
- Migration/Archivierung zweimal,
- Sicherung vor Migration, Wiederherstellung in separatem Profil,
- nach fehlgeschlagener Migration unveränderte alte Datenbank.

Für echte Daten: **Trockenlauf auf einer Kopie** mit datenneutralem Bericht, dann erst die echte Migration nach ausdrücklicher Freigabe.

---

## 8. Kleinschrittige Implementierungsplanung

Die Reihenfolge folgt dem Vorschlag. Zwei technische Anpassungen sind nötig:

1. **Schritt 1 wird in 1a und 1b geteilt.** 1a ist Archivvollständigkeit und die sichere Trennung von Standard- und Internarchiv; 1b ist Löschschutz und Kopplung.
2. **Schritt 1a ist nicht schemafrei.** Die Felder `student_archive.internal_content` und `format_version` erfordern eine kleine Schemaerweiterung. Sie wird als **Schema V9** geführt.

Damit ergibt sich folgende Schemafolge:

| Schema | Inhalt | Schritt |
|---|---|---|
| **V9** | `student_archive.internal_content`, `student_archive.format_version`, `change_log.schema` | 1a; `change_log.schema` aus Phase 0b |
| **V10** | `teaching_area`, `teaching_card`, `card_unit`, `lesson_session`; `note.session_id`, `plan.session_id` | 2 |
| **V11** | `main_task`, `task_recipient`, `task_point`, `point_state`; Variantenfelder; `publication`, `feedback_round`, `feedback` | 3; Schritt 4 nutzt sie ohne neue Schema-Version |
| **V12** | `note.visibility`, optional `private_blocks`; `deletion_job`; `coupling.end_state` | 6 |

**Warum diese Aufteilung?**\
Vier kleine, klar abgrenzbare Schema-Schritte sind bei drei Lehrergeräten kontrollierbarer als ein großes Gerüst. Jeder Schritt hat eigene Sicherung, eigenen Trockenlauf und eigenen Rückfallweg. Die Koordination ist aufwendiger, aber die Abnahme und Fehlersuche bleiben überschaubar.

**Zwingende technische Anforderung vor einer produktiven V9-Aktivierung:** Die verbindliche additive, epochfähige Architektur muss umgesetzt und getestet sein. Dazu gehören mindestens: Capability-/Feature-Gates, signierte Epoch-Aktivierung mit erwarteter aktiver Gerätemenge und Baseline-Vergleich, ein gemeinsamer Sync-Koordinator für Nextcloud und WLAN, ein angepasster `LegacySyncGuard`, automatische lokale Migrationen mit Sicherung sowie die additive V9-Übernahme über `addedFields()`/`catch_up` und eine Archivpaar-Revision. Alte Clients werden nicht durch neuen Code am Schreiben gehindert; sie schreiben in den alten Strom, der nach dem Epoch-Wechsel nicht unkontrolliert in den aktiven Bestand einfließt. Ein harter Sync-Riegel oder manueller Cutover ist **nicht** der produktive Weg. Details: [Additive, epochfähige Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md).

### Technischer Umsetzungsstand der Schutzprüfung (07.12.2026)

Im Arbeitszweig `feature/v9-protected-migration` ist die V9-Migration weiterhin **nicht produktiv freigegeben**; `Schema::Version` bleibt 8. Die vorbereitende Öffnungsprüfung ist wie folgt abgesichert:

- Die gespeicherte Version wird über eine reguläre read-only-Verbindung auf der Originaldatenbank gelesen; committete WAL-Inhalte sind sichtbar. Kein `immutable=1`, keine manuellen Kopien.
- Fehlende, leere, nichtnumerische, negative oder Null-Versionen werden abgelehnt; neuere Versionen ebenfalls. Beide Versionsprüfungen verwenden dieselbe strenge Auswertung.
- Nach dem schreibbaren Öffnen wird die Version erneut geprüft, bevor `journal_mode` oder andere persistente Änderungen erfolgen.
- Ein vorhandener V9-Bestand wird vollständig validiert, bevor `PRAGMA journal_mode = WAL` läuft. Ein V8→V9-Migrationsschritt validiert das vollständige Bundle vor dem Commit; unvollständige V9-Bestände werden nicht repariert.
- Ein Widerspruch zwischen Version 8 und bereits vorhandenen V9-Spalten wird abgelehnt. `compactChangeLog()` prüft die tatsächliche Struktur **innerhalb derselben Transaktion**. Bei V9 wird die vollständige V9-Tabellendefinition verwendet und vor sowie nach dem Neuaufbau validiert. Nur Änderungen gleicher, gültiger und von der geöffneten Datenbank unterstützter Schema-Herkunft werden zusammengefasst; unterschiedliche oder unbekannte Herkunft bleibt getrennt. Ungültige Werte wie `0`/`-2` sowie noch nicht unterstützte neuere Versionen brechen die Kompaktierung vor dem Neuaufbau ab. Fehler und konkurrierende Schemawechsel rollen die Transaktion vollständig zurück.
- Eine fehlende oder leere Hauptdatenbankdatei mit vorhandenen WAL-/SHM-/Journal-Begleitdateien wird nicht als neuer Bestand behandelt, sondern abgelehnt.
- Im geschützten V9-Testpfad speichert `Store` die tatsächlich geöffnete Schema-Version in `change_log.schema`. Empfangene und weitergeleitete Änderungen behalten ihre Herkunft, einschließlich `-1` für unbekannt. Die V8-Datenbank bleibt ohne diese Spalte und liefert `SchemaUnknown`; Format 3 ist weiterhin nicht produktiv aktiviert.
- Die V8-Crash-Simulation nutzt ein Bereitschaftssignal des Helferprozesses und beendet ihn mit `QProcess::kill()`; `exitStatus()`/`exitCode()` werden wegen `TerminateProcess` auf Windows nicht ausgewertet. Die WAL-Datei wird vor und nach dem Beenden geprüft.
- Eine prozessübergreifende Cutover-Sperre ist weiterhin **nicht** umgesetzt; das verbleibende Race-Fenster zwischen Vorprüfung und schreibbarem Öffnen ist dokumentiert und durch die zweite Versionsprüfung abgemildert. Für die verbindliche Epoch-Architektur ist ein gemeinsamer Sync-Koordinator (M1) erforderlich; die fehlende Cutover-Sperre ist dafür kein Ersatz.

### Verbindliche Querschnittsanforderung – Benutzerführung bei Synchronisationssperren (Phase 0b)

**Status: verbindlich für Synchronisationssperren. Die frühere Bindung an `Qupil-Sync2` ist historisch; die Regeln gelten sinngemäß für Epoch- und Feature-Gates. Benutzerführung und Tests bleiben Freigabevoraussetzung.**

Normale Feldkonflikte bleiben automatisch nach dem bestehenden Last-Writer-Wins-Verfahren gelöst. Die folgenden Regeln gelten ausschließlich für Sperren wegen inkompatibler Programm-, Sync-Format- oder Datenbankversionen.

- **Kein Datenverlust und keine stille Veränderung:** Lokal noch nicht übertragene Änderungen, zurückgehaltene Änderungen und unter Quarantäne stehende Änderungen bleiben unverändert erhalten. Es gibt kein automatisches Verwerfen, kein Löschen und kein stilles Ersetzen durch einen anderen Stand.
- **Verständliche Alltagssprache:** Die Oberfläche erklärt, dass die Synchronisation vorübergehend angehalten ist, welches Gerät oder welche Version betroffen ist und was als Nächstes sicher möglich ist. Technische Begriffe und Fehlercodes stehen nicht im Vordergrund.
- **Konkrete, sichere Handlungsmöglichkeiten:** Angeboten werden nur nicht-destruktive Schritte wie erneut versuchen, warten, das andere Gerät aktualisieren, den Zustand beibehalten, Details kopieren oder eine sichere Hilfe öffnen. Gefährliche Entscheidungen wie „lokale Daten ersetzen“, „entfernte Daten ersetzen“, `ReplaceLocal`, `StartOver` oder Löschen werden in diesem Zusammenhang nicht angeboten.
- **Technische Details in separater Hilfe:** Eine eigene Hilfeansicht enthält bei Bedarf Geräte-, Format- und Schemastatus, den konkreten Sperrgrund, betroffene Änderungsbereiche und Quarantäneangaben. Die Hauptansicht bleibt verständlich und handlungsorientiert.
- **Nachvollziehbarer Status der zurückgehaltenen Änderungen:** Anzahl, Herkunft, Zeitpunkt und Status zurückgehaltener Änderungen werden verständlich angezeigt. Der Status bleibt auch nach einem Neustart erhalten; eine irreführende Erfolgsmeldung erscheint nicht.
- **Sichere Hilfe auch ohne einfaches App-Update:** Wenn ein Update eines Geräts nicht genügt oder nicht möglich ist, bleibt die Synchronisation kontrolliert angehalten. Die Oberfläche bietet dann sichere Eskalation an: lokale Daten sichern oder exportieren, technische Angaben für den Support bereitstellen, die Änderungen für eine gesonderte Prüfung aufbewahren. Es gibt keinen gefährlichen „Reparatur“-Weg, der Daten zusammenführt, ersetzt oder löscht.
- **Tests sind Freigabevoraussetzung:** Automatisierte und manuelle Tests prüfen verständliche Texte, sichere Handlungsoptionen, das Fehlen destruktiver Aktionen, den Erhalt und Status zurückgehaltener Änderungen nach Neustart, die Hilfeansicht sowie das Verhalten, wenn ein einfaches Update nicht ausreicht. Normale Feldkonflikte müssen weiterhin automatisch nach Last Writer Wins gelöst werden.

### Schritt 2d – Historischer Cutover-Entwurf: harte Sync-Sperre für Qupil-Sync2 (als produktiver Weg ersetzt)

**Status: Sicherheitsanalyse und technisches Zielbild des früheren Cutover-Wegs. Keine produktive Sync-Änderung, keine Cutover-Aktivierung. Durch die Architekturentscheidung vom 11.12.2026 ist dieser Weg als produktiver Entwicklungsweg ersetzt.**

**Historische Einordnung:** Die folgenden Abschnitte 2d/2e dokumentieren den früheren harten V8→V9-Cutover mit `Qupil-Sync2`, Format 3, Credential-Grenze und Manifest. Sie bleiben als Untersuchung, Test- und Zukunftspfad erhalten. Für die verbindliche produktive Architektur gelten additive Erweiterungen, Capability-/Feature-Gates und versionierte Sync-Epochs; siehe [Additive, epochfähige Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md). Insbesondere sind die Aussagen „alle drei Geräte koordiniert aktualisieren“, „alte Tokens widerrufen“ und „Cutover-Manifest atomar“ **keine aktuellen Entwicklungsanweisungen**.

#### Befund

- `FolderSync` schreibt verschlüsselt nach `Qupil/` (Nextcloud/WebDAV): `key.json`, `devices/<device>.bin`, `changes/<origin>/…`; die aktive Übertragung ist Sync-Format 2. Jedes Gerät schreibt nur seinen eigenen Änderungsordner.
- `WifiSession` spricht Protokollversion 2; die neue App prüft die Version im Klartext-Greeting und kann eine Verbindung ablehnen, bevor Änderungen ausgetauscht werden.
- `Store::applyRemote()` protokolliert empfangene Änderungen, wendet sie nach Last Writer Wins an und reicht sie weiter. Im geschützten V9-Testpfad bleibt die Schema-Herkunft erhalten (`change_log.schema`, unbekannt = `-1`).
- Gerätedateien und WLAN-`Peer` nennen `app`, `schema` und `format`. Das sind **Anzeige- und Warninformationen**, keine harte Sperre. Ein unveränderter alter Client ignoriert neue Prüfungen und kann weiterhin in den bisherigen Ordner schreiben.
- `FolderSync::Status::Outdated` greift erst, wenn ein neueres Dateiformat gelesen wird. Eine alte App liest den neuen Bereich gar nicht. Deshalb kann die neue App einen alten Client nicht durch eine eigene Versionsprüfung stoppen.

#### Zielarchitektur

1. **Getrennte Sync-Bereiche statt gemeinsamer Ordner.** Der bisherige Bereich `Qupil/` bleibt V8/Format 2 und kann von alten Clients weiter beschrieben werden. Der V9-Bereich `Qupil-Sync2/` ist ein neuer, getrennter Bereich mit eigener Sync-Passphrase und Format 3. Ein reiner Unterordner im selben Konto ist **logische Trennung**, keine serverseitig durchgesetzte Ordnergrenze; er schützt gegen den unveränderten alten Client, der seinen konfigurierten `Qupil/`-Pfad weiterverwendet. Für eine echte harte Grenze ist eine **serverseitige Credential-Grenze** erforderlich. Produktkompatibel ist dafür der gerätespezifische App-Passwort-Token aus Nextcloud Login Flow v2: Jedes Gerät erhält ein eigenes Token; nach dem Cutover werden alle alten Qupil-Tokens widerrufen, nur die aktualisierten Geräte verbinden sich neu. Das ist eine gewöhnliche, selbst bedienbare Nextcloud-Funktion ohne Administrator und ohne Zusatzkonto. Eine separate Freigabe bzw. ein separates Konto bleibt eine stärkere, aber nicht vorausgesetzte Option.
2. **Neue App liest den alten Bereich nach dem Cutover nicht mehr.** Kein automatischer Fallback, kein stilles Zusammenführen von `Qupil/` in V9. Der alte Bereich bleibt als Archiv und für die manuelle Rettung erhalten. Damit kann ein altes Gerät höchstens den alten Bestand verändern, nicht den V9-Bestand.
3. **Atomarer Cutover-Manifest.** Im neuen Bereich liegt ein `cutover.json` mit Generation, Status (`prepared`/`committed`), Koordinator-Gerät, erlaubten Geräte-IDs, Schema 9 und Format 3. Der erste Koordinator erzeugt es mit einer atomaren WebDAV-Bedingung (z. B. „nur anlegen, wenn nicht vorhanden“); ein zweites Gerät sieht den Zustand und tritt bei oder bricht ab. `prepared` aktiviert noch nichts; erst der atomare Wechsel zu `committed` erlaubt Schreibzugriffe im neuen Bereich. Ein Abbruch oder eine Unterbrechung lässt den alten Bereich und die lokale Datenbank unverändert. **Nachtrag 09.12.2026:** Die reale Nextcloud-Prüfung hat gezeigt, dass ein erfolgreicher Inhaltsschreibvorgang denselben ETag liefern kann; die Annahme einer belastbaren ETag-CAS ist damit widerlegt. Die atomare Erzeugung ist mit `If-None-Match: *` auf dieser Konfiguration nicht nachgewiesen. Bis zu einem belastbaren Serververtrag bleibt dieser Punkt Zielbild, nicht Produktgarantie.
4. **Freigabe- und Berechtigungsschritte.** Jedes der drei Lehrergeräte muss vor dem Cutover V8 vollständig mit dem alten Bereich synchronisiert, gesichert und aktualisiert sein und den Schritt ausdrücklich bestätigen. Die neue Sync-Passphrase und der neue Bereich werden nur auf diesen Geräten eingerichtet. Nach erfolgreichem Cutover wird die alte Freigabe archiviert oder die alten Zugangsdaten werden entzogen; neue Geräte erhalten nur den neuen Bereich. **Offen (Planungsvariante):** Ob tatsächlich alle drei Geräte vor dem Cutover zustimmen müssen oder ein kontrollierter späterer Beitritt eines offline gebliebenen Geräts zulässig ist, ist nicht entschieden (siehe „Nicht entschieden“ in Schritt 2e.2).
5. **Lokale Änderungen gehen nicht verloren.** Vor dem Cutover werden noch nicht übertragene Änderungen in den alten Bereich hochgeladen oder exportiert. Nach der lokalen V9-Migration werden sie mit ihrer Herkunft in den neuen Bereich übernommen; unbekannte Herkunft bleibt `-1`. Ein Abbruch vor dem Commit lässt lokale Datenbank und alten Bereich unverändert. Es gibt kein automatisches Verwerfen und kein Überschreiben.
6. **WLAN-Hartriegel.** Die neue App akzeptiert nach dem Cutover nur die neue Protokollversion und ein V9-taugliches Gegenüber; Protokoll 2 wird vor Authentifizierung und vor jedem `applyRemote()` abgelehnt. Ein alter Client kann eine neue App nicht zu Protokoll 2 zwingen; er kann nur mit anderen alten Clients kommunizieren. Die Versionsanzeige allein bleibt Komfort, nicht Sperre.
7. **Wiederherstellung und Neuinstallation.** Ein aus einer älteren Sicherung wiederhergestelltes V8-Gerät oder eine alte Geräte-ID wird nicht automatisch in den neuen Bereich aufgenommen. Es braucht eine bewusste Wiederaufnahme mit neuer Geräte-ID, Abgleich und Freigabe; der alte Bereich bleibt dabei unangetastet.
8. **Keine zwei Cutover.** Der Manifest-Status und die atomare Erzeugung sollen zwei konkurrierende neue Bereiche verhindern. Ein unterbrochener Cutover wird über `prepared` erkannt, kann wiederaufgenommen oder verworfen werden; vor `committed` schreibt kein neuer Client in den neuen Bereich. **Nachtrag 09.12.2026:** Die atomare Erzeugung ist derzeit nicht nachgewiesen; der ETag-basierte Weg ist auf der geprüften Nextcloud-Konfiguration keine belastbare CAS-Garantie. Die Aussage bleibt daher Zielanforderung, keine bereits erfüllte Schutzwirkung.

#### Wiederverwendung des Cutover-Mechanismus für V9 bis V12 (historische Option)

**Historische Einordnung (11.12.2026):** Die folgenden Aussagen beschreiben die frühere Cutover-Option. Sie ist **nicht** der produktive Standard; die produktive Architektur nutzt additive Erweiterungen, Capability-/Feature-Gates und versionierte Sync-Epochs. Die Sicherheitsprinzipien bleiben als Zukunftspfad dokumentiert.

**Bestätigt am 08.12.2026 als technisches Architekturprinzip der damaligen Cutover-Option.**

- Der Cutover-Mechanismus ist von Anfang an als **wiederverwendbares System** zu entwerfen, nicht als V9-Einmalcode. Manifest, Generation, Quell- und Ziel-Schema, Sync-Format, erlaubte Clients, Freigabe, Abbruch und Rollback werden je Übergang parametrisiert.
- Die Wiederverwendung eines bereits geprüften Mechanismus ist ausdrücklich erlaubt, wenn sie technisch sinnvoll ist. Sie ist nicht verpflichtend; nicht jede kompatible Schemaänderung benötigt einen Cutover. Additive oder für ältere Clients sicher ignorierbare Änderungen können den bestehenden Weg nutzen.
- Für V10, V11, V12 und spätere Übergänge sind Bedrohungsmodell, Verhalten alter Clients, Datenverlust, Abbruch, Rollback, automatisierte Tests und unabhängige Freigabe **erneut** nachzuweisen. Eine frühere Prüfung (etwa für V9) ist keine automatische Freigabe für eine spätere Version.
- Bei jedem Übergang ist erneut zu bestätigen, dass alte Clients keinen unkontrollierten Zugriff auf inkompatible Daten erhalten. Die Trennung der Sync-Bereiche, Berechtigungen und Protokoll-Sperren ist versionsspezifisch zu prüfen; die V9-Architektur darf nicht ungeprüft als ausreichend für V10–V12 gelten.
- Diese Wiederverwendung ändert nichts an den aktuellen Sperren: `Schema::Version = 8`, keine produktive V9-Migration, Format 3 nicht aktiv, `Qupil-Sync2` deaktiviert.

#### Umgesetzter Steuerungskern (2e.1)

Der erste isolierte Baustein liegt in `src/core/Cutover.h` und `src/core/Cutover.cpp`; die Tests stehen in `tests/tst_cutover.cpp`.

- `CutoverSpec` beschreibt eine Generation: ID, Quell-/Ziel-Schema, Quell-/Ziel-Sync-Format, Koordinator und zugelassene Geräte-IDs.
- Technische IDs sind kleingeschriebene ASCII-Kennungen aus Buchstaben, Ziffern, `-` und `_`, mit alphanumerischem Anfang und Ende und höchstens 128 Zeichen. Pfadtrenner, `.`/`..`, Steuerzeichen, Leerzeichen, Großbuchstaben und mehrdeutige Nicht-ASCII-Werte werden abgelehnt. Normale UUIDs mit Bindestrichen bleiben gültig; sichtbare Gerätenamen sind davon nicht betroffen.
- `CutoverManifest` verbindet den Spec mit `Unknown`, `Prepared` oder `Committed`.
- `CutoverPolicy` enthält explizit erlaubte Schema-/Format-Übergänge; es gibt keine eingebaute Annahme über Schema 9, V9 oder genau drei Geräte.
- `Cutover::prepare()` validiert den vollständigen Kandidaten und erzeugt nur bei Erfolg `Prepared`. `commit()` ist nur aus einem gültigen `Prepared`-Zustand möglich, verlangt die passende Generation und ist bei Wiederholung idempotent; auch ein wiederholter Commit wird gegen die aktuelle Policy erneut geprüft. Ein `Committed`-Zustand kann nicht über `prepare()` zurückgesetzt werden; `adopt()` lädt einen bereits persistierten Zustand, ohne ihn zu verändern.
- Geprüft werden unter anderem positive und unterstützte Versionen, exakte Policy-Übergänge, eindeutige Geräte-IDs, Koordinator-Freigabe, unbekannte Zustände, falsche Generationen und unzulässige Übergänge. Ungültige Eingaben lassen den Zustand unverändert.
- `tst_cutover` deckt V8→V9, V9→V10 und V11→V12, ein und mehrere Geräte, fehlende/ungültige Angaben, strikte technische IDs, unbekannte Zustände, gemischte Generationen, Wiederholung, Abbruch der Vorbereitung und das unveränderte `Committed` ab. Ergebnis: 17 QtTest-Einträge bestanden.

**Noch nicht garantiert:** Authentizität des Manifests, atomare WebDAV-Speicherung, Berechtigungsprüfung, serverseitige oder prozessübergreifende Sperre, serverseitige Persistenz und Anbindung an `FolderSync`/`WifiSession`. Eine harte Sperre für alte Geräte existiert erst nach der abgesicherten Integration mit den Sync-Wegen; der Steuerungskern allein ist keine solche Sperre.

#### Schritt 2e.2 – Isolierte lokale Manifest-Persistenz

Der zweite isolierte Baustein liegt in `src/core/CutoverManifestStore.h` und `src/core/CutoverManifestStore.cpp`; die Tests wurden in `tests/tst_cutover.cpp` erweitert.

- **Dateiformat:** Ein versioniertes JSON-Objekt (`manifest_version: 1`) enthält alle Felder aus `Cutover::Manifest`: Generation, Quell-/Ziel-Schema, Quell-/Ziel-Format, Koordinator, erlaubte Geräte und den Zustand `prepared`/`committed`. Es gibt keine feste Schema-9-, V9- oder Drei-Geräte-Annahme.
- **Striktes Lesen:** Pflichtfelder, Typen, unbekannte Felder, unbekannte Manifest-Versionen, unbekannte Zustände und doppelte JSON-Schlüssel werden abgelehnt. Die JSON-Verschachtelungstiefe ist auf 16 Ebenen begrenzt; tiefere Eingaben liefern `Malformed`. Nach dem Parsen läuft immer die vorhandene `Cutover::validate()`-Logik mit der aktuell übergebenen `CutoverPolicy`.
- **Fehlerzustände:** `Missing` ist kein bestätigter Cutover; `Malformed`, `Invalid` und `ReadError` sind getrennte Ablehnungen. Eine beschädigte oder unlesbare Datei wird nicht als `Unknown`-Erststart interpretiert und nicht überschrieben. Ein symbolischer Link am Manifestpfad – auch mit fehlendem Ziel – wird als `ReadError` abgelehnt und weder aufgelöst noch ersetzt.
- **Lokales Schreiben:** Der Standardpfad verwendet `QSaveFile` ohne direkten Schreib-Fallback. Die serialisierte Manifestgröße ist auf 1 MiB begrenzt und wird vor dem Schreiben geprüft. `load()` liest höchstens 1 MiB plus ein Prüfbyte und lehnt auch nach dem Lesen zu große Inhalte ab, damit ein während des Lesens gewachsener Inhalt erkannt wird. Ein fehlgeschlagener Schreibvorgang lässt die zuvor gültige Datei unverändert. Die optional injizierbare Writer-Funktion dient ausschließlich dem Test eines simulierten Schreibabbruchs.
- **Zustandsschutz:** Neu anlegen nur mit gültigem `Prepared`; identisches `Prepared`/`Committed` ist idempotent; `Prepared → Committed` nur für dieselbe Generation und denselben Spec; `Committed → Prepared`, andere Generationen und abweichende Specs unter derselben Generation werden abgelehnt. Eine ungültige Policy führt vor jedem Dateizugriff zur Ablehnung.
- **Grenzen:** Die lokale Dateiersetzung ist keine serverseitige Transaktion. Lesen, Vergleich und anschließendes Schreiben sind weder über mehrere Prozesse noch über Geräte atomar; Authentizität, Berechtigung, WebDAV-Atomarität, Mehrgerätekoordination und eine echte Sync-Sperre bleiben offen. Die Symlink-Prüfung betrifft den letzten Pfadbestandteil; Verzeichnis-Symlinks und ein Wechsel des Pfadeintrags zwischen Prüfung und atomarem Ersetzen bleiben außerhalb der lokalen Garantie. Ein lokal gelesenes `Committed` berechtigt nicht zur produktiven Aktivierung von `Qupil-Sync2`.
- **Tests:** Zum Abschluss von 2e.2 umfasste `tst_cutover` **40 QtTest-Einträge** (38 Testfälle plus `initTestCase`/`cleanupTestCase`); in der Linux-Prüfung alle bestanden. Abgedeckt sind unter anderem Neustart/`adopt()`, `Prepared → Committed`, idempotente Wiederholung, `Committed`-Schutz, andere Generationen/abweichende Specs, ungültige Policy, fehlende/leere/abgeschnittene/typ falsche/doppelte JSON-Daten, ungültige Geräte, Lesefehler, Schreibabbruch mit erhaltener alter Datei, V8→V9 sowie V9→V10, tief verschachteltes JSON, gültige und defekte symbolische Links sowie Schreib- und Lesegrößen über dem Limit. `tst_core` bestand ebenfalls.

**Abgrenzung des aktuellen Stores:** Der Store ist derzeit nicht produktiv angebunden und hat keinen produktiven Aufrufer. Der Dateipfad wird ausdrücklich übergeben; ein produktiver Ablageort ist nicht festgelegt. Seine Zustands- und Überschreibungsregeln gelten für eine einzelne Manifest-Datei. Eine globale Eindeutigkeit über mehrere Dateien, Geräte oder Server ist nicht garantiert. Das Verhältnis zwischen einer späteren lokalen Kopie und dem serverseitig verbindlichen Manifest ist offen. Das Verwerfen eines vorbereiteten Cutovers und ein Rollback nach `Committed` sind keine Funktionen des aktuellen Stores.

**Testgrenzen:** Die gezielten Symlink-Regressionstests laufen unter Unix; unter Windows werden diese speziellen Tests übersprungen. Die Größenprüfung erkennt auch einen zu groß gewordenen Dateiinhalt nach dem Lesen. Ein tatsächliches gleichzeitiges Anwachsen der Datei wurde jedoch nicht durch einen deterministischen Race-Test nachgewiesen. Erfolgreiche Plattform-Builds und allgemeine Tests sind nicht mit einem Nachweis sämtlicher plattformspezifischer Sicherheitsfälle gleichzusetzen.

**Nicht entschieden:** Die offene Frage, ob alle drei Lehrergeräte vor dem Cutover freigegeben sein müssen oder ein offline gebliebenes Gerät später ausdrücklich beitreten darf, bleibt bestehen. Die Aussagen in Zielarchitektur Punkt 4 und in der Gefahrenfalltabelle sind dazu Planungsvarianten, keine gemeinsam gültige Festlegung. Die lokale Manifest-Persistenz beantwortet die Frage nicht und ersetzt keine Gerätefreigabe.

#### Schritt 2e.3a – Bedingter Manifest-Transport und Koordinator (umgesetzt)

Der dritte isolierte Baustein liegt in `src/core/CutoverManifestCodec.h/.cpp`, `src/core/CutoverManifestTransport.h` und `src/core/CutoverManifestCoordinator.h/.cpp`; die Tests wurden in `tests/tst_cutover.cpp` ergänzt. Er ist netzwerkfrei, hat keinen produktiven Aufrufer und verändert weder `FolderSync` noch `WifiSession`, `SyncController` oder die Oberfläche. Der Baustein ist implementiert und automatisiert getestet; eine unabhängige Prüfung steht noch aus.

- **Gemeinsamer Codec:** `CutoverManifestCodec` enthält die bisherige strenge JSON-Serialisierung und -Dekodierung des lokalen Stores. Manifest-Version, Feldnamen, Pflichtfeld-/Typprüfung, Duplicate-Key-Schutz, 1-MiB-Limit, Verschachtelungstiefe 16 und `Cutover::validate()` mit der übergebenen Policy bleiben unverändert. `CutoverManifestStore` verwendet den Codec; die lokalen Persistenztests laufen unverändert. Es gibt keine zweite JSON-Implementierung für den Server.
- **Transportvertrag:** `CutoverManifestTransport` gilt für genau eine Manifest-Ressource und trennt `Missing`, `Found` und `Unavailable`. `Found` verlangt eine nicht-leere, undurchsichtige Revision; der Core interpretiert sie nicht. `createIfAbsent()` darf nur eine fehlende Ressource anlegen, `replaceIfRevision()` nur genau die gelesene Revision ersetzen. Kein unbedingtes Überschreiben, kein Löschen, keine automatischen Schreibwiederholungen. Die Anforderung an einen starken HTTP-ETag wird erst der spätere WebDAV-Adapter umsetzen.
- **prepare():** Prüft Spec und Policy vor jedem Transportzugriff. Bei fehlender Ressource wird ausschließlich ein gültiges `Prepared` bedingt angelegt. Ein identisches `Prepared` oder `Committed` wird idempotent akzeptiert; ein `Committed` wird nie zu `Prepared` zurückgesetzt. Andere Generationen, abweichende Specs sowie beschädigte oder policy-invalide Server-Manifeste werden abgelehnt und nicht überschrieben.
- **commit():** Akzeptiert nur dieselbe vollständige Spec, nicht allein dieselbe ID, und nur `Prepared → Committed`. Die zuvor gelesene Revision wird für `replaceIfRevision()` verwendet. Ein bereits identisches `Committed` ist idempotent; andere Generationen und Specs werden nie ersetzt.
- **Rücklesen:** Nach jedem bedingten Schreibversuch wird genau einmal erneut gelesen und mit dem Codec validiert. Ein 2xx-Status allein ist kein Erfolg. Ein verlorenes Feedback führt weder zu einem zweiten Schreibversuch noch zu einer unbestätigten Erfolgsmeldung. Ist der Endzustand nicht zuverlässig lesbar, lautet das Ergebnis `Unavailable`; ein lesbarer, aber nicht passender Zustand ergibt `Conflict`.
- **Ergebnisse:** `Prepared` und `Committed` bezeichnen den bestätigten Manifestzustand; `Conflict` einen lesbaren, aber abweichenden Zustand; `InvalidRequest` eine ungültige lokale Spec oder Policy ohne Transportzugriff; `InvalidRemote` ein beschädigtes, zu großes oder policy-invalides Server-Manifest; `Unavailable` einen nicht bestätigbaren Zustand. `Result::wrote` ist nur wahr, wenn ein bedingter Write `Written` meldete und der Zielzustand anschließend bestätigt wurde.
- **Tests:** `tst_cutover` umfasst jetzt **63 QtTest-Einträge** (61 Testfälle plus `initTestCase`/`cleanupTestCase`); 23 neue Koordinator-Testfälle. Abgedeckt sind unter anderem zwei parallele `prepare`-/`commit`-Versuche mit genau einem Gewinner, identische und abweichende Specs, kein Überschreiben durch den Verlierer, ungültige lokale Anfragen ohne Transportzugriff, beschädigte/zu große/policy-invalide Server-Manifeste, fehlende oder leere Revision, nicht verfügbarer Transport, verlorene Schreibantwort mit und ohne tatsächliche Speicherung, nicht mögliches Rücklesen sowie ein gemeldetes `Written` ohne tatsächliche Zustandsänderung. Die Rennen werden über kontrollierte Hooks im Fake-Transport deterministisch nachgestellt, nicht über Thread-Timing. In der Linux-Prüfung bestanden `cutover`, `core`, `languagemanager`, `metronome`, `notes`, `tasks` und `qml_smoke`; UI-, Plattform- und Gerätetests wurden nicht ausgeführt.
- **Grenzen:** Der Koordinator selbst enthält keinen WebDAV-Adapter; 2e.3b ergänzt ihn synthetisch, aber ohne Nachweis gegen eine echte Nextcloud. Es gibt keinen produktiven Aufrufer und keine Anbindung an die Sync-Wege. Der Koordinator schützt vor verlorenen Updates, nicht vor einem autorisierten Schreiber, der das Manifest gezielt ersetzt. Authentizität, Berechtigung, globale Generationseindeutigkeit über mehrere Dateien, eine prozessübergreifende Sperre, das Verwerfen eines `Prepared`, ein Rollback nach `Committed`, die Freigabe der drei Lehrergeräte und die spätere lokale bzw. serverseitige Autorität bleiben offen. Ein bestätigtes `Committed` ist ausschließlich ein koordinierter Manifestzustand und keine Berechtigung zur produktiven Aktivierung von `Qupil-Sync2`.
- **Nächster Schritt:** Die WebDAV-Anbindung ist als separater Schritt 2e.3b implementiert und synthetisch geprüft. Der Nachweis gegen eine echte, wegwerfbare Nextcloud-Testfreigabe und die unabhängige Prüfung stehen noch aus.

#### Schritt 2e.3b – Bedingter WebDAV-Adapter (implementiert, synthetisch geprüft)

Der Adapter liegt in `src/app/WebDavCutoverManifestTransport.h/.cpp`, implementiert den unveränderten `CutoverManifestTransport` für genau eine explizit konfigurierte Manifest-Ressource und liegt bewusst im App-/Netzwerkbereich. `qupilcore` bleibt ohne Netzwerkabhängigkeit. Es gibt keinen produktiven Aufrufer; `WebDavFolder`, `FolderSync`, `WifiSession`, `SyncController`, `AppController` und die Oberfläche bleiben unverändert.

- **GET:** Liest die Ressource, wertet `ETag` aus und gibt ihn unverändert als undurchsichtige Revision zurück. Der Adapter sendet ausdrücklich `Accept-Encoding: identity`, damit kein repräsentationsspezifischer gzip-ETag entsteht. Fehlendes `Content-Encoding` und explizites `identity` sind zulässig; `gzip`, `br`, andere Codierungen, mehrdeutige oder leere Angaben führen zu `Unavailable`. Ein erkennbar komprimierungsveränderter ETag, insbesondere die Apache-Variante mit `-gzip`, wird fail-closed abgelehnt und niemals durch Abschneiden repariert. `OC-ETag` wird nicht als ungeprüfter Fallback verwendet. Nur ein nicht-leerer, starker, korrekt zitierter ETag wird akzeptiert; `W/…`, fehlende, leere oder unquotierte Werte führen zu `Unavailable`. 200 mit starkem ETag ist `Found`, 404 ist `Missing`, 401/403/5xx/Netzwerk-/TLS-/Timeoutfehler sind `Unavailable`. Die Antwort wird über `Content-Length` und zusätzlich beim tatsächlichen Empfang auf 1 MiB begrenzt; ein zu großer, abgeschnittener oder längeninkonsistenter Body wird nicht als `Found` zurückgegeben.
- **Anlegen:** `PUT` mit `If-None-Match: *`. 200/201/204 sind `Written`, 412 ist `Conflict`; 401/403/409/423/429/5xx/3xx/Timeout und unbekannte Status sind `Unavailable`. Kein unbedingtes PUT, kein Löschen, kein interner Wiederholungsversuch.
- **Ersetzen:** `PUT` mit exakt dem zuvor gelesenen `If-Match`-Wert. Fehlende, schwache oder ungültige Revisionen werden vor dem Netzwerkzugriff abgelehnt. 200/204 sind `Written`, 412 und 404 sind `Conflict`; 201 und alle anderen nicht bestätigten Status sind `Unavailable`. Eine fehlende Datei wird nicht neu angelegt.
- **Sicherheitsverhalten:** `ManualRedirectPolicy`; Weiterleitungen werden vollständig abgelehnt, damit keine Zugangsdaten an einen anderen Host gehen. HTTPS ist der Regelfall; unverschlüsseltes HTTP wird nur für numerische Loopback-Adressen der synthetischen Tests akzeptiert. Hostnamen wie `localhost` werden abgelehnt. Für solche HTTP-Testverbindungen setzt der Adapter am eigenen `QNetworkAccessManager` ausdrücklich `QNetworkProxy::NoProxy`; HTTPS behält die normale Proxykonfiguration. TLS-Zertifikatsfehler werden nicht ignoriert. Zugangsdaten stehen nur im `Authorization`-Header, nicht in Fehlermeldungen. Eine absolute Zeitgrenze über `timeoutMs` begrenzt die gesamte Anfrage; fortlaufend empfangene kleine Datenmengen verlängern sie nicht. Bei Überschreitung wird abgebrochen und `Unavailable` gemeldet. Für PUT wird ein sequenzielles Upload-Gerät verwendet, damit Qt einen verlorenen PUT nicht automatisch erneut sendet; HTTP/2 ist für diesen Adapter deaktiviert, damit dieser HTTP/1.1-Schutz nicht durch Stream-Wiederholungen umgangen wird. Der Adapter führt genau eine Anfrage pro Operation aus.
- **Tests:** `tst_webdav_cutover` umfasst **26 QtTest-Einträge** (24 Testfälle plus `initTestCase`/`cleanupTestCase`) und läuft gegen einen lokalen `QTcpServer` auf 127.0.0.1, ohne externe Dienste oder echte Zugangsdaten. Geprüft sind starker/schwacher/fehlender/ungültiger ETag, 404 versus 401/403/500, Größen- und `Content-Length`-Grenzen, fehlendes und zu großes `Content-Length`, `Accept-Encoding: identity` bei GET, fehlendes/exaktes/unerwartetes/mehrdeutiges `Content-Encoding`, Ablehnung von `gzip` und `-gzip`-ETags, erfolgreiches Anlegen und Ersetzen mit exakten Precondition-Headern, 412/404-Konflikte, unbekannte Status, Inaktivitäts-Timeout, absolute Gesamtzeit bei fortlaufenden kleinen Datenmengen, Verbindungsabbruch, verlorene Schreibantwort nach tatsächlicher Speicherung, genau eine PUT-Anfrage ohne automatische Wiederholung, kein unbedingter PUT, abgelehnte Weiterleitung ohne Zugriff auf den Zielhost, numerische Loopback-/NoProxy-Grenze sowie die Integration mit `CutoverManifestCoordinator` (erfolgreicher Ablauf, konkurrierender Anlegeversuch, konkurrierender Commit und verlorene Commit-Antwort mit Rücklesen über kontrollierte Serverzustände).
- **Grenzen:** Die synthetischen Tests beweisen die Client-seitige Header- und Statusabbildung, nicht die Atomarität einer realen Nextcloud-Installation. Ein zu kleines `Content-Length`, hinter dem der Server zusätzliche Bytes sendet, ist clientseitig nicht erkennbar, wenn der HTTP-Stack nur die deklarierte Länge liefert; die 1-MiB-Grenze auf der tatsächlich gelieferten Antwort und die Codec-Prüfung bleiben wirksam. HTTPS, TLS-Zertifikatsprüfung, HTTP/2, die HTTPS-Proxy-Konfiguration und reale Nextcloud-Konfliktfälle wurden nicht synthetisch geprüft. Authentizität, Berechtigung, globale Generationseindeutigkeit, Abbruch/Verwerfen, Rollback und die produktive Anbindung bleiben offen.

**Nachtrag 09.12.2026 – gzip-ETag-Korrektur (2e.3c.3b):** Der erste reale sequenzielle Test scheiterte bei C mit HTTP 412. Die rein lesende Untersuchung gegen die lokale Nextcloud 35.0.3 bestätigte: Qt erhielt ohne explizite Identitätsanforderung eine gzip-Antwort mit einem 39-stelligen ETag samt `-gzip`; `Accept-Encoding: identity` lieferte den kanonischen 34-stelligen ETag. `OC-ETag` und `DAV:getetag` waren kanonisch. Die frühere Vermutung, der abgelehnte zweite PUT habe den ETag verändert, ist damit nicht bestätigt. Der Adapter sendet bei GET nun `Accept-Encoding: identity` und lehnt andere/mehrdeutige Content-Encodings sowie `-gzip`-ETags fail-closed ab. Ein rein lesender Test gegen die bestehende P0-Datei bestätigte den kanonischen ETag und die bytegenaue P0-Datei. Die sequenziellen bedingten Schreibzugriffe A–D wurden nach der Korrektur noch nicht erneut ausgeführt.
**Verbindliche Produktanforderung (09.12.2026):** Qupil 2 muss mit einem gewöhnlichen, bereits vorhandenen Nextcloud-Zugang bei einem beliebigen kompatiblen Hosting-Anbieter funktionieren. Eine Lehrkraft ohne Administrationskenntnisse soll ihren üblichen Zugang in Qupil einrichten können, ohne Server, Datenbanken, zusätzliche Dienste, Nextcloud-Apps, Administratorrechte oder eigene Infrastruktur zu betreiben. Zulässig sind nur reguläre, unterstützte WebDAV-/Nextcloud-Schnittstellen, die ein gewöhnlicher Nutzer selbst verwenden kann. Die lokale Podman-Instanz ist nur Entwicklungsumgebung. Ein neuer Ordner ist logische Trennung, keine serverseitig durchgesetzte Isolation; für die Altgeräte-Grenze ist der gerätespezifische App-Passwort-Token aus Login Flow v2 und dessen Widerruf die produktkompatible serverseitige Credential-Grenze. Ein separates Konto oder eine separate Freigabe bleibt eine stärkere, aber nicht vorausgesetzte Option.

**Nachtrag 09.12.2026 – ETag-CAS-Befund (2e.3c.3d, nicht normativ):**

- Der reale sequenzielle Lauf `beb23a2d…` schrieb P0 (337 Byte, `prepared`) und P1 (338 Byte, `committed`) in derselben Sekunde. Der ausgelieferte ETag blieb `bbb2f1b2…`, obwohl sich der Inhalt änderte. P0 und P1 unterscheiden sich nur in der Zustandszeichenkette; die frühere Annahme gleicher Größen ist falsch.
- Ursache ist die Wiederverwendung des alten Cache-ETags im Nextcloud-Scanner: `storage_mtime` ist sekundengenau gleich; `Scanner::scanFile()` übernimmt bei gesetztem `REUSE_ETAG` und fehlendem `IReliableEtagStorage` den alten Cache-ETag. `Local::calculateEtag()` würde für P1 einen anderen Wert liefern, wird aber nicht neu angewandt.
- Sabre prüft `If-Match` gegen `Node::getETag()` und damit gegen denselben Cache-Wert. Ein veraltetes `If-Match` kann daher erfolgreich sein. Das Rücklesen des Koordinators bestätigt nur den Nachzustand; es ersetzt keine atomare Schreibbedingung.
- Selbst mit einem frischen ETag ist `If-Match` auf diesem Stack kein CAS: Sabre prüft die Precondition vor der Methode; die Schreibsperre wird erst danach erworben und validiert den ETag nicht erneut. Ein verspäteter Request kann daher nach einem anderen Schreiber schreiben. Nextclouds Sperren serialisieren allenfalls, sie ersetzen keine atomare Compare-and-Swap-Operation.
- Der abgebrochene D-Test wäre mit E0 kein Stale-Test mehr, sondern ein Überschreiben der aktuellen Repräsentation; er wurde nicht ausgeführt. Weitere Nextcloud-Schreib-, D-, Konkurrenz- und Fault-Injection-Tests bleiben gesperrt, bis ein belastbarer Serververtrag oder ein anderer Nachweis vorliegt.
- `If-None-Match: *` ist aus dem installierten Sabre-/Nextcloud-Code nicht als atomar belegbar: Sabre prüft die Precondition vor der Methode, `createFile` prüft die Existenz nicht erneut unter einer atomaren Sperre, und Nextclouds Upload-Sperre ist keine CAS-Semantik. Bei ObjectStore ist auch `MKCOL` nicht atomar. Die sequenziell beobachtete 412-Antwort beweist daher keine Parallel-Atomarität.
- **Status:** keine produktive Integration; `Schema::Version = 8`, keine V9-Migration, `Qupil-Sync2` deaktiviert. Die feste `If-None-Match:`-Marker-Variante ist ohne nachgewiesene atomare Create-Garantie nicht tragfähig. Produktkompatibel bleibt nur ein koordinatorgeführtes Modell mit eindeutigen, unveränderlichen Generationen, geräteeigenen Genehmigungen und Widerruf alter App-Passwörter; es ist noch nicht implementiert oder nachgewiesen. Eine eigene Server-CAS-Komponente ist nur theoretischer Vergleich und keine Produktlösung.

- **Reale Nextcloud-Prüfung:** Der sequenzielle Lauf hat gezeigt, dass ein erfolgreicher Inhaltsschreibvorgang denselben ETag liefern kann. Der Nachweis atomarer `If-Match`-/`If-None-Match`-Semantik unter konkurrierenden Zugriffen ist damit nicht erbracht; der installierte Code spricht gegen eine atomare Create-Garantie. Weitere Schreibtests bleiben gesperrt.

#### Gefahrenfälle und Schutzwirkung

**Hinweis:** Die folgenden Schutzwirkungen sind überwiegend Zielverhalten und Testziele, keine bereits implementierten Schutzmechanismen. Die Zeile zum ausgeschalteten Gerät beschreibt eine Planungsvariante; die Freigaberegel ist offen (siehe 2e.2). Unabhängig davon bleiben die Sicherheitsanforderungen: keine stillschweigende Übernahme alter Änderungen, kein Datenverlust, kein automatisches Schreiben inkompatibler Daten durch ein später zurückkehrendes Gerät; eine spätere Wiederaufnahme erfordert ausdrücklichen Abgleich und Freigabe.

| Fall | Was ein altes Gerät noch kann | Schutz des V9-Bestands | Lokale, noch nicht übertragene Änderungen | Sicherer Abbruch | Synthetischer Nachweis |
|---|---|---|---|---|---|
| Gerät war beim Update ausgeschaltet | Schreibt später in `Qupil/` (Format 2) oder sendet WLAN-Protokoll 2 | Neue App liest `Qupil/` nicht mehr; getrennte Freigabe/Zugangsdaten; WLAN-Protokoll 2 wird abgelehnt | Bleiben im alten Gerät bzw. im alten Bereich erhalten; keine automatische Löschung | Cutover kann ohne dieses Gerät abgeschlossen werden (Planungsvariante; Freigaberegel offen); spätere Aufnahme nur über expliziten Abgleich | `MemoryFolder`: alter Schreiber schreibt alten Root nach Cutover; V9-Snapshot bleibt unverändert |
| Altes Gerät synchronisiert Tage später | Schreibt alte Änderungen in `Qupil/`; kann neuen Bereich nicht erreichen | Neue App ignoriert den alten Bereich; V9 wird nicht verändert | Bleiben im alten Bereich und auf dem Gerät; manuell exportierbar | Kein automatischer Merge; alter Bereich bleibt als Archiv | Alter Root-Schreibvorgang nach Cutover, neuer Client liest nur neuen Root |
| Wiederherstellung aus älterer Sicherung | Alt-App schreibt alten Bereich; neue App mit V8-Sicherung | V8/Format 2 wird nicht automatisch in V9 aufgenommen; alte Geräte-ID wird erkannt; neuer Bereich bleibt unangetastet | Sicherung und lokale Änderungen bleiben erhalten; Wiederaufnahme nur nach Abgleich | Neuer Bereich bleibt gesperrt, bis Geräte-ID und Datenstand freigegeben sind | V8-Fixture wiederherstellen, Beitritt versuchen, Schreibversuche auf V9 ablehnen |
| Alte App schreibt weiter in bisherigen Nextcloud-Ordner | Vollzugriff auf den alten Bereich | Neuer Bereich hat eigene Freigabe/Zugangsdaten; neue App liest den alten Bereich nicht; alte Änderungen erreichen V9 nicht | Bleiben im alten Bereich; kein Verlust, aber kein automatischer V9-Merge | Alter Bereich bleibt lesbar/archiviert; neue App startet nicht aus ihm | Zwei `MemoryFolder`-Bereiche; alter Schreiber schreibt nur alten Root |
| Cutover wird mittendrin unterbrochen | Alt-App kann weiter alten Bereich schreiben | Manifest bleibt `prepared`; neue App schreibt nicht in den neuen Bereich; lokale Migration ist transaktional | Lokale Datenbank und alter Bereich bleiben unverändert | `prepared` verwerfen oder wiederaufnehmen; `committed` nur atomar | Fehler nach `prepared` injizieren; kein V9-Schreibzugriff, Retry idempotent |
| Gerät hat lokal noch nicht übertragene Änderungen | Änderungen liegen lokal oder im alten Bereich | Vor Cutover Upload/Export; nach Migration Übernahme mit Schema-Herkunft; V8-Historie bleibt `-1` | Werden nicht verworfen; bleiben bis zur bewussten Übernahme lesbar | Abbruch vor Commit lässt lokale DB und alten Bereich unverändert | `Store`-Test: lokale V8/V9-Änderungen, Cutover-Abbruch, erneutes Lesen unverändert |
| Zwei Geräte starten Cutover gleichzeitig | Beide könnten neuen Bereich anlegen wollen | Atomares Manifest; genau ein Koordinator; zweites Gerät tritt bei oder bricht ab | Keine Änderung an lokalen Daten durch den Verlierer | Verlierer schreibt nichts; nach Statusklärung erneut versuchen | Zwei parallele `create`-/`commit`-Versuche auf `FakeManifestTransport`: genau ein Gewinner; der Verlierer überschreibt nichts |
| Alte App sendet über WLAN | Sendet Protokoll 2 an neue App oder alten Peer | Neue App prüft Protokollversion vor Authentifizierung/Änderungen und lehnt ab; alter Client kann neues Protokoll nicht vortäuschen | Bleiben lokal; kein `applyRemote()` | Verbindung wird geschlossen; kein neuer Bereichszustand | `FrameChannel` mit v2-Hello: `Outdated`, keine Änderung; neuer Client gegen alten Server ebenfalls `Outdated` |

#### Teststrategie (synthetisch; 2e.3a-/2e.3b-Teile umgesetzt, übrige Punkte offen)

- `MemoryFolder` mit zwei getrennten Wurzelbereichen: alter Client schreibt nur den alten Root, neuer Client liest/schreibt nur den neuen Root; V9-Änderungsprotokoll, Schema-Herkunft und Felduhren bleiben unverändert.
- Manifest-Rennen und kontrollierte Fehler zwischen `prepared` und `committed` sind für 2e.3a durch `FakeManifestTransport` in `tests/tst_cutover.cpp` umgesetzt; Wiederholung ist idempotent, der Verlierer überschreibt nichts.
- Für 2e.3b prüft `tests/tst_webdav_cutover.cpp` den WebDAV-Adapter und seine Integration mit dem Koordinator gegen einen lokalen HTTP-Testserver; die reale Nextcloud-Atomarität bleibt offen.
- `FrameChannel` mit Protokoll-2- und Protokoll-3-Greetings in beiden Richtungen; Ablehnung vor jedem Datenaustausch.
- `Store`-Tests für lokale, empfangene und weitergeleitete Änderungen mit `schema=9` und `-1`; V8 bleibt unverändert.
- Wiederherstellung eines V8-Fixtures und versuchter Beitritt zum V9-Bereich; keine Schreibzugriffe, keine stillen Merges.
- Keine echten Nextcloud- oder Lehrerdaten; keine produktive Aktivierung.

#### Offene Freigaben

- **Altgeräte-Grenze:** Der neue Bereich ist ohne serverseitige Credential-Grenze nur logisch getrennt. Produktkompatibel ist der Widerruf der alten gerätespezifischen App-Passwörter aus Login Flow v2 und eine erneute Verbindung nur der aktualisierten Geräte. Das ist eine gewöhnliche Nextcloud-Selbstbedienungsfunktion ohne Zusatzkonto; die genaue Benutzerführung und die Reihenfolge (alle neuen Geräte verbunden, dann alte Tokens widerrufen) sind festzulegen. Eine separate Freigabe bzw. ein separates Konto bleibt optional stärker.
- **ETag-/CAS-Garantie:** 2e.3b ist implementiert und synthetisch geprüft, aber der reale sequenzielle Lauf hat die Annahme eines zuverlässig wechselnden starken ETags widerlegt. `If-None-Match: *` ist aus dem installierten Code nicht als atomar belegbar. Der Nachweis echter Nextcloud-Eigenschaften unter konkurrierenden Zugriffen, Konfliktfälle, TLS und HTTP/2 sowie die unabhängige Prüfung stehen weiter aus; weitere Schreibtests bleiben gesperrt.
- UI- und Freigabeprozess für die drei Geräte, Wiederaufnahme nach Sicherung und Abbruch.
- Unabhängige Prüfung und ausdrückliche Freigabe der späteren sicherheitskritischen Sync-/Mehrgeräte-Integration vor deren Implementierung oder Aktivierung. Die isolierten Bausteine 2e.1 und 2e.2 wurden bereits unabhängig geprüft; 2e.3a und 2e.3b sind implementiert und automatisiert getestet, aber noch nicht unabhängig geprüft. Daraus folgt keine Freigabe für die Integration.

**Unverändert:** `Schema::Version = 8`; keine produktive V9-Migration; Sync-Format 3 nicht aktiv; `Qupil-Sync2` deaktiviert; keine echten Lehrerdatenbanken.

**Aktueller V9-Core-Teststand (10.12.2026):** Die isolierten Bausteine `V9HistoryGate`, `V9HistoryContextProvider`, `V9ReceiveService`, `V9BatchEnvelopeCodec`, `V9BatchTransportPayload`, `V9BatchFileAdapter` und `V9SyncWorker` sind implementiert und synthetisch geprüft. Der Worker läuft im Test direkt über `WebDavFolder` gegen einen lokalen HTTP-Server; eine zusätzliche V9-WebDAV-Adapterklasse ist dafür nicht erforderlich. `V8MigrationArchive` (2e.3f.14) ist als Core-Baustein implementiert und synthetisch geprüft: vollständiges verschlüsseltes V8-Archiv je Gerät, unabhängige Archivprüfung und Wiederherstellung in eine neue Testdatei ohne Identitätswechsel. Es ist noch nicht produktiv verdrahtet und nicht unabhängig geprüft. Der Aktivierungsvertrag verlangt zusätzlich je Gerätearchiv einen erfolgreichen `restoreVerified`-Nachweis und die überprüfbare Verfügbarkeit außerhalb des gefährdeten Geräts. `V9BaselineInitializer` (2e.3f.15) initialisiert auf einer separaten V9-Testkopie frische aktive Origins: Die alte V8-Historie wird nach `v8_change_archive` kopiert, alte Origins werden geschlossen und neue Änderungen beginnen bei Schema 9/Sequenz 1. Offen bleiben der A4-Gruppenbeitritt, das persistente Migrations-Gate, die produktive Übergangs-/Sperrarchitektur, der harte V8-Sync-Riegel und die atomare Same-Seq-Sicherung. **Verbindliche Reihenfolge seit 10.12.2026:** zuerst `V8MigrationArchive` mit geprüfter Wiederherstellung (synthetisch erledigt), danach frische aktive V9-Origins auf einer geschützten Testkopie (synthetisch erledigt), danach der weitere Aktivierungsvertrag einschließlich harter V8-Sync-Riegel. Details und Testnachweise: [V9-Synchronisation: Bausteine, Sequenzschutz und HTTP-Teststand](qupil2-v9-sync-bausteine.md), [V8-Migrationsarchiv](qupil2-v8-migrationsarchiv.md), [Geschützte V9-Baseline-Initialisierung](qupil2-v9-baseline-initializer.md).

---

### Schritt 1a – Archivvollständigkeit und sichere Standard-/Intern-Trennung

**Kleine Schema-Migration V9; kein neues Aufgabenmodell, keine Karten/Stunden, keine Schüler-App.**

**Teil 1a.1 umgesetzt (11.12.2026):** Getrennte Standard-/Internarchive auf
der geschützten V9-Testkopie, atomare Speicherung und Rückleseprüfung, V8-Pfad
unverändert. Details und Grenzen:
[Getrennte Standard- und Internarchive](qupil2-schuelerarchive-standard-intern.md).

#### Was konkret implementiert wird

1. **Schema V9:**
   - `student_archive.content` bleibt die **Standardfassung für den PDF-Export** (ohne ausdrücklich private Inhalte; keine Datenschutzgarantie).
   - `student_archive.internal_content` kommt neu hinzu und enthält die **vollständige interne Fassung**.
   - `student_archive.format_version` unterscheidet alte Archive (`0`) von neuen getrennten Archiven (z. B. `2`).
2. **Archivgenerator aufteilen:**
   - `studentArchiveHtmlStandard(studentId)` für die PDF-Standardfassung,
   - `studentArchiveHtmlInternal(studentId)` für das vollständige interne Archiv,
   - gemeinsame Bausteine, keine zweite fachliche Archivlogik.
3. **Inhalt der Standardfassung:**
   - Name, Instrument und Unterrichtszeiträume,
   - Unterricht/Mitgliedschaften,
   - Notizen und Notizblöcke (normale freie Notizen; alte unmarkierte Notizen gelten nach D-35 als normal),
   - Werke,
   - Aktivitäten,
   - Vorspiele,
   - Aufgaben/Punkte/aktueller Rückmeldestand der Beta-Tester,
   - **keine** Kontakt-/Adress-/Elterndaten, **keine** freien Schüler-/Elternnotizfelder, **keine** Leihinstrument-/Bibliotheksdaten,
   - keine Vorbereitungstexte, keine Schülerfragen/Gelesen-Status, keine vollständige Rückmeldungshistorie, keine alten Archivinhalte.
4. **Inhalt der internen Fassung:**
   - alles aus der Standardfassung,
   - zusätzlich Kontakt-/Adress-/Elterndaten, freie Schüler-/Elternnotizen, Leihinstrument-/Bibliotheksdaten, Vorbereitungstexte, Schülerfragen/Gelesen-Status, vollständige Rückmeldungsdetails, interne Aufgaben-/Punktinformationen und sonstige lehrerinterne Inhalte.
5. **Bestehende Kette anpassen:**
   - `archiveStudent()` erzeugt beide Fassungen und schreibt sie **atomar in einer Transaktion bzw. einem Batch**: entweder beide sind erfolgreich oder keine Fassung gilt als gespeichert.
   - Beide Fassungen werden nach dem Schreiben zurückgelesen und inhaltlich geprüft; ein teilweise aktualisierter Eintrag ist ein Fehler.
   - `archiveHtml()` zeigt für neue Archive die interne Fassung (Lehreransicht).
   - `archiveEntry()` exportiert für neue Studentenarchive die Standardfassung `content`.
   - Bei einem Schreibfehler einer der beiden Fassungen gilt die Archivierung als fehlgeschlagen; keine Erfolgsmeldung.
6. **Standard-PDF-Hinweis nach D-34/D-35:**
   - Vor dem Export erscheint der verständliche Hinweis, dass ältere unmarkierte freie Notizen vertrauliche Aussagen oder beiläufige Erwähnungen anderer Schüler enthalten können.
   - Die Standardfassung ist nicht automatisch zur ungeprüften Weitergabe geeignet.
   - Es wird kein neuer Exportknopf eingeführt; die bestehende PDF-Aktion bleibt vorerst die Standardfassung.
7. **Alte Qupil-1.x- und Qupil-2.0-Altarchive:**
   - bleiben unverändert lesbar,
   - werden nicht automatisch per Namensgleichheit zugeordnet,
   - werden nicht automatisch in neue Archive eingebettet,
   - erhalten den Hinweis „Altarchiv; Zuordnung und Standard-/Privat-Trennung nicht verifiziert“,
   - `archived_on` bleibt bei fehlendem Datum „Datum unbekannt“.

#### Was danach getestet und ausprobiert werden kann

- Ein Schüler mit nur Aufgaben und ohne Notizen bekommt eine vollständige Standard- und Internfassung.
- Ein Schüler mit zehn Jahren Notizen/Werken/Unterricht bekommt beide Fassungen.
- Die Standard-PDF enthält keine Vorbereitungstexte, keine Fragen und keine vollständige Rückmeldungshistorie.
- Die interne Fassung ist am Bildschirm vollständig einsehbar.
- Ein altes Qupil-1.x-Archiv bleibt separat lesbar und wird keinem Schüler automatisch zugeordnet.
- Ein Schreibfehler bei `content` oder `internal_content` führt zu einer verständlichen Fehlermeldung.

#### Welche bisherigen Funktionen unverändert bleiben müssen

- Notizen, Planung, Werke, Aufgaben, Erinnerungen, Kopplung, Sync.
- Die bestehende PDF-Aktion bleibt vorhanden; sie exportiert jetzt bewusst die Standardfassung.
- Keine neue Aufgabenlogik, keine neue Schüler-App, keine Karten/Stunden.
- Alte Archive bleiben lesbar; ihre Inhalte werden nicht rückwirkend als geprüfte Standardfassung behandelt.

#### Welche Altdaten geprüft werden

- Alle aktuellen Tabellen: Notizen, Werke, Unterricht, Aufgaben, Planungen, Fragen, Bibliothek, Erinnerungen, alte Archive.
- Qupil-1.x-Importzahlen, Datumsbereiche, Zuordnungen.
- Alte `student_archive`-Einträge: lesbar, Text erhalten, kein Datum erfunden, keine automatische Namenszuordnung.

#### Automatisierte und manuelle Tests

- **Testweg A:** Qupil 1.x → Import → V9 → Standard-/Internarchiv.
- **Testweg B:** Qupil-2-Beta mit importierten Qupil-1.x-Daten und späteren Qupil-2-Daten → V9 → Standard-/Internarchiv.
- Inhalte, Zuordnungen, Datumsangaben, alte Archive und unveränderte Originaldaten prüfen.
- **Schnelle Regressionstests:** kleine Fixtures, Standard-/Intern-Trennung, PDF ohne interne Inhalte, Altarchiv ohne automatische Zuordnung.
- **Große synthetische Belastungstests:** 1.000 Schüler, 100.000 Notizen, Werke, Aufgaben, Planungen, Unterrichtszuordnungen, Archive; separater Testlauf.
- **Fehlerfälle:** Schreibfehler, fehlende Spalten, defekte Archive, gleiche Namen, Wiederholung, Sicherung/Wiederherstellung.
- Keine echten Schülerdaten.

#### Wann echte Datenmigration erforderlich?

**Ja, kleine Schema-Migration V9 – aber erst nach der Sicherungs- und Kopie-Reihenfolge aus §7.2:** V8-Sicherung, Integritätsprüfung, Wiederherstellungstest; V9 auf einer isolierten Kopie; dort Standard- und Internarchive erzeugen und inhaltlich prüfen; additive V9-Übernahme über `addedFields()`/`catch_up`; Capability-Gate und automatische lokale Migration nach der zentralen Epoch-Architektur. Kein manueller Cutover. Erst danach die produktive V9-Migration.

#### Rückfall

- V8-Sicherung zurückspielen, alte App öffnen.
- Nach V9 erzeugte Archive mit `internal_content` gehen bei einem Rückfall auf V8 verloren, wenn sie nicht vorher exportiert/gesichert wurden. Deshalb vor V9 vollständige V8-Sicherung; die verbesserten Archive entstehen erst auf der isolierten V9-Kopie.
- Kein Feature-Flag ersetzt die Schema-Sicherung; die Migration ist einwegig.

---

### Schritt 1b – Löschschutz, Kopplung und Kaskaden

**Keine neue Schema-Version; nutzt die V9-Felder. Kein neues Aufgabenmodell.**

#### Was konkret implementiert wird

1. **Archivierung ehrlich machen:**
   - `archiveStudent()` meldet Fehler,
   - vorhandenes Archiv wird nur bei erfolgreichem Update als erfolgreich gemeldet,
   - Standard- und Internfassung werden atomar in einer Transaktion bzw. einem Batch gespeichert; kein teilweise aktualisierter Eintrag gilt als Erfolg,
   - Zurücklesen und inhaltliche Prüfung für **beide** Fassungen.
2. **Löschablauf aus QML in C++ verlagern:**
   - `archiveAndDelete(studentId)`:
     1. Standard- und Internarchiv erzeugen,
     2. atomaren Erfolg beider Fassungen prüfen,
     3. Vollständigkeit gegen die relevanten Quelldaten prüfen,
     4. Kopplung sicher beenden,
     5. nur bei bestätigtem Erfolg löschen,
     6. sonst Zustand „Entkopplung ausstehend“ oder Fehler.
   - Lokaler Wiederholungszustand in `meta` (noch keine `deletion_job`-Tabelle).
   - Kein Erfolgstoast vor bestätigtem Abschluss.
3. **Interne Vollständigkeit als Löschvoraussetzung:**
   - Vor dem Löschen muss `internal_content` vorhanden, nicht leer, zurückgelesen **und gegen die relevanten vorhandenen Quelldaten abgeglichen** sein.
   - Der Abgleich umfasst insbesondere Notizen, Werke, Mitgliedschaften/Unterrichtszeiträume, Aufgaben/Punkte, Planungen, Fragen/Gelesen-Status und vorhandene Archivaufzeichnungen: Datensatzanzahlen, IDs/Zuordnungen, Datumsangaben und inhaltliche Prüfungen/Hashes.
   - Separat erhaltene, nicht eindeutig zuordenbare Altarchive werden **separat** auf unveränderten Inhalt und Lesbarkeit geprüft. Sie gelten nicht allein deshalb als fehlend, weil sie nicht in das neue schülerbezogene Archiv eingebettet sind; eine automatische Namenszuordnung findet nicht statt.
   - Ein Hash, der nur den gespeicherten Inhalt gegen sich selbst prüft, genügt nicht. Die Standardfassung allein genügt ebenfalls nicht.
4. **Geräteübergreifende Archivkonsistenz:**
   - Eine lokale Transaktion garantiert nicht, dass `content` und `internal_content` nach paralleler Synchronisation zusammengehören.
   - Nach Sync muss nachweislich feststehen, dass beide Fassungen zu demselben Archivstand gehören (z. B. gemeinsame Archivstand-ID/Revision und Hash).
   - Bei Unklarheit gilt das Archiv **nicht** als vollständig bestätigt und darf **nicht** als Grundlage einer Löschung verwendet werden. Die genaue technische Lösung bleibt Teil der Implementierung.
5. **Kopplung:**
   - `endCoupling()` darf `ended` nicht vorzeitig lokal setzen.
   - Ohne Serververbindung: lokaler Zustand „Entkopplung ausstehend“, Retry.
   - `isCoupled()` muss ausstehende Entkopplungen als gekoppelt zählen; `couplingCanPublish()` verhindert neue Hefte.
6. **Löschkaskade reparieren:**
   - `deleteStudent()` berücksichtigt Aufgaben, Pläne, Notizen, Werke, Kopplung, Erinnerungen, Bibliotheksausleihen.
   - `endMembership()` prüft Aufgaben als erhaltenswerten Inhalt.
7. **Direktes Löschen absichern:**
   - Alle Löschwege über den geschützten Ablauf führen oder den direkten Weg entfernen.
   - Kein „Löschen ohne Archiv“-Bypass.

#### Was danach getestet und ausprobiert werden kann

- Archivfehler → kein Löschen, verständliche Meldung.
- Interne Fassung fehlt/unvollständig → kein Löschen.
- Kopplung nicht erreichbar → Schüler bleibt, „Entkopplung ausstehend“, späterer Wiederholungsversuch.
- Löschfehler → kein Erfolgstoast, Schüler bleibt.
- Erfolgreicher Ablauf → vollständige Kaskade, keine verwaisten Aufgaben/Kopplungen.

#### Welche bisherigen Funktionen unverändert bleiben müssen

- Notizen, Planung, Werke, Aufgaben, Erinnerungen, Sync.
- Die bestehende Archivfunktion und die Standard-PDF bleiben erhalten.
- Alte Archive bleiben lesbar.
- Keine neue Aufgabenlogik, keine Schüler-App.

#### Welche Altdaten geprüft werden

- Aufgaben/Pläne/Notizen/Werke/Kopplung vor dem Löschen.
- Interne und Standardfassung des Archivs.
- Alte Archive: lesbar, keine automatische Zuordnung.
- Keine echten Daten in automatisierten Tests.

#### Automatisierte und manuelle Tests

- Archivfehler, fehlende interne Fassung, teilweise gespeicherte Fassung, Kopplungsfehler, Löschfehler.
- Atomarität: Fehler bei der zweiten Fassung → keine Fassung gilt als erfolgreich gespeichert.
- Vollständigkeitsabgleich gegen Notizen, Werke, Mitgliedschaften, Aufgaben/Punkte, Planungen, Fragen und Archive: Inhalte, IDs, Zuordnungen, Datumsangaben.
- Separat erhaltene, nicht eindeutig zuordenbare Altarchive: unveränderter Inhalt und Lesbarkeit; kein „fehlend“ nur wegen fehlender Einbettung; keine Namenszuordnung.
- Automatisierter Zwei-Geräte-Test: Standard- und Internfassung werden auf zwei Geräten unabhängig/parallel erzeugt bzw. synchronisiert; nach Sync muss die Zusammengehörigkeit zum selben Archivstand nachgewiesen sein. Bei unklarer Paarung: kein Vollständig-Status, keine Löschung.
- Wiederholter Löschversuch, idempotente Tombstones.
- Sicherung vor Löschung, Wiederherstellung.
- Testwege A und B: Aufgaben und Rohdaten sind vor dem Löschen im internen Archiv; keine automatische Cutover-Veröffentlichung.
- Manuell auf einer Kopie: Cloud abschalten, Löschung versuchen, Zustand prüfen, Verbindung wiederherstellen.

#### Wann echte Datenmigration erforderlich?

**Keine neue Schema-Migration.** Nutzt V9. Vor Tests mit echten Daten: Sicherung und Kopie.

#### Rückfall

- Build zurücknehmen; V9-Daten bleiben.
- Lokalen Löschzustand prüfen; keine automatische Löschung ohne bestätigten Ablauf.
- Bei Bedarf V9-Sicherung zurückspielen.

---

### Schritt 2 – Unterrichtskarten und konkrete Stunden einführen

**Schema V10 und Datenmigration. Danach noch keine neue Aufgaben-/Phasenlogik.**

#### Was konkret implementiert wird

1. **Schema V10:**
   - `teaching_area`, `teaching_card`, `card_unit`, `lesson_session`,
   - `teaching_card.tasks_enabled` (`INTEGER NOT NULL DEFAULT 1`, synchronisiert),
   - `note.session_id`, `plan.session_id`.
   - Keine Reservierung von `main_task`-Feldern: `main_task` und seine Variantenfelder entstehen erst in V11; `note.visibility`/`private_blocks` erst in V12.
2. **Datenmigration:**
   - Ein Bereich/eine Karte pro bestehendem Unterricht,
   - `shared_key`-Verbindungen werden zu einer gemeinsamen Karte,
   - konkrete Stunden aus vorhandenen Notiz-, Plan- und Aufgabendaten,
   - Notizen/Pläne werden mit `session_id` verknüpft; Inhalte bleiben unverändert,
   - `teaching_card.tasks_enabled` erhält einen Anfangswert nach `O-17`; Empfehlung: bisheriger allgemeiner Standard beziehungsweise vorhandene allgemeine Präferenz (Fallback Ein). Vorhandene individuelle Kartenwerte werden nicht überschrieben.
3. **Neue Karten-/Stunden-UI hinter einem lokalen Feature-Flag.**
   - Verbinden/Trennen über Karten; unterschiedliche Kartenwerte werden nicht stillschweigend zusammengeführt (`O-14`).
   - Terminverschiebung erhält die Stundenidentität.
   - Einstellung „Aufgaben verwenden“ je Karte, verständlich getrennt von einer allgemeinen Voreinstellung für neue Karten.
   - Der sichtbare Schalter bleibt zunächst hinter dem lokalen Feature-Flag und wird **nicht produktiv angeboten**, solange die Unterdrückung von Aufgabenveröffentlichung, Übephase und Rückmeldungsrunde aus Schritt 4 nicht durchgängig umgesetzt und getestet ist.
   - Alte Notiz-/Plan-UI bleibt vollständig nutzbar.

#### Was danach getestet und ausprobiert werden kann

- Montag/Donnerstag verbinden und trennen.
- Eine Stunde verschieben; Notiz und Vorbereitung bleiben.
- Zwei Stunden am selben Tag getrennt dokumentieren.
- Alte Notizen und Planungen erscheinen weiterhin.
- Werke, Aufgaben, Kopplung und Sync unverändert.
- Zwei Karten desselben Schülers tragen unterschiedliche Einstellungen; eine Änderung der einen Karte verändert die andere nicht.
- Verbundene Termine teilen einen Kartenwert; eine Karte kann nicht zwei Werte gleichzeitig speichern.
- Kopplung wird als abgeleiteter Vorrang geprüft, sobald ein Kopplungskontext im Test verfügbar ist.
- Die Hilfsfunktionen liefern für Karte Aus und nicht gekoppelten Schüler `false` für Verfügbarkeit und Aufgabenführung, für Karte Ein oder Kopplung `true`.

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

**Ja, Schema V10 und Datenmigration.** Vorher: Schritt 1a/1b abgeschlossen, additive V9-Übernahme und automatische lokale Migration nach der zentralen Epoch-Architektur, Capability-/Feature-Gate und Sicherung. Kein manueller Cutover und keine koordinierte Geräteaktion.

#### Rückfall

- Sicherung vor Schema V10 zurückspielen, alte App-Version öffnen.
- Feature-Flag aus; alte Tabellen bleiben vollständig.
- Nach V10 ist ein Downgrade ohne Sicherung nicht möglich; deshalb Sicherung verpflichtend.

---

### Schritt 3 – Dauerhafte Hauptaufgaben, Punkte, Varianten und kartenbezogene Aufgabenverfügbarkeit

**Schema V11. Noch keine Veröffentlichung, keine Übephasen, keine neue Schüler-App. Die kartenbezogene Einstellung wurde bereits in V10 gespeichert; hier wird sie auf die neue Aufgabenoberfläche angewendet. Es entsteht kein neues Einstellungsfeld und kein globaler wirksamer Schalter.**

#### Was konkret implementiert wird

1. **Schema V11:**
   - `main_task`, `task_recipient`, `task_point`, `point_state`,
   - `main_task.variant_of`, `main_task.variant_student_id`, `task_recipient.replaced_by`,
   - `publication`, `feedback_round`, `feedback` (strukturell; Nutzung in Schritt 4).
   - Keine gesonderte Entität für Statusvormerkungen; Statusänderungen werden durch direkte Aufgabenbearbeitung oder beim Abschluss erfasst.
2. **Datenmigration der Beta-Aufgaben:**
   - `task.title` → `main_task.title`,
   - `task.hints` → `task_point` (jede Zeile ein Punkt),
   - `task.position` → Reihenfolge,
   - `task.closed` → Empfängerzustand „erledigt“,
   - `kind` bleibt,
   - Gruppenkopien mit gleichem `group_key` werden eine gemeinsame Aufgabe mit mehreren Empfängern.
   - Abweichende Gruppenkopien werden als **Varianten** der gemeinsamen Aufgabe migriert (`variant_of`, `variant_student_id`, `replaced_by`), nicht als beziehungslose Einzelaufgaben.
3. **Beta-Rückmeldungen:**
   - **nicht** in neue Runden übernehmen.
   - Rohdaten bleiben in `task.feedback` und werden im internen Archiv als „Rückmeldung aus der Beta, nicht in neue Runden übernommen“ ausgewiesen.
4. **Neue Aufgaben-/Punkt-UI hinter Flag:**
   - Punkte hinzufügen, bearbeiten, sortieren, einzeln abhaken,
   - „dran“,
   - Pause/Wiederaufnahme,
   - Privatheit für Aufgabe/Punkt,
   - Gruppen: individuelle Zustände und Häkchen,
   - Varianten: Datenmodell und Phasenlogik von Anfang an; UI darf zunächst minimal sein.
5. **Werke bleiben unverändert.** Eine Aufgaben-Werk-Verknüpfung kommt später; historische Werke werden nicht angefasst.
6. **Kartenbezogene Einstellung „Aufgaben verwenden“ (D-36):**
   - `teaching_card.tasks_enabled` aus V10 ist der gespeicherte Wert; die Oberfläche bietet den Schalter je Karte an, zunächst weiterhin nur im Feature-Flag,
   - eine allgemeine Voreinstellung darf nur den Startwert **neu angelegter** Karten liefern und überschreibt keine vorhandenen Kartenwerte,
   - zwei getrennte Funktionen: `tasksAvailable(studentId, cardId) = card.tasksEnabled || isCoupled(studentId)` für die Oberfläche und `taskGuidanceActive(studentId, cardId) = card.tasksEnabled || isCoupled(studentId)` für die Fortschreibung,
   - alle alten und neuen Aufgaben-Einstiege und -Aktionen verwenden `tasksAvailable`; keine zweite Verfügbarkeitsregel,
   - der Stundenabschluss verwendet `taskGuidanceActive`; bei `false` entstehen keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde,
   - bei gekoppelten Schülern sind Aufgabenoberfläche und Aufgabenführung auf allen Karten immer aktiv; ein schülerbezogener Kontext zeigt wirksam Ein, gesperrt und mit Hinweis, ohne den Kartenwert zu ändern,
   - eine ausstehende Entkopplung zählt als gekoppelt; `couplingCanPublish` verhindert neue Hefte,
   - bei Gruppenkarten bleibt der gespeicherte Wert gemeinsam; Verfügbarkeit und Aufgabenführung werden je Mitglied getrennt bestimmt (`O-16`/`O-16a`),
   - Umschalten schreibt nur den Kartenwert, ändert keinen Aufgabenstatus und verändert keine Aufgaben-, Veröffentlichungs-, Übephasen-, Rückmeldungs- oder Archivdaten,
   - Verbinden/Trennen mit unterschiedlichen Kartenwerten ist nicht stillschweigend zu lösen (`O-14`),
   - das interne Archiv und die PDF-Ausgabe bleiben unverändert vollständig.

#### Was danach getestet und ausprobiert werden kann

- Jonas’ lange Aufgabe mit mehreren Punkten.
- Mia: viele kleine Aufgaben, einzelne Häkchen, keine „Alle abhaken“-Funktion.
- Gruppe: gemeinsame Aufgabe, individuelle Häkchen/Zustände.
- Gruppe mit Variante: ein Schüler hat eine abweichende Kopie; die anderen behalten die gemeinsame Aufgabe.
- Pause/Wiederaufnahme; kein automatisches Wiederaufnehmen.
- Private Aufgabe/Punkt: im Arbeitsstand sichtbar, nicht im Schülerheft (Schülerheft noch alt).
- Alte Aufgaben bleiben im Altbestand und im internen Archiv sichtbar.
- „Aufgaben verwenden“ Ein/Aus je Karte bei einem nicht gekoppelten Schüler mit vorhandenen laufenden, pausierten und abgeschlossenen Aufgaben: vollständiges Ausblenden, unveränderte Daten, Wiederanzeige des vorherigen Stands.
- Zwei Karten desselben Schülers mit unterschiedlichen Werten: nur die betroffene Karte ändert ihre Aufgabenoberfläche und ihren Aufgabenverlauf.
- Gemischt arbeitende Lehrkraft: Aus-Karten für freie Notizen und Ein-Karten für Aufgaben parallel; beide Abläufe bleiben vollständig nutzbar.
- Gekoppelter Schüler bei Karte Aus: Aufgabenoberfläche und Aufgabenführung bleiben auf allen seinen Karten aktiv, der wirksame Schalter ist Ein/gesperrt und erklärt den technischen Zwang; der gespeicherte Kartenwert bleibt Aus.
- Neue Kopplung: Aufgabenoberfläche und Aufgabenführung werden aktiv, aber es entsteht keine Veröffentlichung und keine neue Übephase; erst ein späterer ausdrücklicher Abschluss kann fortsetzen.
- Ausstehende Entkopplung: Aufgabenoberfläche und Aufgabenführung bleiben nach D-36 aktiv; neue Hefte werden nicht geschrieben. Nach sicherer Entkopplung gilt bei Karte Aus die ruhende Aufgabenführung.
- Verbinden/Trennen zweier Karten mit unterschiedlichen Werten wird erst nach einer Entscheidung zu `O-14` als bestanden gewertet; keine stille Zusammenführung.
- Gruppenkarte mit gemischter Kopplung: Verfügbarkeit je Mitglied getrennt, keine falsche Anzeige; die konkrete Darstellung bleibt `O-16`/`O-16a`.
- Aufgabenführung: Karte Aus und nicht gekoppelt liefert `false`, Karte Ein oder Kopplung `true`; das Umschalten selbst ändert keinen Aufgabenstatus. Der eigentliche Abschluss-Test folgt in Schritt 4.

#### Welche bisherigen Funktionen unverändert bleiben müssen

- Notizen, Planung, Werke, Erinnerungen, Kopplung, Sync.
- Alte Aufgaben-UI und Booklet bleiben zunächst funktionsfähig; die neue UI ist opt-in. Beide verwenden für die Sichtbarkeit `tasksAvailable`; die Fortschreibung wird in Schritt 4 zentral über `taskGuidanceActive` geprüft.
- Keine Änderung an historischen Werken.
- Notiz- und Vorbereitungsablauf bleiben ohne Aufgabe und unabhängig von der Einstellung nutzbar.

#### Welche Altdaten geprüft werden

- Beta-Aufgaben: Titel, Hinweise, Reihenfolge, offen/geschlossen, Gruppenkopien, abweichende Kopien.
- Beta-Feedback: Rohdaten vorhanden, nicht als aktive Runde.
- Qupil-1.x-Werke: unverändert.
- Keine Qupil-1.x-Aufgaben (Schema kennt keine).

#### Automatisierte und manuelle Tests

- Migration: Anzahl Aufgaben/Punkte, Textvergleich, Gruppenkopien, Varianten, Positionen.
- Identität: Textänderung/Umordnen ändert keine IDs.
- Häkchen einzeln setzen/entfernen; Aufgabe schließt nicht automatisch.
- Gruppe: individuelle Zustände, gemeinsame Aufgabe, Variante für einen Schüler.
- Privatheit: Filterung im späteren Booklet vorbereiten.
- D-36: Standard Ein; Aus bei nicht gekoppeltem Schüler blendet alle Aufgabenbedienelemente auch bei vorhandenen Aufgaben aus und setzt `taskGuidanceActive` auf `false`; Daten, IDs, Zustände, Rückmeldungen und Verläufe bleiben unverändert; Wiedereinschalten zeigt denselben Stand; gekoppelter Schüler bleibt verfügbar und fortgeschrieben; ausstehende Entkopplung bleibt sichtbar; wirksamer Schalter ist Ein/gesperrt mit Hinweis; neues Koppeln erzeugt keine Veröffentlichung und keine Übephase; Notizablauf bleibt unverändert; Archiv/PDF bleiben vollständig. Der Abschluss-Test folgt in Schritt 4.
- Manuell: zwei Beta-Testdatensätze öffnen und mit alten Aufgaben vergleichen; einen nicht gekoppelten Schüler mit vorhandenen Aufgaben ein- und ausschalten.

#### Wann echte Datenmigration erforderlich?

**Ja, Schema V11 und Aufgabenmigration.** Vorher Sicherung; alte `task`-Tabelle bleibt unangetastet. Die kartenbezogene Einstellung wurde bereits in V10 angelegt und migriert; V11 ändert ihre Anfangswerte nicht. Ein allgemeiner Einstellungsschlüssel dient höchstens als Voreinstellung für neue Karten und ist nicht die wirksame Regel.

#### Rückfall

- Sicherung vor V11 zurückspielen.
- Feature-Flag aus; alte Aufgaben-UI weiter nutzen.
- Neue Tabellen können notfalls geleert und die Migration erneut ausgeführt werden; die alten Daten bleiben.

---

### Schritt 4 – Stundenabschluss, Veröffentlichungen, Übephasen und Historie

**Schema V11 wird genutzt; keine neue Schema-Version. Noch keine neue Schüler-App. Zuerst nur Lehrer-seitig prüfen. Der sichtbare Schalter bleibt bis zur Abnahme dieses Gating-Schritts hinter dem Feature-Flag.**

#### Was konkret implementiert wird

1. **Veröffentlichung pro Schüler:**
   - `publication` mit `session_id`, `student_id`, `card_id`, `kind`, `at`, `status`, `public_snapshot`, `internal_snapshot`, `corrects_id`.
2. **Veröffentlichungsarten und Runden:**
   - `kind = normal`: erzeugt nur bei aktiver Aufgabenführung für jede aktive, schülersichtbare Aufgabe eine `feedback_round`.
   - `kind = correction`: aktualisiert den Stand, erzeugt keine Runde.
   - `kind = cutover`: nur manuell, erzeugt keine Runde.
   - `feedback` verweist auf `feedback_round`.
3. **Stundenabschluss und Statusentscheidungen:**
   - die bis zum Abschluss bewusst getroffenen Statusentscheidungen berücksichtigen,
   - je Schüler und Karte `taskGuidanceActive` prüfen,
   - bei `false`: Stunde und Notizen abschließen, aber keine Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde erzeugen; keine Statusänderung aus einer früheren Vorbereitung ausführen,
   - bei `true`: aktive sichtbare Aufgaben ermitteln und pro Schüler eine normale Veröffentlichung erzeugen,
   - keine Veröffentlichung für geplante/pausierte/private/erledigte Aufgaben,
   - idempotent bei lokal bereits vorhandener normaler Veröffentlichung.
4. **Konfliktstrategie** wie in Abschnitt 6.1.
5. **Keine automatische Cutover-Veröffentlichung:**
   - Die Migration erzeugt **keine** `publication` und **keine** `feedback_round` allein aus alten Aufgaben.
   - Aufgaben bleiben vollständig im Arbeitsstand und im internen Archiv.
   - Für die wenigen Beta-Testschüler ist die kontrollierte Neueinrichtung der Standard: neue Kopplung, erste Veröffentlichung erst beim nächsten echten Stundenabschluss.
   - Ein manueller Cutover ist nur mit tatsächlich überprüfbarem bereits veröffentlichtem Stand zulässig (z. B. vorhandene letzte `heft.qupil`-Datei und ausdrücklicher Abgleich); dann `kind = cutover`, keine Runde.
6. **Historie/Korrektur:**
   - Verlauf aus Veröffentlichungen,
   - Korrektur als neue Veröffentlichung ohne neue Runde,
   - Original bleibt.
7. **Lehrer-Vorschau des Schülerhefts** aus `public_snapshot`, noch keine neue Schüler-App.
8. **Die Kartenpräferenz steuert die Fortschreibung, ist aber kein Vertraulichkeitsfilter.** Der Stundenabschluss prüft an zentraler Stelle `taskGuidanceActive(studentId, cardId)`. Ist sie **false**, entstehen keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde; der Abschluss der tatsächlichen Stunde und die Notizhistorie bleiben möglich. Es gibt keine zusätzliche Warnung oder Bestätigung. Vorhandene Aufgaben und echte Status, Veröffentlichungen, Rückmeldungen, Häkchen, Verläufe und Archive bleiben unverändert; Aufgaben werden nicht automatisch pausiert. Es gibt keine gespeicherte Statusvormerkung, die beim Wiedereinschalten sichtbar würde oder automatisch ausgeführt werden müsste. Eine im UI ausgeblendete Aufgabe wird bei Karte Aus und nicht gekoppeltem Schüler also nicht heimlich fortgeschrieben; umgekehrt veröffentlicht das Einschalten der Einstellung nichts. Die Einstellung ist weder Vertraulichkeitsfilter noch Ersatz für D-10, D-25 oder D-31. Bei gekoppelten Schülern bleibt die Fortschreibung aktiv, auch wenn der gespeicherte Kartenwert Aus ist. Bei Gruppenkarten gilt die Prüfung je Mitglied (`O-16`/`O-16a`).

#### Was danach getestet und ausprobiert werden kann

- Stunde abschließen; normale Veröffentlichung, Runden und Historie entstehen.
- Zweiter Abschluss derselben Stunde: keine zweite Veröffentlichung und keine zweite Runde.
- Pausierte Aufgabe: keine neue Runde; wieder aufgenommene: neue Runde.
- Gruppe mit Abwesenheit: alle aktiven Mitglieder mit aktiver Aufgabenführung erhalten ihre Veröffentlichung und Runden; ruhende Mitglieder erhalten keine.
- Private Aufgabe/Punkt: nicht im öffentlichen Snapshot.
- Korrektur: Original bleibt, keine neue Runde.
- Zwei Geräte offline: Konflikt statt stiller Überschreibung (im Test mit zwei Stores).
- Schülerheft-Vorschau zeigt nur `public_snapshot`.
- Migration mit alten Aufgaben erzeugt keine automatische Veröffentlichung; erst der nächste echte Abschluss veröffentlicht.
- D-36: Karte Aus und nicht gekoppelt: Stundenabschluss ohne neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde; Notizen/Verlauf bleiben; keine automatische Pausierung; bestehende Aufgaben, Status, Rückmeldungen und Historie unverändert. Wiederholtes Abschließen erzeugt keine doppelte Phase. Wieder auf Ein: keine rückwirkende Phase; erst der nächste ausdrückliche Abschluss kann bei aktiven Aufgaben eine Phase erzeugen. Kopplung hält die Fortschreibung aktiv, auch bei Kartenwert Aus; Koppeln allein erzeugt keine Phase. Gruppenprüfung je Mitglied.

#### Welche bisherigen Funktionen unverändert bleiben müssen

- Notizen, Planung, Werke, Erinnerungen, Kopplung, Sync.
- Alte Aufgaben-UI und altes Booklet bleiben, solange Schritt 5 nicht freigegeben ist.
- Keine Änderung an historischen Daten.

#### Welche Altdaten geprüft werden

- Beta-Aufgaben und Arbeitsstand; **kein** automatischer Cutover.
- Rohdaten alter Beta-Rückmeldungen.
- Qupil-1.x-Notizen/Werke/Unterricht.
- Keine Migration alter Feedback-Runden.

#### Automatisierte und manuelle Tests

- D-10/D-11/D-26/D-31-Fälle.
- `normal` erzeugt Runden; `correction`/`cutover` nicht.
- Zwei-Stores-Konflikt: identische `public_snapshot` + `internal_snapshot` + Metadaten; unterschiedlicher interner Snapshot bei gleichem öffentlichem Snapshot; unterschiedliche öffentliche Snapshots; unterschiedliche Runden/Rückmeldungen; Korrektur.
- Privat-/Öffentlich-Trennung.
- Historie und Originalstand.
- Migration ohne Cutover: keine Publikation/Runde, Aufgaben bleiben Arbeitsstand; erster echter Abschluss veröffentlicht.
- Optionaler manueller Cutover: nur nach Bestätigung, keine Runde.
- D-36: Umschalten und Koppeln lösen keine Veröffentlichung, keine neue Übephase und keinen Feedback-Reset aus.
- Manuell: eine Stunde abschließen, Verlauf prüfen, zwei Geräte simulieren.

#### Wann echte Datenmigration erforderlich?

**Keine neue Inhaltsmigration.** Alte Rückmeldungen bleiben Rohdaten. Keine automatischen Cutover-Veröffentlichungen. Vorher Sicherung.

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
5. **Mindestversion:** neue Schüler-App mit Format 2. App-Updates nacheinander; Feature-Gate für die neue Oberfläche, kein manueller Cutover.
6. **D-36 beim Kopplungswechsel:** Eine neue Kopplung schaltet die abgeleitete Aufgabenverfügbarkeit und Aufgabenführung ein. Sie darf keine Veröffentlichung erzeugen, keine bestehende Aufgabe neu veröffentlichen und keine Übephase starten. Ein bei der Kopplung geschriebenes Heft enthält ausschließlich den letzten bereits veröffentlichten Stand; ohne solchen Stand bleibt es aufgabenfrei. Die erste neue Runde entsteht erst durch den nächsten ausdrücklichen Stundenabschluss. Bei gespeichertem Kartenwert Aus bleibt die Aufgabenführung für den gekoppelten Schüler aktiv; der Kartenwert wird nicht überschrieben. Nach sicherer Entkopplung ruht sie bei Karte Aus.

#### Was danach getestet und ausprobiert werden kann

- Ein Testschüler scannt den neuen Link und sieht „Das läuft“.
- Punkte und Rückmeldungen erscheinen richtig.
- Alte App zeigt „App aktualisieren“ oder kann den neuen Link nicht lesen.
- Keine privaten Inhalte im Heft.
- Rückmeldung wird der richtigen Veröffentlichung zugeordnet.
- Fehlerfall: altes Feedback wird nicht übernommen.
- Ein zuvor nicht gekoppelter Schüler mit noch unveröffentlichter Aufgabe wird gekoppelt; Aufgabenoberfläche und Aufgabenführung werden aktiv, aber die Aufgabe bleibt unveröffentlicht und ohne neue Übephase, bis ein ausdrücklicher Stundenabschluss erfolgt. Die Einstellung „Aufgaben verwenden“ ist dabei kein Vertraulichkeitsfilter.
- Gekoppelter Schüler bei gespeichertem Kartenwert Aus: Der nächste ausdrückliche Stundenabschluss darf aktive Aufgaben normal fortschreiben; die Kopplung allein erzeugt keine Phase. Nach sicherer Entkopplung setzt Karte Aus die Aufgabenführung aus.
- Gruppenkarte mit gemischter Kopplung: gekoppelte Mitglieder werden normal fortgeschrieben, nicht gekoppelte Mitglieder erhalten bei Karte Aus keine neue Aufgabenrunde; individuelle Rückmeldungen bleiben getrennt (`O-16a`).
- Ein bereits veröffentlichter Stand eines gekoppelten Beta-Schülers wird **nicht automatisch** durch eine Cutover-Veröffentlichung erhalten. Die Aufgaben bleiben im Arbeitsstand und im internen Archiv; die erste neue Veröffentlichung entsteht erst beim nächsten ausdrücklichen Stundenabschluss. Ein optionaler manueller Cutover ist nur mit nachweislich vorhandenem letzten Heft zulässig.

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

**Schema V12. Die Archivtrennung aus V9 wird jetzt zur ausdrücklichen PDF-Fassungswahl erweitert.**

#### Was konkret implementiert wird

1. **Schema V12:**
   - `note.visibility` (normal/„Nur für mich“),
   - optional `private_blocks` für spätere Blockmarkierungen,
   - `deletion_job`,
   - `coupling.end_state`.
2. **Zwei PDF-Fassungen:**
   - Standard aus `content`/`public_snapshot` und normalen Notizen,
   - Privat aus `internal_content`/`internal_snapshot`, privaten Notizen und Vorbereitungstexten,
   - die Privat-PDF ist eine **gezielt gefilterte Ausgabe**, kein ungeprüfter Export von `internal_content`: fremde Schülerdaten, fremde Aufgaben/Rückmeldungen/Gruppenunterlagen und technische Kopplungsgeheimnisse erscheinen in **keiner** PDF-Fassung,
   - Kennzeichnung „LEHRERINTERN – MIT PRIVATEN NOTIZEN“ auf Titelseite und jeder Seite,
   - Dateiname erkennbar,
   - jede private Textstelle gekennzeichnet,
   - Standard-Export mit Hinweis nach D-34/D-35 auf ältere unmarkierte Notizen und mögliche vertrauliche Inhalte.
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
- Privat-PDF ist eine gefilterte Ausgabe, kein ungeprüfter `internal_content`-Export; fremde Schülerdaten und Kopplungsgeheimnisse fehlen in beiden Fassungen.
- Standard-PDF ohne interne Inhalte, aber mit D-34/D-35-Hinweis.
- Löschung mit Cloud-Ausfall: Schüler bleibt, Status sichtbar, späterer Erfolg.
- Löschung auf zweitem Gerät sichtbar.
- „Aufgaben verwenden“ Aus verändert weder das interne Archiv noch die PDF-Fassungen; beim Wiedereinschalten ist der Aufgabenstand unverändert.
- Alle bisherigen Funktionen.

#### Welche bisherigen Funktionen unverändert bleiben müssen

- Alle historischen Daten und Archive.
- Notizen, Planung, Werke, Aufgaben, Kopplung, Sync.
- Alte Archive bleiben lesbar; keine rückwirkende Standard-/Privat-Trennung.

#### Welche Altdaten geprüft werden

- Alte Notizen: standardmäßig normal, keine nachträgliche Einzelfreigabe.
- Alte Archive: `format_version = 0`, keine erfundene Filterung.
- Alle Langzeit-Fixtures erneut.

#### Automatisierte und manuelle Tests

- PDF-Inhalt, Filterung, Seitenkennzeichnung, Dateiname, D-34/D-35-Hinweis.
- D-36: Aus kürzt weder internes Archiv noch PDF; private Inhalte bleiben nur in der Privatfassung; Aufgabenstand nach Ein/Aus unverändert.
- Löschzustände, Retry, Mehrgeräte, interne Vollständigkeitsprüfung.
- Vollständige `ctest`-Suite, UI-Tests, QML-Smoke.
- Android/iOS/Desktop: PDF teilen, speichern, Drucken.
- Manuell: echte Geräte, echte Nextcloud, ein Testschüler.

#### Wann echte Datenmigration erforderlich?

**Ja, Schema V12.** Neue Notiz-/Lösch-/Kopplungsfelder; keine Inhaltsumschreibung. Alte Notizen/Archive bleiben.

#### Rückfall

- Sicherung vor V12.
- Feature-Flag für PDF-Fassungen.
- Alter Löschweg bleibt bis zur Abnahme; danach alter Weg entfernt.
- Bei Problemen: Sicherung zurück, alte App.

---

## 9. Kleinster sinnvoller erster Implementierungsschritt

### Ziel

**Historische Daten sichtbar und mit getrennter Standard-/Internfassung archivieren – kleine Schema-Migration V9, aber ohne neues Aufgabenmodell und ohne Löschänderung.**

Das ist **Schritt 1a**. Schritt 1b (Löschschutz) folgt unmittelbar danach.

### Umfang

1. **Schema V9:**
   - `student_archive.internal_content` (vollständige interne Fassung, packed HTML),
   - `student_archive.format_version` (`0` alt, `2` neu getrennt).
2. **Archivgenerator aufteilen:**
   - `studentArchiveHtmlStandard()` für die Standardfassung des PDF-Exports (ohne Datenschutzgarantie),
   - `studentArchiveHtmlInternal()` für die vollständige interne Fassung.
3. **Standardfassung** um die vorhandenen historischen Daten erweitern:
   - Notizen/Notizblöcke, Unterricht/Mitgliedschaften, Werke, Aktivitäten, Vorspiele,
   - Aufgaben/Punkte/aktueller Rückmeldestand der Beta-Tester,
   - **keine** Bibliotheks-/Leihinstrumentdaten,
   - **keine** Vorbereitungstexte, Fragen/Gelesen-Status, vollständige Rückmeldungshistorie, alten Archivinhalte, Kontakt-/Adress-/Elterndaten oder freien Schüler-/Elternnotizfelder.
4. **Interne Fassung** enthält zusätzlich diese internen Inhalte, insbesondere Bibliotheks-/Leihinstrumentdaten, Kontakt-/Adress-/Elterndaten, freie Schüler-/Elternnotizen, Vorbereitungstexte, Fragen/Gelesen-Status und vollständige Rückmeldungsdetails.
5. **Bestehende Kette sicher anpassen:**
   - `archiveStudent()` schreibt beide Fassungen atomar und prüft beide durch Zurücklesen.
   - `archiveHtml()` zeigt die interne Fassung.
   - `archiveEntry()` exportiert die Standardfassung.
   - Die Standard-PDF trägt den D-34/D-35-Hinweis auf ältere unmarkierte Notizen und mögliche vertrauliche Inhalte.
6. **Alte Archive** bleiben separat lesbar; keine automatische Zuordnung per Namensgleichheit; kein erfundenes Datum; read-only Rendering. Separat erhaltene, nicht eindeutig zuordenbare Altarchive werden beim Vollständigkeitscheck auf unveränderten Inhalt und Lesbarkeit geprüft und nicht allein deshalb als fehlend gewertet, weil sie nicht in das neue schülerbezogene Archiv eingebettet sind.
7. **Geräteübergreifende Archivkonsistenz:** Nach Sync müssen Standard- und Internfassung nachweislich zu demselben Archivstand gehören. Bei Unklarheit gilt das Archiv nicht als vollständig bestätigt und darf nicht Grundlage einer Löschung sein.
8. **Sync-Sperre:** Vor einer echten V9-Migration muss die harte Sperre für ältere Lehrergeräte umgesetzt und getestet sein. Sie ist im aktuellen Code nicht vorhanden.

### Abnahmekriterien

1. **Aufgaben-only:** Ein Schüler ohne freie Notizen, aber mit Aufgaben und Punkten, erhält eine vollständige Standard- und Internfassung.
2. **Langzeit:** Ein Schüler mit zehn Jahren Notizen, Werken, Unterricht und Aktivitäten erhält beide Fassungen; Inhalte, Zuordnungen und Datumsangaben stimmen.
3. **Testweg A und B:** Qupil 1.x → Import → V9 → Archiv sowie Qupil-2-Beta mit importierten Qupil-1.x-Daten und späteren Qupil-2-Daten → V9 → Archiv sind bestanden.
4. **Altarchiv:** Ein Qupil-1.x-Archiv bleibt lesbar; Textproben bleiben erhalten; kein Datum wird erfunden; keine automatische Namenszuordnung.
5. **PDF-Sicherheit:** Die Standard-PDF enthält keine Vorbereitungstexte, keine Fragen/Gelesen-Status, keine vollständige Rückmeldungshistorie, keine alten Archivinhalte, keine Kontakt-/Adress-/Elterndaten und keine freien Schüler-/Elternnotizfelder. Der D-34/D-35-Hinweis erscheint.
6. **Interne Vollständigkeit:** `internal_content` ist vorhanden, nicht leer, zurückgelesen und gegen die relevanten Quelldaten (Notizen, Werke, Mitgliedschaften, Aufgaben/Punkte, Planungen, Fragen, Archive) in Inhalten, IDs, Zuordnungen und Datumsangaben geprüft.
7. **Atomarität und Gerätebezug:** Standard- und Internfassung werden lokal atomar gespeichert; nach Sync muss nachgewiesen sein, dass beide zum selben Archivstand gehören. Bei unklarer Paarung gilt das Archiv nicht als vollständig bestätigt und darf nicht Grundlage einer Löschung sein.
8. **Archivfehler:** Schreibfehler einer Fassung → Archivierung fehlgeschlagen, keine Erfolgsmeldung.
9. **Wiederholung:** Erneutes Archivieren ersetzt denselben Eintrag; keine Duplikate; alte Archive bleiben unverändert.
10. **Sicherung:** Vor echten Daten geprüfte V8-Sicherung und getestete Wiederherstellung; V9 zuerst auf einer isolierten Kopie; dort Standard-/Internarchive erzeugen und prüfen; nach V9 erzeugte Archive vor einem Rückfall exportieren.
11. **Keine echten Daten in Tests:** Alle automatisierten Tests verwenden erfundene Daten.
12. **Sync-Schutz:** Ohne funktionierende Sperre für ältere Lehrergeräte keine echte V9-Migration.

### Was ausdrücklich noch nicht enthalten ist

- keine Löschänderung (folgt in 1b),
- keine Unterrichtskarten/Stunden (Schritt 2),
- keine neuen Aufgaben/Punkte/Varianten (Schritt 3),
- keine kartenbezogene Einstellung „Aufgaben verwenden“ (Schritt 2),
- keine Schüler-App-Änderung (Schritt 5),
- keine PDF-Fassungswahl (Schritt 6),
- keine automatische Cutover-Veröffentlichung,
- keine automatische Zuordnung alter Archive.

Das ist der kleinste Schritt mit dem größten unmittelbaren Schutz für die historischen Daten.

---

## 10. Test- und Migrationsstrategie im Überblick

### 10.1 Automatisierte Tests

| Bereich | Testinhalt |
|---|---|
| Archiv | Aufgaben-only, Langzeitverlauf, alte Archive, fremde Schüler, Standard-/Intern-Trennung |
| Historische Testwege | A: Qupil 1.x → Import → V9 → Archiv; B: Qupil-2-Beta mit importierten Qupil-1.x-Daten und späteren Qupil-2-Daten → V9 → Archiv |
| Inhalte/Zuordnungen | Notiztexte, Werk-Titel, Aufgaben, Mitgliedschaften, Aktivitäten, Vorspiele, Bibliothek, Fragen, Datumsangaben |
| Löschen | Archivfehler, fehlende interne Fassung, Kopplungsfehler, Löschfehler, Wiederholung, Kaskade; separat erhaltene Altarchive auf Inhalt/Lesbarkeit prüfen, keine Namenszuordnung |
| Migration | V9–V12, Qupil-1.x-Langzeitfixture, Qupil-2-Beta-Fixture, Messy-Daten, Idempotenz |
| Karten/Stunden | Verbinden/Trennen, Datumskorrektur, zwei Stunden am selben Tag |
| Aufgaben/Punkte | Identität, Reihenfolge, Häkchen, Pause, Gruppe, Varianten, Privatheit |
| Veröffentlichung | `normal` erzeugt Runden nur bei aktiver Aufgabenführung; `correction`/`cutover` nicht; Wiederholung, Gruppe/Abwesenheit, Konflikt |
| Privatsphäre | `public_snapshot` ohne private Inhalte, `internal_snapshot` vollständig, keine fremden Schüler; Standard-PDF ohne Kontakt-/Eltern-/freie Notizfelder |
| Schüler-App | Format 2, Karten, Punkte, Rückmeldung, altes Feedback wird ignoriert |
| PDF | Standard/Privat, Kennzeichnung, Dateiname, D-34/D-35-Hinweis, alte Archive, atomare Archivablage; Privat-PDF gefiltert, keine fremden Schüler/Kopplungsgeheimnisse |
| Archivkonsistenz | Zwei-Geräte-Test: Standard- und Internfassung nach Sync nachweislich derselbe Archivstand; bei Unklarheit kein Vollständig-Status und keine Löschung |
| Einstellung „Aufgaben verwenden“ | Kartenwert standardmäßig Ein; Aus bei nicht gekoppeltem Schüler mit vorhandenen Aufgaben; zwei Karten desselben Schülers unabhängig; gemischt arbeitende Lehrkraft; gekoppelter Vorrang ohne Überschreiben des Kartenwerts; ausstehende Entkopplung; gesperrte Ein-Anzeige; neue Kopplung ohne Veröffentlichung/Phase; Daten-, Notiz-, Archiv- und PDF-Unverändertheit; Verbinden/Trennen und Gruppenanzeige nur nach O-14/O-16/O-16a |
| Aufgabenführung (O-15) | Karte Aus/nicht gekoppelt: Abschluss erzeugt keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde; keine automatische Pausierung; Status/Historie unverändert; Wiedereinschalten ohne rückwirkende Phase; nächster Abschluss setzt fort; gekoppelt bei Karte Aus: Fortschreibung aktiv; Koppeln allein ohne Phase; sichere Entkopplung setzt bei Karte Aus aus; Gruppenmitglieder getrennt; keine doppelte Phase durch Wiederholung/Sync/Wiederöffnung |
| Karteneinstellung vs. Veröffentlichung | Zwei Geräte: A setzt Aus offline, B schließt offline unter altem Ein ab; nach Sync bleiben Veröffentlichung/Runde erhalten, werden nicht stillschweigend gelöscht oder als konfliktfrei bestätigt; Konflikt/Hinweis sichtbar; keine doppelte Phase; `E-19` |
| Statusentscheidungen in der Stunde | Freie Vorbereitungsnotiz ändert keinen Status; bewusste Pause/Wiederaufnahme durch direkte Aufgabenbearbeitung oder beim Abschluss wird nach D-31 berücksichtigt; Karte Aus pausiert nicht automatisch; Wiedereinschalten, Koppeln und Sync lösen keine versteckte Statusänderung aus |
| Synchronisationssperre – Benutzerführung | Alltagssprache, konkrete sichere Handlungen, technische Hilfe getrennt, keine `ReplaceLocal`/`StartOver`/Löschaktionen, zurückgehaltene Änderungen und Status nach Neustart erhalten, sichere Hilfe ohne einfaches App-Update, normale Feldkonflikte weiterhin Last Writer Wins |
| Bestand | Notizen, Planung, Werke, Erinnerungen, Vorspiele, Kopplung, Kartemenüs |
| Fehler/Wiederholung | fehlende Tabellen, unlesbare Daten, Orphans, gleiche Namen, defektes JSON, Schreibfehler, Migrationsabbruch, doppelte Migration/Archivierung |
| Sicherung | V8/V9/V10/V11/V12-Sicherung, Integritätsprüfung, Wiederherstellung in separatem Profil |
| Belastung | 1.000 Schüler, 100.000 Notizen, Werke, Aufgaben, Planungen, Zuordnungen, Archive; vollständige Schlüsselmengen/Hashes und gezielte Inhalts-/Zuordnungsprüfungen, nicht nur Stichproben/Zahlen |

Die vollständige 25-Fall-Matrix für die kartenbezogene Einstellung steht in `docs/testing.md` im Abschnitt „Planned: `Aufgaben verwenden` per teaching card (D-36)“. Sie ist Planung, kein bereits bestandener Test; die Fälle 6, 7, 13, 19, 22 und 25 verweisen ausdrücklich auf `O-14`, `O-16`/`O-16a`, `O-17` und `E-19`; `O-15` ist entschieden. O-18 ist historisch aufgehoben; es gibt keine Detailfall-Tabelle für Statusvormerkungen mehr.

### 10.2 Manuelle Tests

- **Vor V9:** V8-Sicherung inklusive WAL/SHM und Qupil-1.x-Backups prüfen; Wiederherstellung in einem separaten Profil testen. Noch keine Archive mit dem neuen Generator verlangen.
- **Nach V9 auf isolierter Kopie:** Standard- und Internfassung eines Langzeit-Schülers erzeugen, zurücklesen und mit den Quelldaten vergleichen.
- **Nach Migration:** dieselben Inhalte, Zuordnungen und Datumsangaben erneut prüfen; Stichproben allein genügen nicht.
- **Testweg B:** einen Schüler mit importierten Qupil-1.x-Daten und späteren Qupil-2-Daten öffnen; beide Bestände im Archiv prüfen.
- **Altarchive:** alte Qupil-1.x-/Qupil-2.0-Archive separat öffnen; keine automatische Namenszuordnung; Warnhinweis prüfen.
- **Schüler-App:** ein iPhone, ein Android-Gerät, ein Testschüler, echte Nextcloud.
- **Aufgaben verwenden:** Auf Desktop und Mobilgerät bei einem nicht gekoppelten Schüler mit vorhandenen Aufgaben die Karte Ein/Aus schalten; Sichtbarkeit, unveränderte Daten, Verlauf und Archiv vergleichen. Bei Karte Aus einen Stundenabschluss ausführen: keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde; Notizen/Verlauf bleiben; keine automatische Pausierung; ohne ausdrückliche Statusänderung bleiben Status und Historie unverändert. Wieder auf Ein: keine rückwirkende Phase; erst der nächste ausdrückliche Abschluss setzt bei aktiven Aufgaben fort. Zwei Karten desselben Schülers mit unterschiedlichen Werten prüfen. Bei einem gekoppelten Schüler prüfen, dass Aufgabenoberfläche und Fortschreibung aktiv bleiben und der wirksame Schalter Ein/gesperrt mit Hinweis zeigt. Ausstehende Entkopplung prüfen; nach sicherer Entkopplung muss Karte Aus die Fortschreibung aussetzen. Gruppenkarte mit gemischter Kopplung prüfen.
- **Mehrgerätefall:** Zwei Stores mit erfundenen Daten offline halten; A setzt die Karte Aus, B schließt unter dem alten Wert eine Stunde ab. Nach dem Sync prüfen, dass Veröffentlichung und Runde erhalten bleiben, nicht stillschweigend gelöscht oder als konfliktfrei bestätigt werden, ein Konflikt/Hinweis sichtbar ist und keine doppelte Phase entsteht (`E-19`).
- **Löschen:** Cloud abschalten, Löschung versuchen, Zustand prüfen, Verbindung wiederherstellen.
- **PDF:** Standard und Privat auf Desktop, Android, iOS öffnen/teilen/drucken; Standardhinweis und fehlende interne Inhalte prüfen.
- **Altgeräte:** Ein altes Lehrer-Gerät darf nach der Umstellung nicht mehr synchronisieren; die Sync-Sperre ist vorher technisch umzusetzen und zu testen, nicht nur zu dokumentieren.
- **Synchronisationssperre – Benutzerführung:** Auf Desktop und Mobilgerät eine inkompatible Version simulieren. Prüfen: verständliche Erklärung, ausschließlich sichere Handlungen, keine `ReplaceLocal`/`StartOver`/Löschoptionen, technische Details nur in der Hilfe, zurückgehaltene Änderungen und Status nach Neustart unverändert, sichere Hilfe ohne erfolgreiches App-Update. Zusätzlich prüfen, dass normale Feldkonflikte weiterhin automatisch nach Last Writer Wins gelöst werden.

### 10.3 Red/Grün

- Für die heutigen Archiv-/Löschfehler zuerst einen Test schreiben, der mit dem alten Code rot ist.
- Für die Archivtrennung zuerst sichern, dass die alte Einzel-HTML-Kette interne Inhalte in die PDF schreibt; nach der Änderung muss die Standard-PDF diese Inhalte ausschließen.
- Für die automatische Cutover-Regel ein Rotfall: offene Aufgabe eines gekoppelten Beta-Schülers ohne nachweislich veröffentlichten Stand → Migration darf keine Publikation/Runde erzeugen.
- Für alte Archive ein Rotfall: gleicher Name bei zwei Schülern und ein Altarchiv → keine automatische Zuordnung; Altarchiv bleibt separat lesbar.
- Für die kartenbezogene D-36 zuerst die historische Probierstand-Regel als Rotfall sichern: Ein nicht gekoppelter Schüler mit einer laufenden oder pausierten Aufgabe bleibt dort bei „Aus“ sichtbar. Mit der neuen Regel muss dieselbe Situation auf einer Karte Aus ausgeblendet sein, ohne dass sich Aufgaben-, Verlaufs- oder Archivdaten ändern. Der Test prüft IDs, Zustände, Rückmeldungen, Verlauf und Archivinhalt vor/nach dem Umschalten sowie die Unabhängigkeit einer zweiten Karte.
- Für `E-19` einen Zwei-Stores-Rotfall mit erfundenen Daten sichern: A setzt die Karte offline Aus, B schließt offline unter dem alten Wert eine Stunde ab. Der naive Feld-Sync würde nur den Kartenwert zusammenführen; der neue Test muss die dabei entstandene Veröffentlichung/Runde erhalten, einen sichtbaren Konflikt verlangen und eine stille Löschung oder Konfliktfrei-Erklärung verhindern.
- Für die ruhende Aufgabenführung einen zweiten Rotfall sichern: Mit dem alten/naiven Abschluss entsteht bei Karte Aus und nicht gekoppeltem Schüler eine neue Aufgabenphase. Mit der neuen Regel darf der Abschluss keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde erzeugen, während Notizen/Verlauf und alle echten Aufgabenstatus unverändert bleiben. Danach Wiedereinschalten: keine rückwirkende Phase, nächster Abschluss setzt fort.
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
| E-01 | Schüler-App-Format 2 und Updateweg | Ja, Format 2; **kein manueller Cutover**. Vor der öffentlichen Veröffentlichung epochfähigen Bootstrap aller tatsächlich verwendeten Pilotgeräte durchführen; danach nur App-Updates und Feature-Gates. |
| E-02 | Neue Kopplungen für Testschüler | Ja; alte Kopplung beenden, neuer Link/Key |
| E-03 | Beta-Rückmeldungen nur als Rohdaten erhalten | Ja; neue Runden starten neu |
| E-04 | Cutover-Veröffentlichung für bestehende Beta-Aufgaben | **Keine automatische Cutover-Veröffentlichung.** Ohne nachweislich veröffentlichten Stand keine Publikation; kontrollierte Neueinrichtung ist der Standard. Optionaler manueller Cutover nur mit letztem Heft/Abgleich, ohne Runde |
| E-05 | Gruppen-Varianten | **Datenmodell von Anfang an** (`variant_of`, `variant_student_id`, `replaced_by`); UI zunächst minimal; abweichende Altkopien werden Varianten |
| E-06 | Werke in frühen Schritten unverändert lassen | Ja; Werk-Verknüpfung später |
| E-07 | Direktes Löschen ohne Archiv | Nein; alle Löschwege über den geschützten Ablauf oder direkten Weg entfernen |
| E-08 | Alte Archive als Anhang im neuen Archiv | **Keine automatische Zuordnung per Namensgleichheit.** Alte Archive separat lesbar; manuelle Zuordnung nur mit belastbarer Evidenz |
| E-09 | Standard-PDF und Schülerfragen | Nein; Fragen/Gelesen-Status nur intern/Privat-PDF |
| E-10 | Mehrgeräte-Löschauftrag | Schritt 1b lokaler Schutz; Schritt 6 `deletion_job`/`coupling.end_state` |
| E-11 | Konfliktlösung bei zwei Veröffentlichungen | Beide aufbewahren; öffentlichen und internen Snapshot sowie Metadaten vergleichen; Lehrer wählt; bis dahin letzte bestätigte Fassung; Runden nur für kanonische normale Veröffentlichung |
| E-12 | Bereichsfelder Lehrkraft/Fach | Zunächst ein Bereich pro Unterricht; Felder später |
| E-13 | Blockweise private Notizen | Erst ganze Notiz; Blockmarker später |
| E-14 | Alte `task`-Tabelle | Dauerhaft als Altbestand behalten, nicht löschen |
| E-15 | Speicherung von „Aufgaben verwenden“ | Synchronisierte Eigenschaft `teaching_card.tasks_enabled` in Schema V10; Standard Ein; allgemeine Voreinstellung nur als Startwert neuer Karten; keine Schülertabelle, keine Stundenzeile, kein zusätzliches Pausierungskennzeichen; Migrationsstartwert nach `O-17` |
| E-16 | Aufgabenverfügbarkeit | `tasksAvailable(studentId, cardId) = card.tasksEnabled || isCoupled(studentId)`; gekoppelte Schüler zwingend verfügbar; ausstehende Entkopplung zählt als gekoppelt; gespeicherter Kartenwert bleibt unverändert; keine schülerspezifische Übersteuerung; Verbinden/Trennen `O-14`, Gruppenanzeige `O-16` |
| E-17 | Auswirkung auf Publikation/Archiv | `taskGuidanceActive` steuert neue Aufgabenveröffentlichung, Übephase und Rückmeldungsrunde; bei `false` entstehen keine. Vorhandene Veröffentlichungs-, Rückmeldungs-, Archiv- oder PDF-Daten bleiben unverändert; die Einstellung ist kein Vertraulichkeitsfilter. |
| E-18 | Fortschreibung der Aufgabenführung | `taskGuidanceActive(studentId, cardId) = card.tasksEnabled || isCoupled(studentId)`; getrennte Funktion und Aufrufstelle von `tasksAvailable`, derzeit gleicher Wahrheitswert; bei `false` ruht die Fortschreibung, ohne Aufgabenstatus zu ändern oder Phasen nachzuholen; keine zusätzliche gespeicherte Pausierung. |
| E-19 | Mehrgerätekonflikt Karteneinstellung/Aufgabenveröffentlichung | Offener Architekturpunkt. Die Felduhr löst nur den Kartenwert; eine auf einem anderen Gerät unter altem Wert erzeugte normale Veröffentlichung/Runde wird nicht stillschweigend gelöscht oder als konfliktfrei bestätigt. Empfehlung: erhalten und ausdrücklich als Konflikt kennzeichnen, Schüler bis zur Entscheidung auf letztem bestätigten Stand; genaue Mechanik vor Implementierung klären. |
| E-20 | O-16a: gemeinsame Gruppenveröffentlichung | Bestehendes Pro-Schüler-Modell beibehalten. Eine Gruppenaktion darf je Schüler getrennte Veröffentlichungen/Runden erzeugen; ein gemeinsamer Gruppen-Snapshot wäre eine grundlegende Änderung und ist nicht empfohlen. O-16a bleibt fachlich offen. |

---

## 12. Was ausdrücklich nicht geändert wird

- Keine Quellcodeänderung durch dieses Dokument.
- Keine Migration.
- Keine Commits, kein Push.
- Keine echten Schülerdaten in Modellkontext, Tests oder Berichten.
- Keine Aussage über bereits bestandene Geräte-, Nextcloud- oder Plattformtests.
- Die fachliche Änderung ist im Gesamtkonzept dokumentiert; dieser Entwurf ändert sie nicht.
- Die historischen Quelldateien und ihre Prüfsummen bleiben unverändert.
- Der Architekturentwurf bleibt nicht normativ und ohne Implementierungsfreigabe.
- Die verbindliche Epoch-/Gate-Architektur ist beschlossen, aber noch nicht implementiert; sie ist keine bereits funktionierende Schutzmaßnahme. Der frühere harte Sync-Riegel bleibt V8-only und Test-/Zukunftspfad.

---

## 13. Empfohlener nächster Schritt

Verbindlich ist jetzt die additive, epochfähige Synchronisierungsarchitektur in [Additive, epochfähige Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md). Der frühere Cutover-Ablauf ist historisch und kein produktiver Entwicklungsweg.

1. **M1 – Epoch-/Capability-Fundament:** Geräteschlüssel, signierte/content-addressed Epoch-Aktivierungsdateien, erwartete aktive Gerätemenge, Baseline-Vergleich, fail-closed-Aktivierung, `caps` in Nextcloud und WLAN, gemeinsamer Sync-Koordinator, angepasster `LegacySyncGuard`, Mixed-Version-Tests.
2. **M2 – Additive V9-Integration und automatische Migration:** V9-Felder in `addedFields()`/`catch_up`, produktiver V9-Migrationspfad mit Sicherung/Rollback, geräteübergreifende Archivpaar-Revision/Hash, Tests mit altem Client + neuem Client.
3. **M3 – Feature-Gates und Spätgeräte:** UI-Zustände, Geräteübersicht, Wartezustände, Quarantäne/Import später Altänderungen, keine stillen Merges.
4. **M4 – V9/V10/V11-Aktivierung und Produktionsreife:** V9-Archivfelder, Karten/Stunden und Aufgabenblock hinter Gate; sichtbare Freigabe erst nach den offenen Nachweisen; Gerätetests und unabhängige Prüfung.
5. **Vor jeder produktiven Freigabe:** Mixed-Version-Nachweise für Nextcloud und WLAN, Epoch-Aktivierung ohne CAS, automatische Migration/Rollback, Schutz lokaler Fachdaten, private Daten nur mit erfülltem Gate oder eigenem Bereich. `E-19` (Mehrgerätefall Karteneinstellung/Veröffentlichung) bleibt vor dem sichtbaren Schalter zu klären.

**Leitsatz:**  
Historische Lehrerdaten werden kopiert und archiviert, nicht umgebaut. Internes Archiv und PDF-Standardfassung bleiben getrennt. Additive Erweiterungen sind der Standard; inkompatible Änderungen laufen über Epochs, nicht über manuelle Cutover. Jeder Schritt muss für sich testbar, verständlich und rückfallfähig sein.