# Android test run 110 (e0d2d6f)

- device: Android SDK built for x86_64, Android 13, 1080x2400, 420 dpi
- date on the device: Tue Dec 29 14:20:00 CET 2026

## Qupil's own UI test (inside the app) and its restart half

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 10.5 s |  |
| ✅ | pages – every page opens | 7.4 s |  |
| ✅ | today – today with the running lesson, switching days | 2.5 s |  |
| ✅ | note-save – write and save a note for the running lesson | 6.6 s |  |
| ✅ | note-cancel – cancel a note: nothing saved, no draft | 6.1 s |  |
| ✅ | keyboard-smooth – the keyboard comes in an open editor: the editor makes room smoothly | 15.8 s | No on-screen keyboard came: not measured.  |
| ✅ | note-touch-select – double tap with a finger selects a word, B makes it bold | 9.6 s |  |
| ✅ | student-search – search a student, open and close the student page | 7.7 s |  |
| ✅ | student-new – add a student | 10.1 s |  |

9 of 9 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.5 s |  |
| ✅ | text-tap – finger: a tap places the cursor; a tap on the cursor shows and hides the menu | 11.6 s |  |
| ✅ | text-double-tap – finger: a double tap selects the word at the second touch; B and B again | 6.0 s |  |
| ✅ | text-triple-tap – finger: a triple tap selects the paragraph (without its end); B, B again | 5.4 s |  |
| ✅ | text-long-press – finger: a long press selects the word while the finger is down | 12.8 s |  |
| ✅ | text-handles – finger: the handles make the selection longer at either end | 7.3 s |  |
| ✅ | text-tap-selection – finger: a tap into the selection hides/shows the menu, outside ends it | 12.4 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.5 s |  |
| ✅ | text-menu – finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden | 10.7 s |  |
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 7.2 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 5.6 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 15.5 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 25.8 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 6.3 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.5 s |  |
| ✅ | event-open – open an event and go back | 3.2 s |  |
| ✅ | metronome – start and stop the metronome | 4.0 s |  |
| ✅ | appearance – switch to dark and back to light | 3.8 s |  |
| ✅ | language – switch the language to English and back | 5.1 s |  |
| ✅ | reminders – open the reminders | 3.4 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 6.4 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.5 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 17.8 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 14.5 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 65.6 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 12.3 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 6.8 s |  |
| ✅ | plan-save – plan the next lesson of a student | 11.0 s |  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 11.3 s |  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 8.9 s |  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 8.3 s |  |
| ✅ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 29.4 s |  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 31.9 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 8.0 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 3.5 s |  |
| ✅ | piece-new – add a piece for a student | 15.0 s |  |
| ✅ | lesson-new – add a lesson from the schedule | 3.7 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 6.5 s |  |
| ✅ | together – two individual lessons of a student kept together | 11.6 s |  |
| ✅ | together-new – new lesson for a student who has one: kept together | 9.3 s |  |
| ✅ | reminder-new – add a reminder | 7.3 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 10.2 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 26.6 s |  |
| ✅ | loan-return – return sheet music from the student's page | 9.1 s |  |
| ✅ | more-pages – birthdays and data pages open | 3.3 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 3.0 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 5.3 s |  |

26 of 26 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | restart-draft – after a restart the unsaved note is in the editor again | 24.8 s |  |

1 of 1 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.5 s |  |
| ✅ | reset – reset Qupil on this device, then restore the data from before | 8.6 s |  |
| ✅ | update-hint – changes from a newer Qupil: More asks for an update | 2.3 s |  |

3 of 3 cases passed.


## Start with sample data

- screenshot `shots/01-start-today.png`
- process: `2265`
- top: `topResumedActivity=ActivityRecord{1dbec91 u0 de.qupil.app/.QupilActivity} t13}`

```
14:34:40.170  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.170  2265  2265 W default : (Parent is QQuickPopupItem(0x7bebad133ed0), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.170  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.170  2265  2265 W default : (Parent is ScrollBar_QMLTYPE_42(0x7bec3d0c78d0), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.170  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.170  2265  2265 W default : (Parent is QQuickPopupItem(0x7bebad1360c0), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.170  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.170  2265  2265 W default : (Parent is ScrollBar_QMLTYPE_42(0x7bec3d0cea70), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.170  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.170  2265  2265 W default : (Parent is QQuickPopupItem(0x7bebad135cd0), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.170  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.170  2265  2265 W default : (Parent is ScrollBar_QMLTYPE_42(0x7bec3d0d8130), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.170  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.170  2265  2265 W default : (Parent is QQuickPopupItem(0x7bebad1399c0), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.170  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.170  2265  2265 W default : (Parent is QQuickPopupItem(0x7bebad13a740), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.170  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.170  2265  2265 W default : (Parent is ScrollBar_QMLTYPE_42(0x7bec3d0e0830), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.170  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.170  2265  2265 W default : (Parent is QQuickPopupItem(0x7bebad13a3e0), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.170  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.170  2265  2265 W default : (Parent is ScrollBar_QMLTYPE_42(0x7bec3d0e29f0), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.170  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.170  2265  2265 W default : (Parent is QQuickPopupItem(0x7bebad18ad20), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.170  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.170  2265  2265 W default : (Parent is StackView_QMLTYPE_87(0x7bec3d14ca70), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.171  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.171  2265  2265 W default : (Parent is QQuickPopupItem(0x7bebad186040), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.171  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.171  2265  2265 W default : (Parent is QQuickPopupItem(0x7bebad18b170), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.171  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.171  2265  2265 W default : (Parent is ScrollIndicator_QMLTYPE_51(0x7bec3d152110), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.171  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.171  2265  2265 W default : (Parent is QQuickPopupItem(0x7bebad184a80), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.171  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.171  2265  2265 W default : (Parent is ScrollBar_QMLTYPE_42(0x7bec3d15adb0), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.171  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.171  2265  2265 W default : (Parent is QQuickPopupItem(0x7bebad185cb0), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
14:34:40.171  2265  2265 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:40.171  2265  2265 W default : (Parent is ScrollBar_QMLTYPE_42(0x7bec3d15e830), parent's thread is QThread(0x7beb9d07a170), current thread is QThread(0x7beb9d07f790)
```


## To the background and back (process stays)

- screenshot `shots/02-home-screen.png`
- screenshot `shots/03-back.png`
- process: `2265`
- top: `topResumedActivity=ActivityRecord{1dbec91 u0 de.qupil.app/.QupilActivity} t13}`

```
14:34:42.270  2265  2283 I Qupil   : main: application state 2
14:34:42.277  2265  2265 I Qupil   : activity: focus false
14:34:42.334  2265  2265 I Qupil   : activity: stop
14:34:42.334  2265  2283 I Qupil   : main: application state 0
14:34:47.612  2265  2265 I Qupil   : activity: start
14:34:47.613  2265  2265 I Qupil   : activity: resume, content ready true
14:34:47.693  2265  2265 I Qupil   : activity: focus true
14:34:47.764  2265  2283 I Qupil   : main: application state 4
```


## Android ends Qupil in the background, then back

- process after ending: `` (was 2265)
- screenshot `shots/04-after-process-end.png`
- process: `2445`
- top: `topResumedActivity=ActivityRecord{500afac u0 de.qupil.app/.QupilActivity} t13}`

```
14:35:04.699  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.699  2445  2445 W default : (Parent is ScrollBar_QMLTYPE_36(0x7bec3d0cf130), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.700  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.700  2445  2445 W default : (Parent is QQuickPopupItem(0x7bebad1332a0), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.700  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.700  2445  2445 W default : (Parent is ScrollBar_QMLTYPE_36(0x7bec3d0d7ef0), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.700  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.700  2445  2445 W default : (Parent is QQuickPopupItem(0x7bebad134e00), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.701  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.701  2445  2445 W default : (Parent is QQuickPopupItem(0x7bebad135430), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.701  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.701  2445  2445 W default : (Parent is ScrollBar_QMLTYPE_36(0x7bec3d0dc6f0), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.701  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.701  2445  2445 W default : (Parent is QQuickPopupItem(0x7bebad136bd0), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.701  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.701  2445  2445 W default : (Parent is ScrollBar_QMLTYPE_36(0x7bec3d0e3f50), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.701  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.701  2445  2445 W default : (Parent is QQuickPopupItem(0x7bebad157a50), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.701  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.701  2445  2445 W default : (Parent is StackView_QMLTYPE_109(0x7bec3d100270), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.701  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.701  2445  2445 W default : (Parent is QQuickPopupItem(0x7bebad159190), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.701  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.701  2445  2445 W default : (Parent is QQuickPopupItem(0x7bebad159880), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.702  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.702  2445  2445 W default : (Parent is ScrollIndicator_QMLTYPE_63(0x7bec3d1020d0), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.702  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.702  2445  2445 W default : (Parent is QQuickPopupItem(0x7bebad15ad50), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.702  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.702  2445  2445 W default : (Parent is ScrollBar_QMLTYPE_36(0x7bec3d10b1f0), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.702  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.702  2445  2445 W default : (Parent is QQuickPopupItem(0x7bebad1597f0), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.703  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.703  2445  2445 W default : (Parent is ScrollBar_QMLTYPE_36(0x7bec3d1112b0), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.703  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.703  2445  2445 W default : (Parent is CheckBox_QMLTYPE_142(0x7bec3d184210), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.704  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.704  2445  2445 W default : (Parent is CheckBox_QMLTYPE_142(0x7bec3d172b10), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
14:35:04.704  2445  2445 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.704  2445  2445 W default : (Parent is CheckBox_QMLTYPE_142(0x7bec3d184690), parent's thread is QThread(0x7beb9d083fb0), current thread is QThread(0x7beb9d0d0cb0)
```


## Draft: typing in the note editor, Android ends Qupil, back

- tapped `^OK$` at 910 1579
- tapped `^Notiz$` at 312 1768
- tapped `^Notiz$`, `^Notiz speichern$` is there
- screenshot `shots/05-editor-typing.png`
- screenshot `shots/06-draft-back.png`
- the draft is back in the editor
- process: `2673`
- top: `topResumedActivity=ActivityRecord{8b51456 u0 de.qupil.app/.QupilActivity} t13}`

```
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f3db0), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f7170), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f6870), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f6e10), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f5550), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f63f0), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f5e50), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f7050), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f7a70), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1fa410), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f98d0), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f9450), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1fb610), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1fbbb0), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1fbdf0), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1fbf10), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1fdb30), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is CheckBox_QMLTYPE_127(0x7bec3d1eac90), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.633  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.633  2673  2673 W default : (Parent is CheckBox_QMLTYPE_127(0x7bec3d1d4d90), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.633  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.633  2673  2673 W default : (Parent is CheckBox_QMLTYPE_127(0x7bec3d1c7230), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
```

- screenshot `shots/07-editor-left.png`
- process: `2673`
- top: `topResumedActivity=ActivityRecord{cc94cb4 u0 com.android.fakesystemapp/.launcher.EmptyHomeActivity} t14}`

```
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f6e10), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f5550), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f63f0), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f5e50), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f7050), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f7a70), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1fa410), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f98d0), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1f9450), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1fb610), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1fbbb0), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1fbdf0), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1fbf10), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is AbstractButton_QMLTYPE_12_QML_74(0x7bec3d1fdb30), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.632  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.632  2673  2673 W default : (Parent is CheckBox_QMLTYPE_127(0x7bec3d1eac90), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.633  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.633  2673  2673 W default : (Parent is CheckBox_QMLTYPE_127(0x7bec3d1d4d90), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:41.633  2673  2673 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:41.633  2673  2673 W default : (Parent is CheckBox_QMLTYPE_127(0x7bec3d1c7230), parent's thread is QThread(0x7beb9d07a250), current thread is QThread(0x7beb9d0e2310)
14:35:45.909  2673  2691 I Qupil   : main: application state 2
14:35:45.957  2673  2673 I Qupil   : activity: focus false
14:35:45.959  2673  2691 I default : Draft note: kept, 297 characters
14:35:45.997  2673  2673 I Qupil   : activity: stop
14:35:45.998  2673  2691 I Qupil   : main: application state 0
14:35:46.001  2673  2691 I default : Draft note: kept, 297 characters
```


## Dark mode switched on while Qupil runs

- screenshot `shots/08-dark-runtime.png`
- screenshot `shots/09-dark-back.png`
- process: `2673`
- top: `topResumedActivity=ActivityRecord{8b51456 u0 de.qupil.app/.QupilActivity} t13}`

```
14:36:01.644  2673  2673 I Qupil   : activity: start
14:36:01.645  2673  2673 I Qupil   : activity: resume, content ready true
14:36:01.665  2673  2673 I Qupil   : activity: focus true
14:36:01.696  2673  2694 W default : makeCurrent(): no EGLSurface, likely Surface destroyed by Android.
14:36:01.696  2673  2694 W default : QRhiGles2: Failed to make context current. Expect bad things to happen.
14:36:01.696  2673  2694 W default : Failed to start frame
14:36:01.696  2673  2691 I Qupil   : main: application state 4
```


## Fresh start in dark mode

- screenshot `shots/10-dark-start.png`
- screenshot `shots/11-light-again.png`
- process: `2881`
- top: `topResumedActivity=ActivityRecord{755145d u0 de.qupil.app/.QupilActivity} t15}`

```
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1f5af0), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1f4fb0), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1f6ab0), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1f5c10), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1f51f0), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1f6090), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1f74d0), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1f9e70), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1fb4f0), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1f97b0), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1f9210), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1fabf0), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1fba90), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1fb190), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1f90f0), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1ff870), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is AbstractButton_QMLTYPE_8_QML_26(0x7bec3d1fcb70), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is CheckBox_QMLTYPE_101(0x7bec3d1df890), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is CheckBox_QMLTYPE_101(0x7bec3d1cea90), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
14:36:14.704  2881  2881 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:14.704  2881  2881 W default : (Parent is CheckBox_QMLTYPE_101(0x7bec3d20f8f0), parent's thread is QThread(0x7beb9d0845d0), current thread is QThread(0x7beb9d0e3230)
```


## Landscape

- screenshot `shots/12-landscape.png`
- screenshot `shots/13-portrait-again.png`
- process: `2881`
- top: `topResumedActivity=ActivityRecord{755145d u0 de.qupil.app/.QupilActivity} t15}`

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
- process: `3360`
- top: `topResumedActivity=ActivityRecord{88187c0 u0 de.qupil.app/.QupilActivity} t17}`

```
14:37:29.289  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.289  3360  3360 W default : (Parent is ScrollBar_QMLTYPE_20(0x7bec3d0cd870), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.289  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.289  3360  3360 W default : (Parent is QQuickPopupItem(0x7bebad132eb0), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.289  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.289  3360  3360 W default : (Parent is ScrollBar_QMLTYPE_20(0x7bec3d0d6bd0), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.289  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.289  3360  3360 W default : (Parent is QQuickPopupItem(0x7bebad133d50), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.289  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.289  3360  3360 W default : (Parent is QQuickPopupItem(0x7bebad134c20), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.289  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.289  3360  3360 W default : (Parent is ScrollBar_QMLTYPE_20(0x7bec3d0da410), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.289  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.289  3360  3360 W default : (Parent is QQuickPopupItem(0x7bebad136b70), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.289  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.289  3360  3360 W default : (Parent is ScrollBar_QMLTYPE_20(0x7bec3d0e30b0), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.289  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.289  3360  3360 W default : (Parent is QQuickPopupItem(0x7bebad157120), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.289  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.289  3360  3360 W default : (Parent is StackView_QMLTYPE_112(0x7bec3d103090), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.289  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.289  3360  3360 W default : (Parent is QQuickPopupItem(0x7bebad159550), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.290  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.290  3360  3360 W default : (Parent is QQuickPopupItem(0x7bebad159340), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.290  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.290  3360  3360 W default : (Parent is ScrollIndicator_QMLTYPE_99(0x7bec3d100390), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.290  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.290  3360  3360 W default : (Parent is QQuickPopupItem(0x7bebad15b410), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.290  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.290  3360  3360 W default : (Parent is ScrollBar_QMLTYPE_20(0x7bec3d10da70), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.290  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.290  3360  3360 W default : (Parent is QQuickPopupItem(0x7bebad1591f0), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.290  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.290  3360  3360 W default : (Parent is ScrollBar_QMLTYPE_20(0x7bec3d111070), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.290  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.290  3360  3360 W default : (Parent is CheckBox_QMLTYPE_164(0x7bec3d153790), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.290  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.290  3360  3360 W default : (Parent is CheckBox_QMLTYPE_164(0x7bec3d084f70), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
14:37:29.290  3360  3360 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:29.290  3360  3360 W default : (Parent is CheckBox_QMLTYPE_164(0x7bec3d183d90), parent's thread is QThread(0x7beb9d084550), current thread is QThread(0x7beb9d0d2510)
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
- double tap: 174 ms for both;double tap: 175 ms for both;double tap: 180 ms for both;
- process: `3626`
- top: `topResumedActivity=ActivityRecord{499ad9c u0 de.qupil.app/.QupilActivity} t18}`

```
14:39:10.049  3626  3644 I default : select: sel 115 115 
14:39:10.049  3626  3644 I default : select: cursor 115
14:39:10.250  3626  3644 I default : select: sel 111 121 Mittelteil
14:39:10.251  3626  3644 I default : select: cursor 121
14:39:10.254  3626  3644 I default : select: menu Ausschneiden, Kopieren, Einsetzen, Alles auswählen
14:39:10.255  3626  3644 I default : select: button Ausschneiden 69.1 193.0
14:39:10.256  3626  3644 I default : select: button Kopieren 175.2 193.0
14:39:10.257  3626  3644 I default : select: button Einsetzen 266.8 193.0
14:39:10.259  3626  3644 I default : select: handle start 288.2 232.0
14:39:10.259  3626  3644 I default : select: handle end 351.7 266.0
14:39:11.260  3626  3644 I default : select: menu 
14:39:11.266  3626  3644 I default : select: markup **Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: Bogeneinteilung im ==Mittelteil==
14:39:14.849  3626  3644 I default : select: sel 121 121 
14:39:14.858  3626  3644 I default : select: handle start -
14:39:14.858  3626  3644 I default : select: handle end -
14:39:17.455  3626  3644 I default : select: sel 40 45 Etüde
14:39:17.455  3626  3644 I default : select: cursor 45
14:39:17.463  3626  3644 I default : select: menu Ausschneiden, Kopieren, Einsetzen, Alles auswählen
14:39:17.465  3626  3644 I default : select: button Ausschneiden 69.1 161.0
14:39:17.466  3626  3644 I default : select: button Kopieren 175.2 161.0
14:39:17.467  3626  3644 I default : select: button Einsetzen 266.8 161.0
14:39:17.469  3626  3644 I default : select: handle start 38.0 200.0
14:39:17.470  3626  3644 I default : select: handle end 80.5 234.0
14:39:19.066  3626  3644 I default : select: menu 
14:39:22.450  3626  3644 I default : select: sel 121 121 
14:39:22.450  3626  3644 I default : select: cursor 121
14:39:22.456  3626  3644 I default : select: handle start -
14:39:22.457  3626  3644 I default : select: handle end -
14:39:23.653  3626  3644 I default : select: menu Auswählen, Einsetzen, Alles auswählen
14:39:23.656  3626  3644 I default : select: button Einsetzen 221.1 207.0
14:39:23.657  3626  3644 I default : select: button Auswählen 122.8 207.0
14:39:29.247  3626  3644 I default : select: word Mittelteil 38.0 259.0 102.5 279.0
14:39:29.250  3626  3644 I default : select: sel 126 126 
14:39:29.250  3626  3644 I default : select: cursor 126
14:39:29.253  3626  3644 I default : select: menu 
14:39:29.257  3626  3644 I default : select: markup **Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: Bogeneinteilung im ==Mittelteil==Etüde
14:39:33.894  3626  3644 I default : select: sel 107 107 
14:39:33.894  3626  3644 I default : select: cursor 107
14:39:37.449  3626  3644 I default : select: sel 122 122 
14:39:37.449  3626  3644 I default : select: cursor 122
```


## Crashes and hangs during the whole run

- none

Result: all steps ran
