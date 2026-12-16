# Qupil 2 – Klänge, Metronom und Lautstärke auf iPad/iPhone

**Stand:** 10.11.2026, Nachtrag 11.11.2026  
**Status:** Beschreibt gebautes Verhalten und Entscheidungen des Nutzers.

Anlass (10.11.2026): Am iPad klang „Probehören“ in den Einstellungen sehr laut, die echte Meldung im Unterricht dagegen so leise, dass sie wenig nützte. Der Qupil-Lautstärkeregler passte nicht zur Wirklichkeit.

## Ursache
- iOS spielt Mitteilungstöne in der Lautstärke **„Klingel- und Hinweistöne“** (iPad: Einstellungen › Töne, iPhone: Einstellungen › Töne & Haptik), unabhängig von der Medienlautstärke.
- Der Qupil-Regler skalierte nur die Klangdatei herunter (Standard 7 = 70 %).
- Probehören lief über QSoundEffect, also in **Medienlautstärke**.

## Entscheidung (vom Nutzer nach Vorschau bestätigt, 10.11.2026)
- Auf iPad und iPhone **kein Qupil-Lautstärkeregler**; Klänge kommen immer in voller Stärke (`AlertSound::volume()` = 10 unter iOS).
- Stattdessen Hinweis unter „Lautstärke“: „Die Lautstärke stellt das iPad ein: **Einstellungen › Töne › Klingel- und Hinweistöne**. Ist das iPad stumm geschaltet oder ein Fokus an, bleibt der Klang aus.“ (iPhone: „Töne & Haptik“) und „▷ spielt den Klang so laut, wie er nachher kommt.“
- ▷ und Klänge bei geöffneter App laufen unter iOS als Systemklang (`SystemAlerts::playLikeNotification()`, AudioToolbox `AudioServicesPlaySystemSound`) – gleiche Lautstärke und Stummschaltung wie die Mitteilung.
- Desktop und Android behalten den Regler.
- In main seit 62793fd (mit 1c16e0d, c966fa0). Oberflächentest-Fall `alert-volume` auf allen Plattformen grün.
- Hinweis an den Nutzer: Bei iPads mit Face ID kann „Aufmerksamkeitsprüfung“ (Einstellungen › Face ID & Code) Hinweistöne leiser machen, solange man aufs Display schaut.

## „Ähem“ (Klang vor Unterrichtsende, aus Qupil 1.4.1)
- Als Mitteilung zu leise. Die Aufnahme hatte DC-Versatz, Brummen unter 90 Hz und ein Grundrauschen nur 16 dB unter der Stimme; am Ende klingt das „hem“ in einzelnen Stimm-Knarzern aus.
- Erster Versuch nur verdichtet (c2c20d5): Rauschen wurde so laut wie die Stimme (vom Nutzer gehört: „fieses Rauschen“), zweiter (8f0b4d5): entrauscht, aber das verdichtete Ausklingen „schepperte“.
- **Jetzt (b8d867c, vom Nutzer als gut bestätigt, „ohne Scheppern“):** entrauscht (Hochpass 90 Hz, Tiefpass 9 kHz, Spektralsubtraktion, weiches Gate für die Pause), sanft verdichtet, natürlicher Ausklang ab 0,33 s, Spitzen um 5 dB begrenzt, Spitze −1 dBFS. Etwa 4 dB lauter als das Original (RMS −16,9 → −12,8 dB). Schritte reproduzierbar in `tools/sounds/clean_ahem.py`.
- Falls es im Unterricht noch untergeht, angebotene nächste Schritte: heller (2–4 kHz anheben) oder doppelt abspielen („Ähem … Ähem“).

## Metronom (iPad: Knacken, Tempo-Aussetzer, läuft gegen eine Profi-App auseinander, stoppt im Hintergrund)
- Ursache: QAudioSink lief auf dem Oberflächen-Thread mit 40 ms Puffer; Qt füllt den Puffer per Timer auf dem Thread des Sinks. Ein beschäftigter UI-Thread ließ ihn leerlaufen → Knacken, Lücke, und da das Tempo aus der Samplezahl kommt, rutschten alle späteren Schläge nach hinten.
- Behoben (a2d7512): Sink und `ClickGenerator` (eigene Datei) auf einem eigenen Thread „metronome audio“ (TimeCriticalPriority, `MetronomeOutput`), 120 ms Puffer; nächster Schlag aus Anker + n × Samples pro Schlag statt aufsummiert. iOS: Audio-Sitzung Playback + MixWithOthers (`AudioSession_ios.mm`), `UIBackgroundModes` audio → spielt im Hintergrund und bei Stummschaltung weiter. Android: unverändert (kein Hintergrund-Dienst).
- **Nachtrag 11.11.2026:** Am iPad spielte das Metronom im Hintergrund doch nicht weiter. Ursache: Qt stellt die iOS-Audio-Sitzung beim Öffnen jeder Tonausgabe (`QDarwinAudioSink::open`, auch für QSoundEffect) auf „Ambient“ zurück und gewann gegen Qupils „Playback“. Lösung (c5124e99): „Playback“ nach dem Start, zweimal pro Sekunde geprüft und beim Verlassen des Vordergrunds erneut gesetzt. Dabei gefunden: Der Takt-Timer lief auf dem falschen Thread, die Taktanzeige folgte nie dem Ton (behoben, Test „the beat moves“). Im Simulator lässt sich nur die Sitzung prüfen, nicht das Weiterspielen; daraus entstand die Testtext-Regel in `qupil2-testflight-regeln.md`. Am iPad später als funktionierend bestätigt (Testtext Build 47).
- Tests: `tst_metronome` (10 Minuten bei 60/97/113/240 bpm, jeder Klick auf seinem Sample; Tempowechsel). Alle Plattformen grün. Am echten iPad mit einer Metronom-App vergleichen.
- Stimmton: Die Frequenz (z. B. 442 Hz) wurde schon gespeichert. Der Nutzer meinte, auf Android sei sie zurückgesprungen, war sich aber nicht sicher und beobachtet es. Neuer Check in den Neustart-Phasen (442 Hz bleibt) ist auf Desktop, Android, iPhone und iPad grün.

## Am selben Tag behoben (dc07d26, dd6683d, f24eb99)
- **Unterrichtszeiten:** Eine getippte Uhrzeit wurde erst beim Verlassen des Feldes übernommen; direkt „Speichern“ (iPad: Tastatur bleibt offen) speicherte die alte Zeit. Jetzt zählt jede vollständige Uhrzeit sofort. Kein Raster, jede Länge möglich. Tab (Tastatur) bzw. Return („Weiter“) springt von Start zu Ende, Cursor vorne. Ende nicht nach Beginn: Hinweis „Das Ende muss nach dem Beginn liegen.“, Speichern geht nicht (wie beim fehlenden Namen). Kein automatisches Verschieben der anderen Zeit (stört beim ziffernweisen Tippen). Test-Fall `lesson-times`.
- **Veranstaltungen:** Instrument bei gemischten Ensembles hinter jedem Namen (`Qupil::Performers::line`, Unit-Test `performerLine`); gleiches Instrument weiter einmal am Ende; Schüler ohne Instrument nur ohne.
- **PDF-Tabellen:** Zellabstand 0,8 mm oben/unten, 1,6 mm seitlich, 2,5 mm über jeder Tabelle (vom Nutzer nach Vorschau bestätigt). Der Stundenplan-PDF wird dadurch etwas länger.
- Alles im TestFlight-Sammellauf 10.11.2026 22:05 (Build 43).
