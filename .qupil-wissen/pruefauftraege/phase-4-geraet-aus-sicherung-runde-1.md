# Prüfauftrag: Gerät aus einer Systemsicherung, Runde 1

**Stand: BEREIT – Code-Commit `8f08aba7` (danach nur ein Import in `tools/dev/sabotage.py`, Bericht, Sabotage-Ausgabe und diese Datei).** Bitte genau diesen Stand prüfen (oder den neuesten Stand des Branches, falls diese Datei dann einen neueren Commit nennt).

**Prüfauftrag: Qupil 2, Gerät aus einer Systemsicherung (OP-117), Restpunkte aus PR #33 (OP-127), lokale Werkzeuge mit Qt 6.8, vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `fix/device-from-a-backup`, Basis `main` (dort ist PR #33 gemergt).

**Dein Auftrag ist der gesamte neue und geänderte Code, in der Tiefe:** der vollständige Diff `main...fix/device-from-a-backup` ( 40 files changed, 1351 insertions(+), 157 deletions(-) beim Code-Commit). Dazu gehören C++ (`src/core/DeviceMark*`, `src/core/Database*`, `src/core/Store*`, `src/app/AppController*`, `src/app/ThisDevice*`, `src/app/DataService.cpp`, `src/app/DataServiceTasks.cpp`, `src/main.cpp`, `src/app/UiTest.cpp`), `CMakeLists.txt`, Tests (`tst_controllers`, `tst_core`, `tst_archive`, `tst_tasks`), Werkzeuge (`tools/dev/`), `docs/` und `.qupil-wissen`.

**Dieser PR ändert Wege auf echten Daten.** Der Prüfbericht `.qupil-wissen/pruefberichte/2027-01-02-phase-4-geraet-aus-sicherung.md` beschreibt, was sich ändert (§1), wie es gebaut ist (§2), die beiden Vorprüfungen durch einen frischen Agenten, die Läufe (§4) und Fragen (§5).

**Bitte gegen den Code prüfen und nicht als Befund melden, wenn es so ist:** Ein Gerät aus der Sicherung bekommt eine neue Kennung (Entscheidung vom 29.12.2026, Variante A). Jedes Gerät bekommt nach dem Update einmal eine neue, weil ein älteres Qupil nichts festgehalten hat. OP-128 nennt die bekannten Grenzen (WLAN-Kennung, Schüler-App, früher schon doppelt Nummeriertes, ein Datenordner an zwei Rechnern).

**Einstufung:** nach Leitplanke B und Ausstiegsregel Y (Leitlinien §4.4). **Freigabeblocker** ist, was bei normaler Nutzung passieren kann, auch mit Geräten nacheinander. In zentral abgesicherten Bereichen nur ein neuer Weg an der Absicherung vorbei. **Immer Blocker:** Privates beim Schüler (S4), verlorene gespeicherte Daten (S1), Testdaten in echten Daten oder umgekehrt, Gerätedaten durch leere ersetzt. Im Zweifel Blocker. Bitte schreibe die Regel dazu. Merge nach `main` ist keine Freigabe (§5.3).

Stellen, an denen ich selbst etwas vermute (zusätzliche Hinweise, **sie begrenzen den Umfang nicht**; am wertvollsten sind Befunde dort, wo ich nichts vermutet habe):
- **`Database::belongTo`, `AppController::noteDeviceId`, `noteWritten`:** jeder Weg, auf dem Daten geöffnet oder ersetzt werden; Abbruch dazwischen; eine neue Kennung ohne Grund oder immer wieder; ein älteres Qupil danach.
- **`DeviceMark`, `ThisDevice`:** Ist das Merkmal je System verlässlich? Bleibt die Datei wirklich aus Sicherungen heraus, auch beim Umzug direkt von Gerät zu Gerät?
- **`Store::isAsBefore`, `wroteAfterDeletion`:** Wird eine echte Änderung für keine gehalten?
- **`saveTasks`, `addToProgramme`:** Gruppen, mehrere Geräte, Reihenfolge.
- **Werkzeuge:** Kann ein alter Bau als Prüfung des neuen Codes durchgehen oder ein Fehler verschluckt werden?

Bitte achte besonders auf:
- **Fachliche Richtigkeit** gegen `.qupil-wissen/projekt-entscheidungen.md` und die Roadmap.
- **Annahmen, die fast immer stimmen, aber nicht immer.**
- **Datenwege:** halbe Zustände, Abbruch mittendrin, fremde Daten, mehrere Einträge, jeder Zustand der Daten.
- **Sicherheitsgrenzen S1–S5** und die Grenze echte Daten / Testmodus.
- **Tests:** beweisen sie, was sie behaupten? Fehlen Gegenproben?
- **Abgleich mit den Leitlinien** und **Offene Punkte** im Bericht: stimmt beides?

**Stand der Prüfungen:** siehe Bericht §4.

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile, konkreter Ablauf, kleinste Korrektur, gezielter Test; Antworten auf die Fragen des Berichts; **am Ende**, welche Dateien du vollständig, teilweise oder nicht gelesen hast und ob du Tests oder CI selbst geprüft hast.
