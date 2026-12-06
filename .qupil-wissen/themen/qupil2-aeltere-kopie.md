> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Ältere Kopie auf neueren Daten (Stand 03.11.2026)

Ergänzung zu qupil2-stand-sync-und-funktionen.md (Abschnitt „Daten übernehmen“).

## Anlass
Ein Tester (03.11.2026) hat am PC per Setup von Build 16 auf Build 21 aktualisiert und danach den Willkommensbildschirm mit „Diese Daten wurden mit einer neueren Qupil-Version erstellt (Datenversion 5)“ gesehen. Oben rechts stand Build 463d286 (29.10.): Er hat eine ältere Kopie gestartet, vermutlich über eine alte Verknüpfung auf einen alten ZIP-Ordner. Die Daten waren vollständig da. Gefährlich waren die angebotenen Knöpfe „Übernehmen“, „Backup zurückspielen“ und „Neu beginnen“, die die Daten ersetzen (mit Sicherung).

Rat an den Tester: nichts anklicken, Fenster schließen, Qupil über das Startmenü starten, alte Verknüpfung und alten ZIP-Ordner löschen.

## Behoben (Commit 6483579, PR #7, TestFlight Nr. 23)
- Startet eine Kopie auf Daten eines neueren Schemas, zeigt der Startbildschirm „Hier läuft eine ältere Qupil-Version“ statt „Willkommen bei Qupil 2“: Die Daten sind vollständig und unverändert, nur diese Version kann sie nicht öffnen.
- Desktop: „Gestartet wurde Qupil <Version (Build)> aus <Ordner>“.
- Windows: Ist per Setup ein Qupil an anderer Stelle installiert (Registry-Eintrag der festen AppId `{70C98A36-…}_is1`, HKCU und HKLM, Pfad aus DisplayIcon bzw. InstallLocation), steht „Installiert ist Qupil <Version> in <Pfad>“ mit Knopf „Installiertes Qupil starten“; diese Kopie schließt sich dann.
- Desktop: „Neueste Version herunterladen“ (Nightly-Seite) und der Hinweis, alte Verknüpfung und alten Ordner zu löschen, weil die Daten nicht darin liegen.
- Handy/Tablet: „Bitte aktualisieren Sie Qupil (TestFlight, App Store oder die neueste Android-Datei).“
- Die Auswahl, die Daten ersetzen würde, liegt hinter „Andere Möglichkeiten anzeigen“.
- Technik: AppController `dataTooNew`, `appFolder`, `installedApp`, `startInstalled()`, für die Screenshot-Tour `simulateNewerData()`; SetupPage.qml; Texte `setup.too_new.*` in allen vier Sprachen. Screenshots `01-older-copy-light`, `02-older-copy-dark`, `01-older-copy-phone`.

## Grenze
Der Hinweis wirkt nur in Kopien ab Build 6483579. Ältere Kopien (wie 463d286) zeigen weiter den alten Willkommensbildschirm. Für sie hilft nur der Rat oben.
