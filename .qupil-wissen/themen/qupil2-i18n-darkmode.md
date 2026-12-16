# Qupil 2 – Sprachen und Dark Mode

**Stand:** 15.10.2026  
**Status:** Beschreibt gebautes Verhalten und Entscheidungen des Nutzers. Bei Abweichungen gilt der Code.

## Sprachen
- Englisch ist Quellsprache und Fallback (immer als Basis-Übersetzer geladen).
- Deutsch = Wortlaut aus 1.4.1. Nur technisch bereinigt, dazu 27 Rechtschreibfehler und eine inhaltliche Korrektur (Stimmton „H“ → „B“, die Tondatei hat 466 Hz).
- Französisch und Spanisch in der Sie-Form (vous / usted).
- Texte ID-basiert (qsTrId / qtTrId; anfangs 515, inzwischen deutlich mehr). Die einzige Quelle ist der Katalog in `tools/i18n/` (Schüler-App: `student/i18n/strings.py`); daraus entstehen die TS-Dateien.
- Spracheinstellung: „system“ (Standard) oder en/de/fr/es. Wird pro Gerät gespeichert, nicht synchronisiert, und wechselt live.
- 32 Texte aus 1.4.1 wurden bewusst nicht übernommen (Tastenkürzel, SDL-Fehler, Konvertierung vor 1.0 usw.).

## Dark Mode
- Theme.qml mit Farb-Tokens. Modus „system“ (Standard, folgt Qt.styleHints.colorScheme live), „light“ oder „dark“. Wird pro Gerät gespeichert.
- Look: Aubergine-Schwarz #121014, Akzent Pflaume aufgehellt #A35C88, Lime #C9F36B bleibt Signalfarbe.
- Alle Text/Hintergrund-Paare erreichen WCAG AA.
- Farben, die in Notizen gesetzt wurden, werden beim Anzeigen im Dunkelmodus aufgehellt (Theme.noteColor), nicht beim Speichern.
- Einstellung unter Einstellungen › Auf diesem Gerät › Darstellung: System / Hell / Dunkel, darunter die Sprache (anfangs unter Mehr › Darstellung).

## Offen
- Eigene Farben im Stundenplan (falls übernommen) gegen das Theme abstimmen.
