> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter), fortgeschrieben am 03./04.12.2026 (Nachtrag unten). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Textbearbeitung per Finger: Regeln, Umsetzung, Tests (Plan vom 11.11.2026, umgesetzt; iOS vorerst aus; Nachtrag 24./25.11.2026)

## Anlass (11.11.2026, Nutzer nach Build 43 auf Android und iPad)
- Doppeltipp wählt jetzt ein Wort, fühlt sich aber zufällig an. iPad: „tippen und halten“ wählt nichts aus. Android: auf ein Wort tippen, in dem der Cursor steht, und halten markiert – nach dem Loslassen ist die Markierung manchmal weg, je nach Haltedauer. Das Menü (Auswählen, Alles auswählen, Kopieren, Ausschneiden) kommt mal, mal nicht.
- Wunsch: **eine Regel, auf Handy und iPad gleich**, wie man es von mobilen Editoren kennt; nichts „drübergehackt“; sauberes System, ordentliche Tests.
- Desktop: Doppelklick am Anfang eines Absatzes wählt den ganzen Absatz, der Cursor springt an den Anfang des nächsten; „B“ macht fett, zeigt danach aber nicht „fett“ an und lässt sich nicht zurücknehmen.

## Ursachen
1. **Drei Systeme kämpfen um dieselben Fingertipps:** Qt-Android (QAndroidInputContext), Qt-iOS (QIOSTextInputOverlay) und Qupils eigener TapHandler. Wer zuletzt kommt, gewinnt.
2. **Formatierung bei Absatz-Auswahl (Desktop):** TextFormatter las das Format am Ende der Auswahl (Anfang des nächsten Absatzes).
3. (beim Testen gefunden) Ein Tipp direkt hinter das letzte markierte Wort galt als Tipp in die Auswahl (behoben, Test in text-tap-selection).
4. (beim Testen gefunden, **iOS, offen**) Die iOS-Tastatur ersetzte Wörter, wenn Qupil Cursor oder Auswahl selbst setzte: „Tonleitern“ → „Bogenei“ bzw. „Mittelteil“ (Wort an der alten Cursorstelle), eingesetztes Wort doppelt, B im Wort → nur „Tonle“ fett. Ein unnötiges Qt.inputMethod.commit() (schickt textWillChange/textDidChange an UIKit) wurde entfernt – reichte nicht. Verdacht: Qt meldet UIKit Cursoränderungen erst danach (selectionWillChange/DidChange direkt nacheinander in notifyInputDelegate), und die Tastatur übernimmt ihr „aktuelles Wort“ dann an der neuen Stelle. Im Systemmodus (iOS-eigene Auswahl) blieb der Text im Test unverändert (Lauf 40, 4/4).

## Regeln (Android-Handy und -Tablet, Desktop-Maus; iOS vorerst System)
| Geste | Ergebnis |
|---|---|
| Tipp ins Feld (ohne Fokus) | Fokus, Cursor an die Stelle, Tastatur. Kein Menü. |
| Tipp an eine andere Stelle | Cursor dorthin, Auswahl und Menü weg (auch direkt hinter der Auswahl). |
| Tipp auf den Cursor | Menü an/aus: Auswählen · Einsetzen · Alles auswählen |
| Doppeltipp auf ein Wort | Wort ausgewählt (sofort beim 2. Antippen), Griffe, Menü: Ausschneiden · Kopieren · Einsetzen · Alles auswählen |
| Dreifachtipp | Absatz (ohne Zeilenende) ausgewählt, Menü |
| Langes Drücken (0,45 s) auf ein Wort | Wort ausgewählt, solange der Finger noch liegt; bleibt nach dem Loslassen; Menü |
| Langes Drücken ins Leere (hinter den Text) | Cursor dorthin, Menü (Einsetzen …) |
| Griff ziehen | Auswahl erweitern/verkleinern; Menü verschwindet beim Ziehen, kommt danach wieder |
| Tipp in die Auswahl | Menü an/aus |
| Wischen | blättert, wählt nie aus |
| Seitlich wischen in einem einzeiligen Feld (seit 24.11.) | verschiebt einen Text, der länger ist als das Feld; der Cursor bleibt stehen. Auch auf iPad und iPhone. |
- Wortgrenzen überall gleich (Bindestrich, Apostroph gehören zum Wort). Menü ist Qupils eigenes, über der Auswahl, nie über der Format-Leiste. Maus: wie gewohnt, Doppel-/Dreifachklick Wort/Absatz.
- „Einsetzen“ steht seit 24.11. überall im Menü, wo man schreiben kann, auch bei leerer Zwischenablage (dann passiert beim Antippen nichts). Grund: siehe Nachtrag.

## Umsetzung (main: e55de2d, dann c5124e99; Doku im Repo: docs/text-touch.md)
- `TextTouch` (qml/components/TextTouch.qml) in Notiz/Planung, InputField, Archiv-Eintrag, Lizenztext. **`active`: aus auf iOS** (seit c5124e99) – dort keine Qt.ImhNoTextHandles, die iOS-Auswahl (Lupe, Griffe, Menü) gilt.
- Android: `QT_QPA_NO_TEXT_HANDLES=1` beim Start (main.cpp).
- Qt.inputMethod.commit() nur noch, wenn wirklich ein Wort in Arbeit ist (preeditText), wie Qt selbst.
- TextFormatting (C++): „fett“ = alle Zeichen der Auswahl fett; Umschalten danach; ohne Auswahl das Wort am Cursor.

## Tests
1. Unit (tst_notes): Wortgrenzen, Absatz-Auswahl, gemischte Formate, ohne Auswahl.
2. In der App (Fälle `text-*`, echte Touch-Ereignisse): Desktop und Android; **auf iOS nicht, solange TextTouch dort aus ist**.
3. Von außen (select-scenarios.sh): Android streng (Menü, B, Griff, Kopieren/Einsetzen, Wischen) **plus Textintegrität** (Notiztext ohne Formatierung nach jeder Gruppe Zeichen für Zeichen). iOS: nur die Textintegrität zählt (SEL_TEXT_ONLY), der Rest wird als ℹ️ protokolliert. Die select-Phase protokolliert jedes Ereignis der Tastatur ans Feld („select: ime …“).
- Lokal (Qt 6.4, Software-Szenegraph) gelegentlicher Absturz in QQuickShapeSoftwareRenderer – Qt-6.4-Fehler, betrifft die Apps nicht.

## Status
- 11.11.2026 abends: Android und Desktop mit den Regeln, iOS mit System-Auswahl; alle Läufe grün (iOS Lauf 40: Text 4/4 unverändert). Build zum 22:05-Sammellauf.
- Offen: iOS-Ursache klären (Qt-Benachrichtigung an UIKit), dann TextTouch auf iOS wieder einschalten – nur mit grüner Textintegrität in mehreren Läufen.
- Am Gerät zu prüfen (Nutzer): Android-Handy – Doppeltipp, langes Drücken, Griffe, Menü, B/I/U.

## Nachtrag 24./25.11.2026: lange Texte, Zwischenablage (alles in **TestFlight-Build 61**, main 8afbfc1c; Android-Nightly 8afbfc1)

### Lange Texte in einzeiligen Feldern (seit Build 60)
- Meldung des Nutzers (Android-Handy): In einem Feld mit zu langem Text kam er nicht an den Anfang; das Feld zeigte das Ende.
- `qml/components/LineScroll.qml`: Seitliches Wischen verschiebt den Text buchstabenweise (`ensureVisible`), Cursor und Auswahl bleiben. Ohne Fokus steht der Cursor an Position 0, damit das Feld den Anfang zeigt (nicht, wenn nur das Fenster oder ein Popup kurz den Fokus nahm). Setzt die App den Fokus selbst, geht der Cursor ans Ende.
- TextTouch bringt LineScroll mit; der Titel im Aufgaben-Editor (TextField ohne TextTouch) bindet es selbst ein. Ruht der Finger länger als 0,4 s, wird nicht gewischt (langes Drücken, iOS-Lupe).
- **Am Gerät:** Der Nutzer hat am 24.11. bestätigt, dass das Wischen auf seinem Android-Handy klappt. iPad noch nicht geprüft (er hatte dort noch Build 58; was er sah, war das iOS-eigene Ziehen des Cursors an den Rand).

### Hinweise brechen um (Build 61, auf Wunsch des Nutzers nach Demo-Bildern)
- Ein Hinweis bleibt ein Hinweis ohne Zeilenumbruch im Text; Enter legt weiter den nächsten an. Das Feld bricht aber um und wächst: `wrapMode: TextInput.Wrap` am Hinweisfeld im Aufgaben-Editor, der Punkt davor steht an der ersten Zeile.
- Im Probierstand dasselbe über `InputField.wrap` (Punkte in „Aufgabe ändern“, in der Stunde, in „Eintrag ändern“, eigene Punkte beim Vorbereiten).
- Der **Titel** einer Aufgabe bleibt einzeilig (daneben stehen „Üben“ und das Kreuz); dort gilt das Wischen. Angeboten, nicht beauftragt: auch den Titel umbrechen.
- Tests: `tasks-long-texts` (Titel wischen, Hinweis bricht um; läuft auch auf iOS), `idea-point-wrap`, `text-field-wipe`.

### Abgeschnittene Texte auf den Karten (Build 61)
- Private Notiz einer Aufgaben-Stunde (TaskLessonCard): war eine Zeile, nach 80 Zeichen gekürzt; steht jetzt ganz da, mit ihren Zeilen (`Data.plainLines`).
- Überschrift eines Notiz-Blocks (StudentDetail): war mit „…“ gekürzt, auch aufgeklappt; bricht jetzt um.
- Durchsicht aller 83 Stellen mit `elide` im Lehrer-Programm: Der Probierstand hat keine. Bewusst gelassen: Vorschauen im Stundenplan (letzte Notiz auf der Schülerkarte, Planungspunkte für heute mit „und n weitere“) und Namen in Listen und Knöpfen (Schüler, Unterricht, Veranstaltung, Komponist). Die Schüler-App wurde nicht durchgesehen.
- Test: `card-long-texts`.

### Rückfrage „Qupil möchte von … einsetzen“ (iPad, gemeldet mit Build 58; behoben in Build 61)
- Die iOS-Rückfrage kam beim Öffnen von „Erinnerung einrichten“, nachdem der Nutzer in einer anderen App etwas kopiert hatte.
- Ursache: Die Liste der Menüeinträge in TextTouch las `target.canPaste` in einer Bindung, also für jedes Textfeld sofort beim Anlegen, auch auf iOS, wo das Menü gar nicht benutzt wird. In Qt 6.8 liest der erste Zugriff auf `canPaste` den **Text** der Zwischenablage (`mimeData->text()`), und iOS fragt dann nach. Android zeigt für denselben Zugriff den Hinweis „… hat aus der Zwischenablage eingefügt“.
- **Regel: nie an `canPaste` binden.** Qupil sieht erst in die Zwischenablage, wenn der Nutzer einsetzt.
- Test: `text-menu-paste-unasked`. Die Rückfrage selbst lässt sich nur am echten iPad prüfen (steht aus).
- Im selben Merge: Der Haken am Ende einer Schülerfrage ersetzt die Zeile „Gelesen“ und räumt nur diese Frage weg (`markQuestionsRead(studentId, questionId)`).

## Nachtrag 03.12.2026: Textauswahl im Aufgaben-Editor, Griffe genau auf dem Wort

### Anlass
- Der Aufgaben-Editor (reguläre App, nicht Probierstand) hatte am Titel und an den Hinweisen keine TextTouch-Gesten: Doppeltipp, Dreifachtipp und Qupils Menü fehlten; der Titel hatte nur LineScroll.
- Mit dem ersten APK (35e0f1f) funktionierten Auswahl, Kopieren/Einsetzen und seitliches Wischen am Android-Handy. Die Auswahlgriffe saßen aber leicht versetzt; besonders der Endgriff lag im markierten Wort. Der Nutzer hat das am Gerät gemeldet.

### Ursache
- `QQuickTextInput::positionToRectangle()` (Qt 6.8) liefert die Textkoordinaten **ohne** `leftPadding`/`topPadding`; `cursorRectangle()` und das Zeichnen rechnen sie ein. `QQuickTextEdit::positionToRectangle()` enthält sie dagegen über `xoff`/`yoff`.
- `TextTouch` benutzte `positionToRectangle()` direkt für Grifflinie, Menü, `wordUnder` und `inSelection`. Im Titel (`leftPadding: 4`, `topPadding: 6`) und im Hinweis (`leftPadding: 2`) lagen Griffe und Menü deshalb um den Innenabstand daneben; auf dem Android-Handy mit hoher Pixeldichte war das deutlich sichtbar. In der mehrzeiligen Notiz (TextArea/TextEdit) stimmte es.

### Lösung
- `TextTouch.rectangleAt(position)` ergänzt `leftPadding`/`topPadding` nur bei einzeiligen `TextInput`-Feldern (auch `TextField`/InputField; Erkennung: `target.lineCount === undefined`), nicht bei `TextEdit`/`TextArea`. Alle Rechtecke (Grifflinie, Menü, Wort unter dem Finger, Treffer in der Auswahl) laufen darüber.
- Der Titel verwendet statt `LineScroll` jetzt `TextTouch`; Titel und Hinweis setzen außerhalb von iOS `Qt.ImhNoTextHandles`. Das seitliche Wischen bleibt über das in TextTouch enthaltene LineScroll erhalten.
- `UiTest::textRectangle()` bildet dieselbe Regel nach, damit der Test die Griffe mit derselben Bezugsgröße vergleicht.

### Regressionstests
- Neuer Fall `tasks-text-touch`: Doppeltipp im Titel und im Hinweis, Dreifachtipp, Griffe, Menü, Ausschneiden/Kopieren/Einsetzen; in den Android-Testteilen (`.github/scripts/android-test.sh`, Teil 3) eingetragen.
- `text-double-tap` (Notiz) und `tasks-text-touch` (Titel, Hinweis) prüfen mit `handlesOnWord()`, dass beide Griffe exakt an Wortanfang und Wortende sitzen: x und y der Grifflinie gegen `positionToRectangle` mit Feld-Innenabstand, Toleranz 0,6 px.
- Gegenprobe: Mit der alten TextTouch.qml schlug `tasks-text-touch` an Schritt 15 fehl (Titelgriffe); mit der Korrektur bestand der Fall.
- Lokal mit Qt 6.8.3 (Linux, offscreen): gezielt 390×844 und 1280×800 grün, vollständiger ctest 8/8 grün (03.12.2026).
- Desktop-CI (Linux, Windows, macOS) und Android-Emulator-Test für c4ab42a grün; der neue Fall `tasks-text-touch` bestand auf Android 13 (411×866) in 28,9 s. Mobile-CI (Android-arm64-APK und iOS-Buildcheck) ebenfalls grün. Läufe: Desktop 47187219290, Android 47187225371, Mobile 47178978530.

### Gerätetest
- Der Nutzer hat die APK c4ab42a am 03.12.2026 auf einem Android-Handy installiert und bestätigt: Textauswahl und Positionierung der Auswahlgriffe funktionieren korrekt, der Fehler ist behoben. Damit ist die Korrektur am echten Android-Gerät bestätigt; iOS ist nicht betroffen (TextTouch dort aus), ein iOS-Gerätetest war nicht nötig.
- APK: `Qupil-Android-arm64-nightly-c4ab42a.apk`, SHA-256 `08835b18ec4940aec160289f776821bc20b2fc4b5eb9f6cc5fbc6944e4f8e783`.

### Stand
- Am 04.12.2026 nach main gemergt: Merge-Commit `6cdb034` (Basis `ea506c5`, Branch `test/opencode` mit `35e0f1f` und `c4ab42a`). Der Push auf main startete Desktop-, Mobile-, Translations- und Cleanup-Workflow; alle vier waren grün (Desktop Linux/macOS/Windows, Mobile Android/iOS-Buildcheck). Die Publish-Jobs aktualisierten das Nightly-Pre-Release. Kein manueller TestFlight-Build; der nächste Sammellauf entscheidet über TestFlight.
