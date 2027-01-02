# Qupil UI test

- platform: iOS 26.2 (ios), Qt 6.8.3
- window: 393 × 759

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 10.6 s |  |
| ✅ | pages – every page opens | 7.8 s |  |
| ✅ | today – today with the running lesson, switching days | 2.7 s |  |
| ✅ | note-save – write and save a note for the running lesson | 7.2 s |  |
| ✅ | note-cancel – cancel a note: nothing saved, no draft | 6.1 s |  |
| ✅ | keyboard-smooth – the keyboard comes in an open editor: the editor makes room smoothly | 16.1 s | No on-screen keyboard came: not measured.  |
| ✅ | dialogs-all – every editor sheet is in the keyboard test | 0.9 s |  |
| ✅ | dialogs-prepare – sample data for the editors | 1.6 s |  |
| ✅ | dialogs-note – NoteEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 7.7 s |  |
| ✅ | dialogs-plan – NoteEditor (editPlan) with the keyboard: Save and the cursor stay in view, no jumping | 7.7 s |  |
| ✅ | dialogs-lesson-window – NoteEditor (editLessonPreview) with the keyboard: Save and the cursor stay in view, no jumping | 8.7 s |  |
| ✅ | dialogs-tasks – TaskEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 8.7 s |  |
| ✅ | dialogs-plan-finish – PlanFinish (start) with the keyboard: Save and the cursor stay in view, no jumping | 6.7 s |  |
| ✅ | dialogs-plan-from-note – PlanFinish (startFromNote) with the keyboard: Save and the cursor stay in view, no jumping | 6.6 s |  |
| ✅ | dialogs-booklet – BookletSheet (show) with the keyboard: Save and the cursor stay in view, no jumping | 7.8 s |  |
| ✅ | dialogs-piece – PieceEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 8.6 s |  |
| ✅ | dialogs-student – NewStudent (start) with the keyboard: Save and the cursor stay in view, no jumping | 8.6 s |  |
| ✅ | dialogs-lesson – LessonEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 8.7 s |  |
| ✅ | dialogs-activity – ActivityEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 7.8 s |  |
| ✅ | dialogs-reminder – ReminderEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 8.2 s |  |
| ✅ | dialogs-event – EventEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.2 s |  |
| ✅ | dialogs-external – ExternalEditor (start) with the keyboard: Save and the cursor stay in view, no jumping | 8.8 s |  |
| ✅ | dialogs-ready-pieces – ReadyPiecesPicker (start) with the keyboard: Save and the cursor stay in view, no jumping | 8.2 s |  |
| ✅ | dialogs-library – LibraryItemEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.2 s |  |
| ✅ | dialogs-pairing – PairingSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 7.9 s |  |
| ✅ | dialogs-day-overview – DayOverviewSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 6.7 s |  |
| ✅ | dialogs-csv-import – CsvImportSheet (picked) with the keyboard: Save and the cursor stay in view, no jumping | 6.9 s |  |
| ✅ | dialogs-cleanup – the editors' sample data goes again | 1.9 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 21.7 s | 2 taps needed for "^Lena\ Muster$".  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 19.2 s | 2 taps needed for "^Lena\ Muster$".  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 72.1 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 11.5 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 6.8 s |  |
| ✅ | student-search – search a student, open and close the student page | 9.9 s | 2 taps needed for "^Lena Muster$".  |
| ✅ | student-new – add a student | 11.0 s |  |
| ✅ | student-archive-delete – archive and delete: checked archive; a coupled student stays while the link cannot go | 18.6 s | 2 taps needed for "^Uta\ L\öschtest$".  |
| ✅ | student-back – a deleted student another device still had a note of is there again | 17.7 s | 2 taps needed for "^Uta\ Nachz\ügler$".  |
| ✅ | student-gone-while-writing – a student is deleted elsewhere while a new note is written: saved, both are there | 20.2 s | 2 taps needed for "^Ida\ Nebenan$".  |
| ✅ | event-piece-gone – a piece chosen for a programme is deleted elsewhere: it is not chosen any more | 7.9 s |  |
| ✅ | event-back – a deleted event another device had added a piece to is there again | 5.6 s |  |
| ✅ | takeover-backup-fails – restore with a failing safety backup: nothing replaced, the app stays usable | 4.0 s |  |
| ✅ | takeover-archive-only – restore over data with archive entries only: backed up first, then replaced | 5.2 s |  |
| ✅ | takeover-closed-data – restore over data that is not open (data only in the WAL): its files are kept | 3.8 s |  |
| ✅ | event-open – open an event and go back | 2.7 s |  |
| ✅ | metronome – start and stop the metronome | 12.8 s |  |
| ✅ | appearance – switch to dark and back to light | 4.7 s |  |
| ✅ | language – switch the language to English and back | 5.9 s |  |
| ✅ | reminders – open the reminders | 3.1 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 9.6 s |  |
| ✅ | practice-tasks – test mode: create and edit a task with points, leave and re-enter, reset the sample data | 119.9 s | 2 taps needed for "^Lena\ Muster$". 2 taps needed for "^Lena\ Muster$". 2 taps needed for "^Lena\ Muster$".  |
| ✅ | practice-preparation – test mode: a preparation with tasks becomes the lesson, a second lesson the same day, marks (OP-58 to 60) | 44.1 s | 2 taps needed for "^Lena\ Muster$".  |
| ✅ | practice-lesson-flow – test mode, phase 3: a lesson through '+ Stunde', its history, a pause, a correction | 114.6 s | 2 taps needed for "^Lena\ Muster$".  |
| ✅ | practice-testmode-leave – test mode, phase 3: leaving test mode closes an open lesson window, the real data stays as it was | 12.3 s |  |
| ✅ | practice-testmode-more – test mode: leaving it closes the windows of "More", dialogs and late picks, the real data stays as it was | 9.2 s |  |
| ✅ | practice-student-days – test mode: the student's practice days on the card, the switch on the coupling page | 15.6 s | 2 taps needed for "^UI\-Nele\ \Übetest$".  |
| ✅ | practice-private-note – test mode: a note 'Nur für mich' is kept from sharing | 264.9 s | 2 taps needed for "^Lena\ Muster$". 2 taps needed for "^UI\-Gruppenkind\ Allein$". 2 taps needed for "^UI\-Zweifach\ Eins$". 2 taps needed for "^Lena\ Muster$".  |
| ✅ | plan-save – plan the next lesson of a student | 13.9 s | 2 taps needed for "^Lena\ Muster$".  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 14.9 s | 2 taps needed for "^Lena\ Muster$".  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 12.4 s | 2 taps needed for "^Lena\ Muster$".  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 11.4 s | 2 taps needed for "^Lena\ Muster$".  |
| ✅ | tasks-note-elsewhere – a note changed on another device while it is open here stays | 29.6 s |  |
| ✅ | lesson-elsewhere – a lesson moved on another device while its times are changed here | 6.4 s |  |
| ✅ | event-finish-elsewhere – an event deleted on another device while its page asks whether to finish it | 4.8 s |  |
| ✅ | forms-elsewhere – an event, an activity and a reminder changed on another device while their window is open | 15.2 s |  |
| ✅ | group-who-has-it – a group's note from before somebody joined: its window counts who has it, a new note is for all | 11.6 s |  |
| ✅ | tasks-done-edited – a task of an earlier lesson: its hint is changed and it is ticked off in one go, both are saved | 8.8 s |  |
| ✅ | tasks-enter – tasks of a coupled student with the keyboard: title, hints, next task | 27.1 s | 2 taps needed for "^Lena\ Muster$".  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 32.8 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 12.0 s | 2 taps needed for "^Lena\ Muster$".  |
| ✅ | booklet-sheet – practice book sheet: QR code of a coupled student, ending asks first | 7.7 s |  |
| ✅ | booklet-questions – practice book: the student's questions on the lesson's card, "Gelesen" takes them away; link copied is said | 19.2 s | 2 taps needed for "^Lena\ Muster$".  |
| ✅ | booklet-devices – practice book sheet: how many devices have the booklet, where it was removed, the last feedback | 10.5 s |  |
| ✅ | plan-tasks – coupled: plan as tasks, then tasks from it with one block kept private | 10.5 s |  |
| ✅ | plan-tasks-edit – coupled: covered blocks into the tasks editor before saving | 4.0 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 4.8 s |  |
| ✅ | piece-new – add a piece for a student | 17.6 s | 2 taps needed for "^Lena\ Muster$".  |
| ✅ | lesson-new – add a lesson from the schedule | 4.9 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 8.0 s |  |
| ✅ | together – two individual lessons of a student kept together | 17.1 s | 2 taps needed for "^Lena\ Muster$".  |
| ✅ | together-new – new lesson for a student who has one: kept together | 14.0 s | 2 taps needed for "combobox:^Wochentag$". 2 taps needed for "^Muster, Lena".  |
| ✅ | reminder-new – add a reminder | 7.1 s |  |
| ✅ | reminders-many – more reminders at once than the screen holds | 8.9 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 12.0 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 34.7 s | 2 taps needed for "^Unterricht$". 2 taps needed for "^Streicherensemble · Di 17:00$". 2 taps needed for "^Lena\ Muster$".  |
| ✅ | loan-return – return sheet music from the student's page | 12.3 s | 2 taps needed for "^Lena\ Muster$".  |
| ✅ | more-pages – birthdays and data pages open | 2.8 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 3.4 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 5.6 s |  |

88 of 88 cases passed.
