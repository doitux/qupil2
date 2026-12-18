# Qupil 2 – Offene Punkte („später“)

Stand: 18.12.2026. **Verbindlich nach Leitlinien §4.7:** Jeder Punkt, der in einem Prüfbericht oder Review als
„später“ eingestuft wird, steht hier mit Nummer, Herkunft und Zielphase. Vor dem Start einer Phase liest der
ausführende Agent alle Punkte mit dieser Zielphase und nimmt sie in seine Aufgabenliste auf. Der Prüfbericht der
Phase nennt jeden davon mit Nummer und Stand (erledigt mit Test, oder verschoben mit Grund – dann entscheidet der
Nutzer). Die Regelprüfung (`tools/dev/check-rules.py`) schlägt fehl, wenn ein offener Punkt einer Phase in deren
Prüfbericht fehlt.

Format je Zeile: `- OP-NN | Ziel: Phase N | Stand: offen/erledigt/verschoben | Punkt (Herkunft)`.
Erledigte Punkte bleiben stehen (mit Commit oder Test), damit nachvollziehbar ist, wann und wie.

## Phase 3 (Lehrer-Oberfläche)

- OP-01 | Ziel: Phase 3 | Stand: erledigt | Das Stundenfenster arbeitet mit der `lesson_entry`-ID, nicht mit Karte und Datum (zwei Stunden an einem Tag, I-15) (Bericht Phase 2 §8, ChatGPT). Erst am 18.12. nach Rückfrage des Nutzers gefunden; `lessonWindowSavesIntoTheLessonItShowed`.
- OP-02 | Ziel: Phase 3 | Stand: erledigt | Keine neuen Aufgaben für eine beendete Unterrichtszuordnung (Bericht Phase 2, SubQ „`addTask` lässt ehemalige Mitgliedschaft zu“). Ebenfalls erst am 18.12. gefunden; `endedLessonGetsNoNewTasks`.

## Phase 4 (Schüler-App)

- OP-10 | Ziel: Phase 4 | Stand: offen | Ganz kaputte Kette (Kreis ohne klaren Stand davor): `currentState()` ist leer; die Schüler-App muss dann die letzte Schülerdatei stehen lassen, statt eine leere zu schreiben (Bericht Phase 2 §8).
- OP-11 | Ziel: Phase 4 | Stand: offen | Machbarkeitsfälle E (Schüler-App, 2 Fälle) als Abnahmetests (Bericht Phase 2 §7).
- OP-12 | Ziel: Phase 4 | Stand: offen | Rückmeldebalken an die aktive Runde binden (nach einem Konflikt nicht die Antwort einer verworfenen Fassung zeigen) (Review Phase 3).
- OP-13 | Ziel: Phase 4 | Stand: offen | Stufe „gar nicht“ (Practised 4) in der Schüler-App anbieten; alte Lehrer-Apps lesen sie nicht (Entscheidung 17.12.2026).

## Phase 5 (Archiv, PDF)

- OP-20 | Ziel: Phase 5 | Stand: offen | „Entkopplung ausstehend“ mit späterem neuem Versuch (D-33, `coupling.end_state`) (Bericht Phase 1, P1).
- OP-21 | Ziel: Phase 5 | Stand: offen | „Archivieren und löschen“ nutzt `Store::retire()` für Abschlüsse und Rückmeldungen; `retire()` an den Schüler binden (Bericht Phase 2 §8, SubQ).
- OP-22 | Ziel: Phase 5 | Stand: offen | Zwei PDF-Fassungen mit getrennter Ablage `content`/`internal_content` und gleicher Archivstand-Kennung (D-34) (Berichte Phase 1 und 2).
- OP-23 | Ziel: Phase 5 | Stand: offen | Ein älteres Gerät kann einen gekoppelten Schüler ohne die neue Prüfung löschen (Bericht Phase 1).

## Phase 6 (Produktive Freigabe)

- OP-30 | Ziel: Phase 6 | Stand: offen | „Nur für mich“ erst mit der Freischaltung, wenn alle Geräte neu sind; vorher alte „%%“ in echten Notizen und Planungen sicher maskieren (Entscheidung 18.12.2026 A, Review Phase 3).
- OP-31 | Ziel: Phase 6 | Stand: offen | Bestandsbericht in der Oberfläche abrufbar (Bericht Phase 1, P3).
- OP-32 | Ziel: Phase 6 | Stand: offen | `fsync` der Sicherung vor der echten Umstellung (Bericht Phase 1, SubQ).
- OP-33 | Ziel: Phase 6 | Stand: offen | `edited`/`source_task_id` und Übernahme der Beta-Aufgaben nach E1; Machbarkeitsfälle B (8) und C (3) als Abnahmetests (Bericht Phase 2 §7/§8).
- OP-34 | Ziel: Phase 6 | Stand: offen | Alte Testmodus-Abschlüsse aus Phase 2 ohne `resting`/`paused_until`: Testdatenbank zurücksetzen oder kompatibel ableiten (Review Phase 3).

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
