# Qupil 2 – Automatische Tests

**Stand:** 16.12.2026 (Grundlage vom 06./07.11.2026)  
**Status:** Beschreibt die gebauten Testebenen und die verbindlichen Testregeln.

Ziel (gewünscht 06.11.2026): Die wichtigen Abläufe werden auf allen Plattformen automatisch durchgetippt, damit bei neuen Funktionen nichts kaputtgeht. Der ausführende Agent wertet die Bilder selbst aus. Immer nur Testdaten (Beispieldaten-Generator), nie echte Daten.

## Regeln
- **Neue Funktion → Testfall für ihren Ablauf** im Oberflächentest (`src/app/UiTest.cpp`, `addCases()`), gleich mit der Funktion committen. Neue Bedienelemente bekommen ein `Accessible.name` (braucht auch der Screenreader). Zusätzliche Fälle nur zum Absichern einzelner Bedienelemente gibt es nicht (Nutzerentscheidung 25.11.2026, siehe Leitlinien §4.6).
- **Datenlogik** (`src/core`) bekommt Unit-Tests; die Regelprüfung warnt, wenn `src/core` ohne Tests geändert wird.
- **Plattform-Läufe abends auf main, nur bei Änderungen** (gewünscht 07.11.2026): Der Sammellauf um 22:05 startet Android, Desktop (mit Tour auf Linux und Bildvergleich) und iOS – jeden nur, wenn sich seit seinem letzten Lauf etwas geändert hat, das er testet (Doku, TestFlight-Texte und die Ordner anderer Plattformen zählen nicht). Grund: GitHubs eigene Zeitpläne liefen stundenlang verspätet oder gar nicht. Für Fix- und Feature-Zweige startet der ausführende Agent die Läufe selbst.
- **Auto-Fix:** siehe Leitlinien §4.8.
- Der vollständige Oberflächentest auf Android ist ausdrücklich wichtig (06.11.2026).
- Ergebnisse liegen auf Branches (nur der letzte Lauf), lesbar per `git fetch`. Artefakte lassen sich aus der Cloud-Umgebung nicht herunterladen (Proxy), Annotationen über die API schon.
- Lokal: `tools/dev/check-all.sh` (Regeln, Qt-6.4-Bau, ctest ohne Oberfläche, optional einzelne Oberflächenfälle). Volle Oberflächenläufe stürzen unter Qt 6.4 offscreen ab (bekannter Qt-6.4-Fehler); maßgeblich ist die CI mit Qt 6.8.3.

## Was es gibt
| Ebene | Wann | Was |
|---|---|---|
| ctest `core`, `notes`, `tasks`, `languagemanager`, `metronome`, `v8_wal_writer`, `qml_smoke`, `rules` | jeder Push (CI „Desktop“, Linux/Windows/macOS) | Datenlogik, QML lädt ohne Warnung, Projektregeln; zusätzlich „Sanitizers (Linux)“ mit ASan/UBSan |
| ctest `ui_test_phone`, `ui_test_wide` | jeder Push, ohne Bildschirm | der Oberflächentest im Handy- (390×844) und Breitformat (1280×800), je mit Neustart-Hälfte; fehlgeschlagene Fälle als Annotation |
| „UI test (desktop)“ `ui-test.yml` | abends bei Änderungen + von Hand | Linux (X11/Xvfb), Windows, macOS mit echtem Fenster; Handy 390×844 und breit 1000×660 (Runner-Bildschirme ~1024×768); Tour optional → Branch `ui-test-desktop` |
| „iOS test“ `ios-test.yml` | abends bei Änderungen + von Hand | Simulator iPhone + iPad Air, Bildschirmtastatur; Oberflächentest in der App, dann mit idb von außen: Start mit Beispieldaten, Notiz tippen, Einstellungen-App vorn, Qupil beendet, neu gestartet (Entwurf muss da sein), Dunkelmodus laufend und beim Start; Tour optional → Branch `ios-test` |
| „Android test“ `android-test.yml` | abends bei Änderungen + von Hand | Emulator mit ATD-Abbild (Automated Test Device, Android 13, x86_64, KVM): zuerst der Oberflächentest in vier Starts (3 × 6 Fälle, dann die Neustart-Hälfte), dann Start mit Beispieldaten, Hintergrund, Prozess beendet, Entwurf, Dunkelmodus, Querformat, eigene Hell-Einstellung nach Neustart → Branch `android-test` |

## Der Oberflächentest (`qupil --ui-test <ordner>`)
- Eigener Datenordner mit Beispieldaten, eigene Einstellungen (Organisation „QupilUiTest“), „heute“ = Dienstag 14:20 (Lena läuft). Optionen: `--ui-test-size BxH`, `--data-dir`, `--ui-test-phase restart`.
- Findet Elemente über die Namen für Screenreader (direkt aus den Qt-Quick-Items, auch Popups), tippt mit echten Maus-/Touch-Ereignissen, schreibt mit Tasten-Ereignissen, prüft Bildschirm und Daten. Muster sind reguläre Ausdrücke; `edit:`/`button:`/`combobox:`/`menuitem:` schränken die Rolle ein, `tab:` = Navigation. Wartet, solange ein Seitenstapel im Übergang ist; scrollt verdeckte Elemente ins Bild; `backIfThere()` geht nur zurück, wo das Layout einen Zurück-Knopf hat.
- Die Fälle stehen in `addCases()`; jeder Fall ist unabhängig. Die Neustart-Hälfte prüft z. B., dass eine ungespeicherte Notiz als Entwurf wiederkommt.
- Ergebnis im Ordner: `results.md`/`results.json`, `case-*.png` am Ende jedes Falls, bei Fehlern `fail-<fall>.png` und `fail-<fall>.txt` (alles auf dem Schirm: Rolle, Position, Name). QML-Warnungen lassen den Fall scheitern.
- Lokal (Qt 6.4): `QT_QPA_PLATFORM=offscreen ./qupil --ui-test <ordner> --lang de --ui-test-size 390x844 --data-dir <leer>`; ein Lauf ca. 70 s.

## Android-Emulator (Details)
- Testbau mit `-DQUPIL_ANDROID_TEST_ARGS=ON`: nur dieser nimmt Startargumente aus dem Intent (`--es applicationArguments '…'`); normale Android-Builds ignorieren sie (andere Apps könnten Qupil sonst so starten). `--load-demo` lädt Beispieldaten wie „Mit Beispieldaten ausprobieren“.
- **Grafik:** ATD-Abbild `aosp_atd` API 33 (Kanal canary) zeichnet sauber. Mit google_apis API 34 malte `swiftshader_indirect` Streifen; mit `swangle_indirect` hing Qupil nach einer Weile vor dem ersten Bild (Render-Thread in `glGetProgramiv`/`glGetProgramBinary` an der GL-Leitung zum Host, Prozess wuchs auf GB bis der Emulator samt Job abstürzte). Ursache: Qts Shader-Zwischenspeicher liest kompilierte Programme zurück. Im Testbau abgeschaltet (`QT_DISABLE_SHADER_DISK_CACHE`, `QSG_RHI_DISABLE_DISK_CACHE`). Software-Zeichnen war keine Lösung (Qt auf Android damit instabil). Ein Start ohne erstes Bild nach 25 s wird mit Speicher und Stacks festgehalten und beendet. Fehlerdialoge aus (`hide_error_dialogs`), nach der Installation 40 s warten (Paket-Ereignisse bauten das Fenster neu auf).
- Qt meldet seine Bedienelemente an Android (uiautomator dump, `android-ui.py` sucht nach Namen) – den Text in Eingabefeldern aber nicht.
- Tippen wartet auf die Bildschirmtastatur und prüft, ob der Text im Feld steht (die Android-Tastatur setzt beim Erscheinen zurück, was sie für den Feldinhalt hält). Fälle sind unabhängig voneinander (eigener „start“-Fall schließt die Start-Erinnerungen; Schüler werden per Suche geöffnet). `--ui-test-phase only:a,b,c` für Teil-Läufe.
- „Aktivitäten nicht speichern“ lässt sich im Emulator nicht einschalten (Android liest die Option nur beim Systemstart); abgedeckt durch „Android beendet Qupil“, weil Qt beim Schließen des Fensters ohnehin den ganzen Prozess beendet.
- Der Notiz-Entwurf wird über `App.keepDraft` sofort gespeichert (QSettings + sync), weil Qts `Settings` erst nach 500 ms schreibt und Android Qupil im Hintergrund vorher beenden kann (gefunden 06.11.2026).
- `QAccessible::setActive(true)` nicht aufrufen: auf Android hängt der Start (Aufruf in Androids Thread, während der auf Qupils erstes Bild wartet).

## iOS-Simulator (Details)
- Qts iOS-Bibliotheken enthalten den Simulator nur als x86_64 → Bau mit `ARCHS=x86_64`, läuft über Rosetta.
- Argumente direkt per `xcrun simctl launch … de.qupil.app --ui-test …`; Ergebnisse im App-Container (`simctl get_app_container … data`).
- idb (Meta): `idb ui describe-all` (Bedienelemente mit Position), `idb ui tap`, `idb ui text`; Auswertung mit `.github/scripts/ios-ui.py`.

Welche Fälle die Textbearbeitung prüfen, steht in `qupil2-editor-touch-plan.md` §5; die Prüfberichte unter `.qupil-wissen/pruefberichte/` nennen die Tests einzelner Änderungen.
