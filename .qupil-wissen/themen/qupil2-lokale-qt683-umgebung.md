# Qupil 2 – Lokale Build- und Testumgebung mit Qt 6.8.3

**Stand:** 03.12.2026  
**Status:** Anleitung für den lokalen Linux-Rechner des Nutzers mit Qt 6.8.3 (dieselbe Qt-Version wie CI und Geräte). Die Cloud-Umgebung der Agenten baut seit dem 02.01.2027 ebenfalls mit Qt 6.8.3 (`tools/dev/qt68.sh --setup`, dann `tools/dev/check-all.sh`); auf diesem Rechner nehmen dieselben Skripte das vorhandene Qt, wenn `qmake6` im Pfad liegt.

## Voraussetzungen (tatsächlich geprüft)

| Bestandteil | Version / Pfad |
|---|---|
| Betriebssystem | Ubuntu 26.04.1 LTS, Kernel 7.0.0-44-generic |
| CPU | 8 Kerne |
| Qt | 6.8.3 in `/home/doitux/Programme/Qt/6.8.3/gcc_64` (`qmake -v`) |
| CMake | 4.2.3 |
| Ninja | 1.13.2 |
| GCC | 15.2.0 (Ubuntu 15.2.0-16ubuntu1) |

Vorhandene Qt-Module (in `lib/cmake` geprüft): Core, Gui, Sql, Qml, Quick,
QuickControls2, Multimedia, Network, LinguistTools, Test, DBus.

Benötigte Systempakete waren installiert, darunter `libgl1-mesa-dev`,
`libegl1`, `libxkbcommon-dev`, `libxkbcommon-x11-0`, `libxcb-cursor0`,
`libxcb-icccm4`, `libxcb-keysyms1`, `libxcb-shape0`, `libfontconfig1`,
`libdbus-1-3` und `ninja-build`.

Hinweis: Hier wurde – wie in der Desktop-CI – direkt mit CMake gebaut. `tools/dev/local-test.sh`
baut in einen Scratch-Ordner (`QUPIL_WORK`).

## Build-Ordner

Dauerhaft außerhalb des Repositories:

```
$HOME/Builds/qupil2-qt683/
├── teacher/   # Lehrer-App inklusive Tests (ca. 110 MB)
├── student/   # Schüler-App inklusive Tests (ca. 24 MB)
└── logs/      # Konfigurations-, Build- und Testprotokolle
```

## Konfigurieren und bauen

Lehrer-App:

```bash
BUILD_ROOT="$HOME/Builds/qupil2-qt683"

"$HOME/Programme/Qt/6.8.3/gcc_64/bin/qt-cmake" \
  -S /home/doitux/Projekte/Qupil/OpenCode/qupil2 \
  -B "$BUILD_ROOT/teacher" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$HOME/Programme/Qt/6.8.3/gcc_64"

cmake --build "$BUILD_ROOT/teacher" --parallel 2
```

Schüler-App:

```bash
"$HOME/Programme/Qt/6.8.3/gcc_64/bin/qt-cmake" \
  -S /home/doitux/Projekte/Qupil/OpenCode/qupil2/student \
  -B "$BUILD_ROOT/student" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$HOME/Programme/Qt/6.8.3/gcc_64"

cmake --build "$BUILD_ROOT/student" --parallel 2
```

In `teacher/CMakeCache.txt` zeigen `Qt6_DIR` und `Qt6Core_DIR` auf
`/home/doitux/Programme/Qt/6.8.3/gcc_64/lib/cmake/...`, nicht auf das
System-Qt.

Dauer: Lehrer-Build etwa 5 Minuten (347 Schritte), Schüler-Build etwa
2 Minuten (107 Schritte), jeweils mit maximal zwei parallelen Prozessen.

## Tests

Lehrer-App:

```bash
LD_LIBRARY_PATH="$HOME/Programme/Qt/6.8.3/gcc_64/lib:${LD_LIBRARY_PATH:-}" \
QT_QPA_PLATFORM=offscreen \
ctest --test-dir "$HOME/Builds/qupil2-qt683/teacher" \
  --output-on-failure --timeout 1800
```

Am 03.12.2026 bestanden alle Tests; die beiden Oberflächentests dauern je knapp 10 Minuten. Die UI-Tests durchlaufen die Phasen `first`,
`restart` und `reset`; Ergebnisse, Screenshots und Fehlerlisten liegen unter
`$BUILD_ROOT/teacher/ui-test/{phone,wide}/`.

Schüler-App:

```bash
LD_LIBRARY_PATH="$HOME/Programme/Qt/6.8.3/gcc_64/lib:${LD_LIBRARY_PATH:-}" \
QT_QPA_PLATFORM=offscreen \
ctest --test-dir "$HOME/Builds/qupil2-qt683/student" \
  --output-on-failure --timeout 600
```

Am 03.12.2026 bestanden alle drei Tests (zusammen etwa 40 s).

Protokolle: `$BUILD_ROOT/logs/teacher-configure.log`,
`teacher-build.log`, `teacher-ctest.log`, `student-configure.log`,
`student-build.log`, `student-ctest.log`. 

## Grenzen dieser Prüfung

- Nur Linux-Desktop mit `QT_QPA_PLATFORM=offscreen`; kein echter Bildschirm.
- Keine Android-, iOS- oder Gerätetests; Tastatur, Touch, Systemleisten und
  Plattformbesonderheiten sind damit nicht bestätigt.
- Keine GitHub-CI-, TestFlight- oder Release-Läufe.
- Die Tests verwenden ausschließlich die erfundenen Beispieldaten des
  Demo-Generators.
