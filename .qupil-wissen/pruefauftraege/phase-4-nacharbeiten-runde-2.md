# Prüfauftrag PR #33, Runde 2

**Stand: BEREIT – Code-Commit `7e8b2e7b` (danach nur Tests, Sabotagefälle, Bericht, Sabotage-Ausgabe, offene Punkte und diese Datei).** Bitte genau diesen Stand prüfen (oder den neuesten Stand des Branches, falls diese Datei dann einen neueren Commit nennt).

**Prüfauftrag: PR #33 (Qupil 2, Nacharbeiten zu Phase 4), vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `fix/archive-and-forms`, PR #33, Basis `main` (dort ist PR #32 gemergt).

**Dein Auftrag ist der gesamte neue und geänderte Code, in der Tiefe:** der vollständige Diff `main...fix/archive-and-forms` (55 Dateien, 3750 neue und 346 entfernte Zeilen, ohne `i18n/`; erzeugte Übersetzungsdateien in `i18n/` kannst du überspringen). Dazu gehören C++ (`src/core/Store*`, `src/core/Database.cpp`, `src/core/FolderSync*`, `src/core/WifiSession*`, `src/app/DataService*`, `DocumentService*`, `ArchiveFormat*`, `NoteFormat.cpp`, `BookletService.cpp`, `AppController*`, `SyncController.cpp`, `WifiController.cpp`, `UiTest.cpp`), QML (`qml/components/Sheet.qml`, `qml/editors/*`, `qml/pages/StudentForm.qml`, `StudentDetail.qml`, `EventDetail.qml`, `qml/Main.qml`), Tests (`tst_core`, `tst_archive`, `tst_tasks`, `tst_controllers`, `tst_notes`), Werkzeuge (`tools/dev/check-rules.py`, `test_check_rules.py`, Sabotagelisten), `docs/sync.md` und `.qupil-wissen`.

**Dieser PR ändert Wege auf echten Daten.** Der Prüfbericht `.qupil-wissen/pruefberichte/2026-12-29-phase-4-nacharbeiten.md` beschreibt, was sich ändert (§1), wie es gebaut ist (§2), Prüfrunde 1 und die Vorprüfung durch einen frischen Agenten mit allen Reparaturen, die Läufe (§4) und Fragen (§5).

**Bitte gegen den Code prüfen und nicht als Befund melden, wenn es so ist:** „Die letzte Änderung gewinnt“ bleibt. Dass ein gelöschter Schüler wieder auftaucht, wenn ein anderes Gerät noch etwas zu ihm hatte, ist entschieden (29.12.2026, Variante A), ebenso, dass vergangene Programme Stück und Name behalten (28.12.2026, Variante A). OP-115, OP-116, OP-117 und OP-118 sind bekannt; OP-117 bekommt einen eigenen PR direkt nach diesem. Dass ein Fenster nach einer Ablehnung der zentralen Prüfung schließt, ist OP-54 (eigener PR, Entscheidung vom 19.12.2026).

**Einstufung:** nach Leitplanke B und Ausstiegsregel Y (Leitlinien §4.4). **Freigabeblocker** ist, was bei normaler Nutzung passieren kann, auch mit Geräten nacheinander. In zentral abgesicherten Bereichen nur ein neuer Weg an der Absicherung vorbei. **Immer Blocker:** Privates beim Schüler (S4), verlorene gespeicherte Notizen (S1), Testdaten in echten Daten oder umgekehrt, Gerätedaten durch leere ersetzt. Im Zweifel Blocker. Bitte schreibe die Regel dazu. Merge nach `main` ist keine Freigabe (§5.3).

Stellen, an denen ich selbst etwas vermute (zusätzliche Hinweise, **sie begrenzen den Umfang nicht**; am wertvollsten sind Befunde dort, wo ich nichts vermutet habe):
- **Zurückholen (`mayBeHidden`, `bringBackHidden`):** Reihenfolge der Dateien im Ordner, drei Geräte, ein älteres Qupil darunter, erster Abgleich, Ersetzen und Wiederherstellen, abgebrochener Abgleich. Holt es jemanden zu Unrecht, übersieht es etwas, läuft es im Kreis?
- **Laufende Nummer (`nextLocalSeq`):** App und Abgleich schreiben beide eigene Änderungen. Gibt es noch etwas, das eine Verbindung im Speicher hält und die andere nicht kennt?
- **Formulare (`changedFields`, `saveLesson`, `saveTasks`):** Wird eine Änderung des Nutzers nicht erkannt (Vorgaben, leere Werte, Zahlen, Schalter)? Stimmt der Unterricht, wenn Teilnehmer auf zwei Geräten geändert wurden?
- **Unverändertes (`writeChanged`, `finishPlan`, `textToSave`, `dayToSave`, Entwürfe):** Gibt es noch ein Fenster, das etwas zurückschreibt, das niemand geändert hat, oder eine Änderung, die still nicht gespeichert wird?
- **`gone_with`:** Kommt etwas bewusst Gelöschtes zurück, oder bleibt etwas anderes versteckt?
- **`NoteFormat::isHtml`:** Alte Notizen aus Qupil 1.x, die nicht mehr als HTML erkannt werden, oder Text, der es noch wird?
- **`notSaved`:** Speichert ein zweiter Versuch doppelt? Lässt sich jedes Fenster schließen?
- **Programme (`keepProgrammes`, `event`):** falsche oder fehlende Namen, Gruppenstücke, zwei Geräte, ein älteres Qupil dabei?
- **Archiv (`storeArchive`, `contentOnly`):** Gilt Verschiedenes als gleich? Fehlt nach Archivieren und Löschen auf zwei Geräten je ein Eintrag?

Bitte achte besonders auf:
- **Fachliche Richtigkeit** gegen `.qupil-wissen/projekt-entscheidungen.md` und die Roadmap.
- **Annahmen, die fast immer stimmen, aber nicht immer.**
- **Datenwege:** halbe Zustände, Abbruch mittendrin, fremde Daten, mehrere Einträge, jeder Zustand der Daten.
- **Sicherheitsgrenzen S1–S5** und die Grenze echte Daten / Testmodus.
- **Oberfläche:** Handy und Tablet, Barrierefreiheit, alle vier Sprachen.
- **Tests:** beweisen sie, was sie behaupten? Fehlen Gegenproben?
- **Abgleich mit den Leitlinien** und **Offene Punkte** im Bericht: stimmt beides?

**Stand der Prüfungen:** Regeln, Build und alle Testprogramme aus `check-all.sh` grün, die 35 UI-Fälle je Handy und breit danach in vier kürzeren Reihen ebenso (Grund im Bericht, §4). Sabotage Phase 4: 351 von 351 erkannt auf dem Code von `7e8b2e7b`: 346 im vollen Lauf. Fünf schlugen dort nicht richtig an und werden nach geschärften Tests einzeln wiederholt erkannt (`54250002`, `8c64e296`): Eine Störung passte nicht mehr zum neuen Code. „Vor Beginn gelöscht“ lag mit zwei Stunden Abstand spät am Abend am nächsten Tag und bewies nichts, jetzt sind es Minuten. Bei drei Störungen fing eine zweite Absicherung den Fehler auf; die Tests zeigen jetzt den Fall, für den es die Stelle braucht (`.qupil-wissen/pruefberichte/2026-12-24-phase-4-sabotage.txt`). Phase 3: 306 von 306 erkannt auf `7e8b2e7b`, alle im vollen Lauf (`.qupil-wissen/pruefberichte/2026-12-24-phase-3-sabotage-phase-4.txt`). CI auf dem Code-Commit grün außer macOS: Dafür war bei GitHub kein Mac frei, es zählt der Lauf auf dem letzten Commit des PRs (gleicher App-Code).

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile, konkreter Ablauf (mit Angabe, ob gleichzeitig offene Fenster nötig sind), kleinste Korrektur, gezielter Test; Antworten auf die Fragen des Berichts; **am Ende**, welche Dateien du vollständig, teilweise oder nicht gelesen hast und ob du Tests oder CI selbst geprüft hast.
