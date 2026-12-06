> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Android: Fenster, Systemleisten, Neustart, Entwürfe (Stand 05.11.2026, abends)

Ergänzt qupil2-stand-sync-und-funktionen.md. Gerät des Nutzers: Xiaomi 12, HyperOS 3, Android 15.

## Systemleisten in Qupils Farben (ee70b62, Android-Testbuild 122)
- Problem: Die Navigationsleiste (Zurück, Home, Übersicht) blieb weiß, wenn Qupil dunkel war und das System hell. Das Activity-Theme folgt nur dem System; Qt setzt beim Zeigen des Fensters die Theme-Farben zurück.
- Lösung: QML gibt die Farben bei jeder Änderung an die Activity (`App.setSystemBars` → `src/app/SystemBars_android.cpp` → `QupilActivity.setSystemBars`): Statusleiste = Hintergrund (`Theme.bg`), Navigationsleiste = Tab-Leiste (`Theme.surface`, Handy) bzw. Hintergrund (Tablet), Symbole hell oder dunkel passend. Erneut gesetzt nach dem Zeigen (600 ms), bei onResume und bei Fokus. Kontrast-Schleier aus.
- Theme-Vorgaben in `res/values`, `values-night`, `values-v29` mit denselben Farben (Startbildschirm, erstes Bild).
- iOS und Desktop: nichts geändert.

## Schwarzes Fenster nach dem Zurückholen (behoben in 9871496, Testbuild 127, vom Nutzer bestätigt)
- Symptom: Qupil im Hintergrund, später wieder geöffnet → dauerhaft schwarz (auch in der App-Übersicht), bis man Qupil wegwischt.
- Nachgestellt mit Entwickleroptionen › „Aktivitäten nicht speichern“, Protokoll per kabellosem adb (`adb pair`, `adb connect`, `adb logcat`). Die Einstellung macht das Handy spürbar ruckelig und jede Rückkehr zu einem Neustart – nur zum Testen einschalten.
- Ablauf laut Protokoll: Android baut die Activity im Hintergrund ab → Qt 6.8 beendet dann den ganzen Prozess (`QtActivityBase.onDestroy`: terminateQt, System.exit). Beim Öffnen startet ein neuer Prozess. Bekommt die neue Activity einen gespeicherten Zustand („saved state true“), wird Qupils `main()` nie aufgerufen → schwarz. Ohne gespeicherten Zustand (Start vom Startsymbol) startet Qupil immer normal (ca. 0,8 s bis zum ersten Bild).
- Qt-Hintergrund: „qt started“ ist nur das Laden der Bibliothek (JNI_OnLoad). Qt ruft Qupils `main()` erst beim ersten Global-Layout seines Root-Layouts (`QtActivityDelegate.startNativeApplicationImpl` → `QtNative.startApplication`); beim Wiederherstellen kam es dazu nicht.
- 19079e6 (Testbuild 124): gespeicherten Zustand nicht an Qt weiterreichen – **reichte nicht**.
- 9871496 (Testbuild 127): Bekommt `QupilActivity.onCreate` einen gespeicherten Zustand, startet Qupil wie vom Startsymbol neu (`Intent.makeRestartActivityTask` mit der Launch-Komponente), beendet Activity und Prozess – wie Qts eigenes `restartApplication`. **Bestätigt am 05.11.2026:** mit „Aktivitäten nicht speichern“ kommen Startbildschirm und „Heute“; ohne die Einstellung bleibt die zuletzt offene Seite erhalten.
- CI: f4ec077 (iOS-unsigned-Job auf macos-15, macos-14 wird nicht mehr angenommen), 75b3899 (Android-APK wird auch veröffentlicht, wenn kein Mac-Runner frei war; die iOS-Datei bleibt dann die alte).
- **Diagnose bleibt drin** (0c37910): Startschritte und Activity-Lebenszyklus im Android-Protokoll unter dem Tag `Qupil` (`adb logcat -s Qupil`): „main: start … first frame“, „activity: create, saved state …“, „brought back with a saved state, starting afresh“, „no frame with the interface after 3000 ms“.

## Entwürfe im Notiz- und Planungseditor (5570480)
- Anlass: Beendet das System Qupil im Hintergrund (Android wie oben, iOS ebenso), war ein offener, nicht gespeicherter Text weg.
- Geht Qupil aus dem Vordergrund oder wird beendet, legt der offene Editor seinen Stand ab: Belegung, Notiz/Planung/„Notiz aus Planung“, Datum, „für alle“, Text, Zeitpunkt. Nur auf diesem Gerät (QtCore-Settings in `Nav`, Kategorie „draft“), kein Sync, nicht im Testmodus.
- Beim nächsten Start (Daten offen) öffnet Main.qml den Editor wieder; unter dem Datum „Noch nicht gespeichert – Entwurf vom <Datum>, <Uhrzeit>“ mit „Leeren“ (dieselbe Zeile wie bei „Text vom … übernommen“). Ist die Notiz/Planung inzwischen weg (Sync), wird es eine neue; ist die Belegung weg, verfällt der Entwurf.
- Speichern, Abbrechen oder Schließen löscht den Entwurf; Schließen beim Beenden behält ihn.
- Screenshot-Tour: `-6d-note-draft`. Testtext für TestFlight enthält den Punkt.
- Zu prüfen: Android mit „Aktivitäten nicht speichern“: Notiz anfangen, wegwechseln, zurück → Editor mit Text und Hinweiszeile. iPad: Notiz anfangen, Qupil in der App-Übersicht wegwischen, neu öffnen.
