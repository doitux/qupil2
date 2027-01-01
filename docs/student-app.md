# The student app (practice book)

`student/` holds a second, small app for students and parents: the **practice book**.
The teacher's Qupil writes it; the student app shows it and sends short feedback back.
It is a CMake project of its own and shares only the booklet format and the encryption
with Qupil.

Names (decided 20.11.2026): in the stores "Qupil – Musik üben" / "Qupil – Music Practice",
under the icon "Qupil Üben" / "Qupil Practice" (French and Spanish: the English name).
In the teacher's Qupil the practice book is called "Qupil Üben" ("Mit Qupil Üben koppeln …");
in the student app the area is "Aufgaben" / "Tasks", and each teacher is an entry in the
settings. "Practice book" and "booklet" stay the names in the code; the Nextcloud folder
keeps the name "Qupil Übeheft", and the identifiers (`de.qupil.student`) stay.

```
cmake -S student -B build-student -G Ninja && cmake --build build-student
QT_QPA_PLATFORM=offscreen ctest --test-dir build-student
./build-student/qupil-student --demo            # the example, without any cloud
```

Options: `--data-dir`, `--today yyyy-MM-dd`, `--lang de|en|fr|es`, `--demo`,
`--size WxH`, `--screenshot file.png` (save the window and quit), `--smoke-test`.
Qt 6.8, in CI and locally (`tools/dev/student-test.sh`).

## How it works

No server of Qupil's own and no account. Everything goes through the teacher's
Nextcloud, end-to-end encrypted:

1. For a coupled student the teacher's Qupil keeps a folder in its Nextcloud
   (`Qupil Übeheft/<random>`, next to the sync folder `Qupil`), shared by a **public link with a password**. The link
   may read and add files, nothing else (permissions 5; read only where the admin
   forbids uploads by link – then no feedback comes back).
2. The teacher shows a **QR code** (or sends the link). It holds the Nextcloud address,
   the link token, its password and a 32-byte key:
   `https://qupil.de/u#<base64url JSON {v,s,t,p,k}>`. The part after `#` never reaches
   any web server.
3. Qupil writes `heft.qupil` into the folder: the booklet as JSON, compressed and
   sealed with XChaCha20-Poly1305 (Monocypher), associated data `qupil-booklet-1`.
4. The student app reads it through Nextcloud's public WebDAV
   (`/public.php/dav/files/<token>/heft.qupil`, Nextcloud 29+; older ones: the old
   `/public.php/webdav/`, signed in with token and password).
5. Feedback and questions go back as `fb-<device>-<ms>.qupil` (associated data
   `qupil-feedback-1`). Each file holds **all** the device said since it took the booklet, so a lost
   upload loses nothing. Qupil reads every file it can open and takes the newest word per part of an answer
   (`BookletInbox`, `src/shared/AnswerMerge.h`), deletes the files a newer one of the device replaces (see below) with its own
   login once everything is stored, and echoes the merged feedback in the next booklet (the student's other devices see it).

Code: `src/shared/Booklet` (link, sealing, file names), `src/shared/BookletInbox`
(teacher: collecting feedback), `src/shared/NextcloudShares` (teacher: links via the OCS
share API), `src/shared/QrCode` (teacher: the QR code, `3rdparty/qrcodegen`),
`student/src/StudentApp` (the app's state), `student/qml` (interface).

## The booklet (format 1)

```json
{
  "format": 1, "written": "2026-11-20T13:00:00Z",
  "teacher": "Ms Rau", "student": "Jonas", "instrument": "Viola",
  "uploads": true, "allow": {"feedback": true, "questions": true},
  "next": [{"date": "2026-11-24", "start": "15:30", "end": "16:30", "place": "Room 6",
            "changed": "Room 6 instead of room 4", "cancelled": false, "reason": ""}],
  "tasks": [{"id": "…", "date": "2026-11-17", "title": "Bourrée bars 17–24 slowly",
             "hints": ["Right elbow relaxed"], "kind": "practice", "since": "2026-11-03"}],
  "feedback": {"<task id>": {"practiced": 3, "works": 2, "done": false, "at": 1763600000000}},
  "pieces": [{"title": "Bourrée", "composer": "J. S. Bach", "since": "2026-09-20", "ready": true}],
  "events": [{"date": "2026-12-11", "time": "18:00", "name": "Winter recital",
              "place": "Hall", "contribution": "Bourrée"}]
}
```

- `kind`: `practice` (feedback "practised: a lot / some / hardly" = 3/2/1 and
  "works: well / so-so / not yet" = 3/2/1) or `todo` (only a tick, e.g. get the music).
- `since`: a task that stays open over several lessons keeps its first date.
- The app refuses a higher `format` ("update the app") and a booklet it cannot open
  ("ask for a new code"); an ended link shows "ended by your teacher", the last state
  stays readable.
- Only what the teacher marked for the student goes in; private notes never do.
- `feedback` echoes what the teacher's Qupil has: a field nobody answered can be missing (0). An
  app since phase 4 sends the whole answer as before, plus `times` (when each part was said, see
  format 2); a teacher's Qupil from before ignores them. `times` never stands in `feedback`: an old app
  would send them back unchanged.
- `feedbackTimes` (since phase 4): `{task: {part: ms}}`, when each part of what `feedback` echoes was
  said. Beside the answers, so an old app does not see it. The app needs it twice: to show the newest
  word of its own and the others', and to repeat a part that was not tapped with the age it has. Without
  it (a teacher's Qupil from before) the app sends a part it did not say itself without a time: that says
  nothing to a Qupil of now. Two limits remain beside older versions: a tap in an app from before phase 4
  makes all parts of its answer new, and an answer given offline can stand behind the echo of a Qupil
  from before until it was sent (and is lost when another part is tapped before that).
- `uploads` (since 11/2026): the teacher's Nextcloud takes uploads by link at all. Without
  the field the app goes by `allow` (both are off without uploads).

## The booklet with the task model (format 2, `heft2.qupil`)

Written by a teacher's Qupil with the task model (schema 9; until phase 6 the test mode only)
**next to** `heft.qupil`. A new student app reads `heft2.qupil` and falls back to `heft.qupil`;
an old one goes on reading `heft.qupil`, which is made from format 2 then
(`DataService::practiceBooklet`, `practiceBookletForOldApps`). `next`, `pieces`, `events` and the
header are as in format 1.

```json
{
  "format": 2, "allow": {"feedback": true, "questions": true, "days": true},
  "cards": [{"id": "…", "lesson": "single", "weekdays": [1], "start": "15:30",
             "round": "<closing id>", "date": "2026-11-17", "last": "2026-11-17",
             "tasks": [{"id": "…", "title": "Bourrée", "kind": "practice", "state": "active",
                        "answer": true, "since": "2026-11-03",
                        "points": [{"id": "…", "text": "Bars 17–24 slowly", "done": ""}]}]}],
  "answers": [{"task": "…", "round": "…", "practised": 3, "works": 2, "done": false, "at": 1763600000000,
               "times": {"practised": 1763600000000, "works": 1763500000000, "done": 1763500000000}}],
  "days": {"2026-11-18": {"on": true, "at": 1763600000000}}
}
```

- One entry of `cards` per lesson card with something given, in the order of the week; with
  `allow.days` also one whose lessons gave nothing (`tasks` empty), so the app knows since when
  its practice days count. It makes no section on the page. The
  title of a lesson never goes out (it holds names): only `lesson` (`single`, `group`,
  `ensemble`), weekdays and start.
- `state`: `active`, `paused` (with `until`, may be empty) or `done`. `answer`: the round gave
  the task, so the app asks "practised / works"; `done` of a point: the day it was ticked.
- `practised`: 3 much, 2 some, 1 a little, 4 not at all (0 nothing chosen); `works` as before.
- `date`: the lesson the round began in. `last`: the last lesson held on the card, also one that
  gave nothing to practise and so began no round; the practice days count since it.
- `since`: the first lesson the running task was given in ("open since").
- `times`: when each part of an answer (`practised`, `works`, `done`) was said; `at` is the
  newest of them. A tap gives only its own part a new time, and a device sends only what it said
  itself. A part that is missing says nothing; 0 with a time was taken back on purpose. What counts
  is decided by one function, `Booklet::mergeAnswers()` (`src/shared/AnswerMerge.h`), in the
  teacher's Qupil and in the student app: per part the newest word of all devices, at the same
  instant the larger value. The teacher's Qupil keeps every word, also one that changes nothing
  now, so the order in which files arrive makes no difference. `seen` (only where it matters):
  the time of a later word that does not count just now, an old app's "nothing chosen" beside
  "not at all"; what the student chooses next gets a time after it. An answer with a value nobody can choose is no answer. An app from
  before format 2 has one time for the whole answer: there the newer answer still brings all its
  parts along, as until now.
- `round`: the closing the tasks were given in. Every answer names it, so a late one counts for
  the lesson it was meant for and never for the next one. Only answers of the current round are
  echoed.
- `days`: the days the student marked as practised, the newer word (`at`) per day counts (yes or
  no with a time, anything else is no word: `Booklet::wordOfADay`). Only
  with `allow.days` (`coupling.allow_days`, a switch of the teacher); days older than 120 days
  are dropped.
- **Only `Practice::studentState()`** goes in: what a closing gave, without what is private or
  removed since. Only what belongs to this
  student, this card and this task, no task that is only planned or that no lesson gave (the
  closings' internal states say which), and no point that is a draft. A
  card whose closings are broken or cannot be read (no state can be told; `Practice::stateIsKnown`
  looks at every task and point), or one that names a task or a point another device of the teacher
  made and that is not here yet: neither file is written, the student keeps the last one (`DataService::bookletReady`).
- In the format 1 made from it a task is named `<task id>~<round id, 22 characters>`
  (`src/shared/OldAppName.h`): a new name every round, so an old app starts without an answer and
  its answers find their round. A student app that was updated finds its own answer under that
  name until the teacher's Qupil has sent it back. `answers` stand in this file too: a new app
  that finds only this one (the other is missing just now) reads and answers as in format 2, with
  "not at all", an
  old one does not look at them. A running task no round asks about (added by a correction after a
  lesson without tasks) stands there too, as `<task id>~` with `"answer": false`: the app of now shows
  it without choices. One from before phase 4 offers them all the same; what is tapped there is for no
  lesson and is not taken in, until the next lesson gives the task the name of its round.

## What comes back, and which devices have the booklet

A device uploads `fb-<device>-<ms>.qupil` (sealed with the booklet's key, purpose
"feedback"): `{"device", "written", "feedback", "answers", "days", "questions", "since"?,
"left"?}` (`answers` and `days`: format 2, the ones of the last 120 days, so an answer given
without a connection still arrives after the next lesson). Every file
holds what the device said since it took the booklet. The teacher's Qupil reads all files it can
open, stores what they say, and then deletes the ones older than the newest readable file of the
device (`Booklet::collect`, `src/shared/BookletInbox`). A newer file that cannot be opened replaces
nothing, and nothing is deleted when it could not be stored or is for a task, a lesson or a
correction this device of the teacher has not heard of yet (for 120 days; what was removed does not
wait). A device that was coupled anew has a newest file without its earlier answers, and two devices
can share a name (one set up from the other's backup). In the book of today Qupil notes beside an
answer when each part was said (`partTimes` in `task.feedback`; the student's app gets the times as `feedbackTimes`, a Qupil of
before does not look at it and writes answers without it). So what is known keeps its age whichever
files are there: one can be missing just now, or a Qupil of before on the teacher's other device
deleted it. Without that note the very answer is looked for among the files; when it is not there, what
was chosen is as old as the answer's one time says (a guess that can be too young), and "nothing" is no
word, since a Qupil of before writes it for every part a file does not hold (so what was taken back can
show again when that device's file is gone). Both end when every device of the teacher is updated. The field syncs as a whole, so for as long as answers can wait (120 days) a file
that alone holds the newest word about something (an answer of the book of today, a practice day, a question) also stays until somebody says something newer, and
so does a damaged one before a good one. Two devices of the teacher deleting in the same seconds are
the one gap left. Coupled again before the goodbye went out, the app still
has what it had not sent. A device of which no file can be read just now stays in the list of devices. The time in the name never goes back
(`lastFile`); an app updated from before phase 4 starts after the latest time it noted. Two devices
from one backup can choose the same name; the link may not replace a file, so the cloud says 403. The
app tries again with a later name (three times at once, then with the next refresh or change), a
goodbye waits as without a connection.

- **"This device has the booklet":** after the first successful fetch the app uploads once
  (`since`: when the booklet was taken; empty feedback). Nothing of it shows as "sent" to
  the student. An app from before this says it with its next start.
- **"Removed here":** removing a teacher in the app uploads a last file with `left` (and
  everything sent so far). Without a connection the goodbye waits in `student.json`
  (`leaving`, without the tasks) and is tried again for 30 days; a link that is gone
  (ended by the teacher) needs no goodbye. Taking the booklet again on the same device:
  a newer file without `left`.
- **Two couplings of one student** (coupled on two devices of the teacher before they knew of each
  other) both stay: both folders get the booklet and are looked at, each with its own devices and
  files; the coupling sheet counts a device that has either. Whether a folder takes uploads
  (`receives`) is its own matter too; what the teacher allows, the practice days and the questions are
  the student's: `DataService::coupling` puts them together for everyone who asks (what one of
  the couplings forbids is forbidden, of each day the newest word counts), kept with the one that
  takes answers, else the newest; its code is the one shown. The switches (`allowInBooklet`) set all of them.
  One that has ended still counts together with an active one (`couplingsTogether`): it may have
  ended on a device that did not know the other one, or not the newest of it. Only what was coupled
  anew after the end is a new start, and that is what the device knew when it coupled: the new
  coupling lists the ended ones it knew (`startCoupling`, field `written`: `{"after": {id: {off, questions,
  days}}}`), each with what had been said there. What comes to an ended one after that, on a device
  that did not know the new one yet, counts too. Questions and days known then are known in whichever
  of the ended ones they stand later (they go from one to another); with two new starts that did not
  know of each other, what one of them did not know counts, also after one of them has ended: as long
  as a student is coupled, the end of another coupling and the start of another one switch nothing on
  and take nothing away (`theEndOfOneOfSeveralChangesNothing` tries it on random ways). (Switched off there once more, when the note says it was off
  already, cannot be told from before: the new start stays on.)
  Clocks do not say it, those of two devices were never compared before the sync. So a coupling made
  where the end was not known yet counts together with the old one: what was switched off stays off
  until it is switched on. An ended one also counts through another one it was not known to.
  Couplings of versions before this one have no list; there the order of the records decides
  (`Store::writtenAt`), which can be wrong when the clocks differ.
  Which of two words of the student is newer (phone and tablet) is said by their clocks as long as
  neither knows the word of the other. `DataService::storedQuestions` reads the questions the
  same way, and what was read in any of them stays read. Practice days that arrived count whichever
  folder brought them; only asking for them depends on the folder's `receives`.
  Which devices there are changes nothing in a booklet, so it starts no other round.
- **The teacher's side:** `DataService::couplingDevices()` gives counts and days for the
  coupling sheet ("1 Gerät verbunden (seit …)", "auf 1 Gerät entfernt am …", "Auf allen
  Geräten entfernt …", "Letzte Rückmeldung: …"). Kept in the local `meta` table per
  coupling, not in the coupling record: every device of the teacher reads it from the
  folder, nothing new syncs, the schema stays. While the sheet shows the QR code and no
  device has it yet, it looks into that one folder every 8 s (`Booklet.lookFor`), so the
  teacher sees in the lesson that scanning worked.
- **Limits, on purpose:** the teacher sees how many devices, never whose, and not when the
  app is used (no "last opened"). A deleted app says nothing: it stays "connected". One
  device cannot be shut out (all share link and key): ending the coupling is the way, and
  it is never done automatically. Whoever has the link could upload a false "left".

## Getting the code into the app

- **The scanner in the app** ("Open camera" on the welcome page and in the settings,
  `src/QrScanner*`): iOS shows the camera in a full-screen sheet and lets AVFoundation
  recognise the QR code (`QrScanner_ios.mm`, `NSCameraUsageDescription`); Android opens
  the scanner of zxing-android-embedded from `StudentActivity.startScan()` (its own
  activity, it asks for the camera permission itself; dependency in
  `platform/android/build.gradle`). The picture stays on the phone. Another QR code or a
  refused camera is said beside the button. Desktop: no scanner (`--pretend-scan <text>`
  for tests and screenshots).
- **The phone's own camera, or a link in a message**: `https://qupil.de/u#…` opens the app
  (Android App Links with `assetlinks.json`, iOS universal links with the Associated
  Domains entitlement; `qupil-student:…` as the fallback the page qupil.de/u uses).
  `src/IncomingLinks*`: iOS and desktop through Qt's URL handlers; Android through
  `StudentActivity` (the intent of the start waits for the native part, later ones go
  straight on), because Qt's handlers did not deliver the links there.
  `StudentApp::openUrl()` may be called on any thread.
- **Paste** the link.

`platform/android/build.gradle` is Qt 6.8.3's template with the scanner's dependency and
the app's four languages kept in the package (the template keeps English only: the name
under the icon was English on a German phone). Compare it when Qt is updated.

## The keyboard

The same rule as in Qupil (the teacher's app): the app makes the room for the on-screen
keyboard itself, in one place, and the system neither resizes nor moves the window.

- **Android:** `adjustNothing` in the manifest. `StudentActivity` measures the keyboard
  with an invisible popup window (as `QupilActivity` does) and reports the height
  (`KeyboardHeight_android.cpp` → `StudentApp.keyboardHeight`). `Main.qml` makes the pages
  lower by it (`keyboardInset`, gliding 250 ms with the keyboard). Before 24.11.2026
  Android resized the window (`adjustResize`): the page jumped and was empty for a moment
  whenever the keyboard came or went (seen on a phone).
- **iOS:** the height stays 0; Qt moves the view so that the cursor shows. (Qupil's pages
  do the same; only its editor sheets make room themselves there.)
- `qml/components/PageFlickable.qml`: when a page gets lower, the field with the cursor
  and what belongs to it below stay in view; when it gets higher again, it does not stay
  scrolled past its end; a tap beside the fields puts the keyboard away. "Send" sits
  beside the question field, so both are in view together.

## The screen's edges

The page's colour goes to the edges of the screen, behind the status bar and the home
indicator, in the light and in the dark look.

- **iOS:** `Main.qml` asks for a window over the whole screen
  (`Qt::MaximizeUsingFullscreenGeometryHint`). Without it Qt 6.8 keeps the window inside
  the safe area: the strips above and below are black and the status bar is white on
  black, also in the light look (seen on an iPad on 24.11.2026). With it the status bar
  follows the system's look (dark writing in the light look). `SafeArea_ios.mm` reads the
  room the bars take from the UIWindow (asked again when the window shows, changes its
  size or the app comes back) → `StudentApp.safeTop` / `safeBottom` → `Main.qml`
  `topInset` / `bottomInset`: the pages' bars start below the status bar, the pages can be
  scrolled until their end is above the home indicator, and a strip in the page's colour
  (`statusBarRoom`) lies behind the status bar, over what scrolls up there.
- **Android:** the window ends at the system's bars, which have the page's colour
  (`res/values/student.xml`, `values-night`); the insets stay 0.
- Qt 6.9 and later bring `SafeArea` for QML; `SafeArea.h` can go then.

## Which build

At the end of the settings: the app's name, the version and the commit the build was made
from, "Qupil – Musik üben 1.0.0 (abc1234)" ("dev" for a local build), as in Qupil's
"About". A tap copies "Qupil Practice 1.0.0 (abc1234)" for a report of what does not work.
`QUPIL_STUDENT_BUILD` comes from `GITHUB_SHA` (`student/CMakeLists.txt`). The build number
in TestFlight is the run number of the workflow; the release notes of the nightly build
name the commit.

## The example

`--demo` or "See an example" on the welcome page: an invented booklet (Ms Rau, Jonas,
viola) in format 2, so it shows what the task model brings, with dates around today. Nothing
is sent. It is also what Apple's review sees,
since a review cannot scan a teacher's code.

## What the student sees (decision 24.12.2026)

- **Format 2:** one list "What's on · n"; with several lessons a section each ("Individual
  lesson · Tue", "Ensemble · Thu"); two of one kind on one day get their time as well. Below, folded and never asked about: "Paused · n" and
  "Done · n". **Format 1** (every real booklet until phase 6): "Tasks from …" as before.
- **A task:** the open points at once, the done ones folded with their number. "Practised" (not
  at all, hardly, some, a lot; format 1 without the first) and "Works" as words to tap, again
  to clear. The next lesson asks anew.
- **By keyboard and screen reader:** everything to tap is a `TapArea` (Tab, space or return; it
  says its name, role and state itself). The lists are built anew after every tap, the focus comes
  back to the same place unless a field has it by now; Tab leaves the question field.
- **Practice days:** the days after the last lesson, in whole weeks since then, two at most.
  With several lessons: each has its days like that, asked for are all from the earliest on, a day is
  marked once and counts for every lesson after which it lies;
  days to come cannot be tapped. Not there on the day of the lesson, with format 1, or when
  the teacher switched them off.
- **Where it looks:** `heft2.qupil`, then `heft.qupil`, then both on the public WebDAV of
  Nextclouds before 29. Only "not there" goes on to the next place.
  Which address it was is noted. The goodbye of a removed teacher tries the other one too before
  "not found" means that the link is gone: nobody loads the booklet again that would tell.

## Tests

| Test | What it checks |
|---|---|
| `tst_studentbook` (the teacher's app) | both formats from the task model, what never leaves, a broken chain, answers and days into their round, the bars |
| `tst_controllers` `theStudentsFolderWithTheTaskModel` (the teacher's app) | the service against a fake Nextcloud: both files, answers taken in once, nothing written when a state cannot be told |
| `tst_booklet` | link round trip and forms, invalid links, sealing (wrong key, wrong purpose, tampered), file names, URLs |
| `tst_tasks` `couplingDevices` (the teacher's app) | counts and days of the devices, kept beside the coupling record; the booklet's `uploads` |
| `tst_teacherside` | links via OCS (read + create; read only; enforced expiry and renewal; wrong login), the QR code (size, quiet zone; `QUPIL_QR_OUT=x.png` saves it for a check with a real reader), the inbox (newest per device, what each device said, values cleaned; the devices with `since` and `left`) |
| `tst_studentapp` | the app against a fake Nextcloud: coupling, feedback upload and its content, echo from the teacher, wrong key, newer format, ended link, wrong password, old Nextcloud, state kept; the interface by tap: example, hints, feedback, to-do, closing the example, removing a teacher (asks first); a link through the system and from another thread; the scanner (another code, camera refused, closed, the teacher's code); fields in view with the keyboard; texts without "an <name>"; the app makes room for the keyboard itself (the window keeps its size, field and "send" stay above the room all the way, the page ends at its end afterwards); the commit of the build beside the version in the settings, a tap copies both; the pages keep clear of the room the status bar and the home indicator take (iOS), with the page's colour behind the status bar; "this device has the booklet" once and never as "sent", the goodbye on removing (also later, when the cloud was down; not for a link that is gone; not without uploads) |
| `.github/scripts/student-android-test.sh` (emulator, job "Android emulator") | a link starts the app and adds the teacher; links while the app is running (https, `qupil-student:`, from the background); "Open camera" opens the scanner, "back" closes it; the on-screen keyboard is measured (the emulator is told to show it), the field is above it, "back" takes it away |
| `.github/scripts/student-ios-test.sh` (simulator, job "iOS simulator") | the app starts; `qupil-student:` starts the app and adds the teacher, also while it runs; the button on the page `qupil.de/u` (served from `student/web`, in Safari) hands its link to the app, and without the app Safari says "the address is invalid" (the control: that is what a device without the app shows); the scanner's sheet opens and closes; the app is told the safe area, and the top and the bottom edge of the screenshots have the page's colour, no black strips (`ios-edges.py`). Safari's page and alerts are not in idb's view: found in screenshots (`ios-find-colour.py`, `ios-find-alert.py`). A crash report goes to the results (`crash/`, with `ios-crash-summary.py`). Universal links: on a device only |

`student/tests/FakeNextcloud` is the stand-in for Nextcloud (public links with
permissions, OCS share API, capabilities).

## Builds

`.github/workflows/student.yml` (only when `student/` or the shared code changes):
tests and screenshots of the example in four languages (Linux), an Android test APK
(signed with the public test key; on main it goes to the "nightly" release as
`Qupil-Practice-Android-arm64-nightly-<commit>.apk`), the emulator run, the iOS archive.
Upload to TestFlight (`de.qupil.student`) when the workflow is started with "upload": by the
collect run of the TestFlight builds (at its slots, when something for the student's iOS app
changed since its last upload; `.github/scripts/testflight-collect.py`), by hand only when a
build is wanted right away. After the upload the workflow sets the testers' text ("What to
Test", German and English) from `.github/testflight/student-whats-new.txt`; see
`.github/testflight/README.md`.
The archive is built unsigned; before the export it gets an ad-hoc signature with the
Associated Domains entitlement, which the export's signing keeps.

Icons: `python3 -I student/tools/make_icons.py` (Qupil's logo with the colours turned
round: lime tile, plum figures).

## In the teacher's Qupil

- **Data** (schema 8): `task` (one record per task: title, hints, practise / to-do, the
  lesson it belongs to, `since`, `closed`, the student's answer) and `coupling` (folder,
  link, key, what the student may send, questions). `DataServiceTasks.cpp`, `tst_tasks`.
- **With the task model** (schema 9, the test mode until phase 6): `DataServiceBooklet.cpp`,
  `docs/tasks-model.md`. The task card says on which days the student practised since the last
  lesson of that card (decision 24.12.2026, B); "Übetage zeigen" in the coupling sheet switches the question off (what was marked
  stays stored and shows again when it is on). In test mode nothing goes to the Nextcloud
  (`BookletService::available`).
- **Tasks editor** (`TaskEditor.qml`, variant A): tasks at the top, the private note
  folded below. Enter / Enter on an empty hint / Ctrl+Enter; bar above the keyboard
  (+ Hint, + Task, Private). Open tasks of earlier lessons come along ("open since").
- **Student page**: "Tasks" instead of "Note"; one card per lesson (`TaskLessonCard.qml`);
  the running lesson's button and the lesson page offer "Tasks" for a coupled student.
- **Coupling** (student menu › Mit Qupil Üben koppeln …, `BookletSheet.qml`, `BookletService`):
  folder "Qupil Übeheft/<random>" next to the sync folder, link with password, key;
  QR code, link to send (desktop: copied to the clipboard, and said so), switches,
  all questions with their dates, ending (link and folder go). A coupling keeps its
  `share_id` until its link is confirmed gone; until then the student is not deleted
  (`DataService::linkMayRemain`, D-33). `BookletService::endCoupling` takes all open links
  of the student at once (`DataService::openLinks`: the active one and ended ones not
  confirmed gone). For each it removes the share with the current account when the link is
  on that Nextcloud (`NextcloudShares::sameServer`), then asks the link itself, as the
  student app does (`NextcloudShares::publicLinkState`: PROPFIND on the public WebDAV,
  the older one for Nextcloud before 29). Only 401/403/404 there counts as gone; a "not
  found" when removing never does (another account or another Nextcloud). Gone: `share_id`
  cleared, the folder removed. Still working: "link-works" (made with another Nextcloud or
  account). Not reachable: "offline". If other data was opened meanwhile, nothing is
  marked.
- **Questions**: unread ones stand on the card of the newest lesson on the student's
  page, with their date; the tick at the end of a question marks that one question as
  read (`Data.markQuestionsRead(student, question)`, `read` in the coupling's
  `questions`; kept when the answers are fetched again). The pop-up at the start of the
  lesson shows unread ones of the last two weeks.
- **Booklets**: written after each sync, shortly after changes and right after answers came in (the
  student's other devices have to know them before the next word); answers collected
  and shown at the tasks and in the pop-up at the start of the lesson.
- **Plans** of a coupled student: written in the tasks editor (tasks and hints, saved as
  plan blocks: heading bold, hints as lines). After the lesson "Turn into tasks": covered
  blocks become tasks; a block with the lock goes into the private note instead; "Edit
  before saving" opens the tasks editor with the new tasks (saved only there).
- **Homework as a message** (any student): a note through the system's share menu.

## Locally, translations, the web page

- `tools/dev/student-test.sh` builds the student app and runs `tst_booklet`,
  `tst_teacherside` and `tst_studentapp` (about two minutes); one case:
  `tools/dev/student-test.sh uiKeepsClearOfTheSystemBars`.
- The teacher's side is covered by Qupil's UI test (cases `booklet-*`, `tasks-*`,
  `plan-tasks*`) and `tst_tasks`.
- Texts: `student/i18n/strings.py` is the app's own catalog (not `tools/i18n`); regenerate
  with `python3 -I student/i18n/strings.py`.
- `student/web/` (the page `qupil.de/u`, `assetlinks.json`, the association file) is not
  deployed by CI: changed files go to qupil.de by hand (FTP).

## Pitfalls

- "This device has the booklet" goes by its own flag `said`, not by the feedback state; a
  second fetch while the first upload runs does not send again (`sending`).
- `assetlinks.json` on qupil.de matches the public test key of the APK; a differently
  signed APK no longer opens links directly. Google Play needs its key's fingerprint added.
- In Safari, "the address is invalid" after the button on `qupil.de/u` only means the app
  is not installed.
- The app reads the clipboard only when "Paste" is tapped.
- Android build: Maven answers 429 now and then. Not a code fault; re-run only that job.
- An upload's export writes no `DistributionSummary.plist`; the note about it is no error.
- Build number = run number of `student.yml`; every push run uses one, only runs with
  `upload` (the collect run) reach TestFlight. When a new shared folder goes into the
  student's iOS app, add it to `STUDENT_FILES` in `.github/scripts/testflight-collect.py`.
- iOS simulator and Android emulator details: `docs/testing.md`.

## Still to do

- Try it against the music school's Nextcloud (link passwords, uploads by link,
  expiry) and on devices.
- On devices: the scanner (iPhone, iPad, Android), links from the phone's camera
  (iOS: universal links need Apple to have fetched qupil.de's association file).
