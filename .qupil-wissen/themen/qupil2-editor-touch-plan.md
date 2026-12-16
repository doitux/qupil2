# Qupil 2 – Textbearbeitung per Finger: Regeln, Umsetzung, Tests

**Stand:** 16.12.2026 (Regelwerk vom 11.11.2026, Ergänzungen 24./25.11. und 03.12.2026; Vorgeschichte aus der früheren Datei „Text auswählen per Finger“ eingearbeitet)  
**Status:** Beschreibt gebautes Verhalten und verbindliche Regeln. Technik im Repo: `docs/text-touch.md`. Die Regelprüfung (`tools/dev/check-rules.py`) verlangt TextTouch an jedem Texteingabefeld der Lehrer-App.

## 1. Warum es ein eigenes Regelwerk gibt

Am 10. und 11.11.2026 meldete der Nutzer (Android-Handy, iPad): Wörter auswählen war „hakelig“ und fühlte sich zufällig an, das Menü kam mal, mal nicht, die System-Leiste legte sich über die Format-Knöpfe. Ursache: Drei Systeme kämpften um dieselben Fingertipps – Qt-Android, Qt-iOS und Qupils eigener TapHandler. Wunsch des Nutzers: **eine Regel, auf Handy und Tablet gleich**, wie man es von mobilen Editoren kennt, nichts „drübergehackt“, ordentliche Tests.

## 2. Gesten (Android-Handy und -Tablet, Desktop-Maus; iOS siehe §4)

| Geste | Ergebnis |
|---|---|
| Tipp ins Feld (ohne Fokus) | Fokus, Cursor an die Stelle, Tastatur. Kein Menü. |
| Tipp an eine andere Stelle | Cursor dorthin, Auswahl und Menü weg (auch direkt hinter der Auswahl). |
| Tipp auf den Cursor | Menü an/aus: Auswählen · Einsetzen · Alles auswählen |
| Doppeltipp auf ein Wort | Wort ausgewählt (sofort beim 2. Antippen), Griffe, Menü: Ausschneiden · Kopieren · Einsetzen · Alles auswählen |
| Dreifachtipp | Absatz (ohne Zeilenende) ausgewählt, Menü |
| Langes Drücken (0,45 s) auf ein Wort | Wort ausgewählt, solange der Finger liegt; bleibt nach dem Loslassen; Menü |
| Langes Drücken ins Leere (hinter den Text) | Cursor dorthin, Menü (Einsetzen …) |
| Griff ziehen | Auswahl erweitern/verkleinern; Menü verschwindet beim Ziehen und kommt danach wieder |
| Tipp in die Auswahl | Menü an/aus |
| Wischen | blättert, wählt nie aus |
| Seitlich wischen in einem einzeiligen Feld (seit 24.11.) | verschiebt einen zu langen Text; der Cursor bleibt stehen. Auch auf iPad und iPhone. |

- Wortgrenzen überall gleich (Bindestrich und Apostroph gehören zum Wort). Maus wie gewohnt: Doppel-/Dreifachklick wählt Wort/Absatz.
- Das Menü ist Qupils eigenes, über der Auswahl, nie über der Format-Leiste.
- „Einsetzen“ steht überall im Menü, wo man schreiben kann, auch bei leerer Zwischenablage (dann passiert nichts) – siehe Regel in §3.
- **Format-Leiste (Nutzerentscheidung 10.11.2026, „Vorschlag B“):** B, I, U und Farbe stehen in einer Leiste unten im Notizfenster, direkt über der Bildschirmtastatur; ohne Bildschirmtastatur (iPad-Tastatur, Computer) unten im Fenster; nur solange die Notiz bearbeitet wird. Technisch `toolbar`/`toolbarShown` in `Sheet.qml`.
- **Formatieren:** „fett“ heißt: alle Zeichen der Auswahl sind fett; ein zweiter Tipp nimmt es zurück; ohne Auswahl gilt das Wort am Cursor (TextFormatting, C++).
- **Hinweise brechen um, Titel nicht (Wunsch des Nutzers 25.11.):** Ein Hinweis bleibt ohne Zeilenumbruch im Text, Enter legt den nächsten an, das Feld bricht aber um und wächst. Der Titel einer Aufgabe bleibt einzeilig (daneben stehen „Üben“ und das Kreuz); dort gilt das seitliche Wischen. Angeboten, nicht beauftragt: auch den Titel umbrechen; Tastenkürzel ⌘B/⌘I/⌘U.
- **Abgeschnittene Texte:** Auf Karten wird Inhalt nicht gekürzt (private Notiz einer Aufgaben-Stunde, Überschrift eines Notiz-Blocks). Bewusst gekürzt bleiben Vorschauen im Stundenplan und Namen in Listen und Knöpfen.

## 3. Umsetzung und feste Regeln

- `qml/components/TextTouch.qml` hängt an jedem Texteingabefeld (Notiz, Planung, InputField, Archiv-Eintrag, Lizenztext, Titel und Hinweise im Aufgaben-Editor). Es bringt `LineScroll.qml` mit (seitliches Wischen; ruht der Finger länger als 0,4 s, wird nicht gewischt; ohne Fokus steht der Cursor auf Position 0, damit der Anfang sichtbar ist).
- Android: `QT_QPA_NO_TEXT_HANDLES=1` beim Start (`main.cpp`); die Felder setzen außerhalb von iOS `Qt.ImhNoTextHandles`.
- `Qt.inputMethod.commit()` nur, wenn wirklich ein Wort in Arbeit ist (`preeditText`), wie Qt selbst.
- **Nie an `canPaste` binden.** In Qt 6.8 liest der erste Zugriff den Text der Zwischenablage; iOS fragt dann „Qupil möchte von … einsetzen“, Android meldet „… hat aus der Zwischenablage eingefügt“. Qupil sieht erst in die Zwischenablage, wenn der Nutzer einsetzt (gemeldet am iPad mit Build 58, behoben in Build 61).
- **Rechtecke über `TextTouch.rectangleAt()`:** `QQuickTextInput::positionToRectangle()` liefert Koordinaten ohne `leftPadding`/`topPadding`, `TextEdit` mit. `rectangleAt` gleicht das bei einzeiligen Feldern aus (Erkennung `target.lineCount === undefined`). Ohne das saßen die Griffe im Titel und im Hinweis daneben (gemeldet 03.12., am Android-Handy als behoben bestätigt). `UiTest::textRectangle()` bildet dieselbe Regel nach.

## 4. iOS: vorerst die System-Auswahl

Auf iOS ist `TextTouch.active` aus (seit Commit `c5124e99`); dort gelten Lupe, Griffe und Menü von iOS. Grund: Setzte Qupil Cursor oder Auswahl selbst, ersetzte die iOS-Tastatur Wörter („Tonleitern“ → ein Wort von der alten Cursorstelle, Wörter doppelt). Verdacht: Qt meldet UIKit die Cursoränderung zu spät. Im Systemmodus blieb der Text unverändert.

**Offen:** Ursache klären und TextTouch auf iOS wieder einschalten – nur mit grüner Textintegrität in mehreren Läufen.

## 5. Tests

1. **Unit** (`tst_notes`): Wortgrenzen, Absatz-Auswahl, gemischte Formate, ohne Auswahl.
2. **In der App** (Fälle `text-*`, `tasks-text-touch`, `tasks-long-texts`, `text-field-wipe`, `text-menu-paste-unasked`, `card-long-texts`; echte Touch-Ereignisse) auf Desktop und Android; auf iOS nur, was ohne TextTouch gilt. `text-double-tap` und `tasks-text-touch` prüfen mit `handlesOnWord()`, dass beide Griffe auf 0,6 px genau an Wortanfang und -ende sitzen.
3. **Von außen** (`select-scenarios.sh`, liest das Protokoll der UiTest-Phase `select` mit `select-touch.py`): Android streng (Menü, B, Griff, Kopieren/Einsetzen, Wischen) plus Textintegrität (Notiztext nach jeder Gruppe Zeichen für Zeichen). iOS: nur die Textintegrität zählt (`SEL_TEXT_ONLY`). Android über adb `input tap/swipe` (Doppeltipp: zweites `input tap` 0,15 s nach dem ersten); iOS über idb, das keinen Doppeltipp kann.

Lokal mit Qt 6.4 stürzt der Software-Szenegraph gelegentlich in `QQuickShapeSoftwareRenderer` ab – ein Qt-6.4-Fehler, der die Apps nicht betrifft.

## 6. Am Gerät bestätigt und noch offen

- **Bestätigt (Android-Handy):** seitliches Wischen (24.11.), Textauswahl und Griffe im Aufgaben-Editor (03.12.).
- **Offen:** Wischen am iPad; Ausbleiben der Zwischenablage-Rückfrage am iPad; iOS-Ursache (§4).
