# Testing Qupil

Everything runs with invented sample data (the demo generator), never with real data.

**Current architecture (2026-12-11):** Qupil follows additive extensions, capability/feature gates and versioned sync epochs; see `.qupil-wissen/themen/qupil2-sync-epoch-architektur.md`. The `cutover`, `webdav_cutover` and `v9_webdav` targets below are protected test/future paths. They do not activate `Qupil-Sync2`, do not migrate production data and are not the productive update path.

## On every push (CI "Desktop", ctest)

| Test | What it checks |
|---|---|
| `core`, `notes`, `languagemanager` | unit tests of the data layer; `core` also covers the protected M2 V9 archive-field catch-up, archive-backed migration/recovery/rollback, canonical baseline/preflight and archive-pair checks |
| `epoch` | protected M1 epoch/capability foundation: signed proposals/claims, deterministic winner, one proposal per device/epoch, one persisted commitment per device/epoch, historical-document handling, full expected device set, baseline/capability checks, content-addressed repository, old/new stream separation and persistent quarantine conflicts, missing/damaged store handling including `store.json` layout markers, coordinator serialisation/ownership/persistence failure/crash recovery, mixed old/new Nextcloud and Wi-Fi advertisements |
| `cutover` | cutover manifest validation, policy/state transitions, isolated local persistence and network-free conditional coordination (restart, corrupt/duplicate JSON, nesting and size limits, symbolic-link rejection, generation guards, read/write failures, create/commit races, stale revisions, lost responses and read-back failures) |
| `webdav_cutover` | conditional WebDAV transport against a local synthetic HTTP server (strong ETags, `Accept-Encoding: identity`, gzip/encoding rejection, absolute deadline, numeric-loopback/NoProxy isolation, size limits, `If-None-Match`/`If-Match`, status mapping, redirect/auth isolation, lost responses and coordinator integration) |
| `v9_webdav` | network-free V9 sync through the existing `WebDavFolder` against a local synthetic HTTP server (MKCOL/PROPFIND/PUT/GET, XML and URL-encoded paths, two-device convergence, repeated syncs, transport errors, tampered data, late visibility, foreign groups and same-sequence conflicts) |
| `qml_smoke` | the whole QML UI loads without a single QML warning |
| `ui_test_phone`, `ui_test_wide` | the UI test below in a phone and a wide window, without a screen |

The `v9_webdav` target is a protected test path. It does not activate
`Qupil-Sync2`, does not migrate production data and does not change
`Schema::Version` (8).

The `epoch` target is the protected M1 foundation. It stores no real student
data, uses only in-memory transports and test databases, and no production code
path calls its activation or repository classes. The new capability/epoch
fields in Nextcloud device files and Wi-Fi `about` are additive and default to
empty/0 for older clients.

The protected correction tests also cover the `store.json` layout markers in
the Nextcloud folder, persistent quarantine conflict details, one-time epoch
commitments across a database reload, historical documents after activation,
and the coordinator's persisted/owned critical leases. A real Nextcloud write
is still not part of this target.

M1 is integrated as a protected technical foundation in `feature/entwicklung`
(`af4c90b` plus integration documentation). This is **not** an approval of the
productive epoch switch. The binding open acceptance criteria A–D (claim before
publication, progress with a stale baseline, quarantine conflicts after a
failed append, contradictory active certificates) are recorded in
`.qupil-wissen/themen/qupil2-m1-epoch-fundament.md`, section 5. `Schema::Version`
remains 8; productive V9 migration and epoch activation remain locked.

M2 adds the protected V9 archive fields, `V9Migration`, `V9Baseline` and
`StudentArchiveConsistency`. M2 is integrated as a protected foundation in
`feature/entwicklung` (`adc4942`); this is not a productive activation.
`core` and `archive` exercise the migration on synthetic V8 copies, archive
restore, WAL changes, rollback guards, canonical baselines and held-back
changes. The correction tests additionally cover
record IDs and a consistent baseline snapshot, a persisted migration lease
that is the only way past `LegacySyncGuard` while `migrating`, recovery with
bound journal paths and preserved restore copies, interrupted file swaps, and
the archive-format rule that only 0 is legacy and 2 needs a valid pair.
Further recovery coverage proves that a healthy active V9 database with new
user data restarts successfully while rollback stays refused, that an existing
restore copy is reused only when its bytes match the authenticated archive
snapshot, and that two independent V8 devices converge to the same canonical
baseline through the normal FolderSync transport. Rollback additionally
requires a present, canonical 32-byte post-migration fingerprint in the active
journal; missing or malformed values fail closed and are never replaced by the
current fingerprint.

M3 adds the protected `EpochProductOrchestrator` and its transport-neutral
building blocks: signed device bootstrap, baseline/capability observations,
baseline-gated proposals, locally persisted claims before publication, durable
certificate-conflict auditing with the locally active certificate as anchor,
durable observation and quarantine conflicts, strict content-addressed path
checks, bounded observation sequences, baseline revalidation before writes and
a hard-disabled product mode. The `epoch` target covers the new synthetic
multi-device, replay, restart and conflict paths, including the shared
`SyncCoordinator` lease around every orchestration write. The visible M3 UI is not
implemented; `docs/m3-ui-concept.md` is the concept awaiting approval. M3 does
not enable productive V9 migration or epoch activation.
`V9Migration` is not connected to AppController or the UI; no real user data is
migrated. Details: `.qupil-wissen/themen/qupil2-m2-v9-migration.md`.

The `core` target also covers the protected `V8MigrationArchive`: a complete
encrypted V8 database archive with `VACUUM INTO`, block-wise
XChaCha20-Poly1305, exclusive archive/restore files and a read-only SQLite
check after restoring into a new test file. `create()` performs an actual
restore proof in its private work directory before it reports success;
`verify()` alone proves only the encrypted archive, not restorability. On
Unix the restore target is created with owner-only permissions; Windows,
Android and iOS rely on their platform ACLs/sandbox. Foreign SQLite sidecars
are never deleted. The archive does not activate a productive
restore, does not reset the device id and does not start a sync. Details:
`src/core/V8MigrationArchive.h` and
`.qupil-wissen/themen/qupil2-v8-migrationsarchiv.md`.

The `core` target also covers the protected `V9BaselineInitializer`: a
schema-9 test copy starts fresh active V9 origins after its V8 history has been
copied to `v8_change_archive`, old origins have been closed and the first new
change starts at sequence 1/schema 9. The test requires a verified V8 archive,
keeps original data and archive bytes unchanged on failure and converges two
test devices from the same protected baseline. Details:
`.qupil-wissen/themen/qupil2-v9-baseline-initializer.md`.

The UI metronome case is muted in the automated functional run: the audio
stream, timing and beat counter still run, but the samples are silent. The
separate `metronome` phase used by the platform background tests is not muted,
because those tests must exercise real audio playback. `tst_metronome` stays
in-memory and inaudible.

Run them locally with `QT_QPA_PLATFORM=offscreen ctest --test-dir build`.

## The UI test (`--ui-test`)

`qupil --ui-test <folder> [--ui-test-size 390x844] [--data-dir <folder>]` goes through
the important flows the way a person would: it finds buttons, tabs and fields by the
names Qupil gives them for screen readers, taps them, types, and checks the screen and
the data (`src/app/UiTest.cpp`). "Today" is a Tuesday at 14:20, so a lesson is running.
The run ends with an unsaved note; `--ui-test-phase restart` on the same `--data-dir`
checks that the note editor comes back with it.

The folder gets `results.md` / `results.json`, a screenshot at the end of every case
(`case-*.png`) and, for a failed case, `fail-<case>.png` with `fail-<case>.txt` – the
list of everything that was on the screen (role, position, name).

**New feature → new case.** Add a case to `UiTest::addCases()` for every new flow:

```cpp
Case &c = add(u"piece-new"_s, u"add a piece for a student"_s);
c.steps << tab(u"Schüler"_s) << tap(u"^Lena Muster$"_s) << tap(u"^Werk$"_s)
        << tap(u"edit:^Titel$"_s) << type(u"Menuett"_s)
        << tap(u"^Speichern$"_s) << gone(u"edit:^Titel$"_s)
        << check(u"saved"_s, [this] { return …; });
```

- Patterns are regular expressions on the accessible name; `edit:`, `button:`,
  `combobox:`, `menuitem:` … limit the role, `tab:` means the navigation.
- Give new controls an `Accessible.name` (screen readers need it as well).
- Cases must not depend on the window size: `backIfThere()` taps a back button only
  where the layout has one; elements scrolled out of sight are scrolled to.
- A case that changes data the later cases rely on puts it back (see `lesson-new`,
  `loan-return`).
- A popup that should close after a choice: `tapUntilGone(pattern)` taps until the
  entry is gone (iOS: the first tap may only close the keyboard).
- A toast is found by its text (its `Accessible.name`), its undo button by
  "Rückgängig".

## Text by finger

The `text-*` cases drive real touch events (`fingerTaps`, `fingerLong`, `fingerDrag`) and
timestamped mouse clicks (`mouseClicks`) against the rules in `docs/text-touch.md`; the
platform runs also touch the note editor from outside (`select-scenarios.sh`).

## On-screen keyboard

Neither the iOS simulator nor the Android emulator of the test runs shows an on-screen
keyboard (on iOS also not with `ConnectHardwareKeyboard` off per device and the Simulator
app open, which hung the iPad run). `keyboard-smooth` (the editor makes room with the
keyboard, frame by frame, and iOS's view stays in place) then notes "not measured" instead
of passing quietly; what depends on the keyboard is checked on a device.

## Readable text

Every screenshot a case takes (`snap`) and the screen at the end of every case are
checked for text that cannot be read: for each visible text the test finds what is
painted behind its middle (a control's background, a card, the window) and computes
the contrast ratio (WCAG). Below 2:1 the case fails with "text not readable: …" and
names the text and both colours. It found an entry in the lists of choices
(ChoiceField) that turned white on an almost white row under the finger.

So a new screen, list, menu or popup gets a case that opens it, puts the highlight
on an entry where it has one (a key press), and takes a `snap` - before it is
committed.

## Planned: `Aufgaben verwenden` per teaching card (D-36)

Not implemented yet. These acceptance and regression cases belong to the V10/V11 work.
Add them to the existing core and UI test cases where possible instead of creating a
parallel suite, and use invented data only.

Two derived rules are under test:

```text
tasksAvailable(studentId, cardId)     = card.tasksEnabled || isCoupled(studentId)
taskGuidanceActive(studentId, cardId) = card.tasksEnabled || isCoupled(studentId)
```

`tasksAvailable` controls the task surface and every task entry point. `taskGuidanceActive`
controls whether an explicit lesson closure may create a new task publication, phase or
feedback round. The card field merges by field clock; that resolves only the card value,
not a publication created by another device under the old value (`E-19`). The two rules
currently have the same truth value but are separate call sites; neither may replace the other. Coupling overrides both but never overwrites the
stored card value. Card `Aus` for a non-coupled student hides the task surface and puts
task guidance to sleep: tasks keep their real status, and no new task publication, phase
or feedback round is created. This is the O-15 decision of 2026-12-08: not a fifth task
status, not an automatic pause and not a stored pause flag.

| # | Case | Expected behaviour | Decisions / open points |
|---|---|---|---|
| 1 | Paul uses Qupil only for free notes | No task controls on his card; prepare, save, later open `+ Stunde`, edit and save still produce the dated note history. | D-01, D-28, D-36 |
| 2 | Jonas uses the full task module | His card is `Ein`; tasks, points, phases, feedback and history remain reachable without detours. | D-02, D-11, D-36 |
| 3 | A mixed teacher uses both working styles in parallel | Cards A/C stay note-only, B uses tasks, D is one connected card with a shared task history; neither style complicates the other. | D-01, D-30, D-36; `O-14` for D if source settings differ |
| 4 | Two students have cards with different settings | Each card keeps its own value; changing one does not change the other. | D-30, D-36 |
| 5 | The same student has two independent cards with different settings | One card can be note-only while the other uses tasks; navigation, preparation, closure, history, archive and PDF stay separated per card. | D-07, D-30, D-36 |
| 6 | Two dates are connected | They become one card with exactly one stored setting and one task history; connecting creates no task copies and loses no history. If the source settings differ, an explicit safe choice is required. | D-30, D-36; `O-14` |
| 7 | A connected card is split later | Tasks, points, notes, works and historical assignments survive; the setting continues on both resulting cards according to the agreed rule. | D-30, D-36; `O-14` |
| 8 | Existing tasks are hidden and shown again | Card `Aus` hides every task entry, list, counter, action, feedback and task-related history row for a non-coupled student, including running, paused and finished tasks. No data changes; switching back shows the same IDs, texts, states, ticks, order and feedback. | D-13, D-28, D-36, I-28, I-29 |
| 9 | A coupled student has a card stored as `Aus` | Task surface and task guidance remain active on all his cards; the effective UI shows `Ein`, locked, with an explanation; the stored value stays `Aus`. An explicit lesson closure may advance active tasks normally. | D-26, D-31, D-33, D-36, I-28 |
| 10 | A coupled student still uses only free notes | The simple note flow works without a task, closure or extra confirmation; coupling is availability, not an obligation. | D-01, D-28, D-36 |
| 11 | A new coupling is created | Nothing is published: no task is created or activated, no phase or feedback round starts, historical tasks do not change. | D-10, D-25, D-33, D-36 |
| 12 | Decoupling is still pending | The student still counts as coupled and keeps task surface and task guidance active; no new booklet is written. | D-33, D-36; safe completion in case 21 |
| 13 | A group card mixes coupled and non-coupled students | Availability and guidance are derived per member; the coupled member must be able to reach and advance tasks, the non-coupled member must not get a false availability indicator or a new task round; stored card value stays shared; individual feedback/history stay separate. | D-12, D-26, D-36; `O-16`/`O-16a` |
| 14 | A normal note is saved | The usual dated note history appears immediately; no lesson closure, task or coupling is required. | D-28, D-36 |
| 15 | Card `Aus`, non-coupled student, active tasks, explicit `Stunde abschließen` | Closure remains possible for the lesson and notes, but creates no new task publication, phase or feedback round. No warning/confirmation. Existing tasks keep their real status; no automatic pause; publications, feedback, ticks, history and archive stay unchanged. Repeated closure creates no phase. | D-10, D-11, D-26, D-31, D-36, I-24, I-29 |
| 16 | Card `Aus` is switched back to `Ein` | Same task IDs, contents and statuses appear; no automatic resume of paused tasks; no retroactive phases or catch-up; switching alone creates no publication or round. The next explicit closure may create a phase for active tasks. | D-10, D-11, D-31, D-36, I-29 |
| 17 | History, feedback, archive and private content after toggling/coupling | No task, point, state, tick, order, publication, phase, feedback, note, preparation, history, archive or PDF content is lost or changed; the internal archive stays complete and private content does not become visible. | D-13, D-24, D-29, D-34, D-36 |
| 18 | The card setting is synced between teacher devices | The card value itself syncs as a normal field conflict; this does not resolve a task publication created by another device under the old value (case 25/`E-19`); no task state or task phase changes through the setting sync. | D-30, D-36; V10 plan |
| 19 | Existing cards are migrated for the first time | Every card gets a safe initial value; the general default (fallback `Ein`) may seed new cards, but no existing individual card value is overwritten. | D-30, D-36; `O-17` |
| 20 | No duplicate phases through repetition, sync or reopening | A repeated closure, sync or reopening after a normal closure creates no second publication or phase. With sleeping guidance there is no phase at all; after switching to `Ein`, exactly one later explicit closure may create one phase, and repetition still does not duplicate it. | D-10, D-11, D-25, D-31, D-36, I-09, I-24 |
| 21 | Safe decoupling while the stored card value is `Aus` | While decoupling is pending, task surface and guidance stay active. After safe completion, card `Aus` hides the surface and puts guidance to sleep; existing tasks, statuses, publications and feedback remain unchanged. | D-33, D-36; `O-15` decided |
| 22 | Group closure with mixed coupling and individual feedback | Coupled members receive the normal task publication/phase/round for their active tasks; non-coupled members receive none while card `Aus` applies. Individual ticks, feedback and histories remain separate. Whether they are per-member publications/rounds or a shared group publication split per member stays open. | D-12, D-26, D-31, D-36; `O-16a` |
| 23 | Free preparation note and later conscious status change | A free note such as "perhaps pause the scale" changes no task status. Card `Aus` does not pause automatically; switching back to `Ein`, coupling, decoupling, sync, restart and closure at sleeping guidance cause no hidden status change. During the lesson or at closure the teacher consciously pauses the task; D-31 then determines active tasks and the next phase. A direct task edit outside a lesson changes the internal status only; publication follows the next active closure. | D-08, D-10, D-27, D-31, D-36 |
| 24 | No hidden task status and no fifth status | Toggling, coupling and decoupling never change a task between planned, active, paused and finished, and never create a "sleeping" task status. Existing tasks keep their real status throughout. | D-02, D-24, D-36, I-02, I-29 |
| 25 | Two devices: card `Aus` on A, stale closure on B | A switches the card `Aus` offline; B, not knowing it, closes a lesson offline and creates a task publication and phase/round. After sync both actions are preserved; B's publication/round is not silently deleted, overwritten or confirmed conflict-free; a guidance conflict is visible; no automatic second phase; the card value and student state remain reviewable. | `E-19`; synthetic invented data only |

Cases 6, 7, 13, 19, 22 and 25 include genuinely open subject-matter or technical details
(`O-14`, `O-16`/`O-16a`, `O-17`, `E-19`). O-18 is historical and no longer a current requirement;
there are no pending/held detail cases. `O-15` is decided: cases 9, 12, 15, 16, 21, 23
and 24 must follow the sleeping-guidance rule. All these cases stay planned until implemented,
but the decided rules are not open subject-matter questions.

## Platform runs (every evening on main when something changed, and by hand; results on a branch)

| Workflow | Where | Branch |
|---|---|---|
| UI test (desktop) – `ui-test.yml` | Linux (X11), Windows, macOS with a real window; optional screenshot tour | `ui-test-desktop` |
| iOS test – `ios-test.yml` | iPhone and iPad simulator: the UI test inside the app, then with idb from outside: background, ended, started again (draft), dark mode | `ios-test` |
| Android test – `android-test.yml` | Android 13 emulator (ATD image): start with sample data, background, process ended, draft, dark mode, landscape, the UI test | `android-test` |

The TestFlight collect run at 22:05 German time starts them on main
(`.github/scripts/testflight-collect.py`, `start_tests()`), each only when something it
tests changed since the commit of its last run – no run without a change. GitHub's own
schedules started them hours late or not at all, so they have none. The desktop run then
has the input `nightly` (screenshot tour on Linux). The desktop run compares every screenshot with the run before
(`visual-diff.sh`): screens that changed are listed in `visual-diff.md` with a
"before | after | difference" picture.

Each branch holds only the latest run (screenshots, screen dumps, a summary). Start with
`gh workflow run <workflow> -R doitux/qupil2 --ref main`, read with
`git fetch origin <branch>` and the branch's `summary.md` (desktop: `README.md`).

## Security and migration changes

Schema, migration, sync-format, cutover, encryption and other data-loss-prone changes
are security changes even when the diff is small.

The productive default is additive: unknown fields/entities are held and relayed, features
wait behind capability gates, and incompatible changes use a versioned epoch. The
hard-cutover mechanism below is a protected future option, not the normal update path.
A review of a cutover does not approve the epoch architecture, and an epoch review does
not approve a later cutover.

- Reuse an existing, carefully developed and independently reviewed mechanism when it
  fits technically. Reuse is allowed, not mandatory; not every compatible change needs
  a cutover.
- Add or extend regression tests for old-client isolation, version and format
  rejection, idempotence, retry after interruption, rollback, preservation of local
  unsynced changes, schema origin, field clocks and version vectors. Use invented data
  only.
- Run the affected core, notes and tasks tests plus dependent UI/platform tests. State
  clearly which platforms and device tests were not run.
- An independent security review is required before a change goes to `main`. It covers
  the threat model, old clients, sync-area separation, permissions, protocol
  compatibility, rollback and data loss. A review of one cutover (for example V9) does
  not approve a later cutover (V10, V11, V12).
- Document and test the rollback: backup, abort before commit, restore, and unchanged
  local/remote state after a failed or interrupted cutover. Never use production data.
- Every cutover version needs its own explicit re-approval before `main`; reusing the
  mechanism does not reuse the approval.

## Development and fixes

Normal development happens on the permanent `feature/entwicklung` branch. Local
commits and pushes there are allowed after the required tests. No separate feature
branch or pull request is needed for every small step. `fix/<topic>` and
`feature/<topic>` may still be used for isolated experiments and follow the same
tests. Security and migration changes require the independent review above and an
explicit approval before `main`; nightly builds and TestFlight are made from `main`
only. After a push to `main`, `cleanup-branches.yml` deletes merged `fix/…` and
`feature/…` branches, but keeps `feature/entwicklung` and
`feature/archive-v9-tests`.
