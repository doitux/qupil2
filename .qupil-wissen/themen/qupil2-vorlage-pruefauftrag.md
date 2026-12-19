# Vorlage: Prüfauftrag an den Reviewer

Verbindlich nach Leitlinien §4.7 (Nutzerauftrag 18.12.2026): Ein Prüfauftrag umfasst **immer den gesamten neuen
und geänderten Code**, nie nur einzelne Stellen. Die Verdachtsmomente des ausführenden Agenten kommen
zusätzlich dazu. Der Agent füllt die Platzhalter aus und gibt den Text dem Nutzer zum Kopieren.

---

**Prüfauftrag: PR #‹Nummer› (Qupil 2, ‹Thema›), vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `‹Branch›`, PR #‹Nummer›, Basis `main`. Prüfe den neuesten Stand des
Branches.

**Dein Auftrag ist der gesamte neue und geänderte Code, in der Tiefe:** der vollständige Diff
`main...‹Branch›` (‹Dateien› Dateien, ‹+/−› Zeilen; erzeugte Übersetzungsdateien in `i18n/` kannst du
überspringen). Dazu gehören: ‹Bereiche: C++, QML, Tests›.

Der Prüfbericht `‹Pfad›` nennt Fragen und Stellen, an denen ich selbst etwas vermute: ‹Verdachtsmomente, kurz›.
Sie sind zusätzliche Hinweise und **begrenzen den Umfang nicht**. Am wertvollsten sind Befunde dort, wo ich nichts
vermutet habe.

Bitte achte besonders auf:
- **Fachliche Richtigkeit** gegen `.qupil-wissen/projekt-entscheidungen.md`, das Gesamtkonzept (D-01 bis D-36,
  I-01 bis I-29) und die Roadmap der Phase.
- **Datenwege:** halbe Zustände, Abbruch mittendrin, fremde Daten, mehrere Einträge, jeder Zustand der Daten.
- **Sicherheitsgrenzen S1–S5** (Leitlinien).
- **Grenze echte Daten / Testmodus:** echte Daten verhalten sich durch die Änderung nicht anders.
- **Oberfläche:** Handy und Tablet, mit und ohne Bildschirmtastatur, Barrierefreiheit, alle vier Sprachen.
- **Tests:** beweisen sie, was sie behaupten? Fehlen Gegenproben?
- **Abgleich mit den Leitlinien** im Bericht: stimmt er?
- **Offene Punkte** (`.qupil-wissen/themen/qupil2-offene-punkte.md`) dieser Phase: wirklich erledigt?

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile,
konkreter Ablauf, kleinste Korrektur, gezielter Test; Antworten auf die Fragen des Berichts; **am Ende**, welche
Dateien du vollständig, teilweise oder nicht gelesen hast und ob du Tests oder CI selbst geprüft hast.
