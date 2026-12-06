> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Zweimal Einzelunterricht pro Woche (Stand 07.11.2026)

Anlass (07.11.2026): Eine Schülerin hat montags und donnerstags Einzelunterricht. Bisher hatte jeder Unterricht eigene Notizen; gewünscht ist, dass beide Stunden dieselben Notizen zeigen, ohne jedes Mal zu überlegen, für welchen Tag man einträgt. Sonderfall, soll aber berücksichtigt werden – auch später im Übeheft (Aufgaben für beide).

## Entscheidungen (07.11.2026, nach Vorschau mit 6 Bildern)
- Formulierung: **„Beide Stunden gemeinsam führen“** (bei 3+ Stunden „Alle Stunden …“), Erklärung „Montag und Donnerstag zeigen dieselben Notizen, Planungen und Werke.“ Bewusst ohne „Notizen“ im Namen, damit es auch für Aufgaben passt.
- **Werke gehören dazu** (nicht nur Notizen und Planung).
- **Im Unterricht-Editor steht der Schalter standardmäßig auf „an“.**
- Nur wöchentlicher **Einzelunterricht**; bei Gruppen, Ensembles, unregelmäßigem Unterricht oder nur einem Unterricht taucht nichts davon auf.

## So sieht es aus (in main seit 07.11.2026, Commits 08413b7 und 6d89e15; im TestFlight-Sammel-Lauf 07.11. 22:05)
- **Schülerseite:** einmal eine Karte unter „Unterricht“: „Zweimal Einzelunterricht pro Woche – Lena hat Einzelunterricht am Montag und Donnerstag. Sollen beide Stunden dieselben Notizen, Planungen und Werke zeigen?“ [Gemeinsam führen] [Getrennt lassen]. „Getrennt lassen“ merkt sich Qupil für genau diese Unterrichte (Einstellung `keep_separate:<Schüler>`); kommt ein weiterer Unterricht dazu, fragt Qupil neu.
- **Unterrichtsauswahl:** gemeinsam geführt ein Eintrag mit „Mo 15:00 und Do 16:30 · gemeinsam“ darunter. Bei mehreren Unterrichten steht hinter dem Namen Tag und Uhrzeit (zwei Einzelunterrichte haben denselben automatischen Namen). Im Menü der Schalter „Beide Stunden gemeinsam führen“.
- **Unterricht-Editor:** Kommt ein Schüler in einen wöchentlichen Einzelunterricht, der schon an einem anderen Tag Einzelunterricht hat: „Gemeinsam mit Montag führen – Lena hat schon Einzelunterricht am Montag um 15:00 …“, an.
- **Laufende Stunde / Tagesübersicht / Stunden-PDF:** letzte Notiz und Werke aus beiden Stunden. Planung gilt für die nächste der beiden Stunden; „Auf nächste Stunde schieben“ schiebt von Montag auf Donnerstag.
- Schülerliste: der Unterrichtsname nur einmal.

## Daten
- Schema 6: Feld `membership.shared_key`. Teilnahmen desselben Schülers mit gleichem Schlüssel sind „gemeinsam geführt“. Nichts wird kopiert oder verschoben: Qupil liest Notizen, Planungen, Werke aller dieser Teilnahmen (`DataService::together()`).
- Neue Notiz/Planung gehört zum Unterricht ihres Wochentags (`membershipOn()`), auch wenn das Datum geändert oder eine Planung verschoben wird. Deshalb bekommt beim Trennen jede Notiz wieder ihren Tag.
- Wird ein Unterricht Gruppe oder unregelmäßig, verlässt er die Verbindung.
- **Sync mit älteren Builds:** Ältere Builds synchronisieren weiter, zeigen die Stunden aber getrennt. Nach dem Update wendet `Store::catchUp()` den Schlüssel aus dem Änderungsprotokoll an (neuer Mechanismus `Schema::addedFields()`, Test `catchesUpNewFields`). Eine Datenbank, die einmal auf Schema 6 ist, öffnet eine ältere Qupil-Kopie nicht mehr (Hinweis „ältere Kopie“, siehe qupil2-aeltere-kopie.md).

## Tests
- Oberflächentest-Fälle `together` (Karte, gemeinsam führen, Montags-Notiz und -Werk am Dienstag, Planung für die nächste Stunde gehört zum Montag, Schalter im Menü, wieder getrennt) und `together-new` (Unterricht-Editor, Schalter an). Lokal 21/21 (Handy und breit) und Neustart-Hälfte grün; auf GitHub grün: Desktop (Linux, Windows, macOS), Android-Emulator, iOS-Simulator iPhone und iPad (dort brauchte der erste Tipp auf den Suchtreffer im Schülerauswahlfeld einen zweiten Anlauf, weil er nur die Tastatur schloss – der Test tippt nach).

## Später
- Übeheft: Aufgaben für beide Stunden (siehe qupil-uebeheft-konzept.md).
