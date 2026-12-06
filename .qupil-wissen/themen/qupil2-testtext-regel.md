> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Regel für den TestFlight-Testtext (seit 11.11.2026)

Ergänzt `claude/qupil2-testflight.md` (dort Abläufe, Termine, Upload-Historie).

## Anlass
Build 44 versprach im Testtext: „Metronom spielt weiter, wenn Qupil im Hintergrund ist, und auch bei stumm geschaltetem Gerät.“ Am iPad stimmte das nicht. Der Nutzer stand damit vor seinen Kolleginnen und Kollegen schlecht da („Ist natürlich blöd, wenn das im TestFlight-Text drinsteht, als wenn das total sicher und getestet ist. Das sollte zukünftig nicht mehr passieren.“).

Ursache: Qt stellt die iOS-Audio-Sitzung beim Öffnen jeder Tonausgabe (QDarwinAudioSink::open, Qt 6.8, auch für QSoundEffect) auf „Ambient“ zurück. Qupil hatte „Playback“ vorher gesetzt, also gewann Qt. Geprüft war nur, ob das Metronom im Simulator spielt, nicht der Hintergrund.

Behoben (in main seit c5124e99):
- „Playback“ nach dem Start, Prüfung zweimal pro Sekunde, erneut beim Verlassen des Vordergrunds.
- Dabei gefunden: Der Takt-Timer der Tonausgabe lief auf dem falschen Thread und war nie verbunden; die Taktanzeige folgte nie dem gespielten Ton (behoben, mit Test „the beat moves“).
- Tests: In-App (Sitzung = Playback), von außen im iOS-Simulator (Einstellungen nach vorn, Schläge zählen 8 s weiter, Sitzung Playback), Archiv-Check UIBackgroundModes „audio“.
- **Gegenprobe (Kontrolllauf mit der alten Reihenfolge):** Die Sitzungsprüfung scheitert wie gewünscht. Der Simulator spielte aber auch mit dem alten Fehler im Hintergrund weiter – das Weiterspielen selbst ist im Simulator nicht beweisbar, nur die Ursache. Deshalb „unbedingt am Gerät prüfen“ im Testtext.

## Regel
- „Funktioniert“ oder „behoben“ steht nur da, wenn es **am echten Gerät geprüft** ist oder reine Logik ist, die der In-App-Test auf iOS abdeckt.
- Alles, was vom Gerät selbst abhängt (Ton, Hintergrund, Sperrbildschirm, Stumm-Schalter, Tastatur, Mitteilungen, Leistung) und nur im Simulator geprüft ist, wird so benannt und mit „bitte am Gerät prüfen“ versehen.
- Ein neuer Test für so einen Fehler wird gegen den alten Code laufen gelassen (Kontrolllauf): Er muss dort scheitern, sonst beweist er nichts.
- Wird etwas wieder zurückgenommen (z. B. eine Funktion auf einer Plattform abgeschaltet), steht das ausdrücklich im Text.
- Die erste Zeile des Testtexts sagt das: „Neu seit Build N (was nur im Simulator getestet ist, steht mit "bitte am Gerät prüfen" dabei)“.
- Steht auch im Repo: `.github/testflight/README.md`.

## Stand des Testtexts (11.11.2026, 22:10)
- **Build 44 wurde am 11.11. morgens an die externe Gruppe verteilt** (vom Nutzer am 11.11. 22:06 gemeldet). `whats-new.txt` beginnt deshalb mit „Neu seit Build 44“ (Commit 0b6f0c8a).
- Inhalt: Metronom im Hintergrund (Ursache behoben, am Gerät prüfen), Taktanzeige, Datumskalender über dem Feld (Werk-Editor am iPad quer), iOS-Textauswahl wieder System (Doppeltipp aus 44 dort vorerst weg, Grund genannt), Android-Touch-Regeln, Desktop-Doppelklick/B.
- Branch `fix/text-menu-scroll` (Textmenü seitlich wischbar, Wunsch des Nutzers statt „⋯“-Knopf) ergänzt den Android-Punkt; Merge nach grünen Läufen.

## iOS-Textauswahl vorerst System
Die Tests von außen zeigten, dass die iOS-Tastatur Wörter ersetzte, wenn Qupil Cursor oder Auswahl selbst setzte („Tonleitern“ → „Bogenei“/„Mittelteil“, eingesetztes Wort doppelt) – auch nach dem Verzicht auf unnötige Qt.inputMethod.commit()-Aufrufe. TextTouch ist auf iOS aus (TextTouch.active), die Felder behalten dort die System-Auswahl; der iOS-Test von außen zählt nur, ob der Text unverändert bleibt (Lauf 40: 4/4). Offen: Ursache klären (Verdacht: Qt meldet UIKit die Cursoränderung erst nachher, selectionWillChange/DidChange direkt nacheinander, und die Tastatur übernimmt ihr „aktuelles Wort“ an der neuen Stelle).
