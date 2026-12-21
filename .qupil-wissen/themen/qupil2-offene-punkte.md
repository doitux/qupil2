# Qupil 2 – Offene Punkte („später“)

Stand: 20.12.2026. **Verbindlich nach Leitlinien §4.7:** Jeder Punkt, der in einem Prüfbericht oder Review als
„später“ eingestuft wird, steht hier mit Nummer, Herkunft und Zielphase. Vor dem Start einer Phase liest der
ausführende Agent alle Punkte mit dieser Zielphase und nimmt sie in seine Aufgabenliste auf. Der Prüfbericht der
Phase nennt jeden davon mit Nummer und Stand (erledigt mit Test, oder verschoben mit Grund – dann entscheidet der
Nutzer). Die Regelprüfung (`tools/dev/check-rules.py`) schlägt fehl, wenn ein Punkt einer Phase im Abschnitt
„## Offene Punkte“ des neuesten Berichts dieser Phase fehlt, dort ohne Nachweis (erledigt) oder ohne Entscheidung
des Nutzers (verschoben) steht, oder wenn eine Zeile hier vom Format abweicht (Leitlinien §4.7).

Format je Zeile: `- OP-NN | Ziel: Phase N | Stand: offen/erledigt/verschoben | Punkt (Herkunft)`.
Erledigte Punkte bleiben stehen (mit Commit oder Test), damit nachvollziehbar ist, wann und wie.

## Phase 3 (Lehrer-Oberfläche)

- OP-01 | Ziel: Phase 3 | Stand: erledigt | Das Stundenfenster arbeitet mit der `lesson_entry`-ID, nicht mit Karte und Datum (zwei Stunden an einem Tag, I-15) (Bericht Phase 2 §8, ChatGPT). Erst am 18.12. nach Rückfrage des Nutzers gefunden; im ersten Anlauf nur beim Speichern umgesetzt (Review-Runde 2), seit `423d596f`/`b83875e9` durch Hinweis, Fenster und Vorbereitung; `hintOpensTheLessonThatIsOpen`, `lessonWindowSavesIntoTheLessonItShowed`, UI `practice-lesson-flow`.
- OP-02 | Ziel: Phase 3 | Stand: erledigt | Keine neuen Aufgaben für eine beendete Unterrichtszuordnung (Bericht Phase 2, SubQ „`addTask` lässt ehemalige Mitgliedschaft zu“). Im ersten Anlauf nur Speichern und Vorbereiten (Review-Runde 2); dann in `Practice::addTask`, Enddatum als erster Tag ohne Schüler; in Runde 3 nach Entscheidung A (18.12.2026) die ganze Karte als Akte, auch bei verbundenen Zuordnungen, Korrekturen und Punkten; `endedLessonGetsNoNewTasks`, `endedLessonIsReadOnly`, `linkedLessonEndedKeepsTheOtherOpen`, UI `practice-lesson-flow`; in Runde 4 die letzten Wege (Konfliktwahl, „Aufgaben verwenden“, alte Schnittstelle), `endedLessonRefusesTheLastWays`, und alle Schreibwege mit ihren Prüfungen in `docs/tasks-model.md`.
- OP-03 | Ziel: Phase 3 | Stand: erledigt | „Geschafft“ aus Versehen zurücknehmen, solange kein Abschluss es zeigte (B1) (Review-Runde 1, ChatGPT „später“); `finishedByMistakeCanBeTakenBack`, UI `practice-lesson-flow`.
- OP-04 | Ziel: Phase 3 | Stand: erledigt | Rückmeldebalken mit bedienbarer Rolle für Screenreader (Review-Runde 1, ChatGPT „später“); Commit `b83875e9`, ohne eigenen Test (Rolle eines Bedienelements, Leitlinien §4.6: keine Einzeltests für Bedienelemente).
- OP-05 | Ziel: Phase 3 | Stand: erledigt | „Aufgaben verwenden“ nur speichern, wenn der Unterricht gespeichert wurde (Review-Runde 1, ChatGPT „später“); Commit `b83875e9`, UI-Schritt in `practice-private-note` seit Runde 3 (Speichern scheitert, die Einstellung bleibt).

## Phase 4 (Schüler-App)

- OP-10 | Ziel: Phase 4 | Stand: offen | Ganz kaputte Kette (Kreis ohne klaren Stand davor): `currentState()` ist leer; die Schüler-App muss dann die letzte Schülerdatei stehen lassen, statt eine leere zu schreiben (Bericht Phase 2 §8).
- OP-11 | Ziel: Phase 4 | Stand: offen | Machbarkeitsfälle E (Schüler-App, 2 Fälle) als Abnahmetests (Bericht Phase 2 §7).
- OP-12 | Ziel: Phase 4 | Stand: offen | Rückmeldebalken an die aktive Runde binden (nach einem Konflikt nicht die Antwort einer verworfenen Fassung zeigen) (Review Phase 3).
- OP-13 | Ziel: Phase 4 | Stand: offen | Stufe „gar nicht“ (Practised 4) in der Schüler-App anbieten, ebenso in der Vorschau „So sähe es der Schüler“ des Probierstands (`IdeaPupilSheet.qml`, Hinweis des Nutzers am 19.12.2026); alte Lehrer-Apps lesen sie nicht (Entscheidung 17.12.2026).
- OP-57 | Ziel: Phase 4 | Stand: offen | Ein Aufgabenpunkt, der nach einem Abschluss auf privat gestellt wird, steht weiter im veröffentlichten Stand (`Practice::currentState()` gibt das `public_state` des letzten Abschlusses zurück). Bevor die Schüler-App diesen Stand bekommt, muss er nach den jetzt geltenden Privatmarkierungen gefiltert werden (die Abschlüsse selbst bleiben unverändert), mit Test: Punkt öffentlich abschließen, danach privat stellen, Schülerausgabe ohne ihn; ein öffentlicher bleibt (S4; Review-Runde 8, ChatGPT W1).

## Phase 5 (Archiv, PDF)

- OP-20 | Ziel: Phase 5 | Stand: offen | „Entkopplung ausstehend“ mit späterem neuem Versuch (D-33, `coupling.end_state`) (Bericht Phase 1, P1).
- OP-21 | Ziel: Phase 5 | Stand: offen | „Archivieren und löschen“ nutzt `Store::retire()` für Abschlüsse und Rückmeldungen; `retire()` an den Schüler binden (Bericht Phase 2 §8, SubQ).
- OP-22 | Ziel: Phase 5 | Stand: offen | Zwei PDF-Fassungen mit getrennter Ablage `content`/`internal_content` und gleicher Archivstand-Kennung (D-34) (Berichte Phase 1 und 2).
- OP-23 | Ziel: Phase 5 | Stand: offen | Ein älteres Gerät kann einen gekoppelten Schüler ohne die neue Prüfung löschen (Bericht Phase 1).
- OP-24 | Ziel: Phase 5 | Stand: offen | Archiv nimmt Aufgaben, Punkte, Stunden, Abschlüsse und Rückmeldungen auf; dann die Sperre „Schüler mit Testmodus-Aufgaben wird nicht gelöscht“ (`hasPracticeData`) aufheben und beim Löschen auch die Karte entfernen (Review-Runde 2).
- OP-25 | Ziel: Phase 5 | Stand: offen | Markierung des internen Archivteils je Archiv eindeutig statt fester Zeichenfolge (`ArchiveFormat::standardVersion`) (Review-Runde 1/2, „später“).

## Phase 6 (Produktive Freigabe)

- OP-30 | Ziel: Phase 6 | Stand: offen | „Nur für mich“ erst mit der Freischaltung, wenn alle Geräte neu sind; vorher alte „%%“ in echten Notizen und Planungen sicher maskieren (Entscheidung 18.12.2026 A, Review Phase 3).
- OP-31 | Ziel: Phase 6 | Stand: offen | Bestandsbericht in der Oberfläche abrufbar (Bericht Phase 1, P3).
- OP-32 | Ziel: Phase 6 | Stand: offen | `fsync` der Sicherung vor der echten Umstellung (Bericht Phase 1, SubQ).
- OP-33 | Ziel: Phase 6 | Stand: offen | `edited`/`source_task_id` und Übernahme der Beta-Aufgaben nach E1; Machbarkeitsfälle B (8) und C (3) als Abnahmetests (Bericht Phase 2 §7/§8).
- OP-34 | Ziel: Phase 6 | Stand: offen | Alte Testmodus-Abschlüsse aus Phase 2 ohne `resting`/`paused_until`: Testdatenbank zurücksetzen oder kompatibel ableiten (Review Phase 3).
- OP-35 | Ziel: Phase 6 | Stand: offen | Stundenfenster bleibt bei einem Speicherfehler offen, statt mit einer Meldung zu schließen (Review-Runde 1/2, „später“).
- OP-36 | Ziel: Phase 6 | Stand: offen | „Vorbereiten“ in einem einzigen Speichervorgang (heute Aufgaben, dann Vorbereitung) (Review-Runde 1/2, „später“).
- OP-37 | Ziel: Phase 6 | Stand: offen | „Nur für mich“ im selben Schreibvorgang wie der Notiztext (heute danach; ein Absturz dazwischen lässt die Notiz sichtbar) (Review-Runde 1/2, „später“; mit OP-30).
- OP-38 | Ziel: Phase 6 | Stand: offen | Der alte Aufgabenweg (Schema 8, `saveTasks`/`TaskEditor`) kennt das Ende einer Zuordnung nicht; mit dem echten Datenbestand bis Phase 6 unverändert, bei der Umstellung auf das neue Modell mitziehen (Review-Runde 3).
- OP-55 | Ziel: Phase 6 | Stand: offen | Ein wiederhergestellter Entwurf (Notizfenster, nur außerhalb des Testmodus) gilt als „geladen“ beim Wiederherstellen; mit „Nur für mich“ auf echten Daten den geladenen Stand (`loadedStored`, `loadedPlan`, `fromPlanLoaded`) im Entwurf mitspeichern und beim Wiederherstellen verwenden, mit Test (Vorprüfung vor Runde 7; heute ohne Wirkung, echte Daten kennen keine Bereiche).
- OP-39 | Ziel: Phase 3 | Stand: erledigt | Stundenfenster für einen beendeten Unterricht ohne gespeicherte Stunde öffnen („Stunde nachtragen“). Entscheidung des Nutzers am 18.12.2026: Variante A, jetzt bauen; Knopf auf der beendeten Karte, öffnet den letzten Unterrichtstag vor dem Ende; `catchUpOffersTheLastLessonBeforeTheEnd`, UI `practice-lesson-flow` (Runde 3, eigene Durchsicht).
- OP-53 | Ziel: Phase 3 | Stand: verschoben | Nachgetragene Stunde (Tag vor der neuesten abgeschlossenen) im Verlauf nach Datum einsortieren, keine neue Übephase (Variante B). Entscheidung des Nutzers am 18.12.2026: erst PR #29 ohne neue Funktion reparieren und mergen, dann als eigener PR (Runde 4, Bilder angesehen).
- OP-54 | Ziel: Phase 3 | Stand: verschoben | Lehnt die zentrale Prüfung für Privates/Gelöschtes ein Speichern ab, bleibt das Fenster mit dem getippten Text offen und bietet „neu laden“ an (heute: Meldung, Eingabe verworfen). Entscheidung des Nutzers am 19.12.2026: neue Funktion, daher nach dem Merge als eigener PR (Review-Runde 6).
- OP-56 | Ziel: Phase 3 | Stand: verschoben | Der Türsteher lehnt zu streng ab: Hat eine Notiz schon eine private Stelle, wird auch eine harmlose Änderung anderswo am öffentlichen Teil als „inzwischen privat“ gewertet; die privaten Teile von geladenem und jetzigem Stand vergleichen statt jede Änderung abzulehnen, mit Test (Review-Runde 7, ChatGPT W1; sichere Richtung, nach Regel Y „Später“, nach dem Merge).
- OP-58 | Ziel: Phase 3 | Stand: verschoben | „Stunde daraus machen“ auf der Vorbereitungskarte bei Karten mit Aufgaben (Variante C, Entscheidung des Nutzers am 20.12.2026): über „Was war dran?“ ins Stundenfenster mit dem Angehakten und „dran“; Übernommenes verbraucht, der Rest bleibt Vorbereitung; „+ Stunde“ bleibt leer. Mit den Bildern zu klären: Hat die Stunde schon eine Notiz, wird der Text angehängt? Wohin führt der Knopf, wenn die Stunde der Vorbereitung schon über „+ Stunde“ abgeschlossen ist (abgeschlossene Stunde, weitere Stunde nach OP-59 oder die heutige)? Erscheint er nur, wo das Stundenfenster mit Aufgaben gilt (Einzelunterricht)? Entschieden 20.12.2026: Eine schon gespeicherte, offene Stunde des Tages öffnet „+ Stunde“ weiter mit ihrer Notiz (bleibt wie heute; ein UI-Schritt im OP-58-PR sichert es). Direkt nach dem Merge als eigener PR, zuerst Bilder; Akzeptanzfall Paul als Test (Review-Runde 9, ChatGPT B1).
- OP-59 | Ziel: Phase 3 | Stand: verschoben | Zweite Stunde am selben Tag (D-06, I-15): Ist die Stunde des Tages abgeschlossen, fragt „+ Stunde“ „Diese Stunde ansehen“ oder „Weitere Stunde anlegen“; eigene `lesson_entry`, eigene Notiz, eigener Abschluss mit neuer Übe-Runde (Rückmeldungen vom selben Tag werden zurückgesetzt, Entscheidung des Nutzers am 20.12.2026). Direkt nach dem Merge zusammen mit OP-58, zuerst Bilder; Test: zwei Stunden über die Oberfläche, zwei `entry_id`, zwei Notizen, zwei Verlaufseinträge; erneutes Öffnen der ersten erzeugt keine dritte (Review-Runde 9, ChatGPT B2).
- OP-60 | Ziel: Phase 3 | Stand: verschoben | „dran“ bleibt über den Stundenabschluss stehen, bis die Lehrkraft es entfernt (D-09): heute hängt die Markierung nur an der einzelnen Stunde, die nächste zeigt sie nicht. Entscheidung des Nutzers am 20.12.2026 (Variante B): im PR mit OP-58 und OP-59, weil dort festgelegt wird, welche Stunde welche Markierungen zeigt; mit den Bildern zu klären: Vorbereitung bei noch offener Stunde, zweite Stunde am Tag, ein abgehakter Punkt. Test: `dueMarkSurvivesLessonClosing` (Markierung bleibt; eine entfernte kommt nicht zurück) (Review-Runde 10, ChatGPT B3).
- OP-61 | Ziel: Phase 3 | Stand: verschoben | Eine Vorbereitung für heute zeigt schon vor der Stunde „Stunde … nicht abgeschlossen“ (`practiceCardInfo`, `unclosed`): der Hinweis erst ab Beginn der Stunde (wie bei der Planung). Entscheidung des Nutzers am 20.12.2026 (mit Variante B zu OP-60): im PR mit OP-58 und OP-59; Test: morgens eine Vorbereitung für heute, kein Hinweis; nach Beginn der Hinweis (Review-Runde 10, ChatGPT W2).
- OP-62 | Ziel: Phase 6 | Stand: offen | Türsteher und Schreiben in einer Transaktion (`BEGIN IMMEDIATE` oder erneutes Lesen im Schreib-Batch), bevor der Sync für das Schema 9 läuft: sonst kann der Sync zwischen Prüfung und Schreiben eine Stelle „Nur für mich“ eintragen, die das Fenster überschreibt. Heute nicht erreichbar (im Testmodus kein Sync, „Nur für mich“ nur im Testmodus). Test: zwei Verbindungen, Eingriff zwischen Prüfung und Schreiben (Review-Runde 10).
- OP-63 | Ziel: Phase 6 | Stand: offen | Wird im Konflikt eine Korrektur gewählt (`Practice::choose`), bekommt eine seit der Stunde erledigte private Aufgabe wieder den Stand der Stunde (öffentliche Aufgaben schon vorher so). Erreichbar erst mit dem Sync des Schemas 9 (zwei Geräte offline). Test: `choosingACorrectionKeepsAPrivateTaskFinishedSince` (Vorprüfung vor Runde 11).
- OP-64 | Ziel: Phase 3 | Stand: verschoben | Unter Windows erkennt `detail::startWorker` einen Thread nicht, der nicht startet (nur bei Ressourcenmangel; die Daten bleiben dann festgehalten, bis die App neu startet): ein `std::atomic<bool>`, das der Thread beim Start setzt, statt `isRunning()`. Leitplanke B „Später“: im PR direkt nach dem Merge; Test: `workThatCannotStartSaysSo` mit der Windows-Erkennung (Review-Runde 14, DeepSeek).
- OP-65 | Ziel: Phase 3 | Stand: verschoben | Eine verworfene Ordnerprüfung der Nextcloud läuft heute nur nach dem Testmodus erneut: zentral ein `maybeCheckFolder` nach `dataReplaced`, `deviceReset` und `testModeChanged`. Nur eine veraltete Anzeige. Leitplanke B „Später“; Test: Ordnerprüfung nach einem Zurücksetzen läuft neu (Review-Runde 14, DeepSeek).
- OP-66 | Ziel: Phase 3 | Stand: verschoben | `pick()` von `AppFileDialog` und `AppFolderDialog` läuft in keinem Test (der UI-Fall ruft `noteAsked()`, weil Qt 6.4 den Dialog offscreen nicht zweimal öffnen kann): eine Regel in `check-rules.py`, dass `pick()` erst `noteAsked()` und dann `open()` ruft, für beide Dateien, mit Gegentest. Leitplanke B „Später“ (Review-Runde 14, DeepSeek).
- OP-67 | Ziel: Phase 3 | Stand: verschoben | Eine Erinnerung, die im Pop-up der alten Daten im selben Augenblick wie der Wechsel abgehakt wird, hat noch ein Restfenster von Millisekunden: `ReminderAlert::acknowledge` bekommt die Datengeneration mit und tut bei einer anderen nichts. Leitplanke B „Später“; Test: abgehakt mit alter Generation löscht nichts (Review-Runde 14, DeepSeek).
- OP-68 | Ziel: Phase 3 | Stand: verschoben | Wird das Koppeln per WLAN nach einem Wechsel verworfen, nennt die Meldung nicht genau, was geschah („nochmals koppeln“): eigener Text. Leitplanke B „Später“; Test: UI-Schritt mit dem Text (Review-Runde 14, DeepSeek).
- OP-69 | Ziel: Phase 3 | Stand: verschoben | `tst_testmode` räumt Threads eines fehlgeschlagenen Testfalls nicht sicher auf (Wartende in `cleanup()`): `cleanup()` wartet auf laufende Arbeit, bevor der nächste Fall beginnt. Leitplanke B „Später“; Nachweis: Sabotage eines Falls lässt den nächsten nicht hängen (Review-Runde 14, ChatGPT W1).
- OP-70 | Ziel: Phase 3 | Stand: verschoben | Nichts stellt sicher, dass `SyncController::setPassword` über `inWorker` läuft und `replaceWithEmptyFromHeldWork` nur im Abschluss eines `inWorker` gerufen wird (kein Test-Binary bindet den Abgleich ein): eine Regel in `check-rules.py` mit Gegentest und ein Sabotagefall. Der Schaden selbst ist an der Quelle verhindert (`FolderSync::mayReplaceLocal`, `emptyFolderNeverReplacesTheData`). Leitplanke B „Später“ (Vorprüfung vor Runde 15).

## Phase 7 (Gruppen, Karten)

- OP-40 | Ziel: Phase 7 | Stand: offen | Gruppen „für alle“ (`own_fields`) (Bericht Phase 2 §8).
- OP-41 | Ziel: Phase 7 | Stand: offen | O-14 (Verbinden bei unterschiedlichen Einstellungen) vor Phase 7 als Frage an den Nutzer (Bericht Phase 2 §8).
- OP-42 | Ziel: Phase 7 | Stand: offen | Aufgaben, die nach dem Verbinden noch auf der alten Karte entstehen (Sync-Wettlauf) (Bericht Phase 2 §8).
- OP-43 | Ziel: Phase 7 | Stand: offen | `linkLessons`: übrige Grenzen des Unterrichtsbereichs (D-07) (Bericht Phase 2 §8, ChatGPT).
- OP-44 | Ziel: Phase 7 | Stand: offen | „Nur für mich“ in Gruppennotizen: alle Kopien gemeinsam (Review Phase 3).
- OP-45 | Ziel: Phase 7 | Stand: offen | Verlauf: doppelte Einträge bei inhaltsgleichen Enden einer beitretenden Karte (Review Phase 3).

## Phase 8 (Mehr Nutzer)

- OP-50 | Ziel: Phase 8 | Stand: offen | Tägliche Sicherung bei sehr großen Beständen in einen Arbeitsthread (Bericht Phase 1, P2).
- OP-51 | Ziel: Phase 8 | Stand: offen | Sichtbarer Hinweis bei dauerhaft scheiternder Sicherung (Bericht Phase 1, Entscheidung A).
- OP-52 | Ziel: Phase 8 | Stand: offen | `savePracticeLesson`: „gespeichert“ und „abgeschlossen“ getrennt zurückgeben, damit die Meldung genauer ist (Review Phase 3).
