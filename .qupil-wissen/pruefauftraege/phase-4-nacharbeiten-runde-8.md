# Prüfauftrag PR #33, Runde 8

**Stand: BEREIT – Code-Commit `bc29b17e` (danach nur geschärfte Tests und ein Kommentar (`a67156d6`), Bericht, Sabotage-Ausgabe und diese Datei).** Bitte genau diesen Stand prüfen (oder den neuesten Stand des Branches, falls diese Datei dann einen neueren Commit nennt).

**Prüfauftrag: PR #33 (Qupil 2, Nacharbeiten zu Phase 4), vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `fix/archive-and-forms`, PR #33, Basis `main` (dort ist PR #32 gemergt).

**Dein Auftrag ist der gesamte neue und geänderte Code, in der Tiefe:** der vollständige Diff `main...fix/archive-and-forms` (74 Dateien, 9955 neue und 517 entfernte Zeilen, ohne `i18n/`; erzeugte Übersetzungsdateien in `i18n/` kannst du überspringen). Dazu gehören C++ (`src/core/Store*`, `src/core/Schema*`, `src/core/Database.cpp`, `src/core/FolderSync*`, `src/core/WifiSession*`, `src/app/DataService*`, `DocumentService*`, `ArchiveFormat*`, `NoteFormat.cpp`, `BookletService.cpp`, `AppController*`, `SyncController.cpp`, `WifiController.cpp`, `UiTest.cpp`), QML (`qml/components/Sheet.qml`, `TaskLessonCard.qml`, `qml/editors/*`, `qml/pages/StudentForm.qml`, `StudentDetail.qml`, `EventDetail.qml`, `qml/Main.qml`), Tests (`tst_core`, `tst_archive`, `tst_tasks`, `tst_controllers`, `tst_notes`), Werkzeuge (`tools/dev/check-rules.py`, `test_check_rules.py`, Sabotagelisten), `docs/sync.md` und `.qupil-wissen`.

**Dieser PR ändert Wege auf echten Daten.** Der Prüfbericht `.qupil-wissen/pruefberichte/2026-12-29-phase-4-nacharbeiten.md` beschreibt, was sich ändert (§1), wie es gebaut ist (§2), die Prüfrunden 1 bis 7 und die Vorprüfung durch einen frischen Agenten mit allen Reparaturen, die Läufe (§4) und Fragen (§5).

**Bitte gegen den Code prüfen und nicht als Befund melden, wenn es so ist:** „Die letzte Änderung gewinnt“ bleibt. Dass ein gelöschter Schüler wieder auftaucht, wenn ein anderes Gerät noch etwas zu ihm hatte, ist entschieden (29.12.2026, Variante A), auch wenn nur das Ende des Unterrichts fehlte; dasselbe für eine gelöschte Veranstaltung (30.12.2026, Variante A). Dass nach zwei verschiedenen Schülerwechseln zwei Schüler in einem Einzelunterricht stehen, bis die Lehrkraft den richtigen antippt, ist entschieden (30.12.2026, Variante A, OP-119); ebenso, dass vergangene Programme Stück und Name behalten (28.12.2026, Variante A). Was ein Qupil von vor diesem PR gelöscht hat, bleibt gelöscht; daran wird nichts mehr erkannt oder geraten (31.12.2026, Variante A, OP-119). „Für alle“ meint, wer jetzt in der Gruppe ist; was bei Ehemaligen steht, bleibt (31.12.2026, Variante A). Bei Vorhandenem zählt das Fenster, wer den Eintrag hat; wer später dazukam, bekommt nichts Altes (31.12.2026, Variante A). Der Punkt eines vergangenen Programms bleibt derselbe Datensatz, auch wenn der Schüler gelöscht wird; dass ein Qupil von vor diesem PR ihn mitnehmen kann, ist entschieden (31.12.2026, Variante A, OP-119). OP-115 bis OP-126 sind bekannt (OP-125 und OP-126: größere Umbauten, die im Aufräumschritt vorgeschlagen werden) (OP-121: Gelöschtes wird nur markiert, das endgültige Entfernen kommt vor der Freigabe); OP-120 (Anhängen an eine Planung oder Notiz, die ein anderes Gerät auch geändert hat) ist dem Nutzer vorgelegt und entschieden (30.12.2026, Variante A: gelöst im Aufräumschritt vor Phase 5); OP-117 bekommt einen eigenen PR direkt nach diesem. Dass ein Fenster nach einer Ablehnung der zentralen Prüfung schließt, ist OP-54 (eigener PR, Entscheidung vom 19.12.2026).

**Einstufung:** nach Leitplanke B und Ausstiegsregel Y (Leitlinien §4.4). **Freigabeblocker** ist, was bei normaler Nutzung passieren kann, auch mit Geräten nacheinander. In zentral abgesicherten Bereichen nur ein neuer Weg an der Absicherung vorbei. **Immer Blocker:** Privates beim Schüler (S4), verlorene gespeicherte Notizen (S1), Testdaten in echten Daten oder umgekehrt, Gerätedaten durch leere ersetzt. Im Zweifel Blocker. Bitte schreibe die Regel dazu. Merge nach `main` ist keine Freigabe (§5.3).

Stellen, an denen ich selbst etwas vermute (zusätzliche Hinweise, **sie begrenzen den Umfang nicht**; am wertvollsten sind Befunde dort, wo ich nichts vermutet habe):
- **Zurückholen (`mayBeHidden`, `bringBackHidden`):** Reihenfolge der Dateien im Ordner, drei Geräte, ein älteres Qupil darunter, erster Abgleich, Ersetzen und Wiederherstellen, abgebrochener Abgleich. Holt es jemanden zu Unrecht, übersieht es etwas, läuft es im Kreis?
- **Was zählt (`Schema::archived`, `shownInArchive`, `moved/…`):** Gibt es noch etwas, das mit einem Schüler, einem Unterricht oder einer Veranstaltung verschwindet und in keinem Archiv steht? Kommt jemand zurück, obwohl niemand etwas geändert hat?
- **`deleted` = 1 oder 2 (`Store::Whole`, neu seit Runde 6):** Vergleicht noch etwas genau mit 1? Geht die 2 verloren, oder trifft sie beim Abgleich ungünstig auf eine 1? Zurückholen und noch einmal löschen.
- **Veranstaltungen (`late/…`, `plays/…`, `eventBack`):** Das Programm bleibt unter der gelöschten Veranstaltung. Liest oder ändert es noch jemand, ohne nach der Veranstaltung zu fragen? Drei Geräte, getrennte Pakete, Schüler und Veranstaltung beide gelöscht.
- **Offene Seiten und Fenster:** Arbeitet noch eine Aktion wie `setEventState` auf etwas weiter, das inzwischen anderswo gelöscht wurde?
- **Aus einem Zustand auf eine Absicht geschlossen (die häufigste Ursache der letzten Runden):** etwas fehlt in einer Liste, ein Grund wurde früher vorgemerkt und gilt später nicht mehr, ein Verweis nennt nur eine von mehreren Kopien, ein Feld fehlt in „was zählt“. Gibt es noch eine solche Stelle, auch mit nur einem Gerät (ändern und im selben Fenster abhaken, löschen oder verschieben)?
- **Erster Abgleich (`beginSync`):** Gilt ein Gerät noch zu Unrecht als neu oder als bekannt?
- **Vergangene Programme (`programmeRow`, `performers`, `playedAt`, `putOff`):** falsche, fehlende oder bewusst entfernte Mitspieler? Wieder geöffnete, verschobene oder noch einmal abgeschlossene Veranstaltungen? Seit dieser Runde bleibt ein Punkt, dessen Stück gelöscht ist, unter der Veranstaltung und wird nur nicht gezeigt: Zählt, zeigt oder verschiebt ihn noch etwas?
- **Gruppen (`groupCopies`, `everyCopy`, `reached`, `saveTasks`):** Stimmt überall, was das Fenster sagt, mit dem überein, was Speichern und Löschen tun? Eine Kopie fehlt bei einem, ist bei einem erledigt, einer ist neu oder gegangen.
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

**Stand der Prüfungen:** Regeln, Build, alle Testprogramme aus `check-all.sh` und die 41 UI-Fälle je Handy und breit grün. **Sabotage: In dieser Runde nur die betroffenen Fälle** (Entscheidung des Nutzers vom 30.12.2026 für Runde 3, hier ebenso angewendet): Phase 4 46 von 46 erkannt, Phase 3 12 von 12 erkannt (`.qupil-wissen/pruefberichte/2026-12-31-sabotage-runde-8.txt`). Beide Listen (475 und 306) laufen einmal vollständig vor dem Merge; das ist deshalb bitte kein Befund. CI auf dem Code-Commit: alles grün: Regeln, Sanitizer, Linux, Windows, macOS, iOS (build check), Textlänge und Android. Von den zwei gleichen Android-Läufen brach einer ab, weil der Maven-Server Downloads ablehnte (429), der andere ist grün. Der letzte Commit ändert nur Tests, einen Kommentar und Unterlagen; sein Lauf steht im PR.

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile, konkreter Ablauf (mit Angabe, ob gleichzeitig offene Fenster nötig sind), kleinste Korrektur, gezielter Test; Antworten auf die Fragen des Berichts; **am Ende**, welche Dateien du vollständig, teilweise oder nicht gelesen hast und ob du Tests oder CI selbst geprüft hast.
