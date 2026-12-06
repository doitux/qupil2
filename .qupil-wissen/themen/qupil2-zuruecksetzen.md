> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Zurücksetzen auf einem Gerät; Mac-App und iPad-App auf dem Mac (Stand 19.11.2026)

## Anlass
- Ein Kollege hat ein neues MacBook versehentlich per WLAN mit seinem iPad gekoppelt (der Stundenplan kam vom iPad), wollte aber die Nextcloud nutzen. Danach konnte er in kein Textfeld tippen.
- Er fragte, ob man Qupil ganz zurücksetzen kann, als wäre es neu installiert.

## Ursache für das Tippen: iPad-App auf dem Mac
- Auf dem MacBook lief nicht das Mac-Qupil, sondern die iPad-App aus TestFlight (Build 47, Commit ca6fcee; Apple-Silicon-Macs führen iPad-Apps aus). Erkennbar an „Build ca6fcee“ oben links und an der Menüleiste „Bearbeiten / Darstellung / Fenster / Hilfe“, die macOS nur iPad-Apps gibt (das Mac-Qupil hat keine eigene Menüleiste).
- In dieser Umgebung erreicht die Mac-Tastatur die Qt-Textfelder nicht (Qt für iOS nimmt Text über den Weg der Bildschirmtastatur an). Tippen und Einfügen gehen nirgends in Qupil. Mit der WLAN-Kopplung hat das nichts zu tun; WLAN und Nextcloud lassen sich zusammen nutzen.
- Lösung: auf dem Mac das Mac-Qupil von der Nightly-Seite (`Qupil-macOS-universal-nightly-<Commit>.zip`), die iPad-App dort löschen.
- Vorschlag an den Projektinhaber: In App Store Connect die Verfügbarkeit „iPhone- und iPad-Apps auf Mac-Computern mit Apple Silicon“ abschalten (nur dort möglich, nicht im Code).
- Nightly-Seite (publish-nightly.sh): Seit macOS 15 kommt man mit Rechtsklick › Öffnen nicht mehr an Gatekeeper vorbei; dort steht jetzt Systemeinstellungen › Datenschutz & Sicherheit › „Dennoch öffnen“ und der Hinweis, auf dem Mac nicht die iPad-App zu nehmen.

## Mac-App stürzte beim Start ab: Signatur (behoben, main 0bbe3ef)
- Absturzbericht vom MacBook (Apple Silicon, macOS 27.2.1): `EXC_BAD_ACCESS (SIGKILL (Code Signature Invalid))` direkt beim Start des Nightly-ZIPs.
- Ursache: Der Linker signiert das Programm, danach schreibt Qts Deploy-Schritt die Bibliothekspfade um und kopiert Frameworks und Plugins hinein. Die Signatur passt dann nicht mehr, Apple Silicon beendet die App. Die bisherigen Tests starteten nur die App aus dem Build-Ordner, nicht die aus dem ZIP.
- Fix (dd004d9): `cmake --install` signiert am Ende das ganze Qupil.app neu (ad hoc, ohne Apple-Zertifikat; Gatekeeper fragt weiterhin einmal).
- Neuer CI-Schritt (Desktop, macOS) „Check the Mac app from the ZIP“: ZIP entpacken wie ein Nutzer, `codesign --verify --deep --strict`, beide Architekturen (arm64, x86_64), Start mit `--smoke-test`.
- Getestet auf macOS 15 (CI), auf macOS 27 noch nicht bestätigt.

## Neu: „Qupil auf diesem Gerät zurücksetzen“ (main fba603d)
- Ort: Einstellungen › Daten und Backups, letzte Zeile (orange). Nicht im Testmodus; während eines Syncs kommt der Hinweis, es gleich noch einmal zu versuchen.
- Eine Rückfrage sagt, was geht und was bleibt. Dann legt Qupil zuerst ein Backup an (`backups/before-reset-<Zeit>.db`, die letzten 10 bleiben). Gelingt das nicht, wird nichts gelöscht.
- Danach ist auf diesem Gerät weg:
  - die Daten; mit der neuen Datenbank gibt es auch eine neue Geräte-ID für den Sync
  - Nextcloud-Anmeldung und Serveradresse, der Gerätename (wieder der des Rechners)
  - WLAN-Kopplungen und die WLAN-Identität (andere Geräte sehen ein neues Gerät; die alte Kopplung dort kann man aufheben)
  - aufbewahrte Entwürfe
- Darstellung, Sprache und Klänge bleiben. Andere Geräte und der Nextcloud-Ordner werden nicht angefasst.
- Danach kommt der Startbildschirm wie bei einer Neuinstallation, ganz oben „Daten von vor dem Zurücksetzen“ mit „Wiederherstellen“. Das spielt das Backup zurück, wie jedes Backup mit neuer Geräte-ID und mit Rückfrage vor dem nächsten Sync-Beitritt. Sobald wieder Daten da sind, wird es nicht mehr angeboten; die Datei bleibt im Backup-Ordner.
- Technik: `App.resetDevice()` (AppController), Signal `deviceReset` → `SyncController::resetAll`, `WifiController::resetAll`; `App.resetBackup` für den Startbildschirm (QSettings-Gruppe `reset`).
- Test: UI-Test-Phase `--ui-test-phase reset` (Desktop über ui-test.cmake, Android und iOS über die Skripte). Geht über die Einstellungen, prüft Startbildschirm, Datenbankdatei, Einstellungen, Sync und WLAN, spielt das Backup zurück und vergleicht Schülerzahl und Geräte-ID. Grün auf Linux, Windows, macOS, Android, iPhone und iPad (19.11.); am Gerät noch nicht ausprobiert.
- In whats-new.txt mit „bitte am Gerät prüfen“ eingetragen.
- Hinweis zum UI-Test: Reine Texte (Text ohne Accessible.name), etwa Dialogtitel, sieht der Test nicht; er prüft Dialoge an ihren Knöpfen.
- iOS-Testlauf 53 (iPad, „Selecting text by touch“) war einmal rot: Beim Einsetzen kam „Qupil 2.0.0 (…)“ aus der Zwischenablage mit (das kopiert ein Tipp auf die Build-Plakette; die Zwischenablage des Simulators teilen sich alle Tests). Der Wiederholungslauf war grün – wackelig, nicht vom Zurücksetzen.

## CI-Störungen am 19.11.
- Ubuntu-Paketserver (503) und Maven Central („Could not find kotlin-stdlib-jdk8:1.9.20“) waren zeitweise nicht erreichbar; Linux- und Android-Jobs scheiterten daran, nicht am Code. Neu starten genügt. Deshalb blieb die Android-APK auf der Nightly-Seite zunächst auf b925a61.
- Die lokale Arbeitskopie hatte veraltete Fetch-Einträge für gelöschte Branches (`older-copy-hint` u. a.), `git fetch` brach ab. Jetzt `+refs/heads/*:refs/remotes/origin/*`.
