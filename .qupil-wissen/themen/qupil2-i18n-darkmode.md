> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Sprachen und Dark Mode (Stand 15.10.2026)

## Sprachen
- Englisch ist Quellsprache und Fallback (immer als Basis-Übersetzer geladen).
- Deutsch = Wortlaut aus 1.4.1. Nur technisch bereinigt, dazu 27 Rechtschreibfehler und eine inhaltliche Korrektur (Stimmton „H“ → „B“, die Tondatei hat 466 Hz).
- Französisch und Spanisch in der Sie-Form (vous / usted).
- 515 Texte, ID-basiert (qsTrId / qtTrId). Die einzige Quelle ist tools/catalog.py; build.py erzeugt die TS-Dateien.
- Spracheinstellung: „system“ (Standard) oder en/de/fr/es. Wird pro Gerät gespeichert, nicht synchronisiert, und wechselt live.
- 32 Texte aus 1.4.1 wurden bewusst nicht übernommen (Tastenkürzel, SDL-Fehler, Konvertierung vor 1.0 usw.).

## Dark Mode
- Theme.qml mit Farb-Tokens. Modus „system“ (Standard, folgt Qt.styleHints.colorScheme live), „light“ oder „dark“. Wird pro Gerät gespeichert.
- Look: Aubergine-Schwarz #121014, Akzent Pflaume aufgehellt #A35C88, Lime #C9F36B bleibt Signalfarbe.
- Alle Text/Hintergrund-Paare erreichen WCAG AA.
- Farben, die in Notizen gesetzt wurden, werden beim Anzeigen im Dunkelmodus aufgehellt (Theme.noteColor), nicht beim Speichern.
- Einstellung unter Mehr → Darstellung: System / Hell / Dunkel, darunter die Sprache.

## Offen
- Eigene Farben im Stundenplan (falls übernommen) gegen das Theme abstimmen.
