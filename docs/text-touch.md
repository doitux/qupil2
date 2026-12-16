# Editing text with a finger (TextTouch)

One set of rules on Android phones and tablets and with a mouse, in every text Qupil
lets the user edit or select (on iPhone and iPad see "iOS: the system's selection for
now" below): the note and plan editor, the tasks editor (a task's
title and its hints), `InputField` (one line and several), the archive entry and the
licence text. `qml/components/TextTouch.qml` implements them; a field uses it like this:

```qml
TextArea {
    id: notes
    inputMethodHints: Qt.ImhNoTextHandles
    TextTouch { target: notes }
}
```

## The rules

| Gesture | Result |
|---|---|
| Tap into a field without focus | focus, cursor there, keyboard; no menu |
| Tap somewhere else in the text | cursor there; selection and menu go |
| Tap on the cursor | menu on/off: Auswählen · Einsetzen · Alles auswählen |
| Double tap on a word | the word, at once on the second touch; handles; menu: Ausschneiden · Kopieren · Einsetzen · Alles auswählen |
| Triple tap | the paragraph (without its line end); menu |
| Long press (0.45 s) on a word | the word while the finger is still down; it stays when the finger lifts; menu |
| Long press beside the text | cursor there, menu |
| Drag a handle | the selection grows or shrinks; the menu hides while dragging and comes back |
| Tap into the selection | menu on/off |
| Wipe | scrolls (the Flickable takes the touch over), never selects |
| Typing | the menu goes |
| Wipe sideways in a one-line field | moves a text longer than the field; the cursor stays (also on iOS) |

- Word boundaries are the same everywhere (`TextTouch.wordRange`,
  `TextFormatting::wordAt` in C++): letters, digits, hyphens and apostrophes belong to the
  word ("G-Dur", "Bach’s"); punctuation around it does not.
- Qt 6.8's `TextInput.positionToRectangle` leaves out the field's `leftPadding` and
  `topPadding` (a `TextEdit`'s has them in). `TextTouch.rectangleAt()` adds them for
  one-line fields, so handles, the menu and the word under the finger sit on the text.
  `text-double-tap` and `tasks-text-touch` check that both handles lie exactly on the
  word's start and end; a handle beside the text by the padding fails the run.
- The menu is Qupil's own (German labels in a German Qupil), above the selection, below
  it when there is no room; never over the format bar (that is at the bottom of the
  sheet). It is a plain item in the window or the sheet, not a Popup: a popup above a
  modal sheet took the next touch on the text away.
- "Einsetzen" is in the menu wherever text can be written, also with an empty clipboard
  (then it does nothing). **Never bind to a field's `canPaste`:** in Qt 6.8 its first read
  reads the clipboard's text, and iOS then asks "Qupil would like to paste from …"
  (Android shows "… pasted from your clipboard"). Qupil reads the clipboard only when the
  user taps "Einsetzen".
- `qml/components/LineScroll.qml` (part of TextTouch; the task title uses it too): a
  sideways wipe in a one-line field moves the text letter by letter (`ensureVisible`).
  A finger that rests longer than 0.4 s does not wipe (long press, iOS magnifier).
  Without focus the cursor sits at position 0, so the field shows the start of its text.
- A mouse or trackpad works as usual (drag selects); its double and triple click take the
  same word and paragraph as a finger.
- Typing, autocorrection and dictation stay with the system.

## The system's own selection is off (Android)

Otherwise three systems answer the same touches and the last one wins ("sometimes
this, sometimes that"):

- Android: `QT_QPA_NO_TEXT_HANDLES=1` at the start (`main.cpp`) – Qt's long press checks
  only this variable, not the hint (`QAndroidInputContext::longPress`); the fields also
  set `Qt.ImhNoTextHandles`.

## iOS: the system's selection for now

`TextTouch.active` is false on iOS (since 11.11.2026, commit `8b1de39`), and the fields
leave `Qt.ImhNoTextHandles` out there: iOS keeps its magnifier, handles and edit menu.
Reason: when Qupil moved the cursor or the selection itself, the iOS keyboard replaced
words ("Tonleitern" became the word at the old cursor position, a pasted word came
twice). The suspicion is that Qt tells UIKit about the change too late. TextTouch comes
back on iOS only with the cause found and the text-integrity check of
`select-scenarios.sh` green in several runs. `LineScroll` (sideways wipe) is on there.

## Formatting a selection (TextFormatting)

`src/app/TextFormatting.cpp`: "bold" means every character of the selection is bold
(paragraph separators left out); without a selection the format where the cursor types.
B, I, U and colour switch the whole selection (or the word at the cursor) on, or off when
all of it has it. A selection that ends at the start of the next paragraph (a double click
at a paragraph start used to do that) is read correctly.

## Tests

- **Unit** (`tests/tst_notes.cpp`): word boundaries, a paragraph selection, mixed formats,
  no selection.
- **In the app, desktop and Android** (`UiTest::addTextTouchCases`, cases `text-*`; on iOS
  only what holds without TextTouch, e.g. `tasks-long-texts`): real touch
  events through `QTest::touchEvent`, timed like a finger – tap, double and triple tap,
  long press (selection while the finger is down and after), handles, tap into and beside
  the selection, the menu with the clipboard, wiping, a one-line field, the mouse
  (`text-mouse`: double click at a paragraph start, B twice, triple click). `tasks-text-touch`
  does the same in a task's title and hint (double and triple tap, cut, copy, paste).
- **From outside** (`.github/scripts/select-scenarios.sh`, Android with adb, iOS with idb):
  touches through the system; Qupil's menu and no item of the system's menu, B with the
  first tap, the end handle, wiping, Kopieren/Einsetzen, and after every group the note's
  text character by character. A failed check fails the run. On iOS only the text
  integrity counts (`SEL_TEXT_ONLY`); the rest is noted. idb cannot double tap.
- `text-menu-paste-unasked` checks that no field reads the clipboard before "Einsetzen";
  `text-field-wipe` and `tasks-long-texts` the sideways wipe.

Locally with Qt 6.4 (software scene graph) a run can crash in
`QQuickShapeSoftwareRenderer::updateNode` – a Qt 6.4 bug (a new node at the address of
the old one keeps the old path list) fixed in later versions; the apps use Qt 6.8.
