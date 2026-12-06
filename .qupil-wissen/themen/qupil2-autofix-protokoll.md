> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Auto-Fix-Protokoll

Eindeutige Fehler behebt Claude selbstständig (vereinbart 06.11.2026): Fix auf einem Zweig `fix/…` mit Testfall, geprüft mit Unit-Tests und Oberflächentest (Linux, Windows, macOS; bei mobilen Fehlern Android-Emulator bzw. iOS-Simulator), erst wenn alles grün ist nach main. Hier steht, was gefunden und erledigt wurde; oben, was eine Entscheidung braucht.

Vor jedem Commit von Oberflächen-Änderungen (gewünscht 09.11.2026): neue Listen, Menüs und Pop-ups im Oberflächentest öffnen, Eintrag markieren, Screenshot ansehen; die Lesbarkeitsprüfung läuft dabei automatisch.

Plattform-Tests: abends ab 22:05 vom TestFlight-Sammel-Lauf gestartet, jeweils nur wenn sich für die Plattform etwas geändert hat (Android, Desktop mit Tour und Bildvergleich, iOS). Morgens um 07:13 meldet eine geplante Aufgabe TestFlight-Build und Test-Ergebnisse zusammen.

**Selbst erledigt (ohne Rückfrage):** Abstürze, Hänger, QML-Warnungen; was ein Test findet; Abweichungen vom vereinbarten Verhalten; falsche/abgeschnittene Texte; Layout-Fehler auf einer Plattform; fehlende Namen für Screenreader; Tests reparieren und ausbauen.
**Mit Entscheidung:** neue Funktionen und sichtbar andere Bedienung; mehrere vernünftige Lösungen; gespeicherte Daten, Sync-Format, Übernahme aus 1.x; TestFlight außerhalb der Sammelzeiten, Verteilen an die externe Gruppe; Datenschutz.

## Wartet auf dich

- (nichts)

## Gefunden, noch offen

- 23.11. Desktop (Linux breit, Windows hoch und breit) und iOS (iPhone), nächtliche Tests auf 9aaaaf9 (Build 56): `booklet-questions` scheitert in Schritt 14 – nach „Gelesen“ steht „Frage vom …: UI-Frage zwei“ noch da; danach `restart-prepare` Schritt 2 (Tipp auf „Notiz“) und `restart-draft` Schritt 1 („Notiz speichern“ nicht zu sehen), vermutlich Folgefehler. macOS (beide Größen), iPad und Android grün.
- 06.11. Android: Baut Android das Fenster aus einem Grund neu auf, den eine App nicht abfangen kann (z. B. geänderte App-Ressourcen kurz nach einer Installation), startet Qupil neu (statt schwarz zu bleiben, Entwurf bleibt). Kein Handlungsbedarf, nur zur Kenntnis.
- 13.11. iOS, idb-Teil (Taps von außen, optional): Qupil wird jetzt abgewartet (10–16 s), danach wartet der Test bis 30 s auf „OK“ der Start-Erinnerungen und öffnet nachts (echte Uhr, keine laufende Stunde) die erste Einzelstunde. Stand Lauf 50: „OK“ wird von idb noch nicht gefunden; am iPhone liegt die angetippte Stunde unterhalb des sichtbaren Bereichs (idb tippt dann daneben), am iPad öffnet sich die Notiz, „Abbrechen“ findet idb nicht. Nur das Testwerkzeug, keine Pflichtprüfung; die Pflichtfälle laufen in Qupils eigenem Oberflächentest.

## Erledigt

- 07.11. iOS-Simulator: Tipp auf einen Suchtreffer bei offener Tastatur braucht dort zwei Anläufe (Schülerliste, Schülerauswahl im Unterricht-Editor). **Am iPad mit Build 39 reicht ein Tipp** (vom Nutzer geprüft) – nur eine Eigenheit des Simulators, kein Fehler in Qupil. Der Test tippt im Simulator weiter nach und notiert es.
- 13.11. Android 11.11. (f52dbef, Touch-Auswahl 9 von 13, „Qupil 2.0.0 (f52dbef)“ in der Notiz): kein Fehler in Qupil. Der Text kam aus der Zwischenablage (ein früherer Fall tippt auf die Version, das kopiert sie) und wurde vom damaligen Test über „Einsetzen“ eingefügt; der Test setzt die Zwischenablage inzwischen selbst. Aktueller Lauf (57, ca6fcee): 30 von 30.
- 13.11. iOS 11.11. (f52dbef, Touch-Auswahl): kein Fehler in Qupil. iOS nutzt die Textauswahl des Systems (wie Build 42), Qupils Touch-Regeln sind dort aus; idb kann keinen Doppeltipp (Berührungen 0,6–1,8 s auseinander). Die Pflichtprüfungen (Text bleibt unverändert) sind grün, die übrigen Zeilen nur zur Information.
- 13.11. idb installiert sich: der idb-Teil läuft inzwischen (siehe offen oben).

| Datum | Fehler | Ursache / Lösung | Getestet auf | In main |
|---|---|---|---|---|
| 13.11. | iPhone-Simulator: „Notiz-Entwurf kam nach dem Beenden durch iOS nicht zurück“ (Lauf 41 und 46, Builds 46/47; nicht immer) | **Kein Fehler in Qupil, der Test löste es aus.** Der Entwurf ging nicht verloren, er wurde als Notiz gespeichert (Fehlerbild: „10.11.2026: Vor dem Neustart geti…“ beim Schüler). Nach dem Neustart öffnen die Start-Erinnerungen, dann kommt der Editor mit dem Entwurf darüber. Der Test tippte auf „OK“ der Erinnerung, die unter dem Editor lag; am iPhone gleitet der Editor von unten herein, und sein Speichern-Knopf lag in dem Moment genau dort. Lösung im Testwerkzeug: nichts antippen, was ein offenes Fenster (Editor, Dialog) verdeckt; nicht tippen, solange ein Fenster herein- oder herausgleitet. restart-draft prüft zusätzlich, dass der Editor nach den Erinnerungen offen ist und der Entwurf nicht als Notiz gespeichert wurde. Dabei aufgefallen: together-new tippte bisher „Montag“ im Tagesstreifen unter dem Editor statt in der Wochentag-Liste (bestand trotzdem); jetzt wird die Liste geöffnet, bis sie offen ist, und Montag geprüft | iOS-Simulator iPhone/iPad (Pflichtfälle 26/26 + Neustart, Entwurf von außen kam zurück), Android-Emulator, Desktop 3 Systeme + Oberflächentest | 6f4f46e |
| 13.11. | macOS/iOS: Oberflächentest, Screenshot-Tour und Rauchtest schrieben in die **echten** Einstellungen (im iOS-Simulator blieb so „Hell“ aus dem Test für den normalen Start; die Dunkelmodus-Bilder waren hell) | QSettings nutzt auf Apple-Geräten die Organisations-Domain, nicht den Namen; jede Testart bekommt eine eigene Domain (`uitest.qupil.de` usw.). Danach: Qupil folgt im Simulator dem Dunkelmodus, laufend und beim Start | iOS-Simulator iPhone/iPad, Desktop 3 Systeme + Oberflächentest | 0120815 |
| 13.11. | iOS-Test: idb- und Dunkelmodus-Bilder schwarz | Qupil braucht im Simulator beim normalen Start 10–16 s bis zum ersten Bild, der Test wartete nur 6–8 s. Jetzt wartet er (bis 60 s) und notiert die Zeit; Qupils gespeicherte Darstellungs-Einstellung steht im Bericht | iOS-Simulator | 6f4f46e |
| 09.11. | Auswahllisten (z. B. Unterricht bei Erinnerungen): Eintrag unter dem Finger unsichtbar, weiß auf fast weißem Grund (vom Nutzer gefunden, Android) | Eigene Zeilen in `ChoiceField`: zartrosa unter dem Finger, gewählter Eintrag fett in Pflaume. **Neu im Oberflächentest: Lesbarkeitsprüfung** – jeder Screenshot und jedes Fallende wird auf Text mit Kontrast unter 2:1 geprüft; neue Listen/Menüs/Pop-ups bekommen einen Fall, der sie öffnet und einen Eintrag markiert | Desktop 3 Systeme, Android-Emulator, iOS-Simulator iPhone/iPad | b6d38d1 |
| 06.11. | Notiz-Entwurf weg, wenn Android Qupil kurz nach dem Wechsel in den Hintergrund beendet | Qts `Settings` schreibt erst nach 500 ms → `App.keepDraft` schreibt sofort (QSettings + sync) | Android-Emulator, Desktop | c94acc6 |
| 06.11. | 11-Uhr-Klasse um 14:20 unter „Später heute“ (Handy) | Überschrift „Unterricht“, sobald eine frühere Stunde in der Liste ist | Desktop | d7e41fd |
| 06.11. | Schülersuche und Hell/Dunkel-Schalter ohne Namen für Screenreader | Name aus Platzhalter bzw. Text | Desktop, Android | e08dbfc |
| 06.11. | Erinnerungen „bei Stundenbeginn“ richteten sich nach der echten Uhr statt nach Qupils Uhr (nur bei vorgetäuschtem Tag sichtbar: Tour, Test, `--date`) | `ReminderAlert` nutzt `Qupil::Clock` | Desktop, iOS | a75f8e0 |
| 06.11. | Absturz bei der Schülersuche auf Android (Qt `polishItems` auf ein gerade zerstörtes Element; bei jedem Buchstaben werden die Zeilen neu gebaut, jede mit RowLayout/ColumnLayout) | Zeilen ohne Layouts (Anker + Column), gleiche Optik | Android-Emulator (vorher 2 von 3 Läufen abgestürzt, danach keiner), Desktop; iOS in der nächsten Nacht | 589d911 |
| 06.11. | Testläufe: Mitteilungs-Dialog von iOS über dem Fenster, Emulator-Grafik hing (Shader-Zwischenspeicher über die GL-Leitung), Tests voneinander abhängig, Tippen vor der Tastatur | Tests/Testbau angepasst (nur Testbau, keine Änderung für Geräte) | iOS-Simulator 18/18, Android-Emulator 18/18 + Neustart, Desktop 3 Systeme | c974e63 |
