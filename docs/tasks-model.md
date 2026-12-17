# Tasks, points and lesson closings: the data model (schema 9)

Status: **draft for phase 2** (16./17.12.2026). Schema 9 exists only on the guarded test-mode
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
- **Immutable history:** a lesson closing (`lesson_close`) is never updated. A correction is
  a new closing that points to its predecessor.
- **Private stays private when written:** the student files are built only from the public
  state of a closing; private tasks, points, preparations and notes never enter it.

## Entities

| Entity | Fields | Purpose and rules |
|---|---|---|
| `lesson_card` | `tasks_enabled` (int, 1), `created`, `merged_into` | A lesson card (D-30): one or several deliberately linked lessons of one student (single) or one group. Exactly one setting "Aufgaben verwenden" (D-36). The teaching area (teacher, subject, form, group) is derived from the lessons, not stored. Linking two cards (D-07) moves the tasks and open lessons of the second card over (no copies) and sets its `merged_into`; its held lessons and closings stay unchanged and count for the remaining card, so no history is lost (I-23). Linking also sets the existing `membership.shared_key` (`DataService::keepTogether`), so notes and plans follow the same link. |
| `membership.card_id` | text (v9 field) | Lesson → card. Linked lessons share a card. At activation: memberships with the same `shared_key` (schema 6, linked weekdays) get one card, a group lesson's memberships one card, every other membership its own card; card id = UUIDv5 of that key, the same on every device. |
| `practice_task` | `card_id`, `student_id`, `group_key`, `own_fields`, `title`, `kind`, `state`, `paused_until`, `position`, `private`, `piece_id`, `edited`, `source_task_id`, `created`, `finished` | A main task (D-02). `state`: 0 planned, 1 active, 2 paused, 3 finished (four real states; "card off" is not a state, I-29). `kind`: 0 practise, 1 to-do (a tick). Group tasks are one copy per member with a shared `group_key`; `own_fields` lists fields changed for one member only, so "for all" does not overwrite them. `edited` marks a late change from an old device after the takeover (E1, roadmap §5.1). `source_task_id`: the beta task it was taken over from. |
| `task_point` | `task_id`, `text`, `position`, `done_on`, `private`, `published_in` | A point (D-03) with its own identity. `done_on`: the day it was ticked ('' = open), each point on its own. `published_in`: the closing that first published it ('' = draft, D-05/D-25). A changed exercise is a new point; the old one stays (I-25). |
| `lesson_entry` | `card_id`, `date`, `state`, `preparation`, `dran`, `note_id`, `plan_id` | A concrete lesson (D-06) with its own identity, independent of its date (moving keeps it, I-01). `state`: 0 prepared, 1 held, 2 cancelled. `preparation`: the private draft (I-07); `dran`: ids of tasks/points planned for it (not a state change, I-13). Two lessons on the same day stay two entries (I-15). |
| `lesson_close` | `entry_id`, `card_id`, `student_id`, `predecessor`, `kind`, `public_state`, `internal_state`, `new_round`, `closed_at`, `resolves` | The immutable closing of a lesson for one student (D-10). `kind`: 0 closing, 1 correction, 2 takeover at activation, 3 choice after a conflict. `public_state`: JSON of the tasks and public points as given (order, states, ticks) – the student files come only from this. `internal_state`: the same with private parts, for the history and the archive. `new_round`: 1 only for a closing of a held lesson with active task management (I-08, I-10); the round id is the closing's id. `predecessor`: the previous closing of this student on this card ('' for the first). |
| `task_feedback` | `task_id`, `student_id`, `round`, `practised`, `works`, `done`, `at` | The student's "Geübt/Klappt" (or the tick of a to-do task) per task and round (I-12). One record per task and round, so a parallel offline device cannot overwrite earlier rounds (today the feedback is one JSON field). Transported as before through the feedback file, now with the round. |
| `note.visibility` | int (v9 field) | 0 normal, 1 "Nur für mich" for the whole note (D-35). Private text ranges are a mark inside the note text, not a field. Existing notes stay normal (I-27). |
| `student_archive.internal_content`, `format_version` | text, int (v9 fields) | The complete internal archive (D-29) next to `content` (the standard version, D-34), as normal versioned fields (`Schema::addedFields`), so `catchUp()` handles them; only `change_log.schema` stays in `Schema::v9Columns()`. Both carry the same archive mark (format version and a hash of the content): an older device that changes only `content` breaks the pair, and such an entry is never the basis of a deletion (I-20). |

No `coupling.end_state`: since phase 1 an ended coupling keeps its `share_id` until its link
is confirmed gone (`DataService::linkMayRemain`, D-33). "Entkopplung ausstehend" is
"ended and `share_id` not empty"; the automatic retry (phase 5) works on that.

## Derived, never stored

- **Task availability** and **task management** per (student, card):
  `card.tasks_enabled || linkMayRemain(student)` (I-28; a pending uncoupling counts as
  coupled). Two separate functions with the same value today; callers never use one for the
  other.
- **Current student state:** the `public_state` of the newest undisputed closing of the
  student on the card.
- **Active round** (`Practice::activeRound`): from the closing that counts (the newest
  undisputed one, during a conflict the last undisputed state) back along the predecessors to
  the first closing with `new_round = 1`. A correction or a choice is no round of its own, so
  the round of the chosen version counts; rounds of a version not chosen stay in the history
  (with their feedback) but are never the active round (roadmap §5.2).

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

**Conflicts:** two devices close the same lesson offline. Both closings stay. The ends of the
chain (`Practice::heads`: closings no other builds on and no choice settled) with different
content are a conflict (`Practice::conflicts`); equal content counts as one. While it is open,
`currentState()` is the last undisputed state (the newest closing every end builds on). The
teacher's choice (`Practice::choose`) is a closing of kind 3 with the chosen state, no round,
and `resolves` listing the other ends; nothing is deleted. New closings build on the newest
end. Predecessor walks are guarded against circles; a chain without an end falls back to the
newest closing.

## Decided by the teacher

- **Change of lesson time** (decision 17.12.2026, variant A): changing a lesson's day or time
  edits the `lesson` record; the membership and with it the card stay (as in Qupil 1.4). When
  a student is moved from one single lesson into another existing single lesson (the old
  membership ends, a new one starts), the new membership gets the old card: tasks, points and
  history go along. A move from one group into another group does not take group tasks along:
  groups are never mixed (I-23); the old group card keeps its history.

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
