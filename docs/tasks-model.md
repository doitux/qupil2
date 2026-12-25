# Tasks, points and lesson closings: the data model (schema 9)

Status: **phase 2** (16./17.12.2026, after review round 1), history and feedback levels added in **phase 3** (18.12.2026). Schema 9 exists only on the guarded test-mode
path (`Database::openTestModeDatabase`); productive databases stay at schema 8 until the
release in phase 6. The domain rules are the German concept
(`.qupil-wissen/themen/qupil-aufgaben-stunde-verlauf-gesamtkonzept.md`, D-01 … D-36,
invariants I-01 … I-29, acceptance cases §7.1 … §7.15); this file says how they are stored.
The acceptance cases become the core tests (`tests/tst_practice.cpp`).

## Rules this model follows

- **Add, never reinterpret** (`docs/sync.md`): every new kind of record is a new entity with
  version 9 (`Schema::addedEntities`), every new field on an old entity a versioned field
  (`Schema::addedFields`). Older builds keep both in their log, pass them on and catch up
  after the update. `SyncFormat` stays 2.
- **Old data is never rewritten.** The beta `task` records, notes, plans and pieces stay as
  they are; the takeover at activation (phase 6) writes new records with deterministic ids.
- **Deterministic ids where several devices create the same thing** (UUIDv5 of a stable
  name): cards created at activation, tasks taken over from beta tasks. Every device computes
  the same id, so the sync merges instead of duplicating.
- **Immutable history, enforced by the store** (`Schema::isImmutable`): a lesson closing
  (`lesson_close`) and a feedback answer (`task_feedback`) are never changed. `Store::update`,
  `remove`, `rewrite` and a second `create` refuse them; a change from another device is
  logged for relaying but not applied. The only way out is `Store::retire()`: it sets
  `deleted` and nothing else, one way, meant for deleting a student with the history
  (phase 5); another device's deletion arrives the same way, an undelete never. A correction
  is a new closing that points to its predecessor.
- **Private stays private when written:** the student files are built only from the public
  state of a closing; private tasks, points, preparations and notes never enter it.

## Entities

| Entity | Fields | Purpose and rules |
|---|---|---|
| `lesson_card` | `tasks_enabled` (int, 1), `created`, `merged_into` | A lesson card (D-30): one or several deliberately linked lessons of one student (single) or one group. Exactly one setting "Aufgaben verwenden" (D-36). The teaching area (teacher, subject, form, group) is derived from the lessons, not stored. Linking two cards (D-07) moves the tasks and open lessons of the second card over (no copies) and sets its `merged_into`; its held lessons and closings stay unchanged and count for the remaining card, so no history is lost (I-23). Linking also sets the existing `membership.shared_key` (`DataService::keepTogether`), so notes and plans follow the same link. |
| `membership.card_id` | text (v9 field) | Lesson → card. Linked lessons share a card. At activation: memberships with the same `shared_key` (schema 6, linked weekdays) get one card, a group lesson's memberships one card, every other membership its own card; card id = UUIDv5 of that key, the same on every device. |
| `practice_task` | `card_id`, `student_id`, `group_key`, `own_fields`, `title`, `kind`, `state`, `paused_until`, `position`, `private`, `piece_id`, `edited`, `source_task_id`, `created`, `finished` | A main task (D-02). `state`: 0 planned, 1 active, 2 paused, 3 finished (four real states; "card off" is not a state, I-29). `kind`: 0 practise, 1 to-do (a tick). Group tasks are one copy per member with a shared `group_key`; `own_fields` lists fields changed for one member only, so "for all" does not overwrite them. `edited` marks a late change from an old device after the takeover (E1, roadmap §5.1). `source_task_id`: the beta task it was taken over from. |
| `task_point` | `task_id`, `text`, `position`, `done_on`, `private`, `published_in` | A point (D-03) with its own identity. `done_on`: the day it was ticked ('' = open), each point on its own. `published_in`: the closing that first published it ('' = draft, D-05/D-25). A changed exercise is a new point; the old one stays (I-25). |
| `lesson_entry` | `card_id`, `date`, `state`, `preparation`, `dran`, `note_id`, `plan_id` | A concrete lesson (D-06) with its own identity, independent of its date (moving keeps it, I-01). `state`: 0 prepared, 1 held, 2 cancelled. `preparation`: the private draft (I-07); `dran`: what changed about "dran" in this lesson, `{set, taken, dropped}` with task ids (not a state change, I-13; see "dran" stands until it is taken back, D-09). Two lessons on the same day stay two entries (I-15). |
| `lesson_close` | `entry_id`, `card_id`, `student_id`, `predecessor`, `kind`, `public_state`, `internal_state`, `new_round`, `closed_at`, `resolves` | The immutable closing of a lesson for one student (D-10). `kind`: 0 closing, 1 correction, 2 takeover at activation, 3 choice after a conflict, 4 joined (two cards joined, see below). `public_state`: JSON of the tasks and public points as given (order, states, ticks) – the student files come only from this. `internal_state`: the same with private parts, for the history and the archive. `new_round`: 1 only for a closing of a held lesson with active task management that gives at least one task for practice (I-08, I-10; no empty round); the round id is the closing's id. Positions in a state are the order as given (0, 1, 2 …, I-14). `predecessor`: the previous closing of this student on this card ('' for the first). |
| `task_feedback` | `task_id`, `student_id`, `round`, `practised`, `works`, `done`, `at`, `times` | What a device of the student said ("Geübt/Klappt", or the tick of a to-do task) for a task in a round (I-12). Each is its own immutable record with id = UUIDv5 of its content, so every device that takes the same answer in has the same record. `times` (JSON): when each part was said; a part missing there was not said, 0 with a time was taken back. `Practice::feedback` puts the records of a round together: per part the newest word (`Booklet::mergeAnswers`, `src/shared/AnswerMerge.h`, the same function as in the student app). Every answer is stored, also one that changes nothing now, so neither the order nor a file that cannot be read once makes a difference, and two teacher devices that take in different files offline end up with the same answer. `recordFeedback` checks that the task is the student's and the round a closing of this student on the task's card. Transported as before through the feedback file, now with the round. |
| `note.visibility` | int (v9 field) | 0 normal, 1 "Nur für mich" for the whole note (D-35). Private text ranges are a mark inside the note text, not a field. Existing notes stay normal (I-27). |
| `coupling.allow_days`, `practice_days` | int (1), text (v9 fields) | Whether the student may mark the days he practised, and those days as JSON `{ISO day: {on, at}}` (decision 24.12.2026). The newer word per day counts; kept 120 days. `DataService::applyAnswers`, `practiceDays`: shown since the last lesson held on the card (`Practice::lastLesson`), also when that began no round. |
| `student_archive.internal_content`, `format_version` | text, int (v9 fields) | The complete internal archive (D-29) next to `content` (the standard version, D-34), as normal versioned fields (`Schema::addedFields`), so `catchUp()` handles them; only `change_log.schema` stays in `Schema::v9Columns()`. Both carry the same archive mark (format version and a hash of the content): an older device that changes only `content` breaks the pair, and such an entry is never the basis of a deletion (I-20). |

No `coupling.end_state`: since phase 1 an ended coupling keeps its `share_id` until its link
is confirmed gone (`DataService::linkMayRemain`, D-33). "Entkopplung ausstehend" is
"ended and `share_id` not empty"; the automatic retry (phase 5) works on that.

## Derived, never stored

- **Task availability** and **task management** per (student, card):
  `card.tasks_enabled || linkMayRemain(student)` (I-28; a pending uncoupling counts as
  coupled). Two separate functions with the same value today; callers never use one for the
  other.
- **The chain** (`Practice::chain`, one analysis for every use): closings in chain order
  (each after its predecessor; time only within a step, never the random part of an id).
  Ends are closings no other builds on and no choice or join settled. Ends with the same
  public state and the same round decision are one closing; the next closing or correction
  builds on the newest and lists the others in `resolves`. A conflict is: ends that differ,
  or a circle of predecessors (damaged data) no choice has settled (C1, 17.12.2026). A missing
  predecessor is not damage: it has not arrived yet.
- **Current student state:** the `public_state` of the closing that counts: without a conflict
  the newest end; during a conflict the last clear state (the newest end outside any circle,
  or the newest closing all ends build on; nothing when none is clear).
- **Active round** (`Practice::activeRound`): from the closing that counts (the newest
  undisputed one, during a conflict the last undisputed state) back along the predecessors to
  the first closing with `new_round = 1`. A correction or a choice is no round of its own, so
  the round of the chosen version counts; rounds of a version not chosen stay in the history
  (with their feedback) but are never the active round (roadmap §5.2).

- **What the student gets** (`Practice::studentState`, OP-57): the current student state without
  what is private or removed by now, and only tasks of this student and this card (or one linked
  with it) with their own points; never a task that is only planned (D-15) or that no closing gave (their
  internal states), nor a point that is a draft (D-05). The closings stay as they are. `Practice::stateIsKnown`: a closing that counts and can be
  read down to its tasks and points; otherwise nothing is written for the student.
- **The bars on the task card**: the answer of the active round only (OP-12), as the student's
  app shows it; answers of earlier rounds stand in the history. What the devices say is put
  together by one function (`Booklet::mergeAnswers`): per part the newest word, a missing part
  says nothing.

## Closing a lesson (the core rule, I-24)

1. The teacher's deliberate state changes are applied first (pause, resume, finish, publish).
2. Per student of the card: is task management active? If not, the closing records the
   lesson and its notes, but no publication, no round and no state change (I-10, §7.14 G).
3. If active: the active, student-visible tasks of this card (not planned, paused, finished
   or wholly private) and their public points form `public_state`; draft points become
   published (`published_in` = this closing); `new_round = 1`.
4. Closing the same lesson again without a change creates nothing new (I-09). A change after
   it is a correction: a new closing of kind 1, `new_round = 0`, the original stays (I-17).
5. Only the card of the lesson moves on; other cards stay untouched (I-23).

**Conflicts:** two devices close the same lesson offline. Both closings stay; equal ones count
as one (see the chain above). Different ends, or an unsettled circle, are a conflict
(`Practice::conflicts`); the student sees the last clear state. The teacher's choice
(`Practice::choose`) is a closing of kind 3 with the chosen state, no round, and `resolves`
listing the other closings of the conflict; nothing is deleted. A closing or correction made
during an open conflict builds on the newest end; the conflict stays until the teacher
chooses. Predecessor walks are guarded against circles.

**Corrections (A1, 17.12.2026, D-13):** what was given keeps its order and state (a state
decided since waits for the next closing, I-24) and gets its current text; a task or point
withdrawn (made private or removed) goes. New things enter a correction only when the teacher
marks them as really given in that lesson (`correct(..., additions)`): a forgotten point or a
whole forgotten task of this student on this card. A new idea is never a correction (I-17); it
stays a draft until the next closing. The internal state of a correction starts from the one the lesson left, in its order,
and takes only what the correction gives (review rounds 10 and 11): a task finished or paused
since keeps its state of then (so "Doch nicht geschafft" stays possible until the next real
closing); a task of the lesson deleted since keeps its words there. What the correction gives is
public in both states, with its title and points as given (a task given running keeps no
pause date); a private point of then that it does not give
stays. A whole task the correction adds counts as given running in that lesson, also when it was
finished or paused since, and brings only its given points, no private thought made since. A
point keeps its tick of then; a forgotten point added by the correction was given open.

**Finished stays finished (B1, 17.12.2026, D-02):** a finished task can be set back only while
no closing has shown it finished (public or internal state); after that a new main task is
needed.

**Joining two cards** (`linkLessons`, and `moveStudent` into a lesson with its own card): the
tasks and open lessons of the second card move over, its `merged_into` is set, and per student
with closings there a closing of kind 4 (joined) builds on the chain of the remaining card,
holds both states as given (no round) and settles the other chain in `resolves`, so two chains
never become a lasting conflict. An open conflict on either side stays for the teacher.

## Decided by the teacher

- **Change of lesson time** (decision 17.12.2026, variant A): changing a lesson's day or time
  edits the `lesson` record; the membership and with it the card stay (as in Qupil 1.4). When
  a student is moved from one single lesson into another existing single lesson (the old
  membership ends, a new one starts), the new membership gets the old card: tasks, points and
  history go along. A move from one group into another group does not take group tasks along:
  groups are never mixed (I-23); the old group card keeps its history.

## The teacher's history (phase 3)

`Practice::history()` says per lesson what happened, newest first (decision 17.12.2026, as in
the trial): new tasks with their points (`+`), points and tasks done in that lesson (`✓`,
single points too), paused (with "until about") and resumed tasks, running tasks with the
number of points going on unchanged, and the student's feedback of the round that lesson
began. It is computed, never stored: each lesson is compared with the state its closing builds
on (its predecessor). Public parts come from the public state (what was given, so a later
idea or a state decided after the lesson never shows in a corrected lesson), private parts
from the internal state. A corrected lesson shows the corrected version and keeps the
original lines (`original`); a choice is no correction. The history follows the closings
that count: a version not chosen is not in it, a join brings the history of the joined card
(its `resolves`), and while a conflict is open it ends at the last undisputed lesson. Since
phase 3 the internal state also carries `paused_until` per task and `"resting": true` when
the lesson was held with resting task management (I-10); older closings simply lack both.
A correction or a joined closing that goes on from such a state marks the tasks it copied the same
way, until a correction gives them. What a lesson gave is read from there in one place
(`Practice::givenTasks`): running, not private, not resting. A state that cannot be read there keeps
the student's files as they are, unless another closing says it gave the task.

Feedback levels: "Geübt" is 0 nothing chosen, 1 a little, 2 some, 3 much (what old student
apps send) and 4 not at all (`Practice::NotAtAll`, decision 17.12.2026); "Klappt" 0 nothing
chosen, 1 not yet, 2 so-so, 3 well. `recordFeedback` refuses values outside these scales.
The screen shows them as small fill bars (decision 18.12.2026): `practisedFill()` gives
0 … 3 filled bars, -1 for nothing chosen.

## The teacher's screen: rules of its data paths (phase 3, review round 2)

- **A lesson by its id (I-15).** The lesson window, "Vorbereiten" and the hint "saved, not
  closed" name the `lesson_entry` they work on (`practiceLesson(…, entryId)`,
  `savePracticeLesson(…, entryId)`, `savePracticePreparation(…, entryId)`,
  `practiceCardInfo().unclosedId`). Without an id, the day's open lesson comes first, then a
  held one; an id of another card or day is refused.
- **"dran" stands until it is taken back (D-09, OP-60).** `lesson_entry.dran` holds only what
  changed in a lesson: `set` (marked), `taken` (taken back by hand), `dropped` (gone because the
  preparation was discarded). What stands is the sum of all lessons up to it, cancelled ones
  included (`Practice::lessonMarks`, `standing`; written by `storeMarks`
  only: `setDue`, `moveLesson`, `handMarks`, `cancelLesson`, `closeLesson`, `mergeCards`). The newest decision counts for its lesson and all later ones (`changeMark`),
  also when the lesson is cancelled or moves away from others of its day (`settleDay`)
  or is closed before an open one it followed (`keepShown`). A closing always comes after those
  of its day that are there already, whatever the clocks say (`closeLesson`).
  Until round 2 of PR #30 each lesson held the whole list (`[…]`): read as the changes to the
  lesson before, written in the new form with the next change on that card.
  A finished task is not shown as due; its mark comes back when "geschafft" is taken back
  (22.12.2026).
- **A preparation (OP-58, OP-61).** `lesson_entry.preparation` is `prepared` from "Vorbereiten"
  until the lesson window saves the lesson. `practicePreparations` gives the cards: the plans
  with the chosen tasks, and a card of its own for chosen tasks without text. The hint "saved,
  not closed" leaves out a lesson only prepared until it has begun. `postponePreparation` and
  `discardPreparation` take the text and the prepared lesson together; a lesson written down or
  closed is never moved or cancelled by them. A preparation that moves brings
  what its card shows; not what was taken back by hand on the way, but what was only discarded
  there with another preparation. It stands on until it is taken back, or
  until a day whose preparation was discarded (what was discarded in between is void). Lessons in between keep
  their marks; on the days the card left, what stood there without it counts. If the new day has
  a lesson already, that one gets the discarded marks, closed or not (`Practice::handMarks`). Sample data of the
  version before did not note `prepared`: `AppController::markPreparations` does it once, when
  they open for the first time (`preparations_marked` in `meta`), and only for days to come: an
  older one may have been held and saved without a note, it stays a lesson.
- **Another lesson on the same day (OP-59).** The id `new` asks for one of its own
  (`practiceLesson`, `savePracticeLesson`); `practiceHistory` numbers the lessons of such a day
  (`of_day`). Without an id the day's lesson is the open one, else the one closed last
  (`lessonOfDay`).
- **An ended lesson (decision 18.12.2026, A).** `membership.end_date` is the first day without
  the student (active means `end_date > today`). After the end the card is a record through
  that membership: no task edit, state, order, delete, preparation or correction; the lesson
  window of a lesson before the end takes ticks, "geschafft", the note and the closing only.
  `Practice::addTask`, `addPoint` and `correct` refuse when no running lesson of the student
  has the card (`stillHasLesson`); a running lesson sharing the card keeps everything, the
  screen checks the membership it was opened for (`practiceWritable`). Closings count the
  students on the lesson's day (`studentsOf(card, date)`): a lesson before the end closes for
  the student, an end planned later does not drop the student.
- **What the window loaded (multi-device).** The lesson window and the task sheet send their
  loaded values (`baseState`, `baseUntil`, `baseTitle`, per point `baseText`, `baseDone`,
  `basePriv`; the sheet `base.title`, `base.pointIds`). Only what differs from them is written,
  so a change another device synced meanwhile stays; the sheet removes only points it loaded.
- **Preparing changes no state (D-27).** A draft with `prepare: true` adds tasks and points,
  but no tick, pause, finish or resume.
- **No correction during a conflict.** `canCorrect` and `correct` refuse while two versions
  disagree; first the teacher chooses.
- **"Geschafft" by mistake (B1).** `Practice::canReopen` tells whether a finished task may run
  again: as long as no closing that counts (or any version of an open conflict) showed it
  finished.
- **Removing and deleting (S1).** A membership younger than 30 days with tasks, lessons or
  closings of its card is kept as ended, not removed. A student with schema-9 tasks, lessons,
  closings or answers is not deleted until the archive holds them (phase 5, OP-24;
  `DataService::hasPracticeData`).
- **"Nur für mich" (S4).** Notes with `visibility = 1` and ranges `%%…%%` stay out of the
  homework message, the student's PDF, the day overview, the lesson preview and sharing; the
  private block of a plan (also through the old task editor) becomes a private range, every
  run of it (`NoteFormat::markedPrivate`); a plan made from a private note stays private. The switch for a whole note is
  only for a single lesson with one copy; a note with several copies is kept private as a range
  in every copy (`keepNotePrivate`; test mode, until phase 6/7).

## The privacy gate (decision 19.12.2026)

Notes and plans follow "the last change wins" (Leitlinien §3) – with one exception at one place,
`DataService::gateAllows(entity, id, forAll, loaded, loadedPrivate)`. Every save of a note or plan from a window
passes it (`updateNote`, `savePlan` for a plan that exists, `finishPlan`, `planToNote`, `planIntoNote`,
`planToTasks`; the old task editor asks it before its first write). It refuses when:

- the row itself is deleted – a silent "saved" would lose what was typed (S1); on real data as well
  (a deleted copy of a group note is simply not written: `groupCopies` leaves it out);
- (test mode only) the row got text "Nur für mich" since the window loaded `loaded`, i.e. its text
  now has a private part that `loaded` did not have (`changedToPrivate`: the same words, as often,
  and not standing in the public text of `loaded` too, whatever the spaces; a change of the public
  part alone does not block, OP-56) – the old text would make it public
  (S4); or (a note) it has the switch "Nur für mich" now, did not when the window loaded it
  (`loadedPrivate`), and its text differs – the old text would lose what was written with it (S1,
  review round 7);
- (test mode only, "für alle") another copy's text differs from what the window shows and has such
  text (a range, or the switch) – changed elsewhere, or edited on its own before; "für alle" would overwrite it (S1/S4). The
  window says to save for this student only (`gateRefusal` gives the reason for the message).

Nothing else is refused: a change elsewhere without anything private is overwritten by the later
save, and an old private window over a note made public elsewhere keeps it private (the safe
direction). A text taken from another note (a copy, a plan from a note) is not written into that
note; it is kept private when `sourceNowPrivate(noteId, loaded)` says the note is private now, got
a range, or is gone. `tools/dev/check-rules.py` fails when a function writing a note or plan – directly, or through
one of the gated functions – does not ask the gate and obey it (`if (!gateAllows(…)) return`)
before its first write, unless it stands in the list of the ones that need none
(`GATE_NOT_NEEDED`: `addNote`, `postponePlan`, `setNoteVisibility`, `keepNotePrivate`,
`appendToNote`); when the gate gets anything but the function's own loaded parameter (a row read in the function
would let old windows through); and when
a QML call of a gated function lacks the loaded text or passes `Data.get(…)` as it. When a save is refused, the window says so and what was typed is dropped;
keeping the window open with it is OP-54.

## When the open data closes (review round 11)

Test mode runs on its own sample database. Whatever closes the open data – test mode switched on
or off (a phone leaves test mode when Qupil goes to the background), a restore, a take-over, a
reset – `Database::close()` first sends `aboutToClose`, while the old data is still open.
`AppController` passes it on as `dataClosing`. Then, in the building blocks themselves (review
round 12), so every sheet and dialog of the app is reached, also one a page brings along:
- every sheet (`Sheet.qml`) and every dialog (`AppDialog.qml`) closes itself, without saving or
  accepting; only the pairing sheet keeps open (`keepOnDataClosing`: it shows the take-over);
- every file or folder dialog (`AppFileDialog.qml`, `AppFolderDialog.qml`, opened with `pick()`)
  closes, and a file asked for with other data opens nothing (`App.dataGeneration`); a file the
  system's picker brings after the data closed is dropped (`AppController::pickFile`), the caller
  stops waiting as if cancelled;
- `Main.qml` makes the pages of the data (today, students, events) new right after the switch,
  takes back the toast's "Undo", and on a test mode switch brings "More" back to its first level
  (a restore or take-over keeps its page: it shows the progress there);
- the reminders waiting to pop up are dropped (`ReminderAlert::forgetPending`), nothing ticked
  is deleted.

Every worker thread goes through `BackgroundWork.h`, always with the app (a rule fails any other
thread and a worker without the app; the take-over, the text conversion and the metronome's audio
thread are listed, counted, with their own guard). Its result reaches only the data it began
with (review rounds 12 and 13):
- `inWorker` holds the open data meanwhile (`AppController::beginSync`): test mode, restore,
  take-over and reset wait or are refused until it has written (the practice book, sync over the
  Nextcloud and over Wi-Fi, and setting up the Nextcloud: unlocking may create the folder and
  starting over replaces it on the server, so its answer is never dropped – review round 14);
  a refused test mode switch says so (`setTestMode` returns false, the About page shows "a sync
  is running");
- replacing the data by the folder's ("replace with the data from Nextcloud", review round 15)
  first loads the whole folder into a new database (`FolderSync::loadInto`, the same run as
  every sync, but only reading – nothing is written into the folder); only when that ends
  without an error and students, lessons or appointments arrived (not just the default lists
  the first device of a folder writes) does exactly that file
  take the place of the data (`replaceWithLoadedFromHeldWork`: a checked safety copy first,
  all or nothing, only from the work that holds the data – not without a hold, not beside
  another – and only while the ticket taken when the loading began still holds
  (`beginReplace`): nothing in the open data changed meanwhile, here or by a sync with another
  device, and the decision was not taken back (`cancelReplace`, called wherever it changes:
  another choice, a device forgotten, the Nextcloud disconnected or signed into again, a
  reset; rule `check_replace_decisions`). Wi-Fi and the Nextcloud have a ticket of their own
  (`ReplaceBy`): removing a device or the account takes back only its own, a new answer to how
  the data go together takes back both. After a Wi-Fi replace every other device waits for its
  own answer (it may still have the data from before), and "together" with one frees no other. Otherwise nothing is replaced and the user is told). An empty, broken, too new or meanwhile changed folder replaces nothing and joins
  nothing; the user is told and still asked before joining. "Replace with the other device's
  data" over Wi-Fi works the same way (`WifiSync::loadInto`, `WifiController::replaceByPeer`).
  Open: an upload that broke off after some batches, or a missing or renamed batch, leaves a
  valid but incomplete folder that is loaded as it is (OP-73, phase 6). A check that fails, or a
  folder or key file that is gone meanwhile, ends the replace too: it never sets up a new folder
  (OP-72). `FolderSync::unlock` is told what the page asked about (`Want`): the folder that is
  there or a new one, also for a device without data of its own. A new one joins none that is there after
  all, its key file is created with `If-None-Match: *` and never written over another one: the
  question comes (`aFolderThatIsThereAgainIsAskedAbout`, `aFolderThatAppearsWhileSettingUp`). A folder with data
  but without a readable key file (gone, empty) is kept under a new name first, a new key never comes on top of it
  (`aFolderWithoutItsKeyFile`). Where the page
  asks nothing because the folder has the same data (`sharesData`), that is looked at once more before
  joining (`sameDataThatAreNoLongerThere`);
- `inWorkerForData` does not hold it and drops its result when the data was switched meanwhile
  (checking the Nextcloud folder, pairing over Wi-Fi: they change nothing on the server); the
  user is told to try again; a folder check dropped by the switch runs again;
- a worker that cannot start says so ("That did not work just now") and holds nothing; a Wi-Fi
  connection it would have served is closed.

A reminder ticked in a pop-up of the old data is not deleted after the switch: its waiting
pop-ups were dropped, and with none waiting `ReminderAlert::acknowledge` does nothing.

"Save to Files" on iOS answering after a switch does not mark the new data as backed up. Menus close on
any tap outside and are not closed by this. So no window opened on one database writes to the
other. As a last net, `addNote` refuses a
lesson that is not in the open data. A note window opened in test mode never keeps or clears the
real draft (`fromTestMode`). Tests: `closeTellsFirstWhileOpen`, `persistenceAcrossLeaveAndRestart`,
`filePickedAfterTheDataClosedOpensNothing`, `workInTheBackgroundHoldsTheData`,
`workForDataIsDroppedAfterASwitch`, `workThatCannotStartSaysSo`, `backupSavedAfterASwitchMarksNothing`, UI
`practice-testmode-leave` and
`practice-testmode-more`.

## Write paths and their guards (review round 4)

Every function that writes tasks, points, lessons, closings, the card's setting or the privacy of
a note stands here with the guards that hold for it. `tools/dev/check-rules.py` fails when a
writing function of `DataServicePractice.cpp` or a public writing function of `Practice` is
missing, when a guard cell is not `yes …`, `no – reason` or `n/a – reason`, or when the last
column names no test of this repository. A new write path therefore needs its row – and with it
the question of each guard – before the build passes.

Guards: **Ended** – no change through an ended lesson (decision 18.12.2026 A); **First day** – no
lesson before `start_date`; **Foreign** – only the lesson's own student, card, task, point;
**Loaded** – only what the window or sheet changed (multi-device); **Private** – nothing "Nur für
mich" leaves (S4).

The model (`Practice::…`) is reached only through the screen functions (`DataServicePractice.cpp`)
and the tests; the sync writes rows directly and never calls it. Its guards are therefore mostly
the screen's; where the model checks itself, the row says so.

| Write path | Ended | First day | Foreign | Loaded | Private | Tests |
|---|---|---|---|---|---|---|
| `savePracticeTask` | yes: `lessonEnded` today | n/a – a task has no lesson day | yes: membership's student, task's card and student, points of the task | yes: `base.title`, `base.pointIds` (also the order), per point `baseText`/`basePriv`/`baseDone`; a point deleted elsewhere stays deleted; a task deleted elsewhere is refused (the sheet says so) | yes: a point's `priv` only where changed | `taskSheetKeepsWhatChangedElsewhere`, `taskSheetKeepsAnOrderChangedElsewhere`, `deletedElsewhereIsSkipped`, `endedLessonIsReadOnly` |
| `movePracticeTask` | yes: `practiceWritable` | n/a – no lesson day | yes: the task's card and student | no – one step from the order as it is now, nothing loaded | n/a – order only | `movingTakesOnlyTheStudentsOwnTask`, `endedLessonIsReadOnly` |
| `deletePracticeTask` | yes: `practiceWritable` | n/a – no lesson day | yes: the task's card and student | no – deletes the one task named | n/a – removes only | `staleWindowKeepsWhatChangedElsewhere`, `endedLessonIsReadOnly` |
| `setPracticeTaskState` | yes: `practiceWritable` | n/a – no lesson day | yes: a task of `tasks(card, student)` | no – the state chosen on the card now | n/a – state only | `taskCardChangesStates`, `endedLessonIsReadOnly` |
| `setPracticeTasksEnabled` | yes: `lessonEnded` today | n/a – a setting | yes: the membership's own card | no – the switch as set | n/a – a setting | `endedLessonRefusesTheLastWays` |
| `savePracticeLesson` | yes: no lesson from the end on; `record` mode after it | yes: `lessonNotYet` | yes: tasks of the card and student, points of their task, the note of the student | yes: `baseTitle`, `baseState`, `baseUntil`, `baseText`, `baseDone`, `basePriv`, `baseDue`; deleted elsewhere skipped | yes: `priv` only where changed | `aMarkOfAnotherDeviceStays`, `dueMarkSurvivesLessonClosing`, `aSecondLessonOnTheSameDay`, `staleWindowKeepsWhatChangedElsewhere`, `deletedElsewhereIsSkipped`, `endedLessonIsReadOnly`, `closingCountsOnlyWhoHadTheLesson`, `lessonWindowRefusesAnotherStudentsTask` |
| `savePracticePreparation` | yes: day and today | yes: `lessonNotYet` | yes: due tasks of the card, the plan of the student | yes: the due list against the one the window loaded (`loadedDue`); a due task deleted elsewhere (own card and student) is left out | n/a – no text | `aMarkOfAnotherDeviceStays`, `preparationKeepsWhatIsDue`, `preparationSkipsATaskDeletedElsewhere`, `refusedSaveLeavesNoCard`, `endedLessonIsReadOnly` |
| `postponePreparation` | yes: today, and not to a day from the end on | n/a – a later day only | yes: the student's own plan, the card's own lesson | no – moves what stands there now | n/a – the text moves as it is (`postponePlan`) | `preparationMovesWithItsTasks`, `preparationOfAnotherOrAnEndedLesson` |
| `discardPreparation` | yes: today; a text left over there can go, nothing else | n/a – removes only | yes: the student's own plan, the card's own lesson | no – discards what the card shows, asked before | n/a – removes only | `preparationMovesWithItsTasks`, `preparationOfAnotherOrAnEndedLesson` |
| `discardClearsMarks` | n/a – a check, writes nothing | n/a – a check | n/a – a check | n/a – a check | n/a – a check | `aWrittenLessonIsNoPreparation` |
| `onlyPrepared` | n/a – reads a row | n/a – reads a row | n/a – reads a row | n/a – reads a row | n/a – reads a row | `theHintWaitsForTheLesson`, `preparationsShowTheChosenTasks` |
| `completePracticeLesson` | yes: no lesson from the end on | yes: `lessonNotYet` | yes: the membership's student, a lesson of the card and day | n/a – closes as it is | n/a – the closing keeps private parts internal | `endedLessonRefusesTheLastWays`, `closingCountsOnlyWhoHadTheLesson`, `olderApiClosesTheLessonItNames` |
| `correctPracticeLesson` | yes: `lessonEnded` today; model `stillHasLesson` | n/a – the newest lesson | yes: the membership's student | no – corrects the newest closing as it is now | yes: candidates leave out private parts | `correctionAndChoiceFromTheScreen`, `endedLessonIsReadOnly`, `noCorrectionWhileVersionsDisagree` |
| `choosePracticeVersion` | yes: `lessonEnded` today; model `stillHasLesson` | n/a – a closing that exists | yes: the membership's student, a closing of the conflict | n/a – a version is chosen as a whole | n/a – no text | `endedLessonRefusesTheLastWays`, `correctionAndChoiceFromTheScreen` |
| `setNoteVisibility` | n/a – the note may change after the end (decision A) | n/a – a note | yes: a note of the lesson's student | n/a – a switch | yes: single lesson, a single copy | `onlyForMeNeedsASingleCopy`, `noteOnlyForMeChecksWhoseNoteItIs` |
| `keepNotePrivate` | n/a – the note may change after the end (decision A) | n/a – a note | yes: the note named must be of the lesson's student; then every copy of it is marked (the other students' copies too – one private, one not would leak) | n/a – the whole note; only makes private (the safe direction, no gate) | yes: one copy: the switch (or it has it) where allowed (a single lesson), else its text as a range; two or more: every copy's own text as a range, also when one has the switch already, in one batch | `privateNoteStaysPrivateWhereTheSwitchCannot`, `keepingPrivateKeepsEachCopysText`, `keepingPrivateMarksEveryCopyAlsoWhenOneIsPrivate` |
| `lessonEnded` | n/a – a check, writes nothing | n/a – a check | n/a – a check | n/a – a check | n/a – a check | `endedLessonIsReadOnly` |
| `lessonNotYet` | n/a – a check, writes nothing | n/a – a check | n/a – a check | n/a – a check | n/a – a check | `closingCountsOnlyWhoHadTheLesson` |
| `planToTasks` | no – the old task path (schema 8, OP-38) | no – the old task path (OP-38) | no – takes a plan id; the screen passes only plans of the open lesson (`Data.plans(membership)`) | yes: the gate (`gateAllows`) – refused when the plan itself is deleted (a deleted copy is left out), or (test mode) it got a range "Nur für mich" since the sheet loaded it, or (für alle) another copy has such text the sheet does not show; otherwise the last change wins | yes: a block with a private part goes into the private note | `privatePlanNeverBecomesATask`, `planToTasksRefusesAPlanChangedMeanwhile`, `realDataPlanChangedElsewhereStillBecomesTasks`, `privateBlockOfAPlanStaysPrivate` |
| `updateNote` | n/a – the note may change after the end (decision A) | n/a – a note | no – takes a note id; the screen passes the note it opened | yes: the gate (`gateAllows`) – refused when the note itself is deleted (a deleted copy is left out), or (test mode) it got a range "Nur für mich", or the switch with another text, since the window loaded it, or (für alle) another copy has such text the window does not show; otherwise the last change wins (also an old private window over a note made public elsewhere: the safe direction) | yes: an old text never undoes a range, in no copy | `oldTextDoesNotUndoAPrivateRange`, `gateRefusesARowDeletedMeanwhile`, `gateLooksAtEveryCopy`, `gateKnowsANoteSwitchedPrivate`, `gateKnowsACopyWithTheSwitch`, `forAllSkipsACopyDeletedElsewhere` |
| `planIntoNote` | n/a – the note may change after the end (decision A) | n/a – a note that exists | yes: the note and the plan of one student | yes: the gate (`gateAllows`) for the plan and for the note, both before anything is written; both are written or neither | yes: the plan's private ranges go into the note as they are; an old text never undoes a range | `preparationBecomesALesson`, `gateRefusesARowDeletedMeanwhile` |
| `planToNote` | n/a – a plan, not the card | n/a – the plan's day | no – takes a plan id; the screen passes only plans of the open lesson | yes: the gate (`gateAllows`) – refused when the plan itself is deleted (a deleted copy is left out), or (test mode) it got a range "Nur für mich" since the sheet loaded it (passed on to the note editor), or (für alle) another copy has such text; no note is made then | yes: its private ranges go into the note as they are | `planToNoteRefusesAPlanMadePrivateMeanwhile`, `gateRefusesARowDeletedMeanwhile` |
| `Practice::ensureCard` | no – reading a card makes it; writes nothing else | n/a – no day | yes: the membership's card | n/a – computed id | n/a – no text | `cardsAreTheSameOnEveryDevice` |
| `Practice::linkLessons` | no – not wired to the screen yet (phase 7) | n/a – no day | yes: own student's lessons only | n/a – joins cards | n/a – no text | `linkedLessonsShareOneCard` |
| `Practice::moveStudent` | no – not wired to the screen yet (phase 7) | n/a – no day | yes: own student's lessons only | n/a – joins cards | n/a – no text | `changeOfLessonTakesTheCard` |
| `Practice::setTasksEnabled` | no – through `setPracticeTasksEnabled` | n/a – a setting | no – through the screen function | n/a – a setting | n/a – a setting | `cardOffRestsTaskManagement` |
| `Practice::addTask` | yes: `stillHasLesson` | n/a – no day | yes: a student of the card | n/a – a new one | yes: `private` flag kept internal | `tasksOnlyForStudentsOfTheCard`, `endedLessonGetsNoNewTasks` |
| `Practice::addGroupTask` | yes: only students on the card today (`studentsOf`) | yes: `studentsOf` counts `start_date` | yes: the group's students | n/a – a new one | n/a – a group task is for all | `historyIsEachStudentsOwn` |
| `Practice::setTaskTitle` | no – through the screen functions | n/a – no day | no – through the screen functions | no – through the screen functions | n/a – a title | `staleWindowKeepsWhatChangedElsewhere` |
| `Practice::setTaskState` | no – through the screen functions | n/a – no day | no – through the screen functions | no – through the screen functions | n/a – a state | `pauseAndResume` |
| `Practice::setTaskPrivate` | no – not called by the screen (model and tests only) | n/a – no day | no – not called by the screen | n/a – a switch | yes: publishing publishes only the points named | `privateStaysPrivate` |
| `Practice::moveTask` | no – through `movePracticeTask` | n/a – no day | no – through `movePracticeTask` | n/a – one step | n/a – order only | `teacherOrderCountsAndStaysInTheHistory` |
| `Practice::removeTask` | no – through `deletePracticeTask` | n/a – no day | no – through `deletePracticeTask` | n/a – removes | n/a – removes | `deletedElsewhereIsSkipped` |
| `Practice::addPoint` | yes: `stillHasLesson` | n/a – no day | no – through the screen functions | n/a – a new one | yes: `private` flag kept internal | `endedLessonIsReadOnly` |
| `Practice::setPointText` | no – through the screen functions | n/a – no day | no – through the screen functions | no – through the screen functions | n/a – the text only | `taskSheetKeepsWhatChangedElsewhere` |
| `Practice::setPointPrivate` | no – through the screen functions | n/a – no day | no – through the screen functions | no – through the screen functions | yes: internal until made public | `privateStaysPrivate` |
| `Practice::tickPoint` | no – through the screen functions (ticks stay allowed, decision A) | n/a – the day given | no – through the screen functions | no – through the screen functions | n/a – a tick | `historyShowsWhatHappenedInEachLesson` |
| `Practice::untickPoint` | no – through the screen functions | n/a – no day | no – through the screen functions | no – through the screen functions | n/a – a tick | `staleWindowKeepsWhatChangedElsewhere` |
| `Practice::movePoint` | no – not called by the screen (the sheet writes positions) | n/a – no day | no – not called by the screen | n/a – one step | n/a – order only | `taskSheetKeepsAnOrderChangedElsewhere` |
| `Practice::removePoint` | no – through `savePracticeTask` | n/a – no day | no – through `savePracticeTask` | n/a – removes | n/a – removes | `deletedElsewhereIsSkipped` |
| `Practice::addLesson` | no – through the screen functions | no – through the screen functions | no – through the screen functions | n/a – a new one | n/a – no text | `lessonWindowSavesWithoutClosing` |
| `Practice::setDue` | no – through the screen functions | no – through the screen functions | no – through the screen functions (`dueOf`) | yes: only what differs from the list the window loaded; it counts for the later lessons too | n/a – ids only, never in a public state | `dueMarkSurvivesLessonClosing`, `aMarkOfAnotherDeviceStays` |
| `Practice::moveLesson` | no – the screen functions check (`postponePreparation`, `discardPreparation`) | no – the screen functions check (`postponePreparation`, `discardPreparation`) | no – the screen functions check (`postponePreparation`, `discardPreparation`) | n/a – a day | n/a – no text | `preparationMovesWithItsTasks`, `movedAndCancelledLessons` |
| `Practice::handMarks` | no – the screen function checks (`postponePreparation`) | no – the screen function checks (`postponePreparation`) | no – through the screen function; both lessons on one card | n/a – adds only marks discarded on the way, none taken back by hand | n/a – ids only, never in a public state | `movingPastALessonWhereItWasTakenBack` |
| `Practice::cancelLesson` | no – the screen functions check (`postponePreparation`, `discardPreparation`) | n/a – cancels | no – the screen functions check (`postponePreparation`, `discardPreparation`) | n/a – cancels | n/a – no text | `preparationMovesWithItsTasks`, `movedAndCancelledLessons` |
| `Practice::closeLesson` | yes: students on the lesson's day (`studentsOf`) | yes: `studentsOf` counts `start_date` | yes: the card's students | n/a – closes as it is | yes: private parts only in the internal state | `closingAgainMakesNothing`, `closingCountsOnlyWhoHadTheLesson` |
| `Practice::correct` | yes: `stillHasLesson` | n/a – the newest lesson | no – through `correctPracticeLesson` | n/a – as it is now | yes: a withdrawn private part goes | `correctionKeepsTheOriginal`, `endedLessonIsReadOnly` |
| `Practice::choose` | yes: `stillHasLesson` | n/a – a closing that exists | yes: a closing of the student's conflict | n/a – a version as a whole (its states and pause ends, also where both paused, also an open pause of the chosen version; an old closing without an end day says nothing about it, chosen or not; a pause set after the closings stays) | n/a – no text | `choosingKeepsAnOpenPauseOverAnOldClosingWithoutEnd`, `choosingAnOldClosingWithoutEndKeepsTheEnd`, `choosingAVersionSettlesTheStatesItDecides`, `choosingAPausedVersionKeepsItsEnd`, `choosingAVersionTakesItsPauseEndAlone`, `choosingAVersionKeepsAPauseSetAfterwards`, `choosingAnOpenPauseClearsTheOtherEnd`, `endedLessonRefusesTheLastWays` |
| `Practice::recordFeedback` | no – an answer to a lesson that was held stays true; reached only through `DataService::applyAnswers` (the student's files) | n/a – a round | yes: only the task's round and student | n/a – an answer | n/a – the student's own | `feedbackOnlyForTheTasksRoundAndStudent`, `answersGoToTheirRound` |

## Still open

- `O-14` (linking cards with different settings) stays open until phase 7.

## What the prototype had and what changes

| Prototype (`feature/aufgaben-additiv`) | Final model |
|---|---|
| `practice_task.membership_id`, `hints`, `date`, `since`, `closed` | `card_id`; points instead of hints; `state`, `created`, `finished` |
| `task_point.done` (0/1) | `done_on` (the day) and `published_in` |
| `practice_lesson` with one snapshot per card and day | `lesson_entry` (the lesson) and `lesson_close` (per student, immutable, with predecessor, public and internal state) |

Test-mode databases of the prototype are incompatible with the final schema 9; test mode
reports this and offers its reset (sample data only, never real data).
