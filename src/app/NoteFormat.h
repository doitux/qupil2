// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

class QTextDocument;

/*!
    Lesson notes are stored as short Markdown-like text instead of HTML:

        **bold**  *italic*  ++underlined++  ==marked==

    One line of text per paragraph ("\n" between lines). A backslash makes the
    next character plain (\*, \\, \+ and \= where they would be read as a
    mark-up, \< at the very start). Formats end at the end of a line.
    ++…++ and ==…== are the "ins" and "mark" extensions known from
    markdown-it; marked text is shown in the marking colour chosen under
    Appearance. Font sizes, fonts and other colours are not kept.

    Notes of Qupil 1.x and of earlier 2.0 test builds are HTML documents. They
    always start with "<" (a note in the new format never does), are converted
    once when the database is opened, and are still shown correctly wherever
    they come from (e.g. from a device with an older version).
*/
namespace NoteFormat {

//! HTML of Qupil 1.x or an earlier test build (not the new format)
bool isHtml(const QString &note);

//! Any note (HTML or the new format) in the new format
QString normalized(const QString &note);
QString fromHtml(const QString &html);
//! Plain text: characters that are mark-up get a backslash
QString fromPlainText(const QString &text);
//! Bold, italic, underline and coloured text of a rich text document (the note editor)
QString fromDocument(const QTextDocument &document);

/*!
    Simple HTML for showing and editing (b, i, u, a coloured span per mark,
    one paragraph per line). markColor: colour of marked text.
*/
QString toHtml(const QString &note, const QString &markColor);
//! The text without any mark-up
QString toPlainText(const QString &note);

/*!
    The text that may leave the device (the homework message): without the ranges marked
    "Nur für mich" (%%…%%, D-35), spaces left by them tidied. Phase 3, test mode.
*/
QString publicText(const QString &note);
//! The note without its ranges "Nur für mich", formats kept (the student's PDF, D-34)
QString withoutPrivate(const QString &note);
/*!
    Whether %%…%% means "Nur für mich". Off by default: real notes (schema 8) are read as they
    always were. The app switches it on for the test-mode database only, until the release
    (decision A, 18.12.2026; phase 6 must first escape an old "%%" in real notes).
*/
void setPrivateRanges(bool on);
bool privateRanges();
//! \a note with every line marked "Nur für mich" (a range ends with its line)
QString markedPrivate(const QString &note);
//! The note has a range marked "Nur für mich"
bool hasPrivate(const QString &note);
//! The texts of the ranges marked "Nur für mich", in order (a range ends with its line)
QStringList privateParts(const QString &note);

//! A block of a note or plan: its heading and the lines below it (none for a plain point)
struct Block
{
    QString title;
    QStringList lines;
    QString text() const;
};

/*!
    The blocks of a note or plan. An empty line separates them, the first line is the
    heading ("Bach, Partita" with the points below it). Without empty lines every line
    is a block of its own, i.e. a plain list of points – unless the first line is bold as a
    whole and lines follow: that is one block (what stays planned of a block when only some
    of its lines were covered).
*/
QList<Block> blocks(const QString &note);
//! True if one of the blocks has lines below its heading
bool hasBlocks(const QList<Block> &blocks);
//! Two notes or plans in one: line by line, or block by block when one of them has blocks
QString joined(const QString &a, const QString &b);

} // namespace NoteFormat
