# Prüfauftrag PR #29, Runde 12

**Stand: BEREIT – Code-Commit `6ef27daa` (danach nur Sabotage-Liste, Bericht und diese Datei).** Bitte genau diesen
Stand prüfen (oder den neuesten Stand des Branches, falls er neuer ist und diese Datei dann einen neueren Commit
nennt).

**Prüfauftrag: PR #29 (Qupil 2, Phase 3 Lehreroberfläche), vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `feature/phase-3-lehreroberflaeche`, PR #29, Basis `main`.

**Dein Auftrag ist der gesamte neue und geänderte Code, in der Tiefe:** der vollständige Diff
`main...feature/phase-3-lehreroberflaeche` (70 Dateien, rund +13600/−750 Zeilen; erzeugte Übersetzungsdateien in `i18n/`
kannst du überspringen). Dazu gehören C++ (`src/app/Practice*`, `DataService*`, `NoteFormat*`, `DocumentService.cpp`,
`UiTest*.cpp`), QML (`qml/pages/StudentDetail.qml`, `qml/editors/*`, `qml/components/*`, `qml/idea/*`, `qml/Main.qml`),
Tests (`tests/tst_practice_history.cpp` u. a.), Werkzeuge (`tools/dev/check-rules.py`, `test_check_rules.py`,
`sabotage.py`, `test_sabotage.py`, `sabotage-phase-3.json`), `docs/tasks-model.md` und `.qupil-wissen`.

Der Prüfbericht `.qupil-wissen/pruefberichte/2026-12-18-phase-3-lehreroberflaeche.md` beschreibt in §18 bis §26 die
Reparaturen der Runden 6 bis 10, in §28 die der Runde 11, im Abschnitt „Vorprüfung durch einen frischen Agenten“ die
Vorprüfung vor dieser Runde, in §29 die Läufe.

**Auf Wunsch des Nutzers zentral gelöst statt in einzelnen Speicherwegen:** Bevor die geöffneten Daten schließen, egal
warum (Testmodus an oder aus, auf dem Handy im Hintergrund; Wiederherstellen; Übernahme), sagt `Database::close()` es an
(`aboutToClose` → `AppController::dataClosing`); die App schließt dann alle Bearbeitungsfenster ohne zu speichern, macht
die Seiten Heute, Schüler und Termine neu und verwirft wartende Erinnerungen (`docs/tasks-model.md`, „When the open data
closes“). Die Korrektur baut ihren internen Stand vom Stand der Stunde aus auf und nimmt nur, was sie gibt (Abschnitt
„Corrections“). Bitte prüfe beides auf Wege, die daran vorbeigehen.

**Neu entschieden am 20.12.2026 (bitte nicht als fehlende Funktion melden, sondern prüfen, ob Konzept und Liste
stimmig sind):** „+ Stunde“ öffnet immer ohne Vorbereitungstext; eine Vorbereitung wird an ihrer Karte angewählt
(„Stunde daraus machen“ / „Notiz daraus machen“, OP-58). Eine zweite Stunde am selben Tag mit eigener Übe-Runde
kommt zusammen damit (OP-59). Dazu kommen „dran“ über den Stundenabschluss (D-09, OP-60) und der Hinweis „nicht abgeschlossen“ erst ab Beginn der Stunde (OP-61). Alles wird direkt nach dem Merge in einem eigenen PR gebaut, Bilder zuerst. Das
Gesamtkonzept (D-06, D-10, D-17, D-28, D-36, Paul §7.3) ist angepasst.

**Was sich grundsätzlich geändert hat (bitte gegen den Code prüfen):**
- **„Die letzte Änderung gewinnt“ bleibt** (Leitlinien §3). Es gibt **eine** Ausnahme an **einer** Stelle, den
  Türsteher `DataService::gateAllows` / `gateRefusal`: Ein Speichern einer Notiz oder Planung aus einem Fenster wird
  nur abgelehnt, wenn die Zeile selbst gelöscht ist, wenn sie (Testmodus) seit dem Laden eine Stelle „Nur für mich“
  bekam oder (Notiz) jetzt ganz „Nur für mich“ ist, beim Laden nicht, und anderen Text hat, oder wenn bei „für alle“
  eine andere Kopie solchen Text hat (Stelle oder Schalter), den das Fenster nicht zeigt. Alles andere wird überschrieben – das
  ist gewollt, kein Befund. `docs/tasks-model.md`, Abschnitt „The privacy gate“.
- **Ausstiegsregel Y** (Leitlinien §4.4, `.qupil-wissen/projekt-entscheidungen.md`): **Freigabeblocker** ist, was bei
  normaler Nutzung passieren kann, auch wenn Geräte nacheinander benutzt werden. Ein Fall, der nur eintritt, wenn zwei
  Geräte oder Fenster denselben Eintrag **gleichzeitig** offen haben und dazwischen gespeichert wird, ist **„Später“**
  (bekannte Grenze) – **außer** Privates gelangt zum Schüler (S4) oder gespeicherte Notizen gehen verloren (S1); dann
  bleibt es ein Blocker. Bitte stufe danach ein und schreibe beim Befund dazu, ob er gleichzeitig offene Fenster braucht.
- Bis zum Merge keine neue Funktion, nur Reparaturen (OP-53, OP-54, OP-56, OP-58 bis OP-61 nach dem Merge).

Stellen, an denen ich selbst etwas vermute (zusätzliche Hinweise, **sie begrenzen den Umfang nicht**; am
wertvollsten sind Befunde dort, wo ich nichts vermutet habe):
- **Türsteher:** Gibt es einen Schreibweg für Notizen oder Planungen aus einem Fenster, der nicht durch ihn geht?
  Übergibt jedes Fenster den Text so, wie es ihn geladen hat? Die Regelprüfung (`check_gate`) verlangt den Aufruf vor
  dem ersten Schreiben und die Zahl der QML-Argumente; ob das letzte Argument wirklich der geladene Text ist, sichern
  Sabotagefälle je Fenster.
- **Echte Daten (Schema 8):** Außer der Ablehnung gelöschter Zeilen soll sich nichts ändern.
- **Kopien:** `sourceNowPrivate` (Kopie einer Notiz, „Planen“ aus einer Notiz), `keepNotePrivate` bei mehreren Kopien.
- **Konfliktwahl und Pausenende** (`Practice::choose`): offene Pause der gewählten Fassung, alte Abschlüsse ohne Angabe.
- **Tabelle der Schreibwege** (`docs/tasks-model.md`): Stimmt jede Angabe?
- **Korrektur** (`Practice::correct`): öffentlicher und interner Stand „wie gegeben“ (I-24) – in jedem Fall, den der Verlauf, `canReopen` und der Schüler sehen? `docs/tasks-model.md`, Abschnitt „Corrections“.
- **Wechsel der Daten:** Gibt es ein Fenster, eine Seite oder einen Dialog, der nach einem Wechsel noch in die andere Datenbank schreiben kann?
- **Tastatur:** Gibt es im Stundenfenster, auf der Schülerkarte oder im Verlauf noch etwas, das nur per Tippen geht?

Bitte achte besonders auf:
- **Fachliche Richtigkeit** gegen `.qupil-wissen/projekt-entscheidungen.md`, das Gesamtkonzept (D-01 bis D-36,
  I-01 bis I-29) und die Roadmap der Phase.
- **Datenwege:** halbe Zustände, Abbruch mittendrin, fremde Daten, mehrere Einträge, jeder Zustand der Daten.
- **Sicherheitsgrenzen S1–S5** (Leitlinien), eingestuft nach Ausstiegsregel Y.
- **Grenze echte Daten / Testmodus.**
- **Oberfläche:** Handy und Tablet, mit und ohne Bildschirmtastatur, Barrierefreiheit, alle vier Sprachen (Lehrer-
  Oberfläche auf Deutsch: „Sie“).
- **Tests:** beweisen sie, was sie behaupten? Fehlen Gegenproben?
- **Abgleich mit den Leitlinien** im Bericht: stimmt er?
- **Offene Punkte** (`.qupil-wissen/themen/qupil2-offene-punkte.md`) dieser Phase (OP-01 bis OP-05 und OP-39
  erledigt, OP-53, OP-54, OP-56, OP-58, OP-59, OP-60 und OP-61 nach dem Merge; OP-57 für Phase 4; OP-62 und OP-63 für Phase 6): stimmt das?

**Stand der CI auf dem Code-Commit:** auf `6ef27daa` Push- und PR-Lauf je: Desktop (Linux, Windows, macOS,
Sanitizer, Project rules streng mit Gegentests), Mobile (TestFlight-Textlänge, iOS, Android) und Übersetzungen grün.
Sabotage: ein voller Lauf aller 151 Fälle auf `263cf13f`, alle 151 erkannt; `6ef27daa` bringt nur einen Test dazu
(Bericht §29, auch zum roten Regel-Job auf `263cf13f`).

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile, konkreter
Ablauf (mit Angabe, ob gleichzeitig offene Fenster nötig sind), kleinste Korrektur, gezielter Test; Antworten auf die
Fragen des Berichts; **am Ende**, welche Dateien du vollständig, teilweise oder nicht gelesen hast und ob du Tests
oder CI selbst geprüft hast.
