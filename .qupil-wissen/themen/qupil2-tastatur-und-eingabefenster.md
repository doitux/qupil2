> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Tastatur und Eingabefenster (Konzept, Stand 24.11.2026)

Festgehalten nach den Fixes vom 04./05.11.2026 (Flackern unter Android, iPad-Editor aus dem Bild), ergänzt am 21.11.2026 um den automatischen Test aller Eingabefenster. Vor jeder Änderung an Tastatur, Eingabefenstern (Sheets) oder Fenstergröße hier nachlesen und gegen alle drei Plattformen prüfen.

## Grundregel
Qupil macht den Platz für die Bildschirmtastatur **selbst, an genau einer Stelle**: `Nav.keyboardInset` (gesetzt in `Main.qml`). Das System soll dabei nichts verschieben und nichts verkleinern.

Die Plattformen liefern nur die **Tastaturhöhe**. Alles Verhalten darüber ist für alle gleich.

| Plattform | Woher die Höhe kommt | Was das System sonst täte | Wie es abgestellt ist |
|---|---|---|---|
| Android | `QupilActivity` misst mit einem unsichtbaren Popup-Fenster (adjustResize) → `App.keyboardHeight` | Fenster verkleinern (adjustResize): ein leeres oder abgeschnittenes Bild, weißes/schwarzes Aufblitzen | `adjustNothing` im Manifest |
| iOS | UIKeyboardWillChangeFrame (Endrahmen, angedockte Tastatur) → `App.keyboardHeight` | Qt schiebt die ganze Ansicht hoch, damit der Cursor sichtbar ist | Solange ein Eingabefenster offen ist: `KeyboardHeight_ios.mm` macht Qts Verschiebung sofort rückgängig (`App.holdViewForKeyboard`, `App.keepViewInPlace`) |
| Desktop | keine Bildschirmtastatur → 0 | – | nichts nötig; nichts davon greift |

Android: Die Höhe gleitet mit (Animation 250 ms). iOS: Platz gleitet mit (`iosRoom`, 250 ms, OutCubic); ein Fenster, das zum Schreiben öffnet, macht sofort Platz mit der Höhe vom letzten Mal.

**Schüler-App** (Stand 24.11.2026, vom Chat zur Schüler-App nachgetragen): Auf Android hält sie sich seit dem 24.11.2026 an dieselbe Regel (Merge 8e04cd1): `adjustNothing`, `StudentActivity` misst die Tastatur wie `QupilActivity`, `StudentApp.keyboardHeight`, `Main.qml` macht die Seiten um diese Höhe niedriger (gleitet 250 ms mit), `PageFlickable` hält das Feld mit dem Cursor im Blick. Vom Nutzer am Handy als ruhig bestätigt. Auf iOS schiebt dort weiter das System (wie bei Qupils Seiten, siehe „Seiten“); die Schüler-App hat keine Eingabefenster. Einzelheiten: `docs/student-app.md`, „The keyboard“.

## Eingabefenster (Sheet.qml)
1. **Öffnen zum Schreiben** (Cursor im Feld): von Anfang an für die Tastatur eingerichtet (`typing`), „Speichern“ steht oben. Beim Hereinfahren tauscht nichts die Plätze. iOS: Platz wird schon vor der Tastatur gemacht, mit ihrer Höhe vom letzten Mal (`Nav.expectKeyboard`).
2. **Bei offener Tastatur**: Das Fenster endet über der Tastatur (Höhe/Position minus `keyboardInset`). „Speichern“ ist oben immer erreichbar, gefüllt in Pflaume mit weißer Schrift („Abbrechen“ schlicht). Der Cursor bleibt im Blick (`revealCursor`, mit Platz für die nächste Zeile).
3. **Tastatur geht/kommt bei offenem Fenster**: Der große Knopf unten (Handy) und „Speichern“ oben wechseln weich, erst nach kurzer Wartezeit (Feldwechsel lässt die Tastatur kurz verschwinden).
4. **Schließen**: Das Fenster behält beim Ausblenden Platz und Größe. Android: blendet sofort aus, die Tastatur geht gleichzeitig. iOS: erst geht die Tastatur, dann blendet das Fenster aus.
5. Knöpfe „Abbrechen“, „Speichern“, „Löschen“ nehmen beim Antippen nicht den Fokus (sonst begann die Tastatur schon unter dem Finger zu schließen).
6. Kopfzeile verankert, kein RowLayout (das folgte dem Wechsel von „Speichern“ nicht).
7. **Niedriges Fenster** (Handy quer, Höhe unter 500, seit 21.11.2026): oben nur 8 px Abstand (`lowWindow`, `gap`). Ist der Streifen über der Tastatur zu klein für Cursor plus Ränder, hält `revealCursor` nur den Cursor selbst im Bild (beide Regeln zugleich ließen den Text hin- und herspringen).

## Physische Tastatur (iPad, auch Android)
- Mit angeschlossener Tastatur kommt keine Bildschirmtastatur, höchstens die kleine Kurzbefehlsleiste. Schwebt sie (schmaler als das Fenster), braucht es keinen Platz (Höhe 0); liegt sie angedockt über die ganze Breite, zählt ihre kleine Höhe.
- Erwartet ein Eingabefenster die Tastatur und sie kommt nicht (0,4 s nach dem Öffnen), wird ab dann kein Platz mehr im Voraus gemacht (`Nav.keyboardStayedAway`), bis die Bildschirmtastatur wieder gesehen wird (Tastatur abgeschaltet). Sonst schrumpfte jedes Fenster kurz und wuchs zurück (a905bdc).
- Ein- und Ausschalten der physischen Tastatur bei offenem Fenster: wie „Tastatur geht/kommt“ (Punkt 3).

## Seiten (außerhalb von Eingabefenstern)
- Android: Qupil macht Platz, aber nur wenn das Feld auf der Seite selbst ist (`pageKeyboardInset`).
- iOS: **noch die Ausnahme** – dort schiebt weiterhin das System (Qt). Offen: auch auf die Grundregel bringen (Seiten müssten dann den Cursor selbst im Blick halten).
- Auswahllisten in Fenstern (StudentPicker, LessonPicker) halten mit `bottomMargin: Nav.keyboardInset` Abstand zur Tastatur; noch nicht im automatischen Test.

## Automatischer Test aller Eingabefenster (seit 21.11.2026, Branch fix/sheet-keyboard-test)
- Anlass: Frage des Nutzers, ob neue Dialoge auf springende Fenster und abgeschnittene Speichern-Knöpfe geprüft werden. Antwort damals: nur über den gemeinsamen Aufbau (alle Eingabefenster nutzen Sheet.qml), nicht gemessen; der Test `keyboard-smooth` misst nur mit echter Tastatur, Simulator und Emulator zeigen keine.
- `src/app/UiTestDialogs.cpp`, Fälle `dialogs-*`: Jedes der 16 Eingabefenster in `qml/editors` öffnet mit Beispieldaten (Notiz, Planung, Aufgaben, Was war dran, Aus Notiz planen, Qupil Üben, Stück, Schüler, Unterricht, Aktivität, Erinnerung, Veranstaltung, Mitwirkende, Vorspielreife Stücke, Bibliothek, Koppeln, Tagesübersicht, CSV-Import). Erstes und letztes Textfeld bekommen den Cursor, die Tastatur kommt simuliert über `App.keyboardHeight` (Hochformat 40 %, quer 50 % der Höhe) und geht wieder.
- Geprüft: „Speichern“ und „Abbrechen“ ganz im Bild und über der Tastatur; Cursor im sichtbaren Bereich; Fenster nicht unter der Tastatur und nicht oben aus dem Bild; Fensteroberkante, -unterkante und Cursor bewegen sich nur in eine Richtung (Rücksprung > 2 px = Fehler, alle 15 ms gemessen); ohne Tastatur wieder alles ganz im Bild.
- `dialogs-all`: CMake listet beim Konfigurieren alle Dateien in `qml/editors` mit Wurzel `Sheet {` (`QUPIL_EDITOR_SHEETS`); fehlt eines in der Testliste, schlägt der Fall fehl.
- Größen: ctest (jeder Push) nur Fenstergröße 390×844 und 1280×800 (`QUPIL_UITEST_OWN_SIZE=1`); nächtlicher Desktop-UI-Test zusätzlich 375×667 (iPhone SE) und 844×390 (Handy quer); Android-Emulator Teil 6, iOS-Simulator iPhone und iPad in ihrer Größe.
- Gefunden und behoben: Handy quer mit Tastatur ließ vom Notizfeld 29 px, der Cursor lag darüber; nach dem ersten Fix sprang der Text um ~14 px hin und her. Betraf Notiz, Planung, Aufgaben. Kontrolle: mit Sheet.qml von main schlagen Notiz und Aufgaben bei 844×390 fehl, mit Fix grün.
- Lokal (Qt 6.4): viele Fenstergrößenwechsel in einem Lauf lassen Qt 6.4 in QQuickShape abstürzen; lokal deshalb ein Lauf pro Größe (`QUPIL_UITEST_OWN_SIZE=1`). Fenster werden nach dem Test nicht gelöscht, nur ausgeblendet.

## Prüfen vor dem Push
- Desktop: Screenshot-Tour, Tests (inkl. `dialogs-*`).
- Android: Simulation (Tastatur-Flag + Höhe, Bild für Bild), dann Testbuild auf dem Gerät.
- iOS: Qts Verhalten im Quellcode (`qiosinputcontext.mm`: scrollToCursor, scroll) gegenprüfen, dann TestFlight.
- Bildschirmaufnahmen vom Nutzer: im Testmodus (Mehr › Über, 7× auf die Version) – keine echten Schülerdaten.

## Geschichte (kurz)
- f1fb42f: Handy-Editor kompakt, „Speichern“ bei Tastatur oben.
- dba5d88: Öffnen/Schließen ohne Flackern (Simulation).
- f9d747e: Android adjustNothing + Tastatur messen (vom Nutzer bestätigt).
- e3849a6: iOS Platz über der Tastatur → Seiteneffekt: iOS schob zusätzlich, Editor aus dem Bild (Bildschirmaufnahme 05.11.).
- 8aa2fdc: iOS-Verschiebung rückgängig, solange ein Eingabefenster offen ist.
- edaee27: „Speichern“ oben gefüllt (Pflaume, weiß).
- a905bdc: physische Tastatur am iPad berücksichtigt.
- 20.11.2026: iOS weicher (WillChangeFrame-Endrahmen, Platz gleitet mit, undoMove ohne Animation); am iPad als ruhig bestätigt (Build 47).
- 21.11.2026 (cd48790, ba729fa): Test aller Eingabefenster; Handy quer: kleiner Abstand oben, Cursor bleibt im Bild ohne Springen.
- 24.11.2026 (8e04cd1): Schüler-App auf Android nach derselben Regel (eigene Messung, `adjustNothing`).
