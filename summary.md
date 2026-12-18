# Android test run 106 (0e4ae7b)

- device: Android SDK built for x86_64, Android 13, 1080x2400, 420 dpi
- date on the device: Tue Dec 15 14:20:00 CET 2026

## Qupil's own UI test (inside the app) and its restart half

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 10.5 s |  |
| ✅ | pages – every page opens | 7.3 s |  |
| ✅ | today – today with the running lesson, switching days | 2.5 s |  |
| ✅ | note-save – write and save a note for the running lesson | 6.5 s |  |
| ✅ | note-cancel – cancel a note: nothing saved, no draft | 6.1 s |  |
| ✅ | keyboard-smooth – the keyboard comes in an open editor: the editor makes room smoothly | 15.7 s | No on-screen keyboard came: not measured.  |
| ✅ | note-touch-select – double tap with a finger selects a word, B makes it bold | 9.6 s |  |
| ✅ | student-search – search a student, open and close the student page | 7.7 s |  |
| ✅ | student-new – add a student | 10.0 s |  |

9 of 9 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.6 s |  |
| ✅ | text-tap – finger: a tap places the cursor; a tap on the cursor shows and hides the menu | 11.5 s |  |
| ✅ | text-double-tap – finger: a double tap selects the word at the second touch; B and B again | 6.0 s |  |
| ✅ | text-triple-tap – finger: a triple tap selects the paragraph (without its end); B, B again | 5.4 s |  |
| ✅ | text-long-press – finger: a long press selects the word while the finger is down | 12.8 s |  |
| ✅ | text-handles – finger: the handles make the selection longer at either end | 7.2 s |  |
| ✅ | text-tap-selection – finger: a tap into the selection hides/shows the menu, outside ends it | 12.3 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.6 s |  |
| ✅ | text-menu – finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden | 10.6 s |  |
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 7.1 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 5.5 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 15.2 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 25.4 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 6.3 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.6 s |  |
| ✅ | event-open – open an event and go back | 3.3 s |  |
| ✅ | metronome – start and stop the metronome | 3.9 s |  |
| ✅ | appearance – switch to dark and back to light | 3.8 s |  |
| ✅ | language – switch the language to English and back | 5.1 s |  |
| ✅ | reminders – open the reminders | 3.5 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 6.2 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.6 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 17.7 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 14.4 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 65.4 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 12.3 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 6.8 s |  |
| ✅ | plan-save – plan the next lesson of a student | 10.8 s |  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 11.3 s |  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 8.8 s |  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 8.3 s |  |
| ✅ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 29.2 s |  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 31.8 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 7.9 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 3.4 s |  |
| ✅ | piece-new – add a piece for a student | 14.8 s |  |
| ✅ | lesson-new – add a lesson from the schedule | 3.7 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 6.5 s |  |
| ✅ | together – two individual lessons of a student kept together | 11.4 s |  |
| ✅ | together-new – new lesson for a student who has one: kept together | 9.2 s |  |
| ✅ | reminder-new – add a reminder | 7.2 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 10.1 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 26.4 s |  |
| ✅ | loan-return – return sheet music from the student's page | 8.9 s |  |
| ✅ | more-pages – birthdays and data pages open | 3.3 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 3.0 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 5.2 s |  |

26 of 26 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | restart-draft – after a restart the unsaved note is in the editor again | 21.6 s |  |

1 of 1 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.6 s |  |
| ✅ | reset – reset Qupil on this device, then restore the data from before | 8.6 s |  |
| ✅ | update-hint – changes from a newer Qupil: More asks for an update | 2.3 s |  |

3 of 3 cases passed.


## Start with sample data

- screenshot `shots/01-start-today.png`
- process: `2256`
- top: `topResumedActivity=ActivityRecord{e72a10e u0 de.qupil.app/.QupilActivity} t13}`

```
14:34:25.045  2256  2274 I Qupil   : main: event loop
14:34:25.125  2256  2274 I Qupil   : main: sample data loaded
14:34:25.195  2256  2274 I Qupil   : main: first frame
14:34:25.195  2256  2274 I Qupil   : activity: content ready
14:34:25.225  2256  2256 I Qupil   : activity: focus true
14:34:25.428  2256  2274 I Qupil   : main: application state 4
14:34:30.702  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.702  2256  2256 W default : (Parent is QQuickPopupItem(0x7fcdb28d9380), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is ProgressBar_QMLTYPE_197(0x7fce4285b0b0), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is QQuickPopupItem(0x7fcdb28d9290), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is QQuickPopupItem(0x7fcdb28da370), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is QQuickPopupItem(0x7fcdb28dc1d0), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is QQuickPopupItem(0x7fcdb28dd2b0), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is QQuickPopupItem(0x7fcdb28df350), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is QQuickPopupItem(0x7fcdb28e0be0), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is QQuickPopupItem(0x7fcdb28e17e0), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is QQuickPopupItem(0x7fcdb2928a30), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is StackView_QMLTYPE_189(0x7fce428dacd0), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is QQuickPopupItem(0x7fcdb2921f20), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is QQuickPopupItem(0x7fcdb291d090), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is ScrollIndicator_QMLTYPE_52(0x7fce428da070), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is QQuickPopupItem(0x7fcdb2920960), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is ScrollBar_QMLTYPE_9(0x7fce428e85f0), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
14:34:30.703  2256  2256 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.703  2256  2256 W default : (Parent is QQuickPopupItem(0x7fcdb2921e60), parent's thread is QThread(0x7fcda281e7b0), current thread is QThread(0x7fcda2819290)
```


## To the background and back (process stays)

- screenshot `shots/02-home-screen.png`
- screenshot `shots/03-back.png`
- process: `2256`
- top: `topResumedActivity=ActivityRecord{e72a10e u0 de.qupil.app/.QupilActivity} t13}`

```
14:34:32.748  2256  2274 I Qupil   : main: application state 2
14:34:32.753  2256  2256 I Qupil   : activity: focus false
14:34:32.843  2256  2256 I Qupil   : activity: stop
14:34:32.843  2256  2274 I Qupil   : main: application state 0
14:34:38.057  2256  2256 I Qupil   : activity: start
14:34:38.057  2256  2256 I Qupil   : activity: resume, content ready true
14:34:38.095  2256  2256 I Qupil   : activity: focus true
14:34:38.180  2256  2274 I Qupil   : main: application state 4
```


## Android ends Qupil in the background, then back

- process after ending: `` (was 2256)
- screenshot `shots/04-after-process-end.png`
- process: `2435`
- top: `topResumedActivity=ActivityRecord{7159fa2 u0 de.qupil.app/.QupilActivity} t13}`

```
14:34:55.013  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.013  2435  2435 W default : (Parent is QQuickPopupItem(0x7fcdb28d2cc0), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.013  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.013  2435  2435 W default : (Parent is ProgressBar_QMLTYPE_150(0x7fce428596d0), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is QQuickPopupItem(0x7fcdb28d32f0), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is QQuickPopupItem(0x7fcdb28d4850), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is QQuickPopupItem(0x7fcdb28d6bc0), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is QQuickPopupItem(0x7fcdb28d7a60), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is QQuickPopupItem(0x7fcdb28d96b0), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is QQuickPopupItem(0x7fcdb28daca0), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is QQuickPopupItem(0x7fcdb28dbd20), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is QQuickPopupItem(0x7fcdb28f5640), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is StackView_QMLTYPE_25(0x7fce4288e050), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is QQuickPopupItem(0x7fcdb28f8220), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is QQuickPopupItem(0x7fcdb28f80d0), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is ScrollIndicator_QMLTYPE_69(0x7fce428922b0), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is QQuickPopupItem(0x7fcdb28f9ed0), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is ScrollBar_QMLTYPE_17(0x7fce4289a890), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is QQuickPopupItem(0x7fcdb28f7e60), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is CheckBox_QMLTYPE_119(0x7fce428e4810), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is CheckBox_QMLTYPE_119(0x7fce42910df0), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
14:34:55.014  2435  2435 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:55.014  2435  2435 W default : (Parent is CheckBox_QMLTYPE_119(0x7fce42916250), parent's thread is QThread(0x7fcda281df30), current thread is QThread(0x7fcda2869330)
```


## Draft: typing in the note editor, Android ends Qupil, back

- tapped `^OK$` at 910 1579
- tapped `^Notiz$` at 312 1768
- tapped `^Notiz$`, `^Notiz speichern$` is there
- screenshot `shots/05-editor-typing.png`
- screenshot `shots/06-draft-back.png`
- the draft is back in the editor
- process: `2660`
- top: `topResumedActivity=ActivityRecord{8e6809c u0 de.qupil.app/.QupilActivity} t13}`

```
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce4295fd50), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce4295e370), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce4295f330), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce4295e490), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce4295ff90), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce429624b0), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42963b30), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42963590), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42963d70), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42964e50), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42962390), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42962ed0), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce429636b0), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42965630), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42967a30), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce429680f0), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42967b50), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is CheckBox_QMLTYPE_167(0x7fce4296acd0), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.766  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.766  2660  2660 W default : (Parent is CheckBox_QMLTYPE_167(0x7fce42939170), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.766  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.766  2660  2660 W default : (Parent is CheckBox_QMLTYPE_167(0x7fce429795b0), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
```

- screenshot `shots/07-editor-left.png`
- process: `2660`
- top: `topResumedActivity=ActivityRecord{89e90ea u0 com.android.fakesystemapp/.launcher.EmptyHomeActivity} t14}`

```
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce4295e490), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce4295ff90), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce429624b0), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42963b30), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42963590), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42963d70), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42964e50), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42962390), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42962ed0), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce429636b0), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42965630), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42967a30), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce429680f0), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is AbstractButton_QMLTYPE_8_QML_36(0x7fce42967b50), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.765  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.765  2660  2660 W default : (Parent is CheckBox_QMLTYPE_167(0x7fce4296acd0), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.766  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.766  2660  2660 W default : (Parent is CheckBox_QMLTYPE_167(0x7fce42939170), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:31.766  2660  2660 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:31.766  2660  2660 W default : (Parent is CheckBox_QMLTYPE_167(0x7fce429795b0), parent's thread is QThread(0x7fcda281e350), current thread is QThread(0x7fcda2819710)
14:35:35.980  2660  2679 I Qupil   : main: application state 2
14:35:36.035  2660  2660 I Qupil   : activity: focus false
14:35:36.040  2660  2679 I default : Draft note: kept, 230 characters
14:35:36.076  2660  2660 I Qupil   : activity: stop
14:35:36.077  2660  2679 I Qupil   : main: application state 0
14:35:36.079  2660  2679 I default : Draft note: kept, 230 characters
```


## Dark mode switched on while Qupil runs

- screenshot `shots/08-dark-runtime.png`
- screenshot `shots/09-dark-back.png`
- process: `2660`
- top: `topResumedActivity=ActivityRecord{8e6809c u0 de.qupil.app/.QupilActivity} t13}`

```
14:35:51.665  2660  2660 I Qupil   : activity: start
14:35:51.666  2660  2660 I Qupil   : activity: resume, content ready true
14:35:51.689  2660  2660 I Qupil   : activity: focus true
14:35:51.704  2660  2683 W default : makeCurrent(): no EGLSurface, likely Surface destroyed by Android.
14:35:51.705  2660  2683 W default : QRhiGles2: Failed to make context current. Expect bad things to happen.
14:35:51.705  2660  2683 W default : Failed to start frame
14:35:51.705  2660  2679 I Qupil   : main: application state 4
```


## Fresh start in dark mode

- screenshot `shots/10-dark-start.png`
- screenshot `shots/11-light-again.png`
- process: `2868`
- top: `topResumedActivity=ActivityRecord{817455 u0 de.qupil.app/.QupilActivity} t15}`

```
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce4295e910), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce4295ec70), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce42960530), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce42961070), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce429600b0), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce4295e6d0), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce429624b0), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce42962930), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce42963fb0), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce42962150), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce42964430), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce429640d0), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce429626f0), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce42962a50), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce42967eb0), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce42966710), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is AbstractButton_QMLTYPE_14_QML_30(0x7fce42966cb0), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is CheckBox_QMLTYPE_6(0x7fce42940310), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is CheckBox_QMLTYPE_6(0x7fce42979910), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
14:36:04.573  2868  2868 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:04.573  2868  2868 W default : (Parent is CheckBox_QMLTYPE_6(0x7fce4297a330), parent's thread is QThread(0x7fcda281e730), current thread is QThread(0x7fcda2867dd0)
```


## Landscape

- screenshot `shots/12-landscape.png`
- screenshot `shots/13-portrait-again.png`
- process: `2868`
- top: `topResumedActivity=ActivityRecord{817455 u0 de.qupil.app/.QupilActivity} t15}`

```
```


## Light chosen in Qupil (not the system's), then a new start

- tapped `^OK$` at 910 1579
- tapped `^Mehr$` at 962 2258
- tapped `^Mehr$` at 962 2258
- tapped `^Mehr$`, `^Einstellungen$` is there
- tapped `^Einstellungen$` at 968 290
- tapped `^Einstellungen$`, `^Darstellung` is there
- tapped `^Darstellung` at 539 975
- tapped `^Darstellung`, `^Hell$` is there
- tapped `^Hell$` at 552 700
- screenshot `shots/14-light-chosen.png`
- Qupil starts with its own light mode
- screenshot `shots/15-light-start.png`
- process: `3346`
- top: `topResumedActivity=ActivityRecord{7e3e32c u0 de.qupil.app/.QupilActivity} t17}`

```
14:37:18.609  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.609  3346  3346 W default : (Parent is QQuickPopupItem(0x7fcdb28d2fc0), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.609  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.609  3346  3346 W default : (Parent is ProgressBar_QMLTYPE_229(0x7fce42858830), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.609  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.609  3346  3346 W default : (Parent is QQuickPopupItem(0x7fcdb28d2ea0), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.610  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.610  3346  3346 W default : (Parent is QQuickPopupItem(0x7fcdb28d4880), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.610  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.610  3346  3346 W default : (Parent is QQuickPopupItem(0x7fcdb28d6d10), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.610  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.610  3346  3346 W default : (Parent is QQuickPopupItem(0x7fcdb28d7f40), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.610  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.610  3346  3346 W default : (Parent is QQuickPopupItem(0x7fcdb28d9a40), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.610  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.610  3346  3346 W default : (Parent is QQuickPopupItem(0x7fcdb28dac70), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.610  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.610  3346  3346 W default : (Parent is QQuickPopupItem(0x7fcdb28dc0b0), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.610  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.610  3346  3346 W default : (Parent is QQuickPopupItem(0x7fcdb28f5610), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.610  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.610  3346  3346 W default : (Parent is StackView_QMLTYPE_117(0x7fce428909f0), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.610  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.610  3346  3346 W default : (Parent is QQuickPopupItem(0x7fcdb28f7e90), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.610  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.610  3346  3346 W default : (Parent is QQuickPopupItem(0x7fcdb28f73b0), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.610  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.610  3346  3346 W default : (Parent is ScrollIndicator_QMLTYPE_58(0x7fce428924f0), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.610  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.610  3346  3346 W default : (Parent is QQuickPopupItem(0x7fcdb28f9f30), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.611  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.611  3346  3346 W default : (Parent is ScrollBar_QMLTYPE_15(0x7fce4289a770), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.611  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.611  3346  3346 W default : (Parent is QQuickPopupItem(0x7fcdb28f7410), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.611  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.611  3346  3346 W default : (Parent is CheckBox_QMLTYPE_65(0x7fce428e4030), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.611  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.611  3346  3346 W default : (Parent is CheckBox_QMLTYPE_65(0x7fce428ffed0), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
14:37:18.611  3346  3346 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:18.611  3346  3346 W default : (Parent is CheckBox_QMLTYPE_65(0x7fce42916250), parent's thread is QThread(0x7fcda281e310), current thread is QThread(0x7fcda2869290)
```

- tapped `^OK$` at 910 1579
- tapped `^Mehr$` at 962 2258
- tapped `^Mehr$`, `^Einstellungen$` is there
- tapped `^Einstellungen$` at 968 290
- tapped `^Einstellungen$`, `^Darstellung` is there
- tapped `^Darstellung` at 539 975
- tapped `^Darstellung`, `^System$` is there
- tapped `^System$` at 280 700

## Selecting words by touch in the note editor


### Selecting text by touch (note editor)

- window offset: 0, 128 ("Fett" at 110 2112 on the screen, Qupil logged 110 1984)
- screenshot `shots/16-select-start.png`
- screenshot `shots/17-select-1-double-tap.png`
- screenshot `shots/18-select-3-bold.png`
- screenshot `shots/19-select-5-long-press.png`
- screenshot `shots/20-select-8-word.png`
- screenshot `shots/21-select-9-phrase.png`
- screenshot `shots/22-select-13-colour.png`
- screenshot `shots/23-select-17-paste-menu.png`
- screenshot `shots/24-select-18-pasted.png`
- screenshot `shots/25-select-19-wipe.png`
| | Scenario | Expected | Got |
|---|---|---|---|
| ✅ | 0 first long press of the tool | `Bogeneinteilung` | `Bogeneinteilung` |
| ✅ | 1 double tap on a word, line 1 | `Tonleitern` | `Tonleitern` |
| ✅ | 2 menu after the double tap | `Ausschneiden, Kopieren, Alles auswählen` | `Ausschneiden, Kopieren, Einsetzen, Alles auswählen` |
| ✅ | 2 menu after the double tap: no system menu | `` | `` |
| ✅ | 3 "B" with the first tap | `\*\*Tonleitern\*\*` | `**Tonleitern** G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogenei` |
| ✅ | 4 a tap behind the text ends the selection | `` | `` |
| ✅ | 4 menu closed | `` | `` |
| ✅ | 4 menu closed: no system menu | `` | `` |
| ✅ | 4 the text itself unchanged | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im Mittelteil` | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im Mittelteil` |
| ✅ | 5 long press on a word, line 2 | `Metronom` | `Metronom` |
| ✅ | 6 menu after the long press | `Ausschneiden, Kopieren, Alles auswählen` | `Ausschneiden, Kopieren, Einsetzen, Alles auswählen` |
| ✅ | 6 menu after the long press: no system menu | `` | `` |
| ✅ | 7 "I" on it | `\*Metronom\*` | `**Tonleitern** G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: Bogen` |
| ✅ | 8 double tap on "G-Dur" | `G-Dur` | `G-Dur` |
| ✅ | 9 end handle dragged to "D-Dur" | `G-Dur und D-Dur` | `G-Dur und D-Dur` |
| ✅ | 10 menu again after the handle | `Ausschneiden, Kopieren, Alles auswählen` | `Ausschneiden, Kopieren, Einsetzen, Alles auswählen` |
| ✅ | 10 menu again after the handle: no system menu | `` | `` |
| ✅ | 11 "U" on the phrase | `\+\+G-Dur und D-Dur\+\+` | `**Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: B` |
| ✅ | 12 double tap on a word, line 3 | `Mittelteil` | `Mittelteil` |
| ✅ | 13 colour on it | `==Mittelteil==` | `**Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: B` |
| ✅ | 13 the text itself unchanged | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im Mittelteil` | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im Mittelteil` |
| ✅ | 15 long press on "Etüde" | `Etüde` | `Etüde` |
| ✅ | 16 "Kopieren" closes the menu | `` | `` |
| ✅ | 16 "Kopieren" closes the menu: no system menu | `` | `` |
| ✅ | 17 a tap on the cursor: menu | `Auswählen, Einsetzen, Alles auswählen` | `Auswählen, Einsetzen, Alles auswählen` |
| ✅ | 17 a tap on the cursor: menu: no system menu | `` | `` |
| ✅ | 18 "Einsetzen" puts it at the end | `Etüde(==)?$` | `**Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: B` |
| ✅ | 18 the text: what was pasted at the end, nothing else changed | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im MittelteilEtüde` | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im MittelteilEtüde` |
| ✅ | 19 a quick wipe over the text selects nothing | `` | `` |
| ✅ | 19 the text after the wipe unchanged | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im MittelteilEtüde` | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im MittelteilEtüde` |

30 of 30 touch checks as expected.

Markup at the end: `**Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: Bogeneinteilung im ==Mittelteil==Etüde`
- double tap: 171 ms for both;double tap: 181 ms for both;
- process: `3613`
- top: `topResumedActivity=ActivityRecord{9b2b686 u0 de.qupil.app/.QupilActivity} t18}`

```
14:38:58.763  3613  3632 I default : select: sel 115 115 
14:38:58.763  3613  3632 I default : select: cursor 115
14:38:58.963  3613  3632 I default : select: sel 111 121 Mittelteil
14:38:58.963  3613  3632 I default : select: cursor 121
14:38:58.967  3613  3632 I default : select: menu Ausschneiden, Kopieren, Einsetzen, Alles auswählen
14:38:58.968  3613  3632 I default : select: button Ausschneiden 69.1 193.0
14:38:58.969  3613  3632 I default : select: button Kopieren 175.2 193.0
14:38:58.970  3613  3632 I default : select: button Einsetzen 266.8 193.0
14:38:58.971  3613  3632 I default : select: handle start 288.2 232.0
14:38:58.972  3613  3632 I default : select: handle end 351.7 266.0
14:38:59.965  3613  3632 I default : select: menu 
14:38:59.968  3613  3632 I default : select: markup **Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: Bogeneinteilung im ==Mittelteil==
14:39:03.364  3613  3632 I default : select: sel 121 121 
14:39:03.372  3613  3632 I default : select: handle start -
14:39:03.373  3613  3632 I default : select: handle end -
14:39:06.195  3613  3632 I default : select: sel 40 45 Etüde
14:39:06.195  3613  3632 I default : select: cursor 45
14:39:06.199  3613  3632 I default : select: menu Ausschneiden, Kopieren, Einsetzen, Alles auswählen
14:39:06.200  3613  3632 I default : select: button Ausschneiden 69.1 161.0
14:39:06.201  3613  3632 I default : select: button Kopieren 175.2 161.0
14:39:06.202  3613  3632 I default : select: button Einsetzen 266.8 161.0
14:39:06.204  3613  3632 I default : select: handle start 38.0 200.0
14:39:06.206  3613  3632 I default : select: handle end 80.5 234.0
14:39:07.766  3613  3632 I default : select: menu 
14:39:10.963  3613  3632 I default : select: sel 121 121 
14:39:10.963  3613  3632 I default : select: cursor 121
14:39:10.968  3613  3632 I default : select: handle start -
14:39:10.969  3613  3632 I default : select: handle end -
14:39:12.169  3613  3632 I default : select: menu Auswählen, Einsetzen, Alles auswählen
14:39:12.173  3613  3632 I default : select: button Einsetzen 221.1 207.0
14:39:12.174  3613  3632 I default : select: button Auswählen 122.8 207.0
14:39:17.761  3613  3632 I default : select: word Mittelteil 38.0 259.0 102.5 279.0
14:39:17.764  3613  3632 I default : select: sel 126 126 
14:39:17.764  3613  3632 I default : select: cursor 126
14:39:17.769  3613  3632 I default : select: menu 
14:39:17.774  3613  3632 I default : select: markup **Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: Bogeneinteilung im ==Mittelteil==Etüde
14:39:22.376  3613  3632 I default : select: sel 107 107 
14:39:22.377  3613  3632 I default : select: cursor 107
14:39:25.762  3613  3632 I default : select: sel 122 122 
14:39:25.762  3613  3632 I default : select: cursor 122
```


## Crashes and hangs during the whole run

- none

Result: all steps ran
