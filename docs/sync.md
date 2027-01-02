# Sync in Qupil 2

Qupil keeps the same data on all devices of one teacher. Two ways, usable together:

* **Nextcloud**: through a folder in the user's own Nextcloud, end-to-end encrypted.
* **Wi-Fi**: devices in the same network sync directly, without any server.

Both can be used together, and either can be added or removed at any time.
Changes travel in both ways and are relayed: a phone that only uses Wi-Fi gets
what the laptop received from Nextcloud, and the other way round. A change that
arrives both ways is recognised by its device and number and applied once.

**Same data or not?** When a device with data joins the Nextcloud folder or pairs
with a device that has data, Qupil compares the device ids in the change logs
(the folder names under `changes/`, or the list both devices send while
pairing). One in common means the data was synchronised before, e.g. a tablet
that got its data by Wi-Fi from the laptop that uses the Nextcloud: it is merged
without a question. Otherwise the user decides (replace, merge or start over).
After a restored backup the question always comes once (meta
`ask_before_joining`), because that older state may be meant to win.

## Data model

Every write to synchronised data (a new record, or changed fields of one) is a
row in `change_log`: `(origin, seq, time, entity, row_id, data)`, with the new
values in `data` as JSON (`{"surname": "Muster", "phone": "0123"}`). A new record
is one row with all its fields.

* `origin` is the device id of the database (new after restoring a backup), kept
  as a small local number (table `origin`). `seq` counts the writes of that
  origin; a row stands for every number up to its own.
* `time` is a hybrid logical clock: milliseconds × 65536 + a counter. It is
  ordered like time, but never behind a change the device has already seen.
* Merging is per field: the newer write wins (larger `time`, the larger device id
  on a tie). Different fields of the same student changed on two devices both
  survive.
* Fields that only make sense together are written together: when one of them changes, the store
  writes all of them with the same time (`Schema::together`: the day and the times of a lesson, the
  date and the time of an event, the weekday and the time of an activity but not its end, whose a
  reminder is, to whom and since when music is lent). The last change then counts as a
  whole on every device. A new
  description of a rented instrument says that one is rented (`Schema::saysToo`). A form that stayed open over a sync asks: when both sides changed such
  fields, nothing is saved, and the form shows the new ones first (`DataService::saveForm`). An older Qupil still sends the one field.
* Two fields are put together instead, whoever wrote last: `coupling.questions` (every question once,
  read is read) and `coupling.practice_days` (per day the word that counts, `Booklet::dayCounts`). They
  hold what several devices of the teacher heard from a student, and nothing is ever taken out of them
  (but days 120 days before the newest one), so the order of the changes does not matter (`Schema::isJoined`, `Schema::joined`; the same for a write
  on this device, and for the rows `Database::compactChangeLog` makes one of). A Qupil from before this rule still takes the newer write as a whole; it has
  everything again with the next write of an updated device that knows all of it. An ended coupling is not written again: what
  differed there before the update stays different (OP-102).
* The sync writes from its own connection while the app is used. Every transaction therefore begins with
  the lock for writing (`Database::transaction`, `BEGIN IMMEDIATE`): a save in the middle of it waits for
  up to ten seconds instead of being refused, and what `Store::update` puts together it reads inside the
  transaction, so nothing that came in meanwhile is lost (`aSaveWhileTheSyncWritesWaitsAndKeepsWhatCame`).
  What decides about a write belongs into the transaction, too: every function of the services that reads
  and then writes begins a `Store::Transaction` before the first of both (`check_one_step` and, for the
  gate of notes and plans, `check_gate` in `tools/dev/check-rules.py` demand it). Archiving is such a
  step: the archive holds what is there when it is written. Written is only what differs from the stored
  record at the moment of saving, and a form sends only what its user changed since it was opened
  (`DataService::changedFields`; `check_forms` demands it). A write here takes over the time of the value it replaces first, so it is the newest on
  every device, also when another device's clock is ahead.
* `field_clock` remembers which write each value came from: once per record
  (field `''`, normally its creation) and once more only for fields changed
  later. That keeps the bookkeeping small: a record created once and never
  changed needs one log row and one clock row.
* A version vector (`origin → highest seq`) says what a device has; the other side
  sends everything above it. Applying the same changes twice changes nothing.

Databases of earlier builds (schema 2: one log row and one text clock per field)
are converted once when opened, after a checked copy in `backups/before-update-*.db`
(`Database::verifiedBackupTo`; without it nothing is converted).
Every write keeps its device and number, so devices that were in sync stay in
sync; the fields of a record written within two seconds become one row. Sync
files and Wi-Fi messages use format 2; files of format 1 in the Nextcloud folder
are still read (and compacted the same way). Devices with the old version can no
longer sync with updated ones: Wi-Fi shows "different Qupil version", Nextcloud
"newer version on another device".

Schema 4 replaced the parents' occupation (`mother_job`, `father_job`) with a
note about the parent (`mother_note`, `father_note`), starting with what the
occupation held (`Schema::renamedFields()`). When an older database is opened,
value, clock and the log rows that carry it move to the new name in place and
the old column is removed: no new change, every device does the same with its
own copies. Changes from devices still on an older build arrive under the old
name and are applied as the note (`Schema::currentFields()`). An older build
ignores the note (it keeps it in its log for relaying); once updated, it applies
the notes it received meanwhile where they are the newest.

Schema 5 added lesson plans (`plan`: what is planned for a lesson, one point per
line, copies per student of a group with a shared `group_key` like notes). A new
kind of record gets its own entity rather than new fields on an old one: an
older build drops unknown fields of a known entity, but keeps changes of an
unknown entity in its log and passes them on without applying them. When an
older database is opened, the new tables are created and the entities are noted
(`Schema::addedEntities()`, meta `catch_up`); `Store::catchUp()` then applies
the plans that arrived in the log meanwhile, field by field where they are the
newest, exactly like changes from another device. Older builds keep syncing;
they just don't show the plans.

Schema 6 added `membership.shared_key`: a student's weekly individual lessons on
several days kept together (same key: notes, plans and pieces of all of them
show for each; a new note or plan belongs to the lesson on its weekday). It is a
field on an existing entity, so an older build drops it from changes it applies
– but the changes stay in its log. When an older database is opened, the column
is added and `membership.shared_key` is noted in meta `catch_up`
(`Schema::addedFields()`); `Store::catchUp()` then replays the logged membership
changes for that one field, compared only with the field's own clock (the
record's clock may come from the very change that set the key). Older builds
keep syncing and show the lessons separately.

Schema 7 added `reminder.lesson_id` the same way (`Schema::addedFields()`): a
reminder of mode 3 belongs to one lesson and comes only there. Older builds keep
the field in their log and do not show mode-3 reminders until they are updated.

Schema 8 added the practice book: the entities `task` (one record per task of a
coupled student) and `coupling` (the student's folder, link and key), both through
`Schema::addedEntities()` like the plans (see `docs/student-app.md`). Schema 8 is the
productive version (`Schema::Version`); `tools/dev/check-rules.py` fails a change that
raises it before the release decided in the roadmap. Schema 9 exists only on
the guarded test-mode path (`docs/tasks-model.md`): its entities, its versioned fields on
existing entities (`membership.card_id`, `note.visibility`, `student_archive.internal_content`
and `format_version`) and `change_log.schema` (`Schema::v9Columns()`). A database that says
it is older but already has any of these columns contradicts its version and is never
opened, migrated or changed; a schema-9 database must have each of them with its exact
definition.

**Rule for every later schema:** add, never reinterpret. New data comes as a new
entity or a new field with its version (`addedEntities` / `addedFields`), so older
builds keep it in their log, pass it on and catch up after the update. The sync
format stays at 2: a new format would lock older devices out ("newer version on
another device").

## Versions of the devices

Every device says which Qupil it runs, so a device that holds changes back is visible
(since 19.11.2026):

* Nextcloud: the device file `devices/<id>.bin` holds `app` (e.g. "2.0.0 (0c34f48)"),
  `schema`, `format` and `lastSync`. Wi-Fi: the encrypted greeting and every sync carry
  `about` (app, schema). A device that says nothing is an older Qupil (schema −1).
* `Store::heldBack()` counts received changes of an unknown entity or field (meta
  `held_back` = "<schema>:<count>"; known fields of the same change are applied). After an
  update `recountHeldBack()` counts again.
* The sync page shows each device's Qupil, in orange "Älteres Qupil …" / "Neueres Qupil …";
  a device that holds changes back shows a banner and a toast once per new count.
* Devices without a sync for 30 days fold under "Nicht mehr aktiv" and can be removed
  (`Sync.removeDevice`): the next sync deletes only their small device file; their
  changes stay. When the own device id changes (restored Qupil backup, replaced data, reset:
  `Database::resetDeviceId`), the old id goes to the settings key `device/remove` and the
  next Nextcloud sync deletes its device file (`FolderSync::setDevicesToRemove`, never the
  own id).
* A device set up from a **backup of the system** (a new iPhone, a new Mac) gets the data with the
  device id they came with. Two devices of one id would number their changes alike, and each would
  take the other's for known. So a random mark lies beside the data, in the file `device-mark`, which
  is kept out of backups and also holds a hash of what only this device has (`DeviceMark`,
  `ThisDevice`); the database notes the mark it belongs to (meta `device_mark`). When the two do not
  fit at the start, the database gets a device id of its own (`Database::belongTo`). Its old changes
  keep their origin and are relayed like anyone's; the other device goes on with the old id, so that
  stays in the list. Data from a Qupil that noted no mark get a new id once; the old entry goes then, and
  comes back with the next sync of a device that still has that id.
* **Nothing is numbered or sent under an id that is not known to be this device's.** When the new id
  cannot be written, `Database::isSettled()` is false for every connection of the process: saves and
  syncs are refused, and each save and each sync tries it again (`Database::settle`). When the mark
  cannot be written, the database notes `new:` and the run of Qupil that made the id: it is this device's
  while that goes on, later only if it was never used, as a backup may have taken it along.
* **A number that has left the device is never given out again.** `Store::changesOf`, the one way out for
  changes, first keeps the highest number outside of the data (settings key `device/sent/<id>`,
  `DeviceMark::noteSent`), together with its time. Data that do not know that very change are older ones put
  back (File History, Time Machine) and get a new id.
* **What was never sent goes with the new id.** The database notes the highest number that left it (meta
  `sent`); own log rows above it get the new id when that changes (`Database::giveNewDeviceId`), so the old
  id's next numbers are free for whoever still has it. Data of an older Qupil did not note it: there all
  rows stay with the old id. A change can so arrive twice, under both ids, with the
  same time and the same value: the larger id counts on every device, as always. When that is a deletion of
  this device, it notes that it was its own (meta `deleted_here/…`), as only who deleted somebody brings
  them back (`Store::deletedHere`).

**Data that is there but not open** (unreadable, or as after a crash an empty main file
with the data in the WAL, or a failed reopen) is never replaced or deleted: before a
take-over, a restore, replacing with the folder's data, a reset or starting empty its files
go unchanged to `backups/unreadable-*` (`AppController::keepFilesOfClosedData`); if that
fails, nothing happens. Open data is backed up when it holds anything
(`Database::holdsData`), and replacing it is all or nothing (`TakeOver::swapInto`).

**Reset on one device** (Settings › Daten und Backups): a backup first
(`backups/before-reset-*.db`; nothing is deleted if it fails), then the data, the
Nextcloud sign-in, the Wi-Fi pairings and identity and the drafts go; appearance,
language and sounds stay. Other devices and the Nextcloud folder are not touched. The
start screen offers to restore the backup.

Archive entries (`student_archive`, `event_archive`) keep their `content`
compressed (`qz1:` + base64 of zlib, see `TextPack`). Entries taken over from
Qupil 1.x are converted to a compact layout in the background (`ArchiveFormat`).
That is a derived form of the same content, not a change: `Store::rewrite`
replaces the value in the table and in the log rows that carry it, without a new
log row, a new clock or anything to send. Every device converts its own copies the
same way, so devices stay in sync; a real later change still wins as usual.

## Nextcloud

Sign-in uses Nextcloud's *Login Flow v2*: Qupil opens the browser, the user signs
in there and Qupil receives an app password (revocable in Nextcloud's security
settings). Qupil never sees the Nextcloud password. Files are written with WebDAV
under `remote.php/dav/files/<user id>/Qupil/`.

```
Qupil/
  key.json                               salt, Argon2 parameters, check value
  devices/<device>.bin                   name and last sync of each device
  changes/<origin>/<first>-<last>.bin    change log in batches of 2000
```

* The **sync password** (chosen on the first device) is stretched with Argon2id
  (64 MiB, 3 passes) into the key. Everything except `key.json` is encrypted with
  XChaCha20-Poly1305; the file path is authenticated as well, so files cannot be
  swapped. The password cannot be recovered; the key is kept on each device.
* Each origin has its own folder and every batch file is written once (two devices may write the same rows for a third one, compacted differently: they say the same), so two
  devices never overwrite each other's files.
* Every sync first checks the key against `key.json`. If another device *started
  over* (new password) or the folder was deleted, Qupil asks for the password
  again instead of writing into the folder.
* A device that already has other data and joins an existing folder chooses:
  **replace** its data with the folder's (default, a backup is kept), **merge**
  (only for data that exists nowhere else, otherwise entries appear twice), or
  **start over** with its data (the old folder is kept as `Qupil-<date>`).
* After an import or a restored backup the sync pauses until the password is
  entered again, so a replaced data set is never merged by accident.

Automatic sync: at start, 15 seconds after a change, every 10 minutes and when
the app comes back to the front. It runs in a worker thread with its own
database connection.

## Wi-Fi

**Finding devices**: DNS service discovery (`_qupil-sync._tcp`, "Bonjour").
macOS and iOS use the system's Bonjour (iOS asks once for local network access),
Windows, Linux and Android a small multicast DNS responder of Qupil's own
(`MdnsDiscovery`), compatible with Bonjour and Avahi. Each device announces
`Qupil-<id>` with TXT entries `id`, `n` (name), `pair` and `v`. Qupil listens on
TCP port 47123 (or any free port) and is only visible after pairing a device or
while the pairing screen is open.

**Pairing**: "Pair device" shows a 6-digit code on both devices and lists the
devices nearby that show one. Entering the other device's code runs **CPace**, a
password-authenticated key exchange (X25519 with an Elligator 2 generator from
the code): listening in reveals nothing about the code, and an attacker in the
middle gets one guess per code (a wrong guess shows a new code; after five the
pairing stops). Over the resulting channel the devices exchange their long-term
X25519 keys. Pairing by IP address works when discovery is blocked.

**Sync**: paired devices authenticate with their long-term keys plus fresh
ephemeral keys (four X25519 results, like Noise KK). All frames after the
greeting are encrypted with XChaCha20-Poly1305 and numbered. The client sends its
version vector and the changes the server lacks, then the server sends its own.

If both devices already had data when they were paired, the one that entered
the code asks: **replace** its data with the other device's, or **merge**. Until
then it refuses sync with that device.

Automatic sync: when a paired device appears, 15 seconds after a change, every
5 minutes and when the app comes back to the front.

## Deleted here, written there

A student deleted on one device while another had something of theirs that was not synced yet:
the note would be stored at a deleted lesson and seen nowhere, and it is in no archive. When a
sync is done – not in the middle, the deletion may still come – `Store::bringBackHidden` looks at
what arrived (kept in `meta`, so a sync that broke off is made up for). Such a student is there
again as a former one, without a lesson time, and Qupil says so in a window. On the device that
deleted, everything counts that the archive would show and that was not known there at the deletion
(`Schema::archived`: texts, but also a phone number, the end of a piece, lent music); `applyRemote`
compares what the archive would show before and after a change, so what is sent again or emptied is
nothing new. A test changes each field and looks whether the archive shows it, so a field added
later cannot be forgotten. It counts also when the student is back already for another reason: that
device remembers what went with the student (`gone_with/…` in `meta`), so that something deleted on
purpose before or after stays deleted. A question or an answer to a task that another device had
read from the booklet counts too, a question also in a coupling that has ended. A reminder that went
with its student or lesson here, but had become somebody else's on another device, is there again
without them; so is one of a deleted lesson with a new text.
The same holds for an event that was archived and deleted. Its programme is not removed with it but
stays under it, seen nowhere; so when the device that deleted it learns of a piece another had added,
or of another title, it only has to bring back the event, and every device has it whole. What was
taken out of the programme before stays out. `deleted` says why: 1 is taken out by itself, 2
(`Store::Whole`) is an event whose programme is still under it, or a student and the pieces that went
with them. So a piece taken out before its student was deleted
does not name them in a past programme, and nothing has to be guessed. An older Qupil writes 1 for all and
takes every value but 0 for deleted. It removes the programme with the event and does not tell what it
knew: an event it deleted stays deleted (decision of 31.12.2026, OP-119).
A piece put in a programme elsewhere, whose student was deleted here, brings the student back: their
archive does not say that they play. (A group's piece named by the copy of another player does not.)
A plan that became a note or tasks, or was joined with the next one, is there again when another device
had added something to it: nobody deleted that
(`taken_over/…` in `meta`). A plan deleted on purpose stays deleted. What is left
of a plan is a new one for the next lesson, not the old one written over.
A past programme does not depend on the student's records: when a student is deleted, what the
programme showed is written into it once (`DataService::keepProgrammes`), as an `external_piece`
of the same `event_item`, so what another device changes at the item arrives. Its `piece_id` names the
deleted student's own piece. Both together mean "a student's piece, written in"; an
`external_id` alone is a contribution from outside. Past is what had begun when the student was
deleted; an event that was put off after that does not show it.
The same for what is saved on this device: a note, a piece, a lesson … for a student, a lesson or an event
that was deleted elsewhere while its window was open brings them back at once (`Store::showWritten`, in the
transaction of the save); also when something that was there is really changed, not when it is saved as it
was. A piece or a lesson that is deleted itself is not saved, the window says so.
What a new device gets with its first sync is history and stays as it is; when that sync breaks off, who was
written about or deleted on the device meanwhile comes back as after any other (`Store::hasWritten`). What
a device wrote before a backup of it was loaded is still its own (`device_ids_before` in `meta`, with the
time of its last change: the device the backup is of may go on). Archive entries are
never written over: each archiving with other content is an entry of its own. The id of an entry is
made of the student (or event) and the content, so the same archiving on two devices is one entry
and two students of one name have two. Archived and deleted at once, each device makes an entry with
an id of its own: deleted on two devices, there are two of the same (none could be missing).

## Code

| Part | File |
| --- | --- |
| Change log, merge, version vectors | `src/core/Store.*`, `src/core/Ids.*` (clock) |
| Encryption (Monocypher) | `src/core/Crypto.*`, `3rdparty/monocypher` |
| Folder sync (format, encryption) | `src/core/FolderSync.*` |
| Wi-Fi protocol (CPace, sessions) | `src/core/WifiSession.*` |
| mDNS messages | `src/core/Mdns.*` |
| Nextcloud: sign-in, WebDAV, scheduling | `src/app/SyncController.*`, `src/app/WebDavFolder.*` |
| Wi-Fi: discovery, server, scheduling | `src/app/WifiController.*`, `src/app/*Discovery.*`, `src/app/SocketChannel.h` |
| User interface | `qml/pages/SyncPage.qml`, `qml/editors/PairingSheet.qml`, More page card |

The unit tests (`tests/tst_core.cpp`) cover merging, relaying, changes arriving
before the record they belong to, the update of schema-2 databases and old sync
files, the folder sync (in memory), pairing and sync over an in-memory
connection, the mDNS messages, held-back changes (`countsHeldBack`), the versions in
device files and Wi-Fi, and the removal of old device files. The UI test phase `reset`
covers the reset and its restore.
