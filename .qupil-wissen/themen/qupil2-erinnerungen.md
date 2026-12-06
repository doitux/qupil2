> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Erinnerungen für einen Unterricht (Stand 09.11.2026)

Anlass (09.11.2026): Beim Streichquartett (Ensembleunterricht) ließ sich eine Erinnerung („Vorspiel besprechen“) nur bei einem Schüler eintragen; umgekehrt kam eine Schüler-Erinnerung, die für den Einzelunterricht gedacht war, auch im Quartett. Nach Vorschau mit zwei Varianten wurde **Variante A** gewählt (vierte Art „Bei einem Unterricht“; die Eingrenzung einer Schüler-Erinnerung auf einen seiner Unterrichte, Variante B, wurde nicht gebaut).

## Arten (Feld `mode`)
- 0 beim Programmstart, 1 zu Beginn jeder Stunde, 2 bei einem Schüler – in jedem seiner Unterrichte (wie bisher, auch im Ensemble), **3 bei einem Unterricht – nur dort** (`lesson_id`, Schema 7).
- Eine Erinnerung nur für den Einzelunterricht eines Schülers = Art 3 mit seinem Einzelunterricht.

## Oberfläche (in main seit c6c761c)
- Editor: vierte Wahl „Nur bei folgendem Unterricht erinnern“ (Zusatz „nur dort, z. B. nur im Quartett oder nur im Einzelunterricht“) mit Unterrichtsauswahl; „Nur bei folgendem Schüler erinnern“ mit Zusatz „in jedem seiner Unterrichte“. Vom Schüler aus geöffnet, schlägt die Unterrichtswahl seinen Einzelunterricht vor.
- Unterrichtsansicht: Abschnitt „Erinnerungen“ mit „+ Erinnerung einrichten“ (öffnet den Editor mit diesem Unterricht); eigene Erinnerungen mit „Nur bei diesem Unterricht“.
- Stundenbeginn: Pop-up „Erinnerung für diesen Unterricht:“, abhakbar („Erledigt? – Erinnerung wird gelöscht!“); Systemmitteilung auf iOS/Android wie bei Schüler-Erinnerungen. Am Tag oben in den Hinweisen bis Stundenbeginn („Streicherensemble: …“, Tipp öffnet den Unterricht).
- Schülerseite: Erinnerungen seiner Einzelunterrichte stehen bei seinen Erinnerungen mit „Nur im Unterricht am Di 14:00“. Erinnerungen von Gruppen/Ensembles stehen nur beim Unterricht.
- Mehr › Erinnerungen: „Bei dem Unterricht: \"Streichquartett\" (Fr 16:00)“.
- Unterricht löschen löscht seine Erinnerungen mit.

## Unterrichtsauswahl (seit 7a9836f, 09.11.2026)
Anlass: Die erste Auswahl war eine lange Liste mit automatischen Namen („EU-30-Rau-LinFuc · Di 18:30“), der Eintrag unter dem Finger war unlesbar (weiß auf fast weiß). Nach Vorschau vom Nutzer bestätigt:
- Eigenes Auswahlfenster `LessonPicker` (am Handy von unten, sonst mittig): „Abbrechen“, Titel „Unterricht wählen“, Suchfeld „Schüler oder Unterricht suchen“ (findet auch Schüler in Gruppen/Ensembles, dann „mit Lena Muster“ in der Zeile), Tages-Chips (Sprung zum Tag; der sichtbare Tag ist markiert), Überschriften je Tag, die beim Scrollen oben stehen bleiben („Heute · Dienstag“). Die Liste beginnt mit heute, unregelmäßige Unterrichte am Ende.
- Zeile: Uhrzeit, Kürzel (Initialen bei Einzelunterricht, Gruppensymbol sonst), als Titel bei Einzelunterricht mit automatischem Namen der Schülername, bei kleinen Gruppen die Vornamen, sonst der Unterrichtsname; darunter Art und Minuten bzw. Schülerzahl; Haken beim gewählten.

## Daten
- Schema 7: `reminder.lesson_id`, über `Schema::addedFields()` und `Store::catchUp()` (wie `membership.shared_key`). Ältere Builds synchronisieren weiter, zeigen Art-3-Erinnerungen aber erst nach dem Update.

## Tests
- Oberflächentest-Fall `lesson-reminder` (aus der Unterrichtsansicht des Ensembles angelegt, über die neue Auswahl mit Tages-Chip und Suche gewählt, als Art 3 gespeichert, nicht beim laufenden Einzelunterricht; Einzelunterrichts-Erinnerung auf der Schülerseite, Ensemble-Erinnerung nicht). Die Lesbarkeitsprüfung (Kontrast) läuft bei jedem Screenshot mit. Grün auf Desktop (Linux, Windows, macOS), Android-Emulator, iOS-Simulator iPhone und iPad (09.11.2026). In TestFlight Build 42.

## Leihnoten zurücknehmen (Wunsch einer Kollegin, gleicher Commit 7a9836f)
- Schülerseite › „Leihnoten“: jedes ausgeliehene Heft als Karte (Nummer, Verlag, „seit …“) mit Knopf „Zurückgegeben“. Danach Hinweis „„60 Etüden op. 45“ ist zurück in der Bibliothek“ mit „Rückgängig“ (5 s); Rückgängig verleiht wieder mit dem ursprünglichen Datum. Tipp auf die Karte öffnet das Heft in der Notenbibliothek.
- Test-Fall `loan-return` (zurückgeben, Hinweis, Rückgängig stellt Schüler und Datum wieder her), auf allen Plattformen grün.
