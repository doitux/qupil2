# Prüfauftrag PR #29, Runde 16

**Stand: BEREIT – Code-Commit `42a67770` (danach nur Bericht, Sabotage-Ausgabe und diese Datei).** Bitte genau diesen
Stand prüfen (oder den neuesten Stand des Branches, falls er neuer ist und diese Datei dann einen neueren Commit
nennt).

**Prüfauftrag: PR #29 (Qupil 2, Phase 3 Lehreroberfläche), vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `feature/phase-3-lehreroberflaeche`, PR #29, Basis `main`.

**Dein Auftrag ist der gesamte neue und geänderte Code, in der Tiefe:** der vollständige Diff
`main...feature/phase-3-lehreroberflaeche` (106 Dateien, rund +15300/−900 Zeilen ohne `i18n/`; erzeugte Übersetzungsdateien in `i18n/`
kannst du überspringen). Dazu gehören C++ (`src/app/Practice*`, `DataService*`, `NoteFormat*`, `DocumentService.cpp`,
`UiTest*.cpp`), QML (`qml/pages/StudentDetail.qml`, `qml/editors/*`, `qml/components/*`, `qml/idea/*`, `qml/Main.qml`),
Tests (`tests/tst_practice_history.cpp` u. a.), Werkzeuge (`tools/dev/check-rules.py`, `test_check_rules.py`,
`sabotage.py`, `test_sabotage.py`, `sabotage-phase-3.json`), `docs/tasks-model.md` und `.qupil-wissen`.

Der Prüfbericht `.qupil-wissen/pruefberichte/2026-12-18-phase-3-lehreroberflaeche.md` beschreibt in §18 bis §34 die
Reparaturen der Runden 6 bis 14, in §36 die der Runde 15 und die Vorprüfungen vor dieser Runde (vier Blicke; drei
Blocker gefunden und behoben, der vierte Blick keinen), in §37 die Läufe.

**Was Runde 15 geändert hat (bitte besonders tief prüfen):** Beide fanden: „Durch die Daten aus der Nextcloud ersetzen“
leerte die Daten des Geräts, bevor der Ordner gelesen war. Entscheidung des Nutzers: **erst laden, dann tauschen.**
- `FolderSync::loadInto` lädt den ganzen Ordner mit demselben Lauf wie jeder Abgleich, aber nur lesend (nichts wird in
  den Ordner geschrieben), in eine neue Datenbank `work/from-folder.db`. Vollständig ist das nur, wenn der Lauf ohne
  Fehler endet und Schüler, Stunden oder Termine ankommen (nicht nur Standardlisten).
- Nur dann setzt `AppController::replaceWithLoadedFromHeldWork` genau diese Datei an die Stelle der Daten: geprüfte
  Sicherung zuerst, Tausch alles oder nichts (`TakeOver::swapInto`), nur aus der Arbeit, die die Daten festhält (genau
  ihre eigene Sperre: ohne Sperre und neben einer zweiten abgelehnt), und nur, wenn hier während des Ladens nichts
  geändert wurde (`ownChanges`).
- Sonst: nichts ersetzt, nichts beigetreten, Meldung, die Frage vor dem Beitreten bleibt.
- **Über WLAN genauso** (das stand schon auf `main` falsch; Entscheidung des Nutzers, es hier mitzumachen):
  `WifiSync::loadInto`, `WifiController::replaceByPeer`.
- Die Vorprüfung `FolderSync::content` und das Ersetzen durch eine leere Datenbank beim Einrichten und beim WLAN-Koppeln
  sind entfallen.
- Bekannte Grenzen: ein erstes Hochladen, das nach einem Teil der Stapel abbrach, oder ein fehlender oder umbenannter
  Stapel ist heute nicht erkennbar (OP-73, Phase 6, so von beiden in Runde 15 eingestuft); dazu „Später“ OP-75 bis
  OP-79. Bitte prüfe, ob diese Einordnung stimmt.

**Zentral, wie der Nutzer es wünscht:** Bevor die geöffneten Daten schließen (Testmodus an oder aus, auf dem Handy im
Hintergrund; Wiederherstellen; Übernahme), meldet `Database::close()` es (`AppController::dataClosing`). Jedes Fenster
(`Sheet.qml`) und jeder Dialog (`AppDialog.qml`) schließt sich selbst; jede Dateiauswahl (`AppFileDialog.qml`,
`AppFolderDialog.qml`, mit `pick()`) nimmt nur eine Datei für die Daten, für die sie fragte. **Neu:** Jeder
Hintergrund-Thread läuft über `src/app/BackgroundWork.h`, immer mit der App (Regel „Hintergrundarbeit“ in
`tools/dev/check-rules.py`, Ausnahmen gezählt und begründet): `inWorker` hält die Daten, bis sein Ergebnis geschrieben ist
(Übeheft, Abgleich über Nextcloud und WLAN); `inWorkerForData` verwirft sein Ergebnis, wenn die Daten inzwischen gewechselt
haben (Nextcloud entsperren, Ordner prüfen, Koppeln per WLAN). Beschrieben in `docs/tasks-model.md`, „When the open data
closes“. Bitte prüfe auf Wege, die daran vorbeigehen.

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
- **Leitplanke B, neu seit Runde 14** (Leitlinien §4.4, Entscheidung vom 21.12.2026, zusätzlich zu Regel Y): In
  einem Bereich, der an **einer** Stelle abgesichert ist, durch die alle Wege gehen müssen, und den eine Regel oder ein
  Test erzwingt (Türsteher für Privates, Schließen der Fenster und Dialoge beim Datenwechsel, Dateiauswahl,
  Hintergrundarbeit über `BackgroundWork.h`), ist **Blocker** nur ein neuer Weg an der Absicherung vorbei oder ein Loch
  in ihr. Was erst danach passiert (Meldungen, Aufräumen, Komfort, Wiederholen), ist **„Später“** und kommt mit Nummer
  und Test auf die Liste für den direkt folgenden PR. **Immer Blocker:** Privates beim Schüler (S4), verlorene
  gespeicherte Notizen (S1), Testdaten in echten Daten oder umgekehrt – auch Daten eines Geräts, die durch einen leeren
  Ordner ersetzt würden. Im Zweifel Blocker. **Bitte prüfe auch die Einordnung selbst:** Ist ein Punkt, den ich als
  „Später“ geführt habe (OP-64 bis OP-74), in Wahrheit ein Blocker? Und schreibe bei jedem Befund dazu, nach welcher
  Regel du ihn einstufst. Merge nach `main` ist keine Freigabe (§5.3).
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
- **Ersetzen (Nextcloud und WLAN):** Gibt es noch einen Weg, auf dem die Daten eines Geräts durch leere oder
  unvollständige Daten ersetzt werden, oder auf dem eine hier gespeicherte Änderung nur noch in der Sicherung liegt
  (`FolderSync::loadInto`, `WifiSync::loadInto`, `replaceWithLoadedFromHeldWork`, `SyncController::setPassword`,
  `WifiController::replaceByPeer`)?
- **Wechsel der Daten:** Gibt es ein Fenster, eine Seite, einen Dialog, eine Dateiauswahl oder Arbeit im Hintergrund, die nach einem Wechsel noch in die andere Datenbank schreiben kann?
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
  und OP-71 erledigt, OP-53, OP-54, OP-56, OP-58 bis OP-61, OP-64 bis OP-70, OP-72, OP-74 bis OP-77 und OP-79 nach dem
Merge; OP-57 für Phase 4; OP-62, OP-63, OP-73 und OP-78 für Phase 6): stimmt das?

**Stand der CI auf dem Code-Commit:** auf `810213c6` (Code wie `42a67770`, nur eine Sabotage-Erwartung geändert) Push- und PR-Lauf je: Desktop (Linux, Windows, macOS, Sanitizer, Project rules streng mit Gegentests), Mobile (TestFlight-Textlänge, iOS, Android) und Übersetzungen grün.
Sabotage: ein voller Lauf aller 182 Fälle auf `42a67770`, 181 im Gesamtlauf erkannt; der eine (R16, ohne Sperre) scheiterte am richtigen Schritt, nur die Erwartung nannte den alten Text – berichtigt und allein erkannt. Lokal `tools/dev/check-all.sh` mit 26 UI-Fällen je Handy und Tablet: Regelprüfung streng ok, Bau ok, alle 13 CTest-Programme grün, 26 von 26 UI-Fällen je Größe grün.
Alles in Bericht §37.

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile, konkreter
Ablauf (mit Angabe, ob gleichzeitig offene Fenster nötig sind), kleinste Korrektur, gezielter Test; Antworten auf die
Fragen des Berichts; **am Ende**, welche Dateien du vollständig, teilweise oder nicht gelesen hast und ob du Tests
oder CI selbst geprüft hast.
