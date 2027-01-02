// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "UiTest.h"
#include "ReminderAlert.h"

#include <cmath>
#include <QAccessible>
#include <QClipboard>
#include <QGuiApplication>
#include <QHash>
#include <QInputMethodEvent>
#include <QSet>
#include <QTest>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QUuid>
#include <QSettings>
#include <QSqlQuery>
#include <QSysInfo>
#include <QTimer>

#include <algorithm>
#include <cstdio>

#include <QJSValue>

#include "AppController.h"
#include "BookletService.h"
#include "Database.h"
#include "Store.h"
#include "SyncController.h"
#include "DeviceMark.h"
#include "ThisDevice.h"
#include "WifiController.h"
#include "Clock.h"
#ifdef Q_OS_IOS
#include "KeyboardHeight.h"
#endif
#include "DataService.h"
#include "LanguageManager.h"

#ifdef Q_OS_IOS
// AudioSession_ios.mm
bool qupilPlaybackAudioSessionSet();
#endif

using namespace Qt::StringLiterals;

namespace {

constexpr int kPollMs = 80;
constexpr int kSettleMs = 250;   // after an action: animations and layouts settle

UiTest *s_test = nullptr;
QtMessageHandler s_previous = nullptr;
QStringList s_warnings;

QString roleName(QAccessible::Role role)
{
    switch (role) {
    case QAccessible::Button: return u"button"_s;
    case QAccessible::CheckBox: return u"checkbox"_s;
    case QAccessible::RadioButton: return u"radio"_s;
    case QAccessible::StaticText: return u"text"_s;
    case QAccessible::EditableText: return u"edit"_s;
    case QAccessible::PageTab: return u"tab"_s;
    case QAccessible::List: return u"list"_s;
    case QAccessible::ListItem: return u"item"_s;
    case QAccessible::Link: return u"link"_s;
    case QAccessible::MenuItem: return u"menuitem"_s;
    case QAccessible::ComboBox: return u"combobox"_s;
    case QAccessible::Slider: return u"slider"_s;
    case QAccessible::Dialog: return u"dialog"_s;
    case QAccessible::Heading: return u"heading"_s;
    default: return u"%1"_s.arg(int(role));
    }
}

} // namespace

UiTest::UiTest(QQuickWindow *window, QObject *theme, QObject *nav, QObject *metronome, AppController *app,
               DataService *data, LanguageManager *languages, const QString &folder, const QString &phase,
               QObject *parent)
    : QObject(parent)
    , m_window(window)
    , m_theme(theme)
    , m_nav(nav)
    , m_metronome(metronome)
    , m_app(app)
    , m_data(data)
    , m_languages(languages)
    , m_folder(folder)
    , m_phase(phase)
{
    QDir().mkpath(m_folder);
    s_test = this;
    s_previous = qInstallMessageHandler(messageHandler);
    // No QAccessible::setActive(): the items' accessible names are read directly (nodes()),
    // and on Android switching it on calls into Android's thread while it waits for Qupil
}

UiTest::~UiTest()
{
    if (s_test == this) {
        qInstallMessageHandler(s_previous);
        s_test = nullptr;
    }
}

void UiTest::messageHandler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    const bool fromQml = (context.file && QByteArray(context.file).endsWith(".qml")) || message.contains(u".qml:"_s);
    // (QtInfoMsg comes after QtFatalMsg in the enum: console.info is no warning)
    if ((type == QtWarningMsg || type == QtCriticalMsg || type == QtFatalMsg) && fromQml)
        s_warnings << message;
    if (s_previous)
        s_previous(type, context, message);
}

void UiTest::start()
{
    // The cases depend on the layout (phone or wider): made once the window has its size
    QTimer::singleShot(600, this, [this] {
        if (m_phase == u"restart"_s)
            addRestartPhase();
        else if (m_phase == u"draft"_s)
            addDraftPhase();
        else if (m_phase == u"select"_s)
            addSelectPhase();
        else if (m_phase == u"metronome"_s)
            addMetronomePhase();
        else if (m_phase == u"reset"_s)
            addResetPhase();
        else
            addCases();
        // "only:a,b,c": just these cases (a long run split into several starts)
        if (m_phase.startsWith(u"only:"_s)) {
            const QStringList keep = m_phase.mid(5).split(u',', Qt::SkipEmptyParts);
            m_cases.removeIf([&keep](const Case &c) { return !keep.contains(c.name); });
        }
        // First the reminders Qupil shows at the start (a few seconds after it): closed
        // as a person would, so they do not take the taps of the first cases
        if (m_phase != u"restart"_s) {
            Case start { u"start"_s, u"close the reminders shown at the start"_s, {} };
            for (int i = 0; i < 3; ++i)
                start.steps << tapIfThere(u"^OK$"_s, i == 0 ? 6000 : 1500, u"close a reminder (if any)"_s);
            m_cases.prepend(start);
        }
        next();
    });
}

// ------------------------------------------------------------------------ the screen

namespace {
//! WCAG relative luminance and contrast ratio (1 … 21)
double luminance(const QColor &c)
{
    const auto channel = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * channel(c.redF()) + 0.7152 * channel(c.greenF()) + 0.0722 * channel(c.blueF());
}
double contrast(const QColor &a, const QColor &b)
{
    const double la = luminance(a), lb = luminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}
//! The last painted, filled rectangle under \a point in this part of the scene
QColor topFilledAt(QQuickItem *root, const QPointF &point)
{
    if (!root || !root->isVisible() || root->opacity() < 0.3 || root->inherits("QQuickText"))
        return {};
    QColor found;
    if (root->inherits("QQuickRectangle") && root->width() >= 8 && root->height() >= 8) {
        const QColor c = root->property("color").value<QColor>();
        if (c.alphaF() >= 0.5 && root->mapRectToScene(QRectF(0, 0, root->width(), root->height())).contains(point))
            found = c;
    }
    QList<QQuickItem *> children = root->childItems();
    std::stable_sort(children.begin(), children.end(), [](QQuickItem *a, QQuickItem *b) { return a->z() < b->z(); });
    for (QQuickItem *child : std::as_const(children)) {
        const QColor c = topFilledAt(child, point);
        if (c.isValid())
            found = c;
    }
    return found;
}

//! What a text is painted on: going up from the text, whatever was painted before it at
//! its middle – siblings below it (a control's background, a card) or the parent itself
QColor backgroundOf(QQuickItem *item, const QPointF &middle, const QColor &window)
{
    for (QQuickItem *child = item, *p = item->parentItem(); p; child = p, p = p->parentItem()) {
        QList<QQuickItem *> siblings = p->childItems();
        std::stable_sort(siblings.begin(), siblings.end(), [](QQuickItem *a, QQuickItem *b) { return a->z() < b->z(); });
        QColor found;
        for (QQuickItem *s : std::as_const(siblings)) {
            if (s == child)
                break;
            const QColor c = topFilledAt(s, middle);
            if (c.isValid())
                found = c;
        }
        if (found.isValid())
            return found;
        if (p->inherits("QQuickRectangle") && p->isVisible() && p->opacity() >= 0.3) {
            const QColor c = p->property("color").value<QColor>();
            if (c.alphaF() >= 0.5)
                return c;
        }
    }
    return window;
}
} // namespace

QStringList UiTest::unreadable() const
{
    QStringList found;
    if (!m_window)
        return found;
    const QRectF bounds(QPointF(0, 0), QSizeF(m_window->size()));
    std::function<void(QQuickItem *, QRectF, qreal, int)> walk = [&](QQuickItem *item, QRectF clip, qreal opacity, int depth) {
        if (!item || depth > 80 || !item->isVisible())
            return;
        opacity *= item->opacity();
        if (opacity < 0.5)   // fading in or out, or deliberately faint (disabled)
            return;
        const QRectF rect = item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
        if (item->clip())
            clip = clip.intersected(rect);
        if (item->inherits("QQuickText")) {
            const QString text = item->property("text").toString().simplified();
            const QColor color = item->property("color").value<QColor>();
            const QRectF shown = rect.intersected(clip);
            // Only texts that are mostly on the screen (not one cut off at the edge of a list),
            // looked at in the middle of what is shown
            if (!text.isEmpty() && color.alphaF() >= 0.5 && shown.width() > 2 && shown.height() >= rect.height() * 0.6) {
                const QColor behind = backgroundOf(item, shown.center(), m_window->color());
                const double ratio = contrast(color, behind);
                if (ratio < 2.0)
                    found << u"\"%1\" (%2 on %3, %4:1)"_s.arg(text.left(40), color.name(), behind.name())
                                 .arg(ratio, 0, 'f', 1);
            }
        }
        for (QQuickItem *child : item->childItems())
            walk(child, clip, opacity, depth + 1);
    };
    walk(m_window->contentItem(), bounds, 1.0, 0);
    found.removeDuplicates();
    return found;
}

QList<UiTest::Node> UiTest::nodes() const
{
    // The items themselves (not the window's accessibility tree, which leaves out popups):
    // every visible item with a name for screen readers, in paint order
    QList<Node> list;
    if (!m_window)
        return list;
    const QRectF bounds(QPointF(0, 0), QSizeF(m_window->size()));
    std::function<void(QQuickItem *, QRectF, int, bool)> walk = [&](QQuickItem *item, QRectF clip, int depth,
                                                                    bool scrolled) {
        if (!item || depth > 80 || !item->isVisible() || item->opacity() < 0.01)
            return;
        const QRectF rect = item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
        // Inside a Flickable whose own frame is on the screen: may be scrolled to
        if (item->inherits("QQuickFlickable") && rect.intersected(clip).height() > 1)
            scrolled = true;
        if (item->clip())
            clip = clip.intersected(rect);
        QAccessibleInterface *iface = QAccessible::queryAccessibleInterface(item);
        const bool button = item->inherits("QQuickAbstractButton");
        if (iface || button) {
            QString name = iface ? iface->text(QAccessible::Name).simplified() : QString();
            // A button without its own name is read by its text (as screen readers do)
            if (name.isEmpty() && button)
                name = item->property("text").toString().simplified();
            const QRectF shown = rect.intersected(clip);
            const bool hidden = iface && iface->state().invisible;
            const bool onScreen = shown.width() > 1 && shown.height() > 1;
            // Scrolled out of sight (a smaller window): still there, a tap scrolls to it first
            if (!name.isEmpty() && !hidden && (onScreen || scrolled))
                list << Node { name, iface ? roleName(iface->role()) : u"button"_s, onScreen ? shown : QRectF(),
                               QByteArray(item->metaObject()->className()).startsWith("NavButton"), item, rect };
        }
        QList<QQuickItem *> children = item->childItems();
        std::stable_sort(children.begin(), children.end(), [](QQuickItem *a, QQuickItem *b) { return a->z() < b->z(); });
        for (QQuickItem *child : children)
            walk(child, clip, depth + 1, scrolled);
    };
    walk(m_window->contentItem(), bounds, 0, false);
    return list;
}

bool UiTest::find(const QString &pattern, Node *found) const
{
    // "edit:^Vorname$" – only elements of that role (edit, button, …); "first:…" – the first match
    // in the tree instead of the last (the page's own button before those of its list, e.g. the
    // student's "Weitere Aktionen" before a note's)
    QString role;
    QString text = pattern;
    static const QRegularExpression rolePrefix(u"^([a-z]+):(.*)$"_s);
    const QRegularExpressionMatch m = rolePrefix.match(pattern);
    if (m.hasMatch()) {
        role = m.captured(1);
        text = m.captured(2);
    }
    const bool first = role == u"first"_s;
    if (first)
        role.clear();
    const QRegularExpression regex(text);
    QList<Node> all = nodes();
    if (first)
        std::reverse(all.begin(), all.end());
    // The last match is on top (editors and dialogs come after the page in the tree)
    // On the screen first, then scrolled out of sight
    for (const bool onScreen : { true, false }) {
        for (auto it = all.crbegin(); it != all.crend(); ++it) {
            if (onScreen == it->rect.isEmpty())
                continue;
            // The navigation's tabs only by "tab:…" (a page's back button has the name of its page)
            const bool roleOk = role == u"tab"_s ? it->tab : !it->tab && (role.isEmpty() || it->role == role);
            if (roleOk && regex.match(it->name).hasMatch()) {
                if (found)
                    *found = *it;
                return true;
            }
        }
    }
    return false;
}

QString UiTest::dump() const
{
    QString text;
    for (const Node &n : nodes()) {
        const QRectF r = n.rect.isEmpty() ? n.full : n.rect;
        text += u"%1 %2 %3 %4 %5  %6%7\n"_s.arg(n.tab ? u"tab"_s : n.role, -9)
                    .arg(int(r.x()), 5).arg(int(r.y()), 5)
                    .arg(int(r.width()), 5).arg(int(r.height()), 5)
                    .arg(n.name, n.rect.isEmpty() ? u"  (scrolled out of sight)"_s : QString());
    }
    return text;
}

void UiTest::click(const QPointF &point)
{
    if (!m_window)
        return;
    const QPointF global = m_window->mapToGlobal(point);
    QMouseEvent press(QEvent::MouseButtonPress, point, global, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(m_window.data(), &press);
    QMouseEvent release(QEvent::MouseButtonRelease, point, global, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(m_window.data(), &release);
}

void UiTest::mouseClicks(const QPointF &point, int count)
{
    // count clicks 90 ms apart with timestamps, so Qt sees a double or triple click (QTest
    // spaces its clicks out on purpose so they never form one)
    if (!m_window)
        return;
    const QPointF global = m_window->mapToGlobal(point);
    static ulong t = 1000000;
    t += 5000;
    const auto send = [this, point, global](QEvent::Type type, Qt::MouseButtons buttons, ulong at) {
        QMouseEvent e(type, point, global, Qt::LeftButton, buttons, Qt::NoModifier);
        e.setTimestamp(at);
        QCoreApplication::sendEvent(m_window.data(), &e);
    };
    for (int i = 0; i < count; ++i) {
        send(QEvent::MouseButtonPress, Qt::LeftButton, t);
        if (i == 1)
            send(QEvent::MouseButtonDblClick, Qt::LeftButton, t);
        send(QEvent::MouseButtonRelease, Qt::NoButton, t + 10);
        t += 90;
    }
}

void UiTest::sendKey(int key, const QString &text)
{
    if (!m_window)
        return;
    QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier, text);
    QCoreApplication::sendEvent(m_window.data(), &press);
    QKeyEvent release(QEvent::KeyRelease, key, Qt::NoModifier, text);
    QCoreApplication::sendEvent(m_window.data(), &release);
}

void UiTest::writeDump(const QString &name) const
{
    QFile f(QDir(m_folder).filePath(name + u".txt"_s));
    if (f.open(QIODevice::WriteOnly | QIODevice::Text))
        f.write(dump().toUtf8());
}

void UiTest::shot(const QString &name)
{
    if (!m_window)
        return;
    const QImage image = m_window->grabWindow();
    if (!image.isNull())
        image.save(QDir(m_folder).filePath(name + u".png"_s));
}

bool UiTest::busy() const
{
    // A page stack in its transition takes no input; nor does a popup (editor, dialog,
    // menu) while it comes in or goes: its buttons move under the finger (an editor slides
    // up on phones, a tap meant for something else hit its Save button on the way)
    if (!m_window)
        return false;
    for (QObject *o : m_window->findChildren<QObject *>()) {
        if (o->inherits("QQuickStackView") && o->property("busy").toBool())
            return true;
        if (o->inherits("QQuickPopup") && o->property("visible").toBool() && !o->property("opened").toBool())
            return true;
    }
    return false;
}

QList<QQuickItem *> UiTest::popupItems() const
{
    // Same order as nodes(): children by z, stable (the overlay paints them so)
    QList<QQuickItem *> out;
    if (!m_window)
        return out;
    std::function<void(QQuickItem *)> walk = [&](QQuickItem *item) {
        QList<QQuickItem *> children = item->childItems();
        std::stable_sort(children.begin(), children.end(), [](QQuickItem *a, QQuickItem *b) { return a->z() < b->z(); });
        for (QQuickItem *child : children) {
            if (child->inherits("QQuickPopupItem"))
                out << child;
            else
                walk(child);
        }
    };
    walk(m_window->contentItem());
    return out;
}

bool UiTest::covered(const Node &node) const
{
    if (!node.item)
        return false;
    // The popup the node is in (none: the page)
    QQuickItem *own = nullptr;
    for (QQuickItem *p = node.item; p; p = p->parentItem()) {
        if (p->inherits("QQuickPopupItem")) {
            own = p;
            break;
        }
    }
    // The popup of each popup item (its content item sits in it)
    QHash<QQuickItem *, QObject *> popupOf;
    for (QObject *o : m_window->findChildren<QObject *>()) {
        if (!o->inherits("QQuickPopup"))
            continue;
        if (auto *content = o->property("contentItem").value<QQuickItem *>(); content && content->parentItem())
            popupOf.insert(content->parentItem(), o);
    }
    const QList<QQuickItem *> popups = popupItems();
    const qsizetype ownIndex = own ? popups.indexOf(own) : -1;
    // An open modal popup above it takes every tap
    for (qsizetype i = popups.size() - 1; i > ownIndex; --i) {
        QQuickItem *item = popups.at(i);
        QObject *popup = popupOf.value(item);
        if (item->isVisible() && item->opacity() > 0.01 && popup && popup->property("modal").toBool())
            return true;
    }
    return false;
}

bool UiTest::underFloatingButton(const Node &node) const
{
    // "+ Stunde", "Vorbereiten" and the test mode's label float over the page: where one is, the
    // tap is its own (the label: a phone-sized window on the Mac is only 653 high, OP-81)
    for (QQuickItem *fab : m_window->findChildren<QQuickItem *>()) {
        const bool floats = QByteArray(fab->metaObject()->className()).startsWith("Fab_") || fab->objectName() == u"testLabel"_s;
        if (!floats || !fab->isVisible() || fab == node.item
            || fab->isAncestorOf(node.item))
            continue;
        if (fab->mapRectToScene(QRectF(0, 0, fab->width(), fab->height())).contains(node.rect.center())) {
            for (QQuickItem *p = node.item; p; p = p->parentItem())
                if (p->inherits("QQuickPopupItem"))
                    return false;   // in an editor or menu above the page
            return true;
        }
    }
    return false;
}

bool UiTest::scrollIntoView(const Node &node)
{
    if (!node.item)
        return false;
    for (QQuickItem *p = node.item->parentItem(); p; p = p->parentItem()) {
        if (!p->inherits("QQuickFlickable"))
            continue;
        auto *content = p->property("contentItem").value<QQuickItem *>();
        if (!content)
            return false;
        const QRectF r = node.item->mapRectToItem(content, QRectF(0, 0, node.item->width(), node.item->height()));
        // A row that scrolls sideways (the tabs of the student page)
        if (p->property("contentWidth").toReal() > p->width() + 1 && p->property("contentHeight").toReal() <= p->height() + 1) {
            const qreal maxX = std::max<qreal>(0, p->property("contentWidth").toReal() - p->width());
            const qreal x = std::clamp<qreal>(r.center().x() - p->width() / 2, 0, maxX);
            if (qAbs(p->property("contentX").toReal() - x) < 1)
                return false;
            p->setProperty("contentX", x);
            return true;
        }
        const qreal maxY = std::max<qreal>(0, p->property("contentHeight").toReal() - p->height());
        const qreal y = std::clamp<qreal>(r.center().y() - p->height() / 2, 0, maxY);
        if (qAbs(p->property("contentY").toReal() - y) < 1)
            return false;
        p->setProperty("contentY", y);
        return true;
    }
    return false;
}

QVariant UiTest::windowProperty(const char *name) const
{
    return m_window ? m_window->property(name) : QVariant();
}

bool UiTest::compact() const
{
    return windowProperty("compact").toBool();
}

bool UiTest::editorOpen() const
{
    return m_nav && m_nav->property("openSheets").toInt() > 0;
}

void UiTest::resetToToday()
{
    if (!m_window)
        return;
    QMetaObject::invokeMethod(m_window.data(), "closeEditors");
    // Back on every page (as the system back button), so no page stays open on a stack
    for (int page = 4; page >= 0; --page) {
        m_window->setProperty("currentPage", page);
        for (int i = 0; i < 8; ++i) {
            QVariant handled;
            QMetaObject::invokeMethod(m_window.data(), "goBack", Q_RETURN_ARG(QVariant, handled));
            if (!handled.toBool())
                break;
        }
    }
    if (m_theme)
        m_theme->setProperty("mode", u"light"_s);
    if (m_languages)
        m_languages->setLanguage(u"de"_s);
    if (m_app->testMode())
        m_app->setTestMode(false);
}

// ------------------------------------------------------------------------ steps

UiTest::Case &UiTest::add(const QString &name, const QString &title)
{
    m_cases << Case { name, title, {} };
    return m_cases.last();
}

UiTest::Step UiTest::tap(const QString &pattern, const QString &what)
{
    return Step { what.isEmpty() ? u"tap \"%1\""_s.arg(pattern) : what, [this, pattern] {
                      Node node;
                      if (busy() || !find(pattern, &node))
                          return false;
                      // Under an editor or dialog: a person could not tap it (wait until it is free)
                      if (covered(node))
                          return false;
                      // Partly out of sight: scrolled into view first, as a person would
                      if ((node.rect.isEmpty() || node.rect.height() < node.full.height() - 1
                           || node.rect.width() < node.full.width() - 1)
                          && scrollIntoView(node))
                          return false;
                      if (node.rect.isEmpty())
                          return false;
                      // Under a floating button (a low window): scrolled away from it first
                      if (node.item && underFloatingButton(node)) {
                          scrollIntoView(node);
                          return false;
                      }
                      click(node.rect.center());
                      return true;
                  } };
}

UiTest::Step UiTest::tapAt(std::function<QPointF()> where, const QString &what)
{
    return Step { what, [this, where] {
                      const QPointF p = where();
                      if (p.isNull())
                          return false;
                      click(p);
                      return true;
                  } };
}

UiTest::Step UiTest::tapIfThere(const QString &pattern, int withinMs, const QString &what)
{
    auto since = std::make_shared<QElapsedTimer>();
    Step inner = tap(pattern);
    return Step { what, [since, inner, withinMs] {
                      if (!since->isValid())
                          since->start();
                      if (inner.run() || since->elapsed() > withinMs) {
                          since->invalidate();
                          return true;
                      }
                      return false;
                  },
                  withinMs + 2000 };
}

UiTest::Step UiTest::tapUntil(const QString &pattern, const QString &expect)
{
    // Taps again when nothing happened (at most three times) and notes it: a tap that
    // only closed the keyboard, for example, is worth knowing about
    auto taps = std::make_shared<int>(0);
    auto since = std::make_shared<QElapsedTimer>();
    return Step { u"tap \"%1\" until \"%2\""_s.arg(pattern, expect), [this, pattern, expect, taps, since] {
                      if (*taps > 0 && find(expect)) {
                          if (*taps > 1)
                              m_results.last().note += u"%1 taps needed for \"%2\". "_s.arg(*taps).arg(pattern);
                          *taps = 0;
                          since->invalidate();
                          return true;
                      }
                      if (*taps > 0 && since->isValid() && since->elapsed() < 2000)
                          return false;
                      if (*taps >= 3 || busy())
                          return false;
                      Node node;
                      if (!find(pattern, &node) || node.rect.isEmpty())
                          return false;
                      click(node.rect.center());
                      ++*taps;
                      since->start();
                      return false;
                  },
                  10000 };
}

UiTest::Step UiTest::openList(const QString &pattern)
{
    auto taps = std::make_shared<int>(0);
    auto since = std::make_shared<QElapsedTimer>();
    return Step { u"open the list of \"%1\""_s.arg(pattern), [this, pattern, taps, since] {
                      Node node;
                      if (!find(pattern, &node) || !node.item)
                          return false;
                      QObject *popup = node.item->property("popup").value<QObject *>();
                      if (popup && popup->property("opened").toBool()) {
                          if (*taps > 1)
                              m_results.last().note += u"%1 taps needed for \"%2\". "_s.arg(*taps).arg(pattern);
                          return true;
                      }
                      if ((*taps > 0 && since->isValid() && since->elapsed() < 1500) || *taps >= 3 || busy()
                          || node.rect.isEmpty())
                          return false;
                      click(node.rect.center());
                      ++*taps;
                      since->start();
                      return false;
                  },
                  8000 };
}

UiTest::Step UiTest::tapUntilGone(const QString &pattern)
{
    auto taps = std::make_shared<int>(0);
    auto since = std::make_shared<QElapsedTimer>();
    return Step { u"tap \"%1\" until it is gone"_s.arg(pattern), [this, pattern, taps, since] {
                      Node node;
                      const bool there = find(pattern, &node);
                      if (*taps > 0 && !there) {
                          if (*taps > 1)
                              m_results.last().note += u"%1 taps needed for \"%2\". "_s.arg(*taps).arg(pattern);
                          return true;
                      }
                      if (!there || node.rect.isEmpty() || (*taps > 0 && since->elapsed() < 1500) || *taps >= 3 || busy())
                          return false;
                      click(node.rect.center());
                      ++*taps;
                      since->start();
                      return false;
                  },
                  10000 };
}

UiTest::Step UiTest::backIfThere(const QString &pattern)
{
    // The back button of a page carries the name of the page it goes back to
    return Step { u"back (\"%1\") if the page has one"_s.arg(pattern), [this, pattern] {
                      if (busy())
                          return false;
                      Node node;
                      if (find(pattern, &node) && !node.rect.isEmpty())
                          click(node.rect.center());
                      return true;
                  } };
}

UiTest::Step UiTest::see(const QString &pattern)
{
    return Step { u"see \"%1\""_s.arg(pattern), [this, pattern] { return find(pattern); } };
}

UiTest::Step UiTest::gone(const QString &pattern)
{
    return Step { u"no more \"%1\""_s.arg(pattern), [this, pattern] { return !find(pattern); } };
}

UiTest::Step UiTest::type(const QString &text)
{
    // Into a field that has the focus (a tap on it may still be on its way). On phones and
    // tablets the on-screen keyboard comes first: once it is there it may reset what it
    // thinks the field holds, and keys typed before would be lost. Then the field must hold
    // the text; if not, it is typed once more.
    auto since = std::make_shared<QElapsedTimer>();
    auto tries = std::make_shared<int>(0);
    return Step { u"type \"%1\""_s.arg(text), [this, text, since, tries] {
                      QQuickItem *focus = m_window ? m_window->activeFocusItem() : nullptr;
                      if (!focus || !(focus->inherits("QQuickTextInput") || focus->inherits("QQuickTextEdit")))
                          return false;
                      if (!since->isValid())
                          since->start();
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
                      if (*tries == 0 && !QGuiApplication::inputMethod()->isVisible() && since->elapsed() < 3000)
                          return false;
                      if (*tries == 0 && since->elapsed() < 800)
                          return false;   // the keyboard settles
#endif
                      const QString plain = text;
                      const auto holds = [focus, plain] {
                          QString value = focus->property("text").toString();
                          // Rich text: compare without the markup
                          value.remove(QRegularExpression(u"<[^>]*>"_s));
                          return value.contains(plain);
                      };
                      if (*tries > 0) {
                          if (holds()) {
                              *tries = 0;
                              since->invalidate();
                              return true;
                          }
                          if (since->elapsed() < 1000 || *tries >= 2)
                              return false;
                      }
                      for (const QChar c : text) {
                          if (c == u'\n')
                              sendKey(Qt::Key_Return, u"\r"_s);
                          else
                              sendKey(0, QString(c));
                      }
                      ++*tries;
                      since->restart();
                      return false;
                  } };
}

UiTest::Step UiTest::typeTime(const QString &time)
{
    // A time field ("99:99" input mask): from the start, the digits overwrite what is there
    auto sent = std::make_shared<bool>(false);
    return Step { u"type the time %1"_s.arg(time), [this, time, sent] {
                      QQuickItem *focus = m_window ? m_window->activeFocusItem() : nullptr;
                      if (!focus || !focus->inherits("QQuickTextInput"))
                          return false;
                      if (!*sent) {
                          // Not the Home key: on macOS it does not go to the start of the field
                          focus->setProperty("cursorPosition", 0);
                          for (const QChar c : time)
                              if (c.isDigit())
                                  sendKey(0, QString(c));
                          *sent = true;
                      }
                      if (focus->property("text").toString() != time)
                          return false;
                      *sent = false;
                      return true;
                  } };
}

UiTest::Step UiTest::clearField()
{
    return Step { u"clear the field"_s, [this] {
                      QQuickItem *focus = m_window ? m_window->activeFocusItem() : nullptr;
                      if (!focus || !(focus->inherits("QQuickTextInput") || focus->inherits("QQuickTextEdit")))
                          return false;
                      // A tap in the middle puts the cursor there: clear from the end
                      const int length = focus->property("text").toString().length();
                      if (focus->property("cursorPosition").isValid())
                          focus->setProperty("cursorPosition", length);
                      for (int i = 0; i < 40 && !focus->property("text").toString().isEmpty(); ++i)
                          sendKey(Qt::Key_Backspace);
                      return focus->property("text").toString().isEmpty();
                  } };
}

// Students page: search the student by name and open the page (independent of what an
// earlier case left in the search field or how far the list is scrolled)
QList<UiTest::Step> UiTest::openStudent(const QString &name)
{
    return { tab(u"Schüler"_s), tap(u"edit:^Schüler suchen$"_s), clearField(),
             type(name.section(u' ', 0, 0)),
             tapUntil(u"^%1$"_s.arg(QRegularExpression::escape(name)), u"^Unterricht wählen$"_s) };
}

UiTest::Step UiTest::key(int k, const QString &what)
{
    return Step { what, [this, k] {
                      sendKey(k);
                      return true;
                  } };
}

UiTest::Step UiTest::check(const QString &what, std::function<bool()> test, int timeoutMs)
{
    return Step { what, test, timeoutMs };
}

UiTest::Step UiTest::act(const QString &what, std::function<void()> action)
{
    return Step { what, [action] {
                      action();
                      return true;
                  } };
}

void UiTest::touchTap(const QPointF &scenePoint, int holdMs)
{
    // A finger, not the mouse: Qt Quick treats touch differently (the system selects text)
    static QPointingDevice *finger = QTest::createTouchDevice();
    if (!m_window)
        return;
    const QPoint p = scenePoint.toPoint();
    QTest::touchEvent(m_window, finger).press(0, p, m_window);
    if (holdMs <= 0) {
        QTest::touchEvent(m_window, finger).release(0, p, m_window);
        return;
    }
    QPointer<QQuickWindow> window(m_window);
    QTimer::singleShot(holdMs, this, [window, p] {
        if (window)
            QTest::touchEvent(window, finger).release(0, p, window);
    });
}

QPointF UiTest::wordInNote(const QString &word) const
{
    // Middle of a word in the note field, in window coordinates (null if not there)
    Node n;
    if (!find(u"edit:^Notiz$"_s, &n) || !n.item)
        return {};
    QString plain;
    QMetaObject::invokeMethod(n.item, "getText", Q_RETURN_ARG(QString, plain), Q_ARG(int, 0),
                              Q_ARG(int, n.item->property("length").toInt()));
    const int at = plain.indexOf(word);
    if (at < 0)
        return {};
    QRectF a, b;
    QMetaObject::invokeMethod(n.item, "positionToRectangle", Q_RETURN_ARG(QRectF, a), Q_ARG(int, at));
    QMetaObject::invokeMethod(n.item, "positionToRectangle", Q_RETURN_ARG(QRectF, b), Q_ARG(int, at + int(word.size())));
    return n.item->mapToScene(QPointF((a.left() + b.right()) / 2, (a.top() + a.bottom()) / 2));
}

// ---------------------------------------------------------------- text by finger (TextTouch)

QQuickItem *UiTest::textItem() const
{
    Node n;
    return find(m_textField, &n) ? n.item : nullptr;
}

QString UiTest::textPlain() const
{
    QQuickItem *t = textItem();
    if (!t)
        return {};
    QString plain;
    QMetaObject::invokeMethod(t, "getText", Q_RETURN_ARG(QString, plain), Q_ARG(int, 0),
                              Q_ARG(int, t->property("length").toInt()));
    return plain;
}

QRectF UiTest::textRectangle(int position) const
{
    // The same rule as TextTouch.rectangleAt: Qt 6.8's TextInput.positionToRectangle
    // leaves out the field's padding, a TextEdit's positionToRectangle has it in.
    QQuickItem *t = textItem();
    QRectF r;
    if (!t)
        return r;
    QMetaObject::invokeMethod(t, "positionToRectangle", Q_RETURN_ARG(QRectF, r), Q_ARG(int, position));
    if (!t->property("lineCount").isValid())
        r.translate(t->property("leftPadding").toReal(), t->property("topPadding").toReal());
    return r;
}

QPointF UiTest::textPoint(const QString &word, int part) const
{
    // In window coordinates: 0 the middle of the word, 1 its start, 2 its end, 3 an empty
    // place in the field after the whole text (below the last line), 4 just right of the
    // word's end (on its line)
    QQuickItem *t = textItem();
    if (!t)
        return {};
    const QString plain = textPlain();
    const int at = part == 3 ? int(plain.size()) : int(plain.indexOf(word));
    if (at < 0)
        return {};
    const int end = part == 3 ? at : at + int(word.size());
    const QRectF a = textRectangle(at);
    const QRectF b = textRectangle(end);
    const qreal y = (a.top() + a.bottom()) / 2;
    QPointF p;
    switch (part) {
    case 1: p = { a.left() + 3, y }; break;
    case 2: p = { b.left() - 3, y }; break;
    case 4: p = { b.left() + 8, y }; break;
    case 3: {
        // Below the last line (the field is taller than its text), else right of its end
        const qreal below = b.bottom() + b.height();
        p = below < t->height() - 8 ? QPointF(b.left(), below) : QPointF(std::min(b.left() + 40, t->width() - 20), y);
        break;
    }
    default: p = { (a.left() + b.left()) / 2, y }; break;
    }
    return t->mapToScene(p);
}

QString UiTest::textSelection() const
{
    QQuickItem *t = textItem();
    return t ? t->property("selectedText").toString() : QString();
}

QString UiTest::textMarkup() const
{
    QQuickItem *t = textItem();
    if (!t || !t->parentItem())
        return {};
    for (QObject *child : t->parentItem()->children()) {
        if (QByteArray(child->metaObject()->className()).contains("TextFormatter")) {
            QString markup;
            QMetaObject::invokeMethod(child, "markup", Q_RETURN_ARG(QString, markup));
            return markup;
        }
    }
    return {};
}

QRectF UiTest::handleLine(bool end) const
{
    // The line a handle is placed on (TextTouch), in the field's coordinates
    QQuickItem *t = textItem();
    if (!t)
        return {};
    const auto handles = t->findChildren<QQuickItem *>(end ? u"textTouchEnd"_s : u"textTouchStart"_s);
    if (handles.isEmpty() || !handles.first()->isVisible())
        return {};
    return handles.first()->property("line").toRectF();
}

QPointF UiTest::handlePoint(bool end) const
{
    // The knob of a selection handle (TextTouch), in window coordinates
    QQuickItem *t = textItem();
    if (!t)
        return {};
    const auto handles = t->findChildren<QQuickItem *>(end ? u"textTouchEnd"_s : u"textTouchStart"_s);
    if (handles.isEmpty() || !handles.first()->isVisible())
        return {};
    QQuickItem *h = handles.first();
    const QRectF line = h->property("line").toRectF();
    const qreal knob = 14;
    return h->mapToScene(QPointF(h->width() / 2, end ? line.height() + knob / 2 : 22 + knob / 2));
}

bool UiTest::handlesOnWord(const QString &word) const
{
    // A handle that is off by the field's padding (Qt 6.8, TextInput.positionToRectangle)
    // sits beside the text instead of on it. Compare the handle's line with the rectangle
    // the text has there, both in the field's coordinates.
    const QString plain = textPlain();
    const int at = int(plain.indexOf(word));
    if (at < 0)
        return false;
    const QRectF start = handleLine(false);
    const QRectF end = handleLine(true);
    if (start.isNull() || end.isNull())
        return false;
    const QRectF a = textRectangle(at);
    const QRectF b = textRectangle(at + int(word.size()));
    constexpr qreal tolerance = 0.6;
    return qAbs(start.x() - a.x()) <= tolerance && qAbs(start.y() - a.y()) <= tolerance
           && qAbs(end.x() - b.x()) <= tolerance && qAbs(end.y() - b.y()) <= tolerance;
}

void UiTest::finger(int state, const QPointF &scenePoint)
{
    static QPointingDevice *device = QTest::createTouchDevice();
    if (!m_window)
        return;
    const QPoint p = scenePoint.toPoint();
    if (state == 0)
        QTest::touchEvent(m_window, device).press(0, p, m_window);
    else if (state == 1)
        QTest::touchEvent(m_window, device).move(0, p, m_window);
    else
        QTest::touchEvent(m_window, device).release(0, p, m_window);
}

UiTest::Step UiTest::fingerTaps(const QString &word, int count, int part)
{
    // count taps 80 ms apart; what is selected right after the last touch (before the finger
    // lifts) goes to m_atPress
    return Step { u"%1× tap on \"%2\""_s.arg(count).arg(word), [this, word, count, part] {
                      const QPointF p = textPoint(word, part);
                      if (p.isNull())
                          return false;
                      m_fingerDone = false;
                      auto left = std::make_shared<int>(count);
                      auto one = std::make_shared<std::function<void()>>();
                      *one = [this, p, left, one] {
                          finger(0, p);
                          if (--*left == 0)
                              m_atPress = textSelection();
                          finger(2, p);
                          if (*left > 0)
                              QTimer::singleShot(80, this, *one);
                          else
                              m_fingerDone = true;
                      };
                      (*one)();
                      return true;
                  } }
        ;
}

UiTest::Step UiTest::fingerLong(const QString &word, int part)
{
    // Press, hold 700 ms (what is selected then: m_atPress), lift
    return Step { u"long press on \"%1\""_s.arg(word), [this, word, part] {
                      const QPointF p = textPoint(word, part);
                      if (p.isNull())
                          return false;
                      m_fingerDone = false;
                      m_atPress.clear();
                      finger(0, p);
                      QTimer::singleShot(700, this, [this, p] {
                          m_atPress = textSelection();
                          m_menuAtPress = menuShown();
                          finger(2, p);
                          m_fingerDone = true;
                      });
                      return true;
                  } };
}

UiTest::Step UiTest::fingerDrag(std::function<QPointF()> from, std::function<QPointF()> to, int ms)
{
    // A finger from one point to another in ~20 steps
    return Step { u"drag with a finger"_s, [this, from, to, ms] {
                      const QPointF a = from(), b = to();
                      if (a.isNull() || b.isNull())
                          return false;
                      m_fingerDone = false;
                      finger(0, a);
                      const int steps = 20;
                      for (int i = 1; i <= steps; ++i) {
                          QTimer::singleShot(ms * i / steps, this, [this, a, b, i] {
                              const QPointF p = a + (b - a) * (qreal(i) / steps);
                              finger(1, p);
                              if (i == steps) {
                                  finger(2, p);
                                  m_fingerDone = true;
                              }
                          });
                      }
                      return true;
                  } };
}

UiTest::Step UiTest::fingerDone()
{
    return Step { u"the finger lifted"_s, [this] { return m_fingerDone; } };
}

bool UiTest::menuShown() const
{
    Node n;
    return find(u"^(Kopieren|Einsetzen|Auswählen|Alles auswählen)$"_s, &n);
}

QString UiTest::menuItems() const
{
    QStringList items;
    for (const QString &label : { u"Ausschneiden"_s, u"Kopieren"_s, u"Auswählen"_s, u"Einsetzen"_s, u"Alles auswählen"_s }) {
        Node n;
        if (find(u"^"_s + label + u"$"_s, &n))
            items << label;
    }
    return items.join(u", "_s);
}

QString UiTest::noteSelection() const
{
    Node n;
    return find(u"edit:^Notiz$"_s, &n) && n.item ? n.item->property("selectedText").toString() : QString();
}

UiTest::Step UiTest::wait(int ms)
{
    auto since = std::make_shared<QElapsedTimer>();
    return Step { u"wait %1 ms"_s.arg(ms), [since, ms] {
                      if (!since->isValid())
                          since->start();
                      if (since->elapsed() < ms)
                          return false;
                      since->invalidate();
                      return true;
                  },
                  ms + 2000 };
}

UiTest::Step UiTest::snap(const QString &name)
{
    return Step { u"screenshot %1"_s.arg(name), [this, name] {
                      // Not while a page slides in: the page below is still there and its
                      // colours would count as the background of the new page's texts
                      if (busy())
                          return false;
                      shot(name);
                      // Every screenshot is also a check that all text on it can be read
                      for (const QString &t : unreadable())
                          if (!m_unreadable.contains(t))
                              m_unreadable << t;
                      return true;
                  } };
}

// ------------------------------------------------------------------------ running

void UiTest::next()
{
    if (m_case < 0 || m_case >= m_cases.size() || m_step >= m_cases[m_case].steps.size()) {
        if (m_case >= 0 && m_case < m_cases.size())
            finishCase();
        ++m_case;
        m_step = 0;
        m_stepStarted = false;
        if (m_case >= m_cases.size()) {
            report();
            return;
        }
        qInfo("ui test: %s", qPrintable(m_cases[m_case].name));
        // After a restart the editor is open with the draft: the first case starts from there
        if (m_case == 0 ? m_phase != u"restart"_s : !m_cases[m_case - 1].keepScreen)
            resetToToday();
        s_warnings.clear();
        m_unreadable.clear();
        m_results << Result { m_cases[m_case].name, m_cases[m_case].title };
        m_caseTimer.start();
        QTimer::singleShot(kSettleMs * 2, this, &UiTest::next);
        return;
    }
    Step &step = m_cases[m_case].steps[m_step];
    if (!m_stepStarted) {
        m_stepStarted = true;
        m_stepTimer.start();
    }
    if (step.run()) {
        ++m_step;
        m_stepStarted = false;
        QTimer::singleShot(kSettleMs, this, &UiTest::next);
        return;
    }
    if (m_stepTimer.elapsed() > step.timeoutMs) {
        Result &r = m_results.last();
        r.passed = false;
        r.failure = u"step %1: %2"_s.arg(m_step + 1).arg(step.what);
        const QString name = u"fail-%1"_s.arg(m_cases[m_case].name);
        shot(name);
        QFile file(QDir(m_folder).filePath(name + u".txt"_s));
        if (file.open(QIODevice::WriteOnly | QIODevice::Text))
            file.write(dump().toUtf8());
        m_step = m_cases[m_case].steps.size();   // on to the next case
        m_stepStarted = false;
        QTimer::singleShot(kSettleMs, this, &UiTest::next);
        return;
    }
    QTimer::singleShot(kPollMs, this, &UiTest::next);
}

void UiTest::finishCase()
{
    Result &r = m_results.last();
    if (r.passed) {
        // What the screen looked like at the end (for comparing platforms)
        shot(u"case-%1"_s.arg(r.name));
        // (not in the middle of a page transition, see snap())
        for (const QString &t : busy() ? QStringList() : unreadable())
            if (!m_unreadable.contains(t))
                m_unreadable << t;
        if (!m_unreadable.isEmpty()) {
            r.passed = false;
            r.failure = u"text not readable: "_s + m_unreadable.join(u"; "_s);
        }
    }
    r.ms = m_caseTimer.elapsed();
    r.warnings = s_warnings;
    if (!s_warnings.isEmpty() && r.passed) {
        r.passed = false;
        r.failure = u"QML warnings"_s;
    }
    qInfo("ui test: %s %s%s", qPrintable(r.name), r.passed ? "passed" : "FAILED",
          r.passed ? "" : qPrintable(u" – "_s + r.failure));
}

void UiTest::report()
{
    int failed = 0;
    QJsonArray cases;
    QString md = u"# Qupil UI test\n\n- platform: %1 (%2), Qt %3\n- window: %4 × %5\n\n"_s
                     .arg(QSysInfo::prettyProductName(), QGuiApplication::platformName(), QString::fromLatin1(qVersion()))
                     .arg(m_window ? m_window->width() : 0)
                     .arg(m_window ? m_window->height() : 0);
    md += u"| | Case | Time | Failure / note |\n|---|---|---|---|\n"_s;
    for (const Result &r : m_results) {
        if (!r.passed)
            ++failed;
        cases.append(QJsonObject { { u"name"_s, r.name }, { u"title"_s, r.title }, { u"passed"_s, r.passed },
                                   { u"note"_s, r.note },
                                   { u"failure"_s, r.failure }, { u"ms"_s, r.ms },
                                   { u"warnings"_s, QJsonArray::fromStringList(r.warnings) } });
        md += u"| %1 | %2 – %3 | %4 s | %5 |\n"_s.arg(r.passed ? u"✅"_s : u"❌"_s, r.name, r.title)
                  .arg(r.ms / 1000.0, 0, 'f', 1)
                  .arg(QString(r.failure.isEmpty() ? r.note : r.failure).replace(u'|', u'/'));
    }
    for (const Result &r : m_results) {
        if (r.warnings.isEmpty())
            continue;
        md += u"\n## QML warnings in %1\n\n```\n%2\n```\n"_s.arg(r.name, r.warnings.join(u'\n'));
    }
    md += u"\n%1 of %2 cases passed.\n"_s.arg(m_results.size() - failed).arg(m_results.size());
    const QJsonObject result { { u"platform"_s, QSysInfo::prettyProductName() },
                               { u"qpa"_s, QGuiApplication::platformName() },
                               { u"qt"_s, QString::fromLatin1(qVersion()) },
                               { u"failed"_s, failed },
                               { u"cases"_s, cases } };
    QFile json(QDir(m_folder).filePath(u"results.json"_s));
    if (json.open(QIODevice::WriteOnly))
        json.write(QJsonDocument(result).toJson());
    QFile text(QDir(m_folder).filePath(u"results.md"_s));
    if (text.open(QIODevice::WriteOnly | QIODevice::Text))
        text.write(md.toUtf8());
    qInfo("ui test: %lld of %lld cases passed (%s)", qlonglong(m_results.size() - failed),
          qlonglong(m_results.size()), qPrintable(QDir::toNativeSeparators(m_folder)));
    // "draft": Qupil stays open with the unsaved note, the system ends it from outside;
    // "select": stays open for the touch tests from outside; "metronome": stays open and
    // plays, the platform test puts Qupil into the background
    if (m_phase != u"draft"_s && m_phase != u"select"_s && m_phase != u"metronome"_s)
        QCoreApplication::exit(failed == 0 ? EXIT_SUCCESS : 1);
}

// ------------------------------------------------------------------------ the cases

QString UiTest::runningMembership() const
{
    if (!m_window)
        return {};
    for (QObject *o : m_window->findChildren<QObject *>(u"scheduleOverview"_s)) {
        const QVariantList students = o->property("running").toMap().value(u"students"_s).toList();
        if (!students.isEmpty())
            return students.first().toMap().value(u"membership_id"_s).toString();
    }
    return {};
}

QStringList UiTest::allLessons() const
{
    QStringList ids;
    for (int day = 0; day <= 6; ++day)   // 0 = Monday
        for (const QVariant &l : m_data->lessonsOn(day))
            ids << l.toMap().value(u"id"_s).toString();
    for (const QVariant &l : m_data->irregularLessons())
        ids << l.toMap().value(u"id"_s).toString();
    ids.removeDuplicates();
    return ids;
}

QString UiTest::latestNote(const QString &membership) const
{
    const QVariantList notes = m_data->notes(membership);
    return notes.isEmpty() ? QString() : m_data->plainText(notes.first().toMap().value(u"content"_s).toString());
}

// Tab bar at the bottom (phone) or side (desktop): the tab, not a button of the page with the same name
UiTest::Step UiTest::tab(const QString &name)
{
    Step step = tap(u"tab:^%1$"_s.arg(QRegularExpression::escape(name)));
    step.what = u"tab \"%1\""_s.arg(name);
    return step;
}

void UiTest::addRestartPhase()
{
    Case &c = add(u"restart-draft"_s, u"after a restart the unsaved note is in the editor again"_s);
    c.keepScreen = true;
    // The reminders "at the start" come up too; their dialog lies under the editor, so its
    // "OK" is not tapped then (a tap there hit the editor's Save while it slid in, iPhone)
    auto membership = std::make_shared<QString>();
    auto hasRestartTask = std::make_shared<bool>(false);
    const auto addIfTask = [&c, hasRestartTask](const Step &step) {
        c.steps << Step { step.what, [hasRestartTask, step] { return !*hasRestartTask || step.run(); },
                          step.timeoutMs };
    };
    c.steps << see(u"^Notiz speichern$"_s)
            << tapIfThere(u"^OK$"_s, 3000, u"close the reminders shown at the start (if any)"_s)
            << check(u"the draft is kept"_s, [this, membership] {
                   const QString draft = m_app->keptDraft(u"note"_s);
                   *membership = QJsonDocument::fromJson(draft.toUtf8()).object().value(u"membershipId"_s).toString();
                   return draft.contains(u"Vor dem Neustart"_s);
               })
            << see(u"^Notiz speichern$"_s)
            << check(u"the tuning tone's pitch is kept (442 Hz)"_s,
                     [this] { return m_metronome && m_metronome->property("pitch").toInt() == 442; })
            << snap(u"restart-draft"_s)
            << tap(u"^Abbrechen$"_s)
            << gone(u"^Notiz speichern$"_s)
            // Where the reminders came up under the editor (iPhone, iPad), they are in front now
            << tapIfThere(u"^OK$"_s, 3000, u"close the reminders that were under the editor (if any)"_s)
            << check(u"the draft is gone after cancelling"_s, [this] { return m_app->keptDraft(u"note"_s).isEmpty(); })
            << check(u"the draft was not saved as a note"_s, [this, membership] {
                   return !membership->isEmpty() && !latestNote(*membership).contains(u"Vor dem Neustart"_s);
               })
            // Real restart: test mode is off again, the saved sample task is still there.
            << check(u"test mode is off after the restart"_s, [this] {
                   return !m_app->testMode() && m_app->databasePath().endsWith(u"/qupil.db"_s);
               })
            << tab(u"Mehr"_s) << tap(u"^Einstellungen$"_s) << tap(u"^Über Qupil"_s) << gone(u"^Darstellung$"_s);
    for (int i = 0; i < 7; ++i)
        c.steps << tap(u"^Version "_s, u"tap the version (%1)"_s.arg(i + 1));
    c.steps << check(u"test mode on after the restart"_s, [this] { return m_app->testMode(); }, 15000)
            << check(u"sample data ready after the restart"_s, [this] { return !m_app->busy(); }, 30000)
            << act(u"look for the sample task of the first run"_s, [this, hasRestartTask] {
                   *hasRestartTask = false;
                   for (const QVariant &v : m_data->students()) {
                       const QVariantMap s = v.toMap();
                       if (s.value(u"name"_s).toString() != u"Lena Muster"_s)
                           continue;
                       for (const QVariant &m : m_data->student(s.value(u"id"_s).toString()).value(u"memberships"_s).toList()) {
                           if (!m.toMap().value(u"active"_s).toBool())
                               continue;
                           for (const QVariant &t : m_data->practiceTasks(m.toMap().value(u"id"_s).toString()))
                               if (t.toMap().value(u"title"_s).toString() == u"Neustart-Aufgabe"_s)
                                   *hasRestartTask = true;
                       }
                   }
               });
    for (const Step &step : openStudent(u"Lena Muster"_s))
        addIfTask(step);
    addIfTask(see(u"^Neustart-Aufgabe$"_s));
    addIfTask(tap(u"^Neustart-Aufgabe$"_s, u"unfold the saved task"_s));
    addIfTask(see(u"^Nach Neustart$"_s));
    addIfTask(see(u"^Stunde heute abgeschlossen$"_s));
    addIfTask(see(u"^Unterrichtsverlauf$"_s));
    addIfTask(see(u"^Stunde vom "_s));
    addIfTask(snap(u"restart-practice-task"_s));
    c.steps << check(u"the task, its point and the finished lesson survived the real restart (where the first run created them)"_s,
                     [this, hasRestartTask] {
                         if (!*hasRestartTask)
                             return true;   // a platform run that split the cases did not run practice-tasks
                         for (const QVariant &v : m_data->students()) {
                             const QVariantMap s = v.toMap();
                             if (s.value(u"name"_s).toString() != u"Lena Muster"_s)
                                 continue;
                             for (const QVariant &m : m_data->student(s.value(u"id"_s).toString()).value(u"memberships"_s).toList()) {
                                 if (!m.toMap().value(u"active"_s).toBool())
                                     continue;
                                 const QString mid = m.toMap().value(u"id"_s).toString();
                                 const QVariantList tasks = m_data->practiceTasks(mid);
                                 if (tasks.size() != 1)
                                     continue;
                                 const QVariantMap t = tasks.first().toMap();
                                 const QVariantList ps = t.value(u"points"_s).toList();
                                 const QVariantList lessons = m_data->practiceLessons(mid);
                                 if (t.value(u"title"_s).toString() != u"Neustart-Aufgabe"_s || ps.size() != 1
                                     || ps.first().toMap().value(u"text"_s).toString() != u"Nach Neustart"_s
                                     || lessons.size() != 1)
                                     continue;
                                 const QVariantList snapTasks = lessons.first().toMap().value(u"tasks"_s).toList();
                                 if (snapTasks.size() != 1)
                                     continue;
                                 const QVariantMap snapTask = snapTasks.first().toMap();
                                 const QVariantList snapPoints = snapTask.value(u"points"_s).toList();
                                 if (snapTask.value(u"title"_s).toString() == u"Neustart-Aufgabe"_s
                                     && snapPoints.size() == 1
                                     && snapPoints.first().toMap().value(u"text"_s).toString() == u"Nach Neustart"_s)
                                     return true;
                             }
                         }
                         return false;
                     })
            // Damaged sample database: the error dialog appears, nothing is deleted, the
            // deliberate reset replaces only the sample data.
            << act(u"leave test mode for the damage check"_s, [this] { m_app->setTestMode(false); })
            << check(u"normal mode again"_s, [this] { return !m_app->testMode(); }, 10000)
            << act(u"damage the saved sample database"_s, [this] {
                   const QString testDb = QFileInfo(m_app->databasePath()).absolutePath() + u"/testmode/qupil.db"_s;
                   QFile f(testDb);
                   if (f.open(QIODevice::WriteOnly)) {
                       f.write("damaged sample database");
                       f.close();
                   }
               })
            << tab(u"Mehr"_s) << tap(u"^Einstellungen$"_s) << tap(u"^Über Qupil"_s) << gone(u"^Darstellung$"_s);
    for (int i = 0; i < 7; ++i)
        c.steps << tap(u"^Version "_s, u"tap the version (%1)"_s.arg(i + 1));
    c.steps << see(u"^Abbrechen$"_s)
            << see(u"button:^Testdaten zurücksetzen$"_s)
            << snap(u"practice-error"_s)
            << check(u"the damaged file is still there, test mode stayed off"_s, [this] {
                   const QString testDb = QFileInfo(m_app->databasePath()).absolutePath() + u"/testmode/qupil.db"_s;
                   QFile f(testDb);
                   return !m_app->testMode() && !m_app->testModeError().isEmpty() && f.open(QIODevice::ReadOnly)
                          && f.readAll() == QByteArray("damaged sample database");
               })
            << tap(u"^Abbrechen$"_s)
            << gone(u"^Abbrechen$"_s)
            << check(u"cancelling the error changed nothing"_s, [this] {
                   return m_app->testModeError().isEmpty() && !m_app->testMode();
               })
            << tap(u"^Version "_s, u"tap the version again (%1)"_s.arg(1));
    for (int i = 2; i <= 7; ++i)
        c.steps << tap(u"^Version "_s, u"tap the version again (%1)"_s.arg(i));
    c.steps << see(u"^Abbrechen$"_s)
            << tap(u"button:^Testdaten zurücksetzen$"_s, u"reset the damaged sample data deliberately"_s)
            << check(u"fresh sample data ready, test mode on"_s, [this] {
                   return m_app->testMode() && !m_app->busy() && m_app->testModeError().isEmpty()
                          && m_app->databasePath().endsWith(u"/testmode/qupil.db"_s);
               }, 30000)
            << check(u"no old sample task or lesson history left"_s, [this] {
                   return m_app->store()->select(u"practice_task"_s).isEmpty()
                          && m_app->store()->select(u"task_point"_s).isEmpty()
                          && m_app->store()->select(u"lesson_close"_s).isEmpty();
               })
            << check(u"overview shown after the reset"_s,
                     [this] { return windowProperty("currentPage").toInt() == 0; })
            << snap(u"practice-after-error-reset"_s);
}

void UiTest::addResetPhase()
{
    // Settings › Data › reset: the setup screen of a new install, nothing of the old
    // accounts and pairings left; then back with the backup it made just before
    Case &c = add(u"reset"_s, u"reset Qupil on this device, then restore the data from before"_s);
    struct Before {
        int students = -1;
        QString deviceId;
    };
    auto before = std::make_shared<Before>();
    c.steps << act(u"accounts, pairing and a draft to forget"_s, [this, before] {
                   before->students = m_app->info().value(u"students"_s).toInt();
                   before->deviceId = m_app->database()->meta(u"device_id"_s);
                   QSettings s;
                   s.setValue(u"sync/server"_s, u"https://cloud.example.org"_s);
                   s.setValue(u"wifi/peers"_s, QByteArray("[]"));
                   s.setValue(u"draft/note"_s, u"{}"_s);
                   s.setValue(u"appearance/kept"_s, u"yes"_s);
                   s.sync();
                   if (auto *sync = SyncController::instance())
                       sync->setDeviceName(u"UI-Test-Gerät"_s);
                   if (auto *wifi = WifiController::instance())
                       wifi->setEnabled(false);
               })
            << check(u"there is data to reset"_s, [before] { return before->students > 0 && !before->deviceId.isEmpty(); })
            << tab(u"Mehr"_s) << tap(u"^Einstellungen$"_s) << tap(u"^Daten und Backups"_s)
            << see(u"^Backup erstellen$"_s)
            << tap(u"^Qupil auf diesem Gerät zurücksetzen$"_s)
            // (texts without a name for screen readers are not seen: the dialog's buttons)
            << see(u"button:^Zurücksetzen$"_s)
            << snap(u"reset-confirm"_s)
            << tap(u"^Zurücksetzen$"_s)
            << check(u"the setup screen of a new install"_s, [this] { return m_app->phase() == AppController::Setup; }, 10000)
            << check(u"no data open, no database file"_s, [this] {
                   return !m_app->database()->isOpen()
                       && !QFileInfo::exists(m_app->info().value(u"databasePath"_s).toString());
               })
            << check(u"Nextcloud, Wi-Fi and drafts forgotten, the appearance kept"_s, [] {
                   QSettings s;
                   return !s.contains(u"sync/server"_s) && !s.contains(u"wifi/peers"_s) && !s.contains(u"draft/note"_s)
                       && s.value(u"appearance/kept"_s).toString() == u"yes"_s;
               })
            << check(u"the sync has no account and the device name of a new install"_s, [] {
                   auto *sync = SyncController::instance();
                   return sync && sync->server().isEmpty() && !sync->connected()
                       && sync->deviceName() != u"UI-Test-Gerät"_s;
               })
            << check(u"Wi-Fi: no pairings, on again"_s, [] {
                   auto *wifi = WifiController::instance();
                   return wifi && wifi->peers().isEmpty() && wifi->enabled();
               })
            << check(u"the backup from just before is offered"_s,
                     [this] { return m_app->resetBackup().value(u"url"_s).toUrl().isLocalFile(); })
            << see(u"button:^Wiederherstellen$"_s)
            << snap(u"reset-setup"_s)
            << tap(u"^Wiederherstellen$"_s)
            << see(u"^Weiter$"_s)
            << tap(u"^Weiter$"_s)
            << check(u"the data is back"_s, [this, before] {
                   return m_app->phase() == AppController::Ready
                       && m_app->info().value(u"students"_s).toInt() == before->students;
               }, 15000)
            << check(u"a new device id (the restored copy is a new device for the sync)"_s, [this, before] {
                   const QString id = m_app->database()->meta(u"device_id"_s);
                   return !id.isEmpty() && id != before->deviceId;
               })
            << check(u"the backup is no longer offered"_s, [this] { return m_app->resetBackup().isEmpty(); })
            << check(u"the old device id is on the list of device files to delete"_s, [before] {
                   return QSettings().value(u"device/remove"_s).toStringList().contains(before->deviceId);
               })
            << check(u"the data belong to this device, and no system backup takes its mark along"_s, [this] {
                   const QString mark = QFileInfo(m_app->info().value(u"databasePath"_s).toString()).dir().filePath(u"device-mark"_s);
                   return QFileInfo::exists(mark) && ThisDevice::isKeptOutOfBackups(mark) && !ThisDevice::id().isEmpty()
                       && !m_app->database()->meta(u"device_mark"_s).isEmpty() && !m_app->database()->meta(u"device_mark"_s).startsWith(u"new"_s)
                       && m_app->database()->isSettled() && Qupil::DeviceMark::noteSent(u"ui-test"_s, Qupil::DeviceMark::sent(u"ui-test"_s).seq + 1, 1);   // the settings say "kept"
               })
            << act(u"appearance setting of the test removed"_s, [] { QSettings().remove(u"appearance/kept"_s); });

    // A newer Qupil on another device sent something this version does not know: kept back,
    // counted, and More tells to update (the sync card comes up for it)
    Case &hint = add(u"update-hint"_s, u"changes from a newer Qupil: More asks for an update"_s);
    hint.steps << check(u"nothing held back yet"_s, [this] { return m_app->info().value(u"heldBack"_s).toInt() == 0; })
               << act(u"a change from a newer Qupil arrives"_s, [this] {
                      const Qupil::Change c { u"0190a0b0-0000-7000-8000-0000000000ff"_s, 1,
                                              m_app->database()->clock().now(), u"future_thing"_s,
                                              u"0190a0b0-6666-7000-8000-000000000001"_s, { { u"title"_s, u"Neu"_s } } };
                      m_app->store()->applyRemote({ c });
                      m_app->refreshInfo();
                  })
               << check(u"held back: one change"_s, [this] { return m_app->info().value(u"heldBack"_s).toInt() == 1; })
               << tab(u"Mehr"_s)
               << see(u"^Bitte Qupil aktualisieren, 1 Änderung von einem neueren Qupil kann hier noch nicht angezeigt werden$"_s)
               << snap(u"update-hint"_s);
}

void UiTest::addDraftPhase()
{
    Case &c = add(u"draft-prepare"_s, u"an unsaved note, then the system ends Qupil (from outside)"_s);
    c.keepScreen = true;
    c.steps << act(u"tuning tone at 442 Hz"_s, [this] { if (m_metronome) m_metronome->setProperty("pitch", 442); })
            << tapIfThere(u"^OK$"_s, 3000, u"close the reminders shown at the start (if any)"_s)
            << tap(u"^Notiz$"_s) << see(u"^Notiz speichern$"_s)
            << tap(u"edit:^Notiz$"_s) << type(u"Vor dem Neustart getippt"_s);
}

void UiTest::addSelectPhase()
{
    // Three lines: a word at the start of the first line (the system's menu for the
    // selection comes up right where the format buttons are), a phrase, words further down
    static const QString html = u"<p>Tonleitern G-Dur und D-Dur langsam üben</p>"
                                "<p>Etüde Nr. 3 bis Takt 16 mit Metronom</p>"
                                "<p>Vortragsstück: Bogeneinteilung im Mittelteil</p>"_s;
    Case &c = add(u"select-prepare"_s, u"a note with three lines, positions logged for touch tests from outside"_s);
    c.keepScreen = true;
    c.steps << tap(u"^Notiz$"_s) << see(u"^Notiz speichern$"_s)
            << act(u"three lines of text"_s, [this] {
                   Node n;
                   if (!find(u"edit:^Notiz$"_s, &n) || !n.item)
                       return;
                   n.item->setProperty("text", html);
                   n.item->forceActiveFocus();
                   n.item->setProperty("cursorPosition", n.item->property("length"));
                   // What the keyboard sends to the field (iOS replaced a word once)
                   n.item->installEventFilter(this);
                   m_traceTimer.setInterval(200);
                   connect(&m_traceTimer, &QTimer::timeout, this, &UiTest::traceSelection, Qt::UniqueConnection);
                   m_traceTimer.start();
               })
            << check(u"the text is there"_s, [this] {
                   Node n;
                   return find(u"edit:^Notiz$"_s, &n) && n.item && n.item->property("length").toInt() > 100;
               })
            << snap(u"select-prepare"_s);
}

void UiTest::addMetronomePhase()
{
    // The metronome plays on; every second Qupil logs "metronome: beat <n> session <kind>"
    // – from outside the test sends Qupil into the background and checks that the beats go
    // on (iOS: only with the audio session "Playback")
    Case &c = add(u"metronome-prepare"_s, u"the metronome plays, its beats logged for the background test from outside"_s);
    c.keepScreen = true;
    c.steps << tab(u"Metronom"_s) << see(u"^Im Takt tippen$"_s) << tap(u"^Start$"_s)
            << check(u"running"_s, [this] { return m_metronome && m_metronome->property("running").toBool(); })
            << act(u"log the beats"_s, [this] {
                   // Counted from the beats the sound output has played (processedUSecs)
                   connect(m_metronome, SIGNAL(beatChanged()), this, SLOT(countBeat()));
                   m_traceTimer.setInterval(1000);
                   // (no Qt::UniqueConnection: not allowed with a lambda, the connection fails)
                   connect(&m_traceTimer, &QTimer::timeout, this, [this] {
                       if (!m_metronome)
                           return;
#ifdef Q_OS_IOS
                       const char *session = qupilPlaybackAudioSessionSet() ? "playback" : "other";
#else
                       const char *session = "-";
#endif
                       qInfo("metronome: beat %lld running %d session %s", qlonglong(m_beatsHeard),
                             m_metronome->property("running").toBool() ? 1 : 0, session);
                   });
                   m_traceTimer.start();
               });
}

bool UiTest::eventFilter(QObject *watched, QEvent *event)
{
    // Select phase: every input method event to the note, and Qupil's commit of the input
    // method, in the log ("select: ime …")
    if (event->type() == QEvent::InputMethod) {
        const auto *e = static_cast<QInputMethodEvent *>(event);
        qInfo("select: ime commit '%s' preedit '%s' replace %d %d cursor %d",
              qPrintable(e->commitString()), qPrintable(e->preeditString()), e->replacementStart(),
              e->replacementLength(), watched->property("cursorPosition").toInt());
    }
    return QObject::eventFilter(watched, event);
}

void UiTest::countBeat()
{
    ++m_beatsHeard;
}

void UiTest::traceSelection()
{
    // Lines "select: …" in the log, each only when it changed. Coordinates are global and in
    // logical pixels (iOS: points; Android: times "dpr" for the screen's pixels)
    Node n;
    if (!m_window || !find(u"edit:^Notiz$"_s, &n) || !n.item)
        return;
    QQuickItem *text = n.item;
    const auto log = [this](const QString &key, const QString &line) {
        if (m_traced.value(key) == line)
            return;
        m_traced.insert(key, line);
        qInfo("select: %s", qPrintable(line));
    };
    const auto global = [](QQuickItem *item, QPointF p) { return item->mapToGlobal(p); };
    log(u"dpr"_s, u"dpr %1"_s.arg(m_window->effectiveDevicePixelRatio()));
    const QRectF field(global(text, { 0, 0 }), QSizeF(text->width(), text->height()));
    log(u"field"_s, u"field %1 %2 %3 %4"_s.arg(field.x(), 0, 'f', 1).arg(field.y(), 0, 'f', 1)
                       .arg(field.right(), 0, 'f', 1).arg(field.bottom(), 0, 'f', 1));
    const int length = text->property("length").toInt();
    QString plain;
    QMetaObject::invokeMethod(text, "getText", Q_RETURN_ARG(QString, plain), Q_ARG(int, 0), Q_ARG(int, length));
    for (const QString &word : { u"Tonleitern"_s, u"G-Dur"_s, u"D-Dur"_s, u"Etüde"_s, u"Metronom"_s,
                                 u"Bogeneinteilung"_s, u"Mittelteil"_s }) {
        const int at = plain.indexOf(word);
        if (at < 0)
            continue;
        QRectF a, b;
        QMetaObject::invokeMethod(text, "positionToRectangle", Q_RETURN_ARG(QRectF, a), Q_ARG(int, at));
        QMetaObject::invokeMethod(text, "positionToRectangle", Q_RETURN_ARG(QRectF, b), Q_ARG(int, at + int(word.size())));
        const QPointF p = global(text, a.topLeft()), q = global(text, b.bottomRight());
        log(u"word "_s + word, u"word %1 %2 %3 %4 %5"_s.arg(word).arg(p.x(), 0, 'f', 1).arg(p.y(), 0, 'f', 1)
                                   .arg(q.x(), 0, 'f', 1).arg(q.y(), 0, 'f', 1));
    }
    for (const QString &button : { u"Fett"_s, u"Kursiv"_s, u"Unterstrichen"_s, u"Textfarbe"_s }) {
        Node b;
        if (!find(u"^"_s + button + u"$"_s, &b) || !b.item)
            continue;
        const QPointF p = global(b.item, { b.item->width() / 2, b.item->height() / 2 });
        log(u"button "_s + button, u"button %1 %2 %3"_s.arg(button).arg(p.x(), 0, 'f', 1).arg(p.y(), 0, 'f', 1));
    }
    const int from = text->property("selectionStart").toInt(), to = text->property("selectionEnd").toInt();
    log(u"sel"_s, u"sel %1 %2 %3"_s.arg(from).arg(to).arg(text->property("selectedText").toString()));
    log(u"cursor"_s, u"cursor %1"_s.arg(text->property("cursorPosition").toInt()));
    log(u"preedit"_s, u"preedit '%1'"_s.arg(text->property("preeditText").toString()));
    // Qupil's own text menu (TextTouch) and where its items and the handles are
    log(u"menu"_s, u"menu "_s + menuItems());
    for (const QString &label : { u"Ausschneiden"_s, u"Kopieren"_s, u"Einsetzen"_s, u"Auswählen"_s }) {
        Node b;
        if (!find(u"^"_s + label + u"$"_s, &b) || !b.item)
            continue;
        const QPointF p = global(b.item, { b.item->width() / 2, b.item->height() / 2 });
        log(u"button "_s + label, u"button %1 %2 %3"_s.arg(label).arg(p.x(), 0, 'f', 1).arg(p.y(), 0, 'f', 1));
    }
    for (bool end : { false, true }) {
        const QPointF p = handlePoint(end);
        const QString name = end ? u"end"_s : u"start"_s;
        if (p.isNull())
            log(u"handle "_s + name, u"handle %1 -"_s.arg(name));
        else {
            const QPointF g = m_window->mapToGlobal(p);
            log(u"handle "_s + name, u"handle %1 %2 %3"_s.arg(name).arg(g.x(), 0, 'f', 1).arg(g.y(), 0, 'f', 1));
        }
    }
    for (QObject *child : text->parentItem() ? text->parentItem()->children() : QObjectList()) {
        if (QByteArray(child->metaObject()->className()).contains("TextFormatter")) {
            QString markup;
            QMetaObject::invokeMethod(child, "markup", Q_RETURN_ARG(QString, markup));
            log(u"markup"_s, u"markup "_s + QString(markup).replace(u'\n', u" / "_s));
        }
    }
}

// Text by finger – the rules of TextTouch.qml (docs/text-touch.md), each with real touch
// events, on every platform. Three lines of a note; each case opens and cancels the editor.
void UiTest::addTextTouchCases()
{
#ifdef Q_OS_IOS
    // TextTouch is off on iOS for now (the keyboard replaced words, TextTouch.qml: active);
    // the platform run from outside checks there that the text stays intact
    return;
#endif
    static const QString html = u"<p>Tonleitern G-Dur und D-Dur langsam üben</p>"
                                "<p>Etüde Nr. 3 bis Takt 16 mit Metronom</p>"
                                "<p>Vortragsstück: Bogeneinteilung im Mittelteil</p>"_s;
    const auto open = [this](const QString &text) {
        return QList<Step> {
            act(u"the note field"_s, [this] { m_textField = u"edit:^Notiz$"_s; }),
            tap(u"^Notiz$"_s), see(u"^Notiz speichern$"_s),
            act(u"the text"_s, [this, text] {
                if (QQuickItem *t = textItem()) {
                    t->setProperty("text", text);
                    t->forceActiveFocus();
                }
            }),
            check(u"the text is there"_s, [this] { return !textPoint(u"Metronom"_s).isNull(); }),
            wait(600),
        };
    };
    const QList<Step> close = { tap(u"^Abbrechen$"_s), gone(u"^Notiz speichern$"_s) };
    const auto fettChecked = [this] {
        Node n;
        return find(u"^Fett$"_s, &n) && n.item && n.item->property("checked").toBool();
    };
    const auto cursorIn = [this](const QString &word) {
        QQuickItem *t = textItem();
        const int at = int(textPlain().indexOf(word));
        const int c = t ? t->property("cursorPosition").toInt() : -1;
        return t && at >= 0 && c >= at && c <= at + int(word.size()) && textSelection().isEmpty();
    };

    {
        Case &c = add(u"text-tap"_s, u"finger: a tap places the cursor; a tap on the cursor shows and hides the menu"_s);
        c.steps << open(html)
                << fingerTaps(u"Metronom"_s, 1) << fingerDone()
                << check(u"cursor in \"Metronom\", nothing selected, no menu"_s,
                         [cursorIn, this] { return cursorIn(u"Metronom"_s) && !menuShown(); })
                << wait(600) << fingerTaps(u"Metronom"_s, 1) << fingerDone()
                << check(u"a tap on the cursor: menu with Auswählen, Alles auswählen"_s, [this] {
                       return menuItems().contains(u"Auswählen"_s) && menuItems().contains(u"Alles auswählen"_s)
                              && !menuItems().contains(u"Kopieren"_s);
                   })
                << snap(u"text-menu-cursor"_s)
                << wait(600) << fingerTaps(u"Metronom"_s, 1) << fingerDone()
                << check(u"again: the menu goes"_s, [this] { return !menuShown(); })
                << wait(600) << fingerTaps(u"Tonleitern"_s, 1) << fingerDone()
                << check(u"a tap elsewhere moves the cursor"_s, [cursorIn] { return cursorIn(u"Tonleitern"_s); })
                // B with the cursor in a word: the whole word (the keyboard may hold a part of
                // it as text being composed)
                << wait(1000) << tap(u"^Fett$"_s)
                << check(u"B: the whole word bold"_s, [this] { return textMarkup().contains(u"**Tonleitern**"_s); })
                << close;
    }
    {
        Case &c = add(u"text-double-tap"_s, u"finger: a double tap selects the word at the second touch; B and B again"_s);
        c.steps << open(html)
                << fingerTaps(u"G-Dur"_s, 2) << fingerDone()
                << check(u"\"G-Dur\" selected already at the second touch"_s, [this] { return m_atPress == u"G-Dur"_s; })
                << check(u"and after the finger lifted, with handles and the menu"_s, [this] {
                       return textSelection() == u"G-Dur"_s && !handlePoint(true).isNull() && !handlePoint(false).isNull()
                              && menuItems().startsWith(u"Ausschneiden, Kopieren"_s);
                   })
                << check(u"both handles sit exactly on the word's start and end"_s,
                         [this] { return handlesOnWord(u"G-Dur"_s); })
                << snap(u"text-double-tap"_s)
                << tap(u"^Fett$"_s)
                << check(u"bold, and B shows it"_s, [this, fettChecked] { return textMarkup().contains(u"**G-Dur**"_s) && fettChecked(); })
                << tap(u"^Fett$"_s)
                << check(u"B again: normal"_s, [this, fettChecked] { return !textMarkup().contains(u"**"_s) && !fettChecked(); })
                << close;
    }
    {
        Case &c = add(u"text-triple-tap"_s, u"finger: a triple tap selects the paragraph (without its end); B, B again"_s);
        c.steps << open(html)
                << fingerTaps(u"Metronom"_s, 3) << fingerDone()
                << check(u"line 2 selected at the third touch"_s,
                         [this] { return m_atPress == u"Etüde Nr. 3 bis Takt 16 mit Metronom"_s; })
                << check(u"still after the finger lifted"_s,
                         [this] { return textSelection() == u"Etüde Nr. 3 bis Takt 16 mit Metronom"_s && menuShown(); })
                << tap(u"^Fett$"_s)
                << check(u"the paragraph bold, B shows it"_s, [this, fettChecked] {
                       return textMarkup().contains(u"**Etüde Nr. 3 bis Takt 16 mit Metronom**"_s) && fettChecked();
                   })
                << tap(u"^Fett$"_s)
                << check(u"B again: normal"_s, [this, fettChecked] { return !textMarkup().contains(u"**"_s) && !fettChecked(); })
                << close;
    }
    {
        Case &c = add(u"text-long-press"_s, u"finger: a long press selects the word while the finger is down"_s);
        c.steps << open(html)
                << fingerLong(u"Metronom"_s) << fingerDone()
                << check(u"\"Metronom\" selected while the finger was down, menu there"_s,
                         [this] { return m_atPress == u"Metronom"_s && m_menuAtPress; })
                << check(u"still selected after it lifted"_s, [this] { return textSelection() == u"Metronom"_s && menuShown(); })
                << wait(600) << fingerLong(QString(), 3) << fingerDone()
                << check(u"behind the text: the cursor there, menu with Alles auswählen"_s, [this] {
                       QQuickItem *t = textItem();
                       return t && textSelection().isEmpty() && t->property("cursorPosition").toInt() == t->property("length").toInt()
                              && menuItems().contains(u"Alles auswählen"_s);
                   })
                // Two slow taps on a word (the cursor there, then its menu), then a long press
                // on it: the word, not the menu switched off
                << wait(600) << fingerTaps(u"Mittelteil"_s, 1) << fingerDone() << wait(700)
                << fingerTaps(u"Mittelteil"_s, 1) << fingerDone()
                << check(u"a tap on the cursor: menu"_s, [this] { return textSelection().isEmpty() && menuShown(); })
                << wait(1200) << fingerLong(u"Mittelteil"_s) << fingerDone()
                << check(u"then a long press: the word, menu"_s, [this] { return textSelection() == u"Mittelteil"_s && menuShown(); })
                << close;
    }
    {
        // From the end handle on its knob to behind "D-Dur" (the knob hangs below the line)
        const auto endKnobTo = [this](const QString &word) {
            return [this, word] {
                const QPointF knob = handlePoint(true), wordEnd = textPoint(u"G-Dur"_s, 2);
                return textPoint(word, 2) + (knob - wordEnd);
            };
        };
        const auto startKnobTo = [this](const QString &word) {
            return [this, word] {
                const QPointF knob = handlePoint(false), wordStart = textPoint(u"G-Dur"_s, 1);
                return textPoint(word, 1) + (knob - wordStart);
            };
        };
        Case &c = add(u"text-handles"_s, u"finger: the handles make the selection longer at either end"_s);
        c.steps << open(html)
                << fingerTaps(u"G-Dur"_s, 2) << fingerDone() << wait(300)
                << fingerDrag([this] { return handlePoint(true); }, endKnobTo(u"D-Dur"_s)) << fingerDone()
                << check(u"the end to \"D-Dur\""_s, [this] { return textSelection() == u"G-Dur und D-Dur"_s; })
                << check(u"menu back after the drag"_s, [this] { return menuShown(); })
                << fingerDrag([this] { return handlePoint(false); }, startKnobTo(u"Tonleitern"_s)) << fingerDone()
                << check(u"the start to \"Tonleitern\""_s, [this] { return textSelection() == u"Tonleitern G-Dur und D-Dur"_s; })
                << snap(u"text-handles"_s)
                << close;
    }
    {
        Case &c = add(u"text-tap-selection"_s, u"finger: a tap into the selection hides/shows the menu, outside ends it"_s);
        c.steps << open(html)
                << fingerTaps(u"Metronom"_s, 2) << fingerDone()
                << check(u"selected, menu"_s, [this] { return textSelection() == u"Metronom"_s && menuShown(); })
                << wait(600) << fingerTaps(u"Metronom"_s, 1) << fingerDone()
                << check(u"a tap into it: menu gone, still selected"_s, [this] { return textSelection() == u"Metronom"_s && !menuShown(); })
                << wait(600) << fingerTaps(u"Metronom"_s, 1) << fingerDone()
                << check(u"again: menu back"_s, [this] { return textSelection() == u"Metronom"_s && menuShown(); })
                << wait(600) << fingerTaps(u"Tonleitern"_s, 1) << fingerDone()
                << check(u"a tap outside: selection and menu gone"_s, [this] { return textSelection().isEmpty() && !menuShown(); })
                // The last word, then a tap right behind it: outside too (the cursor there)
                << wait(600) << fingerTaps(u"Mittelteil"_s, 2) << fingerDone()
                << check(u"the last word selected"_s, [this] { return textSelection() == u"Mittelteil"_s; })
                << wait(600) << fingerTaps(u"Mittelteil"_s, 1, 4) << fingerDone()
                << check(u"a tap behind it: the selection ends, the cursor behind the word, no menu"_s, [this] {
                       QQuickItem *t = textItem();
                       return t && textSelection().isEmpty() && !menuShown()
                              && t->property("cursorPosition").toInt() == t->property("length").toInt();
                   })
                << close;
    }
    {
        Case &c = add(u"text-menu"_s, u"finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden"_s);
        c.steps << open(html)
                << fingerTaps(u"Metronom"_s, 2) << fingerDone()
                << tap(u"^Kopieren$"_s)
                << check(u"copied, menu gone"_s, [this] {
                       return QGuiApplication::clipboard()->text() == u"Metronom"_s && !menuShown();
                   })
                << wait(600) << fingerTaps(QString(), 1, 3) << fingerDone()
                << wait(600) << fingerTaps(QString(), 1, 3) << fingerDone()
                << check(u"a tap on the cursor at the end: Einsetzen"_s, [this] { return menuItems().contains(u"Einsetzen"_s); })
                << tap(u"^Einsetzen$"_s)
                << check(u"pasted at the end"_s, [this] { return textPlain().endsWith(u"MittelteilMetronom"_s) && !menuShown(); })
                // the cursor is at the end after pasting: one tap on it brings the menu
                << wait(600) << fingerTaps(QString(), 1, 3) << fingerDone()
                << tap(u"^Alles auswählen$"_s)
                << check(u"everything selected, menu stays"_s, [this] {
                       return !textSelection().isEmpty() && textSelection().size() >= textPlain().size() - 2
                              && menuItems().contains(u"Ausschneiden"_s);
                   })
                << tap(u"^Ausschneiden$"_s)
                << check(u"cut: the field is empty, the text in the clipboard"_s, [this] {
                       return textPlain().isEmpty() && QGuiApplication::clipboard()->text().contains(u"Tonleitern"_s);
                   })
                << close;
    }
    {
        // The menu does not look into the clipboard (on iPad and iPhone that look makes the
        // system ask "Qupil möchte von … einsetzen", for every field that is made): "Einsetzen"
        // is there with an empty clipboard too, and then changes nothing
        auto before = std::make_shared<QString>();
        Case &c = add(u"text-menu-paste-unasked"_s, u"finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing"_s);
        c.steps << open(html)
                << act(u"an empty clipboard"_s, [this, before] {
                       QGuiApplication::clipboard()->clear();
                       *before = textPlain();
                   })
                << wait(600) << fingerTaps(QString(), 1, 3) << fingerDone()
                << wait(600) << fingerTaps(QString(), 1, 3) << fingerDone()
                << check(u"a tap on the cursor at the end: Einsetzen, although the clipboard is empty"_s,
                         [this] { return menuItems().contains(u"Einsetzen"_s); })
                << tap(u"^Einsetzen$"_s)
                << check(u"nothing pasted, menu gone"_s, [this, before] { return textPlain() == *before && !menuShown(); })
                << close;
    }
    {
        // A phone: four entries are wider than the screen ("Alles auswählen" was cut off).
        // The menu stays inside the window, a finger wipes the bar to the rest
        const auto menuInside = [this] {
            for (QQuickItem *m : m_window->findChildren<QQuickItem *>(u"textTouchMenu"_s)) {
                if (!m->isVisible())
                    continue;
                const QRectF r = m->mapRectToScene(QRectF(0, 0, m->width(), m->height()));
                return r.width() > 50 && r.left() >= 0 && r.right() <= m_window->width();
            }
            return false;
        };
        const auto menuPoint = [this](qreal at) {
            for (QQuickItem *m : m_window->findChildren<QQuickItem *>(u"textTouchMenu"_s))
                if (m->isVisible())
                    return m->mapToScene(QPointF(m->width() * at, m->height() / 2));
            return QPointF();
        };
        Case &c = add(u"text-menu-narrow"_s, u"finger: the menu fits the window, wiping the bar shows the rest"_s);
        c.steps << act(u"text in the clipboard (Einsetzen in the menu)"_s, [] { QGuiApplication::clipboard()->setText(u"Etüde"_s); })
                << open(html)
                << fingerTaps(u"Metronom"_s, 2) << fingerDone()
                << check(u"selected, the menu inside the window"_s, [this, menuInside] {
                       return textSelection() == u"Metronom"_s && menuInside() && menuItems().contains(u"Kopieren"_s);
                   })
                << snap(u"text-menu-narrow"_s)
                // A finger wipes the bar to the left (where everything fits it does not move)
                << fingerDrag([this, menuPoint] { return menuPoint(0.85); }, [this, menuPoint] { return menuPoint(0.1); }, 300)
                << fingerDone() << wait(400)
                << snap(u"text-menu-narrow-wiped"_s)
                << check(u"\"Alles auswählen\" on the screen, inside the menu; still selected"_s, [this, menuInside] {
                       Node n;
                       if (!find(u"^Alles auswählen$"_s, &n) || !n.item || !menuInside())
                           return false;
                       const QRectF r = n.item->mapRectToScene(QRectF(0, 0, n.item->width(), n.item->height()));
                       for (QQuickItem *m : m_window->findChildren<QQuickItem *>(u"textTouchMenu"_s)) {
                           const QRectF mr = m->mapRectToScene(QRectF(0, 0, m->width(), m->height()));
                           if (m->isVisible())
                               return mr.contains(r.adjusted(1, 1, -1, -1)) && textSelection() == u"Metronom"_s;
                       }
                       return false;
                   })
                << tap(u"^Alles auswählen$"_s)
                << check(u"everything selected"_s, [this] { return textSelection().size() >= textPlain().size() - 2; })
                << close;
    }
    {
        // Fifty lines: the field is longer than the sheet, also on a big iPad without a keyboard
        QString lines;
        for (int i = 1; i <= 50; ++i)
            lines += u"<p>Zeile %1 mit etwas Text zum Blättern</p>"_s.arg(i);
        auto before = std::make_shared<qreal>(0);
        const auto flickOf = [this]() -> QQuickItem * {
            for (QQuickItem *p = textItem(); p; p = p->parentItem())
                if (p->property("flicking").isValid() && p->property("contentY").isValid())
                    return p;
            return nullptr;
        };
        Case &c = add(u"text-wipe"_s, u"finger: wiping over the text scrolls and selects nothing"_s);
        c.steps << open(lines + html)
                << act(u"where the sheet is scrolled to"_s, [before, flickOf] {
                       if (QQuickItem *f = flickOf())
                           *before = f->property("contentY").toReal();
                   })
                << fingerDrag([this] { return textPoint(u"Zeile 9 "_s); }, [this] { return textPoint(u"Zeile 2 "_s); }, 250)
                << fingerDone() << wait(800)
                << check(u"scrolled, nothing selected"_s, [this, before, flickOf] {
                       QQuickItem *f = flickOf();
                       return f && std::abs(f->property("contentY").toReal() - *before) > 40 && textSelection().isEmpty();
                   })
                << close;
    }
    {
        Case &c = add(u"text-field"_s, u"finger: the same in a one-line field (title of a piece)"_s);
        c.steps << act(u"the title field"_s, [this] { m_textField = u"edit:^Titel$"_s; })
                << openStudent(u"Lena Muster"_s) << tap(u"^Werke$"_s) << tap(u"^Werk$"_s)
                << tap(u"edit:^Titel$"_s) << type(u"Menuett in G-Dur"_s) << wait(600)
                << fingerTaps(u"G-Dur"_s, 2) << fingerDone()
                << check(u"double tap: \"G-Dur\", menu"_s, [this] { return textSelection() == u"G-Dur"_s && menuItems().contains(u"Kopieren"_s); })
                << wait(600) << fingerLong(u"Menuett"_s) << fingerDone()
                << check(u"long press: \"Menuett\""_s, [this] { return textSelection() == u"Menuett"_s; })
                << tap(u"^Abbrechen$"_s) << gone(u"edit:^Titel$"_s)
                << act(u"back to the note field"_s, [this] { m_textField = u"edit:^Notiz$"_s; })
                << backIfThere(u"^Schüler$"_s);
    }
    {
        // A text longer than its one-line field (a long hint on a phone): a finger wiping
        // sideways moves the text, the cursor stays; without the focus the field shows the
        // start of the text, not its end
        const QString longTitle = u"Konzert für zwei Violinen und Orchester in d-Moll, zweiter Satz, mit allen Wiederholungen, "
                                  "der langen Kadenz und den Fingersätzen der Ausgabe von 1962 – bis zum Vorspiel im Dezember"_s;
        const auto rectOf = [this](int pos) {
            QRectF r(-1000, 0, 0, 0);
            if (QQuickItem *t = textItem())
                QMetaObject::invokeMethod(t, "positionToRectangle", Q_RETURN_ARG(QRectF, r), Q_ARG(int, pos));
            return r;
        };
        const auto startShown = [this, rectOf] { return textItem() && rectOf(0).x() >= 0; };
        const auto endShown = [this, rectOf] {
            QQuickItem *t = textItem();
            return t && rectOf(t->property("length").toInt()).x() <= t->width();
        };
        const auto at = [this](qreal part) {
            QQuickItem *t = textItem();
            return t ? t->mapToScene(QPointF(t->width() * part, t->height() / 2)) : QPointF();
        };
        const auto cursor = [this] { QQuickItem *t = textItem(); return t ? t->property("cursorPosition").toInt() : -1; };
        Case &c = add(u"text-field-wipe"_s, u"finger: wiping sideways moves a long text in a one-line field; without focus it shows its start"_s);
        c.steps << act(u"the title field"_s, [this] { m_textField = u"edit:^Titel$"_s; })
                << openStudent(u"Lena Muster"_s) << tap(u"^Werke$"_s) << tap(u"^Werk$"_s)
                << tap(u"edit:^Titel$"_s) << type(longTitle) << wait(400)
                << check(u"while typing the end is shown, the start is not"_s, [startShown, endShown] { return endShown() && !startShown(); });
        for (int i = 0; i < 5; ++i)
            c.steps << fingerDrag([at] { return at(0.15); }, [at] { return at(0.9); }, 250) << fingerDone() << wait(150);
        c.steps << check(u"wiped to the right: the start is shown, the cursor is still at the end, nothing is selected"_s,
                         [this, startShown, endShown, cursor, longTitle] {
                             return startShown() && !endShown() && cursor() == longTitle.size() && textSelection().isEmpty();
                         })
                << snap(u"text-field-wiped"_s)
                << fingerTaps(u"Konzert"_s, 1) << fingerDone()
                << check(u"a tap puts the cursor into the first word"_s, [cursor] { return cursor() >= 0 && cursor() <= 7; });
        for (int i = 0; i < 5; ++i)
            c.steps << fingerDrag([at] { return at(0.9); }, [at] { return at(0.15); }, 250) << fingerDone() << wait(150);
        c.steps << check(u"wiped to the left: the end is shown again"_s, [startShown, endShown] { return endShown() && !startShown(); })
                << tap(u"edit:^Komponist"_s) << wait(300)
                << check(u"without the focus the field shows the start of its text"_s, [startShown] { return startShown(); })
                << tap(u"^Abbrechen$"_s) << gone(u"edit:^Titel$"_s)
                << act(u"back to the note field"_s, [this] { m_textField = u"edit:^Notiz$"_s; })
                << backIfThere(u"^Schüler$"_s);
    }
    {
        // A mouse: the field selects by itself; double and triple click with the same rules
        Case &c = add(u"text-mouse"_s, u"mouse: double click at the start of a paragraph takes the word; B, B again; triple click"_s);
        c.steps << open(html)
                << act(u"double click at the start of line 1"_s, [this] { mouseClicks(textPoint(u"Tonleitern"_s, 1), 2); })
                << check(u"\"Tonleitern\", not the paragraph"_s, [this] { return textSelection() == u"Tonleitern"_s; })
                << tap(u"^Fett$"_s)
                << check(u"bold, B shows it"_s, [this, fettChecked] { return textMarkup().contains(u"**Tonleitern**"_s) && fettChecked(); })
                << tap(u"^Fett$"_s)
                << check(u"B again: normal"_s, [this, fettChecked] { return !textMarkup().contains(u"**"_s) && !fettChecked(); })
                << wait(600)
                << act(u"triple click in line 2"_s, [this] { mouseClicks(textPoint(u"Metronom"_s), 3); })
                << check(u"the paragraph"_s, [this] { return textSelection() == u"Etüde Nr. 3 bis Takt 16 mit Metronom"_s; })
                << close;
    }
}

void UiTest::addCases()
{
    // Every page, with what it shows to screen readers (for comparing platforms)
    {
        Case &c = add(u"pages"_s, u"every page opens"_s);
        const char *const tabs[] = { "Schüler", "Veranstaltungen", "Mehr", "Stundenplan" };
        c.steps << see(u"tab:^Stundenplan$"_s);
        for (const char *t : tabs)
            c.steps << tab(QString::fromUtf8(t)) << wait(200)
                    << check(u"page %1 shown"_s.arg(QString::fromUtf8(t)), [this, t] {
                           const int pages[] = { 1, 2, 4, 0 };
                           const char *const names[] = { "Schüler", "Veranstaltungen", "Mehr", "Stundenplan" };
                           for (int i = 0; i < 4; ++i)
                               if (qstrcmp(names[i], t) == 0)
                                   return windowProperty("currentPage").toInt() == pages[i];
                           return false;
                       })
                    << act(u"dump"_s, [this, t] {
                           QFile f(QDir(m_folder).filePath(u"screen-%1.txt"_s.arg(QString::fromUtf8(t))));
                           if (f.open(QIODevice::WriteOnly | QIODevice::Text))
                               f.write(dump().toUtf8());
                       })
                    << snap(u"page-%1"_s.arg(QString::fromUtf8(t)));
    }
    // Today: the running lesson, another day of the week and back
    {
        Case &c = add(u"today"_s, u"today with the running lesson, switching days"_s);
        c.steps << see(u"^Lena Muster$"_s) << see(u"^Notiz$"_s)
                << check(u"a lesson is running"_s, [this] { return !runningMembership().isEmpty(); })
                << tap(u"^Mittwoch$"_s) << gone(u"^Lena Muster$"_s)
                << tap(u"^Dienstag$"_s) << see(u"^Lena Muster$"_s);
    }
    // A note for the running lesson, typed and saved
    {
        Case &c = add(u"note-save"_s, u"write and save a note for the running lesson"_s);
        c.steps << act(u"remember the lesson"_s, [this] { m_membership = runningMembership(); })
                << tap(u"^Notiz$"_s) << see(u"^Notiz speichern$"_s)
                << tap(u"edit:^Notiz$"_s) << type(u"UI-Test: G-Dur-Tonleiter zweioktavig"_s)
                << snap(u"note-typed"_s)
                << tap(u"^Notiz speichern$"_s) << gone(u"^Notiz speichern$"_s)
                << check(u"the note is saved"_s, [this] { return latestNote(m_membership).contains(u"G-Dur-Tonleiter zweioktavig"_s); })
                << check(u"no draft left"_s, [this] { return m_app->keptDraft(u"note"_s).isEmpty(); });
    }
    // Typed and cancelled: nothing saved, no draft
    {
        Case &c = add(u"note-cancel"_s, u"cancel a note: nothing saved, no draft"_s);
        c.steps << act(u"remember the lesson"_s, [this] { m_membership = runningMembership(); })
                << tap(u"^Notiz$"_s) << see(u"^Notiz speichern$"_s)
                << tap(u"edit:^Notiz$"_s) << type(u"Wird verworfen"_s)
                << tap(u"^Abbrechen$"_s) << gone(u"^Notiz speichern$"_s)
                << check(u"not saved"_s, [this] { return !latestNote(m_membership).contains(u"Wird verworfen"_s); })
                << check(u"no draft"_s, [this] { return m_app->keptDraft(u"note"_s).isEmpty(); });
    }
#if defined(Q_OS_IOS) || defined(Q_OS_ANDROID)
    // The keyboard comes while an editor is open: the editor makes room with it, smoothly.
    // Each frame the editor's top and bottom on screen (with how far iOS moved the whole
    // view) are noted. iOS used to move the whole view up and slide it back down, and the
    // editor jumped only after the keyboard had arrived (Qt knows its height only then).
    {
        struct Frame { qint64 ms; qreal top; qreal bottom; qreal offset; };
        struct Record { QList<Frame> frames; QElapsedTimer clock; QMetaObject::Connection connection; bool noKeyboard = false; };
        auto rec = std::make_shared<Record>();
        auto sheetItem = [this]() -> QQuickItem * {
            Node n;
            if (!find(u"^Notiz speichern$"_s, &n) || !n.item)
                return nullptr;
            QQuickItem *item = n.item;
            while (item->parentItem() && !item->parentItem()->inherits("QQuickOverlay"))
                item = item->parentItem();
            return item->parentItem() ? item : nullptr;
        };
        auto keyboardUp = [] {
            return QGuiApplication::inputMethod()->isVisible() && QGuiApplication::inputMethod()->keyboardRectangle().height() > 50;
        };
        auto keyboardThere = [this, keyboardUp] {
            static QElapsedTimer said;
            if (!said.isValid() || said.elapsed() > 1000) {
                said.start();
                const QRectF r = QGuiApplication::inputMethod()->keyboardRectangle();
                qInfo("keyboard-smooth: keyboard visible %d rect %.0f %.0f %.0f %.0f measured %.0f",
                      QGuiApplication::inputMethod()->isVisible(), r.x(), r.y(), r.width(), r.height(), m_app->keyboardHeight());
            }
            return keyboardUp() || m_app->keyboardHeight() > 50;
        };
        Case &c = add(u"keyboard-smooth"_s, u"the keyboard comes in an open editor: the editor makes room smoothly"_s);
        c.steps << tap(u"^Notiz$"_s) << see(u"^Notiz speichern$"_s) << wait(500)
                << tap(u"edit:^Notiz$"_s, u"tap into the note"_s)
                // The iOS simulator in the test run shows no on-screen keyboard (Mac's keyboard
                // or not): then nothing can be measured, and the result says so
                << Step { u"the keyboard came"_s, [this, keyboardThere, rec] {
                             if (!rec->clock.isValid())
                                 rec->clock.start();
                             if (keyboardThere()) {
                                 rec->clock.invalidate();
                                 return true;
                             }
                             if (rec->clock.elapsed() < 6000)
                                 return false;
                             rec->noKeyboard = true;
                             m_results.last().note += u"No on-screen keyboard came: not measured. "_s;
                             return true;
                         }, 10000 }
                << wait(800)
                << act(u"keyboard down"_s, [] { QGuiApplication::inputMethod()->hide(); })
                << check(u"the keyboard is down"_s, [this, rec] {
                       return rec->noKeyboard || (!QGuiApplication::inputMethod()->isVisible() && m_app->keyboardHeight() < 1);
                   }, 6000)
                << wait(1200)
                << act(u"note every frame"_s, [this, rec, sheetItem] {
                       rec->frames.clear();
                       rec->clock.start();
                       rec->connection = connect(m_window.data(), &QQuickWindow::frameSwapped, this, [this, rec, sheetItem] {
                           if (rec->clock.elapsed() > 4000) {   // the case stopped early
                               disconnect(rec->connection);
                               return;
                           }
                           QQuickItem *sheet = sheetItem();
                           if (!sheet)
                               return;
                           qreal offset = 0;
#ifdef Q_OS_IOS
                           offset = KeyboardHeight::viewOffset();
#endif
                           const QPointF top = sheet->mapToScene(QPointF(0, 0));
                           rec->frames << Frame { rec->clock.elapsed(), top.y() + offset, top.y() + sheet->height() + offset, offset };
                           m_window->update();   // a frame each time, also when nothing moves
                       });
                       m_window->update();
                   })
                << wait(300)
                << tap(u"edit:^Notiz$"_s, u"tap into the note: the keyboard comes"_s)
                << check(u"the keyboard is up"_s, [rec, keyboardThere] { return rec->noKeyboard || keyboardThere(); }, 6000)
                << wait(1000)
                << act(u"stop noting"_s, [this, rec] {
                       disconnect(rec->connection);
                       for (const Frame &f : std::as_const(rec->frames))
                           qInfo("keyboard-smooth: %lld ms top %.1f bottom %.1f view %.1f", qlonglong(f.ms), f.top, f.bottom, f.offset);
                   })
                << check(u"enough frames noted"_s, [rec] { return rec->noKeyboard || rec->frames.size() >= 20; }, 100)
#ifdef Q_OS_IOS
                << check(u"the whole view never moved"_s, [rec] {
                       if (rec->noKeyboard)
                           return true;
                       for (const Frame &f : std::as_const(rec->frames))
                           if (std::abs(f.offset) > 1)
                               return false;
                       return true;
                   }, 100)
#endif
                ;
        // The bottom (iPhone, iPad) and the top (iPad: the editor stays centred) on screen:
        // one way only, over several frames, no frame with most of the move
        for (const bool bottom : { true, false }) {
            const QString edge = bottom ? u"bottom"_s : u"top"_s;
            c.steps << check(u"the editor's %1 moves smoothly, one way"_s.arg(edge), [rec, bottom, edge] {
                if (rec->noKeyboard)
                    return true;
                const QList<Frame> &fs = rec->frames;
                if (fs.size() < 2)
                    return false;
                auto at = [&](int i) { return bottom ? fs[i].bottom : fs[i].top; };
                const qreal total = at(fs.size() - 1) - at(0);
                if (!bottom && std::abs(total) < 20)
                    return true;   // phones: the top stays
                if (std::abs(total) < 50) {
                    qInfo("keyboard-smooth: %s moved only %.1f", qPrintable(edge), total);
                    return false;
                }
                qreal biggest = 0, back = 0;
                int moving = 0;
                for (int i = 1; i < fs.size(); ++i) {
                    const qreal step = at(i) - at(i - 1);
                    if (std::abs(step) > 0.5)
                        ++moving;
                    if (step * total < 0)
                        back = std::max(back, std::abs(step));
                    biggest = std::max(biggest, std::abs(step));
                }
                qInfo("keyboard-smooth: %s moved %.1f in %d frames, biggest step %.1f, back %.1f",
                      qPrintable(edge), total, moving, biggest, back);
                return moving >= 3 && biggest <= 0.6 * std::abs(total) && back <= 2;
            }, 100);
        }
        c.steps << tap(u"^Abbrechen$"_s) << gone(u"^Notiz speichern$"_s);
    }
#endif
    // Touch: a double tap on a word selects it (Qt leaves it to the system otherwise), then "B"
    // (TextTouch: not on iOS for now)
#ifndef Q_OS_IOS
    {
        Case &c = add(u"note-touch-select"_s, u"double tap with a finger selects a word, B makes it bold"_s);
        c.steps << tap(u"^Notiz$"_s) << see(u"^Notiz speichern$"_s)
                << act(u"two lines of text"_s, [this] {
                       Node n;
                       if (find(u"edit:^Notiz$"_s, &n) && n.item)
                           n.item->setProperty("text", u"<p>Tonleitern G-Dur und D-Dur</p><p>Etüde mit Metronom</p>"_s);
                   })
                << check(u"the text is there"_s, [this] { return !wordInNote(u"Metronom"_s).isNull(); })
                << act(u"double tap on \"Metronom\" (90 ms apart)"_s, [this] {
                       touchTap(wordInNote(u"Metronom"_s));
                       QTimer::singleShot(90, this, [this] { touchTap(wordInNote(u"Metronom"_s)); });
                   })
                << check(u"\"Metronom\" is selected"_s, [this] { return noteSelection() == u"Metronom"_s; })
                << snap(u"note-touch-select"_s)
                << tap(u"^Fett$"_s)
                << check(u"bold"_s, [this] {
                       Node n;
                       if (!find(u"edit:^Notiz$"_s, &n) || !n.item)
                           return false;
                       for (QObject *child : n.item->parentItem()->children()) {
                           if (QByteArray(child->metaObject()->className()).contains("TextFormatter")) {
                               QString markup;
                               QMetaObject::invokeMethod(child, "markup", Q_RETURN_ARG(QString, markup));
                               return markup.contains(u"**Metronom**"_s);
                           }
                       }
                       return false;
                   })
                << wait(600)   // apart from the next tap: no double tap
                << act(u"a single tap on \"Tonleitern\""_s, [this] { touchTap(wordInNote(u"Tonleitern"_s)); })
                << check(u"a single tap only places the cursor"_s, [this] { return noteSelection().isEmpty(); })
                << wait(600)
                // a word with a hyphen is one word
                << act(u"double tap on \"G-Dur\""_s, [this] {
                       touchTap(wordInNote(u"G-Dur"_s));
                       QTimer::singleShot(90, this, [this] { touchTap(wordInNote(u"G-Dur"_s)); });
                   })
                << check(u"\"G-Dur\" is selected (not just \"Dur\")"_s, [this] { return noteSelection() == u"G-Dur"_s; })
                << wait(600);
#ifdef Q_OS_ANDROID
        // Android: a long press selects the word too (when the finger lifts)
        c.steps << act(u"long press on \"Etüde\" (1 s)"_s, [this] { touchTap(wordInNote(u"Etüde"_s), 1000); })
                << wait(1500)
                << check(u"\"Etüde\" is selected"_s, [this] { return noteSelection() == u"Etüde"_s; });
#endif
        c.steps << tap(u"^Abbrechen$"_s) << gone(u"^Notiz speichern$"_s);
    }
#endif
    addTextTouchCases();
    addDialogCases();
    addNoteMenuCases();
    addIdeaCases();

    // Students: search, open one, back
    {
        Case &c = add(u"student-search"_s, u"search a student, open and close the student page"_s);
        // (a case before may have left a search in the field)
        c.steps << tab(u"Schüler"_s) << tap(u"edit:^Schüler suchen$"_s) << clearField() << type(u"Lena"_s)
                << see(u"^Lena Muster$"_s) << gone(u"^Jonas Becker$"_s)
                << snap(u"student-search"_s)
                << tapUntil(u"^Lena Muster$"_s, u"^Unterricht wählen$"_s)
                << snap(u"student-page"_s);
        // Narrow: the student page instead of the list, with a way back; wide: side by side
        c.steps << backIfThere(u"^Schüler$"_s) << see(u"edit:^Schüler suchen$"_s);
    }
    // A new student
    {
        Case &c = add(u"student-new"_s, u"add a student"_s);
        c.steps << tab(u"Schüler"_s) << tap(u"^Neuer Schüler$"_s) << see(u"edit:^Vorname$"_s)
                << tap(u"edit:^Vorname$"_s) << type(u"Uwe"_s)
                << tap(u"edit:^Nachname$"_s) << type(u"Testmann"_s)
                << snap(u"student-new"_s)
                << tap(u"^Speichern$"_s) << gone(u"edit:^Vorname$"_s)
                << check(u"the student is there"_s, [this] { return m_data->students(u"Testmann"_s).size() == 1; });
    }
    // Archive and delete (D-29, D-33, S1): the archive entry is written and checked first; a
    // student coupled with Qupil Üben stays while the link cannot be ended (no Nextcloud in
    // the test) and says so; once the coupling has ended, the student goes
    {
        Case &c = add(u"student-archive-delete"_s, u"archive and delete: checked archive; a coupled student stays while the link cannot go"_s);
        c.steps << act(u"an invented student in a lesson of their own, coupled"_s, [this] {
                       m_other = m_data->create(u"student"_s, { { u"forename"_s, u"Uta"_s }, { u"surname"_s, u"Löschtest"_s } });
                       const QString lesson = m_data->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"irregular"_s, 1 }, { u"active"_s, 1 },
                                                                            { u"auto_name"_s, 0 }, { u"name"_s, u"Löschtest"_s } });
                       m_data->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, m_other },
                                                         { u"start_date"_s, m_data->today() } });
                       m_text = m_data->create(u"coupling"_s, {
                           { u"student_id"_s, m_other }, { u"server"_s, u"https://cloud.example.org"_s },
                           { u"folder"_s, u"Qupil Übeheft/uitest-delete"_s }, { u"share_id"_s, u"1"_s },
                           { u"token"_s, u"UiTestDeleteToken"_s }, { u"password"_s, u"Qp-7UiTestPassword"_s },
                           { u"key"_s, QString::fromLatin1(QByteArray(32, '\x06').toBase64()) },
                           { u"created"_s, m_data->today() } });
                   })
                << openStudent(u"Uta Löschtest"_s)
                << tap(u"^Weitere Aktionen$"_s) << tap(u"menuitem:^Schüler archivieren und löschen$"_s)
                << tap(u"button:^Schüler archivieren und löschen$"_s)
                << see(u"button:^OK$"_s)   // dialog titles have no accessible name; the dialog is found by its button
                << snap(u"student-delete-kept"_s)
                << check(u"archived and checked, but the student and the coupling stay"_s, [this] {
                       return !m_data->get(u"student"_s, m_other).isEmpty() && m_data->isCoupled(m_other)
                           && [this] {
                                  const QVariantList all = m_data->studentArchive();
                                  return std::any_of(all.cbegin(), all.cend(), [](const QVariant &v) { return v.toMap().value(u"name"_s).toString().contains(u"Löschtest"_s); });
                              }();
                   })
                << tap(u"button:^OK$"_s) << gone(u"button:^OK$"_s)
                << act(u"the coupling ended on a device without the Nextcloud (share not confirmed gone)"_s,
                       [this] { m_data->update(u"coupling"_s, m_text, { { u"ended"_s, m_data->today() } }); })
                << tap(u"^Weitere Aktionen$"_s) << tap(u"menuitem:^Schüler archivieren und löschen$"_s)
                << tap(u"button:^Schüler archivieren und löschen$"_s)
                << see(u"button:^OK$"_s)
                << check(u"the student still stays: the link may still work"_s,
                         [this] { return !m_data->get(u"student"_s, m_other).isEmpty() && m_data->linkMayRemain(m_other); })
                << tap(u"button:^OK$"_s) << gone(u"button:^OK$"_s)
                << act(u"another device removed the share (as the sync would bring it)"_s,
                       [this] { m_data->update(u"coupling"_s, m_text, { { u"share_id"_s, QString() } }); })
                << tap(u"^Weitere Aktionen$"_s) << tap(u"menuitem:^Schüler archivieren und löschen$"_s)
                << tap(u"button:^Schüler archivieren und löschen$"_s)
                << check(u"deleted; one archive entry (archiving the same content again adds no copy)"_s, [this] {
                       int entries = 0;
                       for (const QVariant &v : m_data->studentArchive())
                           if (v.toMap().value(u"name"_s).toString().contains(u"Löschtest"_s))
                               ++entries;
                       return m_data->get(u"student"_s, m_other).isEmpty() && entries == 1;   // get() leaves deleted records out
                   })
                << act(u"tidy up: archive entries and the coupling record"_s, [this] {
                       for (const QVariant &v : m_data->studentArchive())
                           if (v.toMap().value(u"name"_s).toString().contains(u"Löschtest"_s))
                               m_data->remove(u"student_archive"_s, v.toMap().value(u"id"_s).toString());
                       m_data->remove(u"coupling"_s, m_text);
                   });
    }
    // Deleted here while another device still had a note (OP-103): said in a window, and the
    // student is in the list again
    Case &back = add(u"student-back"_s, u"a deleted student another device still had a note of is there again"_s);
    back.steps << act(u"a student is deleted, then the tablet's note comes with a sync"_s, [this] {
                      Qupil::Store *s = m_app->store();
                      m_other = m_data->create(u"student"_s, { { u"forename"_s, u"Uta"_s }, { u"surname"_s, u"Nachzügler"_s } });
                      m_text = m_data->create(u"membership"_s, { { u"student_id"_s, m_other }, { u"start_date"_s, u"2024-09-01"_s } });
                      m_data->deleteStudent(m_other);
                      s->beginSync();
                      s->applyRemote({ Qupil::Change { u"0190a0b0-0000-7000-8000-0000000000fd"_s, 1, m_app->database()->clock().now(), u"note"_s,
                                                       u"0190a0b0-6666-7000-8000-000000000002"_s,
                                                       { { u"membership_id"_s, m_text }, { u"date"_s, m_data->today() }, { u"content"_s, u"UI-Nachtrag vom Tablet"_s } } } });
                      s->bringBackHidden();
                      m_app->tellStudentsBack();
                  })
               << see(u"button:^OK$"_s)   // dialog titles have no accessible name
               << snap(u"student-back"_s)
               << tap(u"button:^OK$"_s) << gone(u"button:^OK$"_s)
               << openStudent(u"Uta Nachzügler"_s) << snap(u"student-back-page"_s)
               << act(u"tidy up"_s, [this] { m_data->deleteStudent(m_other); });
    // And what is being written here just then (review round 9 of PR #33)
    Case &wrote = add(u"student-gone-while-writing"_s, u"a student is deleted elsewhere while a new note is written: saved, both are there"_s);
    wrote.steps << act(u"a new note for a student"_s, [this] {
                       m_other = m_data->create(u"student"_s, { { u"forename"_s, u"Ida"_s }, { u"surname"_s, u"Nebenan"_s } });
                       const QString lesson = m_data->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"name"_s, u"UI-Nebenan"_s }, { u"active"_s, 1 }, { u"irregular"_s, 1 } });
                       m_membership = m_data->create(u"membership"_s, { { u"student_id"_s, m_other }, { u"lesson_id"_s, lesson }, { u"start_date"_s, u"2024-09-01"_s } });
                       QVariant sheet;
                       QMetaObject::invokeMethod(m_window, "sheet", Q_RETURN_ARG(QVariant, sheet), Q_ARG(QVariant, u"note"_s));
                       QMetaObject::invokeMethod(sheet.value<QObject *>(), "edit", Q_ARG(QVariant, m_membership), Q_ARG(QVariant, QString()));
                   })
                << see(u"^Notiz speichern$"_s) << type(u"UI-Bogenhaltung"_s)
                << act(u"Qupil goes to the background: the draft"_s, [this] {
                       QVariant sheet;
                       QMetaObject::invokeMethod(m_window, "sheet", Q_RETURN_ARG(QVariant, sheet), Q_ARG(QVariant, u"note"_s));
                       QMetaObject::invokeMethod(sheet.value<QObject *>(), "keepDraft");
                       m_text = m_app->keptDraft(u"note"_s);
                   })
                << check(u"there is a draft"_s, [this] { return m_text.contains(u"UI-Bogenhaltung"_s); })
                << act(u"the sync brings that the tablet deleted the student"_s, [this] {
                       Qupil::Store *s = m_app->store();
                       const QString tablet = u"0190a0b0-0000-7000-8000-0000000000fd"_s;
                       const qint64 now = m_app->database()->clock().now();
                       s->beginSync();
                       s->applyRemote({ Qupil::Change { tablet, 11, now, u"membership"_s, m_membership, { { u"deleted"_s, 1 } } },
                                        Qupil::Change { tablet, 12, now + 1, u"student"_s, m_other, { { u"deleted"_s, 1 } } } });
                       s->bringBackHidden();
                       m_app->tellStudentsBack();
                   })
                << check(u"the student is gone"_s, [this] { return m_data->student(m_other).isEmpty(); })
                << tap(u"^Abbrechen$"_s) << gone(u"^Notiz speichern$"_s)
                << act(u"started again, with the draft"_s, [this] {
                       m_app->keepDraft(u"note"_s, m_text);
                       m_window->setProperty("draftChecked", false);
                   })
                << see(u"^Notiz speichern$"_s) << snap(u"student-gone-draft"_s)
                << tap(u"^Notiz speichern$"_s) << gone(u"^Notiz speichern$"_s)
                << see(u"button:^OK$"_s) << snap(u"student-gone-while-writing"_s) << tap(u"button:^OK$"_s) << gone(u"button:^OK$"_s)
                << openStudent(u"Ida Nebenan"_s) << see(u"UI-Bogenhaltung"_s) << snap(u"student-gone-page"_s)
                << act(u"tidy up"_s, [this] {
                       const QString lesson = m_data->get(u"membership"_s, m_membership).value(u"lesson_id"_s).toString();
                       m_data->deleteStudent(m_other);
                       m_data->remove(u"lesson"_s, lesson);
                   });
    Case &picked = add(u"event-piece-gone"_s, u"a piece chosen for a programme is deleted elsewhere: it is not chosen any more"_s);
    picked.steps << act(u"two pieces ready to be played, and an event"_s, [this] {
                        m_other = m_data->create(u"student"_s, { { u"forename"_s, u"Ida"_s }, { u"surname"_s, u"Nebenan"_s } });
                        const QString lesson = m_data->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"name"_s, u"UI-Nebenan"_s }, { u"active"_s, 1 }, { u"irregular"_s, 1 } });
                        m_membership = m_data->create(u"membership"_s, { { u"student_id"_s, m_other }, { u"lesson_id"_s, lesson }, { u"start_date"_s, u"2024-09-01"_s } });
                        m_data->addPiece(m_membership, { { u"title"_s, u"UI-Menuett"_s }, { u"state"_s, 3 } }, false);
                        m_text = m_data->addPiece(m_membership, { { u"title"_s, u"UI-Gavotte"_s }, { u"state"_s, 3 } }, false);
                        m_text += u'/' + m_data->create(u"event"_s, { { u"title"_s, u"UI-Vorspiel"_s }, { u"date"_s, u"2027-06-20"_s } });
                    })
                 << tab(u"Veranstaltungen"_s) << tap(u"^UI-Vorspiel$"_s) << tap(u"^Vorspielreifes Werk$"_s) << tap(u"UI-Gavotte"_s) << tap(u"UI-Menuett"_s)
                 << act(u"one is deleted elsewhere"_s, [this] { m_app->store()->remove(u"piece"_s, m_text.section(u'/', 0, 0)); })
                 << gone(u"UI-Gavotte"_s) << snap(u"event-piece-gone"_s) << tap(u"button:^Hinzufügen$"_s) << gone(u"button:^Hinzufügen$"_s)
                 << see(u"UI-Menuett"_s) << check(u"one contribution"_s, [this] { return m_data->event(m_text.section(u'/', 1)).value(u"programme"_s).toList().size() == 1; })
                 << act(u"tidy up"_s, [this] {
                        const QString lesson = m_data->get(u"membership"_s, m_membership).value(u"lesson_id"_s).toString();
                        m_data->remove(u"event"_s, m_text.section(u'/', 1));
                        m_data->deleteStudent(m_other);
                        m_data->remove(u"lesson"_s, lesson);
                    });
    // An event likewise, with its whole programme (user's decision of 30.12.2026)
    Case &eventBack = add(u"event-back"_s, u"a deleted event another device had added a piece to is there again"_s);
    eventBack.steps << act(u"an event is deleted, then the tablet's piece comes with a sync"_s, [this] {
                           Qupil::Store *s = m_app->store();
                           m_text = m_data->create(u"event"_s, { { u"title"_s, u"UI-Adventsvorspiel"_s }, { u"date"_s, u"2026-12-06"_s }, { u"time"_s, u"16:00"_s } });
                           m_data->addExternal(m_text, { { u"title"_s, u"UI-Menuett"_s } });
                           m_data->deleteEvent(m_text);
                           s->beginSync();
                           const QString guest = u"0190a0b0-6666-7000-8000-000000000003"_s, tablet = u"0190a0b0-0000-7000-8000-0000000000fd"_s;
                           const qint64 now = m_app->database()->clock().now();
                           s->applyRemote({ Qupil::Change { tablet, 2, now, u"external_piece"_s, guest, { { u"title"_s, u"UI-Gavotte"_s } } },
                                            Qupil::Change { tablet, 3, now + 1, u"event_item"_s, u"0190a0b0-6666-7000-8000-000000000004"_s,
                                                            { { u"event_id"_s, m_text }, { u"external_id"_s, guest }, { u"position"_s, 1 } } } });
                           s->bringBackHidden();
                           m_app->tellStudentsBack();
                       })
                    << see(u"button:^OK$"_s) << snap(u"event-back"_s) << tap(u"button:^OK$"_s) << gone(u"button:^OK$"_s)
                    << tab(u"Veranstaltungen"_s) << tap(u"^UI-Adventsvorspiel$"_s) << see(u"UI-Menuett"_s) << see(u"UI-Gavotte"_s) << snap(u"event-back-page"_s)
                    << backIfThere(u"^Veranstaltungen$"_s) << act(u"tidy up"_s, [this] { m_data->deleteEvent(m_text); });
    // S1: a restore whose safety backup fails replaces nothing and leaves the app usable:
    // not busy, the data open and unchanged, no work folder, a second try can start
    {
        Case &c = add(u"takeover-backup-fails"_s, u"restore with a failing safety backup: nothing replaced, the app stays usable"_s);
        struct Paths {
            QString backups;
            QString hidden;
            QString copy;
            int students = -1;
        };
        auto p = std::make_shared<Paths>();
        c.steps << act(u"a copy to restore; the backup folder blocked by a file"_s, [this, p] {
                       const QString dataDir = QFileInfo(m_app->info().value(u"databasePath"_s).toString()).absolutePath();
                       p->backups = QDir(dataDir).filePath(u"backups"_s);
                       p->hidden = QDir(dataDir).filePath(u"backups-uitest-hidden"_s);
                       p->copy = QDir(dataDir).filePath(u"uitest-restore-copy.db"_s);
                       p->students = m_app->info().value(u"students"_s).toInt();
                       QFile::remove(p->copy);
                       m_app->database()->backupTo(p->copy);
                       QDir(p->hidden).removeRecursively();
                       if (QFileInfo(p->backups).isDir())
                           QDir().rename(p->backups, p->hidden);
                       QFile blocker(p->backups);
                       if (blocker.open(QIODevice::WriteOnly))
                           blocker.write("not a folder");
                   })
                << check(u"ready to try"_s, [p] { return QFileInfo(p->copy).isFile() && QFileInfo(p->backups).isFile(); })
                << act(u"restore the copy"_s, [this, p] { m_app->takeOver(QUrl::fromLocalFile(p->copy)); })
                << check(u"the attempt has ended"_s, [this] { return !m_app->busy(); }, 20000)
                << see(u"button:^OK$"_s)
                << snap(u"takeover-backup-failed"_s)
                << check(u"not busy, the data open and unchanged, no work folder"_s, [this, p] {
                       const QString dataDir = QFileInfo(p->backups).absolutePath();
                       return !m_app->busy() && m_app->database()->isOpen() && m_app->phase() == AppController::Ready
                           && m_app->info().value(u"students"_s).toInt() == p->students
                           && !QFileInfo::exists(QDir(dataDir).filePath(u"work"_s));
                   })
                << tap(u"button:^OK$"_s) << gone(u"button:^OK$"_s)
                << act(u"tidy up: the backup folder back, the copy gone"_s, [p] {
                       QFile::remove(p->backups);
                       if (QFileInfo(p->hidden).isDir())
                           QDir().rename(p->hidden, p->backups);
                       QFile::remove(p->copy);
                   })
                << check(u"the backup folder is back"_s, [p] { return QFileInfo(p->backups).isDir() || !QFileInfo::exists(p->hidden); });
    }
    // S1: data with archive entries but no students, lessons or events is backed up before
    // a restore replaces it (it is not "empty"); the restore itself works all the way
    {
        Case &c = add(u"takeover-archive-only"_s, u"restore over data with archive entries only: backed up first, then replaced"_s);
        struct State {
            QString copy;
            QString backups;
            int students = -1;
            int before = 0;
        };
        auto st = std::make_shared<State>();
        const auto backupsNow = [st] {
            return QDir(st->backups).entryList({ u"before-restore-*.db"_s }, QDir::Files).size();
        };
        c.steps << act(u"a copy of the full data; then only archive entries left"_s, [this, st, backupsNow] {
                       const QString dataDir = QFileInfo(m_app->info().value(u"databasePath"_s).toString()).absolutePath();
                       st->backups = QDir(dataDir).filePath(u"backups"_s);
                       st->copy = QDir(dataDir).filePath(u"uitest-full-copy.db"_s);
                       st->students = m_app->info().value(u"students"_s).toInt();
                       QFile::remove(st->copy);
                       m_app->database()->backupTo(st->copy);
                       m_data->create(u"student_archive"_s, { { u"forename"_s, u"Archiv"_s }, { u"surname"_s, u"Nur"_s },
                                                              { u"content"_s, u"<p>Archiv</p>"_s }, { u"archived_on"_s, m_data->today() } });
                       QSqlQuery q(m_app->database()->connection());
                       for (const char *table : { "student", "lesson", "event" })
                           q.exec(u"UPDATE %1 SET deleted = 1"_s.arg(QLatin1StringView(table)));
                       st->before = backupsNow();
                   })
                << check(u"looks empty, but holds archive entries"_s,
                         [this] { return m_app->database()->isEmpty() && m_app->database()->holdsData(); })
                << act(u"restore the full copy"_s, [this, st] { m_app->takeOver(QUrl::fromLocalFile(st->copy)); })
                << check(u"the attempt has ended"_s, [this] { return !m_app->busy(); }, 20000)
                << check(u"a safety backup was made before"_s, [st, backupsNow] { return backupsNow() == st->before + 1; })
                << check(u"the full data is back"_s, [this, st] {
                       return m_app->phase() == AppController::Ready && m_app->database()->isOpen()
                           && m_app->info().value(u"students"_s).toInt() == st->students;
                   }, 10000)
                << check(u"no work folder left"_s, [st] { return !QFileInfo::exists(QDir(QFileInfo(st->backups).absolutePath()).filePath(u"work"_s)); })
                << see(u"button:^Fertig$"_s) << snap(u"takeover-archive-only"_s)
                << tap(u"button:^Fertig$"_s) << gone(u"button:^Fertig$"_s)
                << act(u"tidy up: the copy"_s, [st] { QFile::remove(st->copy); });
    }
    // F1, S1: data that is there but not open (here as after a crash: an empty main file, the
    // data only in the WAL) is never deleted by a restore: its files are kept as they are
    {
        Case &c = add(u"takeover-closed-data"_s, u"restore over data that is not open (data only in the WAL): its files are kept"_s);
        struct State {
            QString live;
            QString copy;
            QString backups;
            QByteArray wal;
            int students = -1;
            QStringList before;
        };
        auto st = std::make_shared<State>();
        c.steps << act(u"a copy of the full data; then the data closed, only in the WAL"_s, [this, st] {
                       st->live = m_app->databasePath();
                       const QString dataDir = QFileInfo(st->live).absolutePath();
                       st->backups = QDir(dataDir).filePath(u"backups"_s);
                       st->copy = QDir(dataDir).filePath(u"uitest-full-copy.db"_s);
                       st->students = m_app->info().value(u"students"_s).toInt();
                       QFile::remove(st->copy);
                       m_app->database()->backupTo(st->copy);
                       st->before = QDir(st->backups).entryList({ u"unreadable-*"_s }, QDir::Files);
                       m_app->database()->close();
                       QFile main(st->live);
                       if (main.open(QIODevice::ReadOnly))
                           st->wal = main.readAll();
                       main.close();
                       QFile::resize(st->live, 0);
                       QFile wal(st->live + u"-wal"_s);
                       if (wal.open(QIODevice::WriteOnly))
                           wal.write(st->wal);
                   })
                << check(u"closed, the data only in the WAL"_s, [this, st] {
                       return !m_app->database()->isOpen() && QFileInfo(st->live).size() == 0 && !st->wal.isEmpty();
                   })
                << act(u"restore the full copy"_s, [this, st] { m_app->takeOver(QUrl::fromLocalFile(st->copy)); })
                << check(u"the attempt has ended"_s, [this] { return !m_app->busy(); }, 20000)
                << check(u"the WAL is kept in the backups, byte for byte"_s, [st] {
                       const QStringList now = QDir(st->backups).entryList({ u"unreadable-*.db-wal"_s }, QDir::Files);
                       for (const QString &name : now) {
                           if (st->before.contains(name))
                               continue;
                           QFile f(QDir(st->backups).filePath(name));
                           if (f.open(QIODevice::ReadOnly) && f.readAll() == st->wal)
                               return true;
                       }
                       return false;
                   })
                << check(u"the full data is open again"_s, [this, st] {
                       return m_app->phase() == AppController::Ready && m_app->database()->isOpen()
                           && m_app->info().value(u"students"_s).toInt() == st->students;
                   }, 10000)
                << see(u"button:^Fertig$"_s) << tap(u"button:^Fertig$"_s) << gone(u"button:^Fertig$"_s)
                << act(u"tidy up: the copy"_s, [st] { QFile::remove(st->copy); });
    }
    // Events: open one and back
    {
        Case &c = add(u"event-open"_s, u"open an event and go back"_s);
        c.steps << tab(u"Veranstaltungen"_s) << tap(u"^Herbstvorspiel$"_s) << see(u"^Veranstaltung bearbeiten$"_s)
                << snap(u"event-page"_s);
        c.steps << backIfThere(u"^Veranstaltungen$"_s) << see(u"^Herbstvorspiel$"_s);
    }
    // Metronome: start and stop
    {
        Case &c = add(u"metronome"_s, u"start and stop the metronome"_s);
        // Without a sound output (some test machines) the metronome cannot start and says so
        c.steps << tab(u"Schüler"_s) << tab(u"Metronom"_s) << see(u"^Im Takt tippen$"_s) << tap(u"^Start$"_s)
                << check(u"running, or a message that there is no sound output"_s, [this] {
                       return m_metronome && (m_metronome->property("running").toBool()
                                              || !m_metronome->property("error").toString().isEmpty());
                   })
                << act(u"note"_s, [this] {
                       if (m_metronome && !m_metronome->property("running").toBool())
                           m_results.last().note = u"no sound: "_s + m_metronome->property("error").toString();
                   })
                // The beat display follows the sound (the beat the output has played): it
                // must move through the bar
                << check(u"the beat moves (what the sound output played)"_s, [this, seen = std::make_shared<QSet<int>>()] {
                       if (!m_metronome || !m_metronome->property("running").toBool())
                           return true;
                       seen->insert(m_metronome->property("beat").toInt());
                       return seen->size() >= 3;
                   }, 6000)
#ifdef Q_OS_IOS
                // The session for playing (background, silent switch) – Qt sets "Ambient"
                // when the sound output opens (AudioSession_ios.mm)
                << wait(1500)
                << check(u"iOS: audio session \"Playback\" while it plays"_s, [this] {
                       return !m_metronome || !m_metronome->property("running").toBool() || qupilPlaybackAudioSessionSet();
                   })
#endif
                << tap(u"^(Stopp|Start)$"_s, u"tap Stopp (or Start again)"_s);
    }
    // Appearance: dark and back to light
    {
        Case &c = add(u"appearance"_s, u"switch to dark and back to light"_s);
        c.steps << tab(u"Mehr"_s) << tap(u"^Einstellungen$"_s) << tap(u"^Darstellung"_s)
                << act(u"dump"_s, [this] { writeDump(u"screen-appearance"_s); })
                << tap(u"^Dunkel$"_s)
                << check(u"dark"_s, [this] { return m_theme && m_theme->property("dark").toBool(); })
                << snap(u"appearance-dark"_s)
                << tap(u"^Hell$"_s)
                << check(u"light"_s, [this] { return m_theme && !m_theme->property("dark").toBool(); });
    }
    // Language: English and back to German
    {
        Case &c = add(u"language"_s, u"switch the language to English and back"_s);
        c.steps << tab(u"Mehr"_s) << tap(u"^Einstellungen$"_s) << tap(u"^Darstellung"_s)
                << tap(u"combobox:^Sprache$"_s) << wait(400)
                << tap(u"^English$"_s) << see(u"tab:^Schedule$"_s) << see(u"combobox:^Language$"_s)
                << snap(u"language-english"_s)
                << tap(u"combobox:^Language$"_s) << tap(u"^Deutsch$"_s) << see(u"tab:^Stundenplan$"_s);
    }
    // Reminders page opens with the sample reminders
    {
        Case &c = add(u"reminders"_s, u"open the reminders"_s);
        c.steps << tab(u"Mehr"_s) << tap(u"^Erinnerungen"_s) << gone(u"^Vorspielkandidaten"_s)
                << snap(u"reminders"_s) << act(u"dump"_s, [this] { writeDump(u"screen-reminders"_s); })
                << tap(u"^Mehr$"_s, u"back to More"_s) << see(u"^Vorspielkandidaten"_s);
    }
    // Test mode: seven taps on the version, then off again
    {
        Case &c = add(u"test-mode"_s, u"switch the test mode on (7 taps on the version) and off"_s);
        c.steps << tab(u"Mehr"_s) << tap(u"^Einstellungen$"_s) << tap(u"^Über Qupil"_s) << gone(u"^Darstellung"_s)
                << act(u"dump"_s, [this] { writeDump(u"screen-about"_s); });
        for (int i = 0; i < 7; ++i)
            c.steps << tap(u"^Version "_s, u"tap the version (%1)"_s.arg(i + 1));
        c.steps << check(u"test mode on"_s, [this] { return m_app->testMode(); }, 15000)
                << check(u"sample data of the test mode ready"_s, [this] { return !m_app->busy(); }, 30000)
                << snap(u"test-mode"_s)
                << act(u"test mode off"_s, [this] { m_app->setTestMode(false); })
                << check(u"test mode off"_s, [this] { return !m_app->testMode(); }, 15000);
    }
    // Test mode: create and edit a task with points, leave/re-enter, reset; the sample
    // database keeps its data (--ui-test-phase restart checks a real restart).
    {
        auto taskId = std::make_shared<QString>();
        auto membership = std::make_shared<QString>();
        auto pointIds = std::make_shared<QStringList>();
        const auto sampleMembership = [this](const QString &name, QString *out) {
            for (const QVariant &v : m_data->students()) {
                const QVariantMap s = v.toMap();
                if (s.value(u"name"_s).toString() != name)
                    continue;
                for (const QVariant &m : m_data->student(s.value(u"id"_s).toString()).value(u"memberships"_s).toList())
                    if (m.toMap().value(u"active"_s).toBool()) {
                        *out = m.toMap().value(u"id"_s).toString();
                        return !out->isEmpty();
                    }
            }
            return false;
        };
        const auto confirmResetInDialog = [this] {
            return Step { u"confirm the reset in the dialog"_s, [this] {
                              for (const Node &n : nodes())
                                  if (n.role == u"button"_s && n.name == u"Testdaten zurücksetzen"_s
                                      && !n.rect.isEmpty() && !covered(n)) {
                                      click(n.rect.center());
                                      return true;
                                  }
                              return false;
                          } };
        };
        const auto dragGripTo = [this](const QString &gripName, const QString &target) {
            const auto centerOf = [this](const QString &pattern) -> QPointF {
                Node n;
                return find(pattern, &n) && !n.rect.isEmpty() ? n.rect.center() : QPointF();
            };
            const QString grip = u"^"_s + QRegularExpression::escape(gripName) + u"$"_s;
            return fingerDrag([centerOf, grip] { return centerOf(grip); },
                              [centerOf, target] { return centerOf(target); }, 500);
        };
        Case &c = add(u"practice-tasks"_s,
                      u"test mode: create and edit a task with points, leave and re-enter, reset the sample data"_s);
        c.steps << tab(u"Mehr"_s) << tap(u"^Einstellungen$"_s) << tap(u"^Über Qupil"_s) << gone(u"^Darstellung$"_s);
        for (int i = 0; i < 7; ++i)
            c.steps << tap(u"^Version "_s, u"tap the version (%1)"_s.arg(i + 1));
        c.steps << check(u"test mode on"_s, [this] { return m_app->testMode(); }, 15000)
                << check(u"sample data of the test mode ready"_s, [this] { return !m_app->busy(); }, 30000)
                << act(u"remember Lena's sample lesson"_s, [sampleMembership, membership] {
                       if (!sampleMembership(u"Lena Muster"_s, membership.get()))
                           membership->clear();
                   })
                << check(u"the sample lesson is there"_s, [membership] { return !membership->isEmpty(); })
                << openStudent(u"Lena Muster"_s)
                << see(u"^Aufgaben$"_s) << see(u"^Noch keine Aufgaben$"_s)
                << see(u"^Testdaten zurücksetzen$"_s)
                << snap(u"practice-empty"_s)
                // Create a task with two points, tick the first and save.
                << tap(u"^Neue Aufgabe$"_s) << see(u"edit:^Aufgabe$"_s)
                << tap(u"edit:^Aufgabe$"_s) << type(u"UI-Test Tonleiter"_s)
                << tap(u"edit:^Punkt hinzufügen$"_s) << type(u"Metronom 60"_s)
                << key(Qt::Key_Return, u"add the first point"_s) << see(u"^Erledigt: Metronom 60$"_s)
                << tap(u"edit:^Punkt hinzufügen$"_s) << type(u"Bogen locker"_s)
                << key(Qt::Key_Return, u"add the second point"_s) << see(u"^Erledigt: Bogen locker$"_s)
                << tap(u"^Erledigt: Metronom 60$"_s, u"tick the first point"_s)
                << snap(u"practice-edit"_s)
                << tap(u"^Speichern$"_s) << gone(u"edit:^Aufgabe$"_s)
                << see(u"^UI-Test Tonleiter$"_s)
                << tap(u"^Aufklappen: UI-Test Tonleiter$"_s, u"unfold the points"_s)
                << see(u"^Einklappen: UI-Test Tonleiter$"_s)
                << see(u"^Bogen locker$"_s)
                // The done point is folded into one line (decision 17.12.2026, variant A)
                // The line of done points by keyboard (review round 10, W1): Tab from the task's
                // last button, Space unfolds it
                << gone(u"^Metronom 60$"_s)
                << act(u"the keyboard starts at the task's actions"_s, [this] {
                       Node actions;
                       if (find(u"^Aktionen: UI-Test Tonleiter$"_s, &actions) && actions.item)
                           actions.item->forceActiveFocus(Qt::TabFocusReason);
                   })
                << key(Qt::Key_Tab, u"Tab goes on to the done points"_s)
                << check(u"the line of done points has the focus"_s, [this] {
                       Node line;
                       return find(u"^1 Punkt erledigt$"_s, &line) && line.item && line.item->hasActiveFocus();
                   })
                << key(Qt::Key_Space, u"Space unfolds the done point"_s)
                << see(u"^Metronom 60$"_s)
                << snap(u"practice-card-open"_s)
                << check(u"saved with two stable point ids"_s, [this, membership, taskId, pointIds] {
                       const QVariantList tasks = m_data->practiceTasks(*membership);
                       if (tasks.size() != 1)
                           return false;
                       const QVariantMap t = tasks.first().toMap();
                       *taskId = t.value(u"id"_s).toString();
                       const QVariantList ps = t.value(u"points"_s).toList();
                       pointIds->clear();
                       for (const QVariant &p : ps)
                           pointIds->append(p.toMap().value(u"id"_s).toString());
                       return !taskId->isEmpty() && t.value(u"title"_s).toString() == u"UI-Test Tonleiter"_s
                              && ps.size() == 2 && pointIds->size() == 2
                              && pointIds->at(0) != pointIds->at(1) && !pointIds->at(0).isEmpty()
                              && ps.at(0).toMap().value(u"done"_s).toBool()
                              && !ps.at(1).toMap().value(u"done"_s).toBool();
                   })
                // Edit title and point text, add a point, tick/un-tick and save again.
                << tap(u"^Aktionen: UI-Test Tonleiter$"_s) << tap(u"^Bearbeiten$"_s) << see(u"edit:^Aufgabe$"_s)
                << tap(u"edit:^Aufgabe$"_s) << clearField() << type(u"UI-Test Tonleiter neu"_s)
                << tap(u"edit:^Punkt$"_s) << clearField() << type(u"Bogen locker ergänzt"_s)
                << tap(u"edit:^Punkt hinzufügen$"_s) << type(u"Tonleiter G-Dur"_s)
                << key(Qt::Key_Return, u"add the third point"_s) << see(u"^Erledigt: Tonleiter G-Dur$"_s)
                << see(u"^Erledigt: Bogen locker ergänzt$"_s)
                << tap(u"^Erledigt: Bogen locker ergänzt$"_s, u"tick the second point"_s)
                << tap(u"^Erledigt: Metronom 60$"_s, u"un-tick the first point"_s)
                << snap(u"practice-edit-again"_s)
                << tap(u"^Speichern$"_s) << gone(u"edit:^Aufgabe$"_s)
                << see(u"^UI-Test Tonleiter neu$"_s)
                << see(u"^Metronom 60$"_s) << see(u"^Tonleiter G-Dur$"_s)
                << tap(u"^1 Punkt erledigt$"_s, u"unfold the done point"_s) << see(u"^Bogen locker ergänzt$"_s)
                << check(u"edited: same task and point ids, one new point, check marks toggled"_s,
                         [this, membership, taskId, pointIds] {
                             const QVariantList tasks = m_data->practiceTasks(*membership);
                             if (tasks.size() != 1)
                                 return false;
                             const QVariantMap t = tasks.first().toMap();
                             const QVariantList ps = t.value(u"points"_s).toList();
                             if (t.value(u"id"_s).toString() != *taskId
                                 || t.value(u"title"_s).toString() != u"UI-Test Tonleiter neu"_s || ps.size() != 3)
                                 return false;
                             const QString a = ps.at(0).toMap().value(u"id"_s).toString();
                             const QString b = ps.at(1).toMap().value(u"id"_s).toString();
                             const QString c = ps.at(2).toMap().value(u"id"_s).toString();
                             return a == pointIds->at(0) && b == pointIds->at(1) && !c.isEmpty()
                                    && c != a && c != b
                                    && ps.at(0).toMap().value(u"text"_s).toString() == u"Metronom 60"_s
                                    && ps.at(1).toMap().value(u"text"_s).toString() == u"Bogen locker ergänzt"_s
                                    && ps.at(2).toMap().value(u"text"_s).toString() == u"Tonleiter G-Dur"_s
                                    && !ps.at(0).toMap().value(u"done"_s).toBool()
                                    && ps.at(1).toMap().value(u"done"_s).toBool()
                                    && !ps.at(2).toMap().value(u"done"_s).toBool();
                         })
                // Switching the view and back keeps the task.
                << tap(u"^Werke$"_s) << gone(u"^UI-Test Tonleiter neu$"_s)
                << tap(u"^Notizen$"_s) << see(u"^UI-Test Tonleiter neu$"_s)
                // Leave test mode and re-enter: the saved task is still there.
                << tap(u"^Beenden$"_s, u"leave test mode"_s)
                << check(u"test mode off"_s, [this] { return !m_app->testMode(); }, 10000)
                << backIfThere(u"^Schüler$"_s)
                << tab(u"Mehr"_s) << tap(u"^Einstellungen$"_s) << tap(u"^Über Qupil"_s) << gone(u"^Darstellung$"_s);
        for (int i = 0; i < 7; ++i)
            c.steps << tap(u"^Version "_s, u"tap the version again (%1)"_s.arg(i + 1));
        c.steps << check(u"test mode on again"_s, [this] { return m_app->testMode(); }, 15000)
                << check(u"sample data ready again"_s, [this] { return !m_app->busy(); }, 30000)
                << openStudent(u"Lena Muster"_s)
                << see(u"^UI-Test Tonleiter neu$"_s)
                << tap(u"^UI-Test Tonleiter neu$"_s, u"unfold the saved task again"_s)
                << see(u"^Metronom 60$"_s) << see(u"^Tonleiter G-Dur$"_s)
                << tap(u"^1 Punkt erledigt$"_s, u"unfold the done point"_s) << see(u"^Bogen locker ergänzt$"_s)
                << snap(u"practice-reentered"_s)
                << check(u"same ids and check marks after leaving and re-entering"_s,
                         [this, membership, taskId, pointIds] {
                             const QVariantList tasks = m_data->practiceTasks(*membership);
                             if (tasks.size() != 1)
                                 return false;
                             const QVariantMap t = tasks.first().toMap();
                             const QVariantList ps = t.value(u"points"_s).toList();
                             return t.value(u"id"_s).toString() == *taskId && ps.size() == 3
                                    && ps.at(0).toMap().value(u"id"_s).toString() == pointIds->at(0)
                                    && ps.at(1).toMap().value(u"id"_s).toString() == pointIds->at(1)
                                    && ps.at(1).toMap().value(u"done"_s).toBool()
                                    && !ps.at(0).toMap().value(u"done"_s).toBool();
                         })
                // A second task starts at the end, its points can be reordered, and the
                // task can be moved to the top: the list order is the priority.
                << tap(u"^Neue Aufgabe$"_s) << see(u"edit:^Aufgabe$"_s)
                << tap(u"edit:^Aufgabe$"_s) << type(u"UI-Test Priorität"_s)
                << tap(u"edit:^Punkt hinzufügen$"_s) << type(u"Wichtig"_s)
                << key(Qt::Key_Return, u"add the first priority point"_s) << see(u"^Erledigt: Wichtig$"_s)
                << tap(u"edit:^Punkt hinzufügen$"_s) << type(u"Weniger wichtig"_s)
                << key(Qt::Key_Return, u"add the second priority point"_s) << see(u"^Erledigt: Weniger wichtig$"_s)
                << dragGripTo(u"Punkt verschieben (ziehen oder Pfeiltasten): Weniger wichtig"_s,
                              u"^Erledigt: Wichtig$"_s)
                << fingerDone() << wait(250)
                << snap(u"practice-points-order"_s)
                << tap(u"^Speichern$"_s) << gone(u"edit:^Aufgabe$"_s)
                << see(u"^UI-Test Priorität$"_s)
                << check(u"new task at the end, the point order is saved"_s, [this, membership, taskId] {
                       const QVariantList tasks = m_data->practiceTasks(*membership);
                       if (tasks.size() != 2 || tasks.at(0).toMap().value(u"id"_s).toString() != *taskId)
                           return false;
                       const QVariantMap second = tasks.at(1).toMap();
                       const QVariantList points = second.value(u"points"_s).toList();
                       return second.value(u"title"_s).toString() == u"UI-Test Priorität"_s
                              && points.size() == 2
                              && points.at(0).toMap().value(u"text"_s).toString() == u"Weniger wichtig"_s
                              && points.at(1).toMap().value(u"text"_s).toString() == u"Wichtig"_s;
                   })
                << dragGripTo(u"Aufgabe verschieben (ziehen oder Pfeiltasten): UI-Test Priorität"_s,
                              u"^UI-Test Tonleiter neu$"_s)
                << fingerDone() << wait(250)
                << check(u"the important task is first in the data"_s, [this, membership, taskId, pointIds] {
                       const QVariantList tasks = m_data->practiceTasks(*membership);
                       if (tasks.size() != 2 || tasks.at(0).toMap().value(u"title"_s).toString() != u"UI-Test Priorität"_s)
                           return false;
                       const QVariantMap first = tasks.at(1).toMap();
                       const QVariantList points = first.value(u"points"_s).toList();
                       return first.value(u"id"_s).toString() == *taskId && points.size() == 3
                              && points.at(0).toMap().value(u"id"_s).toString() == pointIds->at(0)
                              && points.at(1).toMap().value(u"id"_s).toString() == pointIds->at(1)
                              && points.at(1).toMap().value(u"done"_s).toBool();
                   })
                << check(u"the important task is above the other one on screen"_s, [this] {
                       Node top, below;
                       return find(u"^UI-Test Priorität$"_s, &top) && find(u"^UI-Test Tonleiter neu$"_s, &below)
                              && !top.rect.isEmpty() && !below.rect.isEmpty() && top.rect.top() < below.rect.top();
                   })
                << check(u"task controls are compact, ordered unfold, edit, grip and do not overlap"_s, [this] {
                       Node fold, edit, grip;
                       const bool found = find(u"^(Aufklappen|Einklappen): UI-Test Priorität$"_s, &fold)
                                          && find(u"^Aktionen: UI-Test Priorität$"_s, &edit)
                                          && find(u"^Aufgabe verschieben.*: UI-Test Priorität$"_s, &grip);
                       if (!found || fold.rect.isEmpty() || edit.rect.isEmpty() || grip.rect.isEmpty())
                           return false;
                       return fold.rect.width() <= 40.5 && fold.rect.height() <= 40.5
                              && edit.rect.width() <= 40.5 && edit.rect.height() <= 40.5
                              && grip.rect.width() <= 40.5 && grip.rect.height() <= 40.5
                              && fold.rect.right() <= edit.rect.left() && edit.rect.right() <= grip.rect.left();
                   })
                << snap(u"practice-priority"_s)
                << dragGripTo(u"Aufgabe verschieben (ziehen oder Pfeiltasten): UI-Test Priorität"_s,
                              u"^Tonleiter G-Dur$"_s)
                << fingerDone() << wait(250)
                << check(u"the list order changes back"_s, [this, membership, taskId] {
                       const QVariantList tasks = m_data->practiceTasks(*membership);
                       return tasks.size() == 2 && tasks.at(0).toMap().value(u"id"_s).toString() == *taskId
                              && tasks.at(1).toMap().value(u"title"_s).toString() == u"UI-Test Priorität"_s;
                   })
                << dragGripTo(u"Aufgabe verschieben (ziehen oder Pfeiltasten): UI-Test Priorität"_s,
                              u"^UI-Test Tonleiter neu$"_s)
                << fingerDone() << wait(250)
                << check(u"priority order is saved before the reset"_s, [this, membership] {
                       const QVariantList tasks = m_data->practiceTasks(*membership);
                       return tasks.size() == 2 && tasks.at(0).toMap().value(u"title"_s).toString() == u"UI-Test Priorität"_s;
                   })
                // "+ Stunde" (phase 3): cancel keeps everything; "Stunde abschließen" closes the lesson
                << tap(u"^Stunde$"_s, u"open the lesson window"_s)
                << see(u"^(Stunde abschließen|Abschließen)$"_s) << see(u"^Abbrechen$"_s)
                << snap(u"practice-lesson-window"_s)
                << tap(u"^Abbrechen$"_s) << gone(u"^(Stunde abschließen|Abschließen)$"_s)
                << check(u"cancelling the lesson window created no lesson"_s, [this, membership] {
                       return m_data->practiceLessons(*membership).isEmpty();
                   })
                << see(u"^Noch keine abgeschlossenen Stunden$"_s)
                << snap(u"practice-history-empty"_s)
                << tap(u"^Stunde$"_s, u"open the lesson window again"_s)
                << tap(u"^(Stunde abschließen|Abschließen)$"_s, u"finish the lesson"_s)
                << gone(u"^(Stunde abschließen|Abschließen)$"_s)
                << see(u"^Unterrichtsverlauf$"_s) << see(u"^Einklappen: "_s)
                << snap(u"practice-history-collapsed"_s)
                << check(u"finished lesson stores the current task and point snapshot"_s, [this, membership] {
                       const QVariantList lessons = m_data->practiceLessons(*membership);
                       if (lessons.size() != 1)
                           return false;
                       const QVariantMap entry = lessons.first().toMap();
                       const QVariantList tasks = entry.value(u"tasks"_s).toList();
                       if (entry.value(u"date"_s).toString() != m_data->today() || tasks.size() != 2)
                           return false;
                       const QVariantMap first = tasks.at(0).toMap();
                       const QVariantMap second = tasks.at(1).toMap();
                       const QVariantList p1 = first.value(u"points"_s).toList();
                       const QVariantList p2 = second.value(u"points"_s).toList();
                       return first.value(u"title"_s).toString() == u"UI-Test Priorität"_s
                              && p1.size() == 2
                              && p1.at(0).toMap().value(u"text"_s).toString() == u"Weniger wichtig"_s
                              && p1.at(1).toMap().value(u"text"_s).toString() == u"Wichtig"_s
                              && second.value(u"title"_s).toString() == u"UI-Test Tonleiter neu"_s
                              && p2.size() == 3
                              && !p2.at(0).toMap().value(u"done"_s).toBool()
                              && p2.at(1).toMap().value(u"done"_s).toBool()
                              && !p2.at(2).toMap().value(u"done"_s).toBool();
                   })
                // The newest lesson is open: what came new and what was done in it
                << see(u"^neu aufgegeben: Weniger wichtig$"_s) << see(u"^neu aufgegeben: Wichtig$"_s)
                << see(u"^erledigt: Bogen locker ergänzt$"_s) << see(u"^neu aufgegeben: Tonleiter G-Dur$"_s)
                << snap(u"practice-history-open"_s)
                // Without a mouse: the head of an entry takes the focus with Tab, Space and Enter fold
                // and unfold it (review round 8: it was a plain Item, not reachable by keyboard)
                << check(u"the history head takes the keyboard focus"_s, [this] {
                       Node head;
                       if (!find(u"^Einklappen: "_s, &head) || !head.item || !head.item->activeFocusOnTab())
                           return false;
                       head.item->forceActiveFocus(Qt::TabFocusReason);
                       return head.item->hasActiveFocus();
                   })
                << key(Qt::Key_Space, u"Space folds the entry"_s) << see(u"^Aufklappen: "_s)
                << check(u"the folded head keeps the focus"_s, [this] {
                       Node head;
                       return find(u"^Aufklappen: "_s, &head) && head.item && head.item->hasActiveFocus();
                   })
                << key(Qt::Key_Return, u"Enter unfolds the entry"_s) << see(u"^Einklappen: "_s)
                << check(u"finishing the same day again is not offered"_s, [this] {
                       return !find(u"^Stunde abschließen$"_s);
                   })
                // Reset: cancelling keeps everything.
                << tap(u"^Testdaten zurücksetzen$"_s, u"open the reset confirmation"_s)
                << see(u"^Abbrechen$"_s)
                << snap(u"practice-reset-confirm"_s)
                << tap(u"^Abbrechen$"_s)
                << gone(u"^Abbrechen$"_s)
                << check(u"cancelling reset changed nothing"_s, [this, membership, taskId] {
                       const QVariantList tasks = m_data->practiceTasks(*membership);
                       return m_app->testMode() && tasks.size() == 2
                              && tasks.at(0).toMap().value(u"title"_s).toString() == u"UI-Test Priorität"_s
                              && tasks.at(1).toMap().value(u"id"_s).toString() == *taskId
                              && m_data->practiceLessons(*membership).size() == 1;
                   })
                // Confirming resets only the sample data; test mode stays on and the view refreshes.
                << tap(u"^Testdaten zurücksetzen$"_s, u"open the reset confirmation again"_s)
                << confirmResetInDialog()
                << check(u"reset finished, still in test mode"_s, [this] {
                       return m_app->testMode() && !m_app->busy()
                              && m_app->databasePath().endsWith(u"/testmode/qupil.db"_s);
                   }, 30000)
                << check(u"all sample tasks and lesson history were removed"_s, [this] {
                       return m_app->store()->select(u"practice_task"_s).isEmpty()
                              && m_app->store()->select(u"task_point"_s).isEmpty()
                              && m_app->store()->select(u"lesson_close"_s).isEmpty();
                   })
                << check(u"back on the overview after the reset"_s,
                         [this] { return windowProperty("currentPage").toInt() == 0; })
                << act(u"remember the fresh sample lesson"_s, [sampleMembership, membership] {
                       if (!sampleMembership(u"Lena Muster"_s, membership.get()))
                           membership->clear();
                   })
                << openStudent(u"Lena Muster"_s)
                << see(u"^Aufgaben$"_s) << see(u"^Noch keine Aufgaben$"_s)
                << see(u"^Noch keine abgeschlossenen Stunden$"_s)
                << gone(u"^UI-Test Tonleiter neu$"_s) << gone(u"^UI-Test Priorität$"_s)
                << snap(u"practice-after-reset"_s)
                // One more task for the real restart check in the restart phase.
                << tap(u"^Neue Aufgabe$"_s) << see(u"edit:^Aufgabe$"_s)
                << tap(u"edit:^Aufgabe$"_s) << type(u"Neustart-Aufgabe"_s)
                << tap(u"edit:^Punkt hinzufügen$"_s) << type(u"Nach Neustart"_s)
                << key(Qt::Key_Return, u"add the point"_s) << see(u"^Erledigt: Nach Neustart$"_s)
                << tap(u"^Speichern$"_s) << gone(u"edit:^Aufgabe$"_s)
                << see(u"^Neustart-Aufgabe$"_s)
                << check(u"task for the restart is saved"_s, [this, membership] {
                       const QVariantList tasks = m_data->practiceTasks(*membership);
                       return tasks.size() == 1
                              && tasks.first().toMap().value(u"title"_s).toString() == u"Neustart-Aufgabe"_s;
                   })
                // Finish this lesson too, so the restart phase can check the history survives.
                << tap(u"^Stunde$"_s, u"open the lesson window for the restart lesson"_s)
                << tap(u"^(Stunde abschließen|Abschließen)$"_s, u"finish the restart lesson"_s)
                << gone(u"^(Stunde abschließen|Abschließen)$"_s)
                << check(u"lesson history for the restart is saved"_s, [this, membership] {
                       const QVariantList lessons = m_data->practiceLessons(*membership);
                       if (lessons.size() != 1)
                           return false;
                       const QVariantList snapTasks = lessons.first().toMap().value(u"tasks"_s).toList();
                       return snapTasks.size() == 1
                              && snapTasks.first().toMap().value(u"title"_s).toString() == u"Neustart-Aufgabe"_s;
                   });

        // Phase 3: the lesson window with the lesson's tasks, the history, a pause "until
        // about", the correction of the newest lesson (decisions 17.12.2026)
        auto flowMembership = std::make_shared<QString>();
        auto closingsBefore = std::make_shared<int>(0);
        auto savedEntry = std::make_shared<QString>();
        auto closedEntry = std::make_shared<QString>();
        auto planId = std::make_shared<QString>();
        auto groupStudent = std::make_shared<QString>();
        auto groupLesson = std::make_shared<QString>();
        auto otherStudent = std::make_shared<QString>();
        auto remotePoint = std::make_shared<QString>();
        auto privateNote = std::make_shared<QString>();
        auto groupMembership = std::make_shared<QString>();
        auto conflictClosing = std::make_shared<QString>();
        //! A sheet of the main window by its name (Main.qml sheet())
        const auto sheetNamed = [this](const QString &name) -> QObject * {
            QVariant sheet;
            QMetaObject::invokeMethod(m_window, "sheet", Q_RETURN_ARG(QVariant, sheet), Q_ARG(QVariant, name));
            return sheet.value<QObject *>();
        };
        const auto taskNamed = [this, flowMembership](const QString &title) {
            for (const QVariant &v : m_data->practiceTasks(*flowMembership))
                if (v.toMap().value(u"title"_s).toString() == title)
                    return v.toMap();
            return QVariantMap();
        };
        Case &p = add(u"practice-preparation"_s,
                      u"test mode: a preparation with tasks becomes the lesson, a second lesson the same day, marks (OP-58 to 60)"_s);
        auto prepNote = std::make_shared<QString>();
        auto prepPlan = std::make_shared<QString>();
        auto clockWas = std::make_shared<QDateTime>();
        auto prepCount = std::make_shared<int>(0);   // lessons of today closed by a case before
        const auto lessonsToday = [this, flowMembership] {
            int n = 0;
            for (const QVariant &v : m_data->practiceHistory(*flowMembership))
                n += v.toMap().value(u"date"_s).toString() == m_data->today() ? 1 : 0;
            return n;
        };
        const auto dueAt = [this, flowMembership](const QString &day) {
            QStringList out;
            for (const QString &id : m_data->practiceLesson(*flowMembership, day).value(u"due"_s).toStringList())
                out << m_data->get(u"practice_task"_s, id).value(u"title"_s).toString();
            return out;
        };
        //! Lessons of today from a case before (there may be two): cancelled, today's is new
        const auto cancelToday = [this](const QString &membership) {
            for (int i = 0; i < 9; ++i) {
                const QString entry = m_data->practiceLesson(membership, m_data->today()).value(u"entry_id"_s).toString();
                if (entry.isEmpty() || !m_app->store()->update(u"lesson_entry"_s, entry, { { u"state"_s, 2 } }))
                    return;
            }
        };
        const auto nextWeek = [] { return Qupil::Clock::today().addDays(7).toString(Qt::ISODate); };
        p.steps << act(u"test mode on"_s, [this] { if (!m_app->testMode()) m_app->setTestMode(true); })
                << check(u"test mode ready"_s, [this] { return m_app->testMode() && !m_app->busy(); }, 30000)
                << act(u"Lena: a lesson of today with a note, still open, and a preparation for it"_s,
                       [this, sampleMembership, flowMembership, prepNote, prepPlan, taskNamed, cancelToday, lessonsToday, prepCount] {
                       if (!sampleMembership(u"Lena Muster"_s, flowMembership.get()))
                           return;
                       const QString m = *flowMembership;
                       const QString student = m_data->get(u"membership"_s, m).value(u"student_id"_s).toString();
                       for (const QVariant &v : m_data->practiceTasks(m))
                           m_data->deletePracticeTask(m, v.toMap().value(u"id"_s).toString());
                       for (const QVariant &v : m_data->plans(m))
                           m_data->deletePlan(v.toMap().value(u"id"_s).toString(), false);
                       cancelToday(m);
                       *prepCount = lessonsToday();
                       m_data->savePracticeTask(student, m, {}, u"UI-Menuett"_s,
                                                { QVariantMap { { u"text"_s, u"UI-Takt 1–8"_s } }, QVariantMap { { u"text"_s, u"UI-Bogen"_s } } });
                       m_data->savePracticeTask(student, m, {}, u"UI-Etüde"_s, {});
                       *prepPlan = m_data->savePlan(m, {}, m_data->today(), u"UI-Leihgeige\nUI-Vorspieltermin"_s, false, {});
                       m_data->savePracticePreparation(m, m_data->today(), { taskNamed(u"UI-Menuett"_s).value(u"id"_s).toString() }, *prepPlan);
                       *prepNote = m_data->addNote(m, m_data->today(), u"UI-Bogenhaltung"_s, false);
                       m_data->savePracticeLesson(student, m, m_data->today(), QVariantMap { { u"tasks"_s, QVariantList() } }, *prepNote, false);
                   })
                << openStudent(u"Lena Muster"_s)
                // Tasks, then the preparation, then what has been (user's decision 22.12.2026)
                << check(u"the preparation stands between the tasks and the history"_s, [this] {
                       const auto top = [this](const QString &name) {
                           for (QQuickItem *i : m_window->findChildren<QQuickItem *>())
                               if (i->objectName() == name && i->isVisible())
                                   return i->mapToScene(QPointF(0, 0)).y();
                           Node node;   // a delegate is no QObject child of the window
                           return find(u"^Planung für heute"_s, &node) && node.item ? node.item->mapToScene(QPointF(0, 0)).y() : -1e9;
                       };
                       const qreal tasks = top(u"practiceTasksCard"_s), plan = top(u"planCard"_s), history = top(u"practiceHistoryCard"_s);
                       return tasks > -1e8 && plan > -1e8 && history > -1e8 && tasks < plan && plan < history;
                   })
                // The card: the chosen task, its points to unfold, the text, and the way into the lesson
                << see(u"^UI-Menuett, noch 2 "_s)
                // On phones the floating buttons can lie over it: to the middle first, as a person scrolls
                << Step { u"scroll the chosen task to the middle"_s, [this] {
                              Node node;
                              if (!find(u"^UI-Menuett, noch 2 "_s, &node))
                                  return false;
                              scrollIntoView(node);
                              return true;
                          } }
                << wait(300)
                << tap(u"^UI-Menuett, noch 2 "_s, u"unfold the chosen task"_s)
                << see(u"UI-Takt 1–8"_s) << see(u"^Stunde daraus machen$"_s) << snap(u"practice-preparation-card"_s)
                << tap(u"^Stunde daraus machen$"_s) << see(u"^In die Stunde übernehmen$"_s)
                << gone(u"^Vor dem Speichern noch bearbeiten$"_s)
                << tap(u"^UI-Vorspieltermin$"_s, u"not this time"_s) << snap(u"practice-preparation-take"_s)
                << tap(u"^In die Stunde übernehmen$"_s) << gone(u"^In die Stunde übernehmen$"_s)
                << see(u"^(Stunde abschließen|Abschließen)$"_s)
                << check(u"the note the lesson had, below it what was taken over (question 1 A)"_s, [sheetNamed] {
                       QObject *o = sheetNamed(u"note"_s);
                       QVariant text;
                       if (!o || !QMetaObject::invokeMethod(o, "currentText", Q_RETURN_ARG(QVariant, text)))
                           return false;
                       const qsizetype old = text.toString().indexOf(u"UI-Bogenhaltung"_s);
                       return old >= 0 && text.toString().indexOf(u"UI-Leihgeige"_s) > old && !text.toString().contains(u"UI-Vorspieltermin"_s);
                   })
                << check(u"the chosen task is marked, the other is not"_s, [this] {
                       Node due, other;
                       return find(u"^Dran: UI-Menuett$"_s, &due) && due.item && due.item->property("selected").toBool()
                              && find(u"^Dran: UI-Etüde$"_s, &other) && other.item && !other.item->property("selected").toBool();
                   })
                // Question 3 A: the mark goes with the tick and is there again without it
                << tap(u"^Geschafft: UI-Menuett$"_s) << gone(u"^Dran: UI-Menuett$"_s)
                << tap(u"^Geschafft: UI-Menuett$"_s, u"the tick is taken back"_s) << see(u"^Dran: UI-Menuett$"_s)
                << snap(u"practice-preparation-lesson"_s)
                << tap(u"^(Stunde abschließen|Abschließen)$"_s, u"finish the lesson"_s) << gone(u"^(Stunde abschließen|Abschließen)$"_s)
                << check(u"one note, the rest is planned for the next lesson, the mark stands"_s, [this, flowMembership, prepNote, dueAt, nextWeek] {
                       const QString text = m_data->get(u"note"_s, *prepNote).value(u"content"_s).toString();
                       const QVariantList plans = m_data->plans(*flowMembership);
                       return text.contains(u"UI-Bogenhaltung"_s) && text.contains(u"UI-Leihgeige"_s) && plans.size() == 1
                              && plans.first().toMap().value(u"content"_s).toString() == u"UI-Vorspieltermin"_s
                              && plans.first().toMap().value(u"date"_s).toString() > m_data->today()
                              && dueAt(nextWeek()) == QStringList { u"UI-Menuett"_s };
                   })
                // Another lesson today: asked first (OP-59)
                << tap(u"^Stunde$"_s, u"'+ Stunde' again"_s) << see(u"^Weitere Stunde anlegen$"_s) << see(u"^Diese Stunde ansehen$"_s)
                << snap(u"practice-second-question"_s)
                << tap(u"^Weitere Stunde anlegen$"_s) << see(u"^(Stunde abschließen|Abschließen)$"_s)
                << gone(u"^Diese Stunde ist schon abgeschlossen"_s)
                << see(u"edit:^(Neue|Weitere) Aufgabe$"_s)
                << check(u"its note is empty, the mark came along"_s, [this, sheetNamed] {
                       QObject *o = sheetNamed(u"note"_s);
                       QVariant text;
                       Node due;
                       return o && QMetaObject::invokeMethod(o, "currentText", Q_RETURN_ARG(QVariant, text)) && text.toString().isEmpty()
                              && find(u"^Dran: UI-Menuett$"_s, &due) && due.item && due.item->property("selected").toBool();
                   })
                << tap(u"^Dran: UI-Menuett$"_s, u"dealt with: the mark is taken back"_s)
                << tap(u"^Dran: UI-Etüde$"_s, u"and the étude marked"_s)
                << tap(u"edit:^Notiz$"_s) << type(u"UI-Vorspiel geprobt"_s) << snap(u"practice-second-window"_s)
                << tap(u"^(Stunde abschließen|Abschließen)$"_s, u"finish the second lesson"_s) << gone(u"^(Stunde abschließen|Abschließen)$"_s)
                << check(u"two lessons with a note each, the marks as they were left"_s, [this, flowMembership, dueAt, nextWeek] {
                       QStringList notes;
                       for (const QVariant &v : m_data->practiceHistory(*flowMembership))
                           if (v.toMap().value(u"date"_s).toString() == m_data->today())
                               notes << v.toMap().value(u"note"_s).toMap().value(u"content"_s).toString();
                       return notes.size() >= 2 && notes.at(0) == u"UI-Vorspiel geprobt"_s && notes.at(1).contains(u"UI-Leihgeige"_s)
                              && dueAt(nextWeek()) == QStringList { u"UI-Etüde"_s };
                   })
                << check(u"both are numbered"_s, [this, prepCount] {
                       return find(u"· %1\\. Stunde"_s.arg(*prepCount + 2)) && find(u"· %1\\. Stunde"_s.arg(*prepCount + 1));
                   }) << snap(u"practice-second-history"_s)
                << tap(u"^Stunde$"_s, u"'+ Stunde' once more"_s) << tap(u"^Diese Stunde ansehen$"_s)
                << see(u"^Diese Stunde ist schon abgeschlossen"_s)
                << tap(u"^Abbrechen$"_s) << gone(u"^Diese Stunde ist schon abgeschlossen"_s)
                << check(u"no lesson more"_s, [lessonsToday, prepCount] { return lessonsToday() == *prepCount + 2; })
                // Question 2 A: a preparation left over for the closed lesson goes to the next one
                << act(u"a preparation for today left over"_s, [this, flowMembership, prepPlan] {
                       for (const QVariant &v : m_data->plans(*flowMembership))
                           m_data->deletePlan(v.toMap().value(u"id"_s).toString(), false);
                       *prepPlan = m_data->savePlan(*flowMembership, {}, m_data->today(), u"UI-Übrig"_s, false, {});
                   })
                << see(u"^Die Stunde an dem Tag ist abgeschlossen"_s) << gone(u"^Stunde daraus machen$"_s)
                << snap(u"practice-preparation-closed"_s)
                << tap(u"^Auf nächste Stunde schieben$"_s) << gone(u"^Auf nächste Stunde schieben$"_s)
                << check(u"planned for a later day"_s, [this, prepPlan] {
                       return m_data->get(u"plan"_s, *prepPlan).value(u"date"_s).toString() > m_data->today();
                   })
                // Preparing chooses among the tasks there are; a new one belongs to the lesson or the
                // card, so none can be marked that has no identity yet (review round 4)
                << act(u"open the preparation"_s, [flowMembership, prepPlan, sheetNamed] {
                       if (QObject *o = sheetNamed(u"note"_s))
                           QMetaObject::invokeMethod(o, "editPlan", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *prepPlan), Q_ARG(QVariant, QVariant()));
                   })
                << see(u"^Planung speichern$"_s) << see(u"^Dran: UI-Etüde$"_s) << gone(u"edit:^(Neue|Weitere) Aufgabe$"_s)
                << tap(u"^Abbrechen$"_s) << gone(u"^Planung speichern$"_s)
                // Chosen tasks without a word written: a card too; discarded, the mark goes
                << act(u"only tasks for a later lesson"_s, [this, flowMembership, taskNamed, nextWeek] {
                       for (const QVariant &v : m_data->plans(*flowMembership))
                           m_data->deletePlan(v.toMap().value(u"id"_s).toString(), false);
                       m_data->savePracticePreparation(*flowMembership, nextWeek(), { taskNamed(u"UI-Menuett"_s).value(u"id"_s).toString() }, {});
                   })
                << see(u"^UI-Menuett, noch 2 "_s) << gone(u"^Stunde daraus machen$"_s) << snap(u"practice-preparation-tasks-only"_s)
                << tap(u"^Weitere Aktionen: Planung für "_s, u"open its menu"_s)
                << tap(u"menuitem:^Planung verwerfen$"_s) << see(u"button:^Abbrechen$"_s) << snap(u"practice-preparation-discard"_s)
                << tap(u"^Planung verwerfen$"_s, u"yes"_s) << gone(u"^UI-Menuett, noch 2 "_s)
                << check(u"no mark is left"_s, [dueAt, nextWeek] { return dueAt(nextWeek()).isEmpty(); })
                // Only the clock goes on, the page stays open: the hint comes with the lesson's
                // begin (OP-61; review round 1 of PR #30)
                << act(u"prepared for today, before the lesson"_s, [this, flowMembership, taskNamed, cancelToday, clockWas] {
                       *clockWas = Qupil::Clock::now();
                       Qupil::Clock::pretend(Qupil::Clock::today(), QTime(0, 1));
                       cancelToday(*flowMembership);
                       m_data->savePracticePreparation(*flowMembership, m_data->today(), { taskNamed(u"UI-Menuett"_s).value(u"id"_s).toString() }, {});
                   })
                << see(u"^UI-Menuett, noch 2 "_s) << gone(u"noch nicht abgeschlossen$"_s)
                << check(u"the lesson begins"_s, [this] {
                       Qupil::Clock::pretend(Qupil::Clock::today(), QTime(23, 58));
                       bool found = false;   // the page looks at the clock now and then: here at once
                       for (QObject *timer : m_window->findChildren<QObject *>(u"lessonClock"_s)) {
                           timer->setProperty("interval", 50);
                           found = true;
                       }
                       return found;
                   })
                << see(u"noch nicht abgeschlossen$"_s)
                << act(u"the clock as before"_s, [this, flowMembership, cancelToday, clockWas] {
                       for (QObject *timer : m_window->findChildren<QObject *>(u"lessonClock"_s))
                           timer->setProperty("interval", 20000);
                       Qupil::Clock::pretend(clockWas->date(), clockWas->time());
                       cancelToday(*flowMembership);
                   });
        Case &f = add(u"practice-lesson-flow"_s,
                      u"test mode, phase 3: a lesson through '+ Stunde', its history, a pause, a correction"_s);
        f.steps << act(u"test mode on"_s, [this] { if (!m_app->testMode()) m_app->setTestMode(true); })
                << check(u"test mode ready"_s, [this] { return m_app->testMode() && !m_app->busy(); }, 30000)
                << act(u"Lena's lesson: tasks given in a lesson before"_s, [this, sampleMembership, flowMembership, closingsBefore, cancelToday] {
                       if (!sampleMembership(u"Lena Muster"_s, flowMembership.get()))
                           return;
                       const QString student = m_data->get(u"membership"_s, *flowMembership).value(u"student_id"_s).toString();
                       for (const QVariant &v : m_data->practiceTasks(*flowMembership))
                           m_data->deletePracticeTask(*flowMembership, v.toMap().value(u"id"_s).toString());
                       cancelToday(*flowMembership);
                       m_data->savePracticeTask(student, *flowMembership, {}, u"UI-Etüde"_s,
                                                { QVariantMap { { u"text"_s, u"UI-Takt 1–8"_s } }, QVariantMap { { u"text"_s, u"UI-Takt 9–16"_s } } });
                       m_data->savePracticeTask(student, *flowMembership, {}, u"UI-Tonleiter"_s, {});
                       m_data->savePracticeTask(student, *flowMembership, {}, u"UI-Lied"_s, {});
                       const QString before = Qupil::Clock::today().addDays(-7).toString(Qt::ISODate);
                       m_data->savePracticeLesson(student, *flowMembership, before, QVariantMap { { u"tasks"_s, QVariantList() } }, {}, true);
                       *closingsBefore = m_data->practiceLessons(*flowMembership).size();
                   })
                << check(u"the tasks are given"_s, [this, flowMembership, closingsBefore] {
                       return !flowMembership->isEmpty() && *closingsBefore >= 1 && m_data->practiceTasks(*flowMembership).size() == 3;
                   })
                << openStudent(u"Lena Muster"_s)
                << see(u"^UI-Etüde$"_s)
                << check(u"the practice phase began a week ago"_s, [this, flowMembership] {
                       return m_data->practiceCardInfo(*flowMembership).value(u"since"_s).toString()
                              == Qupil::Clock::today().addDays(-7).toString(Qt::ISODate);
                   })
                // The lesson: a point done, a task finished, a new task, a note; then closed
                << tap(u"^Stunde$"_s, u"open the lesson window"_s) << see(u"^Geschafft: UI-Tonleiter$"_s)
                // Three running tasks, still no "Alle abhaken" in the real window (D-03)
                << gone(u"^Alle abhaken$"_s)
                // By keyboard only (review round 10, B2): Tab to the étude's arrow, Space unfolds,
                // Tab to its first point, Space ticks it (the closing below checks it is saved)
                << act(u"the keyboard starts at the étude's tick"_s, [this] {
                       Node tick;
                       if (find(u"^Geschafft: UI-Etüde$"_s, &tick) && tick.item)
                           tick.item->forceActiveFocus(Qt::TabFocusReason);
                   })
                << key(Qt::Key_Tab, u"Tab goes on to 'dran'"_s)
                << check(u"'dran' has the focus"_s, [this] {
                       Node due;
                       return find(u"^Dran: UI-Etüde$"_s, &due) && due.item && due.item->hasActiveFocus();
                   })
                << key(Qt::Key_Tab, u"Tab goes on to the étude's arrow"_s)
                << check(u"the étude's arrow has the focus"_s, [this] {
                       Node arrow;
                       return find(u"^Aufklappen: UI-Etüde$"_s, &arrow) && arrow.item && arrow.item->hasActiveFocus();
                   })
                << key(Qt::Key_Space, u"Space unfolds the étude"_s) << see(u"^UI-Takt 1–8$"_s)
                << key(Qt::Key_Tab, u"Tab goes to the first point"_s)
                << check(u"the first point has the focus"_s, [this] {
                       Node point;
                       return find(u"^UI-Takt 1–8$"_s, &point) && point.item && point.item->hasActiveFocus();
                   })
                << key(Qt::Key_Space, u"Space ticks the point"_s)
                << check(u"the point is ticked"_s, [this] {
                       Node point;
                       return find(u"^UI-Takt 1–8$"_s, &point) && point.item && point.item->property("done").toBool();
                   })
                << snap(u"practice-flow-keyboard"_s)
                << tap(u"^Geschafft: UI-Tonleiter$"_s, u"a whole task is finished"_s)
                << tap(u"edit:^Weitere Aufgabe$"_s) << type(u"UI-Gigue"_s) << key(Qt::Key_Return, u"Enter adds the task"_s)
                << see(u"^UI-Gigue$"_s)
                << tap(u"edit:^Notiz$"_s) << type(u"UI-Stundennotiz"_s)
                << snap(u"practice-flow-window"_s)
                // Typing the note: the format buttons, the lock among them, never run under the
                // small "Abschließen" above the keyboard (review round 2)
                << act(u"the keyboard comes"_s, [this] { m_app->setKeyboardHeight(qRound(m_window->height() * 0.4)); })
                << wait(450)
                << see(u"^Stelle nur für mich$"_s)
                << check(u"the format buttons stay clear of 'Abschließen'"_s, [this] {
                       QQuickItem *bar = nullptr;
                       QQuickItem *second = nullptr;
                       for (QQuickItem *i : m_window->findChildren<QQuickItem *>()) {
                           if (i->objectName() == u"sheetToolbar"_s && i->isVisible())
                               bar = i;
                           else if (i->objectName() == u"sheetSecondSmall"_s && i->isVisible())
                               second = i;
                       }
                       if (!bar || !second)
                           return false;
                       const QRectF a = bar->mapRectToScene(QRectF(0, 0, bar->width(), bar->height()));
                       const QRectF b = second->mapRectToScene(QRectF(0, 0, second->width(), second->height()));
                       const bool reachable = bar->property("contentWidth").toReal() <= a.width() + 0.5
                                              || bar->property("interactive").toBool();
                       return a.right() <= b.left() + 0.5 && reachable;
                   })
                << act(u"the keyboard goes"_s, [this] { m_app->setKeyboardHeight(0); })
                << wait(300)
                << tap(u"^(Stunde abschließen|Abschließen)$"_s, u"finish the lesson"_s)
                << gone(u"^(Stunde abschließen|Abschließen)$"_s)
                << check(u"closed: one closing more, the point ticked, the task finished, the new task there"_s,
                         [this, flowMembership, closingsBefore, taskNamed] {
                             const QVariantMap etude = taskNamed(u"UI-Etüde"_s);
                             const QVariantList points = etude.value(u"points"_s).toList();
                             return m_data->practiceLessons(*flowMembership).size() == *closingsBefore + 1
                                    && points.size() == 2 && points.at(0).toMap().value(u"done"_s).toBool()
                                    && !points.at(1).toMap().value(u"done"_s).toBool()
                                    && taskNamed(u"UI-Tonleiter"_s).value(u"state"_s).toString() == u"done"_s
                                    && taskNamed(u"UI-Gigue"_s).value(u"state"_s).toString() == u"run"_s;
                         })
                // The history: what this lesson did, with its note
                << see(u"^erledigt: UI-Takt 1–8$"_s) << see(u"^1 Punkt unverändert$"_s)
                << see(u"^UI-Tonleiter, geschafft$"_s) << see(u"^UI-Gigue, neu$"_s) << see(u"UI-Stundennotiz"_s)
                << snap(u"practice-flow-history"_s)
                // A pause "until about": two weeks
                << tap(u"^Aktionen: UI-Etüde$"_s) << tap(u"^Pausieren$"_s) << see(u"^2 Wochen$"_s)
                << tap(u"^2 Wochen$"_s) << snap(u"practice-flow-pause"_s)
                << tap(u"^Speichern$"_s) << gone(u"^2 Wochen$"_s)
                << check(u"paused until about two weeks from today"_s, [taskNamed] {
                       const QVariantMap t = taskNamed(u"UI-Etüde"_s);
                       return t.value(u"state"_s).toString() == u"pause"_s
                              && t.value(u"until"_s).toString() == Qupil::Clock::today().addDays(14).toString(Qt::ISODate);
                   })
                << tap(u"^Pausiert\\s+1$"_s, u"unfold the paused tasks"_s) << see(u"^Wieder aufnehmen: UI-Etüde$"_s)
                << tap(u"^Wieder aufnehmen: UI-Etüde$"_s)
                << check(u"running again"_s, [taskNamed] { return taskNamed(u"UI-Etüde"_s).value(u"state"_s).toString() == u"run"_s; })
                // "Geschafft" by mistake: taken back as long as no closing showed it (B1)
                << act(u"a task finished by mistake"_s, [this, flowMembership, taskNamed] {
                       m_data->setPracticeTaskState(*flowMembership, taskNamed(u"UI-Lied"_s).value(u"id"_s).toString(), u"done"_s, {});
                   })
                << tap(u"^Geschafft\\s+2$"_s, u"unfold the finished tasks"_s)
                << see(u"^Doch nicht geschafft: UI-Lied$"_s) << gone(u"^Doch nicht geschafft: UI-Tonleiter$"_s)
                << tap(u"^Doch nicht geschafft: UI-Lied$"_s)
                << check(u"the task runs again"_s, [taskNamed] { return taskNamed(u"UI-Lied"_s).value(u"state"_s).toString() == u"run"_s; })
                // Another device pauses a task while the lesson window is open here: saving the
                // window keeps that pause (review round 3)
                << tap(u"^Stunde$"_s, u"the lesson window"_s) << tap(u"^Diese Stunde ansehen$"_s, u"today's lesson is closed: view it (OP-59)"_s) << see(u"^Speichern$"_s)
                << act(u"another device pauses UI-Lied meanwhile"_s, [this, flowMembership, taskNamed] {
                       m_data->setPracticeTaskState(*flowMembership, taskNamed(u"UI-Lied"_s).value(u"id"_s).toString(), u"pause"_s, {});
                   })
                << tap(u"^Speichern$"_s) << gone(u"^Diese Stunde ist schon abgeschlossen"_s)
                << check(u"the pause from the other device is kept"_s,
                         [taskNamed] { return taskNamed(u"UI-Lied"_s).value(u"state"_s).toString() == u"pause"_s; })
                << act(u"UI-Lied runs again"_s, [this, flowMembership, taskNamed] {
                       m_data->setPracticeTaskState(*flowMembership, taskNamed(u"UI-Lied"_s).value(u"id"_s).toString(), u"run"_s, {});
                   })
                // The same for the sheet "Aufgabe ändern": a point added elsewhere stays
                << tap(u"^Aktionen: UI-Gigue$"_s) << tap(u"menuitem:^Bearbeiten$"_s) << see(u"edit:^Punkt hinzufügen$"_s)
                << act(u"another device adds a point meanwhile"_s, [this, flowMembership, taskNamed, remotePoint] {
                       const QVariantMap gigue = taskNamed(u"UI-Gigue"_s);
                       const QString student = m_data->get(u"membership"_s, *flowMembership).value(u"student_id"_s).toString();
                       QVariantList points = gigue.value(u"points"_s).toList();
                       points << QVariantMap { { u"text"_s, u"UI-Anderes-Gerät"_s } };
                       m_data->savePracticeTask(student, *flowMembership, gigue.value(u"id"_s).toString(), u"UI-Gigue"_s, points);
                       *remotePoint = u"UI-Anderes-Gerät"_s;
                   })
                << tap(u"^Speichern$"_s) << gone(u"edit:^Punkt hinzufügen$"_s)
                << check(u"the point from the other device is still there"_s, [taskNamed] {
                       for (const QVariant &v : taskNamed(u"UI-Gigue"_s).value(u"points"_s).toList())
                           if (v.toMap().value(u"text"_s).toString() == u"UI-Anderes-Gerät"_s)
                               return true;
                       return false;
                   })
                // Choosing a day in the lesson window opens that day's lesson; once something is
                // typed, the day stays (review round 3)
                << tap(u"^Stunde$"_s, u"the lesson window again"_s) << tap(u"^Diese Stunde ansehen$"_s, u"today's lesson is closed: view it (OP-59)"_s) << see(u"^Speichern$"_s)
                << act(u"choose yesterday"_s, [sheetNamed] {
                       QVariant ok;
                       if (QObject *o = sheetNamed(u"note"_s))
                           QMetaObject::invokeMethod(o, "pickDate", Q_RETURN_ARG(QVariant, ok),
                                                     Q_ARG(QVariant, Qupil::Clock::today().addDays(-1).toString(Qt::ISODate)));
                   })
                << check(u"the window shows yesterday, not closed"_s, [sheetNamed] {
                       QObject *o = sheetNamed(u"note"_s);
                       return o && o->property("date").toString() == Qupil::Clock::today().addDays(-1).toString(Qt::ISODate)
                              && !o->property("lessonClosed").toBool();
                   })
                << gone(u"^Diese Stunde ist schon abgeschlossen"_s)
                << tap(u"edit:^Notiz$"_s) << type(u"UI-Gestern"_s)
                << act(u"try to choose today after typing"_s, [sheetNamed] {
                       QVariant ok;
                       if (QObject *o = sheetNamed(u"note"_s))
                           QMetaObject::invokeMethod(o, "pickDate", Q_RETURN_ARG(QVariant, ok),
                                                     Q_ARG(QVariant, Qupil::Clock::today().toString(Qt::ISODate)));
                   })
                << check(u"the day stays once something is typed"_s, [sheetNamed] {
                       QObject *o = sheetNamed(u"note"_s);
                       return o && o->property("date").toString() == Qupil::Clock::today().addDays(-1).toString(Qt::ISODate);
                   })
                << tap(u"^Abbrechen$"_s) << gone(u"^Speichern$"_s)
                << wait(6000)   // the message about the day goes away (it lies over the bottom buttons)
                // A correction of the newest lesson: a point really given but not entered
                << act(u"a point that was really given"_s, [this, flowMembership, taskNamed] {
                       const QVariantMap gigue = taskNamed(u"UI-Gigue"_s);
                       QVariantList points = gigue.value(u"points"_s).toList();
                       points << QVariantMap { { u"text"_s, u"UI-Vergessen"_s } };
                       const QString student = m_data->get(u"membership"_s, *flowMembership).value(u"student_id"_s).toString();
                       m_data->savePracticeTask(student, *flowMembership, gigue.value(u"id"_s).toString(), u"UI-Gigue"_s, points);
                   })
                // On phones the floating buttons can sit over it: to the middle first, as a person scrolls
                << Step { u"scroll 'Korrigieren' to the middle"_s, [this] {
                              Node node;
                              if (!find(u"^Korrigieren$"_s, &node))
                                  return false;
                              scrollIntoView(node);
                              return true;
                          } }
                << wait(300)
                << tap(u"^Korrigieren$"_s) << see(u"^UI-Gigue: UI-Vergessen$"_s)
                << tap(u"^UI-Gigue: UI-Vergessen$"_s, u"mark it as really given"_s)
                << snap(u"practice-flow-correction"_s)
                << tap(u"^Korrektur speichern$"_s) << gone(u"^Korrektur speichern$"_s)
                << see(u"^korrigiert am "_s) << see(u"^neu aufgegeben: UI-Vergessen$"_s)
                << tap(u"^Fassung vor der Korrektur ansehen$"_s) << gone(u"^neu aufgegeben: UI-Vergessen$"_s)
                << snap(u"practice-flow-original"_s)
                // The same day again: the lesson is closed, the window says so and offers no
                // second closing (I-09)
                << tap(u"^Stunde$"_s, u"the lesson window again"_s) << tap(u"^Diese Stunde ansehen$"_s, u"today's lesson is closed: view it (OP-59)"_s) << see(u"^Diese Stunde ist schon abgeschlossen"_s)
                << gone(u"^(Stunde abschließen|Abschließen)$"_s)
                << tap(u"^Abbrechen$"_s) << gone(u"^Diese Stunde ist schon abgeschlossen"_s)
                // A lesson note "Nur für mich" stays so when the window opens again and saves
                << act(u"the lesson's note only for me"_s, [this, flowMembership] {
                       const QString note = m_data->practiceLesson(*flowMembership, m_data->today()).value(u"note_id"_s).toString();
                       m_data->setNoteVisibility(*flowMembership, note, true);
                   })
                << tap(u"^Stunde$"_s, u"the lesson window with the private note"_s) << tap(u"^Diese Stunde ansehen$"_s, u"today's lesson is closed: view it (OP-59)"_s) << see(u"^Diese Stunde ist schon abgeschlossen"_s)
                << tap(u"^Speichern$"_s) << gone(u"^Diese Stunde ist schon abgeschlossen"_s)
                << check(u"the note is still only for me"_s, [this, flowMembership] {
                       const QString note = m_data->practiceLesson(*flowMembership, m_data->today()).value(u"note_id"_s).toString();
                       return !note.isEmpty() && m_data->get(u"note"_s, note).value(u"visibility"_s).toInt() == 1;
                   })
                // "Vorbereiten": a point added there is for the student, not locked (D-05)
                << tap(u"^Vorbereiten$"_s, u"open the preparation"_s) << see(u"^Planung speichern$"_s)
                << tap(u"^UI-Lied$"_s, u"unfold a task"_s)
                // Preparing changes no state (D-27): no pause here
                << see(u"edit:^Punkt hinzufügen$"_s) << gone(u"^Pausieren: UI-Lied$"_s)
                << tap(u"edit:^Punkt hinzufügen$"_s) << type(u"UI-Vorbereitet"_s) << key(Qt::Key_Return, u"add the point"_s)
                << snap(u"practice-flow-prepare"_s)
                << tap(u"^Planung speichern$"_s) << gone(u"^Planung speichern$"_s)
                << check(u"the prepared point is not private and waits for the next closing"_s, [taskNamed] {
                       for (const QVariant &v : taskNamed(u"UI-Lied"_s).value(u"points"_s).toList())
                           if (v.toMap().value(u"text"_s).toString() == u"UI-Vorbereitet"_s)
                               return !v.toMap().value(u"priv"_s).toBool() && v.toMap().value(u"draft"_s).toBool();
                       return false;
                   })
                << check(u"the preparation did not take over the lesson's note"_s, [this, flowMembership] {
                       for (const QVariant &v : m_data->plans(*flowMembership))
                           if (v.toMap().value(u"content"_s).toString().contains(u"UI-Stundennotiz"_s))
                               return false;
                       const QString note = m_data->practiceLesson(*flowMembership, m_data->today()).value(u"note_id"_s).toString();
                       return m_data->get(u"note"_s, note).value(u"content"_s).toString() == u"UI-Stundennotiz"_s;
                   })
                << check(u"the correction is a closing of its own, the lesson count stays"_s, [this, flowMembership, closingsBefore] {
                       // (practiceLessons lists every closing with a lesson, the correction too)
                       const QVariantList history = m_data->practiceHistory(*flowMembership);
                       return history.size() == *closingsBefore + 1
                              && !history.value(0).toMap().value(u"corrected_at"_s).toString().isEmpty();
                   })
                // Two lessons yesterday, one closed, one only saved: the hint opens the saved one
                // and closes it, the closed one stays as it was (I-15, review round 2)
                << act(u"yesterday: a closed lesson and a saved one"_s, [this, flowMembership, savedEntry, closedEntry] {
                       const QString student = m_data->get(u"membership"_s, *flowMembership).value(u"student_id"_s).toString();
                       const QString yesterday = Qupil::Clock::today().addDays(-1).toString(Qt::ISODate);
                       *closedEntry = m_data->savePracticeLesson(student, *flowMembership, yesterday,
                                                                 QVariantMap { { u"tasks"_s, QVariantList() } }, {}, true);
                       // An id after the closed one's: the day's first lesson is the closed one
                       const QString card = m_app->store()->get(u"lesson_entry"_s, *closedEntry).value(u"card_id"_s).toString();
                       *savedEntry = m_app->store()->create(u"lesson_entry"_s,
                           { { u"id"_s, u"ffffffff-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces).mid(9) },
                             { u"card_id"_s, card }, { u"date"_s, yesterday }, { u"state"_s, 0 } });
                   })
                << see(u"^Stunde vom .+ gespeichert, noch nicht abgeschlossen$"_s)
                << tap(u"^Gespeicherte Stunde abschließen$"_s, u"the hint opens the saved lesson"_s)
                << see(u"^(Stunde abschließen|Abschließen)$"_s) << gone(u"^Diese Stunde ist schon abgeschlossen"_s)
                << tap(u"^(Stunde abschließen|Abschließen)$"_s, u"close it"_s)
                << gone(u"^(Stunde abschließen|Abschließen)$"_s)
                << check(u"the saved lesson is closed, the hint is gone"_s, [this, flowMembership, savedEntry, closedEntry] {
                       const QString yesterday = Qupil::Clock::today().addDays(-1).toString(Qt::ISODate);
                       return !savedEntry->isEmpty()
                              && m_data->practiceLesson(*flowMembership, yesterday, *savedEntry).value(u"closed"_s).toBool()
                              && m_data->practiceLesson(*flowMembership, yesterday, *closedEntry).value(u"closed"_s).toBool()
                              && m_data->practiceCardInfo(*flowMembership).value(u"unclosed"_s).toString().isEmpty();
                   })
                << gone(u"^Stunde vom .+ gespeichert, noch nicht abgeschlossen$"_s)
                // A lesson the student has left: its tasks to read, nothing new (OP-02)
                << act(u"the lesson ends today; the page shows it, as choosing it in the lesson menu does"_s, [this, flowMembership] {
                       m_app->store()->update(u"membership"_s, *flowMembership, { { u"end_date"_s, m_data->today() } });
                       for (QObject *o : m_window->findChildren<QObject *>())
                           if (o->property("currentMembership").isValid() && o->property("studentId").isValid())
                               o->setProperty("membershipId", *flowMembership);
                   })
                << see(u"^Dieser Unterricht ist beendet"_s) << gone(u"^Neue Aufgabe$"_s)
                // A lesson before the end, only saved: its hint stays and closes it; the window
                // offers ticks only, nothing new (decision 18.12.2026, A)
                << act(u"a saved lesson two days ago"_s, [this, flowMembership] {
                       const QString student = m_data->get(u"membership"_s, *flowMembership).value(u"student_id"_s).toString();
                       m_data->savePracticeLesson(student, *flowMembership, Qupil::Clock::today().addDays(-2).toString(Qt::ISODate),
                                                  QVariantMap { { u"tasks"_s, QVariantList() } }, {}, false);
                   })
                << see(u"^Stunde vom .+ gespeichert, noch nicht abgeschlossen$"_s)
                << tap(u"^Gespeicherte Stunde abschließen$"_s, u"the hint of an ended lesson"_s)
                << see(u"^(Stunde abschließen|Abschließen)$"_s) << gone(u"edit:^Weitere Aufgabe$"_s)
                << tap(u"^UI-Gigue$"_s, u"unfold a task"_s) << gone(u"edit:^Punkt hinzufügen$"_s) << gone(u"^Pausieren: UI-Gigue$"_s)
                << tap(u"^(Stunde abschließen|Abschließen)$"_s, u"close the lesson before the end"_s)
                << gone(u"^(Stunde abschließen|Abschließen)$"_s)
                << check(u"the lesson before the end is closed"_s, [this, flowMembership] {
                       return m_data->practiceLesson(*flowMembership, Qupil::Clock::today().addDays(-2).toString(Qt::ISODate))
                           .value(u"closed"_s)
                           .toBool();
                   })
                // "Stunde nachtragen": a lesson never saved (decision 18.12.2026); the window opens
                // on the last lesson day before the end, another day before the end can be chosen
                << tap(u"^Eine Stunde vor dem Ende nachtragen$"_s, u"enter a lesson before the end"_s)
                << check(u"the lesson window opened from 'Stunde nachtragen'"_s, [sheetNamed] {
                       QObject *o = sheetNamed(u"note"_s);
                       return o && o->property("opened").toBool() && o->property("withTasks").toBool();
                   })
                << see(u"^Speichern$"_s) << gone(u"edit:^Weitere Aufgabe$"_s)
                << check(u"the window shows the last lesson day before the end"_s, [this, flowMembership, sheetNamed] {
                       QObject *o = sheetNamed(u"note"_s);
                       return o && o->property("date").toString() == m_data->lastLessonBeforeEnd(*flowMembership)
                              && o->property("lessonEnded").toBool();
                   })
                << act(u"choose a day three weeks ago, never saved"_s, [sheetNamed] {
                       QVariant ok;
                       if (QObject *o = sheetNamed(u"note"_s))
                           QMetaObject::invokeMethod(o, "pickDate", Q_RETURN_ARG(QVariant, ok),
                                                     Q_ARG(QVariant, Qupil::Clock::today().addDays(-21).toString(Qt::ISODate)));
                   })
                << act(u"and try the end day"_s, [sheetNamed] {
                       QVariant ok;
                       if (QObject *o = sheetNamed(u"note"_s))
                           QMetaObject::invokeMethod(o, "pickDate", Q_RETURN_ARG(QVariant, ok),
                                                     Q_ARG(QVariant, Qupil::Clock::today().toString(Qt::ISODate)));
                   })
                << check(u"the end day is refused, three weeks ago stays"_s, [sheetNamed] {
                       QObject *o = sheetNamed(u"note"_s);
                       return o && o->property("date").toString() == Qupil::Clock::today().addDays(-21).toString(Qt::ISODate);
                   })
                << wait(6000)   // the message about the end day goes away (it lies over the buttons)
                << act(u"and a day before the lesson began"_s, [this, flowMembership, sheetNamed] {
                       const QDate start = QDate::fromString(m_data->get(u"membership"_s, *flowMembership).value(u"start_date"_s).toString(),
                                                             Qt::ISODate);
                       QVariant ok;
                       if (QObject *o = sheetNamed(u"note"_s))
                           QMetaObject::invokeMethod(o, "pickDate", Q_RETURN_ARG(QVariant, ok),
                                                     Q_ARG(QVariant, start.addDays(-7).toString(Qt::ISODate)));
                   })
                << check(u"before the start is refused too (review round 4)"_s, [sheetNamed] {
                       QObject *o = sheetNamed(u"note"_s);
                       return o && o->property("date").toString() == Qupil::Clock::today().addDays(-21).toString(Qt::ISODate);
                   })
                << see(u"^Der Unterricht hat an diesem Tag noch nicht begonnen"_s)
                << wait(6000)
                << see(u"^(Stunde abschließen|Abschließen)$"_s)   // never saved: it can be closed
                << tap(u"edit:^Notiz$"_s) << type(u"UI-Nachgetragen"_s)
                << tap(u"^(Stunde abschließen|Abschließen)$"_s, u"close the lesson entered afterwards"_s)
                << gone(u"^(Stunde abschließen|Abschließen)$"_s)
                << check(u"the lesson three weeks ago is closed, with its note"_s, [this, flowMembership] {
                       const QVariantMap l = m_data->practiceLesson(*flowMembership, Qupil::Clock::today().addDays(-21).toString(Qt::ISODate));
                       const QString note = l.value(u"note_id"_s).toString();
                       return l.value(u"closed"_s).toBool() && m_data->get(u"note"_s, note).value(u"content"_s).toString() == u"UI-Nachgetragen"_s;
                   })
                << act(u"the lesson goes on again"_s, [this, flowMembership] {
                       m_app->store()->update(u"membership"_s, *flowMembership, { { u"end_date"_s, QString() } });
                   })
                << see(u"^Neue Aufgabe$"_s)
                // Two devices closed the newest lesson differently: a running lesson chooses the
                // version; on the ended card the conflict is shown, but no version can be chosen
                // (decision A, review round 4)
                << act(u"a second version of the newest lesson"_s, [this, flowMembership, conflictClosing] {
                       const QString newest = m_data->practiceLessons(*flowMembership).value(0).toMap().value(u"id"_s).toString();
                       const QVariantMap c = m_app->store()->get(u"lesson_close"_s, newest);
                       *conflictClosing = m_app->store()->create(u"lesson_close"_s,
                           { { u"entry_id"_s, c.value(u"entry_id"_s) }, { u"card_id"_s, c.value(u"card_id"_s) },
                             { u"student_id"_s, c.value(u"student_id"_s) }, { u"predecessor"_s, c.value(u"predecessor"_s) },
                             { u"kind"_s, 0 }, { u"public_state"_s, u"{}"_s }, { u"internal_state"_s, u"{}"_s },
                             { u"new_round"_s, 0 }, { u"closed_at"_s, c.value(u"closed_at"_s) } });
                   })
                << act(u"the page reads the card again"_s, [this, flowMembership] {
                       for (QObject *o : m_window->findChildren<QObject *>())
                           if (o->property("currentMembership").isValid() && o->property("studentId").isValid()) {
                               o->setProperty("membershipId", QString());
                               o->setProperty("membershipId", *flowMembership);
                           }
                   })
                << see(u"^Auswählen$"_s)
                // Without a mouse: a version takes the focus with Tab, Space chooses it, and only
                // then the button to use it is on (review round 9: the versions were plain cards)
                << tap(u"^Auswählen$"_s, u"open the conflict"_s) << see(u"^Fassung 1 · "_s)
                << check(u"a version takes the keyboard focus"_s, [this] {
                       Node version;
                       if (!find(u"^Fassung 1 · "_s, &version) || !version.item || !version.item->activeFocusOnTab())
                           return false;
                       version.item->forceActiveFocus(Qt::TabFocusReason);
                       return version.item->hasActiveFocus();
                   })
                << check(u"nothing chosen yet"_s, [this] {
                       Node take;
                       return find(u"^Diese Fassung verwenden$"_s, &take) && take.item && !take.item->isEnabled();
                   })
                << key(Qt::Key_Space, u"Space chooses the version"_s)
                << snap(u"practice-conflict-keyboard"_s)
                << check(u"the chosen version can be used"_s, [this] {
                       Node take;
                       return find(u"^Diese Fassung verwenden$"_s, &take) && take.item && take.item->isEnabled();
                   })
                << key(Qt::Key_Tab, u"Tab goes to the second version"_s)
                << check(u"the second version has the focus"_s, [this] {
                       Node version;
                       return find(u"^Fassung 2 · "_s, &version) && version.item && version.item->hasActiveFocus();
                   })
                << key(Qt::Key_Return, u"Enter chooses it"_s)
                << check(u"Enter chose the second version"_s, [this] {
                       Node first, second;
                       return find(u"^Fassung 1 · "_s, &first) && find(u"^Fassung 2 · "_s, &second) && first.item && second.item
                              && second.item->property("chosen").toBool() && !first.item->property("chosen").toBool();
                   })
                << snap(u"practice-conflict-focus"_s)
                << key(Qt::Key_Escape, u"close without choosing"_s) << gone(u"^Diese Fassung verwenden$"_s)
                << act(u"the lesson ends today again"_s, [this, flowMembership] {
                       m_app->store()->update(u"membership"_s, *flowMembership, { { u"end_date"_s, m_data->today() } });
                       for (QObject *o : m_window->findChildren<QObject *>())
                           if (o->property("currentMembership").isValid() && o->property("studentId").isValid()) {
                               o->setProperty("membershipId", QString());
                               o->setProperty("membershipId", *flowMembership);
                           }
                   })
                << see(u"^Dieser Unterricht ist beendet"_s)
                << see(u"^Zwei Geräte haben diese Stunde unterschiedlich abgeschlossen"_s) << gone(u"^Auswählen$"_s)
                << act(u"on again, the version of this device is chosen"_s, [this, flowMembership, conflictClosing] {
                       m_app->store()->update(u"membership"_s, *flowMembership, { { u"end_date"_s, QString() } });
                       const QVariantMap c = m_app->store()->get(u"lesson_close"_s, *conflictClosing);
                       const QString student = c.value(u"student_id"_s).toString();
                       for (const QVariant &v : m_data->practiceConflict(*flowMembership))
                           if (v.toMap().value(u"id"_s).toString() != *conflictClosing)
                               m_data->choosePracticeVersion(student, *flowMembership, v.toMap().value(u"id"_s).toString());
                       for (QObject *o : m_window->findChildren<QObject *>())
                           if (o->property("currentMembership").isValid() && o->property("studentId").isValid()) {
                               o->setProperty("membershipId", QString());
                               o->setProperty("membershipId", *flowMembership);
                           }
                   })
                << see(u"^Neue Aufgabe$"_s) << gone(u"^Zwei Geräte haben diese Stunde unterschiedlich abgeschlossen"_s)
                // The student's feedback bars by keyboard (review round 10, W1): invented answer
                << act(u"an invented answer of the student to UI-Gigue"_s, [this, flowMembership, taskNamed] {
                       const QString student = m_data->get(u"membership"_s, *flowMembership).value(u"student_id"_s).toString();
                       const QList<QVariantMap> rounds = m_app->store()->select(u"lesson_close"_s, u"student_id = ? AND new_round = 1"_s,
                                                                               { student }, u"closed_at DESC"_s);
                       // To the round that runs, the one the card shows (OP-12); the last closing
                       // made here was for an earlier lesson
                       const QString since = m_data->practiceCardInfo(*flowMembership).value(u"since"_s).toString();
                       const auto running = std::find_if(rounds.begin(), rounds.end(), [&](const QVariantMap &r) {
                           return m_data->get(u"lesson_entry"_s, r.value(u"entry_id"_s).toString()).value(u"date"_s).toString() == since;
                       });
                       if (running != rounds.end())
                           m_app->store()->create(u"task_feedback"_s, { { u"task_id"_s, taskNamed(u"UI-Gigue"_s).value(u"id"_s) },
                                                                        { u"student_id"_s, student },
                                                                        { u"round"_s, running->value(u"id"_s) },
                                                                        { u"practised"_s, 3 }, { u"works"_s, 3 }, { u"done"_s, 0 },
                                                                        { u"at"_s, QDateTime::currentMSecsSinceEpoch() } });
                       for (QObject *o : m_window->findChildren<QObject *>())
                           if (o->property("currentMembership").isValid() && o->property("studentId").isValid()) {
                               o->setProperty("membershipId", QString());
                               o->setProperty("membershipId", *flowMembership);
                           }
                   })
                << see(u"^geübt: .*, klappt: "_s)
                // A real Shift+Tab from the task's arrow, the next button after the bars
                << act(u"the keyboard starts at UI-Gigue's arrow"_s, [this] {
                       Node arrow;
                       if (find(u"^Aufklappen: UI-Gigue$"_s, &arrow) && arrow.item)
                           arrow.item->forceActiveFocus(Qt::TabFocusReason);
                   })
                << key(Qt::Key_Backtab, u"Shift+Tab goes back to the feedback bars"_s)
                << check(u"the feedback bars take the keyboard focus"_s, [this] {
                       // (the history shows the same answer with bars of its own)
                       const QQuickItem *bars = m_window->activeFocusItem();
                       return bars && bars->property("practisedFill").toInt() == 3 && !bars->property("words").toBool();
                   })
                << key(Qt::Key_Space, u"Space shows the words"_s)
                << check(u"the words are shown"_s, [this] {
                       const QQuickItem *bars = m_window->activeFocusItem();
                       return bars && bars->property("practisedFill").toInt() == 3 && bars->property("words").toBool();
                   });

        // Review round 11 (B1): Qupil leaves test mode (on a phone: in the background) while a
        // lesson window is open. The window closes without saving; nothing reaches the real data,
        // not even a draft
        auto realNotes = std::make_shared<int>(-1);
        auto realDraft = std::make_shared<QString>();
        Case &leave = add(u"practice-testmode-leave"_s,
                          u"test mode, phase 3: leaving test mode closes an open lesson window, the real data stays as it was"_s);
        leave.steps << act(u"the real data before (invented)"_s, [this, realNotes, realDraft] {
                           if (m_app->testMode())
                               m_app->setTestMode(false);
                           *realNotes = m_app->store()->select(u"note"_s, u"1 = 1"_s, {}, u"id"_s).size();
                           // A draft of the real data (invented, of no student): it must stay
                           *realDraft = m_app->keptDraft(u"note"_s);
                           m_app->keepDraft(u"note"_s, u"{\"membershipId\":\"ui-keiner\",\"content\":\"UI-Entwurf echt\"}"_s);
                       })
                    << act(u"test mode on"_s, [this] { if (!m_app->testMode()) m_app->setTestMode(true); })
                    << check(u"test mode ready"_s, [this] { return m_app->testMode() && !m_app->busy(); }, 30000)
                    << act(u"today's lesson of Lena is new"_s, [this, sampleMembership] {
                           QString membership;
                           if (!sampleMembership(u"Lena Muster"_s, &membership))
                               return;
                           const QString today = m_data->practiceLesson(membership, m_data->today()).value(u"entry_id"_s).toString();
                           if (!today.isEmpty())
                               m_app->store()->update(u"lesson_entry"_s, today, { { u"state"_s, 2 } });
                       })
                    // Lena's page opened from the today page (its own stack, pre-check before round 12)
                    << act(u"the today page"_s, [this] { QMetaObject::invokeMethod(m_window.data(), "selectPage", Q_ARG(QVariant, 0)); })
                    << tap(u"^Lena Muster$"_s, u"Lena's page from the today page"_s)
                    << tap(u"^Stunde$"_s, u"open the lesson window"_s) << see(u"^(Stunde abschließen|Abschließen)$"_s)
                    << tap(u"edit:^Notiz$"_s) << type(u"UI-Testnotiz vor dem Wechsel"_s)
                    // A reminder of the sample data waits, too (pre-check before round 12)
                    << act(u"the reminders of the sample data come up"_s, [] {
                           if (ReminderAlert *reminders = ReminderAlert::instance()) {
                               reminders->showAll();
                               reminders->showAll();   // two groups: the second must not come up later
                           }
                       })
                    << check(u"a reminder of the sample data waits"_s, [] {
                           return ReminderAlert::instance() && !ReminderAlert::instance()->pending().isEmpty();
                       })
                    << act(u"Qupil leaves test mode (as in the background)"_s, [this] { m_app->setTestMode(false); })
                    << check(u"normal mode again"_s, [this] { return !m_app->testMode() && !m_app->busy(); }, 10000)
                    << gone(u"^(Stunde abschließen|Abschließen)$"_s)
                    << check(u"the window is closed"_s, [this] {
                           for (QObject *o : m_window->findChildren<QObject *>())
                               if (o->property("withTasks").isValid() && o->property("visible").toBool())
                                   return false;
                           return true;
                       })
                    << check(u"nothing reached the real data"_s, [this, realNotes] {
                           const QList<QVariantMap> notes = m_app->store()->select(u"note"_s, u"1 = 1"_s, {}, u"id"_s);
                           for (const QVariantMap &n : notes)
                               if (n.value(u"content"_s).toString().contains(u"UI-Testnotiz"_s))
                                   return false;
                           return int(notes.size()) == *realNotes;
                       })
                    << check(u"the real draft is as it was"_s, [this] { return m_app->keptDraft(u"note"_s).contains(u"UI-Entwurf echt"_s); })
                    << check(u"no reminder of the sample data is left"_s, [] {
                           return ReminderAlert::instance() && ReminderAlert::instance()->pending().isEmpty();
                       })
                    << check(u"the student page of the sample data is gone"_s, [this] {
                           for (QObject *o : m_window->findChildren<QObject *>())
                               if (o->property("practiceOn").isValid() && o->property("visible").toBool()
                                   && !o->property("studentId").toString().isEmpty())
                                   return false;
                           return true;
                       })
                    << snap(u"practice-testmode-leave"_s)
                    << act(u"the draft from before back"_s, [this, realDraft] { m_app->keepDraft(u"note"_s, *realDraft); });

        // Review round 12: the windows "More" brings (sheet music, address import), a root
        // dialog, the toast's "Undo" and a file picked late: after leaving test mode none of
        // them is left, nothing reaches the real data
        auto realItems = std::make_shared<int>(-1);
        auto realStudents = std::make_shared<int>(-1);
        auto csvFile = std::make_shared<QString>();
        const auto visibleWith = [this](const char *property) {
            for (QObject *o : m_window->findChildren<QObject *>())
                if (o->property(property).isValid() && o->property("visible").toBool())
                    return o;
            return static_cast<QObject *>(nullptr);
        };
        const auto named = [this](const QString &name) { return m_window->findChild<QObject *>(name); };
        Case &more = add(u"practice-testmode-more"_s,
                         u"test mode: leaving it closes the windows of \"More\", dialogs and late picks, the real data stays as it was"_s);
        more.steps << act(u"the real data before (invented)"_s, [this, realItems, realStudents, csvFile] {
                          if (m_app->testMode())
                              m_app->setTestMode(false);
                          *realItems = int(m_app->store()->select(u"library_item"_s, u"1 = 1"_s, {}, u"id"_s).size());
                          *realStudents = int(m_app->store()->select(u"student"_s, u"1 = 1"_s, {}, u"id"_s).size());
                          *csvFile = QDir(m_folder).filePath(u"ui-erfunden.csv"_s);
                          QFile f(*csvFile);
                          if (f.open(QIODevice::WriteOnly))
                              f.write("Vorname;Nachname\nUi;Importiert\n");
                      })
                   << act(u"test mode on"_s, [this] { if (!m_app->testMode()) m_app->setTestMode(true); })
                   << check(u"test mode ready"_s, [this] { return m_app->testMode() && !m_app->busy(); }, 30000)
                   << act(u"More, sheet music"_s, [this, visibleWith] {
                          QMetaObject::invokeMethod(m_window.data(), "selectPage", Q_ARG(QVariant, 4));
                          for (QObject *o : m_window->findChildren<QObject *>())
                              if (o->property("readyPieces").isValid())
                                  QMetaObject::invokeMethod(o, "showSubPage", Q_ARG(QVariant, u"library"_s));
                      })
                   << tap(u"^Neue Noten$"_s, u"a new title"_s)
                   << act(u"the new title is filled in (invented)"_s, [visibleWith] {
                          if (QObject *editor = visibleWith("lendTo"))
                              QMetaObject::invokeMethod(editor, "set", Q_ARG(QVariant, u"title"_s), Q_ARG(QVariant, u"UI-Noten Testmodus"_s));
                      })
                   << act(u"an address import is ready"_s, [this, csvFile] {
                          for (QObject *o : m_window->findChildren<QObject *>())
                              if (o->property("mapping").isValid() && o->property("fields").isValid())
                                  QMetaObject::invokeMethod(o, "picked", Q_ARG(QVariant, QUrl::fromLocalFile(*csvFile)));
                      })
                   << check(u"the import window is open"_s, [visibleWith] { return visibleWith("mapping") != nullptr; })
                   << act(u"the reset question is open, the toast offers Undo"_s, [named] {
                          if (QObject *dialog = named(u"resetTestDataDialog"_s))
                              QMetaObject::invokeMethod(dialog, "open");
                          if (QObject *toast = named(u"toast"_s))
                              toast->setProperty("undo", true);
                      })
                   // What pick() notes before it opens the dialog (opening it is left out: Qt 6.4
                   // without a screen cannot show the file dialog and crashes on a second open)
                   << act(u"a file is asked for with the sample data"_s, [this, named] {
                          if (QObject *picker = named(u"csvPicker"_s))
                              QMetaObject::invokeMethod(picker, "noteAsked");
                      })
                   << act(u"Qupil leaves test mode (as in the background)"_s, [this] { m_app->setTestMode(false); })
                   << check(u"normal mode again"_s, [this] { return !m_app->testMode() && !m_app->busy(); }, 10000)
                   << check(u"the sheet music window is closed"_s, [visibleWith] { return visibleWith("lendTo") == nullptr; }, 3000)
                   << check(u"the import window is closed"_s, [visibleWith] { return visibleWith("mapping") == nullptr; }, 3000)
                   << check(u"the reset question is closed"_s, [named] {
                          QObject *dialog = named(u"resetTestDataDialog"_s);
                          return dialog && !dialog->property("visible").toBool();
                      }, 3000)
                   << check(u"the toast offers no Undo of the old data"_s, [named] {
                          QObject *toast = named(u"toast"_s);
                          return toast && toast->property("undo").isNull();
                      })
                   << check(u"More is back on its first level"_s, [this] {
                          for (QObject *o : m_window->findChildren<QObject *>())
                              if (o->property("readyPieces").isValid())
                                  return o->property("depth").toInt() <= 1;
                          return false;
                      }, 3000)
                   << act(u"a file picked before arrives late"_s, [named, csvFile] {
                          if (QObject *picker = named(u"csvPicker"_s)) {
                              picker->setProperty("selectedFile", QUrl::fromLocalFile(*csvFile));
                              QMetaObject::invokeMethod(picker, "accepted");
                          }
                      })
                   << check(u"the late file opens nothing"_s, [visibleWith] { return visibleWith("mapping") == nullptr; }, 2000)
                   // Opened again with the new data, a file comes through (pre-check before round 13)
                   << act(u"the picker opened again, a file chosen"_s, [this, named, csvFile] {
                          if (QObject *picker = named(u"csvPicker"_s)) {
                              QMetaObject::invokeMethod(picker, "noteAsked");   // what pick() does first
                              picker->setProperty("selectedFile", QUrl::fromLocalFile(*csvFile));
                              QMetaObject::invokeMethod(picker, "accepted");
                          }
                      })
                   << check(u"a file picked after opening again opens the import"_s, [visibleWith] { return visibleWith("mapping") != nullptr; }, 3000)
                   << act(u"the import window closed again"_s, [visibleWith] {
                          if (QObject *sheet = visibleWith("mapping"))
                              QMetaObject::invokeMethod(sheet, "close");
                      })
                   << check(u"the import window is gone"_s, [visibleWith] { return visibleWith("mapping") == nullptr; }, 3000)
                   << check(u"nothing reached the real data"_s, [this, realItems, realStudents] {
                          for (const QVariantMap &i : m_app->store()->select(u"library_item"_s, u"1 = 1"_s, {}, u"id"_s))
                              if (i.value(u"title"_s).toString().contains(u"UI-Noten"_s))
                                  return false;
                          return int(m_app->store()->select(u"library_item"_s, u"1 = 1"_s, {}, u"id"_s).size()) == *realItems
                                 && int(m_app->store()->select(u"student"_s, u"1 = 1"_s, {}, u"id"_s).size()) == *realStudents;
                      })
                   << snap(u"practice-testmode-more"_s);

        // The days the student practised (phase 4): on the task card, and the teacher's switch for
        // them on the coupling page
        auto dayMembership = std::make_shared<QString>();
        auto dayCoupling = std::make_shared<QString>();
        const auto daysAgo = [](int days) { return Qupil::Clock::today().addDays(-days).toString(Qt::ISODate); };
        Case &d = add(u"practice-student-days"_s, u"test mode: the student's practice days on the card, the switch on the coupling page"_s);
        d.steps << act(u"test mode on"_s, [this] { if (!m_app->testMode()) m_app->setTestMode(true); })
                << check(u"test mode ready"_s, [this] { return m_app->testMode() && !m_app->busy(); }, 30000)
                << act(u"an invented, coupled student with a lesson four days ago and answers since"_s, [this, dayMembership, dayCoupling, daysAgo] {
                       Qupil::Store *store = m_app->store();
                       const QString student = store->create(u"student"_s, { { u"forename"_s, u"UI-Nele"_s }, { u"surname"_s, u"Übetest"_s } });
                       const QString lesson = store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, Qupil::Clock::today().addDays(-4).dayOfWeek() - 1 },
                                                                           { u"start_time"_s, u"15:00"_s }, { u"end_time"_s, u"15:45"_s }, { u"active"_s, 1 } });
                       *dayMembership = store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, student }, { u"start_date"_s, daysAgo(60) } });
                       const QString task = m_data->savePracticeTask(student, *dayMembership, {}, u"UI-Menuett"_s, {});
                       m_data->savePracticeLesson(student, *dayMembership, daysAgo(4), QVariantMap { { u"tasks"_s, QVariantList() } }, {}, true);
                       *dayCoupling = store->create(u"coupling"_s, {
                           { u"student_id"_s, student }, { u"server"_s, u"https://cloud.example.org"_s },
                           { u"folder"_s, u"Qupil Übeheft/uitest-days"_s }, { u"token"_s, u"UiTestDaysToken"_s },
                           { u"password"_s, u"Qp-7UiTestPassword"_s }, { u"key"_s, QString::fromLatin1(QByteArray(32, '\x07').toBase64()) },
                           { u"created"_s, daysAgo(60) } });
                       const QVariantMap yes { { u"on"_s, true }, { u"at"_s, 1000.0 } };
                       const QJsonArray cards = m_data->practiceBooklet(student).value(u"cards"_s).toArray();
                       m_data->applyAnswers(student, { QVariantMap { { u"task"_s, task }, { u"round"_s, cards.at(0).toObject().value(u"round"_s).toString() },
                                                                     { u"practised"_s, 4 }, { u"works"_s, 2 }, { u"at"_s, double(QDateTime::currentMSecsSinceEpoch()) } } },
                                            { { daysAgo(3), yes }, { daysAgo(1), yes } });
                   })
                << openStudent(u"UI-Nele Übetest"_s)
                << see(u"^An 2 Tagen geübt, .* · seit der Stunde am "_s)
                << see(u"^geübt: gar nicht, klappt: geht so$"_s)
                << snap(u"practice-student-days"_s)
                << tap(u"^Weitere Aktionen$"_s) << tap(u"menuitem:^Qupil Üben"_s)
                << see(u"^Übetage zeigen$"_s) << snap(u"practice-days-switch"_s)
                << tap(u"^Übetage zeigen$"_s, u"the teacher switches them off"_s)
                << check(u"switched off"_s, [this, dayCoupling] {
                       return m_app->store()->get(u"coupling"_s, *dayCoupling).value(u"allow_days"_s).toInt() == 0;
                   })
                << tap(u"^Schließen$"_s) << gone(u"^Übetage zeigen$"_s)
                << gone(u"^An 2 Tagen geübt"_s) << see(u"^geübt: gar nicht, klappt: geht so$"_s);

        // "Nur für mich" for a whole note (D-35, test mode): never in a message
        Case &n = add(u"practice-private-note"_s, u"test mode: a note 'Nur für mich' is kept from sharing"_s);
        n.steps << act(u"test mode on"_s, [this] { if (!m_app->testMode()) m_app->setTestMode(true); })
                << check(u"test mode ready"_s, [this] { return m_app->testMode() && !m_app->busy(); }, 30000)
                << act(u"Lena's lesson"_s, [sampleMembership, flowMembership] { sampleMembership(u"Lena Muster"_s, flowMembership.get()); })
                << act(u"a task on the card (stays when the card is switched off)"_s, [this, flowMembership] {
                       const QString student = m_app->store()->get(u"membership"_s, *flowMembership).value(u"student_id"_s).toString();
                       if (m_data->practiceTasks(*flowMembership).isEmpty())
                           m_data->savePracticeTask(student, *flowMembership, {}, u"UI-Leerhinweis"_s, {});
                   })
                << openStudent(u"Lena Muster"_s)
                // "Aufgaben verwenden" off in the lesson's editor (Bild 8): the plain note window (3A)
                << tap(u"^Unterricht wählen$"_s, u"open the lesson menu"_s) << tap(u"menuitem:^Unterricht bearbeiten$"_s)
                << see(u"^Aufgaben verwenden$"_s) << tap(u"^Aufgaben verwenden$"_s, u"tasks off for this lesson"_s)
                << snap(u"practice-card-setting"_s)
                << tap(u"^Speichern$"_s) << gone(u"^Aufgaben verwenden$"_s)
                << check(u"the card's tasks are off"_s, [this, flowMembership] {
                       return m_data->practiceCardInfo(*flowMembership).value(u"enabled"_s).toBool() == false;
                   })
                // Off: no task card, no history (D-36, review round 2)
                << gone(u"^Neue Aufgabe$"_s) << gone(u"^UI-Gigue, neu$"_s)
                // Nothing left to show on the page (no notes, tasks and history hidden): the usual
                // hint for an empty page, not a blank one (review round 9)
                << act(u"no notes and plans left (invented data)"_s, [this, flowMembership] {
                       for (const QVariant &v : m_data->notes(*flowMembership))
                           m_data->deleteNote(v.toMap().value(u"id"_s).toString(), false);
                       for (const QVariant &v : m_data->plans(*flowMembership))
                           m_data->deletePlan(v.toMap().value(u"id"_s).toString(), false);
                       for (QObject *o : m_window->findChildren<QObject *>())
                           if (o->property("currentMembership").isValid() && o->property("studentId").isValid()) {
                               o->setProperty("membershipId", QString());
                               o->setProperty("membershipId", *flowMembership);
                           }
                   })
                << check(u"the page without notes says so"_s, [this, flowMembership] {
                       if (!m_data->notes(*flowMembership).isEmpty() || m_data->practiceTasks(*flowMembership).isEmpty())
                           return false;   // the case must have tasks and no notes here
                       // The hint is plain text (no accessible role): looked for among the items
                       QList<QQuickItem *> todo { m_window->contentItem() };
                       while (!todo.isEmpty()) {
                           QQuickItem *it = todo.takeLast();
                           if (!it->isVisible())
                               continue;
                           if (it->property("text").toString() == u"Noch keine Notizen."_s && it->width() > 0)
                               return true;
                           todo << it->childItems();
                       }
                       return false;
                   })
                << tap(u"^Notiz$"_s, u"open the note window"_s) << see(u"^Nur für mich$"_s)
                << gone(u"^(Stunde abschließen|Abschließen)$"_s)
                << tap(u"edit:^Notiz$"_s) << type(u"UI-Gespräch mit der Mutter"_s)
                // The lock marks the word under the cursor as a range only for me
                << tap(u"^Stelle nur für mich$"_s, u"mark the last word as only for me"_s)
                << tap(u"^Nur für mich$"_s, u"the whole note only for me"_s)
                << snap(u"practice-private-note"_s)
                << tap(u"^Notiz speichern$"_s) << gone(u"^Nur für mich$"_s)
                << check(u"the note is only for me"_s, [this, flowMembership] {
                       for (const QVariant &v : m_data->notes(*flowMembership))
                           if (v.toMap().value(u"content"_s).toString() == u"UI-Gespräch mit der %%Mutter%%"_s)
                               return v.toMap().value(u"visibility"_s).toInt() == 1
                                      && !m_data->homeworkText(v.toMap().value(u"content"_s).toString(), m_data->today()).contains(u"Mutter"_s);
                       return false;
                   })
                // A note made from a plan keeps "Nur für mich" too (review round 2)
                << act(u"the note made from a plan"_s, [this, flowMembership, planId] {
                       *planId = m_data->savePlan(*flowMembership, {}, Qupil::Clock::today().addDays(-77).toString(Qt::ISODate),
                                                  u"UI-Planpunkt"_s, false, {});
                       QVariant sheet;
                       QMetaObject::invokeMethod(m_window, "sheet", Q_RETURN_ARG(QVariant, sheet), Q_ARG(QVariant, u"note"_s));
                       if (QObject *o = sheet.value<QObject *>())
                           QMetaObject::invokeMethod(o, "fromPlan", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *planId),
                                                     Q_ARG(QVariant, u"UI-Aus-der-Planung"_s), Q_ARG(QVariant, QString()), Q_ARG(QVariant, 0),
                                                     Q_ARG(QVariant, u"UI-Planpunkt"_s));
                   })
                << see(u"^Nur für mich$"_s) << tap(u"^Nur für mich$"_s, u"only for me"_s)
                << tap(u"^Notiz speichern$"_s) << gone(u"^Nur für mich$"_s)
                << check(u"the note from the plan is only for me"_s, [this, flowMembership] {
                       for (const QVariant &v : m_data->notes(*flowMembership))
                           if (v.toMap().value(u"content"_s).toString() == u"UI-Aus-der-Planung"_s)
                               return v.toMap().value(u"visibility"_s).toInt() == 1;
                       return false;
                   })
                << act(u"task management on again"_s, [this, flowMembership] { m_data->setPracticeTasksEnabled(*flowMembership, true); })
                // A group lesson with one student now is still a group: no "Nur für mich" (phase 7)
                << act(u"a group lesson with one student"_s, [this, groupStudent, groupLesson, groupMembership] {
                       *groupStudent = m_app->store()->create(u"student"_s, { { u"forename"_s, u"UI-Gruppenkind"_s }, { u"surname"_s, u"Allein"_s } });
                       *groupLesson = m_app->store()->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"weekday"_s, 3 }, { u"start_time"_s, u"17:00"_s },
                                                                            { u"end_time"_s, u"18:00"_s }, { u"active"_s, 1 } });
                       *groupMembership = m_app->store()->create(u"membership"_s, { { u"lesson_id"_s, *groupLesson }, { u"student_id"_s, *groupStudent },
                                                                 { u"start_date"_s, Qupil::Clock::today().addDays(-60).toString(Qt::ISODate) } });
                   })
                << backIfThere(u"^Schüler$"_s) << openStudent(u"UI-Gruppenkind Allein"_s)
                << tap(u"^Notiz$"_s, u"open the note window"_s) << see(u"^Notiz speichern$"_s)
                << gone(u"^Nur für mich$"_s) << gone(u"^Stelle nur für mich$"_s)
                << tap(u"^Abbrechen$"_s) << gone(u"^Notiz speichern$"_s)
                // "Neue Notiz daraus" of a note "Nur für mich" from when it was a single lesson:
                // the copy stays private, as a range (S4, review round 4)
                << act(u"copy an older note only for me"_s, [this, groupMembership, privateNote, sheetNamed] {
                       *privateNote = m_data->addNote(*groupMembership, Qupil::Clock::today().addDays(-14).toString(Qt::ISODate),
                                                      u"UI-Kopie-geheim"_s, false);
                       m_app->store()->update(u"note"_s, *privateNote, { { u"visibility"_s, 1 } });
                       if (QObject *o = sheetNamed(u"note"_s))
                           QMetaObject::invokeMethod(o, "copy", Q_ARG(QVariant, *groupMembership), Q_ARG(QVariant, *privateNote));
                   })
                << see(u"^Notiz speichern$"_s) << tap(u"^Notiz speichern$"_s) << gone(u"^Notiz speichern$"_s)
                << check(u"the copy is not public"_s, [this, groupMembership, privateNote] {
                       for (const QVariant &v : m_data->notes(*groupMembership)) {
                           const QVariantMap n = v.toMap();
                           if (n.value(u"id"_s).toString() != *privateNote && n.value(u"content"_s).toString().contains(u"UI-Kopie-geheim"_s))
                               return n.value(u"visibility"_s).toInt() == 1
                                      || !m_data->homeworkText(n.value(u"content"_s).toString(), m_data->today()).contains(u"UI-Kopie-geheim"_s);
                       }
                       return false;
                   })
                // "Stunde nachtragen" only where the lesson window has tasks: not on a group card
                // (phase 7, review round 5)
                << act(u"the group lesson ends today"_s, [this, groupMembership] {
                       m_app->store()->update(u"membership"_s, *groupMembership, { { u"end_date"_s, m_data->today() } });
                       for (QObject *o : m_window->findChildren<QObject *>())
                           if (o->property("currentMembership").isValid() && o->property("studentId").isValid()) {
                               o->setProperty("membershipId", QString());
                               o->setProperty("membershipId", *groupMembership);
                           }
                   })
                << see(u"^Dieser Unterricht ist beendet"_s)
                << check(u"no 'Stunde nachtragen' on the ended group card"_s, [this] {
                       return !find(u"^Eine Stunde vor dem Ende nachtragen$"_s, nullptr);
                   })
                << act(u"remove the group lesson again"_s, [this, groupStudent, groupLesson] {
                       m_data->deleteStudent(*groupStudent);
                       m_data->deleteLesson(*groupLesson);
                   })
                << backIfThere(u"^Schüler$"_s)
                // A single lesson that ended up with two students: no "Nur für mich" either (S4)
                << act(u"a single lesson with two students"_s, [this, groupStudent, otherStudent, groupLesson] {
                       *groupStudent = m_app->store()->create(u"student"_s, { { u"forename"_s, u"UI-Zweifach"_s }, { u"surname"_s, u"Eins"_s } });
                       *otherStudent = m_app->store()->create(u"student"_s, { { u"forename"_s, u"UI-Zweifach"_s }, { u"surname"_s, u"Zwei"_s } });
                       *groupLesson = m_app->store()->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 4 }, { u"start_time"_s, u"17:00"_s },
                                                                            { u"end_time"_s, u"17:45"_s }, { u"active"_s, 1 } });
                       for (const QString &st : { *groupStudent, *otherStudent })
                           m_app->store()->create(u"membership"_s, { { u"lesson_id"_s, *groupLesson }, { u"student_id"_s, st },
                                                                     { u"start_date"_s, Qupil::Clock::today().addDays(-60).toString(Qt::ISODate) } });
                   })
                << openStudent(u"UI-Zweifach Eins"_s)
                << tap(u"^(Notiz|Stunde)$"_s, u"open the note window"_s) << see(u"^(Notiz speichern|Speichern)$"_s)
                << gone(u"^Nur für mich$"_s) << gone(u"^Stelle nur für mich$"_s)
                << tap(u"^Abbrechen$"_s) << gone(u"^Abbrechen$"_s)
                << act(u"remove that lesson again"_s, [this, groupStudent, otherStudent, groupLesson] {
                       m_data->deleteStudent(*groupStudent);
                       m_data->deleteStudent(*otherStudent);
                       m_data->deleteLesson(*groupLesson);
                   })
                << backIfThere(u"^Schüler$"_s)
                << openStudent(u"Lena Muster"_s)
                // The old way for a plan's private block ("Bearbeiten" → task editor): a range
                // "Nur für mich" in test mode, also with its own "%%" (S4, review round 3)
                << act(u"the task editor from a plan with a private block"_s, [this, flowMembership, planId, sheetNamed] {
                       *planId = m_data->savePlan(*flowMembership, {}, Qupil::Clock::today().addDays(-84).toString(Qt::ISODate),
                                                  u"UI-Planpunkt-Alt"_s, false, {});
                       if (QObject *o = sheetNamed(u"tasks"_s))
                           QMetaObject::invokeMethod(o, "fromPlan", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *planId),
                                                     Q_ARG(QVariant, u"UI-Planpunkt-Alt"_s), Q_ARG(QVariant, u"UI-Privat %%halb"_s),
                                                     Q_ARG(QVariant, QString()), Q_ARG(QVariant, u"UI-Planpunkt-Alt"_s));
                   })
                << see(u"^Speichern$"_s) << tap(u"^Speichern$"_s) << gone(u"^Speichern$"_s)
                << check(u"the private block is private in the note"_s, [this, flowMembership] {
                       for (const QVariant &v : m_data->notes(*flowMembership)) {
                           const QString content = v.toMap().value(u"content"_s).toString();
                           if (content.contains(u"UI-Privat"_s))
                               return content.contains(u"halb"_s)
                                      && !m_data->homeworkText(content, m_data->today()).contains(u"UI-Privat"_s)
                                      && !m_data->homeworkText(content, m_data->today()).contains(u"halb"_s);
                       }
                       return false;
                   })
                // The old task editor from a plan that got a range "Nur für mich" elsewhere meanwhile:
                // its check before writing refuses – no task from the old text, the plan stays
                // private (S4, fresh check before round 7)
                << wait(6000)
                << act(u"the task editor from a plan marked private elsewhere meanwhile"_s, [this, flowMembership, planId, sheetNamed] {
                       *planId = m_data->savePlan(*flowMembership, {}, Qupil::Clock::today().addDays(-98).toString(Qt::ISODate),
                                                  u"UI-Aufgabe-alt"_s, false, {});
                       if (QObject *o = sheetNamed(u"tasks"_s))
                           QMetaObject::invokeMethod(o, "fromPlan", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *planId),
                                                     Q_ARG(QVariant, u"UI-Aufgabe-alt"_s), Q_ARG(QVariant, QString()),
                                                     Q_ARG(QVariant, QString()), Q_ARG(QVariant, u"UI-Aufgabe-alt"_s));
                       m_data->savePlan(*flowMembership, *planId, Qupil::Clock::today().addDays(-98).toString(Qt::ISODate),
                                        m_data->markedPrivate(u"UI-Aufgabe-alt"_s), false,
                                        m_data->get(u"plan"_s, *planId).value(u"content"_s).toString());
                   })
                << see(u"^Speichern$"_s) << tap(u"^Speichern$"_s) << gone(u"^Speichern$"_s)
                << check(u"no task from a plan marked private meanwhile"_s, [this, flowMembership, planId] {
                       const QString day = Qupil::Clock::today().addDays(-98).toString(Qt::ISODate);
                       const QString tasks = QString::fromUtf8(QJsonDocument::fromVariant(m_data->tasksOn(*flowMembership, day)).toJson());
                       const QString content = m_data->get(u"plan"_s, *planId).value(u"content"_s).toString();
                       return !tasks.contains(u"UI-Aufgabe-alt"_s) && content.contains(u"UI-Aufgabe-alt"_s)
                              && !m_data->homeworkText(content, m_data->today()).contains(u"UI-Aufgabe-alt"_s);
                   })
                << wait(10000)
                // A note "Nur für mich" planned on: the plan stays private (own review round 3)
                << act(u"plan from a note only for me"_s, [this, flowMembership, privateNote, sheetNamed] {
                       *privateNote = m_data->addNote(*flowMembership, Qupil::Clock::today().addDays(-91).toString(Qt::ISODate),
                                                      u"UI-Ganz-privat"_s, false);
                       m_data->setNoteVisibility(*flowMembership, *privateNote, true);
                       if (QObject *o = sheetNamed(u"planFinish"_s))
                           QMetaObject::invokeMethod(o, "startFromNote", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *privateNote));
                   })
                << see(u"^Planen$"_s)
                << act(u"take the note's block"_s, [sheetNamed] {
                       if (QObject *o = sheetNamed(u"planFinish"_s))
                           o->setProperty("checks", QVariantList { true });
                   })
                << tap(u"^Planen$"_s) << gone(u"^Planen$"_s)
                << check(u"the plan is private too"_s, [this, flowMembership] {
                       for (const QVariant &v : m_data->plans(*flowMembership)) {
                           const QString content = v.toMap().value(u"content"_s).toString();
                           if (content.contains(u"UI-Ganz-privat"_s))
                               return !m_data->homeworkText(content, m_data->today()).contains(u"UI-Ganz-privat"_s);
                       }
                       return false;
                   })
                // The same while another device deletes the note: the sheet knows it was private
                << act(u"plan from a note only for me, deleted elsewhere meanwhile"_s, [this, flowMembership, privateNote, sheetNamed] {
                       *privateNote = m_data->addNote(*flowMembership, Qupil::Clock::today().addDays(-98).toString(Qt::ISODate),
                                                      u"UI-Weg-privat"_s, false);
                       m_data->setNoteVisibility(*flowMembership, *privateNote, true);
                       if (QObject *o = sheetNamed(u"planFinish"_s)) {
                           QMetaObject::invokeMethod(o, "startFromNote", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *privateNote));
                           o->setProperty("checks", QVariantList { true });
                       }
                       m_app->store()->remove(u"note"_s, *privateNote);
                   })
                << wait(6000)   // the message of the plan before goes away (it lies over the button)
                << see(u"^Planen$"_s) << tap(u"^Planen$"_s) << gone(u"^Planen$"_s)
                << check(u"the plan is private although its note is gone"_s, [this, flowMembership] {
                       for (const QVariant &v : m_data->plans(*flowMembership)) {
                           const QString content = v.toMap().value(u"content"_s).toString();
                           if (content.contains(u"UI-Weg-privat"_s))
                               return !m_data->homeworkText(content, m_data->today()).contains(u"UI-Weg-privat"_s);
                       }
                       return false;
                   })
                // Opened public, made private and deleted elsewhere meanwhile: nothing public (round 5)
                << act(u"plan from a public note, made private and deleted elsewhere meanwhile"_s, [this, flowMembership, privateNote, sheetNamed] {
                       *privateNote = m_data->addNote(*flowMembership, Qupil::Clock::today().addDays(-105).toString(Qt::ISODate),
                                                      u"UI-Erst-oeffentlich"_s, false);
                       if (QObject *o = sheetNamed(u"planFinish"_s)) {
                           QMetaObject::invokeMethod(o, "startFromNote", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *privateNote));
                           o->setProperty("checks", QVariantList { true });
                       }
                       m_data->setNoteVisibility(*flowMembership, *privateNote, true);
                       m_app->store()->remove(u"note"_s, *privateNote);
                   })
                << wait(6000)   // the message of the plan before goes away
                << see(u"^Planen$"_s) << tap(u"^Planen$"_s) << gone(u"^Planen$"_s)
                << check(u"the plan from a note gone meanwhile is not public"_s, [this, flowMembership] {
                       for (const QVariant &v : m_data->plans(*flowMembership)) {
                           const QString content = v.toMap().value(u"content"_s).toString();
                           if (content.contains(u"UI-Erst-oeffentlich"_s))
                               return !m_data->homeworkText(content, m_data->today()).contains(u"UI-Erst-oeffentlich"_s);
                       }
                       return true;   // not planned at all is fine too
                   })
                // That plan, finished as a note (not coupled): its private blocks go into the note
                // as private ranges, nothing is lost (round 5)
                << wait(6000)
                << act(u"finish the private plan"_s, [this, flowMembership, sheetNamed] {
                       for (const QVariant &v : m_data->plans(*flowMembership))
                           if (v.toMap().value(u"content"_s).toString().contains(u"UI-Ganz-privat"_s))
                               if (QObject *o = sheetNamed(u"planFinish"_s))
                                   QMetaObject::invokeMethod(o, "start", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, v.toMap().value(u"id"_s)));
                   })
                << see(u"^Als Notiz speichern$"_s) << tap(u"^Als Notiz speichern$"_s) << gone(u"^Als Notiz speichern$"_s)
                << check(u"the private blocks are in the note, private, and the plan is done"_s, [this, flowMembership] {
                       for (const QVariant &v : m_data->plans(*flowMembership))
                           if (v.toMap().value(u"content"_s).toString().contains(u"UI-Ganz-privat"_s))
                               return false;
                       for (const QVariant &v : m_data->notes(*flowMembership)) {
                           const QString content = v.toMap().value(u"content"_s).toString();
                           if (content.contains(u"UI-Ganz-privat"_s) && content.contains(u"UI-Weg-privat"_s))
                               return v.toMap().value(u"visibility"_s).toInt() == 1
                                      || (!m_data->homeworkText(content, m_data->today()).contains(u"UI-Ganz-privat"_s)
                                          && !m_data->homeworkText(content, m_data->today()).contains(u"UI-Weg-privat"_s));
                       }
                       return false;
                   })
                // A note window opened on a public note; meanwhile the note was made private
                // elsewhere: saving only the text keeps it private (round 5)
                << wait(6000)
                << act(u"edit a public note, made private elsewhere meanwhile"_s, [this, flowMembership, privateNote, sheetNamed] {
                       *privateNote = m_data->addNote(*flowMembership, Qupil::Clock::today().addDays(-112).toString(Qt::ISODate),
                                                      u"UI-Altes-Fenster"_s, false);
                       if (QObject *o = sheetNamed(u"note"_s))
                           QMetaObject::invokeMethod(o, "edit", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *privateNote));
                       m_data->setNoteVisibility(*flowMembership, *privateNote, true);
                   })
                << see(u"^Notiz speichern$"_s) << tap(u"edit:^Notiz$"_s) << type(u" ergänzt"_s)
                << tap(u"^Notiz speichern$"_s) << gone(u"^Notiz speichern$"_s)
                << check(u"the note stays only for me"_s, [this, privateNote] {
                       const QVariantMap n = m_data->get(u"note"_s, *privateNote);
                       return n.value(u"content"_s).toString().contains(u"ergänzt"_s) && n.value(u"visibility"_s).toInt() == 1;
                   })
                // The note menu opened on a public note; meanwhile it became private: "Als
                // Nachricht teilen" sends nothing (round 5)
                // An old note window and a sentence marked "Nur für mich" elsewhere meanwhile: the
                // old text is refused, the range stays (round 6)
                << wait(6000)
                << act(u"edit a note, a sentence marked private elsewhere meanwhile"_s, [this, flowMembership, privateNote, sheetNamed] {
                       *privateNote = m_data->addNote(*flowMembership, Qupil::Clock::today().addDays(-126).toString(Qt::ISODate),
                                                      u"UI-Bereich-alt"_s, false);
                       if (QObject *o = sheetNamed(u"note"_s))
                           QMetaObject::invokeMethod(o, "edit", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *privateNote));
                       m_data->updateNote(*privateNote, Qupil::Clock::today().addDays(-126).toString(Qt::ISODate),
                                          m_data->markedPrivate(u"UI-Bereich-alt"_s), false, m_data->get(u"note"_s, *privateNote).value(u"content"_s).toString(), false);
                   })
                << see(u"^Notiz speichern$"_s) << tap(u"edit:^Notiz$"_s) << type(u" neu"_s)
                << tap(u"^Notiz speichern$"_s) << gone(u"^Notiz speichern$"_s)
                << check(u"the range marked elsewhere stays private"_s, [this, privateNote] {
                       const QString content = m_data->get(u"note"_s, *privateNote).value(u"content"_s).toString();
                       return content.contains(u"UI-Bereich-alt"_s)
                              && !m_data->homeworkText(content, m_data->today()).contains(u"UI-Bereich-alt"_s);
                   })
                << wait(10000)   // the (long) message that it was changed elsewhere goes away
                // An old note window; elsewhere a sentence was added and the whole note switched
                // "Nur für mich": the old text is refused, the sentence stays (S1, review round 7)
                << act(u"edit a note, switched private with a new sentence elsewhere meanwhile"_s, [this, flowMembership, privateNote, sheetNamed] {
                       *privateNote = m_data->addNote(*flowMembership, Qupil::Clock::today().addDays(-175).toString(Qt::ISODate),
                                                      u"UI-Schalter-alt"_s, false);
                       if (QObject *o = sheetNamed(u"note"_s))
                           QMetaObject::invokeMethod(o, "edit", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *privateNote));
                       m_data->updateNote(*privateNote, Qupil::Clock::today().addDays(-175).toString(Qt::ISODate),
                                          u"UI-Schalter-alt. UI-Schalter-Satz"_s, false,
                                          m_data->get(u"note"_s, *privateNote).value(u"content"_s).toString(), false);
                       m_data->setNoteVisibility(*flowMembership, *privateNote, true);
                   })
                << see(u"^Notiz speichern$"_s) << tap(u"edit:^Notiz$"_s) << type(u" neu"_s)
                << tap(u"^Notiz speichern$"_s) << gone(u"^Notiz speichern$"_s)
                << check(u"the switched note keeps its text"_s, [this, privateNote] {
                       const QVariantMap n = m_data->get(u"note"_s, *privateNote);
                       return n.value(u"content"_s).toString().contains(u"UI-Schalter-Satz"_s) && n.value(u"visibility"_s).toInt() == 1;
                   })
                << wait(10000)
                // "Planen" from a note that got a range "Nur für mich" elsewhere meanwhile
                << act(u"plan from a note, a range added elsewhere meanwhile"_s, [this, flowMembership, privateNote, sheetNamed] {
                       *privateNote = m_data->addNote(*flowMembership, Qupil::Clock::today().addDays(-133).toString(Qt::ISODate),
                                                      u"UI-Stelle-neu"_s, false);
                       if (QObject *o = sheetNamed(u"planFinish"_s)) {
                           QMetaObject::invokeMethod(o, "startFromNote", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *privateNote));
                           o->setProperty("checks", QVariantList { true });
                       }
                       m_data->updateNote(*privateNote, Qupil::Clock::today().addDays(-133).toString(Qt::ISODate),
                                          m_data->markedPrivate(u"UI-Stelle-neu"_s), false, m_data->get(u"note"_s, *privateNote).value(u"content"_s).toString(), false);
                   })
                << see(u"^Planen$"_s) << tap(u"^Planen$"_s) << gone(u"^Planen$"_s)
                << check(u"the plan from a note with a new range is not public"_s, [this, flowMembership] {
                       for (const QVariant &v : m_data->plans(*flowMembership)) {
                           const QString content = v.toMap().value(u"content"_s).toString();
                           if (content.contains(u"UI-Stelle-neu"_s))
                               return !m_data->homeworkText(content, m_data->today()).contains(u"UI-Stelle-neu"_s);
                       }
                       return false;   // the plan must be there, private
                   })
                // "Vor dem Speichern noch bearbeiten" from a plan that got a private block elsewhere
                // meanwhile: the note editor compares with what the sheet loaded, not with the plan
                // now – refused, the private block stays in the plan (S1/S4, round 6)
                << wait(6000)
                << act(u"finish a plan, a private block added elsewhere meanwhile, edit first"_s, [this, flowMembership, planId, sheetNamed] {
                       *planId = m_data->savePlan(*flowMembership, {}, Qupil::Clock::today().addDays(-147).toString(Qt::ISODate),
                                                  u"UI-Bearbeiten-offen"_s, false, {});
                       if (QObject *o = sheetNamed(u"planFinish"_s))
                           QMetaObject::invokeMethod(o, "start", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *planId));
                       m_data->savePlan(*flowMembership, *planId, Qupil::Clock::today().addDays(-147).toString(Qt::ISODate),
                                        u"UI-Bearbeiten-offen\n\n"_s + m_data->markedPrivate(u"UI-Bearbeiten-geheim"_s), false, m_data->get(u"plan"_s, *planId).value(u"content"_s).toString());
                   })
                << see(u"^Vor dem Speichern noch bearbeiten$"_s) << tap(u"^Vor dem Speichern noch bearbeiten$"_s)
                << see(u"^Notiz speichern$"_s) << tap(u"^Notiz speichern$"_s) << gone(u"^Notiz speichern$"_s)
                << check(u"the private block added meanwhile is still in the plan"_s, [this, flowMembership, planId] {
                       const QString content = m_data->get(u"plan"_s, *planId).value(u"content"_s).toString();
                       return content.contains(u"UI-Bearbeiten-geheim"_s)
                              && !m_data->homeworkText(content, m_data->today()).contains(u"UI-Bearbeiten-geheim"_s);
                   })
                << wait(10000)
                // The plan window of "Vorbereiten" loaded a plan; meanwhile it was marked "Nur für
                // mich" elsewhere: the old text is refused at the gate, the plan stays private, and
                // nothing else of the window is saved (S4, review round 6, B1)
                << act(u"edit a plan, marked private elsewhere meanwhile"_s, [this, flowMembership, planId, sheetNamed] {
                       *planId = m_data->savePlan(*flowMembership, {}, Qupil::Clock::today().addDays(-154).toString(Qt::ISODate),
                                                  u"UI-Plan-alt"_s, false, {});
                       if (QObject *o = sheetNamed(u"note"_s))
                           QMetaObject::invokeMethod(o, "editPlan", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *planId), Q_ARG(QVariant, QVariant()));
                       m_data->savePlan(*flowMembership, *planId, Qupil::Clock::today().addDays(-154).toString(Qt::ISODate),
                                        m_data->markedPrivate(u"UI-Plan-alt"_s), false,
                                        m_data->get(u"plan"_s, *planId).value(u"content"_s).toString());
                   })
                << see(u"^Planung speichern$"_s) << tap(u"edit:^Notiz$"_s) << type(u" neu"_s)
                << tap(u"^Planung speichern$"_s) << gone(u"^Planung speichern$"_s)
                << check(u"the plan marked elsewhere stays private"_s, [this, planId] {
                       const QString content = m_data->get(u"plan"_s, *planId).value(u"content"_s).toString();
                       return content.contains(u"UI-Plan-alt"_s) && !content.contains(u"UI-Plan-alt neu"_s)
                              && !m_data->homeworkText(content, m_data->today()).contains(u"UI-Plan-alt"_s);
                   })
                << wait(10000)   // the message that it was changed elsewhere goes away
                // "Was war dran?" → "Als Notiz speichern" with the blocks the sheet loaded; meanwhile
                // the plan was marked "Nur für mich" elsewhere: refused at the gate, no public note
                // (S4, review round 7: the sheet passes what it loaded)
                << act(u"finish a plan as a note, marked private elsewhere meanwhile"_s, [this, flowMembership, planId, sheetNamed] {
                       *planId = m_data->savePlan(*flowMembership, {}, Qupil::Clock::today().addDays(-168).toString(Qt::ISODate),
                                                  u"UI-Abschluss-alt"_s, false, {});
                       if (QObject *o = sheetNamed(u"planFinish"_s))
                           QMetaObject::invokeMethod(o, "start", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *planId));
                       m_data->savePlan(*flowMembership, *planId, Qupil::Clock::today().addDays(-168).toString(Qt::ISODate),
                                        m_data->markedPrivate(u"UI-Abschluss-alt"_s), false,
                                        m_data->get(u"plan"_s, *planId).value(u"content"_s).toString());
                   })
                << see(u"^Als Notiz speichern$"_s) << tap(u"^Als Notiz speichern$"_s) << gone(u"^Als Notiz speichern$"_s)
                << check(u"no public note from a plan marked private meanwhile"_s, [this, flowMembership, planId] {
                       for (const QVariant &v : m_data->notes(*flowMembership)) {
                           const QString content = v.toMap().value(u"content"_s).toString();
                           if (m_data->homeworkText(content, m_data->today()).contains(u"UI-Abschluss-alt"_s))
                               return false;
                       }
                       return m_data->get(u"plan"_s, *planId).value(u"content"_s).toString().contains(u"UI-Abschluss-alt"_s);
                   })
                << wait(10000)
                // "Neue Notiz aus dieser": the older note became private elsewhere meanwhile – the
                // new note made of its text is kept private (S4, review round 6, B2)
                << act(u"copy a note, made private elsewhere meanwhile"_s, [this, flowMembership, privateNote, sheetNamed] {
                       *privateNote = m_data->addNote(*flowMembership, Qupil::Clock::today().addDays(-161).toString(Qt::ISODate),
                                                      u"UI-Kopie-Quelle"_s, false);
                       if (QObject *o = sheetNamed(u"note"_s))
                           QMetaObject::invokeMethod(o, "copy", Q_ARG(QVariant, *flowMembership), Q_ARG(QVariant, *privateNote));
                       m_data->updateNote(*privateNote, Qupil::Clock::today().addDays(-161).toString(Qt::ISODate),
                                          m_data->markedPrivate(u"UI-Kopie-Quelle"_s), false,
                                          m_data->get(u"note"_s, *privateNote).value(u"content"_s).toString(), false);
                   })
                << see(u"^Notiz speichern$"_s) << tap(u"edit:^Notiz$"_s) << type(u" Kopie"_s)
                << tap(u"^Notiz speichern$"_s) << gone(u"^Notiz speichern$"_s)
                << check(u"the copy of a note made private meanwhile is not public"_s, [this, flowMembership, privateNote] {
                       for (const QVariant &v : m_data->notes(*flowMembership)) {
                           const QVariantMap n = v.toMap();
                           const QString content = n.value(u"content"_s).toString();
                           if (n.value(u"id"_s).toString() != *privateNote && content.contains(u"UI-Kopie-Quelle"_s))
                               return n.value(u"visibility"_s).toInt() == 1
                                      || !m_data->homeworkText(content, m_data->today()).contains(u"UI-Kopie-Quelle"_s);
                       }
                       return false;   // the copy must be there
                   })
                << wait(6000)
                << check(u"the note menu and its share item are there"_s, [this] {
                       bool menu = false;
                       bool share = false;
                       for (QObject *o : m_window->findChildren<QObject *>()) {
                           menu = menu || o->objectName() == u"noteMenu"_s;
                           share = share || o->objectName() == u"noteShare"_s;
                       }
                       return menu && share;
                   })
                << act(u"share a public note from the menu"_s, [this, flowMembership, privateNote] {
                       *privateNote = m_data->addNote(*flowMembership, Qupil::Clock::today().addDays(-140).toString(Qt::ISODate),
                                                      u"UI-Teilen-offen"_s, false);
                       for (QObject *o : m_window->findChildren<QObject *>())
                           if (o->objectName() == u"noteMenu"_s)
                               o->setProperty("note", m_data->get(u"note"_s, *privateNote));
                       for (QObject *o : m_window->findChildren<QObject *>())
                           if (o->objectName() == u"noteShare"_s)
                               QMetaObject::invokeMethod(o, "triggered");
                   })
                << check(u"the public note was shared"_s, [this] { return m_app->lastShared().contains(u"UI-Teilen-offen"_s); })
                << wait(6000)
                << act(u"share from a menu opened before the note became private"_s, [this, flowMembership, privateNote] {
                       *privateNote = m_data->addNote(*flowMembership, Qupil::Clock::today().addDays(-119).toString(Qt::ISODate),
                                                      u"UI-Teilen-alt"_s, false);
                       QObject *menu = nullptr;
                       QObject *share = nullptr;
                       for (QObject *o : m_window->findChildren<QObject *>()) {
                           if (o->objectName() == u"noteMenu"_s)
                               menu = o;
                           if (o->objectName() == u"noteShare"_s)
                               share = o;
                       }
                       if (!menu || !share)
                           return;
                       menu->setProperty("note", m_data->get(u"note"_s, *privateNote));
                       m_data->setNoteVisibility(*flowMembership, *privateNote, true);
                       QMetaObject::invokeMethod(share, "triggered");
                   })
                << check(u"nothing of the private note was shared"_s, [this] {
                       return !m_app->lastShared().contains(u"UI-Teilen-alt"_s);
                   })
                << wait(6000)   // a message of the share goes away
                // A student with test-mode tasks is not deleted, the reason is said (S1)
                // (on its own, without practice-lesson-flow before it: one task of the new model)
                << act(u"Lena has a task of the new model"_s, [this, flowMembership] {
                       const QString student = m_data->get(u"membership"_s, *flowMembership).value(u"student_id"_s).toString();
                       if (m_data->practiceTasks(*flowMembership).isEmpty())
                           m_data->savePracticeTask(student, *flowMembership, {}, u"UI-Eigene"_s, {});
                   })
                << tap(u"first:^Weitere Aktionen$"_s, u"the student's menu (not a note's)"_s)
                << tap(u"menuitem:^Schüler archivieren und löschen$"_s)
                << tap(u"^Schüler archivieren und löschen$"_s, u"confirm"_s)
                << check(u"the reason is said"_s, [this] {
                       for (QObject *o : m_window->findChildren<QObject *>())
                           if (o->objectName() == u"removalProblem"_s && o->property("opened").toBool())
                               return o->property("text").toString().startsWith(u"Aufgaben und Stunden aus dem Testmodus"_s);
                       return false;
                   })
                << tap(u"^OK$"_s)
                << check(u"Lena is still there"_s, [this, flowMembership] {
                       return !m_data->get(u"membership"_s, *flowMembership).value(u"student_id"_s).toString().isEmpty();
                   })
                // The coupling has ended, but that could not be kept: no word of the internet (review round 8)
                << act(u"deleting, and the end of the coupling cannot be saved"_s, [this, flowMembership] {
                       const QString student = m_data->get(u"membership"_s, *flowMembership).value(u"student_id"_s).toString();
                       for (QObject *o : m_window->findChildren<QObject *>())
                           if (o->metaObject()->indexOfProperty("removal") >= 0)
                               o->setProperty("removal", QVariantMap { { u"id"_s, student }, { u"name"_s, u"Lena"_s }, { u"archived"_s, false } });
                       if (auto *booklet = BookletService::instance())
                           emit booklet->ended(student, u"save"_s);
                   })
                << check(u"that is said"_s, [this] {
                       for (QObject *o : m_window->findChildren<QObject *>())
                           if (o->objectName() == u"removalProblem"_s && o->property("opened").toBool())
                               return o->property("text").toString().startsWith(u"Das konnte nicht gespeichert werden"_s);
                       return false;
                   })
                << tap(u"^OK$"_s)
                // A lesson that cannot be saved does not change its card's setting either (OP-05)
                << tap(u"^Unterricht wählen$"_s) << tap(u"menuitem:^Unterricht bearbeiten$"_s) << see(u"^Aufgaben verwenden$"_s)
                << tap(u"^Aufgaben verwenden$"_s, u"tasks off in the editor"_s)
                << act(u"the save will fail: two students in a single lesson"_s, [this, sheetNamed] {
                       QObject *o = sheetNamed(u"lesson"_s);
                       const QVariantList all = m_data->students();
                       if (o && all.size() > 1)
                           o->setProperty("members", QStringList { all.at(0).toMap().value(u"id"_s).toString(),
                                                                   all.at(1).toMap().value(u"id"_s).toString() });
                   })
                << tap(u"^Speichern$"_s)
                << check(u"the card's tasks stay on"_s, [this, flowMembership] {
                       return m_data->practiceCardInfo(*flowMembership).value(u"enabled"_s).toBool();
                   })
                << backIfThere(u"^Abbrechen$"_s)
                << wait(7000);   // the long message of the failed save goes away (it lies over the next case's buttons)
    }
    // A plan for the next lesson, from the student page
    {
        Case &c = add(u"plan-save"_s, u"plan the next lesson of a student"_s);
        c.steps << act(u"remember the lesson"_s, [this] {
                       m_membership = runningMembership();
                       m_count = m_data->plans(m_membership).size();
                   })
                << openStudent(u"Lena Muster"_s) << tap(u"^Planung$"_s)
                << tap(u"edit:^Notiz$"_s) << type(u"UI-Test-Plan: Vibrato auf der A-Saite"_s)
                << snap(u"plan-typed"_s)
                << tap(u"speichern$"_s, u"tap save"_s) << gone(u"^Abbrechen$"_s)
                << check(u"the plan is saved"_s, [this] {
                       // (a plan for that lesson may exist already: then it holds the text too)
                       for (const QVariant &p : m_data->plans(m_membership))
                           if (m_data->plainText(p.toMap().value(u"content"_s).toString()).contains(u"Vibrato auf der A-Saite"_s))
                               return true;
                       return false;
                   });
    }
    // "What did you cover?": a block opened, one of its two lines unticked. The ticked line
    // goes into the note under the block's heading, the other stays planned under the same
    // heading – as a block of its own (bold heading, "+1")
    {
        const auto sheet = [this]() -> QObject * {
            if (!m_window)
                return nullptr;
            for (QObject *o : m_window->findChildren<QObject *>())
                if (o->property("lineChecks").isValid() && o->property("opened").toBool())
                    return o;
            return nullptr;
        };
        const auto blockState = [sheet](int i) {
            QObject *o = sheet();
            QVariant state;
            if (o)
                QMetaObject::invokeMethod(o, "blockState", Q_RETURN_ARG(QVariant, state), Q_ARG(QVariant, i));
            return o ? state.toInt() : -1;
        };
        const auto withText = [this](const QVariantList &list, const QString &text) {
            QStringList out;
            for (const QVariant &v : list)
                if (v.toMap().value(u"content"_s).toString().contains(text))
                    out << v.toMap().value(u"content"_s).toString();
            return out;
        };
        Case &c = add(u"plan-finish-lines"_s, u"what was covered: single lines of a block into the note, the rest planned"_s);
        c.steps << act(u"a plan in blocks for the running lesson"_s, [this] {
                       m_membership = runningMembership();
                       // (a date without a plan: a plan for the same lesson would take the text in)
                       m_text = m_data->savePlan(m_membership, {}, Qupil::Clock::today().addDays(-70).toString(Qt::ISODate),
                                                 u"**UI-Sonatine**\nIm Tempo mit Metronom 92\nDynamik: piano wirklich leise\n\n"
                                                 u"**UI-Technik**\nTonleiter G-Dur"_s,
                                                 false, {});
                   })
                << openStudent(u"Lena Muster"_s)
                << act(u"what was covered?"_s, [this] {
                       QMetaObject::invokeMethod(m_nav, "finishPlan", Q_ARG(QString, m_membership), Q_ARG(QString, m_text));
                   })
                << see(u"^Als Notiz speichern$"_s)
                << check(u"everything ticked at first"_s, [blockState] { return blockState(0) == 2 && blockState(1) == 2; })
                << act(u"open the sonatina"_s, [sheet] {
                       if (QObject *o = sheet())
                           QMetaObject::invokeMethod(o, "peek", Q_ARG(QVariant, 0));
                   })
                << tap(u"^Dynamik: piano wirklich leise$"_s, u"untick one line"_s)
                << check(u"the block shows some lines ticked"_s, [blockState] { return blockState(0) == 1; })
                << snap(u"plan-finish-lines"_s)
                << tap(u"^Dynamik: piano wirklich leise$"_s, u"tick it again"_s)
                << check(u"the block is ticked as a whole again"_s, [blockState] { return blockState(0) == 2; })
                << tap(u"^Dynamik: piano wirklich leise$"_s, u"untick it once more"_s)
                << tapAt([this] {
                             // On the heading (the middle of an open block is one of its lines)
                             Node n;
                             if (!find(u"^UI-Sonatine$"_s, &n) || !n.item)
                                 return QPointF();
                             return n.item->mapToScene(QPointF(60, 24));
                         },
                         u"tap the block's heading: all of it ticked"_s)
                << check(u"the whole block ticked"_s, [blockState] { return blockState(0) == 2; })
                << tap(u"^Dynamik: piano wirklich leise$"_s, u"untick the line for the note"_s)
                << check(u"some lines ticked"_s, [blockState] { return blockState(0) == 1; })
                << tap(u"^Als Notiz speichern$"_s) << gone(u"^Dynamik: piano wirklich leise$"_s)
                << check(u"the note: the ticked line under the heading, the whole other block"_s, [this, withText] {
                       const QStringList notes = withText(m_data->notes(m_membership), u"UI-Sonatine"_s);
                       return notes.size() == 1
                              && notes.first() == u"**UI-Sonatine**\nIm Tempo mit Metronom 92\n\n**UI-Technik**\nTonleiter G-Dur"_s;
                   })
                << check(u"the plan: the other line under the same heading, a block of its own"_s, [this, withText] {
                       // (a plan for the next lesson may exist already: then it is added there)
                       const QStringList plans = withText(m_data->plans(m_membership), u"UI-Sonatine"_s);
                       if (plans.size() != 1 || !plans.first().contains(u"**UI-Sonatine**\nDynamik: piano wirklich leise"_s)
                           || plans.first().contains(u"Im Tempo"_s) || plans.first().contains(u"UI-Technik"_s))
                           return false;
                       for (const QVariant &b : m_data->blocks(plans.first()))
                           if (b.toMap().value(u"heading"_s).toString() == u"UI-Sonatine"_s)
                               return b.toMap().value(u"more"_s).toInt() == 1;
                       return false;
                   })
                << act(u"remove the note and the plan again"_s, [this] {
                       for (const QVariant &v : m_data->notes(m_membership))
                           if (v.toMap().value(u"content"_s).toString().contains(u"UI-Sonatine"_s))
                               m_data->deleteNote(v.toMap().value(u"id"_s).toString(), false);
                       for (const QVariant &v : m_data->plans(m_membership)) {
                           const QVariantMap p = v.toMap();
                           QString content = p.value(u"content"_s).toString();
                           if (!content.contains(u"UI-Sonatine"_s))
                               continue;
                           content.remove(u"**UI-Sonatine**\nDynamik: piano wirklich leise"_s);
                           if (content.trimmed().isEmpty())
                               m_data->deletePlan(p.value(u"id"_s).toString(), false);
                           else
                               m_data->savePlan(m_membership, p.value(u"id"_s).toString(), p.value(u"date"_s).toString(),
                                                content.trimmed(), false, m_data->get(u"plan"_s, p.value(u"id"_s).toString()).value(u"content"_s).toString());
                       }
                   })
                << backIfThere(u"^Schüler$"_s);
    }
    // "Plan the next lesson" from a note: one line of a block, under its heading
    {
        const auto sheet = [this]() -> QObject * {
            if (!m_window)
                return nullptr;
            for (QObject *o : m_window->findChildren<QObject *>())
                if (o->property("lineChecks").isValid() && o->property("opened").toBool())
                    return o;
            return nullptr;
        };
        Case &c = add(u"plan-from-note-lines"_s, u"plan the next lesson from a note: one line of a block"_s);
        c.steps << act(u"a note in blocks"_s, [this] {
                       m_membership = runningMembership();
                       m_text = m_data->addNote(m_membership, Qupil::Clock::today().addDays(-7).toString(Qt::ISODate),
                                                u"**UI-Bach**\nTakt 1–24\nPedal erst nach dem Akkordwechsel\n\n"
                                                u"**UI-Etüde**\nNr. 8 ganz"_s,
                                                false);
                   })
                << openStudent(u"Lena Muster"_s)
                << act(u"plan the next lesson from the note"_s, [this] {
                       QMetaObject::invokeMethod(m_nav, "planFromNote", Q_ARG(QString, m_membership), Q_ARG(QString, m_text));
                   })
                << see(u"^Planen$"_s)
                << act(u"open Bach"_s, [sheet] {
                       if (QObject *o = sheet())
                           QMetaObject::invokeMethod(o, "peek", Q_ARG(QVariant, 0));
                   })
                << tap(u"^Pedal erst nach dem Akkordwechsel$"_s, u"tick one line"_s)
                << snap(u"plan-from-note-lines"_s)
                << tap(u"^Planen$"_s) << gone(u"^Pedal erst nach dem Akkordwechsel$"_s)
                << check(u"planned: that line under the heading, nothing else of the note"_s, [this] {
                       for (const QVariant &v : m_data->plans(m_membership)) {
                           const QString content = v.toMap().value(u"content"_s).toString();
                           if (content.contains(u"UI-Bach"_s))
                               return content.contains(u"**UI-Bach**\nPedal erst nach dem Akkordwechsel"_s)
                                      && !content.contains(u"Takt 1–24"_s) && !content.contains(u"UI-Etüde"_s);
                       }
                       return false;
                   })
                << check(u"the note stays as it is"_s, [this] {
                       for (const QVariant &v : m_data->notes(m_membership))
                           if (v.toMap().value(u"id"_s).toString() == m_text)
                               return v.toMap().value(u"content"_s).toString().contains(u"Takt 1–24"_s);
                       return false;
                   })
                << act(u"remove the note and the plan line again"_s, [this] {
                       m_data->deleteNote(m_text, false);
                       for (const QVariant &v : m_data->plans(m_membership)) {
                           const QVariantMap p = v.toMap();
                           QString content = p.value(u"content"_s).toString();
                           if (!content.contains(u"UI-Bach"_s))
                               continue;
                           content.remove(u"**UI-Bach**\nPedal erst nach dem Akkordwechsel"_s);
                           if (content.trimmed().isEmpty())
                               m_data->deletePlan(p.value(u"id"_s).toString(), false);
                           else
                               m_data->savePlan(m_membership, p.value(u"id"_s).toString(), p.value(u"date"_s).toString(),
                                                content.trimmed(), false, m_data->get(u"plan"_s, p.value(u"id"_s).toString()).value(u"content"_s).toString());
                       }
                   })
                << backIfThere(u"^Schüler$"_s);
    }
    // Homework as a message: a note goes to the system's share menu (here: the clipboard, the
    // test never opens the menu) as "Hausaufgaben vom …" and the text without mark-up
    {
        Case &c = add(u"note-share"_s, u"share a note as a message (homework for a student without the app)"_s);
        c.steps << act(u"a note with mark-up and blocks"_s, [this] {
                       m_app->setShareToClipboard(true);
                       m_membership = runningMembership();
                       m_text = m_data->addNote(m_membership, Qupil::Clock::today().addDays(-7).toString(Qt::ISODate),
                                                u"**UI-Teilen Tonleiter**\nG-Dur ==zweioktavig==\n\n\n\n*Etüde* Nr. 3"_s, false);
                   })
                << openStudent(u"Lena Muster"_s)
                << act(u"ask for the menu of the note"_s, [this] {
                       for (QObject *o : m_window->findChildren<QObject *>(u"studentDetail"_s))
                           o->setProperty("revealedNote", m_text);
                   })
                << see(u"^Als Nachricht teilen$"_s) << snap(u"note-share"_s)
                << tap(u"^Als Nachricht teilen$"_s)
                << check(u"shared: heading with the date, the text without mark-up, one empty line between blocks"_s, [this] {
                       const QString date = m_data->formatDate(Qupil::Clock::today().addDays(-7).toString(Qt::ISODate), true);
                       return m_app->lastShared()
                              == u"Hausaufgaben vom %1\n\nUI-Teilen Tonleiter\nG-Dur zweioktavig\n\nEtüde Nr. 3"_s.arg(date);
                   })
                << see(u"^Kopiert – zum Einfügen in eine Nachricht$"_s)
                << check(u"the menu closed"_s, [this] {
                       for (QObject *o : m_window->findChildren<QObject *>(u"studentDetail"_s))
                           if (!o->property("revealedNote").toString().isEmpty())
                               return false;
                       return true;
                   })
                << act(u"remove the note again"_s, [this] {
                       m_data->deleteNote(m_text, false);
                       m_app->setShareToClipboard(false);
                   })
                << backIfThere(u"^Schüler$"_s);
    }
    // What a window shows but its user leaves alone is not written: another device may have changed
    // it meanwhile (S1, review round 1 of PR #33)
    {
        Case &c = add(u"tasks-note-elsewhere"_s, u"a note changed on another device while it is open here stays"_s);
        const auto elsewhere = [this](const QString &text) { m_app->store()->update(u"note"_s, m_text, { { u"content"_s, text } }); };
        const auto is = [this](const QString &text) { return m_data->get(u"note"_s, m_text).value(u"content"_s).toString() == text; };
        auto drafts = std::make_shared<QList<QVariantMap>>();
        const auto noteEditor = [this] {
            QVariant sheet;
            QMetaObject::invokeMethod(m_window, "sheet", Q_RETURN_ARG(QVariant, sheet), Q_ARG(QVariant, u"note"_s));
            return sheet.value<QObject *>();
        };
        const auto keepDraft = check(u"kept as a draft"_s, [this, drafts, noteEditor] {
            QMetaObject::invokeMethod(noteEditor(), "keepDraft");   // once it is open
            const QString draft = m_app->keptDraft(u"note"_s);
            if (!draft.isEmpty())
                drafts->append(QJsonDocument::fromJson(draft.toUtf8()).object().toVariantMap());
            return !draft.isEmpty();
        });
        const auto restore = [this, drafts, noteEditor](int i) {
            return act(u"the draft is opened again"_s, [drafts, noteEditor, i] {
                QMetaObject::invokeMethod(noteEditor(), "restoreDraft", Q_ARG(QVariant, drafts->value(i)));
            });
        };
        c.steps << act(u"a note of today, the student coupled"_s, [this] {
                       m_membership = runningMembership();
                       // Written by hand in Qupil 1.x: the window would write it "UI-**Tonleiter**", its user changed nothing
                       m_text = m_data->addNote(m_membership, m_data->today(), u"UI-**Ton****leiter**"_s, false);
                       m_other = m_data->create(u"coupling"_s, { { u"student_id"_s, m_data->get(u"membership"_s, m_membership).value(u"student_id"_s) },
                                                                 { u"created"_s, m_data->today() } });
                   })
                << tab(u"Stundenplan"_s) << tap(u"^Aufgaben$"_s) << see(u"^Weitere Aufgabe$"_s)
                << type(u"UI-Bourrée langsam"_s)
                << act(u"the tablet's note comes"_s, [elsewhere] { elsewhere(u"UI-**Tonleiter** in Terzen"_s); })
                << tap(u"^Speichern$"_s) << gone(u"^Weitere Aufgabe$"_s)
                << check(u"the task is there, and the tablet's note"_s, [this, is] {
                       return m_data->tasksOn(m_membership, m_data->today()).size() == 1 && is(u"UI-**Tonleiter** in Terzen"_s);
                   })
                << act(u"open the note"_s, [this, noteEditor] {
                       m_data->remove(u"coupling"_s, m_other);
                       QMetaObject::invokeMethod(noteEditor(), "edit", Q_ARG(QVariant, m_membership), Q_ARG(QVariant, m_text));
                   })
                << see(u"^Notiz speichern$"_s)
                << act(u"the tablet's note comes again"_s, [elsewhere] { elsewhere(u"UI-**Tonleiter** in Sexten"_s); })
                << tap(u"^Notiz speichern$"_s) << gone(u"^Notiz speichern$"_s)
                << check(u"the tablet's note is there"_s, [is] { return is(u"UI-**Tonleiter** in Sexten"_s); })
                // A window kept as a draft (Qupil ended in the background): the same, for a plan too
                << act(u"a plan as well, opened"_s, [this, noteEditor] {
                       m_other = m_data->savePlan(m_membership, {}, Qupil::Clock::today().addDays(-63).toString(Qt::ISODate), u"UI-Vibrato"_s, false, {});
                       QMetaObject::invokeMethod(noteEditor(), "editPlan", Q_ARG(QVariant, m_membership), Q_ARG(QVariant, m_other), Q_ARG(QVariant, QString()));
                   })
                << see(u"^Planung speichern$"_s) << keepDraft << tap(u"^Abbrechen$"_s) << gone(u"^Planung speichern$"_s)
                << act(u"the note opened"_s, [this, noteEditor] {
                       QMetaObject::invokeMethod(noteEditor(), "edit", Q_ARG(QVariant, m_membership), Q_ARG(QVariant, m_text));
                   })
                << see(u"^Notiz speichern$"_s) << keepDraft << tap(u"^Abbrechen$"_s)
                << act(u"the tablet's plan and note come"_s, [this, drafts, elsewhere] {
                       drafts->append(drafts->value(1));
                       drafts->last().insert(u"content"_s, u"UI-Getippt"_s);
                       m_app->store()->update(u"plan"_s, m_other, { { u"content"_s, u"UI-Vibrato Takt 5"_s },
                                                                    { u"date"_s, Qupil::Clock::today().addDays(-56).toString(Qt::ISODate) } });
                       elsewhere(u"UI-**Tonleiter** in Oktaven"_s);
                   })
                << gone(u"^Notiz speichern$"_s) << restore(0)
                << see(u"^Planung speichern$"_s) << tap(u"^Planung speichern$"_s) << gone(u"^Planung speichern$"_s)
                << check(u"the tablet's plan is there"_s, [this] {
                       const QVariantMap p = m_data->get(u"plan"_s, m_other);
                       return p.value(u"content"_s).toString() == u"UI-Vibrato Takt 5"_s
                              && p.value(u"date"_s).toString() == Qupil::Clock::today().addDays(-56).toString(Qt::ISODate);
                   })
                << restore(1) << see(u"^Notiz speichern$"_s) << tap(u"^Notiz speichern$"_s) << gone(u"^Notiz speichern$"_s)
                << check(u"the tablet's note is there after the draft"_s, [is] { return is(u"UI-**Tonleiter** in Oktaven"_s); })
                << restore(2) << see(u"^Notiz speichern$"_s) << tap(u"^Notiz speichern$"_s) << gone(u"^Notiz speichern$"_s)
                << check(u"what was typed in the draft is saved"_s, [is] { return is(u"UI-Getippt"_s); })
                // Drafts of a Qupil that did not note what it had loaded: another text is one of its own
                // and the newer one stays, the same text changes nothing (review round 2 of PR #33)
                << act(u"the drafts as an earlier Qupil kept them"_s, [this, drafts] {
                       for (QVariantMap &d : *drafts)
                           d.remove(u"loaded"_s);
                       m_count = int(m_data->notes(m_membership).size());
                   })
                << restore(1) << see(u"^Notiz speichern$"_s) << tap(u"^Notiz speichern$"_s) << gone(u"^Notiz speichern$"_s)
                << check(u"the newer note stays, the draft is a note of its own"_s, [this, is] {
                       const QVariantList all = m_data->notes(m_membership);
                       bool own = false;
                       for (const QVariant &v : all)
                           if (const QVariantMap n = v.toMap(); n.value(u"id"_s) != m_text && n.value(u"content"_s).toString().contains(u"Sexten"_s)) {
                               own = true;
                               m_data->deleteNote(n.value(u"id"_s).toString(), false);
                           }
                       return own && is(u"UI-Getippt"_s) && all.size() == m_count + 1;
                   })
                << act(u"the tablet moves the note to another day"_s, [this] {
                       m_app->store()->update(u"note"_s, m_text, { { u"date"_s, Qupil::Clock::today().addDays(-7).toString(Qt::ISODate) } });
                   })
                << restore(2) << see(u"^Notiz speichern$"_s) << tap(u"^Notiz speichern$"_s) << gone(u"^Notiz speichern$"_s)
                << check(u"the same text changes nothing, not the day either"_s, [this] {
                       return m_data->notes(m_membership).size() == m_count
                              && m_data->get(u"note"_s, m_text).value(u"date"_s).toString() == Qupil::Clock::today().addDays(-7).toString(Qt::ISODate);
                   })
                << restore(0) << see(u"^Planung speichern$"_s) << tap(u"^Planung speichern$"_s) << gone(u"^Planung speichern$"_s)
                << check(u"the longer plan stays, the draft as well"_s, [this] {
                       QStringList texts;
                       for (const QVariant &v : m_data->plans(m_membership))
                           if (const QVariantMap p = v.toMap(); p.value(u"content"_s).toString().contains(u"UI-Vibrato"_s)) {
                               texts << p.value(u"content"_s).toString();
                               if (p.value(u"id"_s) != m_other)
                                   m_data->deletePlan(p.value(u"id"_s).toString(), false);
                           }
                       return texts.contains(u"UI-Vibrato Takt 5"_s) && texts.join(u'\n').count(u"UI-Vibrato"_s) == 2;
                   })
                // Not written for another reason than the gate (a full disk): the window stays with the text
                << act(u"the note opened, and nothing can be written"_s, [this, noteEditor] {
                       QMetaObject::invokeMethod(noteEditor(), "edit", Q_ARG(QVariant, m_membership), Q_ARG(QVariant, m_text));
                       QSqlQuery q(m_app->database()->connection());
                       q.exec(u"CREATE TEMP TRIGGER ui_full BEFORE UPDATE ON note BEGIN SELECT RAISE(ABORT, 'full'); END"_s);
                   })
                << see(u"^Notiz speichern$"_s) << type(u" und mehr"_s) << tap(u"^Notiz speichern$"_s) << wait(400)
                << see(u"^Notiz speichern$"_s)
                << act(u"room again"_s, [this] {
                       QSqlQuery q(m_app->database()->connection());
                       q.exec(u"DROP TRIGGER ui_full"_s);
                   })
                << tap(u"^Notiz speichern$"_s) << gone(u"^Notiz speichern$"_s)
                << check(u"the text is saved"_s, [this] { return m_data->get(u"note"_s, m_text).value(u"content"_s).toString().contains(u"und mehr"_s); })
                << act(u"tidy up"_s, [this] {
                       m_data->deleteNote(m_text, false);
                       m_data->deletePlan(m_other, false);
                       for (const QVariant &v : m_data->tasksOn(m_membership, m_data->today()))
                           m_data->deleteTask(v.toMap().value(u"id"_s).toString(), false);
                   });
    }
    // The day and time of a lesson changed here and on the tablet: not mixed, the window shows the
    // new ones and asks (review round 2 of PR #33)
    {
        Case &c = add(u"lesson-elsewhere"_s, u"a lesson moved on another device while its times are changed here"_s);
        const auto lesson = [this] { return m_data->get(u"lesson"_s, m_text); };
        c.steps << act(u"a lesson at 14:00, opened"_s, [this] {
                       m_text = m_data->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 }, { u"auto_name"_s, 0 }, { u"name"_s, u"UI-Ensemble"_s }, { u"weekday"_s, 1 },
                                                              { u"start_time"_s, u"14:00"_s }, { u"end_time"_s, u"14:45"_s } });
                       QVariant sheet;
                       QMetaObject::invokeMethod(m_window, "sheet", Q_RETURN_ARG(QVariant, sheet), Q_ARG(QVariant, u"lesson"_s));
                       if (auto *editor = sheet.value<QObject *>())
                           QMetaObject::invokeMethod(editor, "edit", Q_ARG(QVariant, m_text), Q_ARG(QVariant, -1));
                   })
                << see(u"combobox:^Wochentag$"_s)
                << act(u"the tablet moves it to 16:00"_s, [this] {
                       m_app->store()->update(u"lesson"_s, m_text, { { u"start_time"_s, u"16:00"_s }, { u"end_time"_s, u"16:45"_s } });
                   })
                << tap(u"edit:^Ende$"_s) << typeTime(u"15:00"_s) << tap(u"^Speichern$"_s)
                << see(u"^Tag oder Uhrzeit dieses Unterrichts wurden inzwischen"_s) << snap(u"lesson-elsewhere"_s)
                << check(u"nothing is saved"_s, [lesson] { return lesson().value(u"start_time"_s) == u"16:00"_s && lesson().value(u"end_time"_s) == u"16:45"_s; })
                << tap(u"edit:^Ende$"_s) << typeTime(u"17:00"_s) << tap(u"^Speichern$"_s) << gone(u"combobox:^Wochentag$"_s)
                << check(u"16:00 to 17:00"_s, [lesson] { return lesson().value(u"start_time"_s) == u"16:00"_s && lesson().value(u"end_time"_s) == u"17:00"_s; })
                << act(u"tidy up"_s, [this] { m_data->deleteLesson(m_text); });
    }
    // The same for an event, an activity and a reminder: one window stays open over a sync (round 3)
    {
        Case &c = add(u"event-finish-elsewhere"_s, u"an event deleted on another device while its page asks whether to finish it"_s);
        c.steps << act(u"an event with a student's piece"_s, [this] {
                       m_other = m_data->students(QString()).first().toMap().value(u"id"_s).toString();
                       m_text = m_data->create(u"event"_s, { { u"title"_s, u"UI-Hauskonzert"_s }, { u"date"_s, u"2026-06-13"_s } });
                       m_data->addExternal(m_text, { { u"title"_s, u"UI-Polonaise"_s }, { u"performer"_s, u"Gast"_s } });
                   })
                << tab(u"Veranstaltungen"_s) << tap(u"^UI-Hauskonzert$"_s) << see(u"UI-Polonaise"_s) << tap(u"^erledigt$"_s) << see(u"button:^OK$"_s)
                << act(u"the tablet deletes it"_s, [this] { m_data->deleteEvent(m_text); })
                << gone(u"button:^OK$"_s) << snap(u"event-finish-elsewhere"_s)
                << check(u"it is not finished"_s, [this] { return m_app->store()->get(u"event"_s, m_text).value(u"state"_s).toInt() == 0; })
                << backIfThere(u"^Veranstaltungen$"_s);
    }
    {
        Case &c = add(u"forms-elsewhere"_s, u"an event, an activity and a reminder changed on another device while their window is open"_s);
        const auto edit = [this](const QString &name, const QVariantList &args) {
            QVariant sheet;
            QMetaObject::invokeMethod(m_window, "sheet", Q_RETURN_ARG(QVariant, sheet), Q_ARG(QVariant, name));
            if (auto *editor = sheet.value<QObject *>())
                QMetaObject::invokeMethod(editor, "edit", Q_ARG(QVariant, args.at(0)), Q_ARG(QVariant, args.at(1)), Q_ARG(QVariant, args.at(2)));
        };
        c.steps << act(u"an event on 13 June at 18:00"_s, [this] {
                       m_text = m_data->create(u"event"_s, { { u"title"_s, u"UI-Sommervorspiel"_s }, { u"date"_s, u"2027-06-13"_s }, { u"time"_s, u"18:00"_s } });
                   })
                << tab(u"Veranstaltungen"_s) << tap(u"^UI-Sommervorspiel$"_s) << tap(u"^Veranstaltung bearbeiten$"_s) << see(u"edit:^Uhrzeit$"_s)
                << act(u"the tablet moves it to the 20th"_s, [this] { m_app->store()->update(u"event"_s, m_text, { { u"date"_s, u"2027-06-20"_s } }); })
                << tap(u"edit:^Uhrzeit$"_s) << typeTime(u"17:00"_s) << tap(u"^Speichern$"_s)
                << see(u"^Tag oder Uhrzeit wurden inzwischen"_s) << snap(u"event-elsewhere"_s)
                << check(u"nothing is saved"_s, [this] { return m_data->get(u"event"_s, m_text).value(u"time"_s) == u"18:00"_s; })
                << tap(u"edit:^Uhrzeit$"_s) << typeTime(u"17:00"_s) << tap(u"^Speichern$"_s) << gone(u"^Speichern$"_s)
                << check(u"the 20th at 17:00"_s, [this] {
                       const QVariantMap e = m_data->get(u"event"_s, m_text);
                       return e.value(u"date"_s) == u"2027-06-20"_s && e.value(u"time"_s) == u"17:00"_s;
                   })
                << backIfThere(u"^Veranstaltungen$"_s)
                << act(u"an activity, opened, and moved on the tablet"_s, [this, edit] {
                       m_data->deleteEvent(m_text);
                       m_other = m_data->students(QString()).first().toMap().value(u"id"_s).toString();
                       m_text = m_data->create(u"activity"_s, { { u"student_id"_s, m_other }, { u"continuous"_s, 1 }, { u"description"_s, u"UI-Orchester"_s },
                                                                { u"weekday"_s, 1 }, { u"time"_s, u"17:00"_s }, { u"date"_s, u"2026-09-01"_s } });
                       edit(u"activity"_s, { m_other, m_text, true });
                       m_app->store()->update(u"activity"_s, m_text, { { u"weekday"_s, 4 } });
                   })
                << tap(u"edit:^Uhrzeit$"_s) << typeTime(u"19:00"_s) << tap(u"^Speichern$"_s) << see(u"^Tag oder Uhrzeit wurden inzwischen"_s)
                << check(u"nothing is saved"_s, [this] { return m_data->get(u"activity"_s, m_text).value(u"time"_s) == u"17:00"_s; })
                << tap(u"^Abbrechen$"_s) << gone(u"^Speichern$"_s)
                << act(u"a reminder of a student, opened, and made one for every lesson on the tablet"_s, [this, edit] {
                       m_data->remove(u"activity"_s, m_text);
                       m_text = m_data->create(u"reminder"_s, { { u"mode"_s, 2 }, { u"student_id"_s, m_other }, { u"text"_s, u"UI-Saiten"_s } });
                       edit(u"reminder"_s, { m_text, QString(), QString() });
                       m_app->store()->update(u"reminder"_s, m_text, { { u"mode"_s, 1 }, { u"student_id"_s, QString() } });
                   })
                << tap(u"^Erinnerung nur bei Programmstart"_s) << tap(u"^Speichern$"_s) << see(u"^Wann diese Erinnerung kommt, wurde inzwischen"_s) << snap(u"reminder-elsewhere"_s)
                << check(u"nothing is saved"_s, [this] { return m_data->get(u"reminder"_s, m_text).value(u"mode"_s).toInt() == 1; })
                << tap(u"^Erinnerung nur bei Programmstart"_s) << tap(u"^Speichern$"_s) << gone(u"^Speichern$"_s)
                << check(u"when Qupil starts"_s, [this] { return m_data->get(u"reminder"_s, m_text).value(u"mode"_s).toInt() == 0; })
                << act(u"tidy up"_s, [this] { m_data->remove(u"reminder"_s, m_text); });
    }
    // Practice book: tasks of a coupled student typed with the keyboard. Enter in the title
    // goes to a hint, Enter in a hint makes the next one, Enter in an empty hint a new task
    {
        Case &c = add(u"group-who-has-it"_s, u"a group's note from before somebody joined: its window counts who has it, a new note is for all"_s);
        auto ids = std::make_shared<QStringList>();
        const auto open = [this](const QString &note) {
            QVariant sheet;
            QMetaObject::invokeMethod(m_window, "sheet", Q_RETURN_ARG(QVariant, sheet), Q_ARG(QVariant, u"note"_s));
            QMetaObject::invokeMethod(sheet.value<QObject *>(), "edit", Q_ARG(QVariant, m_membership), Q_ARG(QVariant, note));
        };
        c.steps << act(u"a group of two, a note for both, then a third joins"_s, [this, ids] {
                       const auto create = [this, ids](const QString &entity, const QVariantMap &fields) {
                           const QString id = m_data->create(entity, fields);
                           *ids << entity + u'/' + id;
                           return id;
                       };
                       ids->clear();
                       const QString lesson = create(u"lesson"_s, { { u"kind"_s, 2 }, { u"name"_s, u"UI-Trio"_s }, { u"active"_s, 1 }, { u"irregular"_s, 1 } });
                       const auto join = [&](const QString &name) {
                           return create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, create(u"student"_s, { { u"forename"_s, name }, { u"surname"_s, u"UI-Trio"_s } }) },
                                                            { u"start_date"_s, u"2026-01-01"_s } });
                       };
                       m_membership = join(u"UI-Anna"_s);
                       m_other = join(u"UI-Ben"_s);
                       m_text = m_data->addNote(m_membership, m_data->today(), u"UI-Vibrato"_s, true);
                       join(u"UI-Cleo"_s);
                   })
                << act(u"open that note"_s, [this, open] { open(m_text); })
                << see(u"^Bei allen 2 Schülern mit diesem Eintrag ändern$"_s) << snap(u"group-who-has-it"_s)
                << tap(u"^Abbrechen$"_s) << gone(u"^Bei allen 2 Schülern mit diesem Eintrag ändern$"_s)
                << act(u"Ben leaves, the same note is opened again"_s, [this, open] {
                       m_data->update(u"membership"_s, m_other, { { u"end_date"_s, u"2026-01-02"_s } });
                       open(m_text);
                   })
                << see(u"^Notiz löschen$"_s) << gone(u"Eintrag ändern$"_s)
                << act(u"with the window open Ben is back"_s, [this] { m_data->update(u"membership"_s, m_other, { { u"end_date"_s, QString() } }); })
                << see(u"^Bei allen 2 Schülern mit diesem Eintrag ändern$"_s)
                << tap(u"^Abbrechen$"_s) << gone(u"^Bei allen 2 Schülern mit diesem Eintrag ändern$"_s)
                << act(u"a new one"_s, [open] { open(QString()); })
                << see(u"^Für alle 3 Schüler speichern$"_s) << tap(u"^Abbrechen$"_s) << gone(u"^Für alle 3 Schüler speichern$"_s)
                << act(u"a new plan written as tasks"_s, [this] {
                       QVariant sheet;
                       QMetaObject::invokeMethod(m_window, "sheet", Q_RETURN_ARG(QVariant, sheet), Q_ARG(QVariant, u"tasks"_s));
                       QMetaObject::invokeMethod(sheet.value<QObject *>(), "editPlan", Q_ARG(QVariant, m_membership), Q_ARG(QVariant, QString()));
                   })
                << see(u"^Planung speichern$"_s) << see(u"^Für alle 3 Schüler speichern$"_s) << tap(u"^Abbrechen$"_s) << gone(u"^Planung speichern$"_s)
                << act(u"all of it away again"_s, [this, ids] {
                       m_data->deleteNote(m_text, true);
                       for (const QString &one : std::as_const(*ids))
                           m_data->remove(one.section(u'/', 0, 0), one.section(u'/', 1));
                   });
    }
    {
        Case &c = add(u"tasks-done-edited"_s, u"a task of an earlier lesson: its hint is changed and it is ticked off in one go, both are saved"_s);
        c.steps << act(u"an open task of last week, the student coupled"_s, [this] {
                       m_membership = runningMembership();
                       m_data->saveTasks(m_membership, Qupil::Clock::today().addDays(-7).toString(Qt::ISODate),
                                         { QVariantMap { { u"title"_s, u"UI-Tonleiter"_s }, { u"hints"_s, QStringList { u"UI-langsam"_s } }, { u"kind"_s, 0 } } }, false);
                       m_other = m_data->create(u"coupling"_s, { { u"student_id"_s, m_data->get(u"membership"_s, m_membership).value(u"student_id"_s) },
                                                                 { u"created"_s, m_data->today() } });
                   })
                << tab(u"Stundenplan"_s) << tap(u"^Aufgaben$"_s) << see(u"^Weitere Aufgabe$"_s)
                << tap(u"edit:^Hinweis$"_s) << clearField() << type(u"UI-Metronom 80"_s)
                << tap(u"^Erledigt$"_s, u"tick it off"_s) << snap(u"tasks-done-edited"_s)
                << tap(u"^Speichern$"_s) << gone(u"^Weitere Aufgabe$"_s)
                << check(u"the new hint is saved, the task is closed where it was"_s, [this] {
                       const auto tasks = m_app->store()->select(u"task"_s, u"deleted = 0 AND title = ?"_s, { u"UI-Tonleiter"_s });
                       return tasks.size() == 1 && tasks.first().value(u"hints"_s).toString() == u"UI-Metronom 80"_s
                              && tasks.first().value(u"closed"_s).toString() == m_data->today()
                              && tasks.first().value(u"date"_s).toString() == Qupil::Clock::today().addDays(-7).toString(Qt::ISODate);
                   })
                << act(u"not coupled any more, the task is gone"_s, [this] {
                       m_data->remove(u"coupling"_s, m_other);
                       for (const QVariantMap &t : m_app->store()->select(u"task"_s, u"title = ?"_s, { u"UI-Tonleiter"_s }))
                           m_data->deleteTask(t.value(u"id"_s).toString(), false);
                   });
    }
    {
        Case &c = add(u"tasks-enter"_s, u"tasks of a coupled student with the keyboard: title, hints, next task"_s);
        c.steps << act(u"couple the student of the running lesson"_s, [this] {
                       m_membership = runningMembership();
                       const QString student = m_data->get(u"membership"_s, m_membership).value(u"student_id"_s).toString();
                       m_text = m_data->create(u"coupling"_s, { { u"student_id"_s, student },
                                                                { u"created"_s, m_data->today() } });
                   })
                << tab(u"Stundenplan"_s)
                << tap(u"^Aufgaben$"_s, u"the running lesson offers tasks instead of a note"_s)
                << see(u"^Weitere Aufgabe$"_s)
                << type(u"UI-Tonleiter G-Dur"_s) << key(Qt::Key_Return, u"Enter: to the first hint"_s)
                << type(u"zweioktavig"_s) << key(Qt::Key_Return, u"Enter: the next hint"_s)
                << type(u"Metronom 60"_s) << key(Qt::Key_Return, u"Enter: the next hint"_s)
                << key(Qt::Key_Return, u"Enter in the empty hint: a new task"_s)
                << type(u"UI-Noten besorgen"_s)
                << snap(u"tasks-enter"_s)
                << tap(u"^Speichern$"_s) << gone(u"^Weitere Aufgabe$"_s)
                << check(u"two tasks, the hints with the first, no empty hint"_s, [this] {
                       const QVariantList list = m_data->tasksOn(m_membership, m_data->today());
                       if (list.size() != 2)
                           return false;
                       const QVariantMap a = list.at(0).toMap();
                       const QVariantMap b = list.at(1).toMap();
                       return a.value(u"title"_s).toString() == u"UI-Tonleiter G-Dur"_s
                              && a.value(u"hints"_s).toStringList() == QStringList { u"zweioktavig"_s, u"Metronom 60"_s }
                              && b.value(u"title"_s).toString() == u"UI-Noten besorgen"_s
                              && b.value(u"hints"_s).toStringList().isEmpty();
                   })
                << check(u"no private note was made"_s, [this] {
                       for (const QVariant &v : m_data->notes(m_membership))
                           if (v.toMap().value(u"date"_s).toString() == m_data->today()
                               && v.toMap().value(u"content"_s).toString().contains(u"UI-Tonleiter"_s))
                               return false;
                       return true;
                   })
                << openStudent(u"Lena Muster"_s)
                << see(u"^Stunde vom .*: UI-Tonleiter G-Dur, UI-Noten besorgen$"_s) << see(u"^Aufgaben$"_s)
                << snap(u"tasks-card"_s)
                << backIfThere(u"^Schüler$"_s)
                << act(u"remove the tasks and the coupling again"_s, [this] {
                       for (const QVariant &v : m_data->tasksOn(m_membership, m_data->today()))
                           m_data->deleteTask(v.toMap().value(u"id"_s).toString(), false);
                       m_data->remove(u"coupling"_s, m_text);
                   });
    }
#ifndef Q_OS_IOS
    // Practice book: selecting text in a task's title and hint with a finger. Both fields use
    // TextTouch like every other text field; Android's own selection is off (main.cpp)
    {
        const QString title = u"UI Tonleiter in G-Dur"_s;
        const QString hint = u"Metronom 60 langsam"_s;
        const QString hintAfterCut = u" 60 langsam"_s;   // the space before the cut word stays
        const auto cursorIn = [this](const QString &word) {
            QQuickItem *t = textItem();
            const int at = int(textPlain().indexOf(word));
            const int c = t ? t->property("cursorPosition").toInt() : -1;
            return t && at >= 0 && c >= at && c <= at + int(word.size()) && textSelection().isEmpty();
        };
        Case &c = add(u"tasks-text-touch"_s, u"tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste"_s);
        c.steps << act(u"couple the student of the running lesson"_s, [this] {
                       m_membership = runningMembership();
                       const QString student = m_data->get(u"membership"_s, m_membership).value(u"student_id"_s).toString();
                       m_text = m_data->create(u"coupling"_s, { { u"student_id"_s, student },
                                                               { u"created"_s, m_data->today() } });
                   })
                << tab(u"Stundenplan"_s)
                << tap(u"^Aufgaben$"_s, u"the running lesson offers tasks instead of a note"_s)
                << see(u"^Weitere Aufgabe$"_s)
                << type(title) << wait(600)
                << act(u"the title field"_s, [this] { m_textField = u"edit:^Aufgabe$"_s; })
                << fingerTaps(u"G-Dur"_s, 1) << fingerDone()
                << check(u"a tap puts the cursor into \"G-Dur\", nothing selected"_s,
                         [cursorIn, this] { return cursorIn(u"G-Dur"_s) && !menuShown(); })
                << wait(600) << fingerTaps(u"G-Dur"_s, 2) << fingerDone()
                << check(u"double tap: \"G-Dur\" selected at the second touch, handles and menu"_s, [this] {
                       return m_atPress == u"G-Dur"_s && textSelection() == u"G-Dur"_s
                              && !handlePoint(true).isNull() && !handlePoint(false).isNull()
                              && menuItems().startsWith(u"Ausschneiden, Kopieren"_s);
                   })
                << check(u"the title's handles sit exactly on \"G-Dur\" (the field's padding included)"_s,
                         [this] { return handlesOnWord(u"G-Dur"_s); })
                << snap(u"tasks-text-touch-title"_s)
                << tap(u"^Kopieren$"_s)
                << check(u"copied \"G-Dur\""_s, [this] {
                       return QGuiApplication::clipboard()->text() == u"G-Dur"_s && !menuShown();
                   })
                << wait(600) << fingerTaps(u"Tonleiter"_s, 1) << fingerDone()
                << check(u"a tap outside ends the selection"_s, [this] { return textSelection().isEmpty(); })
                << wait(600) << fingerTaps(u"Tonleiter"_s, 3) << fingerDone()
                << check(u"triple tap: the whole one-line title selected at the third touch"_s, [this, title] {
                       return m_atPress == title && textSelection() == title && menuShown();
                   })
                << tap(u"^Kopieren$"_s)
                << check(u"copied the whole title"_s, [this, title] {
                       return QGuiApplication::clipboard()->text() == title && !menuShown();
                   })
                << wait(600) << fingerTaps(QString(), 1, 3) << fingerDone()
                << key(Qt::Key_Return, u"Enter: to the first hint"_s)
                << type(hint) << wait(600)
                << act(u"the hint field"_s, [this] { m_textField = u"edit:^Hinweis$"_s; })
                << fingerTaps(u"Metronom"_s, 1) << fingerDone()
                << check(u"a tap puts the cursor into \"Metronom\", nothing selected"_s,
                         [cursorIn, this] { return cursorIn(u"Metronom"_s) && !menuShown(); })
                << wait(600) << fingerTaps(u"Metronom"_s, 2) << fingerDone()
                << check(u"double tap: \"Metronom\" selected, handles and menu"_s, [this] {
                       return m_atPress == u"Metronom"_s && textSelection() == u"Metronom"_s
                              && !handlePoint(true).isNull()
                              && menuItems().startsWith(u"Ausschneiden, Kopieren"_s);
                   })
                << check(u"the hint's handles sit exactly on \"Metronom\" (its own padding included)"_s,
                         [this] { return handlesOnWord(u"Metronom"_s); })
                << tap(u"^Ausschneiden$"_s)
                << check(u"cut \"Metronom\": gone from the hint, in the clipboard"_s, [this, hintAfterCut] {
                       return QGuiApplication::clipboard()->text() == u"Metronom"_s
                              && textPlain() == hintAfterCut && !menuShown();
                   })
                << wait(600) << fingerTaps(u"langsam"_s, 3) << fingerDone()
                << check(u"triple tap in the wrapped one-line hint: the whole hint selected"_s, [this, hintAfterCut] {
                       return m_atPress == hintAfterCut && textSelection() == hintAfterCut && menuShown();
                   })
                << wait(600) << fingerTaps(QString(), 1, 3) << fingerDone()
                << wait(600) << fingerTaps(QString(), 1, 3) << fingerDone()
                << check(u"a tap on the cursor at the end: Einsetzen"_s, [this] {
                       return menuItems().contains(u"Einsetzen"_s);
                   })
                << tap(u"^Einsetzen$"_s)
                << check(u"pasted at the end of the hint"_s, [this, hintAfterCut] {
                       return textPlain() == hintAfterCut + u"Metronom"_s && !menuShown();
                   })
                << tap(u"^Abbrechen$"_s) << gone(u"^Weitere Aufgabe$"_s)
                << act(u"remove the coupling again"_s, [this] {
                       m_data->remove(u"coupling"_s, m_text);
                       m_textField = u"edit:^Notiz$"_s;
                   });
    }
#endif
    // Practice book: long texts on a phone. A hint longer than its line wraps and the field
    // grows (it stays one hint, Enter goes on); a title stays one line: without the focus it
    // shows its start, and a finger wiping sideways moves the text and leaves the cursor
    {
        const QString longTitle = u"UI-Konzert für zwei Violinen in d-Moll, zweiter Satz, mit allen Wiederholungen und der langen Kadenz der Ausgabe von 1962"_s;
        const QString longHint = u"Takt 17 bis 24 erst ganz langsam mit dem Metronom auf 60, dann jeden Tag zwei Striche schneller, "
                                 "auf die Bogeneinteilung im zweiten Takt achten und die Wiederholung leiser spielen"_s;
        const auto rectOf = [this](int pos) {
            QRectF r(-1000, 0, 0, 0);
            if (QQuickItem *t = textItem())
                QMetaObject::invokeMethod(t, "positionToRectangle", Q_RETURN_ARG(QRectF, r), Q_ARG(int, pos));
            return r;
        };
        const auto startShown = [this, rectOf] { return textItem() && rectOf(0).x() >= 0; };
        const auto endShown = [this, rectOf] {
            QQuickItem *t = textItem();
            return t && rectOf(t->property("length").toInt()).x() <= t->width();
        };
        const auto at = [this](qreal part) {
            QQuickItem *t = textItem();
            return t ? t->mapToScene(QPointF(t->width() * part, t->height() / 2)) : QPointF();
        };
        Case &c = add(u"tasks-long-texts"_s, u"tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start"_s);
        c.steps << act(u"couple the student of the running lesson"_s, [this] {
                       m_membership = runningMembership();
                       const QString student = m_data->get(u"membership"_s, m_membership).value(u"student_id"_s).toString();
                       m_text = m_data->create(u"coupling"_s, { { u"student_id"_s, student },
                                                                { u"created"_s, m_data->today() } });
                       m_textField = u"edit:^Aufgabe$"_s;
                   })
                << tab(u"Stundenplan"_s)
                << tap(u"^Aufgaben$"_s, u"the running lesson offers tasks instead of a note"_s)
                << see(u"^Weitere Aufgabe$"_s)
                << type(longTitle) << wait(400)
                << check(u"the title stays one line: while typing its end is shown, its start is not"_s,
                         [startShown, endShown] { return endShown() && !startShown(); });
        for (int i = 0; i < 6; ++i)
            c.steps << fingerDrag([at] { return at(0.15); }, [at] { return at(0.9); }, 250) << fingerDone() << wait(150);
        c.steps << check(u"wiped to the right: the start is shown, the cursor is still at the end"_s, [this, startShown, endShown, longTitle] {
                       QQuickItem *t = textItem();
                       return t && startShown() && !endShown() && t->property("cursorPosition").toInt() == longTitle.size()
                              && t->property("selectedText").toString().isEmpty();
                   });
        for (int i = 0; i < 6; ++i)
            c.steps << fingerDrag([at] { return at(0.9); }, [at] { return at(0.15); }, 250) << fingerDone() << wait(150);
        c.steps << check(u"wiped to the left: the end is shown again"_s, [startShown, endShown] { return endShown() && !startShown(); })
                << key(Qt::Key_Return, u"Enter: to the first hint"_s)
                << act(u"the hint field"_s, [this] { m_textField = u"edit:^Hinweis$"_s; })
                << type(longHint) << wait(400)
                << check(u"the hint wraps: several lines in a taller field, start and end both in it"_s, [this, rectOf, longHint] {
                       QQuickItem *t = textItem();
                       if (!t)
                           return false;
                       const QRectF first = rectOf(0);
                       const QRectF last = rectOf(longHint.size());
                       return t->height() > 2.5 * first.height() && last.y() > first.y() + first.height() / 2
                              && first.x() >= 0 && last.x() <= t->width() && last.y() + last.height() <= t->height() + 1;
                   })
                << snap(u"tasks-hint-wrapped"_s)
                << key(Qt::Key_Return, u"Enter in a hint that wraps: the next hint, no line break"_s)
                << type(u"UI-zweiter Hinweis"_s)
                << act(u"the title field"_s, [this] { m_textField = u"edit:^Aufgabe$"_s; })
                << tap(u"edit:^Aufgabe$"_s, u"the focus goes to the title"_s) << wait(300)
                << tap(u"edit:^Hinweis$"_s, u"and away again"_s) << wait(300)
                << check(u"without the focus the title shows its start"_s, [startShown] { return startShown(); })
                << tap(u"^Speichern$"_s) << gone(u"^Weitere Aufgabe$"_s)
                << check(u"title and both hints are stored whole"_s, [this, longTitle, longHint] {
                       const QVariantList list = m_data->tasksOn(m_membership, m_data->today());
                       return list.size() == 1 && list.at(0).toMap().value(u"title"_s).toString() == longTitle
                              && list.at(0).toMap().value(u"hints"_s).toStringList() == QStringList { longHint, u"UI-zweiter Hinweis"_s };
                   })
                << act(u"remove the task and the coupling again"_s, [this] {
                       for (const QVariant &v : m_data->tasksOn(m_membership, m_data->today()))
                           m_data->deleteTask(v.toMap().value(u"id"_s).toString(), false);
                       m_data->remove(u"coupling"_s, m_text);
                       m_textField = u"edit:^Notiz$"_s;
                   });
    }

    // Long texts on the cards of a student are shown whole: the private note of a lesson with
    // tasks (it was one line, cut), and the heading of a note's block (it was cut too)
    {
        const QString privateNote = u"UI-Privat: Streichernoten mitbringen, vor allem die Stellen mit den Achteln, und an das Programmheft denken\nUI-Privat zweite Zeile"_s;
        const QString heading = u"UI-Überschrift eines Blocks, die so lang ist, dass sie auch auf einem Tablet nicht in eine einzige Zeile passt, "
                                "weil sie einfach immer weitergeht und noch ein paar Wörter mehr hat als nötig"_s;
        auto ids = std::make_shared<QStringList>();
        Case &c = add(u"card-long-texts"_s, u"student page: a long private note and a long block heading wrap instead of being cut"_s);
        c.steps << act(u"coupled, tasks and a private note today, a note with blocks a week ago"_s, [this, ids, privateNote, heading] {
                       m_membership = runningMembership();
                       const QString student = m_data->get(u"membership"_s, m_membership).value(u"student_id"_s).toString();
                       m_text = m_data->create(u"coupling"_s, { { u"student_id"_s, student }, { u"created"_s, m_data->today() } });
                       m_data->saveTasks(m_membership, m_data->today(),
                                         { QVariantMap { { u"title"_s, u"UI-Lange Texte"_s } } }, false);
                       ids->clear();
                       *ids << m_data->addNote(m_membership, m_data->today(), privateNote, false);
                       const QString before = QDate::fromString(m_data->today(), Qt::ISODate).addDays(-7).toString(Qt::ISODate);
                       *ids << m_data->addNote(m_membership, before,
                                               heading + u"\nUI-Zeile zwei\nUI-Zeile drei\n\nUI-Block zwei\nUI-noch eine Zeile"_s, false);
                   })
                << openStudent(u"Lena Muster"_s)
                << see(u"^Privat: UI-Privat: Streichernoten"_s)
                << check(u"the private note is there whole, on several lines"_s, [this] {
                       Node n;
                       return find(u"^Privat: UI-Privat: Streichernoten"_s, &n) && n.name.contains(u"Programmheft denken"_s)
                              && n.name.contains(u"UI-Privat zweite Zeile"_s) && n.rect.height() > 24;   // one line is about 16
                   })
                << see(u"^UI-Überschrift eines Blocks.*, noch 2 Zeilen$"_s)
                << check(u"the block's heading wraps: its row is taller than one line"_s, [this] {
                       Node n;
                       return find(u"^UI-Überschrift eines Blocks.*, noch 2 Zeilen$"_s, &n) && n.full.height() > 44;
                   })
                << snap(u"card-long-texts"_s)
                << act(u"remove everything again"_s, [this, ids] {
                       for (const QVariant &v : m_data->tasksOn(m_membership, m_data->today()))
                           m_data->deleteTask(v.toMap().value(u"id"_s).toString(), false);
                       for (const QString &id : *ids)
                           m_data->deleteNote(id, false);
                       m_data->remove(u"coupling"_s, m_text);
                   })
                << backIfThere(u"^Schüler$"_s);
    }

    // Practice book: the student's sheet. Not coupled: the Nextcloud of the sync is needed
    // (none in the test). Coupled: the QR code, the link, the switches; ending asks first
    {
        Case &c = add(u"booklet-sheet"_s, u"practice book sheet: QR code of a coupled student, ending asks first"_s);
        c.steps << act(u"the student of the running lesson"_s, [this] {
                       m_membership = runningMembership();
                       m_other = m_data->get(u"membership"_s, m_membership).value(u"student_id"_s).toString();
                       QMetaObject::invokeMethod(m_nav, "showBooklet", Q_ARG(QString, m_other));
                   })
                << see(u"^Koppeln$"_s)
                << check(u"no Nextcloud in the test: coupling is not offered"_s, [this] {
                       for (QObject *o : m_window->findChildren<QObject *>())
                           if (o->property("text").toString() == u"Koppeln"_s && o->property("visible").toBool())
                               return !o->property("enabled").toBool();
                       return false;
                   })
                << tap(u"^Schließen$"_s) << gone(u"^Koppeln$"_s)
                << act(u"coupled (as another device of the teacher would sync it)"_s, [this] {
                       m_text = m_data->create(u"coupling"_s, {
                           { u"student_id"_s, m_other }, { u"server"_s, u"https://cloud.example.org"_s },
                           { u"folder"_s, u"Qupil Übeheft/uitest"_s }, { u"share_id"_s, u"1"_s },
                           { u"token"_s, u"UiTestToken123"_s }, { u"password"_s, u"Qp-7UiTestPassword"_s },
                           { u"key"_s, QString::fromLatin1(QByteArray(32, '\x05').toBase64()) },
                           { u"created"_s, m_data->today() } });
                       QMetaObject::invokeMethod(m_nav, "showBooklet", Q_ARG(QString, m_other));
                   })
                << see(u"^QR-Code für Qupil Üben$"_s)
                << see(u"^(Stattdessen Link schicken|Kopplungslink in Zwischenablage kopieren)$"_s)
                << see(u"^Rückmeldung zu Aufgaben$"_s)
                << snap(u"booklet-sheet"_s)
                << tap(u"^Kopplung beenden$"_s) << see(u"^Abbrechen$"_s)
                << tap(u"^Abbrechen$"_s, u"cancel ending (in the sheet, not the sheet's own Cancel)"_s)
                << check(u"still coupled"_s, [this] { return m_data->isCoupled(m_other); })
                << tap(u"^Kopplung beenden$"_s) << see(u"^Abbrechen$"_s)
                << act(u"confirm"_s, [this] {
                       // The second "Kopplung beenden" (the red one under the question)
                       for (QObject *o : m_window->findChildren<QObject *>()) {
                           if (o->property("kind").toString() == u"danger"_s && o->property("text").toString() == u"Kopplung beenden"_s
                               && o->property("visible").toBool()) {
                               QMetaObject::invokeMethod(o, "clicked");
                               break;
                           }
                       }
                   })
                << check(u"ended (without the Nextcloud: here, the next device with it ends the link)"_s,
                         [this] { return !m_data->isCoupled(m_other); })
                << check(u"not confirmed: the share id stays, the student is not deleted yet (D-33)"_s,
                         [this] { return m_data->linkMayRemain(m_other); })
                << see(u"^Koppeln$"_s)
                << tap(u"^Schließen$"_s)
                << act(u"remove the coupling record"_s, [this] { m_data->remove(u"coupling"_s, m_text); });
    }
    // Practice book: what the student asked stands on the card of the newest lesson, with
    // its date, until "Gelesen"; the sheet keeps all questions. The link button of the sheet
    // says what it did (on the desktop it copies; the message was hidden under the sheet)
    {
        Case &c = add(u"booklet-questions"_s, u"practice book: the student's questions on the lesson's card, \"Gelesen\" takes them away; link copied is said"_s);
        c.steps << act(u"coupled, a task today, three questions (one of them read already)"_s, [this] {
                       m_membership = runningMembership();
                       m_other = m_data->get(u"membership"_s, m_membership).value(u"student_id"_s).toString();
                       const qint64 now = Qupil::Clock::now().toMSecsSinceEpoch();
                       const qint64 day = 24LL * 3600 * 1000;
                       const QJsonArray questions {
                           QJsonObject { { u"id"_s, u"uiq1"_s }, { u"text"_s, u"UI-Frage alt"_s }, { u"at"_s, double(now - 3 * day) }, { u"read"_s, true } },
                           QJsonObject { { u"id"_s, u"uiq2"_s }, { u"text"_s, u"UI-Frage: Wie schnell soll ich üben?"_s }, { u"at"_s, double(now - day) } },
                           QJsonObject { { u"id"_s, u"uiq3"_s }, { u"text"_s, u"UI-Frage zwei"_s }, { u"at"_s, double(now) } },
                       };
                       m_text = m_data->create(u"coupling"_s, {
                           { u"student_id"_s, m_other }, { u"server"_s, u"https://cloud.example.org"_s },
                           { u"folder"_s, u"Qupil Üben/uitest-q"_s }, { u"share_id"_s, u"3"_s },
                           { u"token"_s, u"UiTestToken789"_s }, { u"password"_s, u"Qp-7UiTestPassword"_s },
                           { u"key"_s, QString::fromLatin1(QByteArray(32, '\x07').toBase64()) },
                           { u"created"_s, m_data->today() },
                           { u"questions"_s, QString::fromUtf8(QJsonDocument(questions).toJson(QJsonDocument::Compact)) } });
                       m_data->saveTasks(m_membership, m_data->today(),
                                         { QVariantMap { { u"title"_s, u"UI-Fragen-Aufgabe"_s } } }, false);
                   })
                << openStudent(u"Lena Muster"_s)
                << see(u"^Stunde vom .*: UI-Fragen-Aufgabe$"_s)
                << see(u"^Frage vom .*: UI-Frage: Wie schnell soll ich üben\\?$"_s) << see(u"^Frage vom .*: UI-Frage zwei$"_s)
                << check(u"the question read already is not on the card"_s, [this] { return !find(u"UI-Frage alt"_s); })
                << check(u"the pop-up of the lesson has the two unread ones"_s, [this] {
                       const QString summary = m_data->bookletSummary(m_other);
                       return summary.contains(u"UI-Frage zwei"_s) && summary.contains(u"Wie schnell"_s) && !summary.contains(u"UI-Frage alt"_s);
                   })
                << snap(u"booklet-questions"_s)
                // With a plan card above, "Gelesen" lay under the floating "Planung" button
                // and the tap opened the plan: the page scrolls it up first
                << act(u"scroll \"Gelesen\" clear of the floating buttons"_s, [this] {
                       QQuickItem *button = nullptr;
                       std::function<void(QQuickItem *)> walk = [&](QQuickItem *i) {
                           if (!button && i->objectName() == u"questionsRead"_s && i->isVisible())
                               button = i;
                           for (QQuickItem *c : i->childItems())
                               walk(c);
                       };
                       walk(m_window->contentItem());
                       for (QQuickItem *p = button ? button->parentItem() : nullptr; p; p = p->parentItem()) {
                           if (!p->inherits("QQuickFlickable"))
                               continue;
                           auto *content = p->property("contentItem").value<QQuickItem *>();
                           const qreal y = button->mapToItem(content, QPointF(0, 0)).y();
                           const qreal most = std::max<qreal>(0, p->property("contentHeight").toReal() - p->height());
                           p->setProperty("contentY", std::clamp<qreal>(y - 160, 0, most));
                           break;
                       }
                   })
                << wait(300)
                // The tick at the end of a question takes this question away, not the other one
                << tap(u"^Gelesen$"_s) << wait(400)
                << check(u"one question read, the other still open"_s, [this] { return m_data->openQuestions(m_other).size() == 1; })
                << tap(u"^Gelesen$"_s) << gone(u"^Frage vom .*: UI-Frage zwei$"_s)
                << wait(400)
                << check(u"all read, nothing lost, and the tap did not open the lesson's tasks"_s, [this] {
                       return m_data->openQuestions(m_other).isEmpty() && m_data->questions(m_other).size() == 3
                              && !find(u"^Weitere Aufgabe$"_s) && !find(u"^Gelesen$"_s);
                   })
                << check(u"the pop-up of the lesson leaves the read questions out"_s,
                         [this] { return !m_data->bookletSummary(m_other).contains(u"UI-Frage"_s); })
                << act(u"the student's sheet: all questions, with their dates"_s,
                       [this] { QMetaObject::invokeMethod(m_nav, "showBooklet", Q_ARG(QString, m_other)); })
                << see(u"^Kopplung beenden$"_s)
                << see(u"^Frage vom .*: UI-Frage alt$"_s) << see(u"^Frage vom .*: UI-Frage zwei$"_s)
                << act(u"the link button (without the system's share menu)"_s, [this] { m_app->setShareToClipboard(true); })
                << tap(u"^(Stattdessen Link schicken|Kopplungslink in Zwischenablage kopieren)$"_s)
                << see(u"^(Kopplungslink kopiert|Link kopiert – zum Einfügen in eine Nachricht)$"_s)
                << check(u"the message lies above the sheet, the link was handed on"_s, [this] {
                       QQuickItem *toast = m_window->findChild<QQuickItem *>(u"toast"_s);
                       if (!toast || !toast->isVisible() || !toast->parentItem() || !m_app->lastShared().contains(u"https://qupil.de/u#"_s))
                           return false;
                       for (QQuickItem *sibling : toast->parentItem()->childItems())
                           if (sibling != toast && sibling->isVisible() && sibling->z() >= toast->z())
                               return false;
                       return toast->parentItem()->inherits("QQuickOverlay");
                   })
                << snap(u"booklet-link-copied"_s)
                << act(u"sharing as usual again"_s, [this] { m_app->setShareToClipboard(false); })
                << tap(u"^Schließen$"_s) << gone(u"^Kopplung beenden$"_s)
                << backIfThere(u"^Schüler$"_s)
                << act(u"remove the task and the coupling again"_s, [this] {
                       for (const QVariant &v : m_data->tasksOn(m_membership, m_data->today()))
                           m_data->deleteTask(v.toMap().value(u"id"_s).toString(), false);
                       m_data->remove(u"coupling"_s, m_text);
                   });
    }
    // Practice book: which devices have the booklet. A device says so with its first upload
    // and says when the booklet is removed from it; the sheet shows how many and since when,
    // never whose (here the teacher sees in the lesson that scanning the code worked)
    {
        Case &c = add(u"booklet-devices"_s, u"practice book sheet: how many devices have the booklet, where it was removed, the last feedback"_s);
        auto second = std::make_shared<QString>();
        const auto devices = [this](const QVariantList &list) {
            return [this, list] { m_data->setCouplingDevices(m_other, list); };
        };
        const qint64 now = Qupil::Clock::now().toMSecsSinceEpoch();
        const qint64 day = 24LL * 3600 * 1000;
        const QVariantMap phone { { u"device"_s, u"uitestphone"_s }, { u"at"_s, double(now - 2 * day) }, { u"since"_s, double(now - 2 * day) } };
        const QVariantMap tablet { { u"device"_s, u"uitesttablet"_s }, { u"at"_s, double(now - day) }, { u"since"_s, double(now - day) } };
        QVariantMap tabletGone = tablet, phoneGone = phone;
        tabletGone.insert(u"left"_s, double(now));
        phoneGone.insert(u"left"_s, double(now));
        c.steps << act(u"coupled, no device has said anything yet"_s, [this] {
                       m_membership = runningMembership();
                       m_other = m_data->get(u"membership"_s, m_membership).value(u"student_id"_s).toString();
                       m_text = m_data->create(u"coupling"_s, {
                           { u"student_id"_s, m_other }, { u"server"_s, u"https://cloud.example.org"_s },
                           { u"folder"_s, u"Qupil Üben/uitest-d"_s }, { u"share_id"_s, u"4"_s },
                           { u"token"_s, u"UiTestToken456"_s }, { u"password"_s, u"Qp-7UiTestPassword"_s },
                           { u"key"_s, QString::fromLatin1(QByteArray(32, '\x09').toBase64()) },
                           { u"created"_s, m_data->today() } });
                       QMetaObject::invokeMethod(m_nav, "showBooklet", Q_ARG(QString, m_other));
                   })
                << see(u"^Noch kein Gerät verbunden\\.$"_s)
                << snap(u"booklet-devices-none"_s)
                << act(u"a phone took the code two days ago"_s, devices({ phone }))
                << see(u"^1 Gerät verbunden \\(seit .+\\)$"_s)
                << snap(u"booklet-devices-one"_s)
                << act(u"a tablet too, and a question came yesterday"_s, [this, phone, tablet, now, day] {
                       const QJsonArray questions { QJsonObject { { u"id"_s, u"uid1"_s }, { u"text"_s, u"UI-Frage vom Tablet"_s },
                                                                  { u"at"_s, double(now - day) } } };
                       m_data->update(u"coupling"_s, m_text,
                                      { { u"questions"_s, QString::fromUtf8(QJsonDocument(questions).toJson(QJsonDocument::Compact)) } });
                       m_data->setCouplingDevices(m_other, { phone, tablet });
                   })
                << see(u"^2 Geräte verbunden\\sLetzte Rückmeldung: .+$"_s)
                << snap(u"booklet-devices-two"_s)
                << act(u"the booklet is removed from the tablet"_s, devices({ phone, tabletGone }))
                << see(u"^1 Gerät verbunden \\(seit .+\\), auf 1 Gerät entfernt am .+\\sLetzte Rückmeldung: .+$"_s)
                << snap(u"booklet-devices-one-left"_s)
                << act(u"and from the phone"_s, devices({ phoneGone, tabletGone }))
                << see(u"^Auf allen Geräten entfernt \\(.+\\)\\. Sie können die Kopplung unten beenden\\.\\sLetzte Rückmeldung: .+$"_s)
                << check(u"the coupling stays until the teacher ends it"_s, [this] { return m_data->isCoupled(m_other); })
                << snap(u"booklet-devices-all-left"_s)
                // Coupled on another device of the teacher too, later and without uploads: what the
                // student may send through the first one can still be switched off (review round 7)
                << act(u"a second coupling, which takes no uploads"_s, [this, second, phone] {
                       *second = m_data->create(u"coupling"_s, {
                           { u"student_id"_s, m_other }, { u"server"_s, u"https://cloud.example.org"_s },
                           { u"folder"_s, u"Qupil Üben/uitest-e"_s }, { u"share_id"_s, u"5"_s },
                           { u"token"_s, u"UiTestToken457"_s }, { u"password"_s, u"Qp-7UiTestPassword"_s },
                           { u"key"_s, QString::fromLatin1(QByteArray(32, '\x0a').toBase64()) },
                           { u"created"_s, Qupil::Clock::today().addDays(1).toString(Qt::ISODate) }, { u"receives"_s, 0 } });
                       m_data->setCouplingDevices(m_other, { phone }, {}, m_text);
                   })
                << see(u"^1 Gerät verbunden \\(seit .+\\)\\sLetzte Rückmeldung: .+$"_s)
                << see(u"^Rückmeldung zu Aufgaben$"_s) << snap(u"booklet-devices-second"_s)
                << tap(u"^Rückmeldung zu Aufgaben$"_s, u"the teacher switches the feedback off"_s)
                << check(u"off in both"_s, [this, second] {
                       return m_data->get(u"coupling"_s, m_text).value(u"allow_feedback"_s).toInt() == 0
                              && m_data->get(u"coupling"_s, *second).value(u"allow_feedback"_s).toInt() == 0;
                   })
                << tap(u"^Schließen$"_s) << gone(u"^Kopplung beenden$"_s)
                << act(u"remove the couplings again"_s, [this, second] {
                       m_data->remove(u"coupling"_s, m_text);
                       m_data->remove(u"coupling"_s, *second);
                   });
    }
    // Practice book, plans of a coupled student: written as tasks (the tasks editor), saved as
    // plan blocks. After the lesson the covered blocks become tasks; a block marked private
    // goes into the note of the lesson instead, never to the student
    {
        Case &c = add(u"plan-tasks"_s, u"coupled: plan as tasks, then tasks from it with one block kept private"_s);
        c.steps << act(u"couple the student of the running lesson; a plan of an earlier lesson"_s, [this] {
                       m_membership = runningMembership();
                       const QString student = m_data->get(u"membership"_s, m_membership).value(u"student_id"_s).toString();
                       m_text = m_data->create(u"coupling"_s, { { u"student_id"_s, student }, { u"created"_s, m_data->today() } });
                       // (a date of its own: other tests' plans stay as they are)
                       m_other = m_data->savePlan(m_membership, {}, Qupil::Clock::today().addDays(-77).toString(Qt::ISODate),
                                                  u"**UI-Plan Bach**\nTakt 1 bis 8"_s, false, {});
                       QMetaObject::invokeMethod(m_nav, "editPlan", Q_ARG(QString, m_membership), Q_ARG(QString, m_other));
                   })
                << see(u"^Planung speichern$"_s) << see(u"^Weitere Aufgabe$"_s)
                << check(u"no private note and no kind in a plan"_s, [this] {
                       Node n;
                       return !find(u"^Private Notiz hinzufügen$"_s, &n) && !find(u"^Üben$"_s, &n);
                   })
                << tap(u"^Weitere Aufgabe$"_s) << type(u"UI-Plan Gespräch Leihinstrument"_s)
                << snap(u"plan-tasks"_s)
                << tap(u"^Planung speichern$"_s) << gone(u"^Weitere Aufgabe$"_s)
                << check(u"saved as plan blocks"_s, [this] {
                       return m_data->get(u"plan"_s, m_other).value(u"content"_s).toString()
                              == u"**UI-Plan Bach**\nTakt 1 bis 8\n\n**UI-Plan Gespräch Leihinstrument**"_s;
                   })
                << act(u"after the lesson: what was covered?"_s, [this] {
                       QMetaObject::invokeMethod(m_nav, "finishPlan", Q_ARG(QString, m_membership), Q_ARG(QString, m_other));
                   })
                << see(u"^Als Aufgaben speichern$"_s)
                << tap(u"^„UI-Plan Gespräch Leihinstrument“ privat halten$"_s, u"keep the talk private"_s)
                << snap(u"plan-tasks-private"_s)
                << tap(u"^Als Aufgaben speichern$"_s) << gone(u"^Als Aufgaben speichern$"_s)
                << check(u"one task with its hint; the private block in the note, not a task"_s, [this] {
                       const QString date = Qupil::Clock::today().addDays(-77).toString(Qt::ISODate);
                       const QVariantList list = m_data->tasksOn(m_membership, date);
                       bool note = false;
                       for (const QVariant &v : m_data->notes(m_membership))
                           if (v.toMap().value(u"date"_s).toString() == date
                               && v.toMap().value(u"content"_s).toString().contains(u"UI-Plan Gespräch Leihinstrument"_s))
                               note = true;
                       return note && list.size() == 1 && list.at(0).toMap().value(u"title"_s).toString() == u"UI-Plan Bach"_s
                              && list.at(0).toMap().value(u"hints"_s).toStringList() == QStringList { u"Takt 1 bis 8"_s };
                   })
                << act(u"remove tasks, note and coupling again"_s, [this] {
                       const QString date = Qupil::Clock::today().addDays(-77).toString(Qt::ISODate);
                       for (const QVariant &v : m_data->tasksOn(m_membership, date))
                           m_data->deleteTask(v.toMap().value(u"id"_s).toString(), false);
                       for (const QVariant &v : m_data->notes(m_membership))
                           if (v.toMap().value(u"content"_s).toString().contains(u"UI-Plan"_s))
                               m_data->deleteNote(v.toMap().value(u"id"_s).toString(), false);
                       for (const QVariant &v : m_data->plans(m_membership))
                           if (v.toMap().value(u"content"_s).toString().contains(u"UI-Plan"_s))
                               m_data->deletePlan(v.toMap().value(u"id"_s).toString(), false);
                       m_data->remove(u"coupling"_s, m_text);
                   });
    }
    // Coupled: "Edit before saving" opens the tasks editor with the covered blocks as new
    // tasks; only its Save makes them, and only then the plan is done
    {
        Case &c = add(u"plan-tasks-edit"_s, u"coupled: covered blocks into the tasks editor before saving"_s);
        c.steps << act(u"coupled, a plan of an earlier lesson"_s, [this] {
                       m_membership = runningMembership();
                       const QString student = m_data->get(u"membership"_s, m_membership).value(u"student_id"_s).toString();
                       m_text = m_data->create(u"coupling"_s, { { u"student_id"_s, student }, { u"created"_s, m_data->today() } });
                       m_other = m_data->savePlan(m_membership, {}, Qupil::Clock::today().addDays(-84).toString(Qt::ISODate),
                                                  u"**UI-Edit Etüde**\nNr. 3 langsam"_s, false, {});
                       QMetaObject::invokeMethod(m_nav, "finishPlan", Q_ARG(QString, m_membership), Q_ARG(QString, m_other));
                   })
                << tap(u"^Vor dem Speichern noch bearbeiten$"_s)
                << see(u"^Weitere Aufgabe$"_s)
                << check(u"nothing saved yet"_s, [this] {
                       return m_data->tasksOn(m_membership, Qupil::Clock::today().addDays(-84).toString(Qt::ISODate)).isEmpty()
                              && !m_data->get(u"plan"_s, m_other).isEmpty() && m_data->get(u"plan"_s, m_other).value(u"deleted"_s).toInt() == 0;
                   })
                << tap(u"^Speichern$"_s) << gone(u"^Weitere Aufgabe$"_s)
                << check(u"the task with its hint, the plan done"_s, [this] {
                       const QVariantList list = m_data->tasksOn(m_membership, Qupil::Clock::today().addDays(-84).toString(Qt::ISODate));
                       return list.size() == 1 && list.at(0).toMap().value(u"title"_s).toString() == u"UI-Edit Etüde"_s
                              && list.at(0).toMap().value(u"hints"_s).toStringList() == QStringList { u"Nr. 3 langsam"_s }
                              && (m_data->get(u"plan"_s, m_other).isEmpty()
                                  || m_data->get(u"plan"_s, m_other).value(u"deleted"_s).toInt() != 0);
                   })
                << act(u"remove the task and the coupling again"_s, [this] {
                       for (const QVariant &v : m_data->tasksOn(m_membership, Qupil::Clock::today().addDays(-84).toString(Qt::ISODate)))
                           m_data->deleteTask(v.toMap().value(u"id"_s).toString(), false);
                       m_data->remove(u"coupling"_s, m_text);
                   });
    }
    // A plan for next week (made on the day of the lesson): the schedule of this week shows
    // the clipboard at the student already, as long as the plan is for a coming lesson – also
    // next to a birthday (one sign used to hide the other)
    {
        const auto plannedNow = [this](const QString &membership) {
            if (!m_window)
                return false;
            for (QObject *o : m_window->findChildren<QObject *>(u"scheduleOverview"_s))
                if (o->property("planned").toStringList().contains(membership))
                    return true;
            return false;
        };
        // The rows of the schedule on the screen: whose they are (tablet: a student's row;
        // phone: a lesson's row, only lessons with one student) and whether the clipboard in
        // them is drawn. Walks the visual tree (delegates have no QObject parent)
        const auto rows = [this](bool clipboardOnly) {
            QStringList out;
            if (!m_window)
                return out;
            const auto map = [](const QVariant &v) {
                return v.canConvert<QJSValue>() ? v.value<QJSValue>().toVariant().toMap() : v.toMap();
            };
            // Only the schedule (the lesson or student shown beside it has plans too)
            QList<QQuickItem *> items;
            for (QObject *o : m_window->findChildren<QObject *>(u"scheduleOverview"_s))
                if (auto *item = qobject_cast<QQuickItem *>(o))
                    items << item;
            for (int i = 0; i < items.size(); ++i)
                items += items.at(i)->childItems();
            for (QQuickItem *item : std::as_const(items)) {
                // The clipboard (drawn), or its place in a row (the clipboard itself hidden)
                if (item->property("name").toString() != u"plan"_s || !item->parentItem())
                    continue;
                if (clipboardOnly ? !item->isVisible() : !item->parentItem()->isVisible())
                    continue;
                // The first row above it says whose it is
                for (QQuickItem *p = item->parentItem(); p; p = p->parentItem()) {
                    const QVariantMap data = map(p->property("modelData"));
                    if (data.contains(u"membership_id"_s)) {
                        out << data.value(u"membership_id"_s).toString();
                        break;
                    }
                    const QVariantList students = map(p->property("lesson")).value(u"students"_s).toList();
                    if (!students.isEmpty()) {
                        if (students.size() == 1)
                            out << students.first().toMap().value(u"membership_id"_s).toString();
                        break;
                    }
                }
            }
            return out;
        };
        const auto clipboardShown = [rows](const QString &membership) { return rows(true).contains(membership); };
        Case &c = add(u"plan-icon-coming"_s, u"a plan for next week shows in the schedule of this week, next to a birthday too"_s);
        c.steps << tab(u"Stundenplan"_s)
                << act(u"a student on the screen without a plan, with a birthday since the last lesson if there is one"_s, [this, rows] {
                       m_membership.clear();
                       bool birthday = false;
                       const QStringList shown = rows(false);
                       for (const QVariant &l : m_data->lessonsOn(Qupil::Clock::today().dayOfWeek() - 1)) {
                           const QVariantList students = l.toMap().value(u"students"_s).toList();
                           for (const QVariant &st : students) {
                               const QString m = st.toMap().value(u"membership_id"_s).toString();
                               if (!m_data->plans(m).isEmpty() || students.size() != 1 || !shown.contains(m))
                                   continue;
                               const QString student = m_data->membershipInfo(m).value(u"student_id"_s).toString();
                               const QString kind = m_data->birthdayNote(student).value(u"kind"_s).toString();
                               const bool has = kind == u"today"_s || kind == u"past"_s;
                               if (m_membership.isEmpty() || (has && !birthday)) {
                                   m_membership = m;
                                   birthday = has;
                               }
                           }
                       }
                       qInfo("plan-icon-coming: %s, birthday %d", qPrintable(m_membership), birthday);
                   })
                << check(u"no clipboard for that student yet"_s, [this, plannedNow, clipboardShown] {
                       return !m_membership.isEmpty() && !plannedNow(m_membership) && !clipboardShown(m_membership);
                   })
                // A birthday today as well (the cake used to hide the clipboard)
                << act(u"the student has a birthday today"_s, [this] {
                       const QString student = m_data->membershipInfo(m_membership).value(u"student_id"_s).toString();
                       m_oldBirthday = m_data->student(student).value(u"birthday"_s).toString();
                       m_data->update(u"student"_s, student, { { u"birthday"_s,
                                                          Qupil::Clock::today().addYears(-12).toString(Qt::ISODate) } });
                   })
                << check(u"the birthday shows"_s, [this] {
                       const QString student = m_data->membershipInfo(m_membership).value(u"student_id"_s).toString();
                       return m_data->birthdayNote(student).value(u"kind"_s).toString() == u"today"_s;
                   })
                << act(u"plan the lesson of next week"_s, [this] {
                       const QString next = m_data->nextLessonDate(m_membership, Qupil::Clock::today().toString(Qt::ISODate));
                       m_text = m_data->savePlan(m_membership, {}, next, u"UI-Test: Planung für nächste Woche"_s, false, {});
                   })
                << check(u"the clipboard shows in this week"_s, [this, plannedNow, clipboardShown] {
                       return !m_text.isEmpty() && plannedNow(m_membership) && clipboardShown(m_membership);
                   })
                << snap(u"plan-icon-coming"_s)
                << act(u"remove the plan and the birthday again"_s, [this] {
                       m_data->deletePlan(m_text, false);
                       m_data->update(u"student"_s, m_data->membershipInfo(m_membership).value(u"student_id"_s).toString(),
                                             { { u"birthday"_s, m_oldBirthday } });
                   })
                << check(u"the clipboard is gone"_s, [this, plannedNow, clipboardShown] {
                       return !plannedNow(m_membership) && !clipboardShown(m_membership);
                   });
    }
    // A piece for a student
    {
        Case &c = add(u"piece-new"_s, u"add a piece for a student"_s);
        c.steps << act(u"count"_s, [this] {
                       m_membership = runningMembership();
                       m_count = m_data->pieces(m_membership).size();
                   })
                << openStudent(u"Lena Muster"_s) << tap(u"^Werke$"_s) << tap(u"^Werk$"_s)
                << act(u"dump"_s, [this] { writeDump(u"screen-piece"_s); })
                << tap(u"edit:^Titel$"_s) << type(u"UI-Test-Menuett"_s)
                << tap(u"edit:^Komponist"_s) << type(u"Testkomponist"_s)
                << tap(u"^Speichern$"_s) << gone(u"edit:^Titel$"_s)
                << check(u"the piece is saved"_s, [this] { return m_data->pieces(m_membership).size() == m_count + 1; });
    }
    // The calendar of a date field in the lower part of an editor (iPad in landscape): it
    // has to be on the screen as a whole, every day reachable. Not on iOS yet: in the
    // simulator the calendar was not open after the test's tap (on the iPad it opens) – to
    // be found out first
#ifndef Q_OS_IOS
    {
        Case &c = add(u"date-calendar"_s, u"the calendar of a date field is on the screen as a whole"_s);
        const auto calendarInside = [this] {
            if (!m_window)
                return false;
            for (QObject *popup : m_window->findChildren<QObject *>(u"dateCalendar"_s)) {
                if (!popup->property("opened").toBool())
                    continue;
                // Where the calendar really is (the popup's y is only what it asked for)
                auto *content = popup->property("contentItem").value<QQuickItem *>();
                if (!content)
                    continue;
                const QRectF r = content->mapRectToScene(QRectF(0, 0, content->width(), content->height()));
                return r.height() > 100 && r.top() >= 0 && r.bottom() <= m_window->height()
                       && r.left() >= 0 && r.right() <= m_window->width();
            }
            return false;
        };
        c.steps << openStudent(u"Lena Muster"_s) << tap(u"^Werke$"_s) << tap(u"^Werk$"_s)
                << tap(u"^Start "_s) << check(u"the calendar for the start date: all of it on the screen"_s, calendarInside)
                << snap(u"date-calendar"_s)
                << key(Qt::Key_Escape, u"close the calendar"_s)
                << tap(u"^Abbrechen$"_s) << gone(u"edit:^Titel$"_s) << backIfThere(u"^Schüler$"_s);
    }
#endif
    // A new lesson (the editor's defaults): then it is in the schedule; removed again, so the
    // lesson running at 14:20 stays the same for the other cases
    {
        Case &c = add(u"lesson-new"_s, u"add a lesson from the schedule"_s);
        c.steps << act(u"remember the lessons"_s, [this] { m_lessons = allLessons(); })
                << tap(u"^Neu$"_s) << tap(u"menuitem:^Neuer Unterricht$"_s) << see(u"combobox:^Wochentag$"_s)
                << snap(u"lesson-new"_s)
                << tap(u"^Speichern$"_s) << gone(u"combobox:^Wochentag$"_s)
                << check(u"one lesson more"_s, [this] { return allLessons().size() == m_lessons.size() + 1; })
                << act(u"remove it again"_s, [this] {
                       for (const QString &id : allLessons())
                           if (!m_lessons.contains(id))
                               m_data->deleteLesson(id);
                   })
                << check(u"removed"_s, [this] { return allLessons().size() == m_lessons.size(); });
    }
    // Any length of lesson: type start and end and save right away (iOS: no Return, the
    // keyboard stays open; the times must still count)
    {
        Case &c = add(u"lesson-times"_s, u"a lesson of 11 minutes, times typed and saved at once"_s);
        c.steps << act(u"remember the lessons"_s, [this] { m_lessons = allLessons(); })
                << tap(u"^Neu$"_s) << tap(u"menuitem:^Neuer Unterricht$"_s) << see(u"combobox:^Wochentag$"_s)
                << tap(u"edit:^Start$"_s) << typeTime(u"11:00"_s)
                // Tab goes from the start to the end
                << act(u"press Tab"_s, [this] { sendKey(Qt::Key_Tab, u"\t"_s); })
                << check(u"the end has the focus"_s, [this] {
                       QQuickItem *focus = m_window ? m_window->activeFocusItem() : nullptr;
                       QAccessibleInterface *a = focus ? QAccessible::queryAccessibleInterface(focus) : nullptr;
                       return a && a->text(QAccessible::Name) == u"Ende"_s;
                   })
                // An end before the start cannot be saved: a hint, the editor stays
                << typeTime(u"10:30"_s) << see(u"^Das Ende muss nach dem Beginn liegen\\.$"_s)
                << snap(u"lesson-times-wrong"_s)
                << tap(u"^Speichern$"_s) << see(u"combobox:^Wochentag$"_s)
                << check(u"nothing saved"_s, [this] { return allLessons().size() == m_lessons.size(); })
                // Save put the focus into the end field: type the right end
                << typeTime(u"11:11"_s) << gone(u"^Das Ende muss nach dem Beginn"_s)
                << snap(u"lesson-times"_s)
                << tap(u"^Speichern$"_s) << gone(u"combobox:^Wochentag$"_s)
                << check(u"saved 11:00 to 11:11"_s, [this] {
                       for (const QString &id : allLessons()) {
                           if (m_lessons.contains(id))
                               continue;
                           const QVariantMap l = m_data->get(u"lesson"_s, id);
                           m_data->deleteLesson(id);
                           return l.value(u"start_time"_s).toString() == u"11:00"_s
                                  && l.value(u"end_time"_s).toString() == u"11:11"_s;
                       }
                       return false;
                   })
                << check(u"removed"_s, [this] { return allLessons().size() == m_lessons.size(); });
    }
    // Individual lessons on two days kept together: same notes, plans and pieces
    {
        Case &c = add(u"together"_s, u"two individual lessons of a student kept together"_s);
        c.steps << act(u"a second individual lesson for the running student, on Monday, with a note and a piece"_s, [this] {
                       m_membership = runningMembership();
                       m_cleanup.clear();
                       const QString student = m_data->get(u"membership"_s, m_membership).value(u"student_id"_s).toString();
                       const QString runningLesson = m_data->get(u"membership"_s, m_membership).value(u"lesson_id"_s).toString();
                       m_data->saveLesson({}, { { u"kind"_s, 1 }, { u"auto_name"_s, 1 }, { u"irregular"_s, false },
                                                { u"weekday"_s, 0 }, { u"start_time"_s, u"15:00"_s }, { u"end_time"_s, u"15:45"_s },
                                                { u"location"_s, u"Raum 20"_s } },
                                          { student });
                       const QString lesson = m_data->lastId();
                       m_cleanup << u"lesson:"_s + lesson;
                       m_other.clear();
                       for (const QVariant &v : m_data->togetherCandidates(student, runningLesson))
                           if (v.toMap().value(u"lesson_id"_s).toString() == lesson)
                               m_other = v.toMap().value(u"id"_s).toString();
                       const QString monday = Qupil::Clock::today().addDays(1 - Qupil::Clock::today().dayOfWeek()).toString(Qt::ISODate);
                       m_cleanup << u"note:"_s + m_data->addNote(m_other, monday, u"UI-Test: Notiz vom Montag"_s, false);
                       m_cleanup << u"piece:"_s + m_data->addPiece(m_other, { { u"title"_s, u"UI-Test-Werk vom Montag"_s },
                                                                               { u"state"_s, 1 } }, false);
                   })
                << check(u"the second lesson is there, not kept together yet"_s, [this] {
                       return !m_other.isEmpty() && m_data->together(m_membership).size() == 1;
                   })
                << openStudent(u"Lena Muster"_s)
                << see(u"^Zweimal Einzelunterricht pro Woche$"_s) << snap(u"together-offer"_s)
                << tap(u"button:^Gemeinsam führen$"_s)
                << check(u"kept together"_s, [this] { return m_data->together(m_membership).size() == 2; })
                << gone(u"^Zweimal Einzelunterricht pro Woche$"_s)
                << check(u"one entry in the lesson chooser, \"… · gemeinsam\""_s, [this] {
                       const QString student = m_data->get(u"membership"_s, m_membership).value(u"student_id"_s).toString();
                       const QVariantList choices = m_data->student(student).value(u"choices"_s).toList();
                       return std::any_of(choices.cbegin(), choices.cend(), [&](const QVariant &v) {
                           const QVariantMap c = v.toMap();
                           return c.value(u"ids"_s).toStringList().size() == 2 && c.value(u"togetherText"_s).toString().endsWith(u"gemeinsam"_s);
                       });
                   })
                << check(u"Tuesday shows Monday's note and piece"_s, [this] {
                       const auto has = [](const QVariantList &list, const QString &field, const QString &text) {
                           return std::any_of(list.cbegin(), list.cend(),
                                              [&](const QVariant &v) { return v.toMap().value(field).toString().contains(text); });
                       };
                       return has(m_data->notes(m_membership), u"content"_s, u"Notiz vom Montag"_s)
                              && has(m_data->pieces(m_membership), u"title"_s, u"UI-Test-Werk vom Montag"_s);
                   })
                << see(u"Notiz vom Montag"_s) << snap(u"together-student"_s)
                << check(u"the next lesson is Monday's; a plan for it belongs to Monday"_s, [this] {
                       const QString next = m_data->nextLessonDate(m_membership);
                       if (QDate::fromString(next, Qt::ISODate).dayOfWeek() != 1)
                           return false;
                       const QString plan = m_data->savePlan(m_membership, {}, next, u"UI-Test: Plan für Montag"_s, false, {});
                       m_cleanup << u"plan:"_s + plan;
                       return m_data->get(u"plan"_s, plan).value(u"membership_id"_s).toString() == m_other;
                   })
                << tap(u"^Unterricht wählen$"_s) << see(u"menuitem:^Beide Stunden gemeinsam führen$"_s)
                << snap(u"together-menu"_s)
                << tap(u"menuitem:^Beide Stunden gemeinsam führen$"_s)
                << check(u"separate again"_s, [this] { return m_data->together(m_membership).size() == 1; })
                << see(u"^Zweimal Einzelunterricht pro Woche$"_s)
                << check(u"Monday's note is Monday's again"_s, [this] {
                       const QVariantList notes = m_data->notes(m_membership);
                       return std::none_of(notes.cbegin(), notes.cend(), [](const QVariant &v) {
                           return v.toMap().value(u"content"_s).toString().contains(u"Notiz vom Montag"_s);
                       });
                   })
                << act(u"remove the lesson again"_s, [this] {
                       for (const QString &entry : std::as_const(m_cleanup)) {
                           const QString entity = entry.section(u':', 0, 0);
                           const QString id = entry.section(u':', 1);
                           if (entity == u"note"_s)
                               m_data->deleteNote(id, false);
                           else if (entity == u"plan"_s)
                               m_data->deletePlan(id, false);
                           else if (entity == u"piece"_s)
                               m_data->remove(u"piece"_s, id);
                       }
                       for (const QString &entry : std::as_const(m_cleanup))
                           if (entry.startsWith(u"lesson:"_s))
                               m_data->deleteLesson(entry.section(u':', 1));
                       m_cleanup.clear();
                   })
                << check(u"the student has one lesson again"_s, [this] {
                       const QString student = m_data->get(u"membership"_s, m_membership).value(u"student_id"_s).toString();
                       return m_data->togetherCandidates(student, {}).size() == 1;
                   });
    }
    // A second individual lesson for a student: the lesson editor offers to keep them together (on by default)
    {
        Case &c = add(u"together-new"_s, u"new lesson for a student who has one: kept together"_s);
        c.steps << act(u"remember the lessons"_s, [this] {
                       m_membership = runningMembership();
                       m_lessons = allLessons();
                   })
                << tap(u"^Neu$"_s) << tap(u"menuitem:^Neuer Unterricht$"_s) << see(u"combobox:^Wochentag$"_s)
                // In the editor the list does not always open at the first tap (iOS); before
                // taps on covered elements were refused, "Montag" of the day strip under the
                // editor was tapped instead and the case passed without choosing a day
                << openList(u"combobox:^Wochentag$"_s) << tap(u"^Montag$"_s)
                << check(u"Monday chosen"_s, [this] {
                       Node n;
                       return find(u"combobox:^Wochentag$"_s, &n) && n.item
                              && n.item->property("currentText").toString() == u"Montag"_s;
                   })
                << tap(u"^Schüler auswählen$"_s) << tap(u"edit:^Schüler suchen$"_s) << type(u"Lena"_s)
                // (iOS: the first tap may only close the keyboard)
                << tapUntil(u"^Muster, Lena"_s, u"^Gemeinsam mit Montag führen$|^Gemeinsam mit Dienstag führen$"_s)
                << act(u"dump"_s, [this] { writeDump(u"screen-together-new"_s); })
                << snap(u"together-new"_s)
                << tap(u"^Speichern$"_s) << gone(u"combobox:^Wochentag$"_s)
                << check(u"kept together with the running lesson"_s, [this] { return m_data->together(m_membership).size() == 2; })
                << act(u"remove it again"_s, [this] {
                       for (const QString &id : allLessons())
                           if (!m_lessons.contains(id))
                               m_data->deleteLesson(id);
                   })
                << check(u"removed"_s, [this] { return allLessons().size() == m_lessons.size(); })
                << check(u"the running lesson on its own again"_s, [this] { return m_data->together(m_membership).size() == 1; });
    }
    // A reminder
    {
        Case &c = add(u"reminder-new"_s, u"add a reminder"_s);
        c.steps << act(u"count"_s, [this] { m_count = m_data->reminders().size(); })
                << tab(u"Mehr"_s) << tap(u"^Erinnerungen"_s) << tap(u"^Hinzufügen$"_s)
                << act(u"dump"_s, [this] { writeDump(u"screen-reminder"_s); })
                << tap(u"edit:"_s, u"tap the first field"_s) << type(u"UI-Test-Erinnerung"_s)
                << tap(u"^Speichern$"_s) << gone(u"^Speichern$"_s)
                << check(u"the reminder is saved"_s, [this] { return m_data->reminders().size() == m_count + 1; })
                << see(u"^UI-Test-Erinnerung"_s);
    }
    // Many reminders at once: the window stays on the screen, its content scrolls and "OK" can be
    // tapped (OP-89)
    {
        Case &c = add(u"reminders-many"_s, u"more reminders at once than the screen holds"_s);
        c.steps << act(u"fifteen reminders more"_s, [this] {
                       for (int i = 1; i <= 15; ++i)
                           m_cleanup << m_data->create(u"reminder"_s, { { u"text"_s, u"UI-Viele Erinnerungen %1"_s.arg(i) }, { u"mode"_s, 0 } });
                       ReminderAlert::instance()->showAll();
                   })
                << see(u"^OK$"_s) << snap(u"reminders-many"_s)
                << check(u"OK is on the screen"_s, [this] {
                       Node ok;
                       return find(u"^OK$"_s, &ok) && ok.item
                              && QRectF(QPointF(0, 0), QSizeF(m_window->size()))
                                     .contains(ok.item->mapRectToScene(QRectF(0, 0, ok.item->width(), ok.item->height())));
                   })
                << tap(u"^OK$"_s) << gone(u"^OK$"_s)
                << act(u"remove them again"_s, [this] {
                       for (const QString &id : std::as_const(m_cleanup))
                           m_data->remove(u"reminder"_s, id);
                       m_cleanup.clear();
                   });
    }
    // Plan for an ensemble from its lesson view: "Plan for everybody" saves one plan for
    // all its students; the lesson view shows it once ("Planned for … · for everybody")
    {
        Case &c = add(u"lesson-plan-for-all"_s, u"plan for a whole ensemble from the lesson view"_s);
        c.steps << tab(u"Stundenplan"_s)
                << act(u"the ensemble later today"_s, [this] {
                       m_other.clear();
                       for (const QVariant &v : m_data->lessonsOn(Qupil::Clock::today().dayOfWeek() - 1))
                           if (v.toMap().value(u"name"_s).toString().contains(u"Streicherensemble"_s))
                               m_other = v.toMap().value(u"id"_s).toString();
                   })
                << check(u"there is an ensemble today with students"_s, [this] {
                       return !m_other.isEmpty() && m_data->lesson(m_other).value(u"students"_s).toList().size() > 1;
                   })
                << tap(u"Streicherensemble"_s) << see(u"^Planung für alle$"_s) << snap(u"lesson-plan-button"_s)
                << tap(u"^Planung für alle$"_s) << see(u"^Planung speichern$"_s)
                << tap(u"edit:^Notiz$"_s) << type(u"UI-Test: Ensembleprobe Takt 1–16"_s)
                << snap(u"lesson-plan-editor"_s)
                << tap(u"^Planung speichern$"_s) << gone(u"^Planung speichern$"_s)
                << check(u"every student of the ensemble has the plan, saved together"_s, [this] {
                       QString key;
                       const QVariantList students = m_data->lesson(m_other).value(u"students"_s).toList();
                       for (const QVariant &st : students) {
                           bool found = false;
                           for (const QVariant &p : m_data->plans(st.toMap().value(u"membership_id"_s).toString())) {
                               const QVariantMap plan = p.toMap();
                               if (!plan.value(u"content"_s).toString().contains(u"UI-Test: Ensembleprobe"_s))
                                   continue;
                               const QString k = plan.value(u"group_key"_s).toString();
                               if (k.isEmpty() || (!key.isEmpty() && k != key))
                                   return false;
                               key = k;
                               found = true;
                           }
                           if (!found)
                               return false;
                       }
                       return !students.isEmpty();
                   })
                << wait(500) << snap(u"lesson-plan-shared"_s)
                << check(u"the lesson view shows it once, for everybody"_s, [this] {
                       // (its label is plain text, outside the accessible tree)
                       for (QObject *o : m_window->findChildren<QObject *>()) {
                           if (o->property("lessonId").toString() != m_other || !o->property("shared").isValid())
                               continue;
                           QVariant v = o->property("shared");
                           const QVariantMap shared = v.canConvert<QJSValue>() ? v.value<QJSValue>().toVariant().toMap() : v.toMap();
                           if (shared.value(u"kind"_s).toString() == u"plan"_s)
                               return true;
                       }
                       return false;
                   })
                << act(u"remove the plan again"_s, [this] {
                       for (const QVariant &st : m_data->lesson(m_other).value(u"students"_s).toList())
                           for (const QVariant &p : m_data->plans(st.toMap().value(u"membership_id"_s).toString()))
                               if (p.toMap().value(u"content"_s).toString().contains(u"UI-Test: Ensembleprobe"_s))
                                   m_data->deletePlan(p.toMap().value(u"id"_s).toString(), false);
                   })
                << backIfThere(u"^Zurück$"_s);
    }
    // A reminder only for one lesson: the ensemble (from the lesson view), and one for an individual lesson
    {
        Case &c = add(u"lesson-reminder"_s, u"reminders for one lesson"_s);
        c.steps << act(u"the ensemble later today and the running lesson"_s, [this] {
                       m_membership = runningMembership();
                       m_other.clear();
                       m_cleanup.clear();
                       for (const QVariant &v : m_data->lessonsOn(Qupil::Clock::today().dayOfWeek() - 1))
                           if (v.toMap().value(u"name"_s).toString().contains(u"Streicherensemble"_s))
                               m_other = v.toMap().value(u"id"_s).toString();
                       m_count = m_data->reminders().size();
                   })
                << check(u"there is an ensemble today"_s, [this] { return !m_other.isEmpty(); })
                << tap(u"Streicherensemble"_s) << see(u"^Erinnerung einrichten$"_s) << snap(u"lesson-view"_s)
                << tap(u"^Erinnerung einrichten$"_s) << see(u"^Nur bei folgendem Unterricht erinnern$"_s)
                << tap(u"edit:"_s, u"tap the first field"_s) << type(u"UI-Test: Vorspiel besprechen"_s)
                << snap(u"lesson-reminder-editor"_s)
                // The page of lessons: by day, the bar of days, the search
                << tapUntil(u"^Unterricht$"_s, u"edit:^Schüler oder Unterricht suchen$"_s) << wait(300)
                << snap(u"lesson-picker"_s)
                << tap(u"^Freitag$"_s) << wait(300) << snap(u"lesson-picker-friday"_s)
                << tap(u"edit:^Schüler oder Unterricht suchen$"_s) << type(u"Lena"_s)
                << see(u"^Lena Muster · Di 14:00$"_s) << snap(u"lesson-picker-search"_s)
                << clearField() << type(u"Streicherensemble"_s)
                << tapUntilGone(u"^Streicherensemble · Di 17:00$"_s)
                << see(u"^Nur bei folgendem Unterricht erinnern$"_s)
                << tap(u"^Speichern$"_s) << gone(u"^Speichern$"_s)
                << check(u"saved for the ensemble (mode 3)"_s, [this] {
                       for (const QVariant &v : m_data->reminders()) {
                           const QVariantMap r = v.toMap();
                           if (r.value(u"text"_s).toString() == u"UI-Test: Vorspiel besprechen"_s) {
                               m_cleanup << r.value(u"id"_s).toString();
                               return r.value(u"mode"_s).toInt() == 3 && r.value(u"lesson_id"_s).toString() == m_other;
                           }
                       }
                       return false;
                   })
                << check(u"at the ensemble, not at the running individual lesson"_s, [this] {
                       const auto has = [](const QVariantMap &lesson) {
                           const QVariantList list = lesson.value(u"reminders"_s).toList();
                           return std::any_of(list.cbegin(), list.cend(), [](const QVariant &r) {
                               return r.toMap().value(u"text"_s).toString() == u"UI-Test: Vorspiel besprechen"_s;
                           });
                       };
                       const QString running = m_data->get(u"membership"_s, m_membership).value(u"lesson_id"_s).toString();
                       return has(m_data->lesson(m_other)) && !has(m_data->lesson(running));
                   })
                << see(u"^UI-Test: Vorspiel besprechen$"_s)
                << snap(u"lesson-view-reminder"_s)
                << act(u"a reminder only for the running individual lesson"_s, [this] {
                       const QString running = m_data->get(u"membership"_s, m_membership).value(u"lesson_id"_s).toString();
                       m_cleanup << m_data->create(u"reminder"_s, { { u"text"_s, u"UI-Test: nur im Einzelunterricht"_s }, { u"mode"_s, 3 },
                                                                    { u"lesson_id"_s, running }, { u"student_id"_s, QString() },
                                                                    { u"sound"_s, 0 } });
                   })
                << openStudent(u"Lena Muster"_s)
                << see(u"UI-Test: nur im Einzelunterricht$"_s)
                << gone(u"UI-Test: Vorspiel besprechen$"_s)
                << snap(u"student-lesson-reminder"_s)
                << act(u"remove them again"_s, [this] {
                       for (const QString &id : std::as_const(m_cleanup))
                           m_data->remove(u"reminder"_s, id);
                       m_cleanup.clear();
                   })
                << check(u"removed"_s, [this] { return m_data->reminders().size() == m_count; });
    }
    // Sheet music lent to a student: returned on the student's page, and undone
    {
        Case &c = add(u"loan-return"_s, u"return sheet music from the student's page"_s);
        c.steps << act(u"the running student's loan"_s, [this] {
                       m_membership = runningMembership();
                       const QString student = m_data->get(u"membership"_s, m_membership).value(u"student_id"_s).toString();
                       const QVariantList loans = m_data->loans(student);
                       m_other = loans.isEmpty() ? QString() : loans.first().toMap().value(u"id"_s).toString();
                       m_lessons = { loans.isEmpty() ? QString() : loans.first().toMap().value(u"title"_s).toString(),
                                     loans.isEmpty() ? QString() : loans.first().toMap().value(u"lent_since"_s).toString() };
                   })
                << check(u"the student has sheet music"_s, [this] { return !m_other.isEmpty(); })
                << openStudent(u"Lena Muster"_s)
                << tap(u"^Leihnoten$"_s)
                << see(u"^Zurückgegeben: "_s) << snap(u"loans"_s)
                << act(u"tap \"Zurückgegeben\" of the first one"_s, [this] {
                       Node node;
                       if (find(u"^Zurückgegeben: "_s + QRegularExpression::escape(m_lessons.value(0)) + u"$"_s, &node))
                           click(node.rect.center());
                   })
                << check(u"back in the library"_s, [this] {
                       return m_data->get(u"library_item"_s, m_other).value(u"lent_to"_s).toString().isEmpty();
                   })
                << see(u"ist zurück in der Bibliothek$"_s) << snap(u"loan-returned"_s)
                << tap(u"^Rückgängig$"_s)
                << check(u"lent again, from the same day"_s, [this] {
                       const QVariantMap item = m_data->get(u"library_item"_s, m_other);
                       const QString student = m_data->get(u"membership"_s, m_membership).value(u"student_id"_s).toString();
                       return item.value(u"lent_to"_s).toString() == student && item.value(u"lent_since"_s).toString() == m_lessons.value(1);
                   })
                << see(u"^Zurückgegeben: "_s);
    }
    // Birthdays and the data page open
    {
        Case &c = add(u"more-pages"_s, u"birthdays and data pages open"_s);
        c.steps << tab(u"Mehr"_s) << tap(u"^Geburtstage"_s) << see(u"geworden"_s)
                << tap(u"^Mehr$"_s, u"back to More"_s) << tap(u"^Einstellungen$"_s) << tap(u"^Daten und Backups"_s)
                << see(u"^Backup erstellen$"_s);
    }
    // Volume of the alert sounds: a slider, on iPad and iPhone the way to the system's setting
    {
        Case &c = add(u"alert-volume"_s, u"volume of alert sounds (iOS: hint to the system setting)"_s);
        c.steps << tab(u"Mehr"_s) << tap(u"^Einstellungen$"_s) << tap(u"^Hinweise und Klänge"_s)
                << see(u"^Meldung am Ende des Unterrichts"_s);
#ifdef Q_OS_IOS
        c.steps << see(u"^Die Lautstärke stellt das i(Pad|Phone) ein: Einstellungen › "_s)
                << gone(u"slider:^Lautstärke"_s);
#else
        c.steps << see(u"slider:^Lautstärke"_s) << gone(u"^Die Lautstärke stellt das "_s);
#endif
        c.steps << snap(u"alert-volume"_s);
    }
    // Last: a note left unsaved when Qupil quits (--ui-test-phase restart checks it)
    {
        Case &c = add(u"restart-prepare"_s, u"an unsaved note when Qupil quits"_s);
        c.keepScreen = true;
        c.steps << act(u"tuning tone at 442 Hz"_s, [this] { if (m_metronome) m_metronome->setProperty("pitch", 442); })
                << tap(u"^Notiz$"_s) << see(u"^Notiz speichern$"_s)
                << tap(u"edit:^Notiz$"_s) << type(u"Vor dem Neustart getippt"_s);
    }
}
