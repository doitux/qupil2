> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Text auswählen per Finger im Notiz-Editor (Stand 10.11.2026, abends; überholt am 11.11.)

> **Überholt am 11.11.2026:** Das Regelwerk, die Umsetzung (TextTouch, System-Auswahl aus) und die strengen Tests stehen jetzt in `claude/qupil2-editor-touch-plan.md` (in main seit e55de2d). Hier steht nur noch die Vorgeschichte (Build 43).

Anlass (10.11.2026, Nutzer mit iPad-Screenshot): Wörter oder Wortgruppen auswählen ist am Touchdisplay „hakelig“; schon EIN Wort auswählen klappt nicht. Die System-Leiste („Ausschneiden | Kopieren | Einsetzen | Löschen“) legt sich über die Format-Knöpfe B, I, U, Farbe (sie standen direkt über dem Textfeld). Gewünscht: umfangreiche Tests auf Android und iOS.

## Entscheidung (in main seit f52dbef, 10.11.2026 ~22:10, Build 43)
- **Vorschlag B gewählt** (nach Vorschau „format-knoepfe-vorschlag.png“; A wäre „Knöpfe unter dem Textfeld“ gewesen): B, I, U, Farbe in einer **Leiste unten im Notizfenster, direkt über der Bildschirmtastatur**; ohne Bildschirmtastatur (iPad-Tastatur, Computer) unten im Fenster; nur solange die Notiz bearbeitet wird (`toolbarShown: noteText.activeFocus`). Technisch: Platz `toolbar`/`toolbarShown` in `Sheet.qml` zwischen Inhalt und großem Speichern-Knopf. Gilt weiter.
- Build 43: Doppeltipp per TapHandler neben den System-Gesten (iOS-Lupe, Android-Auswahl) – führte zu „mal so, mal so“ (Rückmeldung 11.11.), daher das neue Regelwerk.
- Frage des Nutzers zur physischen iPad-Tastatur: Leiste steht dann unten im Fenster. Angeboten, noch nicht beauftragt: Tastenkürzel ⌘B/⌘I/⌘U (Strg auf Android/Windows/Linux) – gibt es bisher nicht.

## Testwerkzeuge (weiter benutzt)
- UiTest-Phase `select` öffnet den Editor mit drei Zeilen und protokolliert („select: …“) Wort- und Knopfpositionen, Auswahl, Markup, seit 11.11. auch Qupils Menü und die Griffe. `select-touch.py` liest das, `select-scenarios.sh` spielt die Szenarien. Android: adb `input tap/swipe` (Doppeltipp: zweites `input tap` 0,15 s nach dem ersten; Fensterversatz über „Fett“ im Accessibility-Baum). iOS: idb (Xcode 26 per xcode-select, Python 3.12 für fb-idb); idb kann keinen Doppeltipp.
