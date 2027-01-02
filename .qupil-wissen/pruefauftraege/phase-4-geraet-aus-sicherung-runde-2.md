# Prüfauftrag: Gerät aus einer Systemsicherung, Runde 2

**Stand: BEREIT – Code-Commit `b9e4b2e8`, geprüft auf `a38ceb93` (dazwischen nur ein Test und Unterlagen, danach nur Bericht, Unterlagen und diese Datei).** Bitte genau diesen Stand prüfen (oder den neuesten Stand des Branches, falls diese Datei dann einen neueren Commit nennt).

**Prüfauftrag: Qupil 2, Gerät aus einer Systemsicherung (OP-117), Restpunkte aus PR #33 (OP-127), lokale Werkzeuge mit Qt 6.8, vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `fix/device-from-a-backup`, Basis `main` (dort ist PR #33 gemergt).

**Dein Auftrag ist der gesamte neue und geänderte Code, in der Tiefe:** der vollständige Diff `main...fix/device-from-a-backup` (49 files changed, 2478 insertions(+), 190 deletions(-) beim Code-Commit). Dazu gehören C++ (`src/core/DeviceMark*`, `src/core/Database*`, `src/core/Store*`, `src/core/FolderSync*`, `src/core/WifiSession*`, `src/core/TakeOver.cpp`, `src/app/AppController*`, `src/app/ThisDevice*`, `src/app/DataService.cpp`, `src/app/DataServiceTasks.cpp`, `src/main.cpp`, `src/app/UiTest.cpp`), QML (`qml/editors/NewStudent.qml`), `CMakeLists.txt`, Tests (`tst_controllers`, `tst_core`, `tst_archive`, `tst_tasks`), Werkzeuge (`tools/dev/`), `docs/` und `.qupil-wissen`.

**Dieser PR ändert Wege auf echten Daten.** Der Prüfbericht `.qupil-wissen/pruefberichte/2027-01-02-phase-4-geraet-aus-sicherung.md` beschreibt, was sich ändert (§1), wie es gebaut ist (§2), die Vorprüfungen, **die Befunde aus Runde 1 mit Reparatur und Nachweis**, die Läufe (§4) und Fragen (§5).

**Seit Runde 1:** Die Blocker zur Kennung hatten eine gemeinsame Ursache und sind an einer Stelle behoben: Nummeriert und gesendet wird nur, wenn die Kennung sicher zu diesem Gerät gehört, und jede Nummer wird festgehalten, bevor sie hinausgeht. `Store::isAsBefore` ist entfernt. Bitte trotzdem den ganzen Diff prüfen, nicht nur die Reparaturen.

**Bitte gegen den Code prüfen und nicht als Befund melden, wenn es so ist:** Ein Gerät aus der Sicherung bekommt eine neue Kennung (Entscheidung vom 29.12.2026, Variante A). Jedes Gerät bekommt nach dem Update einmal eine neue, weil ein älteres Qupil nichts festgehalten hat. OP-128 nennt die bekannten Grenzen (WLAN-Kennung, Schüler-App, früher schon doppelt Nummeriertes, ein Datenordner an zwei Rechnern, ein ganz kopiertes System). Ein anderswo gelöschter Schüler kommt im Zweifel einmal zu oft zurück (OP-127 (1) und (2), wie auf `main`).

**Einstufung:** nach Leitplanke B und Ausstiegsregel Y (Leitlinien §4.4). **Freigabeblocker** ist, was bei normaler Nutzung passieren kann, auch mit Geräten nacheinander. In zentral abgesicherten Bereichen nur ein neuer Weg an der Absicherung vorbei. **Immer Blocker:** Privates beim Schüler (S4), verlorene gespeicherte Daten (S1), Testdaten in echten Daten oder umgekehrt, Gerätedaten durch leere ersetzt. Im Zweifel Blocker. Bitte schreibe die Regel dazu. Merge nach `main` ist keine Freigabe (§5.3).

Stellen, an denen ich selbst etwas vermute (zusätzliche Hinweise, **sie begrenzen den Umfang nicht**; am wertvollsten sind Befunde dort, wo ich nichts vermutet habe):
- **`Database::belongTo`, `settle`, `isSettled`, `transaction`, `AppController::belong`:** jeder Weg, auf dem Daten geöffnet, ersetzt, beschrieben oder abgeglichen werden; mehrere Verbindungen zugleich; Abbruch dazwischen; eine neue Kennung ohne Grund oder immer wieder; ein älteres Qupil danach.
- **`Store::changesOf`, `DeviceMark::noteSent`, `knowsSent`:** Geht etwas hinaus, ohne vorher festgehalten zu sein? Wird ein Abgleich zu Unrecht verweigert?
- **`giveNewDeviceId` (nie Gesendetes geht mit der neuen Kennung) und `Store::merge` (dieselbe Änderung unter zwei Kennungen):** Kommen alle Geräte zum selben Stand, auch nach dem Verdichten?
- **`DeviceMark`, `ThisDevice`:** Ist das Merkmal je System verlässlich? Bleibt die Datei wirklich aus Sicherungen heraus, auch beim Umzug direkt von Gerät zu Gerät?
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
