# Prüfbericht: Phase 3 – Lehrer-Oberfläche, Einzelunterricht (Testmodus)

Stand: 18.12.2026, Branch `feature/phase-3-lehreroberflaeche`, PR #29 (Entwurf). Nur Testmodus (Schema 9);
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
3. **Mehrere Einträge:** zwei Stunden am selben Tag – das Fenster nimmt immer dieselbe (die erste nach id);
   I-15 (zwei bleiben zwei) gilt weiter. Gruppen: Phase 7.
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
ausdrücklich für Phase 3 notiert und von mir übersehen:

- **OP-01** (Stundenfenster über die `lesson_entry`-ID statt Karte und Datum): erledigt. Rot `lessonWindowSavesIntoTheLessonItShowed`, dann `savePracticeLesson(…, entryId)`; das Fenster gibt die Stunde zurück, die es geladen hat.
- **OP-02** (keine neuen Aufgaben für eine beendete Unterrichtszuordnung): erledigt. Rot `endedLessonGetsNoNewTasks`; Speichern und Vorbereiten lehnen eine Stunde nach dem Ende ab, „+ Stunde“ gibt es nur für eine laufende Einzelstunde.

## Abgleich mit den Leitlinien

Vorlage für den Prüfauftrag: `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md` (immer der ganze Code).


| Regel | Erfüllt durch | Nachweis |
|---|---|---|
| §4.6.1 Erst suchen, dann bauen | Liste des Probierstands wiederverwendet (`IdeaLessonTasks`, `IdeaTask`), vorhandenes `Sheet`, `NoteEditor`, `TextFormatting` erweitert statt neu | Commit „Teacher screen (test mode)…“ |
| §4.6.2 Datenpfade zuerst mit Test, eigener roter Commit | `b278257`, `e64518c`, Hinweis „nicht abgeschlossen“, Bereiche „Nur für mich“, Hausaufgaben-Nachricht, `93c444d` (Review), OP-01/OP-02; Gegenproben in den Commits | §3, §8, §9. Abweichung offen benannt: `practiceCorrectionCandidates`, `setNoteVisibility` (erster Stand) mit Test im selben Commit |
| §4.6.3 Auswirkung benennen | PR #29 nach Vorlage | PR-Beschreibung |
| §4.6.4 Regelprüfung grün | `check-rules.py` lokal und CI-Job „Project rules“; seit 18.12. auch offene Punkte und Berichtsform | CI |
| §4.6.5 Prüfschleife vor „fertig“ | betroffene UI-Fälle Handy und Tablet, Bilder angesehen, CI abgewartet; `tools/dev/check-all.sh` erst am 18.12. vor dem zweiten Review gelaufen (vorher nur seine Teile einzeln): Regeln, Bau, 11 Testprogramme, 12 UI-Fälle je Handy und Tablet grün | §5, §8 |
| Oberflächentest je neuer Funktion | `practice-lesson-flow`, `practice-private-note`, `dialogs-lesson-window`, `practice-tasks` angepasst | UiTest.cpp |
| Checkliste S1, S3, S4 | S1: Archiv behält Privates (§8); S3: Abschlüsse nur über `closeLesson`/`correct`/`choose`, Korrektur nach Zusammenlegung abgelehnt; S4: Hausaufgabe, PDF, Teilen, Gruppen, Altnotizen (§8) | Tests in §8 |
| §4.7 Fünf Fälle, Zeitpunkt, Gegner-Sicht | §4 dieses Berichts; Reparaturen mit Gegenproben (§8) | — |
| §4.7 Auftrag „ganzer Code“ | §7 | — |
| §4.7 Offene Punkte genannt | §9 | Regelprüfung |
