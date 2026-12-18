# Prüfbericht: Phase 3 – Lehrer-Oberfläche, Einzelunterricht (Testmodus)

Stand: 18.12.2026 (nach Review-Runde 2 und Nachtrag), Branch `feature/phase-3-lehreroberflaeche`, PR #29 (Entwurf). Nur Testmodus (Schema 9);
`Schema::Version` bleibt 8, echte Daten werden nicht berührt. Gebaut nach den abgenommenen Bildern
(Bild 1–9, Tastatur B, Bild 5 neu, Varianten A „erledigte Punkte“ und B „Füllstand-Balken“); die Entscheidungen
stehen in `.qupil-wissen/projekt-entscheidungen.md` (17./18.12.2026).

## 1. Ergebnis

Der ganze Lehrerablauf für Einzelunterricht lässt sich im Testmodus ausprobieren: Aufgabenkarte, „+ Stunde“ mit
„Speichern“ und „Stunde abschließen“, „Vorbereiten“, Pausieren „bis etwa“, Wiederaufnehmen, Abschließen einer
Aufgabe, Unterrichtsverlauf mit Rückmeldungsbalken, Korrektur der neuesten Stunde, Konfliktauswahl,
„Aufgaben verwenden“ (in „Unterricht bearbeiten“), „Nur für mich“ für ganze Notizen und markierte Stellen. Alle Tests ohne Oberfläche und die
betroffenen UI-Fälle laufen lokal (Qt 6.4) grün; CI läuft auf PR #29. Noch offen: die Prüfrunde mit einem
externen Reviewer (Leitlinien §4.7, Punkt 5).

## 2. Was gebaut wurde

| Teil | Wo | Kurz |
|---|---|---|
| Verlauf je Stunde | `Practice::history`, `linesOf`, `closingLines` | Jede Stunde gegen den Stand, auf dem ihr Abschluss aufbaut: neu (+), erledigt (✓, auch einzelne Punkte), pausiert (mit „bis etwa“), wieder aufgenommen, läuft weiter mit unveränderten Punkten; korrigierte Fassung mit Original; ruhende Aufgabenführung; Rückmeldung der Runde. Öffentliches aus dem Gegebenen, Privates aus dem internen Stand. Folgt den gültigen Abschlüssen; eine Zusammenlegung bringt den Verlauf der anderen Karte mit. |
| Rückmeldestufe „gar nicht“ | `Practice::Practised` | 0 nichts gewählt, 1–3 wie bisher, 4 „gar nicht“; `recordFeedback` weist Werte außerhalb der Skalen ab. Anzeige als Füllstand-Balken (`FeedbackBars`). |
| Funktionen der Seite | `DataServicePractice.cpp` | Karteninfo (an, Aufgabenführung, gekoppelt, „Übephase seit“, Konflikt, Pause vorbei, gespeichert aber nicht abgeschlossen), Verlauf mit Notiz, Zustandswechsel, Stunde eines Tages, Speichern des Stundenfensters (ein Batch, Abschluss danach), Vorbereitung (dran + Planung), Korrekturkandidaten, Korrektur, Konfliktfassungen, Auswahl, Sichtbarkeit einer Notiz. Jede Funktion prüft, dass Aufgaben, Punkte, Notizen und Planungen dem Schüler des Unterrichts gehören. |
| Aufgabenkarte | `PracticeTasksCard.qml`, `IdeaTask.qml` | Offene Punkte, erledigte als eine graue Zeile (Variante A), neueste Rückmeldung als Balken (Variante B), Menü je Aufgabe, Pause-vorbei-Hinweis, Chips Geplant/Pausiert/Geschafft, Konflikthinweis (nur hier), Hinweis „gespeichert, noch nicht abgeschlossen“. |
| Verlauf | `PracticeHistoryCard.qml` | Neueste Stunde offen, ältere zugeklappt (eine Zeile je Art und die Rückmeldung), Notiz der Stunde, „Korrigieren“ nur bei der neuesten, „Fassung vor der Korrektur ansehen“, „N ältere Stunden“. |
| „+ Stunde“ / „Vorbereiten“ | `NoteEditor.qml`, `IdeaLessonTasks.qml`, `PracticeAdapter.qml` | Das Notizfenster mit den Aufgaben der Stunde darüber. Die Liste ist die des Probierstands, aus `IdeaLessonSheet` herausgelöst und dort weiter benutzt (nichts doppelt gebaut). Ohne Aufgabenführung bleibt das bisherige Notizfenster (3A). |
| Tastatur B | `Sheet.qml` | Zweite, veröffentlichende Aktion: am Handy unten nebeneinander, am Tablet groß unten, beim Tippen klein rechts in der Leiste über der Tastatur; nie scrollend. Teil des Tastaturtests aller Eingabefenster (`dialogs-lesson-window`). |
| „Nur für mich“ | `NoteFormat`, `TextFormatting`, `NoteEditor.qml` | Ganze Notiz (`note.visibility`) und markierte Stellen (`%%…%%`, Schloss-Knopf). Nicht in der Hausaufgaben-Nachricht (`publicText`), nicht in der Schüler-PDF (`withoutPrivate`); eine Notiz „nur für mich“ hat keine Teilen-Aktion. |

## 3. Arbeitsweise: Test zuerst

Rote Commits vor dem Code: `b278257` (Verlauf, Stufe „gar nicht“: 8 von 13 rot), `e64518c` (Funktionen der Seite:
7 von 24 rot), Hinweis auf nicht abgeschlossene Stunde, Bereiche „Nur für mich“ (`privateRanges` rot),
Hausaufgaben-Nachricht. Gegenproben (Sabotage) stehen in den Commits: Ruhe-Markierung weglassen, Gegebenes
aus dem internen Stand lesen, gespeicherten statt aktuellen Titel nehmen, Punkt- oder Notizprüfung weglassen –
jeweils wird ein Fall rot.

Ehrlich vermerkt: `practiceCorrectionCandidates` (nur lesend) und `setNoteVisibility` habe ich mit ihrem Test im
selben Commit geschrieben, nicht rot zuerst. Bei `setNoteVisibility` fängt die Gegenprobe „Schema-Prüfung
weglassen“ nichts, weil der Store das unbekannte Feld auf Schema 8 ohnehin ablehnt (doppelter Schutz).

## 4. Eigene Prüfung nach Leitlinien §4.7

Fünf Fälle für die schreibenden Wege (Speichern des Stundenfensters, Vorbereitung, Zustandswechsel, Korrektur,
Sichtbarkeit):

1. **Andere Daten im selben Lauf:** fremde Aufgabe, fremder Punkt in eigener Aufgabe, fremde Notiz, fremde
   Planung, falscher Schüler → abgewiesen, nichts halb gespeichert (Batch zurückgerollt). Getestet.
2. **Anderer Server/anderes Konto:** nicht betroffen (keine Cloud-Wege geändert).
3. **Mehrere Einträge:** zwei Stunden am selben Tag – seit Review-Runde 2 arbeiten Hinweis, Fenster,
   Vorbereitung und Abschluss mit der Kennung der Stunde; ohne Kennung nimmt das Fenster die offene Stunde des
   Tages (§10). I-15 (zwei bleiben zwei) gilt weiter. Gruppen: Phase 7.
4. **Abbruch mittendrin:** Fehler im Batch → nichts gespeichert. Scheitert nach dem Speichern der Abschluss,
   bleibt das Gespeicherte (wie „Speichern“) und es kommt eine Meldung.
5. **Jeder Zustand:** abgesagte Stunde wird nicht benutzt; erneutes Abschließen erzeugt nichts (I-09);
   pausierte Aufgabe mit „läuft“ im Fenster wird wieder aufgenommen; geplante Aufgaben bleiben unberührt;
   ruhende Aufgabenführung; offener Konflikt (Verlauf endet beim letzten unstrittigen Stand).

**Zeitpunkt (vorher/während/nachher):** Speichern vor einer Stunde (Vorbereitung), am Tag (Fenster), danach
(Hinweis „gespeichert, noch nicht abgeschlossen“, Korrektur nur der neuesten Stunde).

**Gegner-Sicht für „Nur für mich“:** Wege, auf denen Notiztext das Gerät verlässt: Hausaufgaben-Nachricht
(abgedeckt, getestet), Schüler-PDF (abgedeckt, Einheitstest für `withoutPrivate`, die PDF selbst ohne eigenen
Test), Übeheft der Schüler-App (enthält keine Notizen), Sync zu anderen Geräten (siehe §6, offen).

## 5. Läufe

- Lokal Qt 6.4: alle Tests ohne Oberfläche grün (`tst_practice` 62, `tst_practice_history` 27, `tst_notes` 33 …).
- UI-Fälle Handy und Tablet: `practice-tasks`, `practice-lesson-flow`, `practice-private-note`,
  `dialogs-lesson-window`, `dialogs-lesson`, `dialogs-note`, `idea-demo`, `idea-point-wrap`, `idea-fold-arrow`.
- CI auf `c2bb15a` (Qt 6.8): Linux (mit allen UI-Fällen), Windows, Sanitizer, Projektregeln, Mobile, Übersetzungen grün; macOS bekam keinen Runner (abgebrochen ohne Schritt) und läuft mit dem nächsten Stand erneut.
- Ein voller lokaler UI-Lauf mit Qt 6.4 brach nach 8 Fällen mit dem bekannten Zufallsabsturz (139) ab; stattdessen die betroffenen Fälle einzeln, Handy und Tablet, alle grün.

## 6. Offen und bewusst später

- „+ Stunde“ an einem Tag, dessen Stunde schon abgeschlossen ist: kein zweiter Abschluss (I-09), ein Satz sagt,
  dass Änderungen ab der nächsten Stunde gelten und Fehlendes im Verlauf korrigiert wird.
- Noch nicht veröffentlichte Punkte tragen auf der Karte „neu“ (Bild 1).

- **„Nur für mich“ auf älteren Geräten:** Ältere Builds kennen weder `note.visibility` noch `%%…%%`; sie würden
  solche Notizen normal zeigen und teilen. Entschieden (18.12.2026, Variante A): „Nur für mich“ wird erst mit
  der Freischaltung in Phase 6 eingeschaltet, wenn alle Geräte neu sind; bis dahin nur im Testmodus.
- Gruppenunterricht (Phase 7): das Fenster legt Einzelaufgaben an.
- Interne PDF-Fassung mit Privatem (Phase 5).
- Ein Abschluss einer Aufgabe, die nie gegeben wurde und in ihrer ersten Stunde „geschafft“ ist, steht nicht
  im Verlauf (sie war nie öffentlich). Bewusst so; falls gewünscht, als eigene Zeile nachrüstbar.
- Schriftgröße/Abstände der Karten am echten iPad ansehen.

## 7. Auftrag und Fragen an den Reviewer

**Bitte den ganzen neuen Code prüfen, in der Tiefe** (Leitlinien §4.7, Nutzerauftrag 18.12.2026): den
vollständigen Diff `main...feature/phase-3-lehreroberflaeche` (rund 42 Dateien, +5400/−520 Zeilen, ohne die
erzeugten Übersetzungsdateien in `i18n/`), C++ wie QML wie Tests. Die Fragen unten sind nur zusätzliche
Hinweise, wo ich selbst etwas vermute; sie begrenzen den Umfang nicht. Bitte am Ende angeben, was gelesen
wurde und was nicht.

Zusätzliche Fragen:

1. Ist der Verlauf (Vergleich jeder Stunde mit dem Abschluss, auf dem sie aufbaut; Joined bringt `resolves`
   mit) in allen Kettenzuständen richtig, besonders nach Auswahl und Zusammenlegung?
2. Ist `savePracticeLesson` (Batch, Abschluss danach) gegen halbe Zustände sicher genug?
3. Gibt es einen weiteren Weg, auf dem Text „Nur für mich“ das Gerät verlassen kann?

## 8. Prüfrunde 1 (18.12.2026, drei Reviews auf `c45ab51`/`eb53770`) und Reparatur

Zusammen sieben echte Blocker, fast alle um „Nur für mich“; einer war unzutreffend. Rot zuerst: `93c444d`
(6 Fälle rot), dann grün `7b859f9`, dann Oberfläche und UI-Fälle.

| Befund | Behebung | Nachweis |
|---|---|---|
| Private Stundennotiz wird beim erneuten „+ Stunde“ öffentlich; „Neue Notiz daraus“ verliert das Kennzeichen | Kennzeichen beim Laden der Stundennotiz und beim Kopieren übernommen | UI `practice-lesson-flow` (erneut öffnen, speichern, bleibt privat) |
| Gruppennotiz „für alle“ nur bei einer Kopie privat | „Nur für mich“ in Gruppen erst mit Phase 7; `setNoteVisibility` lehnt Gruppennotizen und fremde Notizen ab | `noteOnlyForMeChecksWhoseNoteItIs` |
| Archivieren und löschen verliert private Notizen und Stellen (S1) | Im internen Archivteil vollständig („Notizen nur für mich“); der Standardteil (PDF) bleibt ohne | `privateNotesAreKeptInTheArchive`, Gegenprobe |
| Altes „%%“ in echten Notizen würde umgedeutet | `%%…%%` gilt nur, wo eingeschaltet: die App schaltet es für die Testdatenbank ein (Entscheidung A). Echte Notizen bleiben unverändert, auch beim erneuten Speichern. Für Phase 6 vermerkt: alte „%%“ vorher sicher maskieren. | `privateMarkupOnlyWhereSwitchedOn`, Gegenprobe |
| „Alle abhaken“ im echten Fenster (D-03) | Im echten Fenster aus, im Probierstand wie bisher | UI: drei laufende Aufgaben, kein „Alle abhaken“ |
| Automatisches Schloss beim Vorbereiten (D-05) | Im echten Fenster aus | UI: Punkt beim Vorbereiten ist nicht privat und wartet auf den Abschluss |
| Korrektur direkt nach einer Zusammenlegung unsichtbar | `Practice::correct` lehnt eine Korrektur einer Zusammenlegung/Übernahme ab; „Korrigieren“ erst nach der nächsten Stunde (`canCorrect`) | `noCorrectionRightAfterAJoin`, Gegenprobe |

Gleich mitgenommen: gelöschte Notiz wird nicht verknüpft, die Karte entsteht im selben Batch (abgewiesenes
Speichern hinterlässt keine), Eigentumsprüfung bei der Sichtbarkeit, nur das exakte Grau gilt als privat,
Korrekturkandidaten: Punkt einer nicht gegebenen Aufgabe wählt die Aufgabe mit und umgekehrt, Fehlermeldung beim
Vorbereiten.

Selbst gefunden beim Prüfen der Reparatur: „Vorbereiten“, „Neue Notiz daraus“ und „Notiz aus Planung“ hätten
die Notiz der heutigen Stunde übernommen (der Plan hätte ihren Text bekommen, die Kopie sie überschrieben).
Behoben (`notLesson`), UI-Fall prüft, dass die Stundennotiz unverändert und in keiner Planung ist.

Nicht zutreffend: „Rückmeldungen je Runde über Geräte nicht eindeutig“ – seit Phase 2 ist jede Antwort ein
unveränderlicher Eintrag mit fester ID, je Runde zählt die neueste (`recordFeedback`, `feedback`).

Bewusst später: doppelte Verlaufseinträge bei inhaltsgleichen Enden einer beitretenden Karte; alte
Testmodus-Abschlüsse aus Phase 2 ohne Ruhe-Kennzeichen; Rückmeldebalken an die aktive Runde binden;
getrennte Rückgabe „gespeichert“/„abgeschlossen“. Der Verlauf zeigt bewusst den aktuellen Wortlaut (Entscheidung
aus dem Probierstand).

Läufe: alle Tests ohne Oberfläche grün; UI-Fälle `practice-lesson-flow`, `practice-tasks`, `practice-private-note`,
`plan-save`, `note-share` (Handy), `practice-lesson-flow`, `practice-private-note`, `dialogs-*`, `idea-demo`
(Tablet) grün.

## 9. Offene Punkte dieser Phase (`qupil2-offene-punkte.md`)

Auf Rückfrage des Nutzers (18.12.2026) habe ich die „später“-Punkte aller Berichte gesammelt. Zwei waren
ausdrücklich für Phase 3 notiert und von mir übersehen (OP-01, OP-02). Beide hatte ich im Nachtrag zu früh als
erledigt gemeldet: OP-01 galt nur beim Speichern, OP-02 nur für Speichern und Vorbereiten. Alle drei Reviews des
Nachtrags haben das gefunden; jetzt sind beide durch alle Wege gezogen (§10). Drei „später“-Punkte aus Runde 1
fehlten in der Liste (Review des Nachtrags, N5); sie sind jetzt erledigt (OP-03 bis OP-05), der vierte steht
als OP-35 bei Phase 6.

## Offene Punkte

- OP-01 | Stand: erledigt | Nachweis: `hintOpensTheLessonThatIsOpen` (beide Reihenfolgen der Kennungen, zwei offene Stunden), `lessonWindowSavesIntoTheLessonItShowed`, UI `practice-lesson-flow` (Hinweis neben abgeschlossener Stunde); rot `6b665b42`, grün `423d596f`, Oberfläche `b83875e9`
- OP-02 | Stand: erledigt | Nachweis: `endedLessonGetsNoNewTasks` (Aufgabenkarte, Modell, Endtag, vor dem Ende nur Häkchen), UI `practice-lesson-flow` (beendeter Unterricht nur lesend); rot `6b665b42`, grün `423d596f`
- OP-03 | Stand: erledigt | Nachweis: `finishedByMistakeCanBeTakenBack`, UI `practice-lesson-flow` („Doch nicht geschafft“); `423d596f`, `b83875e9`
- OP-04 | Stand: erledigt | Nachweis: Commit `b83875e9`; ohne eigenen Test (Rolle eines Bedienelements, §4.6: keine Einzeltests für Bedienelemente)
- OP-05 | Stand: erledigt | Nachweis: Commit `b83875e9`; ohne eigenen Test (ein Fehlschlag von „Unterricht speichern“ lässt sich im UI-Test nicht erzeugen)

## 10. Prüfrunde 2 (drei Reviews auf `c488167`) und Nachtrag (drei Reviews auf `34f17ce8`), Reparatur

Runde 2 fand elf Blocker, der Nachtrag sechs weitere (OP-01, OP-02 unvollständig, S1-Lücke beim Entfernen,
schwache Regelprüfung, geschönter Abgleich, unvollständige Liste). Ein Review fand keinen Blocker. Alle
Befunde habe ich im Code nachgeprüft; alle trafen zu. Rot zuerst `6b665b42` (zehn Fälle rot, jeweils aus dem
erwarteten Grund), grün `423d596f`, Oberfläche `b83875e9`, Regelprüfung `22a2463a`.

| Befund | Behebung | Nachweis |
|---|---|---|
| „Nur für mich“ in Gruppenstunde mit einem Schüler; Ergebnis ignoriert (S4) | Schalter nur bei Einzelunterricht (`info.kind`), Meldung, wenn das Setzen scheitert; Server lehnte Gruppen schon ab | UI `practice-private-note` (Gruppe mit einem Schüler), `noteOnlyForMeChecksWhoseNoteItIs` |
| „Notiz aus Planung“ ignoriert „Nur für mich“ (S4) | Kennung der neuen Notiz übernommen, Sichtbarkeit gesetzt | UI `practice-private-note` |
| Tagesübersicht druckt Privates (S4) | Notizen „nur für mich“ ausgelassen, Stellen entfernt | `dayOverviewLeavesOutWhatIsOnlyForMe` |
| Privater Block beim Übernehmen einer Planung als normale Notiz (S4) | Im Testmodus als Stelle „nur für mich“ je Zeile | `privateBlockOfAPlanStaysPrivate` |
| „Aufgaben verwenden: Aus“ zeigt Karte und Verlauf (D-36) | Beides ausgeblendet; gekoppelt: Schalter fest an, gespeicherte Wahl bleibt | UI `practice-private-note` |
| „Archivieren und löschen“ ohne neues Modell (S1) | Löschen gesperrt, solange Testmodus-Aufgaben, Stunden oder Rückmeldungen da sind, mit Meldung (OP-24) | `studentWithNewTasksIsNotDeleted` |
| Korrektur während offenem Konflikt (S3) | `canCorrect` und `correct` lehnen ab, bis ausgewählt ist | `noCorrectionWhileVersionsDisagree` (vorher, während, nach der Auswahl) |
| „Vorbereiten“ ändert Zustände (D-27) | Pause/Wiederaufnehmen ausgeblendet; Server ignoriert Häkchen und Zustände bei `prepare` | `preparingChangesNoState` |
| Zwei Stunden an einem Tag: Hinweis öffnet über das Datum (OP-01) | Hinweis gibt die Kennung, Fenster und Vorbereitung nehmen sie; ohne Kennung die offene Stunde zuerst | `hintOpensTheLessonThatIsOpen` |
| Datum im Fenster änderbar | Fest bei Stunde, Vorbereiten, Notiz aus Planung | UI-Fälle öffnen alle drei Fenster |
| Formatleiste unter „Abschließen“ auf schmalen Handys | Leiste wischt seitlich; Prüfung im Tastaturtest aller Fenster und im Stundenablauf | UI `practice-lesson-flow`, `dialogs-lesson-window` |
| OP-02 über Aufgabenkarte und Endtag offen | Prüfung in `Practice::addTask`; Enddatum = erster Tag ohne Schüler, überall gleich; Karte nur lesend | `endedLessonGetsNoNewTasks` |
| Entfernen innerhalb 30 Tagen löscht Zuordnung trotz neuer Aufgaben (S1, neu) | Aufgaben, Stunden und Abschlüsse der Karte zählen als Inhalt | `removingANewStudentKeepsTheirTasks` |
| Regelprüfung nur Textsuche | Form und Belege: Stand je Punkt, existierende Tests und Commits, Abgleich-Tabelle je Schlüssel aus den Leitlinien | `tools/dev/test_check_rules.py`: 19 Gegentests, die alte Prüfung ließ 16 durch |
| Abgleich unvollständig, falsche Aussagen | Neu aufgebaut, eine Zeile je Schlüssel, Belege werden geprüft | Regelprüfung |
| Liste der offenen Punkte unvollständig | OP-03 bis OP-05 (erledigt), OP-24, OP-25, OP-35 bis OP-37 | Liste |
| Test zu zwei Stunden nicht sicher rot (UUID-Reihenfolge) | Feste Kennungen, beide Reihenfolgen | `hintOpensTheLessonThatIsOpen` |

Gleich mitgenommen: „Doch nicht geschafft“ (OP-03), Rolle der Rückmeldebalken (OP-04), Reihenfolge beim
Speichern des Unterrichts (OP-05). `CLAUDE.md`, `tools/dev/README.md` und `docs/tasks-model.md` nachgezogen.

**Meine Auslegung, bitte bestätigen:** Eine beendete Zuordnung bekommt gar keine neue Aufgabe mehr, auch nicht
beim Nachtragen einer Stunde vor dem Ende; Häkchen und Notiz für eine Stunde vor dem Ende gehen weiter. Bisher
hatte der Test das Anlegen vor dem Ende ausdrücklich erlaubt.

**Gegenproben (Sabotage):** 15 Reparaturen der Datenseite einzeln zurückgedreht, jedes Mal wurde der passende
Fall rot; 6 Reparaturen der Oberfläche einzeln zurückgedreht (Formatleiste, Karte bei „Aus“, „Doch nicht
geschafft“, Gruppenschalter, Notiz aus Planung), jedes Mal wurde der UI-Fall rot. Eine Lücke fand die Gegenprobe
selbst: Die Vorbereitung hätte die Kennung ignorieren können, weil der Rückfallweg dieselbe Stunde nimmt; dafür
kam der Fall „zwei offene Stunden“ dazu.

**Ehrlich vermerkt:** Dass die Oberfläche die Kennung bis ins Fenster reicht, kann der UI-Test nicht von dem
Rückfallweg unterscheiden (beide öffnen die offene Stunde); abgesichert ist es durch die Datentests und den
gemeinsamen Weg `practiceLesson(…, entryId)`.

**Fünf Fälle, Zeitpunkt, Gegner-Sicht für diese Reparaturen:** mehrere Einträge (zwei Stunden, beide
Reihenfolgen, zwei offene); andere Daten (fremde Kennung, anderer Tag abgewiesen); Abbruch (Speichern bleibt ein
Batch); jeder Zustand (abgeschlossen, offen, abgesagt; Konflikt vorher, während, nachher; vor dem Ende, am Endtag,
danach; vor und nach dem Abschluss, der „geschafft“ zeigt). Anderer Server: nicht berührt. Gegner-Sicht: jeder
andere Weg zur selben Funktion – Aufgabenkarte, Stundenfenster und Modell für neue Aufgaben; Hinweis, Fenster,
Vorbereitung und alte Test-Schnittstelle für die Stunde; Löschen mit und ohne Archiv; Tagesübersicht, Planungs-
block, Notiz aus Planung und Gruppe mit einem Schüler für „Nur für mich“.

**Bewusst akzeptiert:** lokale Läufe mit Qt 6.4, die CI prüft mit 6.8.3 (Bild und Läufe in §11).

## 11. Läufe nach Runde 2

- `tools/dev/check-all.sh` am 18.12.2026 auf dem letzten Stand (lokal Qt 6.4): Regelprüfung ok, Gegentests der
  Regelprüfung 19 von 19, Bau ok, alle 12 Testprogramme ohne Oberfläche grün (`tst_practice_history` 42 Fälle,
  `tst_practice` 62, `tst_tasks` 18, `tst_notes` 35 …), UI-Fälle `practice-tasks`, `practice-lesson-flow`,
  `practice-private-note`, `dialogs-prepare`, `dialogs-lesson-window`, `dialogs-lesson`, `dialogs-note`,
  `dialogs-plan`, `dialogs-cleanup`, `idea-demo`, `plan-save`, `plan-finish-lines`, `note-share` je Handy
  (390×844) und Tablet (1280×800) grün; Bilder des Stundenfensters und des Vorbereitens angesehen.
- Der erste Lauf fand selbst einen Fehler: Die Sperre „keine Zustände beim Vorbereiten“ galt auch im
  Probierstand (`idea-demo` rot). Jetzt nur im echten Fenster (wie „Alle abhaken“ und das Schloss).
- CI (Qt 6.8.3) auf dem letzten Commit: beim Schreiben gestartet; das Ergebnis steht an PR #29 (Checks), und
  ich melde es dem Nutzer. Ein Commit nur dafür würde die CI neu starten.

## Abgleich mit den Leitlinien

Vorlage für den Prüfauftrag: `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md` (immer der ganze Code).

| Schlüssel | Regel | Wie erfüllt | Nachweis |
|---|---|---|---|
| `A-4.6.1` | Erst suchen, dann bauen | Liste des Probierstands wiederverwendet; `DateField`, `SwitchRow`, `Sheet` erweitert statt neu; vorhandene Prüfung `canCorrect`/B1 in `Practice` genutzt | Commits `b83875e9`, `423d596f` |
| `A-4.6.2` | Datenpfade zuerst mit Test | Roter Commit vor dem Code, roter Lauf in §10 genannt (zehn Fälle rot), Sabotage je Reparatur. Abweichung aus dem ersten Stand bleibt benannt (§3: zwei Funktionen mit Test im selben Commit) | rot `6b665b42`, grün `423d596f`; `hintOpensTheLessonThatIsOpen`, `removingANewStudentKeepsTheirTasks` |
| `A-4.6.3` | Auswirkung in der PR-Beschreibung | PR #29 neu beschrieben nach Vorlage, mit Runde 2 | PR-Beschreibung #29 (Stand dieses Berichts) |
| `A-4.6.4` | Regelprüfung grün | Lokal grün, Gegentests grün; CI-Job „Project rules“ siehe §11 | `tools/dev/test_check_rules.py` 19/19, Commit `22a2463a` |
| `A-4.6.5` | Prüfschleife vor „fertig“ | `check-all.sh` mit allen UI-Fällen in beiden Größen, Bilder angesehen; CI auf dem letzten Commit abgewartet – Ergebnis in §11 | §11 (Lauf, Datum, Umfang) |
| `A-UI` | Oberflächentest je neuer Funktion | Neue Schritte: Hinweis neben abgeschlossener Stunde, beendeter Unterricht, „Doch nicht geschafft“, Karte bei „Aus“, Notiz aus Planung, Gruppe mit einem Schüler, Formatleiste | UI `practice-lesson-flow`, `practice-private-note`, `dialogs-lesson-window` |
| `A-S1` | Kein Datensatz verloren | Entfernen in den ersten 30 Tagen behält Zuordnung mit neuen Aufgaben; Löschen gesperrt, solange das Archiv das neue Modell nicht aufnimmt (OP-24) | `removingANewStudentKeepsTheirTasks`, `studentWithNewTasksIsNotDeleted`, `privateNotesAreKeptInTheArchive` |
| `A-S2` | Schemaänderungen ergänzend | nicht anwendbar: keine Schemaänderung in Phase 3, `Schema::Version` bleibt 8 (Regelprüfung) | Regelprüfung „Freigabegrenze“ |
| `A-S3` | Abgeschlossene Stunden unverändert | Abschlüsse nur über `closeLesson`, Korrektur, Auswahl; keine Korrektur bei offenem Konflikt oder nach Zusammenlegung; zweite Stunde abschließen lässt die erste unverändert | `noCorrectionWhileVersionsDisagree`, `noCorrectionRightAfterAJoin`, `hintOpensTheLessonThatIsOpen` |
| `A-S4` | Nichts Privates nach außen | Hausaufgabe, Schüler-PDF, Teilen, Tagesübersicht, Planungsblock, Notiz aus Planung, Gruppen; Freischaltung erst Phase 6 (OP-30) | `privateTextNeverLeavesWithTheHomework`, `dayOverviewLeavesOutWhatIsOnlyForMe`, `privateBlockOfAPlanStaysPrivate`, UI `practice-private-note` |
| `A-S5` | Fremde Dateien löschen nichts | nicht anwendbar: kein Sync-, Nextcloud- oder WLAN-Weg geändert (Diff ohne `src/core/FolderSync*`, ohne Kopplung) | Diff `main...feature/phase-3-lehreroberflaeche` |
| `A-4.7-Code` | Prüfauftrag über den ganzen Code | §7 und der Prüfauftrag nach Vorlage bitten um den vollständigen Diff | §7, Vorlage |
| `A-4.7-OP` | Offene Punkte genannt | Abschnitt „Offene Punkte“ mit Stand und Nachweis; neue spätere Punkte OP-24, OP-25, OP-35 bis OP-37 in der Liste | Regelprüfung, `qupil2-offene-punkte.md` |
| `A-4.7-Zusagen` | Zusagen mit Absicherung | Das „erledigt“ für OP-01/02 im Nachtrag war eine Zusage ohne Absicherung; jetzt prüft die Regelprüfung je erledigtem Punkt, dass ein genannter Test existiert. Ob er den ganzen Punkt abdeckt, prüft sie nicht – das bleibt beim Reviewer | `tools/dev/test_check_rules.py` („a made-up test name fails“) |
| `A-4.7-Fälle` | Fünf Fälle vor dem Review | §4 (erster Stand) und §10 (Reparaturen) | §4 und §10 dieses Berichts, Tests dort genannt |
| `A-4.7-Reparatur` | Zeitpunkt- und Gegner-Gegenprobe | Konflikt vorher/während/nachher, Ende vorher/am Tag/danach, „geschafft“ vor/nach Abschluss; jeder andere Weg zur selben Funktion (§10) | `noCorrectionWhileVersionsDisagree`, `endedLessonGetsNoNewTasks`, `finishedByMistakeCanBeTakenBack` |
| `A-4.7-Runden` | Review-Runden mit festem Ende | Runde 1, Runde 2 und Nachtrag fanden Blocker; nach dieser Reparatur folgt eine Runde mit einem Reviewer auf den ganzen Stand. Gemergt wird erst nach einer Runde ohne Blocker | §8, §10; Prüfauftrag nach Vorlage |
