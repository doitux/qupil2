// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "NoteFormat.h"

#include <QColor>
#include <QList>
#include <QStringList>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCharFormat>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTextList>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace NoteFormat {

namespace {

enum Style { Bold = 1, Italic = 2, Underline = 4, Mark = 8, Private = 16 };

// The order in which formats are opened (and closed the other way round)
constexpr Style kOrder[] = { Private, Mark, Bold, Italic, Underline };

QString marker(int style)
{
    switch (style) {
    case Bold:
        return u"**"_s;
    case Italic:
        return u"*"_s;
    case Underline:
        return u"++"_s;
    case Private:
        return u"%%"_s;
    default:
        return u"=="_s;
    }
}

struct Run
{
    QString text;
    int styles = 0;
};
using Line = QList<Run>;

//! %%…%% means "Nur für mich" (test mode only until the release; real notes never had it)
bool g_privateRanges = false;

//! The tint of a range "Nur für mich" (rgba 128,128,128 at 0.22): grey, readable light and dark;
//! only exactly this one (another grey background is no mark)
bool isPrivateTint(const QColor &c)
{
    return c.isValid() && c.red() == 128 && c.green() == 128 && c.blue() == 128 && c.alpha() == 56;
}

//! A colour someone chose on purpose: not black, white or grey
bool colourful(const QColor &c)
{
    return c.isValid() && c.alpha() > 0 && c.hslSaturationF() >= 0.2f;
}

int stylesOf(const QTextCharFormat &format)
{
    int styles = 0;
    // "Nur für mich": the grey tint of the editor (not colourful, so never read as marked)
    if (g_privateRanges && format.hasProperty(QTextFormat::BackgroundBrush) && isPrivateTint(format.background().color()))
        styles |= Private;
    if (format.fontWeight() >= QFont::DemiBold)
        styles |= Bold;
    if (format.fontItalic())
        styles |= Italic;
    if (format.isAnchor())
        return styles;   // links: their underline and colour come with the link
    if (format.fontUnderline())
        styles |= Underline;
    if ((format.hasProperty(QTextFormat::ForegroundBrush) && colourful(format.foreground().color()))
        || (format.hasProperty(QTextFormat::BackgroundBrush) && colourful(format.background().color())))
        styles |= Mark;
    return styles;
}

/*!
    One line: formats are opened and closed like brackets, so that Markdown
    readers understand it too; a literal mark-up character gets a backslash
    where it would otherwise be read as one.
*/
QString writeLine(const Line &line)
{
    // Atoms: mark-up or one literal character
    struct Atom
    {
        QString markup;
        QChar c;
    };
    QList<Atom> atoms;
    QList<int> open;
    for (const Run &run : line) {
        if (run.text.isEmpty())
            continue;
        qsizetype keep = 0;
        while (keep < open.size() && (run.styles & open.at(keep)))
            ++keep;
        for (qsizetype i = open.size() - 1; i >= keep; --i)
            atoms.append({ marker(open.at(i)), {} });
        open.resize(keep);
        for (Style s : kOrder) {
            if ((run.styles & s) && !open.contains(s)) {
                atoms.append({ marker(s), {} });
                open.append(s);
            }
        }
        for (const QChar c : run.text)
            atoms.append({ {}, c });
    }
    for (qsizetype i = open.size() - 1; i >= 0; --i)
        atoms.append({ marker(open.at(i)), {} });

    QString out;
    for (qsizetype i = 0; i < atoms.size(); ++i) {
        const Atom &a = atoms.at(i);
        if (!a.markup.isEmpty()) {
            out += a.markup;
            continue;
        }
        const QChar next = i + 1 < atoms.size()
                               ? (atoms.at(i + 1).markup.isEmpty() ? atoms.at(i + 1).c : atoms.at(i + 1).markup.front())
                               : QChar();
        const QChar previous = i > 0 ? (atoms.at(i - 1).markup.isEmpty() ? atoms.at(i - 1).c : atoms.at(i - 1).markup.back())
                                     : QChar();
        bool escape = a.c == u'\\' || a.c == u'*';
        // "+", "=" and "%" only next to another one ("x+y" stays as it is, "C++" becomes "C\+\+")
        if ((a.c == u'+' || a.c == u'=' || (a.c == u'%' && g_privateRanges)) && (next == a.c || previous == a.c))
            escape = true;
        if (out.trimmed().isEmpty() && a.c == u'<')
            escape = true;   // no line starts with "<", each can become a point of its own: that is HTML
        if (escape)
            out += u'\\';
        out += a.c;
    }
    return out;
}

//! Lines of runs from the stored text
QList<Line> parse(const QString &note)
{
    QList<Line> lines;
    for (const QString &text : note.split(u'\n')) {
        Line line;
        int styles = 0;
        QString buffer;
        const auto flush = [&] {
            if (!buffer.isEmpty())
                line.append({ buffer, styles });
            buffer.clear();
        };
        for (qsizetype i = 0; i < text.size(); ++i) {
            const QChar c = text.at(i);
            const QChar next = i + 1 < text.size() ? text.at(i + 1) : QChar();
            if (c == u'\\' && !next.isNull()) {
                buffer += next;
                ++i;
            } else if ((c == u'*' || c == u'+' || c == u'=' || (c == u'%' && g_privateRanges)) && next == c) {
                flush();
                styles ^= c == u'*' ? Bold : c == u'+' ? Underline : c == u'%' ? Private : Mark;
                ++i;
            } else if (c == u'*') {
                flush();
                styles ^= Italic;
            } else {
                buffer += c;
            }
        }
        flush();
        lines.append(line);
    }
    return lines;
}

QString write(QList<Line> lines)
{
    // Empty lines at the start and end go, several in a row become one
    const auto empty = [](const Line &l) {
        for (const Run &r : l)
            if (!r.text.trimmed().isEmpty())
                return false;
        return true;
    };
    while (!lines.isEmpty() && empty(lines.first()))
        lines.removeFirst();
    while (!lines.isEmpty() && empty(lines.last()))
        lines.removeLast();
    QStringList out;
    bool previousEmpty = false;
    for (Line &line : lines) {
        const bool isEmpty = empty(line);
        if (isEmpty && previousEmpty)
            continue;
        previousEmpty = isEmpty;
        if (isEmpty) {
            out << QString();
            continue;
        }
        // No spaces at the end of a line
        while (!line.isEmpty()) {
            QString &last = line.last().text;
            while (!last.isEmpty() && last.back().isSpace())
                last.chop(1);
            if (!last.isEmpty())
                break;
            line.removeLast();
        }
        out << writeLine(line);
    }
    return out.join(u'\n');
}

} // namespace

bool isHtml(const QString &note)
{
    // What Qupil 1.x and Qt wrote: a document, or a known tag that is closed again. Not "< 60 bpm",
    // "<3", "<f in Takt 8" (louder up to forte) or "<b> ab Takt 9": read as HTML such a point lost
    // its beginning or was empty, and gone when it was saved (S1)
    static const QString attributes = u"(?:\\s+[a-z:-]+\\s*=[^>]*)?\\s*"_s;
    static const auto options = QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption;
    static const QRegularExpression whole(u"^\\s*<(?:!DOCTYPE|!--|\\?xml|(?:html|head|body)%1>|(?:br|hr|img|meta|link)%1/?>)"_s.arg(attributes), options);
    static const QRegularExpression opened(u"^\\s*<(style|title|p|b|i|u|s|em|strong|span|div|font|center|big|small|strike|del|ins|sub|sup|h[1-6]|"
                                           u"ul|ol|li|dl|dt|dd|table|thead|tbody|tr|td|th|a|pre|code|tt|blockquote)%1>"_s.arg(attributes), options);
    if (whole.match(note).hasMatch())
        return true;
    const QRegularExpressionMatch tag = opened.match(note);
    return tag.hasMatch() && note.indexOf(u"</"_s + tag.captured(1), tag.capturedEnd(), Qt::CaseInsensitive) >= 0;
}

QString fromDocument(const QTextDocument &document)
{
    QList<Line> lines;
    for (QTextBlock block = document.begin(); block.isValid(); block = block.next()) {
        Line line;
        if (QTextList *list = block.textList()) {
            const QTextListFormat::Style style = list->format().style();
            const bool numbered = style == QTextListFormat::ListDecimal || style == QTextListFormat::ListLowerAlpha
                                  || style == QTextListFormat::ListUpperAlpha || style == QTextListFormat::ListLowerRoman
                                  || style == QTextListFormat::ListUpperRoman;
            line.append({ numbered ? QString::number(list->itemNumber(block) + 1) + u". "_s : u"• "_s, 0 });
        }
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            if (!fragment.isValid())
                continue;
            const int styles = stylesOf(fragment.charFormat());
            QString text = fragment.text();
            text.replace(QChar::Nbsp, u' ');
            text.remove(QChar::ObjectReplacementCharacter);   // pictures
            // A line break inside the paragraph (<br>) starts a new line
            const QStringList parts = text.split(QChar::LineSeparator);
            for (qsizetype i = 0; i < parts.size(); ++i) {
                if (i > 0) {
                    lines.append(line);
                    line.clear();
                }
                if (!parts.at(i).isEmpty())
                    line.append({ parts.at(i), styles });
            }
        }
        lines.append(line);
    }
    return write(lines);
}

QString fromHtml(const QString &html)
{
    QTextDocument document;
    document.setHtml(html);
    return fromDocument(document);
}

QString fromPlainText(const QString &text)
{
    QList<Line> lines;
    for (const QString &line : text.split(u'\n'))
        lines.append(Line { Run { line, 0 } });
    return write(lines);
}

QString normalized(const QString &note)
{
    return isHtml(note) ? fromHtml(note) : note;
}

QString toHtml(const QString &note, const QString &markColor)
{
    const QList<Line> lines = parse(normalized(note));
    QString out;
    for (const Line &line : lines) {
        out += u"<p style=\"margin-top:0px; margin-bottom:4px; white-space:pre-wrap;\">"_s;
        if (line.isEmpty())
            out += u"&nbsp;"_s;
        for (const Run &run : line) {
            QString open;
            QString close;
            if (run.styles & Private) {
                open += u"<span style=\"background-color:rgba(128,128,128,0.22);\">"_s;
                close.prepend(u"</span>"_s);
            }
            if (run.styles & Mark) {
                open += u"<span style=\"color:%1;\">"_s.arg(markColor.isEmpty() ? u"#B3261E"_s : markColor);
                close.prepend(u"</span>"_s);
            }
            if (run.styles & Bold) {
                open += u"<b>"_s;
                close.prepend(u"</b>"_s);
            }
            if (run.styles & Italic) {
                open += u"<i>"_s;
                close.prepend(u"</i>"_s);
            }
            if (run.styles & Underline) {
                open += u"<u>"_s;
                close.prepend(u"</u>"_s);
            }
            out += open + run.text.toHtmlEscaped() + close;
        }
        out += u"</p>"_s;
    }
    return out;
}

QString toPlainText(const QString &note)
{
    if (isHtml(note))
        return QTextDocumentFragment::fromHtml(note).toPlainText();
    QStringList out;
    for (const Line &line : parse(note)) {
        QString text;
        for (const Run &run : line)
            text += run.text;
        out << text;
    }
    return out.join(u'\n');
}

QString Block::text() const
{
    return (QStringList { title } + lines).join(u'\n');
}

QList<Block> blocks(const QString &note)
{
    QStringList lines = normalized(note).split(u'\n');
    // Each becomes a text of its own: marked, so that none is taken for HTML (as in writeLine)
    for (QString &line : lines)
        if (const auto first = std::find_if_not(line.cbegin(), line.cend(), [](QChar c) { return c.isSpace(); }); first != line.cend() && *first == u'<')
            line.insert(first - line.cbegin(), u'\\');
    const auto blank = [](const QString &line) { return line.trimmed().isEmpty(); };
    // Blocks only when an empty line stands between two lines with text
    bool grouped = false;
    bool text = false;
    bool gap = false;
    for (const QString &line : lines) {
        if (blank(line)) {
            gap = text;
        } else if (gap) {
            grouped = true;
            break;
        } else {
            text = true;
        }
    }
    // One block alone: a first line that is bold as a whole, with lines below it (what is
    // left of a block when only some of its lines were covered)
    if (!grouped) {
        const auto first = std::find_if_not(lines.cbegin(), lines.cend(), blank);
        const QString title = first != lines.cend() ? first->trimmed() : QString();
        const bool bold = title.size() > 4 && title.startsWith(u"**"_s) && title.endsWith(u"**"_s)
                          && !title.mid(2, title.size() - 4).contains(u"**"_s);
        grouped = bold && std::count_if(lines.cbegin(), lines.cend(), [&](const QString &l) { return !blank(l); }) > 1;
    }
    QList<Block> out;
    Block current;
    bool open = false;
    for (const QString &line : lines) {
        if (blank(line)) {
            if (open)
                out << current;
            current = {};
            open = false;
        } else if (!grouped) {
            out << Block { line, {} };
        } else if (!open) {
            current.title = line;
            open = true;
        } else {
            current.lines << line;
        }
    }
    if (open)
        out << current;
    return out;
}

bool hasBlocks(const QList<Block> &blocks)
{
    return std::any_of(blocks.begin(), blocks.end(), [](const Block &b) { return !b.lines.isEmpty(); });
}

QString joined(const QString &a, const QString &b)
{
    const QList<Block> first = blocks(a);
    const QList<Block> second = blocks(b);
    QStringList parts;
    for (const Block &block : first + second)
        parts << block.text();
    return parts.join(hasBlocks(first) || hasBlocks(second) ? u"\n\n"_s : u"\n"_s);
}



QString publicText(const QString &note)
{
    if (isHtml(note))
        return toPlainText(note);   // old HTML has no private ranges
    QStringList out;
    for (const Line &line : parse(note)) {
        bool hadPrivate = false;
        QString text;
        for (const Run &run : line) {
            if (run.styles & Private)
                hadPrivate = true;
            else
                text += run.text;
        }
        if (hadPrivate) {
            // the spaces around a range that went: one
            while (text.contains(u"  "_s))
                text.replace(u"  "_s, u" "_s);
            text = text.trimmed();
            if (text.isEmpty())
                continue;   // a line that was only private goes entirely
        }
        out << text;
    }
    while (!out.isEmpty() && out.last().trimmed().isEmpty())
        out.removeLast();
    return out.join(u'\n');
}

void setPrivateRanges(bool on)
{
    g_privateRanges = on;
}

bool privateRanges()
{
    return g_privateRanges;
}

QString withoutPrivate(const QString &note)
{
    if (!hasPrivate(note))
        return note;
    QList<Line> lines;
    for (Line line : parse(note)) {
        bool hadPrivate = false;
        Line kept;
        for (const Run &run : std::as_const(line)) {
            if (run.styles & Private)
                hadPrivate = true;
            else
                kept.append(run);
        }
        if (hadPrivate) {
            // the spaces around a range that went: one; a line that was only private goes
            QString all;
            for (const Run &run : std::as_const(kept))
                all += run.text;
            if (all.trimmed().isEmpty())
                continue;
            for (qsizetype i = 0; i + 1 < kept.size(); ++i)
                if (kept[i].text.endsWith(u' ') && kept[i + 1].text.startsWith(u' '))
                    kept[i + 1].text.remove(0, 1);
        }
        lines.append(kept);
    }
    return write(lines);
}

QString markedPrivate(const QString &note)
{
    // Every run private, also one that had its own "%%" (it ended a range before, review round 3)
    QList<Line> lines = parse(note);
    for (Line &line : lines)
        for (Run &run : line)
            run.styles |= Private;
    return write(lines);
}

bool hasPrivate(const QString &note)
{
    if (isHtml(note))
        return false;
    for (const Line &line : parse(note))
        for (const Run &run : line)
            if (run.styles & Private)
                return true;
    return false;
}

QStringList privateParts(const QString &note)
{
    QStringList parts;
    if (isHtml(note))
        return parts;
    for (const Line &line : parse(note)) {
        bool inside = false;   // bold inside a range is a run of its own, but the same part
        for (const Run &run : line) {
            if (run.styles & Private) {
                if (!inside)
                    parts << QString();
                parts.last() += run.text;
            }
            inside = run.styles & Private;
        }
    }
    return parts;
}

} // namespace NoteFormat
