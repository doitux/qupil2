> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter), fortgeschrieben am 03./04.12.2026. Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Automatische Tests (Stand 07.11.2026)

**Aktuelle Einordnung (11.12.2026):** Die späteren Abschnitte zu Cutover-Koordinator und WebDAV-Cutover dokumentieren den **geschützten Test-/Zukunftspfad**. Verbindlich ist die additive, epochfähige Synchronisierungsarchitektur; die Cutover-Tests sind kein produktiver Aktivierungsweg. Siehe [Additive, epochfähige Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md).

Ziel (gewünscht 06.11.2026): Die wichtigen Abläufe werden auf allen Plattformen automatisch durchgetippt, damit bei neuen Funktionen nichts kaputtgeht. Claude wertet die Screenshots selbst aus. Immer nur Testdaten (Beispieldaten-Generator), nie echte Daten.

## Regeln
- **Neue Funktion → neuer Testfall** im Oberflächentest (`src/app/UiTest.cpp`, `addCases()`), gleich mit dem Feature committen. Neue Bedienelemente bekommen ein `Accessible.name` (braucht auch der Screenreader).
- **Plattform-Läufe abends auf main, nur bei Änderungen** (gewünscht 07.11.2026): Der TestFlight-Sammel-Lauf um 22:05 startet Android, Desktop (mit Tour auf Linux und Bildvergleich) und iOS – jeden nur, wenn sich seit dessen letztem Lauf etwas geändert hat, das er testet (Doku, TestFlight-Texte und die Ordner anderer Plattformen zählen nicht). Grund: GitHubs eigene Zeitpläne für die Tests liefen stundenlang verspätet oder gar nicht. Ergebnis des Startens steht in `testflight-status` (status.md, „Nächtliche Tests“). Eine Morgenmeldung um 07:13 (geplante Aufgabe) meldet TestFlight und Tests zusammen; die frühere Prüfung um 14:25/23:25 ist pausiert. Für Fix-Zweige startet Claude die Läufe selbst. Neue Funktionen werden weiter vorher angekündigt.
- **Auto-Fix:** eindeutige Fehler auf `fix/…` mit Testfall beheben, erst bei Grün nach main, Eintrag im Projekt-Dokument `qupil2-autofix-protokoll.md`.
- Der vollständige Oberflächentest auf Android ist ausdrücklich wichtig (06.11.2026).
- Ergebnisse liegen auf Branches (nur der letzte Lauf), lesbar per `git fetch`. Artefakte kann Claude nicht herunterladen (Proxy), Annotationen über die API schon.

## Was es gibt
| Ebene | Wann | Was |
|---|---|---|
| ctest `core`, `notes`, `languagemanager`, `qml_smoke` | jeder Push (CI „Desktop“, Linux/Windows/macOS) | Datenlogik, QML lädt ohne Warnung |
| ctest `ui_test_phone`, `ui_test_wide` | jeder Push, ohne Bildschirm | der Oberflächentest im Handy- (390×844) und Breitformat (1280×800), je mit Neustart-Hälfte; fehlgeschlagene Fälle als Annotation |
| „UI test (desktop)“ `ui-test.yml` | abends bei Änderungen + von Hand | Linux (X11/Xvfb), Windows, macOS mit echtem Fenster; Handy 390×844 und breit 1000×660 (Runner-Bildschirme ~1024×768); Tour optional → Branch `ui-test-desktop` |
| „iOS test“ `ios-test.yml` | abends bei Änderungen + von Hand | Simulator iPhone + iPad Air, Bildschirmtastatur; Oberflächentest in der App, dann mit idb von außen: Start mit Beispieldaten, Notiz tippen, Einstellungen-App vorn, Qupil beendet, neu gestartet (Entwurf muss da sein), Dunkelmodus laufend und beim Start; Tour optional → Branch `ios-test` |
| „Android test“ `android-test.yml` | abends bei Änderungen + von Hand | Emulator mit ATD-Abbild (Automated Test Device, Android 13, x86_64, KVM): zuerst der Oberflächentest in vier Starts (3 × 6 Fälle, dann die Neustart-Hälfte), dann Start mit Beispieldaten, Hintergrund, Prozess beendet, Entwurf, Dunkelmodus, Querformat, eigene Hell-Einstellung nach Neustart → Branch `android-test` |

## Der Oberflächentest (`qupil --ui-test <ordner>`)
- Eigener Datenordner mit Beispieldaten, eigene Einstellungen (Organisation „QupilUiTest“), „heute“ = Dienstag 14:20 (Lena läuft). Optionen: `--ui-test-size BxH`, `--data-dir`, `--ui-test-phase restart`.
- Findet Elemente über die Namen für Screenreader (direkt aus den Qt-Quick-Items, auch Popups), tippt mit echten Maus-/Touch-Ereignissen, schreibt mit Tasten-Ereignissen, prüft Bildschirm und Daten. Muster sind reguläre Ausdrücke; `edit:`/`button:`/`combobox:`/`menuitem:` schränken die Rolle ein, `tab:` = Navigation. Wartet, solange ein Seitenstapel im Übergang ist; scrollt verdeckte Elemente ins Bild; `backIfThere()` geht nur zurück, wo das Layout einen Zurück-Knopf hat.
- 18 Fälle: alle Seiten; Heute/Tage wechseln; Notiz speichern; Notiz abbrechen (kein Entwurf); Schüler suchen/öffnen; neuer Schüler; Veranstaltung öffnen; Metronom (ohne Soundausgabe nur die Meldung); hell/dunkel; Englisch und zurück; Erinnerungen; Testmodus (7× Version); Planung; Werk; Unterricht (wird wieder gelöscht, damit 14:20 gleich bleibt); Erinnerung anlegen; Geburtstage/Daten; ungespeicherte Notiz beim Beenden → Neustart-Hälfte prüft den Entwurf.
- Ergebnis im Ordner: `results.md`/`results.json`, `case-*.png` am Ende jedes Falls, bei Fehlern `fail-<fall>.png` und `fail-<fall>.txt` (alles auf dem Schirm: Rolle, Position, Name). QML-Warnungen lassen den Fall scheitern.
- Lokal (Qt 6.4): `QT_QPA_PLATFORM=offscreen ./qupil --ui-test <ordner> --lang de --ui-test-size 390x844 --data-dir <leer>`; ein Lauf ca. 70 s.

## Android-Emulator (Details)
- Testbau mit `-DQUPIL_ANDROID_TEST_ARGS=ON`: nur dieser nimmt Startargumente aus dem Intent (`--es applicationArguments '…'`); normale Android-Builds ignorieren sie (andere Apps könnten Qupil sonst so starten). `--load-demo` lädt Beispieldaten wie „Mit Beispieldaten ausprobieren“.
- **Grafik:** ATD-Abbild `aosp_atd` API 33 (Kanal canary) zeichnet sauber. Mit google_apis API 34 malte `swiftshader_indirect` Streifen; mit `swangle_indirect` hing Qupil nach einer Weile vor dem ersten Bild (Render-Thread in `glGetProgramiv`/`glGetProgramBinary` an der GL-Leitung zum Host, Prozess wuchs auf GB bis der Emulator samt Job abstürzte). Ursache: Qts Shader-Zwischenspeicher liest kompilierte Programme zurück. Im Testbau abgeschaltet (`QT_DISABLE_SHADER_DISK_CACHE`, `QSG_RHI_DISABLE_DISK_CACHE`). Software-Zeichnen war keine Lösung (Qt auf Android damit instabil). Ein Start ohne erstes Bild nach 25 s wird mit Speicher und Stacks festgehalten und beendet. Fehlerdialoge aus (`hide_error_dialogs`), nach der Installation 40 s warten (Paket-Ereignisse bauten das Fenster neu auf).
- Qt meldet seine Bedienelemente an Android (uiautomator dump, `android-ui.py` sucht nach Namen) – den Text in Eingabefeldern aber nicht.
- Tippen wartet auf die Bildschirmtastatur und prüft, ob der Text im Feld steht (die Android-Tastatur setzt beim Erscheinen zurück, was sie für den Feldinhalt hält). Fälle sind unabhängig voneinander (eigener „start“-Fall schließt die Start-Erinnerungen; Schüler werden per Suche geöffnet). `--ui-test-phase only:a,b,c` für Teil-Läufe.
- „Aktivitäten nicht speichern“ lässt sich im Emulator nicht einschalten (Android liest die Option nur beim Systemstart); abgedeckt durch „Android beendet Qupil“, weil Qt beim Schließen des Fensters ohnehin den ganzen Prozess beendet.
- `QAccessible::setActive(true)` nicht aufrufen: auf Android hängt der Start (Aufruf in Androids Thread, während der auf Qupils erstes Bild wartet).

## iOS-Simulator (Details)
- Qts iOS-Bibliotheken enthalten den Simulator nur als x86_64 → Bau mit `ARCHS=x86_64`, läuft über Rosetta.
- Argumente direkt per `xcrun simctl launch … de.qupil.app --ui-test …`; Ergebnisse im App-Container (`simctl get_app_container … data`).
- idb (Meta): `idb ui describe-all` (Bedienelemente mit Position), `idb ui tap`, `idb ui text`; Auswertung mit `.github/scripts/ios-ui.py`.

## Nachtrag 03.12.2026: Griffe auf dem Wort (Aufgaben-Editor)
- `tasks-text-touch` prüft die Textauswahl per Finger im Titel und in den Hinweisen einer Aufgabe: Doppeltipp, Dreifachtipp, Griffe, Menü, Ausschneiden/Kopieren/Einsetzen. Der Fall steht in den Android-Testteilen (`.github/scripts/android-test.sh`, Teil 3).
- `text-double-tap` (Notiz) und `tasks-text-touch` (Titel, Hinweis) vergleichen mit `handlesOnWord()` beide Griffe exakt mit Wortanfang und Wortende (`positionToRectangle` plus Feld-Innenabstand, Toleranz 0,6 px). Damit fällt ein Griff, der nur wegen `leftPadding`/`topPadding` neben dem Text sitzt, im Test auf.
- Gegenprobe: Mit der alten `TextTouch.qml` schlug `tasks-text-touch` an Schritt 15 fehl (Titelgriffe); mit der Korrektur grün. Lokal Qt 6.8.3: gezielte Läufe 390×844 und 1280×800 grün, vollständiger ctest 8/8 grün.
- Plattformläufe 03./04.12.2026: Desktop (Linux/Windows/macOS) grün, Android-Emulator grün (`tasks-text-touch` 28,9 s), Mobile (Android-APK/iOS-Buildcheck) grün.
- Nach dem Merge auf main (04.12.2026, `6cdb034`): Desktop, Mobile, Translations und Cleanup grün; Nightly-Pre-Release aktualisiert.
- Am Android-Handy vom Nutzer bestätigt (03.12.2026): Auswahl und Griffpositionen korrekt. Einzelheiten in `qupil2-editor-touch-plan.md`, Nachtrag 03.12.2026.

## Nachtrag 06.12.2026: Transaktionssicherheit (Branch `fix/store-transaction-safety`)

- `Database::transaction()` und `commit()` behandeln fehlgeschlagenen Beginn bzw. Commit jetzt als Fehler; ein fehlgeschlagener Commit rollt zurück und hinterlässt keinen offenen Transaktionszustand.
- `Store::beginBatch()` übernimmt den Rückgabewert des Transaktionsbeginns; `endBatch()` persistiert die Uhr und sendet `dataChanged` nur nach erfolgreichem Commit. `applyRemote()` und `catchUp()` liefern bei fehlgeschlagenem Commit `-1`.
- Die neuen Tests in `tests/tst_core.cpp` heißen `batchCommitAndRollback`, `failedTransactionBeginIsNotSuccess`, `failedBatchCommitRollsBack`, `applyRemoteFailedCommitReportsFailure` und `catchUpFailedCommitReportsFailure`.
- Commit-Fehler werden ohne Produktions-Testhook über einen verzögerten Fremdschlüssel und einen Test-Trigger im temporären Testdatabase-Schema erzeugt. Geprüft wurden Rollback, ausbleibende Benachrichtigungen, unveränderte Uhr und keine scheinbar erfolgreichen Änderungen.
- Lokal mit Qt 6.8.3: `core` 42/42, `notes` und `tasks` grün. Keine Plattform- oder Gerätetests.

## Nachtrag 09.12.2026: Cutover-Koordinator (Branch `feature/entwicklung`, 2e.3a)

- Der gemeinsame Codec (`CutoverManifestCodec`) und der bedingte Koordinator (`CutoverManifestCoordinator`) sind netzwerkfrei; `tst_cutover` umfasst jetzt 63 QtTest-Einträge (61 Testfälle plus `initTestCase`/`cleanupTestCase`).
- 23 neue Koordinator-Testfälle prüfen unter anderem parallele `prepare`-/`commit`-Versuche, genau einen Gewinner, kein Überschreiben, vollständige Spec-Gleichheit, idempotente Zustände, ungültige lokale Anfragen ohne Transportzugriff, beschädigte/zu große/policy-invalide Server-Manifeste, fehlende Revision, nicht verfügbaren Transport, verlorene Schreibantworten mit und ohne Speicherung, nicht mögliches Rücklesen sowie ein gemeldetes `Written` ohne tatsächliche Zustandsänderung. Die Rennen laufen über deterministische Fake-Hooks, nicht über Thread-Timing.
- Lokal mit Qt 6.8.3: `cutover`, `core`, `languagemanager`, `metronome`, `notes`, `tasks` und `qml_smoke` grün. 2e.3a selbst enthält noch keinen WebDAV-Adapter; 2e.3b folgt im nächsten Nachtrag. Kein produktiver Aufrufer, keine UI-, Plattform- oder Gerätetests.

## Nachtrag 09.12.2026: WebDAV-Cutover-Adapter (Branch `feature/entwicklung`, 2e.3b)

- `tst_webdav_cutover` umfasst 26 QtTest-Einträge (24 Testfälle plus `initTestCase`/`cleanupTestCase`) und läuft gegen einen lokalen `QTcpServer` auf 127.0.0.1, ohne externe Dienste oder echte Zugangsdaten.
- Geprüft sind starke/schwache/fehlende ETags, 404 versus 401/403/500, Größen- und `Content-Length`-Grenzen, `Accept-Encoding: identity` bei GET, fehlendes/exaktes/unerwartetes/mehrdeutiges `Content-Encoding`, Ablehnung von `gzip` und `-gzip`-ETags, `If-None-Match: *`, exaktes `If-Match`, 412/404-Konflikte, unbekannte Status, Inaktivitäts-Timeout, absolute Gesamtzeit bei fortlaufenden kleinen Datenmengen, Verbindungsabbruch, verlorene Schreibantwort nach Speicherung, genau eine PUT-Anfrage ohne automatische Wiederholung, kein unbedingter PUT, abgelehnte Weiterleitung ohne Zugriff auf den Zielhost, numerische Loopback-/NoProxy-Grenze mit wiederhergestellter globaler Proxyeinstellung sowie die Integration mit dem Koordinator (erfolgreicher Ablauf, Anlege- und Commit-Rennen, verlorene Commit-Antwort mit Rücklesen über kontrollierte Serverzustände).
- Lokal mit Qt 6.8.3: `webdav_cutover` grün; `cutover`, `core`, `languagemanager`, `metronome`, `notes`, `tasks` und `qml_smoke` ebenfalls grün. Zugriff auf eine echte Nextcloud nur lesend (P0-Datei); keine bedingten Schreib- oder Konkurrenztests, keine UI-, Plattform- oder Gerätetests.
- Nachtrag 2e.3c.3b: Der reale sequenzielle Test C scheiterte an einem gzip-Repräsentations-ETag (`-gzip`). Lesend gegen die lokale Nextcloud 35.0.3 bestätigt: `Accept-Encoding: identity` liefert den kanonischen 34-Zeichen-ETag; Qt-Standard gzip lieferte 39 Zeichen mit `-gzip`. Der Adapter sendet nun identity und lehnt unerwartete Content-Encodings sowie `-gzip`-ETags fail-closed ab. Die Schreibzugriffe A–D wurden danach noch nicht wiederholt.

## Gefunden durch die Tests (06.11.2026) – fortlaufend im Auto-Fix-Protokoll
- Notiz-Entwurf ging verloren, wenn Android Qupil kurz nach dem Wechsel in den Hintergrund beendet: Qts `Settings` schreibt erst nach 500 ms. Jetzt `App.keepDraft` (QSettings + sync, sofort).
- „Später heute“ stand über der 11-Uhr-Klasse um 14:20 → Überschrift „Unterricht“, sobald eine frühere Stunde in der Liste ist.
- Felder ohne Beschriftung (Schülersuche) und die Hell/Dunkel-Schalter hatten keinen Namen für Screenreader → ergänzt.
- Absturz bei der Schülersuche auf Android (Zeilen mit Layouts, bei jedem Buchstaben neu gebaut) → Zeilen ohne Layouts.
- iOS-Simulator: Mitteilungs-Dialog lag über dem Fenster → im Testbetrieb fragt Qupil nicht von selbst; Erinnerungen folgen Qupils Uhr.

## Nachtrag 10.12.2026: Lautlose Metronom-Funktionstests

- `tst_metronome` bleibt ein reiner In-Memory-Test und erzeugt nie hörbare Ausgabe. Der neue Fall `mutedKeepsTimingButIsSilent` prüft zusätzlich, dass `ClickGenerator::muted` ausschließlich Nulllsamples liefert, während Sample-Zählung, Beat-Position und anschließendes Wiedereinschalten unverändert funktionieren.
- Der funktionale UI-Fall `metronome` setzt vor dem Start die Test-Eigenschaft `Metronome.muted` und schaltet sie nach dem Stopp wieder aus. Der Audio-Stream und die Beat-Anzeige laufen weiter; nur die Samples sind stumm.
- Der separate UI-Phase `metronome`, den die Plattform-Hintergrundtests (insbesondere iOS) von außen starten, bleibt absichtlich **nicht** stummgeschaltet. Eine vollständige Stummschaltung dort würde den realen Hintergrund-Audiotest schwächen; dieser Zielkonflikt ist bewusst zugunsten der echten Audioprüfung entschieden.
- Das normale Metronom der produktiven App bleibt unverändert; `muted` ist standardmäßig `false` und wird nicht gespeichert.

## Nachtrag 10.12.2026: V9-Baseline-Initialisierung

- `tst_core` enthält fünf neue Fälle für `V9BaselineInitializer`: kompaktierte V8-Historie mit echter Sequenzlücke, alte-Origin-Abweisung im aktiven Sync, Zwei-Geräte-Konvergenz mit gemeinsamer Baseline, Ablehnung ungültiger Nachweise/Zustände und Rollback bei einem erzwungenen Commit-Fehler.
- Die Tests prüfen `v8_change_archive`, geschlossene alte Origins, Erhalt von `field_clock` und Fachdaten, neue Änderungen mit Schema 9/Sequenz 1 sowie die bytegleiche Originaldatenbank und das unveränderte V8-Archiv nach einem Fehler.
- Es gibt keine Plattform- oder Gerätetests; die Protected-Initialisierung läuft nur auf synthetischen Testkopien. Details: [Geschützte V9-Baseline-Initialisierung](qupil2-v9-baseline-initializer.md).
