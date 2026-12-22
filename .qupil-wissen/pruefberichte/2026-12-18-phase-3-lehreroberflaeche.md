# Prüfbericht: Phase 3 – Lehrer-Oberfläche, Einzelunterricht (Testmodus)

Stand: 21.12.2026 (nach Review-Runde 13; Runden 1–13 in §8, §10, §12, §14, §16, §18, §20, §22, §24, §26, §28, §30, §32, Läufe zuletzt in §33), Branch `feature/phase-3-lehreroberflaeche`, PR #29 (Entwurf). Nur Testmodus (Schema 9);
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
| Funktionen der Seite | `DataServicePractice.cpp` | Karteninfo (an, Aufgabenführung, gekoppelt, „Übephase seit“, Konflikt, Pause vorbei, gespeichert aber nicht abgeschlossen), Verlauf mit Notiz, Zustandswechsel, Stunde eines Tages, Speichern des Stundenfensters (ein Batch, Abschluss danach), Vorbereitung (dran + Planung), Korrekturkandidaten, Korrektur, Konfliktfassungen, Auswahl, Sichtbarkeit einer Notiz. Die Wege für Aufgaben, Punkte, Stunden und die Sichtbarkeit prüfen, dass sie dem Schüler des Unterrichts gehören; die Wege für Notiz und Planung nehmen die ID, die das Fenster aus dem geöffneten Unterricht übergibt (Spalte „Foreign“ der Tabelle in `docs/tasks-model.md`). |
| Türsteher (Runde 6) | `gateAllows`, `sourceNowPrivate` | Jedes Speichern einer Notiz oder Planung: abgelehnt nur, wenn eine geschriebene Zeile gelöscht ist oder (Testmodus) inzwischen Privates bekam; sonst gewinnt die letzte Änderung (§18). |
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
vollständigen Diff `main...feature/phase-3-lehreroberflaeche` (Stand Runde 10: 70 Dateien, rund +13600/−750
Zeilen, ohne die erzeugten Übersetzungsdateien in `i18n/`), C++ wie QML wie Tests. Der aktuelle Prüfauftrag steht
in `.qupil-wissen/pruefauftraege/phase-3-runde-14.md`. Die Fragen unten sind nur zusätzliche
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

- OP-01 | Stand: erledigt | Nachweis: `hintOpensTheLessonThatIsOpen` (beide Reihenfolgen der Kennungen, zwei offene Stunden), `lessonWindowSavesIntoTheLessonItShowed`, `olderApiClosesTheLessonItNames`, UI `practice-lesson-flow`; Commits `423d596f`, `b83875e9`, `3c59606b`
- OP-02 | Stand: erledigt | Nachweis: `endedLessonGetsNoNewTasks`, `endedLessonIsReadOnly`, `linkedLessonEndedKeepsTheOtherOpen`, `endedLessonRefusesTheLastWays` (Konfliktwahl, „Aufgaben verwenden“, alte Schnittstelle), UI `practice-lesson-flow`; alle Schreibwege mit ihrer Prüfung in `docs/tasks-model.md`; Entscheidung A vom 18.12.2026; Commits `423d596f`, `3c59606b`, `7dffef12`
- OP-03 | Stand: erledigt | Nachweis: `finishedByMistakeCanBeTakenBack`, `finishedAfterTheLastLessonLocksWithTheNext`, UI `practice-lesson-flow`
- OP-04 | Stand: erledigt | Nachweis: ohne eigenen Test (Rolle eines Bedienelements, §4.6: keine Einzeltests für Bedienelemente), Commit `b83875e9`
- OP-05 | Stand: erledigt | Nachweis: UI `practice-private-note` (Speichern scheitert, die Karte bleibt an), Commit `b83875e9`
- OP-39 | Stand: erledigt | Nachweis: `catchUpOffersTheLastLessonBeforeTheEnd`, UI `practice-lesson-flow` („Stunde nachtragen“ auf der beendeten Karte, Endtag und Tag vor dem Beginn abgelehnt, Abschluss mit Notiz); Entscheidung des Nutzers vom 18.12.2026 (Variante A); Commits `7e48ffb9`, `6a888aa7`
- OP-53 | Stand: verschoben | Grund: nachgetragene Stunde nach Datum einsortieren, ohne neue Übephase; Entscheidung des Nutzers am 18.12.2026: erst diesen PR ohne neue Funktion reparieren und mergen, dann als eigener PR
- OP-54 | Stand: verschoben | Grund: bei einer Ablehnung durch die zentrale Prüfung bleibt das Fenster mit dem getippten Text offen („neu laden“); neue Funktion, Entscheidung des Nutzers am 19.12.2026: nach dem Merge als eigener PR
- OP-56 | Stand: verschoben | Grund: der Türsteher wertet bei einer Notiz mit schon vorhandener privater Stelle auch eine harmlose Änderung als „inzwischen privat“ (sichere Richtung); „Später“ nach Ausstiegsregel Y (Entscheidung des Nutzers am 19.12.2026), nach dem Merge
- OP-58 | Stand: verschoben | Grund: „Stunde daraus machen“ auf der Vorbereitungskarte (Variante C) ist eine neue Funktion; Entscheidung des Nutzers am 20.12.2026: direkt nach dem Merge als eigener PR, zuerst mit Bildern
- OP-59 | Stand: verschoben | Grund: eine weitere Stunde am selben Tag ist eine neue Funktion; Entscheidung des Nutzers am 20.12.2026: direkt nach dem Merge zusammen mit OP-58, zuerst mit Bildern; ihr Abschluss beginnt eine neue Übe-Runde
- OP-60 | Stand: verschoben | Grund: „dran“ über den Stundenabschluss (D-09) hängt daran, welche Stunde welche Markierungen zeigt; Entscheidung des Nutzers am 20.12.2026 (Variante B): im PR mit OP-58 und OP-59, zuerst Bilder
- OP-61 | Stand: verschoben | Grund: der Hinweis „nicht abgeschlossen“ bei einer Vorbereitung für heute gehört zur Frage, wann eine Vorbereitung zur Stunde wird; Entscheidung des Nutzers am 20.12.2026 (Variante B, mit dem Vorschlag beschlossen, W2 in denselben PR zu nehmen): im PR mit OP-58 und OP-59
- OP-64 | Stand: verschoben | Grund: Leitplanke B „Später“ (Entscheidung des Nutzers am 21.12.2026, Einordnung von ihm bestätigt), nur bei Ressourcenmangel; PR direkt nach dem Merge
- OP-65 | Stand: verschoben | Grund: Leitplanke B „Später“ (Entscheidung des Nutzers am 21.12.2026, Einordnung von ihm bestätigt), nur veraltete Anzeige
- OP-66 | Stand: verschoben | Grund: Leitplanke B „Später“ (Entscheidung des Nutzers am 21.12.2026, Einordnung von ihm bestätigt), Regel mit Gegentest im nächsten PR
- OP-67 | Stand: verschoben | Grund: Leitplanke B „Später“ (Entscheidung des Nutzers am 21.12.2026, Einordnung von ihm bestätigt), Restfenster von Millisekunden ohne Datenverlust
- OP-68 | Stand: verschoben | Grund: Leitplanke B „Später“ (Entscheidung des Nutzers am 21.12.2026, Einordnung von ihm bestätigt), nur ein Meldungstext
- OP-69 | Stand: verschoben | Grund: Leitplanke B „Später“ (Entscheidung des Nutzers am 21.12.2026, Einordnung von ihm bestätigt), nur Testaufräumen
- OP-70 | Stand: verschoben | Grund: Leitplanke B „Später“ (Entscheidung des Nutzers am 21.12.2026; beide Reviewer in Runde 15 ebenso): eine Regel mit Gegentest, dass `SyncController::setPassword` über `inWorker` läuft, und ein Nachweis der eigenen Sperre für `replaceWithLoadedFromHeldWork` (heute: ohne Sperre und neben einer zweiten abgelehnt, eine einzelne fremde Sperre ist nicht unterscheidbar); dazu ein Test des Ablehnungszweigs und der Reihenfolge von `joinDecided`. Kein heutiger Aufruf außerhalb der eigenen Sperre
- OP-71 | Stand: erledigt | Nachweis: Runde 15 (§36): ersetzt wird nur, was vollständig in eine neue Datenbank geladen ist (`FolderSync::loadInto`, `replaceWithLoadedFromHeldWork`); `replacingLoadsTheFolderFirst` (leerer, zu neuer, kaputter späterer Stapel), `heldWorkSwapsInTheLoadedData`
- OP-72 | Stand: verschoben | Grund: Leitplanke B „Später“ (Entscheidung des Nutzers am 21.12.2026; beide Reviewer in Runde 15 ebenso): scheitert die Abfrage, ob der Ordner besteht, wird „ersetzen“ zum Zusammenführen; nichts geht verloren, die Wahl wird aber übergangen
- OP-74 | Stand: verschoben | Grund: Leitplanke B „Später“ (Entscheidung des Nutzers am 21.12.2026): nur Schärfe der Sabotagefälle (die neuen Fälle der Runde 15 erwarten schon genaue Texte; offen bleibt, die älteren zu prüfen)
- OP-75 | Stand: verschoben | Grund: Leitplanke B „Später“ (Entscheidung des Nutzers am 21.12.2026; beide Reviewer in Runde 16 ebenso): nur Meldungen und ungespeicherte Eingaben; jede Änderung der offenen Daten während des Ladens (hier oder durch einen Abgleich) verhindert den Tausch seit Runde 16 (§38)
- OP-76 | Stand: verschoben | Grund: Leitplanke B „Später“ (Entscheidung des Nutzers am 21.12.2026): eine Übernahme während des Ladens lässt das Ersetzen scheitern, die Daten bleiben
- OP-77 | Stand: verschoben | Grund: Leitplanke B „Später“ (Entscheidung des Nutzers am 21.12.2026): Testmodus-Riegel in `replaceWith` nur als zweite Sicherung (heute unerreichbar, `setPassword` und `replaceByPeer` prüfen selbst), Test der Übergabe der Gerätekennung
- OP-79 | Stand: verschoben | Grund: Leitplanke B „Später“ (Entscheidung des Nutzers am 21.12.2026; beide Reviewer in Runde 16 für diesen Rest ebenso): WLAN-Ersetzen – Meldungen je Grund, andere Geräte mit alten Daten führen zurück zusammen, Testlücken. Der Teil „Entscheidung während des Ladens geändert“ war ein Blocker und ist erledigt (§38)
- OP-80 | Stand: verschoben | Grund: Leitplanke B „Später“ (Entscheidung des Nutzers am 21.12.2026): beide Reviewer in Runde 17 stufen es ebenso ein. Berichtigt nach Runde 17 (DeepSeek): beim Ausschalten des WLANs und beim erneuten Koppeln während des Ladens kann der Tausch noch gelingen – ausgeführt wird dann das zuvor ausdrücklich gewählte Ersetzen mit vollständig geladenen Daten, die bisherigen liegen in der geprüften Sicherung. Die übrigen Fälle führen zu einem abgelehnten Tausch, einer ungenauen Meldung oder einer gelöschten Beitrittsfrage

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

Abgelöst durch §13 (Läufe nach Runde 3). Damals: `check-all.sh` grün, CI auf `3a18e94e` grün bis auf den
Android-Bau des Push-Laufs (Paketserver antwortete „429 Too Many Requests“; derselbe Bau im PR-Lauf grün).

## 12. Prüfrunde 3 (drei Reviews auf `3a18e94e`) und Reparatur

Ein Review fand keinen Blocker, zwei fanden zusammen sieben; alle trafen zu. Dazu kamen drei Funde meiner eigenen
Durchsicht und einer beim Reparieren. Deine Entscheidung A (18.12.2026, beendeter Unterricht) steht in
`projekt-entscheidungen.md`. Rot zuerst `401f1697` (neun Fälle rot, jeweils aus dem erwarteten Grund), grün
`3c59606b`, Oberfläche `456b4fa4`.

| Befund | Behebung | Nachweis |
|---|---|---|
| Offenes Stundenfenster nimmt eine Pause eines anderen Geräts zurück | Das Fenster schickt, was es geladen hat; nur eigene Änderungen werden geschrieben (Zustand, Häkchen, Titel, Punkte) | `staleWindowKeepsWhatChangedElsewhere`, UI `practice-lesson-flow` |
| (eigene Durchsicht) „Aufgabe ändern“ löscht Punkte, die ein anderes Gerät angelegt hat | Gleiches Prinzip; gelöscht wird nur, was das Fenster geladen und entfernt hat | `taskSheetKeepsWhatChangedElsewhere`, UI `practice-lesson-flow` |
| OP-02: über eine beendete Zuordnung neben einer laufenden mit derselben Karte | Die angesprochene Zuordnung zählt (`practiceWritable`), das Modell prüft die Karte (`stillHasLesson`) | `linkedLessonEndedKeepsTheOtherOpen` |
| OP-02: Korrektur, neue Punkte, Zustände, Vorbereitung nach dem Ende | Entscheidung A: Akte; für eine Stunde vor dem Ende nur Häkchen, „geschafft“, Notiz, Abschluss | `endedLessonIsReadOnly`, UI `practice-lesson-flow` |
| (beim Reparieren) Abschluss einer Stunde vor dem Ende erzeugte keinen Abschluss; ein später geplantes Ende ließ den Schüler schon heute weg | Abschlüsse zählen die Schüler am Tag der Stunde | `endedLessonIsReadOnly`, `endedLessonGetsNoNewTasks` |
| „Nur für mich“ bei zwei Schülern im Einzelunterricht: nur eine Kopie privat (S4) | Schalter nur bei genau einem Schüler; Speichern verweigert bei mehreren Kopien | `onlyForMeNeedsASingleCopy`, UI `practice-private-note` |
| Privater Planungsblock mit eigenem „%%“ wird teilweise öffentlich (S4) | Jede Stelle wird privat markiert, nicht nur davor und dahinter | `privateBlockWithItsOwnMarksStaysPrivate` |
| Alter Weg „Bearbeiten“ im Planungsabschluss speichert den privaten Block offen (S4) | Im Testmodus als private Stelle (`markedPrivate`) | UI `practice-private-note` |
| (eigene Durchsicht) Notiz „Nur für mich“ → Planung → Notiz wird öffentlich (S4) | Die Planung aus einer privaten Notiz bleibt privat | UI `practice-private-note` |
| (eigene Durchsicht) Vorschau der letzten Notiz im Stundenplan zeigt Privates (S4) | Vorschau ohne private Notizen und Stellen | `lessonPreviewLeavesOutWhatIsOnlyForMe` |
| Regelprüfung: `x`, Test nur im Kommentar, alter Bericht, Prosa-Abgleich, doppelte Schlüssel, flacher Klon, Klassenname im Kommentar | Jeder Verweis muss prüfbar sein, Tests als Definition, nur Berichte ab 18.12., Abgleich braucht einen Beleg, flacher Klon nur mit Schalter, CI streng mit Ausnahmezeile `No-test:` | `tools/dev/test_check_rules.py`: 30 Gegentests; die Prüfung aus Runde 2 ließ 11 davon durch |
| Bericht: „CI abgewartet“ zu früh, S4 als erledigt trotz offenem Weg, Archivtest als Löschtest, Sabotage nur behauptet | Bericht korrigiert; Archivtest löscht jetzt wirklich; Sabotage als Werkzeug mit Fallliste und Ergebnis im Repository | `privateNotesAreKeptInTheArchive`, `tools/dev/sabotage.py`, `tools/dev/sabotage-phase-3.json` |

Gleich mitgenommen: Kennung auch für die alte Test-Schnittstelle (`olderApiClosesTheLessonItNames`); abgelehnte
Aufgabe oder Vorbereitung hinterlässt keine leere Karte (`refusedSaveLeavesNoCard`); Löschen nur von Aufgaben
dieses Unterrichts (vorher jede Kennung); Meldung, wenn „Notiz aus Planung“ oder „Aufgabe ändern“ scheitert;
Tests für die Löschsperre in der Oberfläche und für „Unterricht speichern scheitert“ (OP-05); B1-Randfall
(`finishedAfterTheLastLessonLocksWithTheNext`, war schon richtig).

**Datum im Stundenfenster:** Statt es fest zu sperren (Runde 2), öffnet ein anderer Tag die Stunde dieses Tages
im selben Fenster – nur, solange noch nichts geändert ist (sonst eine Meldung); nach dem Ende gibt es keinen
Tag mehr. So lässt sich eine vergessene Stunde wieder eintragen, ohne dass Notiz und Aufgaben auseinanderlaufen.

**Ehrlich vermerkt:**
- Ein beendeter Unterricht ohne gespeicherte Stunde lässt sich heute nicht nachtragen: Das Stundenfenster
  öffnet sich dort nur über den Hinweis einer gespeicherten Stunde (oder nach kurzem Zurücknehmen des Endes).
  Ein Knopf „Stunde nachtragen“ wäre neue Oberfläche und braucht vorher ein Bild (OP-39, Frage an den Nutzer).
- Der alte Aufgabenweg (Schema 8) kennt das Ende nicht; er arbeitet mit den echten Daten und bleibt bis
  Phase 6 unverändert (OP-38).
- Zwei der neuen Datentests waren vor dem Code schon grün, weil das Verhalten stimmte; sie bestätigen nur.
- Doppelte Schutzschichten (Seite und Modell) fängt eine einzelne Sabotage nicht; dafür stehen in der
  Fallliste Fälle, die beide Schichten zusammen zurückdrehen.

**Fünf Fälle, Zeitpunkt, Gegner-Sicht:** mehrere Einträge (zwei Zuordnungen einer Karte, zwei Kopien einer
Notiz, zwei Stunden an einem Tag); andere Daten (fremde Aufgabe beim Löschen, fremde Fälligkeit beim
Vorbereiten); Abbruch (Karte erst im Batch); jeder Zustand (laufend, Ende in der Zukunft, am Endtag, danach;
Aufgabe vom anderen Gerät pausiert, abgehakt, umbenannt, um Punkte ergänzt). Zeitpunkt: vor, während und nach
dem offenen Fenster; vor und nach dem Ende. Gegner-Sicht: jeder Weg zur selben Funktion – Aufgabenkarte, Fenster,
Modell, alte Schnittstelle, verbundene Zuordnung; für „Nur für mich“ Notiz, Kopie, Planung (beide Richtungen),
alter Aufgabeneditor, Vorschau, Tagesübersicht, PDF, Hausaufgabe.

## 13. Läufe nach Runde 3

- `tools/dev/check-all.sh` am 18.12.2026 auf diesem Stand (lokal Qt 6.4): Regelprüfung streng ok, ihre
  Gegentests 30 von 30, Bau ok, alle Testprogramme ohne Oberfläche grün (`tst_practice_history` 52 Fälle,
  `tst_practice` 62, `tst_tasks` 18, `tst_testmode` 7, `tst_notes` 35 …), UI-Fälle `practice-tasks`,
  `practice-lesson-flow`, `practice-private-note`, `plan-save`, `plan-tasks`, `plan-tasks-edit`,
  `plan-from-note-lines`, `plan-finish-lines`, `note-share`, `idea-demo` und die Tastaturfälle `dialogs-*` je
  Handy (390×844) und Tablet (1280×800) grün; Bilder des Stundenfensters, des Vorbereitens und des
  Planungsabschlusses angesehen.
- Zwei Läufe fanden Fehler in meinen neuen Testschritten, nicht in der App: Eine Meldung lag noch über dem
  nächsten Knopf (ein Schritt wartet jetzt, bis sie verschwunden ist).
- Sabotage: 55 von 55 Fällen erkannt (38 Datenseite, 17 Oberfläche), Ergebnis in
  `.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt`, wiederholbar mit `tools/dev/sabotage.py`.
- CI (Qt 6.8.3) auf dem letzten Commit: beim Schreiben gestartet. Das Ergebnis, getrennt nach Push- und PR-Lauf,
  steht an PR #29 und im Prüfauftrag; „abgewartet“ gilt erst, wenn dort alles fertig ist.

## 14. Prüfrunde 4 (drei Reviews auf `05047271`), „Stunde nachtragen“ und Reparatur

Ein Review fand keinen Blocker, zwei fanden zusammen sieben; alle trafen zu, ich habe jeden im Code nachgeprüft.
Die meisten gehen auf meine Durchsicht in Runde 3: Ich hatte die Wege nach einer Liste im Kopf geprüft. Dagegen
steht jetzt die Tabelle der Schreibwege (unten). Vorher hast du „Stunde nachtragen“ entschieden (Variante A,
`projekt-entscheidungen.md`): rot `7e48ffb9`, grün `6a888aa7`. Runde 4: rot `2bcbd431` (sieben Datentests rot,
jeweils aus dem erwarteten Grund; UI rot am ersten neuen Schritt), grün `7dffef12`; beim Schreiben der Tabelle ein
eigener Fund, rot `109e86a6`, grün `7fb0ca1b`.

| Befund | Behebung | Nachweis |
|---|---|---|
| Private Notiz → Planung → „als Aufgaben übernehmen“ macht den Text zur öffentlichen Aufgabe (S4) | Im Datenweg: nichts „Nur für mich“ wird Titel oder Punkt einer Aufgabe; ein Block mit privatem Teil geht ganz in die private Notiz, sein öffentlicher Teil darf Aufgabe werden. Der Planungsabschluss sperrt solche Blöcke von Anfang an | `privatePlanNeverBecomesATask` |
| „Neue Notiz daraus“ einer privaten Notiz in einem Unterricht, der inzwischen Gruppe ist: Kopie öffentlich (S4) | `keepNotePrivate`: Schalter, wo erlaubt, sonst der ganze Text als private Stelle in jeder Kopie; auch wenn der Schalter scheitert | `privateNoteStaysPrivateWhereTheSwitchCannot`, UI `practice-private-note` |
| Private Notiz wird auf einem anderen Gerät gelöscht, während „Planen“ offen ist: Planung öffentlich (S4) | Das Fenster merkt sich beim Öffnen, dass die Quelle privat war | UI `practice-private-note` |
| Anderes Gerät löscht Punkt oder Aufgabe: das ganze Speichern scheitert | Was anderswo gelöscht wurde, bleibt gelöscht, der Rest wird gespeichert; fremde Kennungen werden weiter abgelehnt; eine anderswo gelöschte Aufgabe holt das Blatt nicht zurück (mit Meldung) | `deletedElsewhereIsSkipped` |
| Anderes Gerät sortiert Punkte um, „Aufgabe ändern“ setzt die alte Reihenfolge zurück | Reihenfolge nur, wenn das Blatt selbst umsortiert hat | `taskSheetKeepsAnOrderChangedElsewhere` |
| Nachgetragene Gruppenstunde zählt einen Schüler, der erst später eintrat (S1/S3) | `studentsOf` zählt auch `start_date`; Fenster, Vorbereiten und alte Schnittstelle lehnen einen Tag vor dem Beginn ab, das Datumsfeld sagt es | `closingCountsOnlyWhoHadTheLesson`, UI `practice-lesson-flow` |
| Akte (Entscheidung A): Konfliktwahl, „Aufgaben verwenden“, alte Abschluss-Schnittstelle über eine beendete Zuordnung | Alle drei lehnen ab; das Modell wählt nur bei einer laufenden Zuordnung; die beendete Karte zeigt den Konflikt ohne „Auswählen“. Über eine laufende Zuordnung derselben Karte geht alles | `endedLessonRefusesTheLastWays`, UI `practice-lesson-flow` |
| „Verschieben“ prüft nicht, wessen Aufgabe es ist (Gruppenkarte) | Nur Aufgaben des Schülers der Zuordnung | `movingTakesOnlyTheStudentsOwnTask` |
| (eigener Fund beim Schreiben der Tabelle) `keepNotePrivate` hätte auch die Notiz eines anderen Schülers privat markiert | Nur Notizen des Schülers der Zuordnung | `privateNoteStaysPrivateWhereTheSwitchCannot` |
| Regelprüfung: Beleg in anderer Spalte, Abschnitte in HTML-Kommentaren, `--strict` ohne Basis, Klassenname im Text, `TextTouch` im Kommentar, auskommentierte Version | Alle sechs geschlossen; dazu die Tabelle der Schreibwege | `tools/dev/test_check_rules.py`: 42 Gegentests; die Prüfung von `05047271` lässt 10 davon durch |
| Sabotage: UI-Fall zählt jeden Fehler; Ergebnis nicht vom Werkzeug; Commit nicht gebunden; Wiederherstellungs-Bau ohne Folgen | Jeder UI-Fall nennt seinen Schritt, ein anderer Fehlerschritt ist „WRONG STEP“; sauberes Repository, das Werkzeug baut den Commit selbst und schreibt die Datei selbst; ein gescheiterter Bau lässt den Lauf scheitern | `tools/dev/test_sabotage.py`: 8 Gegentests |

**Absicherung statt Kopfarbeit: die Tabelle der Schreibwege.** In `docs/tasks-model.md` steht jetzt jede
schreibende Funktion von `DataServicePractice.cpp` und jede öffentliche schreibende Funktion von `Practice` (39,
dazu `planToTasks`) mit jeder Schutzprüfung: beendeter Unterricht, Beginn, fremde Daten, geladene Werte, „Nur für
mich“ – jeweils `yes …`, `no – Grund` oder `n/a – Grund` – und einem Test. Die Regelprüfung schlägt fehl, wenn eine
Funktion fehlt, eine Angabe keinen Grund hat oder kein Test genannt ist (Leitlinien §4.7 ergänzt). Sie prüft die
Form, nicht ob die Angabe stimmt; das bleibt beim Reviewer. Beim Ausfüllen fiel der Fund in `keepNotePrivate` auf.

**Ehrlich vermerkt:**
- Zwei ältere Tests (`joiningTwoCardsIsNoLesson`, `noCorrectionRightAfterAJoin`) hatten eine Stunde am Tag vor
  dem Beginn der neuen Zuordnung. Mit der neuen Regel zählt sie dort nicht mehr; ich habe in beiden den Beginn
  auf den Tag dieser Stunde gelegt. Was sie prüfen, bleibt gleich.
- Dass der Planungsabschluss private Blöcke von Anfang an sperrt, ist nur für gekoppelte Schüler sichtbar; im
  Testmodus gibt es keine Kopplung, deshalb hat es keinen UI-Schritt. Der Datenweg (`planToTasks`) prüft es
  unabhängig davon.
- Die Modellfunktionen ohne eigene Prüfung (z. B. `Practice::setTaskTitle`) erreicht nur der Bildschirm; das steht
  so in der Tabelle. Ruft sie später ein anderer Weg auf, muss dessen Zeile die Prüfung nennen.
- Der alte Aufgabenweg (Schema 8) bleibt bis Phase 6 unverändert (OP-38).
- Die neue Schrittprüfung des Sabotage-Werkzeugs hat sechs UI-Ergebnisse als „WRONG STEP“ gemeldet. Vier Mal
  stand bei mir der falsche erwartete Schritt (der schützende Schritt kam früher), einmal war die Mutation zu
  breit. Zwei Mal war es eine echte Lücke im Test: `practice-private-note` allein tippte das „Weitere Aktionen“
  einer Notiz statt das des Schülers und hatte ohne `practice-lesson-flow` davor keine Aufgabe des neuen Modells.
  Damit waren zwei „caught“ aus Runde 3 (Löschsperre, OP-05) **kein Beleg** – genau das hatte ein Reviewer
  vermutet. Beides ist behoben (`ff086d66`): eigene Auswahl „first:“ für den Knopf des Schülers, die Aufgabe legt
  der Fall selbst an; der Fall läuft jetzt auch allein grün.

**Fünf Fälle, Zeitpunkt, Gegner-Sicht:** mehrere Einträge (zwei Schüler einer Gruppenkarte, zwei Zuordnungen einer
Karte, zwei Kopien einer Notiz, zwei Fassungen einer Stunde); andere Daten (fremde Aufgabe beim Verschieben, fremde
gelöschte Aufgabe im Fenster, fremde Notiz bei `keepNotePrivate`); Abbruch (gelöschte Aufgabe im Blatt mit Meldung);
jeder Zustand (vor dem Beginn, am Beginn, vor dem Ende, am Endtag, danach; Punkt und Aufgabe anderswo gelöscht oder
umsortiert). Zeitpunkt: Löschen auf einem anderen Gerät, während Fenster, Blatt oder „Planen“ offen sind;
Eintritt nach der nachgetragenen Stunde. Gegner-Sicht: jeder Weg zur Konfliktwahl (Karte, Bildschirmfunktion,
Modell), zum Abschluss (Fenster, alte Schnittstelle, Modell), zu „Nur für mich“ (Kopie, Planung in beide
Richtungen, Planung zu Aufgaben, Aufgabeneditor).

## 15. Läufe nach Runde 4

- `tools/dev/check-all.sh` am 18.12.2026 auf `ff086d66` (lokal Qt 6.4): Regelprüfung streng ok, ihre Gegentests 42
  von 42, die des Sabotage-Werkzeugs 8 von 8, Bau ok, alle 13 CTest-Programme grün (`tst_practice_history` 60
  Fälle, `tst_practice` 62, `tst_tasks` 18, `tst_notes` 35, `tst_testmode` 7 …), UI-Fälle `practice-tasks`,
  `practice-lesson-flow`, `practice-private-note`, `plan-save`, `plan-tasks`, `plan-tasks-edit`,
  `plan-from-note-lines`, `plan-finish-lines`, `note-share`, `idea-demo` und die Tastaturfälle `dialogs-*` je
  Handy (390×844) und Tablet (1280×800) grün; Bilder der Aufgabenkarte, des Verlaufs und des Stundenfensters
  angesehen. `practice-private-note` läuft jetzt auch allein grün.
- Sabotage auf `ff086d66` mit dem verbesserten Werkzeug: **78 von 78 erkannt, jede UI-Sabotage an ihrem benannten
  Schritt**, Wiederherstellungs-Bau ok. Die Datei `.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt` ist
  die unveränderte Ausgabe des Werkzeugs (sie ersetzt die handgeschriebene Fassung aus Runde 3); 55 Datenfälle, 23
  UI-Fälle. Der Lauf davor auf `27eb7343` meldete 71 von 77 und sechs „WRONG STEP“ (§14).
- Mehrere Läufe fanden Fehler in meinen neuen Testschritten, nicht in der App: Meldungen über dem nächsten Knopf
  (Schritte warten jetzt), eine Konfliktfassung, die sich nicht löschen ließ (jetzt über die Auswahl aufgelöst).
- CI (Qt 6.8.3) auf dem letzten Commit: beim Schreiben gestartet; das Ergebnis, getrennt nach Push- und PR-Lauf,
  steht an PR #29 und im Prüfauftrag. „Abgewartet“ gilt erst, wenn dort alles fertig ist.
- Eine Beobachtung als Frage (keine Änderung): Eine nachgetragene Stunde steht im Verlauf oben und setzt „Übephase
  seit“ auf ihren Tag, weil Verlauf und Runden der Reihenfolge der Abschlüsse folgen, nicht dem Datum der Stunde.
  Das war schon mit der Datumswahl aus Runde 3 so. Der Nutzer hat am 18.12.2026 entschieden: Variante B (nach
  Datum, keine neue Übephase) kommt nach dem Merge als eigener PR; dieser PR bekommt bis dahin keine neue Funktion
  mehr (OP-53).

## 16. Prüfrunde 5 (zwei Reviews auf `f569a03d`) und Reparatur

Ein Review fand fünf Blocker, das andere einen. Zwei davon steckten in meinem Code aus Runde 4 (der Planungsabschluss
verlor private Blöcke; `keepNotePrivate` überschrieb unterschiedliche Kopien), einer war älter (Pausenende bei der
Konfliktwahl), drei betrafen offene Fenster bei geändertem Datenstand. Auf deine Entscheidung (18.12.2026) bleiben
S1–S5 Blocker, auch wenn ein Fall heute nur mit zwei Geräten erreichbar ist; dieser PR bekommt keine neue Funktion
mehr, nur Reparaturen (OP-53 verschoben). Rot `ed451263`, grün `f8584b08`.

| Befund | Behebung | Nachweis |
|---|---|---|
| Konfliktwahl verliert das Pausenende der gewählten Fassung (S1) | Das Ende kommt aus dem internen Stand der gewählten Fassung | `choosingAPausedVersionKeepsItsEnd` |
| Altes Notizfenster schaltet „Nur für mich“ wieder aus (S4) | Ausschalten wird nur geschrieben, wenn es im Fenster geschah; ein privat geladenes Fenster hält die Notiz privat (berichtigt in Runde 6: das ist „letzte Änderung gewinnt“ in der sicheren Richtung) | UI `practice-private-note` |
| Geöffnetes Teilen-Menü teilt eine inzwischen private oder gelöschte Notiz (S4) | Geteilt wird die Notiz, wie sie jetzt ist (`shareableHomework`) | `sharingReadsTheNoteAsItIsNow`, UI `practice-private-note` |
| `keepNotePrivate` schreibt den Text einer Kopie in alle (S1) | Jede Kopie behält ihren Text, als Bereich markiert, in einem Batch | `keepingPrivateKeepsEachCopysText` |
| „Planen“ aus einer Notiz, die erst privat gestellt und dann gelöscht wird (S4) | Ist die Quelle weg, wird die Planung privat | UI `practice-private-note` |
| Planungsabschluss als Notiz verliert private Blöcke (S1, aus Runde 4) | Gesperrte Blöcke gehen nur beim gekoppelten Weg beiseite; als Notiz behalten sie ihre Bereiche | UI `practice-private-note` |
| (Später) Vorbereiten scheitert an einer anderswo gelöschten Aufgabe | Wird ausgelassen, der Rest gespeichert | `preparationSkipsATaskDeletedElsewhere` |
| (Später) `lastLessonBeforeEnd` bei geplantem Ende | Nur für einen beendeten Unterricht | `catchUpNeedsAnEndedLesson` |
| (Später) `planToTasks` mit veraltetem Plan | Der geladene Stand wird mitgegeben und verglichen | `planToTasksRefusesAPlanChangedMeanwhile` |
| (Später) Tagesübersicht liest alle Notizen; eine ganz private Notiz verdrängt eine öffentliche | Seitenweise lesen; eine leere Notiz zählt nicht (nur Testmodus) | `dayOverviewShowsTheNewestPublicNote` |
| (Später) „Stunde nachtragen“ bei Gruppen | Nur bei Einzelunterricht | UI `practice-private-note` |
| (Später) gesperrter, nicht angehakter Block verliert beim Zurückstellen das Schloss (gekoppelt) | Er bleibt in der Folgeplanung privat markiert | ohne eigenen Test: nur gekoppelt erreichbar, im Testmodus gibt es keine Kopplung |
| (Später) Werkzeuge: `--strict` ohne Basis, Namen in Texten, Datensabotage ohne erwartete Stelle | Aufruffehler; Strings zählen nicht; jeder Datenfall nennt seine erwartete Stelle (`expect`) | `tools/dev/test_check_rules.py`, `tools/dev/test_sabotage.py` |
| (Später) Tabellenzeilen, die nicht stimmten (`setTaskPrivate`, `recordFeedback`, `planToTasks`, `linkLessons`, `moveStudent`) | Korrigiert | `docs/tasks-model.md` |

**Ehrlich vermerkt:** Bei „Notiz wurde anderswo privat“ (unten) geht der im alten Fenster getippte Text verloren:
Gespeichert wird nichts, eine Meldung sagt, dass die Notiz neu zu öffnen ist. Das ist sicher, aber nicht bequem.

## Vorprüfung durch einen frischen Agenten

Neu ab dieser Runde (deine Entscheidung vom 18.12.2026, Leitlinien §4.7): Bevor der Prüfauftrag rausgeht, prüft
ein frisch gestarteter Agent den neuen Code, der ihn weder geschrieben noch begleitet hat. Er ist dasselbe Modell
wie ich, deshalb bleiben ChatGPT und DeepSeek die eigentliche Prüfung. Zwei Durchgänge:

**Durchgang 1 (ganzer Diff, auf `eb6860f7`): 4 Blocker, 5 Befunde „Später“.**

| Befund | Was daraus wurde | Nachweis |
|---|---|---|
| Planungsvorschau im Stundenplan zeigt „Nur für mich“ (S4) | Repariert: die Punkte ohne private Teile | `planPreviewLeavesOutWhatIsOnlyForMe` |
| Altes Fenster macht eine anderswo neu markierte Stelle wieder öffentlich: Notizfenster, Planung als Notiz, „Planen“ aus Notiz, alter Aufgabeneditor (S4) | Repariert mit einer Regel `changedToPrivate` (nur Testmodus): Notizfenster und Planung als Notiz lehnen ab und sagen es, „Planen“ macht die Planung privat, der alte Aufgabeneditor lehnt ab | `oldTextDoesNotUndoAPrivateRange`, `planToNoteRefusesAPlanMadePrivateMeanwhile`, UI `practice-private-note` |
| Echte Daten: „Als Aufgaben übernehmen“ tat nach einer fremden Änderung still nichts (meine Runde-5-Prüfung) | Repariert: bei echten Daten wie vorher; bei Ablehnung eine Meldung | `realDataPlanChangedElsewhereStillBecomesTasks` |
| Leitlinie sagt „Regelprüfung scheitert ohne Abschnitt“, die Prüfung war aber aus | Mit diesem Bericht eingeschaltet; verlangt auch die Zahl der Befunde | `tools/dev/test_check_rules.py` |
| (Später) Pausenende, wenn beide Fassungen pausieren | Repariert | `choosingAVersionTakesItsPauseEndAlone` |
| (Später) Tagesübersicht und Vorschau ändern echte Daten leicht | Leere Notizen werden nur im Testmodus übersprungen | `dayOverviewShowsTheNewestPublicNote` |
| (Später) Löschen einer fremden Aufgabe auf der Gruppenkarte ohne Gegenprobe | Gegenprobe ergänzt (war schon richtig) | `movingTakesOnlyTheStudentsOwnTask` |
| (Später) UI-Schritt kann leer bestehen; keine Gegenprobe „öffentlich wird geteilt“ | Prüft jetzt, dass Menü und Eintrag da sind, und teilt eine öffentliche Notiz | UI `practice-private-note` |
| (Später) Datensabotagen ohne erwartete Stelle | Jeder Datenfall nennt seine erwartete Stelle | `tools/dev/test_sabotage.py` |

**Durchgang 2 (die neuen Reparaturen, auf `d2f4f0b7`): 3 Blocker, 7 Befunde „Später“.**

| Befund | Was daraus wurde | Nachweis |
|---|---|---|
| „Vor dem Speichern noch bearbeiten“ verglich den Plan von jetzt mit sich selbst (S1/S4) | Repariert: der Planungsabschluss gibt den geladenen Stand an die Editoren weiter | UI `practice-private-note` |
| Alter Aufgabeneditor schreibt Notiz und Plan ohne Vergleich (S4) | Repariert: prüft vor jedem Schreiben. Nur bei gekoppelten Schülern erreichbar; die gibt es im Testmodus nicht, echte Daten haben keine Bereiche – deshalb ohne eigenen Test | Commit `7fc173cf` |
| Alter Aufgabeneditor (Planmodus) verliert Blöcke mit privatem Bereich (S1, Ursache Runde 5) | Repariert: solche Blöcke bleiben erhalten. Erreichbarkeit wie oben, ohne eigenen Test | Commit `7fc173cf` |
| (Später) Konfliktwahl überschreibt eine offene Pause, die nach den Abschlüssen gesetzt wurde (meine Reparatur aus Durchgang 1) | Repariert | `choosingAVersionKeepsAPauseSetAfterwards` |
| (Später) Meldung nennt einen falschen Grund | Allgemeiner: „anderswo geändert oder abgeschlossen“ | Commit `7fc173cf` |
| (Später) Neue QML-Wege ohne Test | Für den erreichbaren Weg ein UI-Schritt und ein Sabotagefall; die nur gekoppelt erreichbaren sind oben benannt | UI `practice-private-note` |
| (Später) UI-Prüfung kann leer bestehen | Erwartet jetzt die Planung | UI `practice-private-note` |
| (Später) Tabellenzeilen passten nicht mehr | Korrigiert | `docs/tasks-model.md` |
| (Später) Abgelehntes Speichern verwirft die Eingabe | Bewusst so gelassen und hier benannt (sicher, aber nicht bequem) | nicht anwendbar |
| (Später) Tagesübersicht: Reihenfolge bei gleichem Datum | `id` als zweite Sortierung, nötig für das seitenweise Lesen; vorher war die Reihenfolge undefiniert | `dayOverviewShowsTheNewestPublicNote` |

Befunde zusammen: 7 Blocker, 12 „Später“, alle bearbeitet. Einen dritten Durchgang habe ich nicht gemacht: Die
Reparaturen aus Durchgang 2 sind klein und durch Tests, Sabotage und die Reviewer gedeckt. Doppelte Absicherung,
deshalb ohne einzelnen Sabotagefall: `changedToPrivate` fragt zuerst nach dem Testmodus, und ohne Bereiche findet
`NoteFormat::hasPrivate` ohnehin nichts.

**Vor Runde 7 (ganzer Diff, auf `8ff239cd`): 2 Blocker, 5 Befunde „Später“.**

| Befund | Was daraus wurde | Nachweis |
|---|---|---|
| „Für alle“ wird immer abgelehnt, wenn eine andere Kopie eigenen privaten Text hat, mit falscher Meldung; „Planen“ aus einer Notiz lehnt dabei stumm ab | Anders gelöst als vorgeschlagen: Die Ablehnung bleibt, weil „für alle“ den privaten Text der anderen Kopie überschreiben würde (S1). Neu: `gateRefusal` nennt den Grund, die Fenster sagen „Kopie bei einem anderen Schüler … nur für diesen Schüler speichern“, „Planen“ meldet es | `gateNamesItsReason` |
| Prüfung des alten Aufgabeneditors vor dem Schreiben ohne Test und Sabotage (S4) | UI-Schritt und Sabotagefall nachgetragen | UI `practice-private-note` |
| (Später) Wiederhergestellter Entwurf gilt als „geladen“ beim Wiederherstellen; heute ohne Wirkung | OP-55, Phase 6 | `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| (Später) Konfliktwahl: ein alter Abschluss ohne Pausenende öffnete die Pause | Repariert: fehlende Angabe sagt nichts, nur `""` ist eine offene Pause | `choosingAnOldClosingWithoutEndKeepsTheEnd` |
| (Später) Die Türsteher-Regel lässt sich austricksen | Verlangt jetzt `if (!gateAllows(` vor dem ersten Schreiben; `Data.update/create/remove` auf Notiz oder Planung in QML schlägt an (3 Gegentests). Ob das letzte QML-Argument wirklich der geladene Text ist, prüft die Regel nicht (das wäre Raten); dafür hat jedes Fenster einen Sabotagefall, der den Text von jetzt übergibt | `tools/dev/test_check_rules.py` |
| (Später) Noch ein „du“ („Wähle, welche Fassung gilt“) | Auf „Sie“ | `tools/i18n/catalog.py` |
| (Später) Doku sagte, gelöschte Kopien würden abgelehnt | Berichtigt: eine gelöschte Kopie wird nicht geschrieben; abgelehnt wird die gelöschte Zeile selbst. Unbenutzte Variable in `PlanFinish` entfernt | `docs/tasks-model.md` |

**Vor Runde 8 (ganzer Diff, auf `47cb433f`): 0 Blocker, 3 Befunde „Später“.**

| Befund | Was daraus wurde | Nachweis |
|---|---|---|
| Die Gegenprobe „ein privat geladenes Fenster darf speichern“ prüfte nichts (geladener gleich gespeicherter Text) | Gegenprobe mit einer Änderung anderswo dazwischen; ein Sabotagefall nimmt `!loadedPrivate` heraus | `gateKnowsANoteSwitchedPrivate` |
| Sabotagefälle und UI-Schritt der Runde 7 waren noch nicht committet, Läufe fehlten | Committet; voller Lauf in §21 | `tools/dev/sabotage-phase-3.json` |
| Die Regelprüfung lässt den jetzt gelesenen Text als „geladen“ und ein `return true` nach dem Türsteher durch | Beides schlägt jetzt an, in C++ und QML (3 Gegentests) | `tools/dev/test_check_rules.py` |

**Vor Runde 9 (ganzer Diff, auf `31094bf3`): 0 Blocker, 3 Befunde „Später“.**

| Befund | Was daraus wurde | Nachweis |
|---|---|---|
| Kopf des Verlaufs mit eigener Höhe (32 px) und 4 px Einzug; der Pfeil fluchtete nicht mehr mit den Zeilen darunter | Höhe wie auf `main` (`Theme.touchTarget`), kein Einzug; Bilder angesehen | UI `practice-tasks`, Bilder `practice-history-*` |
| Der UI-Schritt „Fokus bleibt nach der Leertaste“ setzte den Fokus selbst; „alle privat: leer“ wurde nicht geprüft | Prüft nur noch, ob der Fokus geblieben ist; zweiter Schüler mit nur privaten Notizen | UI `practice-tasks`, `lessonPreviewLooksPastTwentyPrivateNotes` |
| Die Regelprüfung übersah `this->finishPlan(…)` und eine vorher gelesene Zeile als „geladen“ | `this->` zählt; der Türsteher muss den eigenen Parameter für den geladenen Text bekommen (2 Gegentests) | `tools/dev/test_check_rules.py` |

**Vor Runde 10 (ganzer Diff, auf `013642c1`): 0 Blocker, 7 Befunde „Später“.**

| Befund | Was daraus wurde | Nachweis |
|---|---|---|
| Fokusrahmen und gewählte Fassung sahen im hellen Design gleich aus | Gewählt = weiche Akzentfläche, Fokus = Rahmen | Bild `practice-conflict-focus` |
| Der Screenreader las nur „Fassung 1 · Datum“ | Beschreibung mit dem Inhalt der Fassung | `qml/pages/StudentDetail.qml` |
| Fokus per `forceActiveFocus`, Enter ungeprüft | Echter Tab auf Fassung 2, Enter wählt sie | UI `practice-lesson-flow` |
| Konzept: „+ Stunde immer leer“ gegen das Weiterarbeiten an einer gespeicherten Stunde (D-06, D-10) | Rückfrage an den Nutzer; entschieden 20.12.2026: bleibt so, „leer“ heißt ohne Vorbereitung (D-17, OP-58, `.qupil-wissen/projekt-entscheidungen.md`) | `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| Konzept: Ziel von „Stunde daraus machen“ bei schon abgeschlossener Stunde; wann der Knopf erscheint | Als Fragen in OP-58 für die Bilder | OP-58 |
| Konzept: D-10, Fall G und Zusammenfassung widersprachen 3A | 3A-Vermerk ergänzt | Gesamtkonzept |
| Konzept: Paul-Schritt 5 übersprang „Was war dran?“ | Ergänzt | Gesamtkonzept §7.3 |

**Vor Runde 11 (Reparatur der Runde 10, auf `8fcb4099`): 2 Blocker, 6 Befunde „Später“.**

| Befund | Was daraus wurde | Nachweis |
|---|---|---|
| Blocker: ein Punkt oder eine Aufgabe, in der Stunde privat und inzwischen öffentlich, per Korrektur ergänzt, stand doppelt bzw. mit Schloss im Verlauf (neu durch die Reparatur) | Was die Korrektur gibt, ist öffentlich, im Stand wie gegeben | `correctionOfAPointMadePublicSinceShowsItOnce` |
| Blocker: eine per Korrektur ergänzte, inzwischen erledigte Aufgabe sperrte „Doch nicht geschafft“ (schon vorher so) | Eine ergänzte Aufgabe gilt als damals laufend gegeben (I-24) | `correctionAddingATaskFinishedSinceKeepsItReopenable` |
| Später: Auswahl einer Korrektur im Konflikt setzt eine seither erledigte private Aufgabe zurück; nur mit zwei Geräten, die offline arbeiten | Erst mit dem Sync des Schemas 9 erreichbar | OP-63 |
| Später: alte Abschlüsse ohne internen Stand | Jeder Weg schreibt ihn; nur alte Testdaten | – |
| Später: Gegenproben der Korrektur fehlten | Folgekorrektur, ergänzte Aufgabe, öffentlich gewordene Teile | `secondCorrectionKeepsTheLessonState` |
| Später: Rückmeldebalken nur mit gesetztem Fokus geprüft | Echtes Umschalt+Tab vom Pfeil der Aufgabe | UI `practice-lesson-flow` |
| Später: Titel und Pfeil im Stundenfenster sind zwei Knöpfe für den Screenreader | Wie auf der Schülerkarte; bleibt so | `qml/idea/IdeaTaskEdit.qml` |
| Später: Verweise auf §27 und Runde 11 fehlten noch | Ergänzt | dieser Bericht |

**Zweiter Blick vor Runde 11 (nur die Korrektur, auf `15d2f2e8`): 0 Blocker, 2 Befunde „Später“, beide schon vorher so.** Ich habe sie trotzdem gleich behoben, weil sie zur selben Regel gehören (rot `cd07528e`).

| Befund | Was daraus wurde | Nachweis |
|---|---|---|
| Ein nach der Stunde abgehakter Punkt stand in der Korrektur als „✓“ der alten Stunde | Ein gegebener Punkt behält den Haken von damals; ein vergessener ergänzter Punkt gilt als offen gegeben | `correctionKeepsPointStatesOfTheLesson` |
| Eine private Aufgabe der Stunde, seither gelöscht, verschwand aus der korrigierten Stunde | Sie behält ihre Zeile | `correctionKeepsAPrivateTaskDeletedSince` |

**Vor Runde 12 (Reparatur der Runde 11, auf `5d4ab671`): 0 Blocker, 4 Befunde „Später“.**

| Befund | Was daraus wurde | Nachweis |
|---|---|---|
| Die Heute-Seite (und Termine) blieben auf den Musterdaten stehen; „+ Notiz“ auf einer leeren Schülerseite hätte eine Notiz ohne Stunde in die echten Daten geschrieben | Die Seiten Heute, Schüler und Termine werden nach dem Wechsel neu gemacht; `addNote` lehnt eine Stunde ab, die es in den geöffneten Daten nicht gibt | UI `practice-testmode-leave`, `persistenceAcrossLeaveAndRestart` |
| Wartende Erinnerungen der Musterdaten erschienen danach im echten Modus | Sie fallen beim Wechsel weg, nichts Abgehaktes wird gelöscht | UI `practice-testmode-leave` |
| Zusagen ohne Absicherung (Seiten, Erinnerungen) | Je ein UI-Schritt mit Sabotagefall | `tools/dev/sabotage-phase-3.json` |
| Bericht: §29, Runde 12 und Läufe fehlten noch | Ergänzt | dieser Bericht |

**Vor Runde 13 (Reparatur der Runde 12, auf `1586b9db`): 1 Blocker, 4 Befunde „Später“, 2 zum Ablauf.**

| Befund | Was daraus wurde | Nachweis |
|---|---|---|
| Blocker: Eine Antwort der Nextcloud beim Koppeln (Übeheft) kam nach einem Wechsel der Daten und schrieb die echte Kopplung in die Testdaten | Zentral: Arbeit im Hintergrund hält die geöffneten Daten, bis ihr Ergebnis geschrieben ist (`BackgroundWork.h`, die vorhandene Sperre `beginSync`); der Wechsel wartet oder wird abgelehnt | `workInTheBackgroundHoldsTheData` |
| Später: Nach einem Wechsel hätte niemand geprüft, dass eine neue Dateiauswahl wieder durchkommt | Die Dateiauswahl merkt sich beim Öffnen (`pick()`), für welche Daten sie fragt; kein Verlass auf die Sichtbarkeit des Systemdialogs. UI-Schritt dazu (ohne den Dialog wirklich zu öffnen: Qt 6.4 ohne Bildschirm stürzt beim zweiten Öffnen ab) | UI `practice-testmode-more` |
| Später: Eine Fehlermeldung beim Einschalten des Testmodus verschwand mit der Seite „Über“ | „Mehr“ geht nur nach einem gelungenen Wechsel auf die erste Ebene | `qml/Main.qml` |
| Später: Menüs schließen sich nicht selbst; Hinweis, wenn eine Dateiauswahl verworfen wird | Menüs schließen bei jedem Tippen daneben; Text in `docs/tasks-model.md` entsprechend genauer. Der Hinweis bleibt offen (kein Datenweg) | – |
| Ablauf: Sabotagefall „every sheet closes itself“ prüfte den falschen Schritt | Schritt „the import window is closed“ | `tools/dev/sabotage-phase-3.json` |
| Ablauf: §31 fehlte noch | Ergänzt | dieser Bericht |

**Zweiter Blick vor Runde 13 (Sperre und Dateiauswahl, auf `76f8200c`): 1 Blocker (vorher schon so, durch die Sperre
häufiger), 7 Befunde „Später“; rot `e2776dad`.**

| Befund | Was daraus wurde | Nachweis |
|---|---|---|
| Blocker: Lief gerade ein Abgleich oder das Übeheft, wurde „Testmodus an“ still abgelehnt, die Meldung „Testmodus an“ kam trotzdem; man hätte Testeinträge in die echten Daten getippt | `setTestMode` sagt, ob es ging; sonst „Gerade läuft ein Abgleich …“ | `workInTheBackgroundHoldsTheData` |
| Später: `dataClosing` kam vor dem Hochzählen | Erst zählen, dann melden | `persistenceAcrossLeaveAndRestart` |
| Später: kein Test, wenn `pick()` vergessen wird | Regel: jede Dateiauswahl ist `AppFileDialog`/`AppFolderDialog` und wird mit `pick()` geöffnet | `tools/dev/test_check_rules.py` |
| Später: Thread startet nicht → Sperre bleibt; Zeiger im Worker-Thread geprüft; PDF-Datei blieb nach einer verworfenen Auswahl liegen | Sperre wird dann gelöst; Zeiger nur im GUI-Thread; „dropped“ räumt die Datei weg | `src/app/BackgroundWork.h`, `qml/AppFileDialog.qml` |
| Später: Sperre kann bei einem stummen Server lange halten; Gerät zurücksetzen sagt bei laufendem Übeheft nichts | Kein Datenrisiko (Wartezeit, kein Hänger); bleibt so | – |

Das Übeheft selbst hat keinen Test-Binary, das den Nextcloud-Code bindet; die Änderung dort reicht nur die Sperre
durch (Commit-Zeile „No-test: BookletService“), die Sperre selbst ist getestet.

**Vor Runde 14 (Reparatur der Runde 13, auf `44182138`): 0 Blocker, 9 Befunde „Später“.**

| Befund | Was daraus wurde | Nachweis |
|---|---|---|
| `inWorker(nullptr, …)` hielt nichts und verwarf nichts; die Regel sah es nicht | Jeder Worker mit der App; Sync und WLAN halten jetzt über `inWorker` statt selbst; Regel verbietet `nullptr` | Gegentest „a worker without the app fails“ |
| Ausnahmen der Regel galten für ganze Dateien; `new QThread`, `moveToThread`, `std::async` nicht erkannt | Gezählt je Datei; alle erkannt; das Metronom (Audio, keine Daten) steht mit Grund in der Liste | Gegentests „a second thread …“, „new QThread fails“ |
| Fehlstart meldete „andere Daten geöffnet“ oder nichts | Eigene Meldung „Das ging gerade nicht …“ | `src/app/SyncController.cpp`, `src/app/WifiController.cpp` |
| WLAN: Fehlstart ließ die Verbindung offen | Sie wird geschlossen | `src/app/WifiController.cpp` |
| Neu-Beginnen des Nextcloud-Ordners verworfen: Meldung „nichts geändert“ stimmte nicht | Eigene Meldung: der Ordner ist neu begonnen, bitte beitreten | `src/app/SyncController.cpp` |
| Verworfene Ordnerprüfung wurde nicht wiederholt | Nach dem Ende des Testmodus erneut | `src/app/SyncController.cpp` |
| Abgehakte Erinnerung: Reihenfolge der Handler nicht abgesichert | Ohne wartende Erinnerung löscht `acknowledge` nichts | `src/app/ReminderAlert.cpp` |
| Wartende Test-Haken blieben nach einem gescheiterten Test gesetzt | `cleanup()` setzt sie zurück | `tests/tst_testmode.cpp` |
| Bericht und Doku | Ergänzt | dieser Bericht, `docs/tasks-model.md` |

Ohne Sabotagefall bleiben die Aufrufstellen in Abgleich und WLAN (kein Test-Binary dafür, siehe §32) und
`AppFolderDialog.noteAsked` (nur der alte Desktop-Import nutzt sie; gleicher Code wie in `AppFileDialog`).

**Vor Runde 15 (Reparatur der Runde 14): drei Blicke.** Erster Blick auf `83bb12dd`: 1 Blocker (im Zweifel),
4 „Später“. Zweiter Blick auf `c4ec162e`: 1 Blocker (ein leerer Geräteordner reichte noch), 1 Befund zum stillen
Zusammenführen. Dritter Blick auf `9c370fb9`: 0 Blocker, 7 „Später“ (OP-71 bis OP-74, Dokumente berichtigt).

| Befund | Was daraus wurde | Nachweis |
|---|---|---|
| Derselbe Schaden wie in Runde 14 auf zwei anderen Wegen: eine Übernahme oder Wiederherstellung, die auf das Einrichten wartet und danach den Schlüssel vergessen lässt, oder die App wird zwischen Änderung am Server und Antwort beendet. In beiden Fällen liegt ein leerer Ordner (nur `key.json`) auf dem Server, „Durch die Daten aus der Nextcloud ersetzen“ ist vorausgewählt und hätte das Gerät geleert (Blocker im Zweifel, Leitplanke B Punkt 3) | An einer Stelle für alle Wege: ersetzt wird nur, wenn im Ordner ein Stapel von Änderungen liegt, der sich mit dem Schlüssel öffnen lässt (`FolderSync::content` gibt `Changes`). Ein leerer Ordner (nur `key.json`, auch mit einem leeren Geräteordner nach einem abgebrochenen Hochladen) oder ein unlesbarer ersetzt nie; dann wird weder ersetzt noch beigetreten, die Lehrkraft erfährt es, und die Frage vor dem Beitreten bleibt (zweiter Blick der Vorprüfung: ein leerer Geräteordner hatte im ersten Stand noch gereicht) | `emptyFolderNeverReplacesTheData`; Sabotage `R15 an empty folder replaces the data`, `R15 an empty device folder replaces the data` |
| `replaceWithEmptyFromHeldWork` neben einer zweiten Sperre ungetestet | Test mit zwei Sperren | `heldWorkMayReplaceItsOwnData`; Sabotage `R15 held work replaces beside another hold` |
| Schlug das Ersetzen fehl, war „vor dem Beitreten fragen“ schon gelöscht | `joinDecided` erst nach dem Ersetzen | `src/app/SyncController.cpp` |
| Kommentar in `BackgroundWork.h` nannte das Entsperren noch unter `inWorkerForData` | Berichtigt | `src/app/BackgroundWork.h` |
| Zweiter Blick: wählte die Lehrkraft „ersetzen“ und war nichts zu ersetzen, wurde stillschweigend zusammengeführt | Nichts ersetzt, nichts beigetreten, Meldung („noch keine Daten“ oder „ließen sich nicht lesen“), die Frage vor dem Beitreten bleibt. Ausnahme: scheitert schon die erste Abfrage, ob der Ordner besteht, gilt er als neu und es wird weiter zusammengeführt (OP-72) | `src/app/SyncController.cpp`, Texte `sync.replace_empty`, `sync.replace_unreadable` |
| (Später, dritter Blick) Ein Stapel, der sich öffnen lässt, aber keine Änderungen enthält oder aus einem neueren Format stammt, gilt als „Changes“; geprüft wird nur ein Stapel je Gerät | OP-71 | Liste |
| (Später, dritter Blick) Scheitert die Abfrage, ob der Ordner besteht, wird „ersetzen“ still zum Zusammenführen | OP-72 | Liste |
| (Später, dritter Blick) Ein erstes Hochladen, das nach einem Teil abbrach, gilt als Daten; der Ordner kann sich zwischen Prüfung und erstem Abgleich ändern | OP-73 | Liste |
| (Später, dritter Blick) Der Zweig in `SyncController`, der das Ersetzen ablehnt, ist ungetestet; Erwartungstexte der Sabotagefälle zu allgemein; kein Fall ohne `Crypto::open` | OP-70 ergänzt, OP-74 | Liste |
| (Später) Nichts stellt sicher, dass `setPassword` über `inWorker` läuft und `replaceWithEmptyFromHeldWork` nur aus einer Sperre gerufen wird | OP-70 | Liste |

## 17. Läufe nach Runde 5

- `tools/dev/check-all.sh` am 19.12.2026 auf `cf7b00c2` (lokal Qt 6.4): Regelprüfung streng ok, ihre Gegentests 46
  von 46, die des Sabotage-Werkzeugs 11 von 11, Bau ok, alle 13 CTest-Programme grün (`tst_practice_history` 73
  Fälle, `tst_practice` 62, `tst_tasks` 18, `tst_notes` 35 …), dieselben 16 UI-Fälle wie in §15 je Handy
  (390×844) und Tablet (1280×800) grün; Bilder angesehen.
- Sabotage: 100 Fälle (69 Daten, 31 Oberfläche). Erster Lauf auf `c13f65b0`: 99 von 100 – der Fall „Planung merkt
  sich die private Quelle“ (Runde 4) schlug allein nicht mehr an, weil seit Runde 5 eine gelöschte Quelle die
  Planung ebenfalls privat macht (zwei Absicherungen). Der Fall dreht jetzt beide zurück; zweiter Lauf auf
  `cf7b00c2`: erkannt am benannten Schritt. Jeder Datenfall zählt nur an seiner erwarteten Stelle, jeder UI-Fall nur
  an seinem Schritt. `.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt` enthält beide Ausgaben des
  Werkzeugs unverändert.
- Mehrere Läufe fanden Fehler in meinen neuen Testschritten: Meldungen über dem nächsten Knopf (Schritte warten
  länger), zwei Testaufrufe mit der alten Zahl an Argumenten (`fromPlan`), die still nichts taten.
- CI (Qt 6.8.3): steht im Prüfauftrag `.qupil-wissen/pruefauftraege/phase-3-runde-6.md`, getrennt nach Push- und
  PR-Lauf.

## 18. Prüfrunde 6 (ChatGPT und DeepSeek auf `6e065ace`) und Reparatur („schlanke Runde“)

ChatGPT fand 6 Blocker, DeepSeek 2 Blocker und 5 Befunde „Später“. Vier Blocker hatten dieselbe Ursache: Die
Prüfung „altes Fenster über anderswo Privates“ stand an fünf Stellen einzeln und fehlte an dreien. Zwei
Entscheidungen vom 19.12.2026 (`.qupil-wissen/projekt-entscheidungen.md`):

- **„Die letzte Änderung gewinnt“ bleibt** (Leitlinien §3). Eine Versionsprüfung, die jede Änderung anderswo
  ablehnt, habe ich vorgeschlagen und wieder zurückgezogen: Sie wäre eine neue Funktion gewesen. Stattdessen gibt es
  **einen Türsteher** an einer Stelle, `gateAllows`: Er lehnt ein Speichern nur ab, wenn eine geschriebene Zeile
  (mit „für alle“ jede Kopie) gelöscht ist oder (Testmodus) inzwischen Text „Nur für mich“ bekam, den das Fenster
  nicht kannte. Alle Schreibwege rufen ihn; die Regelprüfung schlägt an, wenn ein Weg ihn nicht ruft und nicht mit
  Grund in ihrer Liste steht, und wenn ein QML-Aufruf den geladenen Text nicht mitgibt (`docs/tasks-model.md`,
  „The privacy gate“).
- **Ausstiegsregel Y** für die nächsten Runden (Leitlinien §4.4): Blocker ist, was bei normaler Nutzung passieren
  kann, auch mit Geräten nacheinander; ein Wettlauf zweier gleichzeitig offener Fenster ist „Später“ (Liste der
  offenen Punkte), außer Privates gelangt zum Schüler oder gespeicherte Notizen gehen verloren.

Plumbing (ohne Verhaltensänderung) `8c664a21`, rot `8ab6880c` (7 Unit-Tests, UI `practice-private-note` scheitert
an „the plan marked elsewhere stays private“), grün `8ff239cd`.

| Befund (Quelle) | Behebung | Nachweis |
|---|---|---|
| Planfenster in „Vorbereiten“ speichert ohne Prüfung über eine anderswo privat gemachte Planung (S4/S1; ChatGPT B1, DeepSeek 1) | `savePlan` geht durch den Türsteher; das Fenster merkt sich den geladenen Text und bricht bei Ablehnung ganz ab (kein `|| planId` mehr, DeepSeek) | `gateRefusesAnOldTextOnEveryPlanPath`, UI `practice-private-note` |
| „Neue Notiz aus dieser“ prüft eine inzwischen private oder gelöschte Quelle nicht (S4; ChatGPT B2) | `sourceNowPrivate` – die neue Notiz bleibt privat; derselbe Aufruf ersetzt die Prüfung bei „Planen“ aus einer Notiz | `copyOfANoteMadePrivateMeanwhileStaysPrivate`, UI `practice-private-note` |
| Altes Fenster über anderswo gelöschter Notiz oder Planung meldet still Erfolg, „Als Notiz speichern“ macht aus gelöschter Planung eine Notiz (S1; ChatGPT B3, DeepSeek 3) | Der Türsteher lehnt gelöschte Zeilen ab, auch bei echten Daten; Meldungen sagen jetzt „geändert oder gelöscht“ | `gateRefusesARowDeletedMeanwhile` |
| „Für alle speichern“ prüft nur Kopie A, private Bereiche anderer Kopien gehen verloren (S4/S1; ChatGPT B4) | Der Türsteher prüft jede Kopie | `gateLooksAtEveryCopy` |
| Konfliktwahl: offene Pause der gewählten Fassung lässt das Ende der anderen stehen (S1; ChatGPT B5, DeepSeek 2) | Bedingung `!chosenDay.isEmpty()` entfernt; eine nach den Abschlüssen gesetzte Pause bleibt weiter | `choosingAnOpenPauseClearsTheOtherEnd`, `choosingAVersionKeepsAPauseSetAfterwards` |
| `keepNotePrivate` hört bei einer schon privaten Kopie auf, andere bleiben öffentlich (S4; ChatGPT B6) | Bei zwei und mehr Kopien wird jede markiert | `keepingPrivateMarksEveryCopyAlsoWhenOneIsPrivate` |
| (Später, DeepSeek 4) Altes privates Fenster macht eine anderswo öffentlich gestellte Notiz wieder privat | Bewusst so: „letzte Änderung gewinnt“ in der sicheren Richtung. Meine Aussage in §16 war zu weit und ist korrigiert | `.qupil-wissen/projekt-entscheidungen.md` |
| (Später, DeepSeek 5) Notiz nur aus privatem Text teilt eine leere Nachricht | Nichts zu teilen, die Meldung „wird nicht geteilt“ erscheint | `sharingLeavesOutANoteWithOnlyPrivateText` |
| (Später, DeepSeek 6) Überzogene Aussagen im Bericht (§2, `A-S1`, `A-S4`, `A-4.6.5`) | Korrigiert | dieser Bericht |
| (Später, DeepSeek 7) Sabotage nicht in einem Lauf | Ein voller Lauf aller Fälle auf dem Endstand (§19) | `tools/dev/sabotage-phase-3.json` |
| (Später, DeepSeek) Deutscher Text duzt | Alle Lehrer-Texte auf „Sie“, auch vier ältere im Probierstand; nur der Link für Schüler duzt | `tools/i18n/catalog.py` |
| (Später, DeepSeek) Alter Aufgabeneditor ohne eigenen Test | Er fragt jetzt den Türsteher (dieselbe Funktion wie alle anderen Wege), bevor er schreibt; weiter nur gekoppelt erreichbar, ohne eigenen UI-Test | Commit `8ff239cd` |

Hat eine Kopie einer Gruppennotiz oder -planung eigenen Text „Nur für mich“, den das Fenster nicht zeigt, lehnt
der Türsteher „für alle speichern“ ab, auch wenn er schon vor dem Öffnen da war: „für alle“ würde ihn
überschreiben (S1). Die Meldung sagt das jetzt und rät, nur für diesen Schüler zu speichern (`gateRefusal`,
Vorprüfung vor Runde 7). Abgelehntes Speichern verwirft die Eingabe weiter (OP-54).

Danach, aus der Vorprüfung vor Runde 7 (Abschnitt „Vorprüfung durch einen frischen Agenten“): rot `303e3d07`,
grün `7b6108a4`.

## 19. Läufe nach Runde 6

- `tools/dev/check-all.sh` am 19.12.2026 auf dem Code von `7b6108a4` (lokal Qt 6.4): Regelprüfung streng ok, ihre
  Gegentests 52 von 52, die des Sabotage-Werkzeugs 11 von 11, Bau ok, alle 13 CTest-Programme grün
  (`tst_practice_history` 82 Fälle), 17 UI-Fälle (`practice-tasks`, `practice-lesson-flow`, `practice-private-note`,
  `plan-save`, `plan-tasks`, `plan-tasks-edit`, `plan-from-note-lines`, `plan-finish-lines`, `note-share`,
  `idea-demo`, `note-save`, `note-cancel`, `note-menu`, `tasks-menu`, `dialogs-prepare`, `dialogs-all`,
  `dialogs-cleanup`) je Handy (390×844) und Tablet (1280×800) grün; Bilder angesehen (Aufgabenkarte, Vorschau mit
  „Sie“).
- Sabotage: **ein voller Lauf aller 116 Fälle** (82 Daten, 34 Oberfläche) auf `22312de5` (Code wie `7b6108a4`):
  115 erkannt, jeder an seiner benannten Stelle. Der eine nicht erkannte Fall („Planung merkt sich die private
  Quelle“) war falsch angepasst: Er drehte auch die Prüfung „Quelle jetzt privat“ zurück und scheiterte deshalb an
  einem früheren Schritt (WRONG STEP). Der Fall dreht jetzt nur den Teil „Quelle gelöscht“ zurück (`f93b1134`); sein
  Nachlauf auf `2d6cbdb9` (Code unverändert): erkannt am benannten Schritt. Beide Ausgaben des Werkzeugs stehen
  unverändert in `.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt`.
- CI (Qt 6.8.3) auf `22312de5`, Push- und PR-Lauf je: Linux, Windows, macOS, Sanitizer, Project rules, TestFlight-
  Textlänge, iOS, Android, Übersetzungen grün. Der Stand danach ändert nur Sabotage-Liste, Bericht und Prüfauftrag;
  sein CI-Ergebnis steht im Prüfauftrag Runde 7.

## 20. Prüfrunde 7 (ChatGPT und DeepSeek auf `d45fce74`) und Reparatur

Erste Runde nach Ausstiegsregel Y. ChatGPT: 1 Blocker, 3 „Später“; DeepSeek: kein Blocker, 4 „Später“ (einer
derselbe wie bei ChatGPT). Den Blocker habe ich dir vorgelegt, weil er nur mit zwei gleichzeitig offenen Fenstern
eintritt; deine Entscheidung vom 19.12.2026: reparieren (Fall 1, Variante A). Plumbing `768b5cc8`, rot `e71012cc`,
grün `47cb433f`, danach die Vorprüfung (unten).

| Befund (Quelle) | Behebung | Nachweis |
|---|---|---|
| Ganze Notiz anderswo auf „Nur für mich“ geschaltet und Text ergänzt; ein altes Fenster überschreibt den Text (S1; ChatGPT B1, braucht zwei offene Fenster) | Der Türsteher kennt den Schalter: Hat die Notiz ihn jetzt, hatte ihn beim Laden nicht (das Fenster gibt `loadedPrivate` mit) und ist ihr Text anders, wird abgelehnt | `gateKnowsANoteSwitchedPrivate` |
| Gruppenkopie mit dem Schalter und eigenem Text wird bei „für alle“ überschrieben (S1; ChatGPT B1, Ergänzung) | Zählt wie eine Kopie mit privater Stelle: abgelehnt mit der Meldung „nur für diesen Schüler speichern“ | `gateKnowsACopyWithTheSwitch` |
| (Später, beide) Konfliktwahl: eine nicht gewählte alte Fassung ohne Pausenende überschreibt eine spätere offene Pause | Fehlende Angabe sagt auch bei der nicht gewählten Fassung nichts | `choosingKeepsAnOpenPauseOverAnOldClosingWithoutEnd` |
| (Später, ChatGPT W1) Türsteher zu streng bei Notizen mit schon vorhandener privater Stelle | OP-56, nach dem Merge (sichere Richtung) | `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| (Später, ChatGPT W3, DeepSeek 2) Regelprüfung lässt ein leeres `if` und den Aufruf nur in einem String gelten | Verlangt `if (!gateAllows(…)) return` vor dem ersten Schreiben; Strings zählen nicht (2 Gegentests) | `tools/dev/test_check_rules.py` |
| (Später, DeepSeek 3) Keine Sabotage für den geladenen Text im Planungsabschluss und im alten Aufgabeneditor; kein Test für eine gelöschte Kopie bei „für alle“ | UI-Schritte „Als Notiz speichern“ über eine anderswo privat gemachte Planung und „anderswo ganz privat geschaltete Notiz“; Sabotagefälle für Notizfenster, Planungsabschluss und alten Aufgabeneditor; Test der gelöschten Kopie | UI `practice-private-note`, `forAllSkipsACopyDeletedElsewhere` |
| (Später, DeepSeek 4) Tabellenzeilen „Kopie gelöscht“, `keepNotePrivate` mit einer Kopie, Kopf und §7 des Berichts veraltet | Berichtigt | `docs/tasks-model.md` |

## 21. Läufe nach Runde 7

- Sabotage: **ein voller Lauf aller 123 Fälle** (86 Daten, 37 Oberfläche) auf `a242829d`: **123 von 123 erkannt**,
  jeder an seiner benannten Stelle, ohne Nachlauf. Die Ausgabe des Werkzeugs steht unverändert in
  `.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt`.
- `tools/dev/check-all.sh` auf `a242829d` (lokal Qt 6.4): Regelprüfung streng ok, ihre Gegentests 57 von 57, die
  des Sabotage-Werkzeugs 11 von 11, Bau ok, alle 13 CTest-Programme grün (`tst_practice_history` 86 Fälle), dieselben
  17 UI-Fälle wie in §19 am Handy (390×844) grün. Am Tablet (1280×800) stürzte Qt 6.4 ohne Bildschirm sechsmal hintereinander
  ab (bekannter Zufallsabsturz, das Werkzeug versucht es sechsmal); der Lauf von Hand danach: 18 von 18 grün.
- CI (Qt 6.8.3) auf `a242829d`, Push- und PR-Lauf je: Linux (mit den UI-Fällen), Windows, macOS, Sanitizer, Project
  rules, TestFlight-Textlänge, iOS, Android, Übersetzungen grün.

## 22. Prüfrunde 8 (DeepSeek und ChatGPT auf `a242829d`) und Reparatur

DeepSeek: kein Blocker, 2 „Später“. ChatGPT: 1 Blocker, 2 „Später“. Keiner der Befunde braucht gleichzeitig offene
Fenster. Rot `6de96879`, grün `31094bf3`.

| Befund (Quelle) | Behebung | Nachweis |
|---|---|---|
| Ältere Einträge im Unterrichtsverlauf sind per Tastatur nicht aufklappbar; auf `main` war die Überschrift ein fokussierbarer Knopf (Barrierefreiheit; ChatGPT B1) | Wieder ein `AbstractButton` mit Fokus, Fokusrahmen, Leertaste und Enter; Name und Aktion für Screenreader bleiben | UI `practice-tasks` (Tab-Fokus, Leertaste, Enter) |
| (Später, ChatGPT W1) Ein nachträglich privat gestellter Punkt steht weiter im veröffentlichten Stand | OP-57, Phase 4: vor der Schüler-App filtern, mit Pflicht-Test | `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| (Später, ChatGPT W2) Die Vorschau findet hinter 20 privaten Notizen keine ältere öffentliche | Liest seitenweise weiter; echte Daten zeigen wie bisher die neueste | `lessonPreviewLooksPastTwentyPrivateNotes` |
| (Später, DeepSeek 1) Signatur und Kommentare des Türstehers veraltet | Berichtigt | `docs/tasks-model.md`, `src/app/DataService.h` |
| (Später, DeepSeek 2) Die Regelprüfung übersieht ein Schreiben über eine gated Funktion (`planToTasks` über `finishPlan`) | Zählt jetzt als Schreiben; `appendToNote` mit Grund in der Ausnahmeliste; die Prüfung auf `get(` gilt für jeden Türsteher-Aufruf (2 Gegentests) | `tools/dev/test_check_rules.py` |

## 23. Läufe nach Runde 8

- Sabotage: ein voller Lauf aller 126 Fälle auf `cbd7bf8f`: 125 erkannt, jeder an seiner benannten Stelle. Nicht
  erkannt: „Enter klappt den Verlauf auf“. Enter wird unter Linux doppelt abgedeckt, vom eigenen Handler und von Qt
  selbst. Der eigene Handler bleibt für Systeme, deren Knöpfe nur auf die Leertaste reagieren; der UI-Schritt prüft
  Enter weiter. Den Fall habe ich gestrichen (`9f434466`, jetzt 125 Fälle). Die Ausgabe des Werkzeugs steht
  unverändert in `.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt`.
- `tools/dev/check-all.sh` auf `cbd7bf8f` (lokal Qt 6.4): Regelprüfung streng ok, ihre Gegentests 61 von 61, die des
  Sabotage-Werkzeugs 11 von 11, Bau ok, alle 13 CTest-Programme grün (`tst_practice_history` 87 Fälle), dieselben 17
  UI-Fälle wie in §19 je Handy (390×844) und Tablet (1280×800) grün, diesmal ohne Absturz; Bilder des Verlaufs
  angesehen.
- CI (Qt 6.8.3) auf `cbd7bf8f`, Push- und PR-Lauf je: Linux, Windows, macOS, Sanitizer, Project rules,
  TestFlight-Textlänge, iOS, Android, Übersetzungen grün.

## 24. Prüfrunde 9 (ChatGPT und DeepSeek auf `cbd7bf8f`) und Reparatur

ChatGPT: 3 Blocker, 2 „Später“; DeepSeek: kein Blocker, 2 „Später“. Zwei der Blocker sind neue Funktionen, die du
am 20.12.2026 entschieden hast: Sie kommen direkt nach dem Merge in einem eigenen PR. Rot `1611f240`, grün `99629022`.

| Befund (Quelle) | Was daraus wurde | Nachweis |
|---|---|---|
| Vorbereitung erscheint nicht in „+ Stunde“ (ChatGPT B1) | Entscheidung: Variante C – „+ Stunde“ bleibt immer leer, die Vorbereitung wird an ihrer Karte angewählt („Stunde daraus machen“ bei Karten mit Aufgaben); Gesamtkonzept D-17, D-28, Paul angepasst; die Vorprüfung fand noch Stellen (D-10, Fall G, Zusammenfassung, Paul-Schritt 5) und offene Fragen, die jetzt vermerkt bzw. in OP-58 stehen; Bau nach dem Merge | OP-58, `.qupil-wissen/projekt-entscheidungen.md` |
| Keine zweite Stunde am selben Tag; „+ Stunde“ öffnet die abgeschlossene (ChatGPT B2, als Datenverlust gemeldet: verloren geht nur, was man im sichtbaren Feld selbst löscht) | Entscheidung: „+ Stunde“ fragt künftig „ansehen“ oder „weitere Stunde“; deren Abschluss beginnt eine neue Übe-Runde; Bau nach dem Merge zusammen mit C | OP-59 |
| Konfliktfassung nicht per Tastatur wählbar (ChatGPT B3) | Fassungen sind fokussierbare Auswahlknöpfe: Tab, Leertaste, Enter, Screenreader mit Name und Inhalt der Fassung; gewählt = Fläche, Fokus = Rahmen | UI `practice-lesson-flow` (echter Tab, Leertaste, Enter, Bilder angesehen) |
| (Später, ChatGPT W1) Leere Seite ohne Hinweis, wenn „Aufgaben verwenden“ aus ist | Der Hinweis zählt nur sichtbare Bereiche. Der erste rote Schritt suchte den Hinweis über den Barrierefreiheitsbaum, in dem reiner Text nicht steht; er sucht jetzt unter den Elementen, der Sabotagefall belegt ihn | UI `practice-private-note` |
| (Später, ChatGPT W2) D-36 nennt einen Abschluss bei ruhender Führung, Variante 3A hat dort keinen Knopf | Im Gesamtkonzept bei D-36 vermerkt | `.qupil-wissen/themen/qupil-aufgaben-stunde-verlauf-gesamtkonzept.md` |
| (Später, DeepSeek 1) Regelprüfung übersieht `DataService::finishPlan(…)` | Erkannt (Gegentest) | `tools/dev/test_check_rules.py` |
| (Später, DeepSeek 2) OP-57 fehlt im Abgleich, Stand der Liste veraltet | Ergänzt | dieser Bericht, `qupil2-offene-punkte.md` |

## 25. Läufe nach Runde 9

- Sabotage: ein voller Lauf aller 128 Fälle auf `c1b7aba5`: alle 128 erkannt, jeder an seiner benannten Stelle. Die
  Ausgabe des Werkzeugs steht unverändert in `.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt`.
- `tools/dev/check-all.sh` auf `c1b7aba5` (lokal Qt 6.4): Regelprüfung streng ok, ihre Gegentests 62 von 62, die des
  Sabotage-Werkzeugs 11 von 11, Bau ok, alle 13 CTest-Programme grün, dieselben 17 UI-Fälle je Handy (390×844) und Tablet
  (1280×800) grün. Auf dem Handy stürzte der lokale Qt-6.4-Lauf einmal ab; der automatische zweite Versuch war grün
  (wie in §21, unter Qt 6.8 in der CI nicht gesehen). Bilder der Konfliktwahl angesehen: gewählte Fassung mit Fläche,
  Fokus mit Rahmen.
- CI (Qt 6.8.3) auf `c1b7aba5`, Push- und PR-Lauf je: Desktop (Linux, Windows, macOS, Sanitizer, Project rules),
  Mobile (TestFlight-Textlänge, iOS, Android) und Übersetzungen grün.

## 26. Prüfrunde 10 (ChatGPT, DeepSeek und ein dritter Reviewer auf `c1b7aba5`) und Reparatur

ChatGPT: 3 Blocker, 2 „Später“; DeepSeek: kein Blocker, 2 „Später“; der dritte Reviewer: 1 Blocker, 7 „Später“.
Rot `aa6bdeb5`, grün `8fcb4099`; nach den Vorprüfungen rot `1de9135f` und `cd07528e`, grün `15d2f2e8` und `a7b6f83d`.

| Befund (Quelle) | Was daraus wurde | Nachweis |
|---|---|---|
| Eine Korrektur sperrt „Doch nicht geschafft“ für eine erst nach der Stunde erledigte Aufgabe (ChatGPT B1) | Die Korrektur behält auch im internen Stand den Stand der Stunde; eine von der Korrektur ergänzte Aufgabe kommt wie gegeben, eine später angelegte gehört nicht dazu | `correctionDoesNotLockTaskFinishedAfterLesson` |
| Aufgabe im Stundenfenster per Tastatur nicht aufklappbar, Punkte nicht abhakbar (ChatGPT B2) | Der Pfeil ist ein Knopf wie auf der Schülerkarte („Aufklappen: …“); abhakbare Punkte nehmen den Tastaturfokus, Leertaste oder Enter haken ab, Fokus mit Rahmen | UI `practice-lesson-flow` (echter Tab, Leertaste; Bild `practice-flow-keyboard`) |
| „dran“ bleibt nicht über den Abschluss stehen (ChatGPT B3, D-09) | Entscheidung des Nutzers am 20.12.2026: Variante B, im PR nach dem Merge mit OP-58/OP-59 | OP-60 |
| (Später, ChatGPT W1) Zeile der erledigten Punkte und Rückmeldungsbalken nicht per Tastatur | Beide nehmen den Fokus, Leertaste oder Enter klappen auf bzw. zeigen die Worte | UI `practice-tasks`, UI `practice-lesson-flow` |
| (Später, ChatGPT W2) Vorbereitung für heute zeigt schon morgens „nicht abgeschlossen“ | Im PR nach dem Merge | OP-61 |
| Zeitfenster zwischen Türsteher und Schreiben, wenn der Sync dazwischen schreibt (dritter Reviewer, als Blocker) | Heute nicht erreichbar: im Testmodus läuft kein Sync (`SyncController::syncNow`), „Nur für mich“ gibt es nur im Testmodus; vor dem Sync für Schema 9 nötig | OP-62 |
| (Später, dritter Reviewer) „Nur für mich“ in allen Kopien einer Gruppennotiz bitte bestätigen | Die sichere Richtung, als OP-44 für Phase 7 festgehalten | OP-44 |
| (Später, dritter Reviewer) Regelprüfung prüft Existenz, nicht Relevanz; Sabotage nur lokal nachvollziehbar; Qt 6.4 lokal; OP-54, OP-56, OP-30 | Bekannt und benannt (§4, §6, Abgleich); die CI läuft auf Qt 6.8.3 | `tools/dev/check-rules.py` |
| (Später, DeepSeek 1) D-10 nannte im ausführlichen Text noch den Knopf bei Karte Aus | 3A-Vermerk auch dort | `.qupil-wissen/themen/qupil-aufgaben-stunde-verlauf-gesamtkonzept.md` |
| (Später, DeepSeek 2) Abgleich `A-4.6.5` verwies auf die Läufe vor Runde 10 | Aktualisiert | dieser Bericht |

Die Vorprüfung vor Runde 11 (Abschnitt „Vorprüfung durch einen frischen Agenten“) fand an der Korrektur noch zwei Fälle derselben Art; rot `1de9135f`.

## 27. Läufe nach Runde 10

- Sabotage: ein voller Lauf aller 142 Fälle auf `a7b6f83d`: alle 142 erkannt, jeder an seiner benannten Stelle. Die
  Ausgabe des Werkzeugs steht unverändert in `.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt`.
- `tools/dev/check-all.sh` auf `a7b6f83d` (lokal Qt 6.4): Regelprüfung streng ok, ihre Gegentests 62 von 62, die des
  Sabotage-Werkzeugs 11 von 11, Bau ok, alle 13 CTest-Programme grün (`tst_practice_history` 93 Fälle), dieselben 17
  UI-Fälle je Handy (390×844) und Tablet (1280×800) grün. Auf dem Handy stürzte der lokale Qt-6.4-Lauf einmal ab; der
  automatische zweite Versuch war grün (wie in §21 und §25). Bilder des Stundenfensters mit Tastaturfokus angesehen.
- CI (Qt 6.8.3) auf `a7b6f83d`, Push- und PR-Lauf je: Desktop (Linux, Windows, macOS, Sanitizer, Project rules),
  Mobile (TestFlight-Textlänge, iOS, Android) und Übersetzungen grün.

## 28. Prüfrunde 11 (ChatGPT und DeepSeek auf `a7b6f83d`) und Reparatur

ChatGPT: 2 Blocker; DeepSeek: kein Blocker, 2 „Später“. Rot `564a8f58`, grün `5d4ab671`; nach der Vorprüfung rot `ac20f2f5`, grün `263cf13f`, dazu der Test `6ef27daa`.

Auf Wunsch des Nutzers (20.12.2026) an einer zentralen Stelle statt in einzelnen Speicherwegen: der Moduswechsel an der
Datenbank selbst, die Korrektur an ihrem Ausgangspunkt.

| Befund (Quelle) | Was daraus wurde | Nachweis |
|---|---|---|
| Ein offenes Fenster des Testmodus konnte nach dem Verlassen (auf dem Handy im Hintergrund) in die echten Daten speichern; auch der Entwurf (ChatGPT B1) | Eine Stelle: Bevor die geöffneten Daten schließen, egal warum, sagt `Database` es an (`aboutToClose`), die App schließt alle Bearbeitungsfenster ohne zu speichern und zeigt wieder die Liste. Ein Notizfenster aus dem Testmodus fasst den echten Entwurf nie an | `persistenceAcrossLeaveAndRestart`, UI `practice-testmode-leave` |
| Korrektur: Reihenfolge von heute; ein später angelegter privater Gedanke einer nachgetragenen Aufgabe stand in der alten Stunde (ChatGPT B2) | Der interne Stand der Korrektur startet vom Stand der Stunde, in ihrer Reihenfolge, und nimmt nur, was die Korrektur gibt | `correctionKeepsHistoricalOrderAfterReordering`, `correctionOfForgottenTaskKeepsLaterPrivatePointOut` |
| (Später, DeepSeek 1) Ein nach der Stunde angelegter, per Korrektur gegebener Punkt fehlte im internen Stand; ein damals privater, abgehakter Punkt stand dort abgehakt | Dieselbe Änderung: die gegebenen Punkte stehen so im internen Stand, wie sie gegeben sind | `correctionInternalStateHoldsWhatItGives` |
| (Später, DeepSeek 2) Abgleich `A-4.7-Runden` zählte nur bis Runde 9 | Aktualisiert | dieser Bericht |

Die Vorprüfung vor Runde 12 (Abschnitt „Vorprüfung durch einen frischen Agenten“) fand keinen Blocker; ihre Befunde zum Moduswechsel sind trotzdem behoben (rot `ac20f2f5`).

## 29. Läufe nach Runde 11

- Sabotage: ein voller Lauf aller 151 Fälle auf `263cf13f`: alle 151 erkannt, jeder an seiner benannten Stelle (Ausgabe
  unverändert in `.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt`). Danach kam mit `6ef27daa` nur ein
  Test dazu (`closeTellsFirstWhileOpen`), kein Programmcode.
- Die CI war auf `263cf13f` im Job „Project rules“ rot: Die strenge Regel „Datenweg ohne Test“ verlangte zur Änderung an
  `Database.cpp` einen geänderten Test dieser Klasse. Ich hatte vor dem Commit die Regelprüfung ohne `--strict` laufen
  lassen; die Warnung stand dort, ich habe sie übersehen. `6ef27daa` bringt den Test auf der Ebene der Datenbank
  selbst; die Commit-Sperre läuft ab jetzt mit `--strict`.
- `tools/dev/check-all.sh` auf `6ef27daa` (lokal Qt 6.4): Regelprüfung streng ok, Gegentests 62 von 62 und 11 von 11,
  Bau ok, alle 13 CTest-Programme grün, 25 UI-Fälle (die 17 bisherigen und die Fälle zu Testmodus, Zurücksetzen,
  Übernahme, Seiten und Heute) je Handy und Tablet grün. Qt 6.4 stürzte ohne Bildschirm dreimal zufällig ab (einmal
  Handy, zweimal Tablet), der automatische nächste Versuch war jeweils grün. Um auszuschließen, dass das Neuanlegen der
  Seiten abstürzt, liefen die Fälle zum Wechsel der Daten sechsmal hintereinander ohne Wiederholung: sechsmal grün.
- CI (Qt 6.8.3) auf `6ef27daa`, Push- und PR-Lauf je: Desktop (Linux, Windows, macOS, Sanitizer, Project rules),
  Mobile (TestFlight-Textlänge, iOS, Android) und Übersetzungen grün.

## 30. Prüfrunde 12 (ChatGPT und DeepSeek auf `6ef27daa`) und Reparatur

ChatGPT: 1 Blocker; DeepSeek: derselbe Blocker, dazu 2 „Später“. Rot `91b77e57`, grün `1586b9db`; nach den Vorprüfungen rot `125441f4` und `e2776dad`, grün `76f8200c` und `53e966a4`.

| Befund (Quelle) | Was daraus wurde | Nachweis |
|---|---|---|
| Fenster, die eine Seite selbst mitbringt (Noten-Bibliothek, Adressbuch-Import, Bestätigungen beim Wiederherstellen unter „Mehr“), blieben beim Wechsel offen und hätten in die andere Datenbank geschrieben (ChatGPT und DeepSeek, Blocker) | Noch eine Ebene tiefer zentral: jedes Fenster (`Sheet.qml`) und jeder Dialog (`AppDialog.qml`) schließt sich selbst; Datei- und Ordnerauswahl über einen gemeinsamen Baustein, eine spät eintreffende Datei öffnet nichts, ebenso eine Datei aus der Auswahl des Systems (`AppController::pickFile`); „Mehr“ geht beim Testmodus-Wechsel auf die erste Ebene. Keine einzelnen Sperren in Import oder Bibliothek | UI `practice-testmode-more`, `filePickedAfterTheDataClosedOpensNothing` |
| (Später, DeepSeek 2) Dialoge im Hauptfenster und „Rückgängig“ blieben stehen | Dialoge über denselben Baustein; „Rückgängig“ der alten Daten fällt weg | UI `practice-testmode-more` |
| (Später, DeepSeek 3) Interner Stand der Korrektur: alter Titel, Pausendatum einer laufend gegebenen Aufgabe | Titel wie gegeben, kein Pausendatum | `correctionInternalStateHasTheTitleAndStateAsGiven` |

Die Vorprüfung vor Runde 13 (Abschnitt „Vorprüfung durch einen frischen Agenten“) fand einen Blocker auf der C++-Seite
(Übeheft), behoben (rot `125441f4`).

„Testdaten zurücksetzen“ bleibt auch außerhalb des Testmodus möglich: So setzt man eine beschädigte Testdatenbank
zurück (`damagedTestDatabaseIsKeptUntilReset`); ein alter Dialog dazu schließt sich jetzt beim Wechsel.

## 31. Läufe nach Runde 12

- Sabotage: ein voller Lauf aller 163 Fälle auf `53e966a4`: 160 erkannt. Drei Fälle passten nicht mehr zum Code des
  zweiten Blicks (Fundstelle geändert: `dropped()`, die nun bedingte Rückkehr von „Mehr“, die neue Meldung der
  Ablehnung); ihre Definitionen sind nachgezogen (Commit `89288481`, Code unverändert) und die drei liefen erneut: 3 von
  3 erkannt. Beide Ausgaben stehen unverändert in `.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt`.
- `tools/dev/check-all.sh` auf diesem Stand (lokal Qt 6.4): Regelprüfung streng ok, Gegentests 66 von 66 und 11 von 11,
  Bau ok, alle 13 CTest-Programme grün, 26 UI-Fälle je Handy und Tablet grün; Qt 6.4 stürzte ohne Bildschirm dreimal
  zufällig ab, der nächste Versuch war jeweils grün.
- CI (Qt 6.8.3) auf `53e966a4`: Linux, Windows und macOS rot, nur der neue UI-Fall `practice-testmode-more`: Qt 6.8
  warnte im Adressbuch-Import „Unable to assign [undefined] to QString“ (eine Zuordnung zeigte auf eine Spalte, die die
  Datei nicht hat; Qt 6.4 lokal warnt das nicht). Behoben in `qml/editors/CsvImportSheet.qml` (Commit `62bc1d6a`); nur
  diese Bindung, kein Sabotagefall betroffen. CI auf `62bc1d6a`: Push- und PR-Lauf je Desktop (Linux, Windows, macOS,
  Sanitizer, Project rules), Mobile (TestFlight-Textlänge, iOS, Android) und Übersetzungen grün.

## 32. Prüfrunde 13 (ChatGPT und DeepSeek auf `62bc1d6a`) und Reparatur

ChatGPT: 1 Blocker; DeepSeek: derselbe Blocker, dazu 4 „Später“. Rot `cf376964`, grün `44182138`; nach der Vorprüfung rot `e92d2a3c`, grün `01b3165d`, dazu `d9198d3b`.

| Befund (Quelle) | Was daraus wurde | Nachweis |
|---|---|---|
| Entsperren der Nextcloud (und Ordnerprüfung, Koppeln per WLAN) liefen in eigenen Threads ohne Bindung an die Daten; kam die Antwort nach einem Wechsel, hätte sie die dann offenen Daten ersetzt oder verbunden (ChatGPT und DeepSeek, Blocker) | Zentral: jeder Thread geht über `BackgroundWork.h` (Regel). Neue Form `inWorkerForData`: hält die Daten nicht (diese Abläufe ersetzen sie selbst), verwirft aber ihr Ergebnis nach einem Wechsel und bittet, es noch einmal zu versuchen | `workForDataIsDroppedAfterASwitch`, Regel „Hintergrundarbeit“ |
| (Später, DeepSeek 2) Ein Thread, der nicht startet, ließ das Übeheft für immer „beschäftigt“ | Beide Formen sagen es; das Übeheft räumt auf und versucht es später; die Sync- und WLAN-Läufe enden als fehlgeschlagen | `workThatCannotStartSaysSo` |
| (Später, DeepSeek 3; ChatGPT nebenbei) „In Dateien sichern“ (iOS) nach einem Wechsel markierte die neuen Daten als gesichert | Nur die Daten, aus denen die Sicherung stammt | `backupSavedAfterASwitchMarksNothing` |
| (Später, DeepSeek 4) Abgleich `A-4.7-Runden` | Aktualisiert | dieser Bericht |
| (Später, DeepSeek 5) `pick()` lief in keinem Test | `pick()` = `noteAsked()` + `open()`; der UI-Fall ruft `noteAsked()` | UI `practice-testmode-more` |

Kein Test-Binary bindet den Code des Nextcloud-Abgleichs und des WLAN ein; dort ist nur der Weg über `BackgroundWork.h`
geändert (Commit-Zeile „No-test: SyncController, WifiController“), der Baustein selbst ist getestet und die Regel
stellt sicher, dass kein Thread an ihm vorbeigeht und keiner ohne die App läuft.

Die Vorprüfung vor Runde 14 fand keinen Blocker; ihre Befunde sind behoben (rot `e92d2a3c`, Abschnitt „Vorprüfung
durch einen frischen Agenten“).

## 33. Läufe nach Runde 13

- Sabotage: ein voller Lauf aller 167 Fälle auf `01b3165d`: 166 erkannt. R3 („window sends its base values“) schlug einen
  Schritt zu früh an (Schritt 70: das Stundenfenster schloss unter der Last des Laufs nicht rechtzeitig, statt Schritt 71);
  allein wiederholt, gleicher Code: an seinem Schritt 71 erkannt. Beide Ausgaben unverändert in
  `.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt`.
- Der zweite Blick nach der Vorprüfung fand keinen Blocker; danach nur noch eine Meldung im WLAN und die Regel genauer
  (`d9198d3b`, kein Sabotagefall betroffen). Offen bleibt (Später): eine Erinnerungsgruppe der neuen Daten, die in den
  Millisekunden zwischen Datenwechsel und dem Schließen des alten Dialogs eintrifft, würde als gesehen gelten; nichts wird
  gelöscht.
- `tools/dev/check-all.sh` auf `d9198d3b` (lokal Qt 6.4): Regelprüfung streng ok, Gegentests 72 von 72 und 11 von 11,
  Bau ok, alle 13 CTest-Programme grün, 26 UI-Fälle je Handy und Tablet grün. Qt 6.4 stürzte ohne Bildschirm sechsmal
  zufällig ab (zweimal Handy, viermal Tablet), der nächste Versuch war jeweils grün. Um eine Ursache im neuen Code
  auszuschließen, liefen 14 der Fälle (Testmodus, Übernahme, Zurücksetzen, Seiten) unter dem Debugger: grün, kein Absturz.
- CI (Qt 6.8.3) auf `d9198d3b`, Push- und PR-Lauf je: Desktop (Linux, Windows, macOS, Sanitizer, Project rules),
  Mobile (TestFlight-Textlänge, iOS, Android) und Übersetzungen grün.

## 34. Prüfrunde 14 (ChatGPT und DeepSeek auf `d9198d3b`) und Reparatur

ChatGPT: 0 Blocker, Merge empfohlen, 1 „Später“ (W1). DeepSeek: 1 Blocker, 5 „Später“ (zusammen mit W1 die sechs Punkte OP-64 bis OP-69). Erstmals nach Leitplanke B
eingeordnet (Leitlinien §4.4, Entscheidung vom 21.12.2026). Rot `9e7171f1`, grün siehe Commit danach.

| Befund (Quelle) | Was daraus wurde | Nachweis |
|---|---|---|
| Nextcloud-Ordner neu beginnen, dann ein Datenwechsel vor der Antwort: die Antwort wurde verworfen, auf dem Server lag schon ein neuer, leerer Ordner; beim nächsten Entsperren war „Durch die Daten aus der Nextcloud ersetzen“ vorausgewählt und hätte die echten Daten des Geräts geleert (DeepSeek, Blocker; nach Leitplanke B Punkt 3 – verlorene Daten – ein Blocker, obwohl der Bereich zentral abgesichert ist) | Das Einrichten der Nextcloud (erstes Entsperren und Neubeginn) hält die Daten bis zum Ende fest (`inWorker` statt `inWorkerForData`); kein Wechsel, solange es läuft. Das Ersetzen durch die Daten des Ordners geht aus der festhaltenden Arbeit über `replaceWithEmptyFromHeldWork` (nur die eigene Sperre zählt nicht); der erste Abgleich läuft danach in derselben Sperre. Der Text „sync.dropped_started_over“ entfällt | `heldWorkMayReplaceItsOwnData`; Sabotage `R15 work that holds the data may replace them itself` |
| (Später, DeepSeek) Windows erkennt einen nicht startenden Thread nicht | OP-64 | Liste |
| (Später, DeepSeek) Verworfene Ordnerprüfung nicht nach jedem Wechsel neu | OP-65 | Liste |
| (Später, DeepSeek) `pick()` und Ordnerauswahl in keinem Test | OP-66 | Liste |
| (Später, DeepSeek) Restfenster beim Abhaken einer Erinnerung | OP-67 | Liste |
| (Später, DeepSeek) Meldung beim verworfenen WLAN-Koppeln ungenau | OP-68 | Liste |
| (Später, ChatGPT W1) Aufräumen der Test-Threads in `tst_testmode` | OP-69 | Liste |

Die sechs Punkte stehen unter „Offene Punkte“ (OP-64 bis OP-69).

Kein Test-Binary bindet den Nextcloud-Abgleich ein; geändert ist dort nur, dass das Einrichten über `inWorker` läuft,
`replaceWithEmptyFromHeldWork` ruft, nur ersetzt, wenn `FolderSync::content` `Changes` meldet, und sonst ablehnt
(Commit-Zeile „No-test: SyncController“). Die drei Bausteine sind getestet, der ablehnende Zweig selbst noch nicht
(OP-70). Die Vorprüfung vor Runde 15 fand einen weiteren Weg zum
selben Schaden; er ist an der Quelle geschlossen (Abschnitt „Vorprüfung durch einen frischen Agenten“).

## 35. Läufe vor Runde 15

- Sabotage voll auf `9c370fb9` (Variante A): 170 von 171 im Gesamtlauf erkannt; `R7 UI the plan window passes what
  it loaded` scheiterte unter Last einen Schritt zu früh (Schritt 110 statt 163) und wurde allein am benannten Schritt
  erkannt. Damit 171 von 171, darunter die vier neuen Fälle `R15 …`
  (`.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt`).
- `tools/dev/check-all.sh` auf `45ce62d4` (lokal Qt 6.4): Regelprüfung streng ok, Gegentests grün, Bau ok, alle 13
  CTest-Programme grün, 26 UI-Fälle je Handy und Tablet grün (zwei zufällige Abstürze von Qt 6.4 ohne Bildschirm, der
  nächste Versuch jeweils grün).
- CI (Qt 6.8.3) auf `45ce62d4`, Push- und PR-Lauf je: Desktop (Linux, Windows, macOS, Sanitizer, Project rules),
  Mobile (TestFlight-Textlänge, iOS, Android) und Übersetzungen grün.

## 36. Prüfrunde 15 (ChatGPT und DeepSeek auf `9c370fb9`) und Reparatur

Beide: 1 Blocker aus derselben Ursache (DeepSeek führt ihn als zwei: OP-71 und den zweiten Teil von OP-73), dazu
die Einstufung OP-64 bis OP-74 geprüft: alle übrigen „Später“ bestätigt. Entscheidung des Nutzers am 21.12.2026:
Variante A (erst laden, dann tauschen) statt „Ersetzen“ vorübergehend abzuschalten. Rot siehe Commit „Red (review
round 15)“.

| Befund (Quelle) | Was daraus wurde | Nachweis |
|---|---|---|
| „Durch die Daten aus der Nextcloud ersetzen“ leerte die Daten des Geräts, bevor der Ordner gelesen war; ein späterer kaputter, ein leerer oder zu neuer Stapel oder ein Ordner, den ein anderes Gerät dazwischen neu begann, fiel erst danach auf und ließ das Gerät leer oder halb gefüllt (ChatGPT B1, DeepSeek 1 und 2; Leitplanke B Punkte 1 und 3, S5) | Erst laden, dann tauschen: `FolderSync::loadInto` lädt den ganzen Ordner mit demselben Lauf wie jeder Abgleich in eine neue Datenbank (`work/from-folder.db`). Nur wenn er ohne Fehler endet und Daten ankommen (nach der Vorprüfung: Schüler, Stunden oder Termine, siehe unten), setzt `AppController::replaceWithLoadedFromHeldWork` genau diese Datei an die Stelle der Daten (geprüfte Sicherung zuerst, Tausch alles oder nichts über `TakeOver::swapInto`). Sonst wird die Datei entfernt, nichts ersetzt, nichts beigetreten, die Lehrkraft erfährt es, die Frage vor dem Beitreten bleibt. Die Vorprüfung `FolderSync::content` und das Ersetzen durch eine leere Datenbank beim Einrichten entfallen | `replacingLoadsTheFolderFirst`, `heldWorkSwapsInTheLoadedData`; Sabotagefälle `R16 …` |
| (DeepSeek 3, ChatGPT nebenbei) Eigene Sperre nicht nachweisbar | Ohne Sperre jetzt abgelehnt (genau eine Sperre nötig), neben einer zweiten ebenso; eine einzelne fremde Sperre bleibt nicht unterscheidbar (OP-70) | `heldWorkSwapsInTheLoadedData` |
| (DeepSeek 4) Abgleich-Zeilen und OP-73 nicht nachgezogen | Zeilen `A-4.6.5`, `A-4.7-OP`, `A-4.7-Runden`, `A-S5` aktualisiert; OP-73 überall Phase 6 | dieser Bericht, OP-Liste |
| (ChatGPT) Ein erstes Hochladen, das nach einem Teil der Stapel abbrach | Heute nicht erkennbar: die Stapel eines Geräts sind lückenlos, ein Abbruch hinterlässt einen gültigen Anfang; eine Gerätedatei fehlt auch bei weitergereichten Geräten. Beide Reviewer: Phase 6 vertretbar (OP-73) | OP-Liste |

**Vorprüfung vor Runde 16: erster Blick auf `fd552372`: 1 Blocker, 9 „Später“, 3 Punkte zu Bericht und Ablauf; zweiter
Blick auf `20aa2608`: in den Änderungen kein Blocker, außerhalb einer nach Leitplanke B Punkt 3 (WLAN, unten), Testlücken
und Berichtsfehler; dritter Blick auf `0774fe35`: 1 Blocker nach Leitplanke B Punkt 3 (im Zweifel; eine Änderung während des Ladens
läge sonst nur in der Sicherung – behoben), 6 „Später“, 5 Punkte zum Bericht; vierter Blick auf `42a67770` (nur die
Sperre gegen Änderungen während des Ladens): kein Blocker, 3 „Später“ (OP-75, OP-79).**

| Befund | Was daraus wurde | Nachweis |
|---|---|---|
| Ein Ordner mit nur den Standardlisten des Geräts, das ihn zuerst einrichtete (Instrumente, Einstellungen), galt als vollständig und hätte auf dem empfohlenen Weg ein volles Gerät ersetzt (Blocker, Leitplanke B Punkt 3) | Vollständig nur mit Schülern, Stunden oder Terminen (`Database::isEmpty`, dasselbe Maß wie „hier sind Daten“ auf der Seite); sonst Meldung „noch keine Daten“ | `replacingLoadsTheFolderFirst`; Sabotage `R16 default lists count as data` |
| Das Laden schrieb eine Gerätedatei der vorläufigen Datenbank in den Ordner (blieb nach einem Abbruch als Geistergerät stehen) | Das Laden liest nur (`m_readOnly`), schreibt weder Ordner noch Dateien; der Abgleich nach dem Tausch schreibt die Gerätedatei | `replacingLoadsTheFolderFirst` (Dateien und Ordner unverändert); Sabotage `R16 a load writes into the folder` |
| Meldung bei einem Ordner aus einem neueren Qupil sagte „ließen sich nicht lesen“ | „Bitte Qupil aktualisieren“ (`sync.error.newer_version`) | `src/app/SyncController.cpp` |
| Konnte eine alte Ladedatei nicht entfernt werden, wäre in sie geladen worden | Dann wird nicht geladen | `src/core/FolderSync.cpp` |
| Tausch ohne Dateinamen und „neben einer zweiten Sperre“ ohne Sabotagefall | Test und zwei Sabotagefälle | `heldWorkSwapsInTheLoadedData`; `R16 held swap with no file named`, `R16 held replace beside another hold` |
| Zweiter Blick: über WLAN leerte „Durch die Daten des anderen Geräts ersetzen“ die Daten noch vor dem Laden (schon auf `main`, außerhalb dieses PRs; Entscheidung des Nutzers am 21.12.2026: genauso umbauen) | Gleich gebaut: `WifiSync::loadInto` lädt die Daten des anderen Geräts mit dem üblichen Abgleich in `work/from-peer.db`; nur vollständig und mit Daten tauscht `WifiController::replaceByPeer` sie über `replaceWithLoadedFromHeldWork` ein, festgehalten bis dahin; sonst Meldung, nichts ersetzt, die Frage bleibt | `wifiPairAndSync` (vollständig, abgelehnt, nur Standardlisten); Sabotage `R16 Wi-Fi: …` |
| Zweiter Blick: Rest einer früheren Ladedatei, Ordner beim Laden, Datei im Fehlerfall ohne Prüfung | Getestet | `replacingLoadsTheFolderFirst`, `heldWorkSwapsInTheLoadedData`; Sabotage `R16 a load keeps what an earlier attempt left` |
| Dritter Blick: was hier während des Ladens geändert wurde, läge nach dem Tausch nur in der Sicherung (als Blocker gezählt: im Zweifel S1) | Der Tausch merkt sich beim Start die letzte eigene Änderung (`AppController::ownChanges`); hat sich hier etwas geändert, wird nichts ersetzt und die Lehrkraft gebeten, noch einmal zu ersetzen (`sync.replace_changed`), für Nextcloud und WLAN | `heldWorkSwapsInTheLoadedData`; Sabotage `R16 an edit during the load does not stop the swap` |
| (Später, dritter Blick) WLAN: Meldungen je Grund, Entscheidung während des Ladens geändert, andere Geräte mit alten Daten, Testlücken | OP-79 | Liste |
| (Später) Meldungen beim Ersetzen; eine Übernahme während des Ladens räumt den Arbeitsordner; kein Testmodus-Riegel in `replaceWith`; Übergabe der Gerätekennung ungetestet; drei ältere Grenzen beim Tausch | OP-75 bis OP-78 | Liste |

Kein Test-Binary bindet den Nextcloud-Abgleich oder das WLAN ein; in `SyncController::setPassword` und
`WifiController::replaceByPeer` ist nur die Verdrahtung geändert (Commit-Zeilen „No-test: SyncController“,
„No-test: WifiController“), Laden und Tauschen sind getestet.

## 37. Läufe vor Runde 16

- Sabotage voll auf `42a67770` (Variante A): 182 Fälle, 181 im Gesamtlauf erkannt. `R16 held replace without any hold`
  scheiterte am richtigen Schritt, aber die Erwartung nannte noch den alten Text der Prüfung (ohne Änderungsmarke);
  berichtigt (`810213c6`) und allein erkannt. Damit 182 von 182
  (`.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt`).
- `tools/dev/check-all.sh` auf `810213c6` (lokal Qt 6.4): Regelprüfung streng ok, Gegentests grün, Bau ok, alle 13
  CTest-Programme grün, 26 UI-Fälle je Handy und Tablet grün, diesmal ohne zufälligen Absturz.
- CI (Qt 6.8.3) auf `810213c6` (Code wie `42a67770`), Push- und PR-Lauf je: Desktop (Linux, Windows, macOS,
  Sanitizer, Project rules), Mobile (TestFlight-Textlänge, iOS, Android) und Übersetzungen grün.

## 38. Prüfrunde 16 (ChatGPT und DeepSeek auf `42a67770`) und Reparatur

Beide: „erst laden, dann tauschen“ ist richtig und braucht keinen weiteren Umbau; ChatGPT empfiehlt nach dieser Reparatur
den Merge. Alle übrigen Punkte (OP-64 bis OP-79 außer dem Blockerteil von OP-79) bestätigen beide als „Später“ bzw.
Phase 6. Entscheidung des Nutzers am 22.12.2026: reparieren wie vorgeschlagen. Rot `56b672a7`: `heldWorkSwapsInTheLoadedData`
scheiterte an der Änderung während des Ladens (Prüfung im Tausch noch ein Platzhalter). Offen gesagt: der rote Commit enthielt
schon die Aufrufstellen, die Oberfläche und die Regel mit ihren Gegentests; nur die Prüfung im Tausch war Platzhalter. Die
Regel lief also nie rot gegen Code ohne `cancelReplace`; ihre Gegentests zeigen, dass sie anschlägt. Grün `6cd6c9bf`.

| Befund (Quelle) | Was daraus wurde | Nachweis |
|---|---|---|
| Während des Ladens geänderte Entscheidung wurde übergangen: WLAN „Zusammenführen“ gewählt oder Gerät entfernt, Nextcloud getrennt – getauscht wurde trotzdem (ChatGPT B1, DeepSeek 2; Leitplanke B Punkte 1 und 3) | Ein „Ersetzen-Schein“ an einer Stelle (`AppController::beginReplace`): der Tausch gelingt nur, solange er gilt. Die Stellen, an denen die Lehrkraft die Entscheidung ändert, nehmen ihn zurück (`cancelReplace`: WLAN entscheiden, Gerät entfernen, WLAN zurücksetzen; Nextcloud trennen, neu anmelden, zurücksetzen) – erzwungen von der neuen Regel `check_replace_decisions`. Dazu prüft der WLAN-Abschluss, dass das Gerät noch da ist und noch gefragt wird; die Knöpfe „Entscheiden“, „Entfernen“ und „Trennen“ sind gesperrt, solange geladen wird | `heldWorkSwapsInTheLoadedData` (zurückgenommene Entscheidung); Gegentests `check_replace_decisions`; Sabotage `R17 a taken-back decision still swaps` |
| Eine Änderung eines anderen Geräts, die während des Ladens hereinkam (WLAN-Abgleich, Nextcloud-Abgleich), läge nach dem Tausch nur in der Sicherung (DeepSeek 1; S1 im Zweifel) | Der Schein enthält den Stand aller Geräte in den offenen Daten (`versionVector`), nicht nur den dieses Geräts; jede Änderung, von wem auch immer, verhindert den Tausch | `heldWorkSwapsInTheLoadedData` (eigene Änderung, Änderung eines anderen Geräts über `applyRemote`); Sabotage `R17 a change during the load does not stop the swap`, `R17 only this device's changes stop the swap` |
| (DeepSeek 3, Später) Schlug das Öffnen der Ladedatei fehl, blieb sie liegen | Auch dann entfernt (Nextcloud und WLAN) | `src/core/FolderSync.cpp`, `src/core/WifiSession.cpp` |
| (DeepSeek 4) Abgleich-Zeilen | `A-4.7-Fälle`, `A-4.7-Runden`, OP-75, OP-79 nachgezogen | dieser Bericht |
| (Vorprüfung vor Runde 17: kein Blocker) Erneutes Koppeln eines Geräts, das gerade lädt, und WLAN ausschalten nehmen den Schein nicht zurück; das Anmelden nimmt ihn beim Start, nicht beim Wechsel zurück; `checkFolder` prüft `m_busy` nicht; Meldungen bei einem technisch gescheiterten Tausch; Schwächen der Regel (Zeichenkette, toter Code, feste Liste) | OP-80 | Liste |

Kein Test-Binary bindet den Nextcloud-Abgleich oder das WLAN ein; dass jede Entscheidungsstelle den Schein zurücknimmt,
erzwingt die Regel `check_replace_decisions` (Commit-Zeile „No-test: SyncController, WifiController“).

## 39. Läufe vor Runde 17

- Sabotage voll auf `6cd6c9bf` (Variante A): 184 von 184 im Gesamtlauf erkannt, darunter die drei neuen Fälle `R17 …`
  (`.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt`).
- `tools/dev/check-all.sh` (lokal Qt 6.4): Regelprüfung streng ok, Gegentests der Regelprüfung 76 von 76, Bau ok, alle 13
  CTest-Programme grün, 26 UI-Fälle je Handy und Tablet grün, ohne zufälligen Absturz.
- CI (Qt 6.8.3) auf `6cd6c9bf`, Push- und PR-Lauf je: Desktop (Linux, Windows, macOS, Sanitizer, Project rules),
  Mobile (TestFlight-Textlänge, iOS, Android) und Übersetzungen grün.

## 40. Prüfrunde 17 (ChatGPT und DeepSeek auf `6cd6c9bf`)

**Kein Freigabeblocker von beiden Reviewern**; ChatGPT empfiehlt den Merge und keine weitere Runde. Beide bestätigen die
Blocker aus Runde 16 als behoben und die offenen Punkte in ihrer Einordnung, auch OP-80 als „Später“.

| Befund (Quelle) | Was daraus wurde | Nachweis |
|---|---|---|
| (Später, DeepSeek 1) Die Begründung zu OP-80 war falsch: nach dem Ausschalten des WLANs oder einem erneuten Koppeln während des Ladens kann der Tausch noch gelingen | Aussage im Bericht und in der OP-Liste berichtigt; `setEnabled`, `addPeer` und der Antwortteil von `fetchUserId` kommen in die Regel | OP-80 |
| (Später, DeepSeek 2) `checkFolder` und `m_busy`, Trennen während eines Zusammenführens, WLAN-Entscheidung und Nextcloud-Schein | Schon in OP-80; Korrektur und Tests dort ergänzt | OP-80 |
| (Später, ChatGPT) Verspätete Antwort beim Kontowechsel im Folge-PR gezielt testen | In OP-80 aufgenommen | OP-80 |

Nach diesem Stand wurde kein Code mehr geändert, nur dieser Bericht und die OP-Liste.

## Abgleich mit den Leitlinien

Vorlage für den Prüfauftrag: `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md` (immer der ganze Code).
Jeder Verweis in `Backticks` wird von der Regelprüfung nachgeschlagen (Testdefinition, UI-Fall, Commit, Name im
Code oder Datei); ob er die Aussage trägt, prüft der Reviewer.

| Schlüssel | Regel | Wie erfüllt | Nachweis |
|---|---|---|---|
| `A-4.6.1` | Erst suchen, dann bauen | Liste des Probierstands für Fenster und Vorbereiten; vorhandene Bausteine erweitert (`DateField`, `SwitchRow`, `Sheet`, `NoteFormat::markedPrivate`); Sabotage-Skript aus dem Ablauf von Runde 2 | Commits `b83875e9`, `3c59606b`; `tools/dev/sabotage.py` |
| `A-4.6.2` | Datenpfade zuerst mit Test | Roter Commit vor dem Code in jeder Runde, rote Läufe in §10, §12 und §14 genannt; Sabotage je Reparatur als Werkzeug mit Fallliste; UI-Fälle nur „erkannt“, wenn der benannte Schritt scheitert. Abweichung aus dem ersten Stand bleibt benannt (§3) | rot `6b665b42`, `401f1697`, `2bcbd431`, `109e86a6`, `8ab6880c`, `303e3d07`, `e71012cc`, `6de96879`, `1611f240`, `aa6bdeb5`, `1de9135f`, `cd07528e`, `564a8f58`, `ac20f2f5`, `91b77e57`, `125441f4`, `e2776dad`, `cf376964`, `e92d2a3c`; grün `8fcb4099`, `15d2f2e8`, `a7b6f83d`, `5d4ab671`, `263cf13f`, `1586b9db`, `76f8200c`, `53e966a4`, `62bc1d6a`, `44182138`, `01b3165d`, `d9198d3b`, `423d596f`, `3c59606b`, `7dffef12`, `7fb0ca1b`, `8ff239cd`, `7b6108a4`, `47cb433f`, `31094bf3`, `99629022`; Runde 14: rot `9e7171f1`, grün `83bb12dd`; Vorprüfung vor Runde 15: rot `c56f94f3`, `11b9bc25`, grün `c4ec162e`, `9c370fb9`; Runde 15: rot `4b4c737c`, grün `13fe2142`; Vorprüfung vor Runde 16: rot `b9f0b96b`, `31956e82`, `77e20f0e`, grün `20aa2608`, `48973485`, `42a67770`; Runde 16: rot `56b672a7`, grün `6cd6c9bf`; `tools/dev/sabotage-phase-3.json`, `.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt` |
| `A-4.6.3` | Auswirkung in der PR-Beschreibung | PR #29 nach Vorlage, mit Runde 3 | `.github/pull_request_template.md` |
| `A-4.6.4` | Regelprüfung grün | Lokal und im CI-Job „Project rules“ (streng, alle Commits); Gegentests der Prüfung und des Sabotage-Werkzeugs; Tabelle der Schreibwege; Abschnitt „Vorprüfung durch einen frischen Agenten“ mit Zahl der Befunde; neu: Türsteher-Prüfung (Schreibwege für Notiz und Planung, QML-Aufrufe mit geladenem Text) | `tools/dev/check-rules.py`, `tools/dev/test_check_rules.py`, `tools/dev/test_sabotage.py`, `docs/tasks-model.md` |
| `A-4.6.5` | Prüfschleife vor „fertig“ | `check-all.sh` mit allen betroffenen UI-Fällen in beiden Größen, Bilder angesehen (§19, §21, §23, §25, §27, §29, §31, §33, §35, §37); CI-Ergebnis in §39 und im Prüfauftrag Runde 17 (getrennt nach Push- und PR-Lauf) | `tools/dev/check-all.sh` |
| `A-UI` | Oberflächentest je neuer Funktion | Jede neue Bedienung hat einen Schritt (§12, §14: „Stunde nachtragen“, Tag vor dem Beginn, Konflikt auf der beendeten Karte, Kopie und Planung privater Notizen; §22: Verlauf per Tastatur; §24: Konfliktfassung per Tastatur, Leerhinweis; §26: Stundenfenster, erledigte Punkte und Rückmeldebalken per Tastatur; §28, §30: Fenster beim Wechsel der Daten) | UI `practice-lesson-flow`, `practice-private-note`, `practice-tasks`, `dialogs-lesson-window` |
| `A-S1` | Kein Datensatz verloren | Zuordnung mit neuen Aufgaben bleibt beim Entfernen; Löschen gesperrt, solange das Archiv das neue Modell nicht aufnimmt (OP-24); Abschlüsse nur für Schüler, die die Stunde hatten; fremde Aufgaben werden weder verschoben noch gelöscht; anderswo Gelöschtes bleibt gelöscht, ohne das Übrige zu verlieren; Kopien behalten ihren Text; ein altes Fenster über anderswo Gelöschtem meldet es statt still „gespeichert“; private Planblöcke und Bereiche anderer Kopien gehen nicht verloren (Türsteher); das Pausenende der gewählten Fassung bleibt, auch eine offene Pause, und ein alter Abschluss ohne Angabe sagt nichts darüber, gewählt oder nicht; ein altes Fenster überschreibt keinen Text einer anderswo ganz privat geschalteten Notiz und keine private Gruppenkopie | `choosingAnOldClosingWithoutEndKeepsTheEnd`, `choosingKeepsAnOpenPauseOverAnOldClosingWithoutEnd`, `gateKnowsANoteSwitchedPrivate`, `gateKnowsACopyWithTheSwitch`, `gateRefusesARowDeletedMeanwhile`, `gateLooksAtEveryCopy`, `gateRefusesAnOldTextOnEveryPlanPath`, `choosingAnOpenPauseClearsTheOtherEnd`, `removingANewStudentKeepsTheirTasks`, `studentWithNewTasksIsNotDeleted`, `privateNotesAreKeptInTheArchive`, `closingCountsOnlyWhoHadTheLesson`, `movingTakesOnlyTheStudentsOwnTask`, `deletedElsewhereIsSkipped`, `keepingPrivateKeepsEachCopysText`, `choosingAPausedVersionKeepsItsEnd`, UI `practice-private-note` |
| `A-S2` | Schemaänderungen ergänzend | nicht anwendbar: keine Schemaänderung in Phase 3, Schema-Version bleibt 8 (von der Regelprüfung erzwungen) | `src/core/Schema.h` |
| `A-S3` | Abgeschlossene Stunden unverändert | Abschlüsse nur über Abschluss, Korrektur, Auswahl; keine Korrektur bei Konflikt, nach Zusammenlegung oder nach dem Ende; keine Auswahl über eine beendete Zuordnung; nachgetragene Stunden nur für Schüler dieses Tages | `noCorrectionWhileVersionsDisagree`, `noCorrectionRightAfterAJoin`, `endedLessonIsReadOnly`, `endedLessonRefusesTheLastWays`, `closingCountsOnlyWhoHadTheLesson` |
| `A-S4` | Nichts Privates nach außen | Geprüfte Wege: Hausaufgabe, Teilen (wie die Notiz jetzt ist), Schüler-PDF, Tagesübersicht, Vorschau der Notiz und der Planung, Planungsblock, Notiz aus Planung, Planung aus privater Notiz (auch gelöscht oder anderswo neu markiert), Planung zu Aufgaben und zu Notiz, Kopien, Gruppen; ein altes Fenster macht nichts wieder öffentlich – zentral im Türsteher (`gateAllows`) für alle Schreibwege und alle Kopien, Kopien und Planungen aus einer Notiz über `sourceNowPrivate`; eine Notiz nur aus privatem Text wird nicht geteilt. Offen und entschieden: ältere Geräte (OP-30), Schreibreihenfolge (OP-37), der veröffentlichte Stand ohne nachträglich privat gestellte Punkte vor der Schüler-App (OP-57, Phase 4) | `privateTextNeverLeavesWithTheHomework`, `sharingReadsTheNoteAsItIsNow`, `planPreviewLeavesOutWhatIsOnlyForMe`, `oldTextDoesNotUndoAPrivateRange`, `planToNoteRefusesAPlanMadePrivateMeanwhile`, `privatePlanNeverBecomesATask`, `privateNoteStaysPrivateWhereTheSwitchCannot`, `copyOfANoteMadePrivateMeanwhileStaysPrivate`, `keepingPrivateMarksEveryCopyAlsoWhenOneIsPrivate`, `sharingLeavesOutANoteWithOnlyPrivateText`, UI `practice-private-note` |
| `A-S5` | Fremde Dateien löschen nichts | Nextcloud- und WLAN-Wege in ihrer Bindung an die offenen Daten geändert (§32, §34), und „Durch die Daten aus der Nextcloud ersetzen“ neu (§36): das Einrichten hält die Daten bis zum Ende fest; der Ordner wird zuerst vollständig und nur lesend in eine neue Datenbank geladen, und nur wenn das ohne Fehler gelingt und Schüler, Stunden oder Termine ankommen (nicht nur Standardlisten), tritt genau diese an die Stelle der Daten des Geräts. Ein leerer, unlesbarer, zu neuer oder inzwischen geänderter Ordner ersetzt nichts und tritt nicht bei, die Lehrkraft erfährt es. Über WLAN ebenso („Durch die Daten des anderen Geräts ersetzen“: erst laden, dann tauschen). Grenzen: ein erstes Hochladen, das nach einem Teil der Stapel abbrach, oder ein fehlender oder umbenannter Stapel ist heute nicht erkennbar (OP-73, Phase 6); scheitert schon die erste Abfrage, ob der Ordner besteht, wird zusammengeführt (OP-72, ohne Datenverlust); sonst mehrere Geräte nur über die Basiswerte des Fensters (§12) | `replacingLoadsTheFolderFirst`, `heldWorkSwapsInTheLoadedData`, `wifiPairAndSync`, `workInTheBackgroundHoldsTheData`, `staleWindowKeepsWhatChangedElsewhere` |
| `A-4.7-Code` | Prüfauftrag über den ganzen Code | §7 und der Prüfauftrag nach Vorlage bitten um den vollständigen Diff | `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md` |
| `A-4.7-OP` | Offene Punkte genannt | Abschnitt „Offene Punkte“ mit Stand und Nachweis; OP-39 auf deine Entscheidung erledigt; OP-71 in Runde 15 erledigt; OP-53, OP-54, OP-56, OP-58 bis OP-61, OP-64 bis OP-70, OP-72 und OP-74 bis OP-77 sowie OP-79 und OP-80 verschoben (in den PR direkt nach dem Merge); OP-38, OP-62, OP-63, OP-73 und OP-78 bei Phase 6, OP-57 bei Phase 4 | `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `A-4.7-Zusagen` | Zusagen mit Absicherung | Jede Zusage dieses Berichts hat einen Test, einen Eintrag in der Liste oder eine Regel; die Regelprüfung schlägt jeden Verweis nach. Was sie nicht kann (ob ein Test den ganzen Punkt deckt), steht hier und bleibt beim Reviewer | `tools/dev/test_check_rules.py` |
| `A-4.7-Fälle` | Fünf Fälle vor dem Review | §4 (erster Stand), §10, §12, §14, §16, §18, §20, §22, §24, §26, §28, §30, §32, §34, §36 und §38 (Reparaturen), dazu die Vorprüfungen | `linkedLessonEndedKeepsTheOtherOpen`, `deletedElsewhereIsSkipped`, `closingCountsOnlyWhoHadTheLesson`, `keepingPrivateKeepsEachCopysText` |
| `A-4.7-Reparatur` | Zeitpunkt- und Gegner-Gegenprobe | Vor/während/nach Konflikt, Fenster, Beginn und Ende; Löschen anderswo bei offenem Fenster; jeder andere Weg zur selben Funktion (§12, §14), festgehalten in der Tabelle der Schreibwege; Korrektur (§26): vor und nach dem nächsten Abschluss, Folgekorrektur, ergänzte erledigte Aufgabe, inzwischen öffentlicher Punkt und Aufgabe, seither abgehakter Punkt, seither gelöschte private Aufgabe | `endedLessonRefusesTheLastWays`, `deletedElsewhereIsSkipped`, `secondCorrectionKeepsTheLessonState`, `correctionAddingATaskFinishedSinceKeepsItReopenable`, `correctionKeepsPointStatesOfTheLesson`, `docs/tasks-model.md` |
| `A-4.7-Runden` | Review-Runden mit festem Ende | Runden 1 bis 16 fanden Blocker (Runden 7 und 8 nach Regel Y je einen, Runde 9 drei, davon zwei neue Funktionen, die nach dem Merge kommen; Runde 10 ChatGPT drei, ein dritter Reviewer einen; Runde 11 ChatGPT zwei; Runde 12 ChatGPT und DeepSeek denselben einen; Runde 13 ChatGPT und DeepSeek denselben einen (Hintergrundarbeit beim Entsperren der Nextcloud); Runde 14 DeepSeek einen (verworfener Neubeginn des Ordners), ChatGPT keinen; Runde 15 ChatGPT und DeepSeek denselben einen (Ersetzen leerte die Daten vor dem Laden; DeepSeek zählt ihn als zwei); Runde 16 beide denselben einen (eine während des Ladens geänderte Entscheidung wurde übergangen), DeepSeek dazu einen (eine Änderung eines anderen Geräts während des Ladens läge nur in der Sicherung); Runde 17 beide keinen (§40); DeepSeek in den Runden 7 bis 11 keinen; die Vorprüfungen vor Runde 11 fanden zwei, vor Runde 13 zwei, vor Runde 15 zwei, vor Runde 16 drei (§36: Standardlisten als Daten; WLAN-Ersetzen leerte zuerst, schon auf `main`; eine Änderung während des Ladens läge nur in der Sicherung), alle behoben; ab Runde 14 eingestuft auch nach Leitplanke B); vor jedem Auftrag prüft ein frischer Agent. Keine neue Funktion bis zum Merge (OP-53, OP-54); Ausstiegsregel Y ab Runde 7 (§18); gemergt wird erst nach einer Runde ohne Blocker | `.qupil-wissen/projekt-entscheidungen.md` |
