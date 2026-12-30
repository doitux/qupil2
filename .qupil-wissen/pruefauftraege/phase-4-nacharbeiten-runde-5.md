# Prüfauftrag PR #33, Runde 5

**Stand: BEREIT – Code-Commit `036ada93` (danach nur geschärfte Tests (`78ae04dd`), Bericht, Sabotage-Ausgabe und diese Datei).** Bitte genau diesen Stand prüfen (oder den neuesten Stand des Branches, falls diese Datei dann einen neueren Commit nennt).

**Prüfauftrag: PR #33 (Qupil 2, Nacharbeiten zu Phase 4), vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `fix/archive-and-forms`, PR #33, Basis `main` (dort ist PR #32 gemergt).

**Dein Auftrag ist der gesamte neue und geänderte Code, in der Tiefe:** der vollständige Diff `main...fix/archive-and-forms` (66 Dateien, 7611 neue und 428 entfernte Zeilen, ohne `i18n/`; erzeugte Übersetzungsdateien in `i18n/` kannst du überspringen). Dazu gehören C++ (`src/core/Store*`, `src/core/Schema*`, `src/core/Database.cpp`, `src/core/FolderSync*`, `src/core/WifiSession*`, `src/app/DataService*`, `DocumentService*`, `ArchiveFormat*`, `NoteFormat.cpp`, `BookletService.cpp`, `AppController*`, `SyncController.cpp`, `WifiController.cpp`, `UiTest.cpp`), QML (`qml/components/Sheet.qml`, `TaskLessonCard.qml`, `qml/editors/*`, `qml/pages/StudentForm.qml`, `StudentDetail.qml`, `EventDetail.qml`, `qml/Main.qml`), Tests (`tst_core`, `tst_archive`, `tst_tasks`, `tst_controllers`, `tst_notes`), Werkzeuge (`tools/dev/check-rules.py`, `test_check_rules.py`, Sabotagelisten), `docs/sync.md` und `.qupil-wissen`.

**Dieser PR ändert Wege auf echten Daten.** Der Prüfbericht `.qupil-wissen/pruefberichte/2026-12-29-phase-4-nacharbeiten.md` beschreibt, was sich ändert (§1), wie es gebaut ist (§2), die Prüfrunden 1 bis 4 und die Vorprüfung durch einen frischen Agenten mit allen Reparaturen, die Läufe (§4) und Fragen (§5).

**Bitte gegen den Code prüfen und nicht als Befund melden, wenn es so ist:** „Die letzte Änderung gewinnt“ bleibt. Dass ein gelöschter Schüler wieder auftaucht, wenn ein anderes Gerät noch etwas zu ihm hatte, ist entschieden (29.12.2026, Variante A), auch wenn nur das Ende des Unterrichts fehlte; dasselbe für eine gelöschte Veranstaltung (30.12.2026, Variante A). Dass nach zwei verschiedenen Schülerwechseln zwei Schüler in einem Einzelunterricht stehen, bis die Lehrkraft den richtigen antippt, ist entschieden (30.12.2026, Variante A, OP-119); ebenso, dass vergangene Programme Stück und Name behalten (28.12.2026, Variante A). OP-115 bis OP-121 sind bekannt (OP-121: Gelöschtes wird nur markiert, das endgültige Entfernen kommt vor der Freigabe); OP-120 (Anhängen an eine Planung oder Notiz, die ein anderes Gerät auch geändert hat) ist dem Nutzer vorgelegt und entschieden (30.12.2026, Variante A: gelöst im Aufräumschritt vor Phase 5); OP-117 bekommt einen eigenen PR direkt nach diesem. Dass ein Fenster nach einer Ablehnung der zentralen Prüfung schließt, ist OP-54 (eigener PR, Entscheidung vom 19.12.2026).

**Einstufung:** nach Leitplanke B und Ausstiegsregel Y (Leitlinien §4.4). **Freigabeblocker** ist, was bei normaler Nutzung passieren kann, auch mit Geräten nacheinander. In zentral abgesicherten Bereichen nur ein neuer Weg an der Absicherung vorbei. **Immer Blocker:** Privates beim Schüler (S4), verlorene gespeicherte Notizen (S1), Testdaten in echten Daten oder umgekehrt, Gerätedaten durch leere ersetzt. Im Zweifel Blocker. Bitte schreibe die Regel dazu. Merge nach `main` ist keine Freigabe (§5.3).

Stellen, an denen ich selbst etwas vermute (zusätzliche Hinweise, **sie begrenzen den Umfang nicht**; am wertvollsten sind Befunde dort, wo ich nichts vermutet habe):
- **Zurückholen (`mayBeHidden`, `bringBackHidden`):** Reihenfolge der Dateien im Ordner, drei Geräte, ein älteres Qupil darunter, erster Abgleich, Ersetzen und Wiederherstellen, abgebrochener Abgleich. Holt es jemanden zu Unrecht, übersieht es etwas, läuft es im Kreis?
- **Was zählt (`Schema::archived`, `shownInArchive`, `moved/…`):** Gibt es noch etwas, das mit einem Schüler, einem Unterricht oder einer Veranstaltung verschwindet und in keinem Archiv steht? Kommt jemand zurück, obwohl niemand etwas geändert hat?
- **Veranstaltungen (`late/…`, `event/…`, `plays/…`, `eventBack`, `removedWithEvent`):** Das Programm bleibt jetzt unter der gelöschten Veranstaltung. Liest oder ändert es noch jemand, ohne nach der Veranstaltung zu fragen? Drei Geräte, getrennte Pakete, ein älteres Qupil in beiden Rollen, Schüler und Veranstaltung beide gelöscht.
- **Erster Abgleich (`beginSync`):** Gilt ein Gerät noch zu Unrecht als neu oder als bekannt?
- **Namen im vergangenen Programm (`performers`):** falsche, fehlende oder bewusst entfernte Mitspieler?
- **Übernommene Planungen (`rememberTakenOver`, `planNext`):** Geht noch ein Punkt verloren, kommt eine bewusst gelöschte Planung zurück, wird etwas Privates öffentlich?
- **Speichern über `saveForm`:** Fragt es zu oft oder zu selten? Lässt sich danach speichern?
- **Zusammengehörende Felder (`Schema::together`, `saysToo`):** Fehlt eine Gruppe, oder ist eine zu weit und nimmt eine eigene Angabe mit?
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

**Stand der Prüfungen:** Regeln, Build, alle Testprogramme aus `check-all.sh` und die 38 UI-Fälle je Handy und breit grün. **Sabotage: In dieser Runde nur die betroffenen Fälle** (Entscheidung des Nutzers vom 30.12.2026 für Runde 3, hier ebenso angewendet): Phase 4 79 von 79 erkannt, Phase 3 3 von 3 erkannt (`.qupil-wissen/pruefberichte/2026-12-30-sabotage-runde-5.txt`). Beide Listen (430 und 306) laufen einmal vollständig vor dem Merge; das ist deshalb bitte kein Befund. CI auf dem Code-Commit: Regeln, Linux, Sanitizer, Windows, macOS, Android, iOS (build check) und Textlänge grün. Einer der beiden Sanitizer-Läufe war rot: `bookletContent` sucht die Telefonnummer „0123“ im Übeheft und traf zufällig die Ziffern einer Kennung; der Test sucht jetzt etwas Eindeutiges.

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile, konkreter Ablauf (mit Angabe, ob gleichzeitig offene Fenster nötig sind), kleinste Korrektur, gezielter Test; Antworten auf die Fragen des Berichts; **am Ende**, welche Dateien du vollständig, teilweise oder nicht gelesen hast und ob du Tests oder CI selbst geprüft hast.
