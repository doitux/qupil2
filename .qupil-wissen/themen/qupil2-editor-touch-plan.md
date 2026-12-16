# Qupil 2 – Textbearbeitung per Finger: Regeln, Umsetzung, Tests

**Stand:** 16.12.2026 (Regelwerk vom 11.11.2026, Ergänzungen 24./25.11. und 03.12.2026; Vorgeschichte aus der früheren Datei „Text auswählen per Finger“ eingearbeitet)  
**Status:** Verbindliche Regeln und Entscheidungen; die Technik steht in `docs/text-touch.md`. Die Regelprüfung (`tools/dev/check-rules.py`) verlangt TextTouch an jedem Texteingabefeld der Lehrer-App.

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

## 3. Feste Regeln für die Umsetzung

- Jedes Texteingabefeld der Lehrer-App benutzt `TextTouch` (meist über `InputField`); die Regelprüfung erzwingt das.
- **Nie an `canPaste` binden:** Schon das Lesen löst auf iOS die Rückfrage „Qupil möchte einsetzen“ aus. Qupil sieht erst in die Zwischenablage, wenn der Nutzer „Einsetzen“ tippt.
- Griffe und Menü in einzeiligen Feldern sitzen nur dann auf dem Text, wenn die Position über `TextTouch.rectangleAt()` berechnet wird.

Wie das technisch umgesetzt ist: `docs/text-touch.md`.

## 4. iOS: vorerst die System-Auswahl

Auf iOS ist `TextTouch.active` aus (seit Commit `c5124e99`); dort gelten Lupe, Griffe und Menü von iOS. Grund: Setzte Qupil Cursor oder Auswahl selbst, ersetzte die iOS-Tastatur Wörter („Tonleitern“ → ein Wort von der alten Cursorstelle, Wörter doppelt). Verdacht: Qt meldet UIKit die Cursoränderung zu spät. Im Systemmodus blieb der Text unverändert.

**Offen:** Ursache klären und TextTouch auf iOS wieder einschalten – nur mit grüner Textintegrität in mehreren Läufen.

## 5. Tests

Die Regeln werden mit echten Touch-Ereignissen in der App und von außen auf Android und iOS geprüft; nach jeder Gruppe wird der Notiztext Zeichen für Zeichen verglichen. Welche Fälle es gibt: `docs/text-touch.md`, Abschnitt „Tests“.

## 6. Am Gerät bestätigt und noch offen

- **Bestätigt (Android-Handy):** seitliches Wischen (24.11.), Textauswahl und Griffe im Aufgaben-Editor (03.12.).
- **Offen:** Wischen am iPad; Ausbleiben der Zwischenablage-Rückfrage am iPad; iOS-Ursache (§4).
