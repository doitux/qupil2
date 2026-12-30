// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Lesson notes in the compact format (NoteFormat) and old HTML notes. The texts are invented.

#include <QTest>
#include <QTextDocument>

#include "ArchiveFormat.h"
#include "NoteFormat.h"
#include "TextFormatting.h"
#include "TextPack.h"

using namespace Qt::StringLiterals;

namespace {

// As Qupil 1.4.1 stored notes (QTextEdit::toHtml)
const QString kLegacy =
    u"<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.0//EN\" \"http://www.w3.org/TR/REC-html40/strict.dtd\">\n"
    u"<html><head><meta name=\"qrichtext\" content=\"0\" /><style type=\"text/css\">\n"
    u"p, li { white-space: pre-wrap; }\n"
    u"</style></head><body style=\" font-family:'Sans Serif'; font-size:9pt; font-weight:400; font-style:normal;\">\n"
    u"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-weight:600;\">G-Dur-Tonleiter</span> über zwei Oktaven, <span style=\" color:#ff0000;\">langsam mit Metronom (60)</span>.</p>\n"
    u"<p style=\"-qt-paragraph-type:empty; margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><br /></p>\n"
    u"<p style=\"-qt-paragraph-type:empty; margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><br /></p>\n"
    u"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'Arial'; font-size:14pt; color:#000000;\">Bourrée: Takt 9–16 </span><span style=\" font-size:14pt; font-style:italic; text-decoration: underline; color:#000000;\">auswendig</span>.</p></body></html>"_s;

// An archive entry as Qupil 1.4.1 wrote it (layout tables, every note a whole HTML document)
const QString kLegacyArchive =
    u"<!DOCTYPE html PUBLIC '-//W3C//DTD HTML 4.01 Transitional//EN'> <html> <head> "
    u"<meta content='text/html; charset=utf-8' http-equiv='content-type'> <title>Qupil - Archive Entry 7</title> "
    u"</head> <body> <table style='text-align: left; margin-left: auto; margin-right: auto; width: 100%;' border='0' "
    u"cellpadding='0' cellspacing='0'> <tr><td align='center' width='100%'><h1>Qupil 1.4.1 - Archive Entry: Anna Test "
    u"(#7)</h2></td></tr> <tr><td width='100%'></td></tr><tr><td ><table style='text-align: left;' border='0' "
    u"cellpadding='1' cellspacing='0' width='100%'> <tr><td colspan='4' rowspan='1'><h3><u>Personal data:</u></h3>"
    u"</td></tr><tr><td colspan='4' rowspan='1'></td></tr><tr><td width='100%'><b>First name:</b></td>"
    u"<td width='100%'>Anna</td><td width='100%'><b>Last name:</b></td><td width='100%'>Test</td></tr></table></td></tr>"
    u"<tr><td><b>The student took part in the following lessons:</b></td></tr><tr><td>1. EU-45-Anna (from 01.09.2024 "
    u"to 30.06.2025)</td></tr><tr><td><hr style='width: 100%; height: 1px;'></td></tr>"
    u"<tr><td><b>Lesson notes (EU-45-Anna)</b></td></tr><tr><td><table style='text-align: left;' cellpadding='1' "
    u"cellspacing='0' width='100%' border='1'><tr><td><u>Date</u></td><td><u>Note</u></td></tr>"
    u"<tr><td>09.10.2024</td><td>"_s
    + kLegacy +
    u"</td></tr></table></td></tr><tr><td align='center'><i>Qupil 1.4.1 - &copy;2006-2026 - Felix Hammer - "
    u"qupil.de</i></td></tr></table></body></html>"_s;

//! Shown in the editor and read back: the editor's way
QString throughEditor(const QString &note)
{
    QTextDocument document;
    document.setHtml(NoteFormat::toHtml(note, u"#B3261E"_s));
    return NoteFormat::fromDocument(document);
}

} // namespace

class TestNotes : public QObject
{
    Q_OBJECT

private slots:
    void archiveStandardVersion()
    {
        // D-34: the internal part of an archive entry stays out of the PDF; an unclosed mark
        // leaves out everything after it rather than print internal content
        const QString entry = u"<p>Notiz</p>"_s + ArchiveFormat::internalPart(u"<p>Planung</p>"_s) + u"<p>Werk</p>"_s
                              + ArchiveFormat::internalPart(u"<p>Frage</p>"_s);
        QCOMPARE(ArchiveFormat::standardVersion(entry), u"<p>Notiz</p><p>Werk</p>"_s);
        QVERIFY(entry.contains(u"Planung"_s));   // the archive itself keeps everything
        bool ok = false;
        QCOMPARE(ArchiveFormat::standardVersion(entry, &ok), u"<p>Notiz</p><p>Werk</p>"_s);
        QVERIFY(ok);
        QCOMPARE(ArchiveFormat::standardVersion(u"<p>nichts Internes</p>"_s, &ok), u"<p>nichts Internes</p>"_s);
        QVERIFY(ok);
        // Marks that do not pair up: no standard version at all (no PDF), never a part of
        // the internal content and never a silently shortened PDF
        for (const QString &broken : { u"<p>a</p><!--qupil-internal--><p>b</p>"_s,
                                       u"<p>a</p><p>privat</p><!--/qupil-internal--><p>b</p>"_s,
                                       u"<!--qupil-internal--><p>x</p><!--qupil-internal--><p>y</p><!--/qupil-internal-->"_s,
                                       u"<p>a</p>"_s + ArchiveFormat::internalPart(u"<p>i</p>"_s) + u"<!--/qupil-internal-->"_s }) {
            ok = true;
            QVERIFY(ArchiveFormat::standardVersion(broken, &ok).isEmpty());
            QVERIFY2(!ok, qPrintable(broken));
        }
        // A mark inside the content of an internal part cannot end it early
        const QString sneaky = ArchiveFormat::internalPart(u"<p>Frage</p><!--/qupil-internal--><p>geheim</p>"_s);
        QCOMPARE(ArchiveFormat::standardVersion(u"<p>a</p>"_s + sneaky, &ok), u"<p>a</p>"_s);
        QVERIFY(ok);
    }

    // ---- Format buttons (TextFormatting): the state of a selection and toggling it

    void wordBoundaries_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<int>("position");
        QTest::addColumn<QString>("word");
        QTest::newRow("middle") << u"Tonleitern G-Dur und"_s << 3 << u"Tonleitern"_s;
        QTest::newRow("hyphen") << u"Tonleitern G-Dur und"_s << 12 << u"G-Dur"_s;
        QTest::newRow("at the hyphen") << u"Tonleitern G-Dur und"_s << 12 << u"G-Dur"_s;
        QTest::newRow("before the word") << u"Tonleitern G-Dur und"_s << 11 << u"G-Dur"_s;
        QTest::newRow("apostrophe") << u"Bach’s Menuett"_s << 2 << u"Bach’s"_s;
        QTest::newRow("full stop out") << u"Takt 16."_s << 6 << u"16"_s;
        QTest::newRow("colon out") << u"Vortragsstück: Mitte"_s << 4 << u"Vortragsstück"_s;
        QTest::newRow("dash alone") << u"1 - 2"_s << 2 << u""_s;
        QTest::newRow("quotes out") << u"„Andante“ langsam"_s << 3 << u"Andante"_s;
        QTest::newRow("space") << u"a  b"_s << 2 << u""_s;
    }
    void wordBoundaries()
    {
        QFETCH(QString, text);
        QFETCH(int, position);
        QFETCH(QString, word);
        int from = 0, to = 0;
        TextFormatting::wordAt(text, position, &from, &to);
        QCOMPARE(text.mid(from, to - from), word);
    }

    void formatOfAParagraphSelection()
    {
        // Reported: a double click at the start of a paragraph selected it up to the start of
        // the next one; "B" made it bold but then showed "not bold" and could not undo it
        QTextDocument doc;
        doc.setHtml(u"<p>Tonleitern G-Dur</p><p>Etüde Nr. 3</p>"_s);
        const int paragraphEnd = 16;   // the separator after "Tonleitern G-Dur"
        const int nextStart = paragraphEnd + 1;
        using TextFormatting::Attribute;
        QVERIFY(!TextFormatting::has(doc, Attribute::Bold, 0, nextStart, nextStart));
        QVERIFY(TextFormatting::toggle(doc, Attribute::Bold, 0, nextStart, nextStart));
        QVERIFY(TextFormatting::has(doc, Attribute::Bold, 0, nextStart, nextStart));
        QVERIFY(!TextFormatting::has(doc, Attribute::Bold, nextStart, nextStart + 5, nextStart + 5));   // next one untouched
        QVERIFY(!TextFormatting::toggle(doc, Attribute::Bold, 0, nextStart, nextStart));
        QVERIFY(!TextFormatting::has(doc, Attribute::Bold, 0, nextStart, nextStart));
        // The same when the selection goes backwards
        QVERIFY(TextFormatting::toggle(doc, Attribute::Italic, nextStart, 0, 0));
        QVERIFY(TextFormatting::has(doc, Attribute::Italic, nextStart, 0, 0));
        QVERIFY(TextFormatting::has(doc, Attribute::Italic, 0, paragraphEnd, paragraphEnd));
    }

    void formatOfMixedSelection()
    {
        QTextDocument doc;
        doc.setHtml(u"<p><b>Tonleitern</b> G-Dur</p>"_s);
        using TextFormatting::Attribute;
        QVERIFY(TextFormatting::has(doc, Attribute::Bold, 0, 10, 10));
        QVERIFY(!TextFormatting::has(doc, Attribute::Bold, 0, 16, 16));   // partly bold: not bold
        QVERIFY(TextFormatting::toggle(doc, Attribute::Bold, 0, 16, 16));  // so B makes all of it bold
        QVERIFY(TextFormatting::has(doc, Attribute::Bold, 0, 16, 16));
    }

    void formatWithoutSelection()
    {
        // No selection: the word under the cursor, also with a hyphen
        QTextDocument doc;
        doc.setHtml(u"<p>Tonleitern G-Dur und</p>"_s);
        using TextFormatting::Attribute;
        QVERIFY(TextFormatting::toggle(doc, Attribute::Underline, 13, 13, 13));
        QVERIFY(TextFormatting::has(doc, Attribute::Underline, 11, 16, 16));
        QVERIFY(!TextFormatting::has(doc, Attribute::Underline, 0, 10, 10));
        QVERIFY(!TextFormatting::has(doc, Attribute::Underline, 17, 20, 20));
        // Colour on and off again (removing needs another way than setting)
        QVERIFY(TextFormatting::toggle(doc, Attribute::Colored, 3, 3, 3, QColor(u"#c00"_s)));
        QVERIFY(TextFormatting::has(doc, Attribute::Colored, 0, 10, 10));
        QVERIFY(!TextFormatting::toggle(doc, Attribute::Colored, 0, 10, 10, QColor(u"#c00"_s)));
        QVERIFY(!TextFormatting::has(doc, Attribute::Colored, 0, 10, 10));
        // Only a paragraph end selected: nothing to show as bold
        QVERIFY(!TextFormatting::has(doc, Attribute::Bold, 20, 21, 21));
    }
    void legacyHtml()
    {
        QVERIFY(NoteFormat::isHtml(kLegacy));
        const QString note = NoteFormat::fromHtml(kLegacy);
        // Fonts and sizes gone, black is normal text, red is marked, empty lines become one
        QCOMPARE(note, u"**G-Dur-Tonleiter** über zwei Oktaven, ==langsam mit Metronom (60)==.\n\n"
                       u"Bourrée: Takt 9–16 *++auswendig++*."_s);
        QVERIFY(!NoteFormat::isHtml(note));
        QCOMPARE(NoteFormat::normalized(kLegacy), note);
        QCOMPARE(NoteFormat::normalized(note), note);
        // A fraction of the size
        QVERIFY2(note.toUtf8().size() * 8 < kLegacy.toUtf8().size(),
                 qPrintable(u"%1 vs %2 bytes"_s.arg(note.toUtf8().size()).arg(kLegacy.toUtf8().size())));
    }

    void roundTrip_data()
    {
        QTest::addColumn<QString>("note");
        QTest::newRow("formats") << u"**fett** normal *kursiv* ++unterstrichen++ ==markiert=="_s;
        QTest::newRow("nested") << u"**fett *fett und kursiv* fett** und ==**markiert fett**=="_s;
        QTest::newRow("lines") << u"Erste Zeile\n\n**Dritte** Zeile\nVierte"_s;
        QTest::newRow("escapes") << u"2 \\* 3 = 6, C\\+\\+ und a\\=\\=b, Pfad C:\\\\Noten, x+y, a=b"_s;
        QTest::newRow("starts with <") << u"\\<3 Grüße an die Eltern"_s;
        QTest::newRow("starts with a space and <") << u" \\< 60 bpm, <b> in der Mitte"_s;
        QTest::newRow("a line starts with <") << u"Etüde\n\\<f in Takt 8\n  \\<p> am Ende"_s;
        QTest::newRow("plus before format") << u"a\\+++unter++ und ==b\\==="_s;
        QTest::newRow("umlauts") << u"Übung für *Größe ¾* – „Präludium“ ♯ ♭"_s;
    }

    void roundTrip()
    {
        QFETCH(QString, note);
        QCOMPARE(throughEditor(note), note);
        QVERIFY(!NoteFormat::isHtml(note));
    }

    void plainText()
    {
        const QString text = u"2 * 3 = 6\nC++ und a==b\n<3"_s;
        const QString note = NoteFormat::fromPlainText(text);
        QCOMPARE(note, u"2 \\* 3 = 6\nC\\+\\+ und a\\=\\=b\n\\<3"_s);
        QCOMPARE(NoteFormat::toPlainText(note), text);
        QVERIFY(!NoteFormat::isHtml(NoteFormat::fromPlainText(u"<3 so gut"_s)));
        // Stored by an earlier Qupil without the mark: no tag, so it is no HTML and stays readable
        for (const QString &old : { u" < 60 bpm"_s, u" <3"_s, u"< Takt 8"_s, u"<f in Takt 8"_s, u"<mf> bis zum Ende"_s, u"<p in Takt 8, dann >f"_s, u"<b> ab Takt 9"_s, u"<i>"_s, u"<p>Etüde"_s })
            QCOMPARE(NoteFormat::normalized(old), old);
        for (const QString &html : { u"<p>Etüde</p>"_s, u"\n <P style=\"margin:0\">Etüde</P>"_s, u"<!-- x --><i></i><p>Etüde</p>"_s, u"\u00a0<br />Etüde"_s,
                                     u"<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.0//EN\"><html><body><p>Etüde</p></body></html>"_s })
            QCOMPARE(NoteFormat::normalized(html), u"Etüde"_s);
        QCOMPARE(NoteFormat::toPlainText(u"**fett** und ==rot=="_s), u"fett und rot"_s);
        QCOMPARE(NoteFormat::toPlainText(kLegacy).simplified(),
                 u"G-Dur-Tonleiter über zwei Oktaven, langsam mit Metronom (60). Bourrée: Takt 9–16 auswendig."_s);
    }

    void privateMarkupOnlyWhereSwitchedOn()
    {
        // Real notes (schema 8) never had a private mark-up: an old "%%" in them stays text in
        // the display, the homework message, the PDF and when saved again (review phase 3);
        // "Nur für mich" is read only in test mode until the release (decision A, 18.12.2026)
        NoteFormat::setPrivateRanges(false);
        const QString old = u"Rabatt 20%% heute, %%morgen%% mehr"_s;
        const QString html = NoteFormat::toHtml(old, {});
        QVERIFY(!html.contains(u"rgba(128,128,128"_s));
        QVERIFY(html.contains(u"Rabatt 20%% heute, %%morgen%% mehr"_s));
        QCOMPARE(NoteFormat::toPlainText(old), old);
        QCOMPARE(NoteFormat::publicText(old), old);
        QCOMPARE(NoteFormat::withoutPrivate(old), old);
        QVERIFY(!NoteFormat::hasPrivate(old));
        QCOMPARE(NoteFormat::fromHtml(html), old);   // saved again: unchanged, no backslashes
        QCOMPARE(NoteFormat::fromPlainText(u"100%% sicher"_s), u"100%% sicher"_s);
        NoteFormat::setPrivateRanges(true);
        QVERIFY(NoteFormat::hasPrivate(old));
        NoteFormat::setPrivateRanges(false);
    }

    void privateTintIsExact()
    {
        // Only the editor's own tint means "Nur für mich"; another grey background is no mark
        NoteFormat::setPrivateRanges(true);
        QCOMPARE(NoteFormat::fromHtml(u"<p><span style=\"background-color:rgba(128,128,128,0.18);\">grau</span> Text</p>"_s),
                 u"grau Text"_s);
        QCOMPARE(NoteFormat::fromHtml(u"<p><span style=\"background-color:rgba(128,128,128,0.22);\">privat</span> Text</p>"_s),
                 u"%%privat%% Text"_s);
        NoteFormat::setPrivateRanges(false);
    }

    void privateRanges()
    {
        NoteFormat::setPrivateRanges(true);
        // "Nur für mich" for a marked text range (decision 17.12.2026, D-35): stored as
        // %%…%%, shown tinted, the same after a round trip through the editor, and never in a
        // text that leaves the device (the homework message)
        const QString note = u"Ton ruhiger. %%Mutter wirkt überlastet.%% Weiter so.\n%%Ganz privat%%"_s;
        const QString html = NoteFormat::toHtml(note, u"#123456"_s);
        QVERIFY(html.contains(u"background-color:rgba(128,128,128,0.22)"_s));
        QVERIFY(html.contains(u"Mutter wirkt überlastet."_s));
        QCOMPARE(NoteFormat::fromHtml(html), note);
        QCOMPARE(NoteFormat::toPlainText(note), u"Ton ruhiger. Mutter wirkt überlastet. Weiter so.\nGanz privat"_s);
        QCOMPARE(NoteFormat::publicText(note), u"Ton ruhiger. Weiter so."_s);
        // The same for the student's PDF, with the formats kept
        QCOMPARE(NoteFormat::withoutPrivate(u"**Ton** ruhiger. %%Mutter krank.%% Weiter.\n%%privat%%"_s), u"**Ton** ruhiger. Weiter."_s);
        QVERIFY(NoteFormat::hasPrivate(note));
        QVERIFY(!NoteFormat::hasPrivate(u"**fett** und ==rot=="_s));
        // The private parts in order: bold inside a range is the same part, a line ends it (OP-56);
        // a block is read like a note
        QCOMPARE(NoteFormat::privateParts(note), (QStringList { u"Mutter wirkt überlastet."_s, u"Ganz privat"_s }));
        QCOMPARE(NoteFormat::privateParts(u"%%a **b** c%% offen %%d%%\n%%e%%"_s), (QStringList { u"a b c"_s, u"d"_s, u"e"_s }));
        QVERIFY(NoteFormat::privateParts(u"**fett** und ==rot=="_s).isEmpty());
        const NoteFormat::Block block = NoteFormat::blocks(u"Eltern\n%%Mutter krank%%\nTermin"_s).value(1);
        QCOMPARE(NoteFormat::privateParts(block.text()), QStringList { u"Mutter krank"_s });
        // Formats inside a private range stay
        QCOMPARE(NoteFormat::fromHtml(NoteFormat::toHtml(u"%%**fett** privat%% offen"_s, {})), u"%%**fett** privat%% offen"_s);
        // A literal "%%" is no mark-up: written with a backslash, read back as it was
        QCOMPARE(NoteFormat::fromPlainText(u"100%% sicher, 5% weniger"_s), u"100\\%\\% sicher, 5% weniger"_s);
        QCOMPARE(NoteFormat::toPlainText(NoteFormat::fromPlainText(u"100%% sicher"_s)), u"100%% sicher"_s);
        QCOMPARE(NoteFormat::publicText(NoteFormat::fromPlainText(u"100%% sicher"_s)), u"100%% sicher"_s);
        // The format button marks and unmarks a range
        QTextDocument doc;
        doc.setHtml(NoteFormat::toHtml(u"Ton ruhiger. Mutter krank."_s, {}));
        using TextFormatting::Attribute;
        QVERIFY(TextFormatting::toggle(doc, Attribute::Private, 13, 26, 26));
        QVERIFY(TextFormatting::has(doc, Attribute::Private, 13, 26, 26));
        QCOMPARE(NoteFormat::fromDocument(doc), u"Ton ruhiger. %%Mutter krank.%%"_s);
        QVERIFY(!TextFormatting::toggle(doc, Attribute::Private, 13, 26, 26));
        QCOMPARE(NoteFormat::fromDocument(doc), u"Ton ruhiger. Mutter krank."_s);
        NoteFormat::setPrivateRanges(false);
    }

    void display()
    {
        const QString html = NoteFormat::toHtml(u"**a** ==b== <c>\n\nd"_s, u"#123456"_s);
        QVERIFY(html.contains(u"<b>a</b>"_s));
        QVERIFY(html.contains(u"<span style=\"color:#123456;\">b</span>"_s));
        QVERIFY(html.contains(u"&lt;c&gt;"_s));
        QCOMPARE(html.count(u"<p "_s), 3);
        // Old HTML is shown in the same simple way
        const QString legacy = NoteFormat::toHtml(kLegacy, u"#123456"_s);
        QVERIFY(!legacy.contains(u"font-size"_s));
        QVERIFY(legacy.contains(u"color:#123456"_s));
    }

    void colours()
    {
        // Black, white and grey are normal text; colours and coloured backgrounds are marked
        const QString html = u"<p><span style=\"color:#000000;\">a</span><span style=\"color:#ffffff;\">b</span>"
                             u"<span style=\"color:#808080;\">c</span><span style=\"color:#2060d0;\">d</span>"
                             u"<span style=\"background-color:#ffff00;\">e</span>"
                             u"<span style=\"background-color:#ffffff;\">f</span></p>"_s;
        QCOMPARE(NoteFormat::fromHtml(html), u"abc==de==f"_s);
        // Links keep only their text
        QCOMPARE(NoteFormat::fromHtml(u"<p>siehe <a href=\"https://qupil.de\">qupil.de</a></p>"_s), u"siehe qupil.de"_s);
    }

    void listsAndBreaks()
    {
        const QString html = u"<ul><li>Tonleitern</li><li><b>Etüde</b></li></ul><ol><li>eins</li><li>zwei</li></ol>"
                             u"<p>Zeile<br />neue Zeile</p>"_s;
        QCOMPARE(NoteFormat::fromHtml(html), u"• Tonleitern\n• **Etüde**\n1. eins\n2. zwei\nZeile\nneue Zeile"_s);
    }

    void archiveEntries()
    {
        QVERIFY(ArchiveFormat::isLegacy(kLegacyArchive));
        QVERIFY(!ArchiveFormat::isLegacy(u"<html><head><meta charset=\"utf-8\"></head></html>"_s));
        QString title;
        const QString body = ArchiveFormat::compactBody(kLegacyArchive, &title);
        QCOMPARE(title, u"Qupil 1.4.1 - Archive Entry: Anna Test (#7)"_s);
        QVERIFY(body.startsWith(u"<h1>Qupil 1.4.1 - Archive Entry: Anna Test (#7)</h1>"_s));
        // Layout tables are gone, the data tables stay: personal data without lines, notes with
        QVERIFY(body.contains(u"<table cellspacing=\"0\" cellpadding=\"3\"><tr><td colspan=\"4\"><h3>Personal data:</h3>"_s));
        QVERIFY(body.contains(u"<td><b>First name:</b></td><td>Anna</td>"_s));
        QVERIFY(body.contains(u"<hr>"_s));
        QVERIFY(body.contains(u"<tr><th>Date</th><th>Note</th></tr><tr><td>09.10.2024</td>"_s));
        // The note keeps bold and marked text, loses fonts and sizes
        QVERIFY2(body.contains(u"<b>G-Dur-Tonleiter</b> über zwei Oktaven, <span class=\"m\">langsam mit Metronom (60)</span>."_s),
                 qPrintable(body));
        QVERIFY(body.contains(u"<i><u>auswendig</u></i>"_s));
        for (const char *gone : { "font-size", "font-family", "DOCTYPE", "qrichtext", "margin-left" })
            QVERIFY2(!body.contains(QLatin1StringView(gone)), gone);
        QVERIFY(body.contains(u"<p><i>Qupil 1.4.1 - ©2006-2026 - Felix Hammer - qupil.de</i></p>"_s));
        // Shown and printed without the name; other text stays as it is
        const QString shown = ArchiveFormat::withoutAuthor(body);
        QVERIFY(shown.contains(u"<p><i>Qupil 1.4.1 - ©2006-2026 - qupil.de</i></p>"_s));
        QVERIFY(!shown.contains(u"Hammer"_s));
        QCOMPARE(shown.size(), body.size() - qsizetype(u"Felix Hammer - "_s.size()));
        QCOMPARE(ArchiveFormat::withoutAuthor(u"<p class=\"muted\"><i>Qupil 2.0 – © 2006–2026 Felix Hammer – qupil.de</i></p>"_s),
                 u"<p class=\"muted\"><i>Qupil 2.0 – © 2006–2026 qupil.de</i></p>"_s);
        QCOMPARE(ArchiveFormat::withoutAuthor(u"<p><i>Felix Hammer – qupil.de</i></p>"_s),
                 u"<p><i>Felix Hammer – qupil.de</i></p>"_s);
        QVERIFY2(body.size() * 3 < kLegacyArchive.size(), qPrintable(u"%1 of %2"_s.arg(body.size()).arg(kLegacyArchive.size())));
    }

    void packedTexts()
    {
        const QString text = kLegacyArchive.repeated(20);
        const QString packed = TextPack::pack(text);
        QVERIFY(TextPack::isPacked(packed));
        QVERIFY(packed.size() * 10 < text.size());
        QCOMPARE(TextPack::unpack(packed), text);
        QCOMPARE(TextPack::pack(packed), packed);           // not twice
        QCOMPARE(TextPack::unpack(u"<h1>alt</h1>"_s), u"<h1>alt</h1>"_s);   // never packed
        QCOMPARE(TextPack::pack(QString()), QString());
        QCOMPARE(TextPack::unpack(u"Größe ¾ ♯"_s), u"Größe ¾ ♯"_s);
        QCOMPARE(TextPack::unpack(TextPack::pack(u"Größe ¾ ♯"_s)), u"Größe ¾ ♯"_s);
    }

    void noHang()
    {
        // Used to hang when formats were changed while walking the text
        const QString note = u"<p><span style=\" color:#000000;\">Tonleiter</span>"
                             u"<span style=\" color:#ffffff;\"> G-Dur</span> langsam</p>"_s;
        QCOMPARE(NoteFormat::fromHtml(note), u"Tonleiter G-Dur langsam"_s);

        QString many = u"<p>"_s;
        for (int i = 0; i < 300; ++i) {
            many += u"<span style=\" font-size:%1pt; color:#%2; background-color:#ffff00;\">w%3 </span>"_s
                        .arg(10 + i % 3)
                        .arg(i % 2 ? u"000000"_s : u"1a1a1a"_s)
                        .arg(i);
        }
        many += u"</p>"_s;
        const QString converted = NoteFormat::fromHtml(many);
        QVERIFY(converted.startsWith(u"==w0 w1 w2"_s));
        QVERIFY(converted.endsWith(u"w299=="_s));
    }

    void blocks()
    {
        // Without empty lines: every line is a point
        QList<NoteFormat::Block> list = NoteFormat::blocks(u"Tonleiter\n**Etüde** Nr. 8\n"_s);
        QCOMPARE(list.size(), 2);
        QCOMPARE(list.at(1).title, u"**Etüde** Nr. 8"_s);
        QVERIFY(list.at(1).lines.isEmpty());
        QVERIFY(!NoteFormat::hasBlocks(list));
        // Empty lines only at the ends or doubled change nothing
        QCOMPARE(NoteFormat::blocks(u"\n\na\nb\n\n"_s).size(), 2);

        // With empty lines: heading and the lines below it; a single line stays a point
        list = NoteFormat::blocks(u"Haltung:\nSchultern locker\nKopf frei\n\n\nBach Solo:\n- Basstöne\n\nNoten mitbringen"_s);
        QCOMPARE(list.size(), 3);
        QCOMPARE(list.at(0).title, u"Haltung:"_s);
        QCOMPARE(list.at(0).lines, QStringList({ u"Schultern locker"_s, u"Kopf frei"_s }));
        QCOMPARE(list.at(1).text(), u"Bach Solo:\n- Basstöne"_s);
        QVERIFY(list.at(2).lines.isEmpty());
        QVERIFY(NoteFormat::hasBlocks(list));

        // A bold first line with lines below it: one block, also without empty lines; a
        // bold line among others or one partly bold stays a point
        list = NoteFormat::blocks(u"**Sonatine G-Dur, 1. Satz**\nDynamik: piano wirklich leise"_s);
        QCOMPARE(list.size(), 1);
        QCOMPARE(list.at(0).title, u"**Sonatine G-Dur, 1. Satz**"_s);
        QCOMPARE(list.at(0).lines, QStringList({ u"Dynamik: piano wirklich leise"_s }));
        QVERIFY(NoteFormat::hasBlocks(list));
        QVERIFY(!NoteFormat::hasBlocks(NoteFormat::blocks(u"**Etüde** und **Tonleiter**\nNr. 8"_s)));
        QVERIFY(!NoteFormat::hasBlocks(NoteFormat::blocks(u"Tonleiter\n**Etüde**\nNr. 8"_s)));
        QVERIFY(!NoteFormat::hasBlocks(NoteFormat::blocks(u"**Noten mitbringen**"_s)));
        QCOMPARE(NoteFormat::joined(u"**Sonatine**\nDynamik"_s, u"**Bach**\nTakt 1–24"_s),
                 u"**Sonatine**\nDynamik\n\n**Bach**\nTakt 1–24"_s);

        // Joined: line by line, or block by block (points of a plain list become points)
        QCOMPARE(NoteFormat::joined(u"a\nb"_s, u"c"_s), u"a\nb\nc"_s);
        QCOMPARE(NoteFormat::joined(u"a\nb"_s, u"Mozart\n- Triller"_s), u"a\nb\nMozart\n- Triller"_s);
        QCOMPARE(NoteFormat::joined(u"a\nb"_s, u"Mozart\n- Triller\n\nJazz"_s), u"a\n\nb\n\nMozart\n- Triller\n\nJazz"_s);
        QCOMPARE(NoteFormat::joined(u"Bach\n- Bass\n\nJazz"_s, QString()), u"Bach\n- Bass\n\nJazz"_s);
    }
};

QTEST_MAIN(TestNotes)
#include "tst_notes.moc"
