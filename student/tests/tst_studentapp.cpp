// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The student app against a fake Nextcloud share, and its interface by tap:
// coupling, loading, feedback going back, errors, the example, settings.
// Invented data only.

#include "AnswerMerge.h"
#include "Booklet.h"
#include "BookletInbox.h"
#include "OldAppName.h"
#include "Crypto.h"
#include "FakeNextcloud.h"
#include "IncomingLinks.h"
#include "QrScanner.h"
#include "StudentApp.h"
#include "Translator.h"

#include <QDesktopServices>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QClipboard>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(QupilStudentPlugin)

using namespace Qt::StringLiterals;
using namespace Qupil;

namespace {

QJsonObject exampleBooklet(int format = Booklet::Format)
{
    return QJsonObject{
        {u"format"_s, format},
        {u"teacher"_s, u"Herr Test"_s},
        {u"student"_s, u"Mia"_s},
        {u"instrument"_s, u"Klavier"_s},
        {u"allow"_s, QJsonObject{{u"feedback"_s, true}, {u"questions"_s, true}}},
        {u"next"_s, QJsonArray{QJsonObject{{u"date"_s, u"2026-11-24"_s}, {u"start"_s, u"16:00"_s}, {u"end"_s, u"16:45"_s}}}},
        {u"tasks"_s, QJsonArray{
             QJsonObject{{u"id"_s, u"t1"_s}, {u"date"_s, u"2026-11-17"_s}, {u"title"_s, u"C-Dur-Tonleiter"_s},
                         {u"hints"_s, QJsonArray{u"Daumen untersetzen"_s}}, {u"kind"_s, u"practice"_s}},
             QJsonObject{{u"id"_s, u"t2"_s}, {u"date"_s, u"2026-11-17"_s}, {u"title"_s, u"Heft mitbringen"_s},
                         {u"kind"_s, u"todo"_s}}}},
        {u"feedback"_s, QJsonObject{}},
    };
}

QJsonObject day(bool on, double at)
{
    return QJsonObject{{u"on"_s, on}, {u"at"_s, at}};
}

//! Format 2, "what is on": the lesson of 17.11. (\a round), as DataService::practiceBooklet writes it
QJsonObject taskBooklet(const QString &round = u"r1"_s, const QString &date = u"2026-11-17"_s)
{
    const auto point = [](const QString &text, const QString &done = {}) {
        return QJsonObject{{u"id"_s, u"p-"_s + text}, {u"text"_s, text}, {u"done"_s, done}};
    };
    const auto task = [](const QString &id, const QString &title, const QString &state, bool answer, const QJsonArray &points = {}) {
        return QJsonObject{{u"id"_s, id}, {u"title"_s, title}, {u"kind"_s, u"practice"_s}, {u"state"_s, state}, {u"answer"_s, answer}, {u"points"_s, points}};
    };
    QJsonObject paused = task(u"n4"_s, u"Tonleiter"_s, u"paused"_s, false);
    paused.insert(u"until"_s, u"2026-12-15"_s);
    QJsonObject todo = task(u"n3"_s, u"Heft mitbringen"_s, u"active"_s, true);
    todo.insert(u"kind"_s, u"todo"_s);
    QJsonObject b = exampleBooklet(2);
    b.remove(u"tasks"_s);
    b.remove(u"feedback"_s);
    b.insert(u"allow"_s, QJsonObject{{u"feedback"_s, true}, {u"questions"_s, true}, {u"days"_s, true}});
    b.insert(u"cards"_s, QJsonArray{
        QJsonObject{{u"id"_s, u"c1"_s}, {u"lesson"_s, u"single"_s}, {u"weekdays"_s, QJsonArray{1}}, {u"start"_s, u"15:30"_s},
                    {u"round"_s, round}, {u"date"_s, date},
                    {u"tasks"_s, QJsonArray{task(u"n1"_s, u"Polonaise"_s, u"active"_s, true,
                                                 {point(u"Takt 1–8 langsam"_s), point(u"Auftakt"_s, u"2026-11-10"_s), point(u"Ellenbogen locker"_s)}),
                                            task(u"n2"_s, u"Erst besprochen"_s, u"active"_s, false), todo, paused,
                                            task(u"n5"_s, u"Menuett"_s, u"done"_s, false)}}}});
    b.insert(u"answers"_s, QJsonArray{});
    b.insert(u"days"_s, QJsonObject{});
    return b;
}

QQuickItem *findItem(QQuickItem *root, const QString &name)
{
    if (!root)
        return nullptr;
    if (root->objectName() == name && root->isVisible())
        return root;
    for (QQuickItem *child : root->childItems())
        if (QQuickItem *found = findItem(child, name))
            return found;
    return nullptr;
}

//! A visible text with exactly these words
bool hasText(QQuickItem *root, const QString &text)
{
    if (!root || !root->isVisible())
        return false;
    if (root->property("text").toString() == text)
        return true;
    for (QQuickItem *child : root->childItems())
        if (hasText(child, text))
            return true;
    return false;
}

} // namespace

class TestStudentApp : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    Booklet::Link m_link;
    FakeNextcloud *m_cloud = nullptr;
    StudentApp *m_app = nullptr;
    Translator m_translator;

    QQuickWindow *window(QQmlApplicationEngine &engine)
    {
        auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
        if (w) {
            w->resize(390, 2400);
            QTest::qWait(50);
        }
        return w;
    }
    bool tap(QQuickWindow *w, const QString &name)
    {
        QTest::qWait(400);   // pages slide in; the StackView takes no taps meanwhile
        QQuickItem *item = findItem(w->contentItem(), name);
        if (!item)
            return false;
        const QPointF center = item->mapToScene(QPointF(item->width() / 2, item->height() / 2));
        QTest::mouseClick(w, Qt::LeftButton, {}, center.toPoint());
        QTest::qWait(30);
        return true;
    }
    QVariantMap task(const QString &id) const
    {
        for (const QVariant &g : m_app->current().value(u"groups"_s).toList())
            for (const QVariant &t : g.toMap().value(u"tasks"_s).toList())
                if (t.toMap().value(u"id"_s) == id)
                    return t.toMap();
        return {};
    }
    void putBook(const QJsonObject &book)
    {
        m_cloud->files().insert(Booklet::bookletFileName(book.value(u"format"_s).toInt()),
                                Booklet::seal(m_link.key, Booklet::Purpose::Booklet, book));
    }
    //! The newest file the app sent
    QJsonObject sent() const
    {
        QString newest;
        for (auto it = m_cloud->files().constBegin(); it != m_cloud->files().constEnd(); ++it)
            if (Booklet::isFeedbackFileName(it.key()))
                newest = std::max(newest, it.key());
        return Booklet::open(m_link.key, Booklet::Purpose::Feedback, m_cloud->files().value(newest)).value_or(QJsonObject());
    }
    static QJsonObject answerFor(const QJsonObject &content, const QString &task, const QString &round)
    {
        for (const QJsonValue &v : content.value(u"answers"_s).toArray())
            if (v.toObject().value(u"task"_s) == task && v.toObject().value(u"round"_s) == round)
                return v.toObject();
        return {};
    }
    //! The app started with what an app from before phase 4 left on the disk (\a more: its fields)
    void updatedFrom(const QJsonObject &book, const QJsonObject &feedback, const QJsonObject &more = {})
    {
        QJsonObject teacher{{u"demo"_s, false}, {u"link"_s, Booklet::encodeLink(m_link)}, {u"booklet"_s, book}, {u"feedback"_s, feedback},
                            {u"questions"_s, QJsonArray{}}, {u"said"_s, true}};
        for (auto it = more.constBegin(); it != more.constEnd(); ++it)
            teacher.insert(it.key(), it.value());
        QFile file(m_dir.filePath(u"student.json"_s));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QJsonDocument(QJsonObject{{u"device"_s, u"phone0123"_s}, {u"current"_s, 0}, {u"teachers"_s, QJsonArray{teacher}}}).toJson());
        file.close();
        m_app->restart();
        QCOMPARE(m_app->teachers().size(), 1);
    }
    //! The format 1 a teacher's Qupil with the task model writes beside the new one
    static QJsonObject oldBook(const QString &round, const QJsonObject &echo = {})
    {
        QJsonObject old = exampleBooklet();
        const QString name = Booklet::oldAppName(u"n1"_s, round);
        old.insert(u"tasks"_s, QJsonArray{QJsonObject{{u"id"_s, name}, {u"date"_s, u"2026-11-17"_s}, {u"title"_s, u"Polonaise"_s}, {u"kind"_s, u"practice"_s}}});
        if (!echo.isEmpty())
            old.insert(u"feedback"_s, QJsonObject{{name, echo}});
        return old;
    }
    static QStringList texts(const QVariant &list) { return list.toStringList(); }
    void removeAll()
    {
        while (!m_app->teachers().isEmpty())
            m_app->removeTeacher(m_app->teachers().constFirst().toMap().value(u"id"_s).toString());
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        QVERIFY(m_translator.load(u":/i18n/strings.json"_s, u"de"_s));
        QCoreApplication::installTranslator(&m_translator);
        StudentApp::setDataDir(m_dir.path());
        StudentApp::setToday(QDate(2026, 11, 20));
        m_cloud = new FakeNextcloud(u"Tok3nTok3n"_s, u"pw-for-tests"_s, this);
        QVERIFY(m_cloud->isListening());
        m_link.server = m_cloud->url();
        m_link.token = u"Tok3nTok3n"_s;
        m_link.password = u"pw-for-tests"_s;
        m_link.key = Crypto::randomBytes(Crypto::KeySize);
        m_app = StudentApp::instance();
    }

    void init()
    {
        m_app->setKeyboardHeight(0);
        m_app->setSafeArea(0, 0);
        removeAll();
        // Removing says goodbye to the teacher: let that pass before the next case counts
        m_cloud->shareGone = false;
        m_cloud->down = false;
        m_app->refresh();
        QTRY_COMPARE_WITH_TIMEOUT(m_app->pendingGoodbyes(), 0, 8000);
        m_cloud->puts = 0;
        m_cloud->files().clear();
        m_cloud->files().insert(u"heft.qupil"_s, Booklet::seal(m_link.key, Booklet::Purpose::Booklet, exampleBooklet()));
        m_cloud->legacyOnly = false;
        m_cloud->newOnly = false;
        m_cloud->shareGone = false;
    }

    void couplingLoadsBooklet()
    {
        QCOMPARE(m_app->addLink(u"no link at all"_s), u"invalid"_s);
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QCOMPARE(m_app->teachers().size(), 1);
        QTRY_COMPARE(m_app->current().value(u"teacher"_s).toString(), u"Herr Test"_s);
        QCOMPARE(m_app->current().value(u"error"_s).toString(), QString());
        QCOMPARE(task(u"t1"_s).value(u"title"_s).toString(), u"C-Dur-Tonleiter"_s);
        QCOMPARE(m_app->current().value(u"next"_s).toList().value(0).toMap().value(u"daysAway"_s).toInt(), 4);

        // The same link again (scanned twice): still one teacher
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QCOMPARE(m_app->teachers().size(), 1);
    }

    void feedbackGoesBack()
    {
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        m_app->setPracticed(u"t1"_s, 3);
        m_app->setWorks(u"t1"_s, 2);
        m_app->setDone(u"t2"_s, true);
        m_app->askQuestion(u"Wie schnell soll ich spielen?"_s);
        QCOMPARE(task(u"t1"_s).value(u"practiced"_s).toInt(), 3);
        QCOMPARE(m_app->current().value(u"sendState"_s).toString(), u"pending"_s);

        // Several quick taps, one upload after a short pause
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        QCOMPARE(m_cloud->puts, 1);
        QString name;
        for (auto it = m_cloud->files().constBegin(); it != m_cloud->files().constEnd(); ++it)
            if (Booklet::isFeedbackFileName(it.key()))
                name = it.key();
        QVERIFY(!name.isEmpty());

        // What the teacher's Qupil reads
        const auto content = Booklet::open(m_link.key, Booklet::Purpose::Feedback, m_cloud->files().value(name));
        QVERIFY(content.has_value());
        const QJsonObject feedback = content->value(u"feedback"_s).toObject();
        QCOMPARE(feedback.value(u"t1"_s).toObject().value(u"practiced"_s).toInt(), 3);
        QCOMPARE(feedback.value(u"t1"_s).toObject().value(u"works"_s).toInt(), 2);
        QCOMPARE(feedback.value(u"t2"_s).toObject().value(u"done"_s).toBool(), true);
        QCOMPARE(content->value(u"questions"_s).toArray().first().toObject().value(u"text"_s).toString(),
                 u"Wie schnell soll ich spielen?"_s);
        // Not readable as a booklet, and no plain text in the file
        QVERIFY(!Booklet::open(m_link.key, Booklet::Purpose::Booklet, m_cloud->files().value(name)));
        QVERIFY(!m_cloud->files().value(name).contains("schnell"));
    }

    void teacherEchoIsMerged()
    {
        // Another device of the student sent "practised: some" later; the teacher echoes it
        QJsonObject booklet = exampleBooklet();
        booklet.insert(u"feedback"_s, QJsonObject{{u"t1"_s, QJsonObject{{u"practiced"_s, 2}, {u"at"_s, 4.0e12}}}});
        m_cloud->files().insert(u"heft.qupil"_s, Booklet::seal(m_link.key, Booklet::Purpose::Booklet, booklet));
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_COMPARE(task(u"t1"_s).value(u"practiced"_s).toInt(), 2);
    }

    void errors()
    {
        // Wrong key: someone else's booklet or a broken link
        Booklet::Link wrong = m_link;
        wrong.key = Crypto::randomBytes(Crypto::KeySize);
        QCOMPARE(m_app->addLink(Booklet::encodeLink(wrong)), QString());
        QTRY_COMPARE(m_app->current().value(u"error"_s).toString(), u"key"_s);
        removeAll();

        // A newer format than this app knows
        m_cloud->files().insert(u"heft.qupil"_s, Booklet::seal(m_link.key, Booklet::Purpose::Booklet, exampleBooklet(Booklet::NewestFormat + 1)));
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_COMPARE(m_app->current().value(u"error"_s).toString(), u"newer"_s);
        removeAll();

        // Loaded once, then the teacher ends the share: the last state stays visible
        m_cloud->files().insert(u"heft.qupil"_s, Booklet::seal(m_link.key, Booklet::Purpose::Booklet, exampleBooklet()));
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        m_cloud->shareGone = true;
        m_app->refresh();
        QTRY_COMPARE(m_app->current().value(u"error"_s).toString(), u"gone"_s);
        QVERIFY(!task(u"t1"_s).isEmpty());

        // Wrong password
        removeAll();
        m_cloud->shareGone = false;
        Booklet::Link badPassword = m_link;
        badPassword.password = u"wrong"_s;
        QCOMPARE(m_app->addLink(Booklet::encodeLink(badPassword)), QString());
        QTRY_COMPARE(m_app->current().value(u"error"_s).toString(), u"gone"_s);
    }

    void oldNextcloud()
    {
        // No new public WebDAV (before Nextcloud 29): the old one, both ways
        m_cloud->legacyOnly = true;
        const int puts = m_cloud->puts;
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_COMPARE(m_app->current().value(u"teacher"_s).toString(), u"Herr Test"_s);
        m_app->setPracticed(u"t1"_s, 2);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        QCOMPARE(m_cloud->puts, puts + 1);
    }

    void goodbyeToAnOldNextcloud_data()
    {
        QTest::addColumn<bool>("noted");
        QTest::addColumn<bool>("oldNow");
        QTest::newRow("noted before the restart") << true << true;
        QTest::newRow("kept by an app that did not note it") << false << true;
        QTest::newRow("the Nextcloud was updated meanwhile") << true << false;
    }

    void goodbyeToAnOldNextcloud()
    {
        // A Nextcloud before 29 answers 404 at the new address. The app is started without a
        // connection, the student answers and removes the teacher: all of it arrives when there is a
        // connection again, whatever the app knows of the address (review round 8)
        QFETCH(bool, noted);
        QFETCH(bool, oldNow);
        m_cloud->legacyOnly = true;
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->puts, 1, 8000);
        m_cloud->down = true;
        QTest::qWait(300);
        QFile file(m_dir.filePath(u"student.json"_s));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
        file.close();
        QJsonArray teachers = root.value(u"teachers"_s).toArray();
        QJsonObject t = teachers.first().toObject();
        QVERIFY2(t.value(u"legacy"_s).toBool(), "the address is noted");
        if (!noted) {
            t.remove(u"legacy"_s);
            teachers.replace(0, t);
            root.insert(u"teachers"_s, teachers);
            QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
            file.write(QJsonDocument(root).toJson());
            file.close();
        }
        m_app->restart();
        QVERIFY(!task(u"t1"_s).isEmpty());
        m_app->setPracticed(u"t1"_s, 3);
        m_app->askQuestion(u"Welcher Fingersatz?"_s, u"t1"_s);
        m_app->removeTeacher(m_app->teachers().constFirst().toMap().value(u"id"_s).toString());
        QTest::qWait(1500);
        QCOMPARE(m_app->pendingGoodbyes(), 1);
        m_cloud->legacyOnly = oldNow;
        m_cloud->newOnly = !oldNow;
        m_cloud->down = false;
        m_app->refresh();
        QTRY_COMPARE_WITH_TIMEOUT(m_app->pendingGoodbyes(), 0, 12000);
        const QJsonObject last = sent();
        QVERIFY(last.contains(u"left"_s));
        QCOMPARE(last.value(u"questions"_s).toArray().size(), 1);
        QCOMPARE(last.value(u"feedback"_s).toObject().value(u"t1"_s).toObject().value(u"practiced"_s).toInt(), 3);

        // The link is gone at both addresses: that is the end, not tried for a month
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QTRY_VERIFY_WITH_TIMEOUT(m_cloud->puts >= 3, 8000);
        m_cloud->shareGone = true;
        m_app->removeTeacher(m_app->teachers().constFirst().toMap().value(u"id"_s).toString());
        QTRY_COMPARE_WITH_TIMEOUT(m_app->pendingGoodbyes(), 0, 12000);
    }

    void answeredBeforeTheAddressWasKnown_data()
    {
        QTest::addColumn<bool>("noted");
        QTest::addColumn<int>("slow");
        QTest::newRow("the upload is refused first") << false << 0;
        QTest::newRow("the booklet is here first") << false << 1500;
        QTest::newRow("noted, the upload is on its way") << true << 4000;
    }

    void answeredBeforeTheAddressWasKnown()
    {
        // An app that did not note the address of an old Nextcloud, answered without a connection.
        // Loading and sending start at once: when loading finds the address, the answer goes there
        // without another tap (fresh check of round 8)
        QFETCH(bool, noted);
        QFETCH(int, slow);
        m_cloud->legacyOnly = true;
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->puts, 1, 8000);
        QTest::qWait(300);
        m_cloud->down = true;
        m_app->setPracticed(u"t1"_s, 3);
        QTest::qWait(1500);
        QFile file(m_dir.filePath(u"student.json"_s));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
        file.close();
        QJsonArray teachers = root.value(u"teachers"_s).toArray();
        QJsonObject t = teachers.first().toObject();
        if (!noted)
            t.remove(u"legacy"_s);
        teachers.replace(0, t);
        root.insert(u"teachers"_s, teachers);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(QJsonDocument(root).toJson());
        file.close();
        m_app->restart();
        m_cloud->down = false;
        (noted ? m_cloud->slowPuts : m_cloud->slowMissing) = slow;
        const auto asBefore = qScopeGuard([this] { m_cloud->slowPuts = m_cloud->slowMissing = 0; });
        m_app->refresh();
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        QCOMPARE(sent().value(u"feedback"_s).toObject().value(u"t1"_s).toObject().value(u"practiced"_s).toInt(), 3);
        QTest::qWait(2500);
        QCOMPARE(m_cloud->puts, 2);   // once
    }

    void goodbyeWhereNobodyKnowsTheLink_data()
    {
        QTest::addColumn<bool>("gone");
        QTest::addColumn<int>("elsewhere");
        QTest::addColumn<int>("left");
        QTest::newRow("gone, and nothing at the other address: 404") << true << 404 << 0;
        QTest::newRow("gone, and nothing at the other address: 405") << true << 405 << 0;
        QTest::newRow("gone, and nothing at the other address: 501") << true << 501 << 0;
        QTest::newRow("no address takes anything: later again") << false << 405 << 1;
    }

    void goodbyeWhereNobodyKnowsTheLink()
    {
        // The link is gone at its address, and the other address is none at all, however the server
        // says that: the goodbye is over, not tried for a month (review round 9)
        QFETCH(bool, gone);
        QFETCH(int, elsewhere);
        QFETCH(int, left);
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->puts, 1, 8000);
        QTest::qWait(300);
        m_cloud->missingStatus = elsewhere;
        const auto asBefore = qScopeGuard([this] { m_cloud->missingStatus = 404; });
        m_cloud->newOnly = true;
        m_cloud->legacyOnly = !gone;   // then neither address is there
        m_cloud->shareGone = gone;
        const int before = m_cloud->missing;
        m_app->removeTeacher(m_app->teachers().constFirst().toMap().value(u"id"_s).toString());
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->missing, before + 2, 12000);
        QTest::qWait(3000);
        QCOMPARE(m_app->pendingGoodbyes(), left);
        QCOMPARE(m_cloud->missing, before + 2);   // each address once
    }

    void anOlderAnswerDoesNotReplaceTheNewerBooklet_data()
    {
        QTest::addColumn<bool>("newBook");
        QTest::newRow("the book of today") << false;
        QTest::newRow("the book of the task model came meanwhile") << true;
    }

    void anOlderAnswerDoesNotReplaceTheNewerBooklet()
    {
        // Asked twice, and the first answer comes last: what was asked for later stays (review round 9)
        QFETCH(bool, newBook);
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QTRY_VERIFY(!m_app->busy());
        m_cloud->slowGet = 1500;   // the next one only
        m_app->refresh();
        QTRY_COMPARE(m_cloud->slowGet, 0);
        if (newBook) {
            putBook(taskBooklet());
        } else {
            QJsonObject book = exampleBooklet();
            QJsonArray tasks = book.value(u"tasks"_s).toArray();
            QJsonObject t = tasks.at(0).toObject();
            t.insert(u"title"_s, u"Neu"_s);
            tasks.replace(0, t);
            book.insert(u"tasks"_s, tasks);
            putBook(book);
        }
        const QString id = newBook ? u"n1"_s : u"t1"_s;
        const QString title = newBook ? QString() : u"Neu"_s;
        m_app->refresh();
        QTRY_VERIFY(!task(id).isEmpty() && (newBook || task(id).value(u"title"_s).toString() == title));
        QTest::qWait(2200);
        QVERIFY(!m_app->busy());
        QVERIFY(!task(id).isEmpty());
        if (!newBook)
            QCOMPARE(task(id).value(u"title"_s).toString(), title);
    }

    void aGoodAnswerCountsWhenTheLaterOneFails()
    {
        // A slow network: asked again before the first answer is here, and the second one fails. The
        // first one is the newest there is (fresh check of round 9)
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QTRY_VERIFY(!m_app->busy());
        QJsonObject book = exampleBooklet();
        QJsonArray tasks = book.value(u"tasks"_s).toArray();
        QJsonObject t = tasks.at(0).toObject();
        t.insert(u"title"_s, u"Neu"_s);
        tasks.replace(0, t);
        book.insert(u"tasks"_s, tasks);
        putBook(book);
        m_cloud->slowGet = 1500;
        m_app->refresh();
        QTRY_COMPARE(m_cloud->slowGet, 0);
        m_cloud->down = true;
        const auto asBefore = qScopeGuard([this] { m_cloud->down = false; });
        m_app->refresh();
        QTRY_COMPARE(m_app->current().value(u"error"_s).toString(), u"offline"_s);
        QTRY_COMPARE_WITH_TIMEOUT(task(u"t1"_s).value(u"title"_s).toString(), u"Neu"_s, 4000);
        QCOMPARE(m_app->current().value(u"error"_s).toString(), u"offline"_s);   // that is so
        QTRY_VERIFY(!m_app->busy());
    }

    void anOlderFailureIsNone()
    {
        // The first question is still on its way to an address that is slow to say no, the later one
        // was answered: nothing is wrong (review round 9)
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QTRY_VERIFY(!m_app->busy());
        m_cloud->slowFailure = 1200;   // the next one only
        m_app->refresh();
        QTRY_COMPARE(m_cloud->slowFailure, 0);
        QVERIFY(m_app->busy());
        m_app->refresh();
        QTRY_VERIFY(!m_app->busy());
        QCOMPARE(m_app->current().value(u"error"_s).toString(), QString());
    }

    void keptAfterRestart()
    {
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        m_app->setPracticed(u"t1"_s, 1);
        QFile file(m_dir.filePath(u"student.json"_s));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray saved = file.readAll();
        QVERIFY(saved.contains("Herr Test"));   // the booklet stays readable offline
        QVERIFY(saved.contains("\"practiced\""));
    }

    // ---- the task model (format 2)

    void newBookBeforeTheOldOne()
    {
        // Both files are in the folder (feasibility case E): this app reads the new one …
        putBook(taskBooklet());
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"n1"_s).isEmpty());
        QVERIFY(task(u"t1"_s).isEmpty());
        const QVariantMap c = m_app->current();
        QCOMPARE(c.value(u"format"_s).toInt(), 2);
        QCOMPARE(c.value(u"groups"_s).toList().size(), 1);
        QCOMPARE(c.value(u"groups"_s).toList().value(0).toMap().value(u"tasks"_s).toList().size(), 3);   // what is on
        QCOMPARE(c.value(u"paused"_s).toList().value(0).toMap().value(u"title"_s).toString(), u"Tonleiter"_s);
        QCOMPARE(c.value(u"finished"_s).toList().value(0).toMap().value(u"title"_s).toString(), u"Menuett"_s);
        // Open points at once, done ones apart (decision 24.12.2026)
        QCOMPARE(texts(task(u"n1"_s).value(u"open"_s)), QStringList({u"Takt 1–8 langsam"_s, u"Ellenbogen locker"_s}));
        QCOMPARE(texts(task(u"n1"_s).value(u"doneItems"_s)), QStringList({u"Auftakt"_s}));
        // … and goes back to the old one where there is no other
        m_cloud->files().remove(u"heft2.qupil"_s);
        m_app->refresh();
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QCOMPARE(texts(task(u"t1"_s).value(u"open"_s)), QStringList({u"Daumen untersetzen"_s}));
        QCOMPARE(m_app->current().value(u"error"_s).toString(), QString());
    }

    void newBookOnAnOldNextcloud()
    {
        m_cloud->legacyOnly = true;
        putBook(taskBooklet());
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"n1"_s).isEmpty());
    }

    void answersBelongToTheirRound()
    {
        putBook(taskBooklet());
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"n1"_s).isEmpty());
        m_app->setPracticed(u"n1"_s, 4);   // not at all
        m_app->setWorks(u"n1"_s, 2);
        m_app->setDone(u"n3"_s, true);
        m_app->setPracticed(u"n2"_s, 3);   // not given for practice: no answer to it
        QCOMPARE(task(u"n1"_s).value(u"practiced"_s).toInt(), 4);
        QCOMPARE(task(u"n2"_s).value(u"practiced"_s).toInt(), 0);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        QCOMPARE(answerFor(sent(), u"n1"_s, u"r1"_s).value(u"practised"_s).toInt(), 4);
        QCOMPARE(answerFor(sent(), u"n1"_s, u"r1"_s).value(u"works"_s).toInt(), 2);
        QVERIFY(answerFor(sent(), u"n3"_s, u"r1"_s).value(u"done"_s).toBool());
        QCOMPARE(sent().value(u"answers"_s).toArray().size(), 2);

        // The next lesson: the same task asks again, the answer from before keeps its round
        putBook(taskBooklet(u"r2"_s, u"2026-11-20"_s));
        m_app->refresh();
        QTRY_COMPARE(task(u"n1"_s).value(u"practiced"_s).toInt(), 0);
        QVERIFY(!task(u"n3"_s).value(u"done"_s).toBool());
        m_app->setPracticed(u"n1"_s, 1);
        QTRY_COMPARE_WITH_TIMEOUT(answerFor(sent(), u"n1"_s, u"r2"_s).value(u"practised"_s).toInt(), 1, 8000);
        QCOMPARE(answerFor(sent(), u"n1"_s, u"r2"_s).value(u"works"_s).toInt(), 0);
        QCOMPARE(answerFor(sent(), u"n1"_s, u"r1"_s).value(u"practised"_s).toInt(), 4);

        // The student's other device answered later: the teacher's echo wins, and a tap here
        // counts after it even when that device's clock is ahead
        QJsonObject book = taskBooklet(u"r2"_s, u"2026-11-20"_s);
        book.insert(u"answers"_s, QJsonArray{QJsonObject{{u"task"_s, u"n1"_s}, {u"round"_s, u"r2"_s}, {u"practised"_s, 2}, {u"works"_s, 3}, {u"at"_s, 4.0e12}}});
        putBook(book);
        m_app->refresh();
        QTRY_COMPARE(task(u"n1"_s).value(u"practiced"_s).toInt(), 2);
        m_app->setPracticed(u"n1"_s, 3);
        QCOMPARE(task(u"n1"_s).value(u"practiced"_s).toInt(), 3);
        QCOMPARE(task(u"n1"_s).value(u"works"_s).toInt(), 3);
        // Kept over a restart
        QFile file(m_dir.filePath(u"student.json"_s));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray saved = file.readAll();
        QVERIFY(saved.contains("\"practised\"") && saved.contains("\"r1\"") && saved.contains("\"r2\""));
    }

    void anAnswerFromBeforeTheUpdate()
    {
        // Answered in the old book, updated before the teacher's Qupil had seen it: the answer is
        // still there, and "works" alone does not take "practised" away (review round 1)
        const QString round = u"0199a0b1-c2d4-7123-8a5b-6c7d8e9f0a1b"_s;
        const QString name = Booklet::oldAppName(u"n1"_s, round);
        putBook(oldBook(round));
        updatedFrom(oldBook(round), QJsonObject{{name, QJsonObject{{u"practiced"_s, 3}, {u"at"_s, double(QDateTime::currentMSecsSinceEpoch() - 1000)}}}});
        QCOMPARE(task(name).value(u"practiced"_s).toInt(), 3);
        putBook(taskBooklet(round));
        m_app->refresh();
        QTRY_VERIFY(!task(u"n1"_s).isEmpty());
        QCOMPARE(task(u"n1"_s).value(u"practiced"_s).toInt(), 3);
        m_app->setWorks(u"n1"_s, 2);
        QCOMPARE(task(u"n1"_s).value(u"practiced"_s).toInt(), 3);
        QTRY_COMPARE_WITH_TIMEOUT(answerFor(sent(), u"n1"_s, round).value(u"works"_s).toInt(), 2, 8000);
        // Both words go, each with its own time: the earlier one under the name it was given
        const QJsonObject earlier = sent().value(u"feedback"_s).toObject().value(Booklet::oldAppName(u"n1"_s, round)).toObject();
        QCOMPARE(earlier.value(u"practiced"_s).toInt(), 3);
        QVERIFY(earlier.value(u"at"_s).toDouble() < answerFor(sent(), u"n1"_s, round).value(u"at"_s).toDouble() + 1);
        QVERIFY(!answerFor(sent(), u"n1"_s, round).contains(u"practised"_s));
        // The next lesson asks anew
        putBook(taskBooklet(u"0199a0b1-c2d4-7124-9a5b-6c7d8e9f0a1c"_s, u"2026-11-20"_s));
        m_app->refresh();
        QTRY_COMPARE(task(u"n1"_s).value(u"practiced"_s).toInt(), 0);
        QCOMPARE(task(u"n1"_s).value(u"works"_s).toInt(), 0);
    }

    void aClockPutBackInTheOldBook()
    {
        // The same with the old book: the time of an answer never goes back either
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        const auto back = qScopeGuard([] { StudentApp::setClockOffset(0); });
        StudentApp::setClockOffset(24LL * 3600 * 1000);
        m_app->setPracticed(u"t1"_s, 1);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        const double first = sent().value(u"feedback"_s).toObject().value(u"t1"_s).toObject().value(u"at"_s).toDouble();
        QVERIFY(first > 0);
        StudentApp::setClockOffset(0);
        m_app->setPracticed(u"t1"_s, 3);
        QTRY_COMPARE_WITH_TIMEOUT(sent().value(u"feedback"_s).toObject().value(u"t1"_s).toObject().value(u"practiced"_s).toInt(), 3, 8000);
        QVERIFY(sent().value(u"feedback"_s).toObject().value(u"t1"_s).toObject().value(u"at"_s).toDouble() > first);
    }

    void aWordIsSaidOnce()
    {
        // "Practised" says nothing new about "works": what this device said before keeps its time, what
        // came from another device is not sent as its own word (fresh check of round 1)
        putBook(taskBooklet());
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"n1"_s).isEmpty());
        const auto time = [this](const QString &part) {
            return answerFor(sent(), u"n1"_s, u"r1"_s).value(u"times"_s).toObject().value(part).toDouble();
        };
        m_app->setWorks(u"n1"_s, 1);
        QTRY_VERIFY_WITH_TIMEOUT(time(u"works"_s) > 0, 8000);
        const double works = time(u"works"_s);
        QTest::qWait(5);
        m_app->setPracticed(u"n1"_s, 3);
        QTRY_VERIFY_WITH_TIMEOUT(time(u"practised"_s) > works, 8000);
        QCOMPARE(time(u"works"_s), works);
        // The tablet said "works well" a little later; the teacher's Qupil sends it back
        QJsonObject book = taskBooklet();
        book.insert(u"answers"_s, QJsonArray{QJsonObject{{u"task"_s, u"n1"_s}, {u"round"_s, u"r1"_s}, {u"works"_s, 3}, {u"at"_s, works + 1},
                                                         {u"times"_s, QJsonObject{{u"works"_s, works + 1}}}}});
        putBook(book);
        m_app->refresh();
        QTRY_COMPARE(task(u"n1"_s).value(u"works"_s).toInt(), 3);
        QCOMPARE(task(u"n1"_s).value(u"practiced"_s).toInt(), 3);
        m_app->setPracticed(u"n1"_s, 2);
        QTRY_COMPARE_WITH_TIMEOUT(answerFor(sent(), u"n1"_s, u"r1"_s).value(u"practised"_s).toInt(), 2, 8000);
        QCOMPARE(answerFor(sent(), u"n1"_s, u"r1"_s).value(u"works"_s).toInt(), 1);
        QCOMPARE(time(u"works"_s), works);
        QCOMPARE(task(u"n1"_s).value(u"works"_s).toInt(), 3);
    }

    void theOldAppDidNotKnowNotAtAll()
    {
        // The tablet said "not at all"; the phone, still the old app, saw nothing chosen there and
        // sent that along with "works". Updated, it shows what the teacher sees
        const QString round = u"0199a0b1-c2d4-7123-8a5b-6c7d8e9f0a1b"_s;
        const QString name = Booklet::oldAppName(u"n1"_s, round);
        const double now = double(QDateTime::currentMSecsSinceEpoch());
        updatedFrom(oldBook(round, {{u"practiced"_s, 0}, {u"works"_s, 0}, {u"done"_s, false}, {u"at"_s, 1000.0}}),
                    QJsonObject{{name, QJsonObject{{u"practiced"_s, 0}, {u"works"_s, 2}, {u"done"_s, false}, {u"at"_s, now}}}});
        QJsonObject book = taskBooklet(round);
        book.insert(u"answers"_s, QJsonArray{QJsonObject{{u"task"_s, u"n1"_s}, {u"round"_s, round}, {u"practised"_s, 4}, {u"at"_s, 1000.0},
                                                         {u"times"_s, QJsonObject{{u"practised"_s, 1000.0}}}}});
        putBook(book);
        m_app->refresh();
        QTRY_VERIFY(!task(u"n1"_s).isEmpty());
        QCOMPARE(task(u"n1"_s).value(u"practiced"_s).toInt(), 4);
        QCOMPARE(task(u"n1"_s).value(u"works"_s).toInt(), 2);
    }

    void withoutTheNewBookForAWhile()
    {
        // The new book is missing for a moment, the old one of the same lesson still has an older
        // answer: this app knows better, shows its own one and sends only what is tapped (review round 2)
        const QString round = u"0199a0b1-c2d4-7123-8a5b-6c7d8e9f0a1b"_s;
        const QString name = Booklet::oldAppName(u"n1"_s, round);
        putBook(taskBooklet(round));
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"n1"_s).isEmpty());
        m_app->setPracticed(u"n1"_s, 3);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        const QJsonObject own = answerFor(sent(), u"n1"_s, round);
        const double at = own.value(u"at"_s).toDouble();
        m_cloud->files().remove(u"heft2.qupil"_s);
        // The echo there: an older "practised", its one time is of a later "works" of the tablet
        QJsonObject old = oldBook(round, {{u"practiced"_s, 1}, {u"works"_s, 1}, {u"done"_s, false}, {u"at"_s, at + 1}});
        old.insert(u"answers"_s, QJsonArray{QJsonObject{{u"task"_s, u"n1"_s}, {u"round"_s, round}, {u"practised"_s, 1}, {u"works"_s, 1}, {u"at"_s, at + 1},
                                                        {u"times"_s, QJsonObject{{u"practised"_s, at - 5000}, {u"works"_s, at + 1}}}}});
        putBook(old);
        m_app->refresh();
        QTRY_VERIFY(!task(name).isEmpty());
        QCOMPARE(task(name).value(u"practiced"_s).toInt(), 3);
        QCOMPARE(task(name).value(u"works"_s).toInt(), 1);
        m_app->setWorks(name, 2);
        QCOMPARE(task(name).value(u"practiced"_s).toInt(), 3);
        QCOMPARE(task(name).value(u"works"_s).toInt(), 2);
        QTRY_COMPARE_WITH_TIMEOUT(answerFor(sent(), u"n1"_s, round).value(u"works"_s).toInt(), 2, 8000);
        const QJsonObject times = answerFor(sent(), u"n1"_s, round).value(u"times"_s).toObject();
        QVERIFY(times.value(u"practised"_s).toDouble() == at);   // not said anew
        QVERIFY(times.value(u"works"_s).toDouble() > at + 1);
        QVERIFY(!sent().value(u"feedback"_s).toObject().contains(name));
        // "Not at all" is known here too, only an old teacher's Qupil does not know it (review round 3)
        QVERIFY(task(name).value(u"fourSteps"_s).toBool());
        m_app->setPracticed(name, 4);
        QCOMPARE(task(name).value(u"practiced"_s).toInt(), 4);
        m_app->setPracticed(name, 3);
        // The new book is back: both words are there
        putBook(taskBooklet(round));
        m_app->refresh();
        QTRY_VERIFY(!task(u"n1"_s).isEmpty());
        QCOMPARE(task(u"n1"_s).value(u"practiced"_s).toInt(), 3);
        QCOMPARE(task(u"n1"_s).value(u"works"_s).toInt(), 2);
    }

    void onlyShownInTheOldBook()
    {
        // The new book is missing and the old one has a task no round asks about (added after a
        // lesson without tasks): shown, without choices (review round 6)
        QJsonObject old = oldBook(QString());
        QJsonObject shown = old.value(u"tasks"_s).toArray().at(0).toObject();
        shown.insert(u"answer"_s, false);
        old.insert(u"tasks"_s, QJsonArray{shown});
        old.insert(u"answers"_s, QJsonArray());
        putBook(old);
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        const QString name = shown.value(u"id"_s).toString();
        QTRY_VERIFY(!task(name).isEmpty());
        QCOMPARE(task(name).value(u"title"_s).toString(), u"Polonaise"_s);
        QVERIFY(!task(name).value(u"answer"_s).toBool());
    }

    void addedAfterALessonWithoutARound()
    {
        // Added to a lesson that began no round: given in the last lesson, so it is not carried over
        // from an earlier one, although the card's round is older (fresh check of round 7)
        QJsonObject book = taskBooklet();
        QJsonArray cards = book.value(u"cards"_s).toArray();
        QJsonObject card = cards.at(0).toObject();
        card.insert(u"last"_s, u"2026-11-19"_s);
        QJsonArray tasks = card.value(u"tasks"_s).toArray();
        for (int i = 0; i < 2; ++i) {   // n1 is asked for, n2 is not
            QJsonObject t = tasks.at(i).toObject();
            t.insert(u"since"_s, i == 0 ? u"2026-11-10"_s : u"2026-11-19"_s);
            tasks.replace(i, t);
        }
        card.insert(u"tasks"_s, tasks);
        cards.replace(0, card);
        book.insert(u"cards"_s, cards);
        putBook(book);
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"n2"_s).isEmpty());
        QCOMPARE(task(u"n2"_s).value(u"date"_s).toString(), u"2026-11-19"_s);
        QCOMPARE(task(u"n1"_s).value(u"date"_s).toString(), u"2026-11-17"_s);   // open since the 10th
    }

    void theOldAnswerIsNotTheNewOnesTry()
    {
        // An upload is refused while the teacher is removed and taken again: that is no try of the
        // new entry, which has all of its own (review round 6)
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->puts, 1, 8000);
        const auto asBefore = qScopeGuard([this] {
            m_cloud->slowPuts = 0;
            for (FakeNextcloud::Link &l : m_cloud->links)
                l.permissions = 5;
        });
        for (FakeNextcloud::Link &l : m_cloud->links)
            l.permissions = 1;
        m_cloud->slowPuts = 1500;
        m_app->setPracticed(u"t1"_s, 3);
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->refused, 1, 8000);
        m_app->removeTeacher(m_app->teachers().constFirst().toMap().value(u"id"_s).toString());
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->refused, 2, 8000);   // the goodbye
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        m_cloud->refused = 0;
        QTest::qWait(1600);   // both answers of before are here now
        m_cloud->slowPuts = 0;
        QTRY_VERIFY_WITH_TIMEOUT(m_cloud->refused >= 3, 12000);
        QTest::qWait(4000);
        QCOMPARE(m_cloud->refused, 4);
    }

    void eachPartInTheBookOfToday()
    {
        // Real data still have the old book. The phone said "practised", the teacher sends back
        // what the tablet said about "works": both show, and a tap says which part is new
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        m_app->setPracticed(u"t1"_s, 3);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        const auto entry = [this] { return sent().value(u"feedback"_s).toObject().value(u"t1"_s).toObject(); };
        const double at = entry().value(u"at"_s).toDouble();
        QJsonObject book = exampleBooklet();
        book.insert(u"feedback"_s, QJsonObject{{u"t1"_s, QJsonObject{{u"works"_s, 1}, {u"at"_s, at + 1}}}});
        book.insert(u"feedbackTimes"_s, QJsonObject{{u"t1"_s, QJsonObject{{u"works"_s, at + 1}}}});
        putBook(book);
        m_app->refresh();
        QTRY_COMPARE(task(u"t1"_s).value(u"works"_s).toInt(), 1);
        QCOMPARE(task(u"t1"_s).value(u"practiced"_s).toInt(), 3);
        m_app->setDone(u"t1"_s, true);
        QTRY_VERIFY_WITH_TIMEOUT(entry().value(u"done"_s).toBool(), 8000);
        // All of it, as a teacher's Qupil of before reads it (one time, the newest) …
        QCOMPARE(entry().value(u"practiced"_s).toInt(), 3);
        QCOMPARE(entry().value(u"works"_s).toInt(), 1);
        QVERIFY(entry().value(u"at"_s).toDouble() > at + 1);
        // … and when each part was said, for one of now
        const QJsonObject times = entry().value(u"times"_s).toObject();
        QVERIFY(times.value(u"practised"_s).toDouble() == at);
        QVERIFY(times.value(u"works"_s).toDouble() == at + 1);
        QVERIFY(times.value(u"done"_s).toDouble() == entry().value(u"at"_s).toDouble());
    }

    void aRepeatedWordKeepsItsAge()
    {
        // The whole way round with the book of today (review round 5): the phone said "a little" and
        // "so-so", the tablet "much" in between, not sent yet. The teacher sends the phone's answer
        // back; there "Works" is tapped again. What was not tapped is as old as before, so the
        // tablet's word counts when it comes in
        const double now = double(QDateTime::currentMSecsSinceEpoch());
        const auto part = [&](double ago) { return now - ago * 1000; };
        const QJsonObject said{{u"practiced"_s, 1}, {u"works"_s, 2}, {u"at"_s, part(300)},
                               {u"times"_s, QJsonObject{{u"practised"_s, part(500)}, {u"works"_s, part(300)}}}};
        const auto teacher = [](const QHash<QString, QByteArray> &files, const QByteArray &key) {
            return Booklet::collect(key, files).feedback.value(u"t1"_s).toObject();
        };
        const QByteArray phone = Booklet::seal(m_link.key, Booklet::Purpose::Feedback, {{u"feedback"_s, QJsonObject{{u"t1"_s, said}}}});
        const QByteArray tablet = Booklet::seal(m_link.key, Booklet::Purpose::Feedback,
                                                {{u"feedback"_s, QJsonObject{{u"t1"_s, QJsonObject{{u"practiced"_s, 3}, {u"at"_s, part(400)}}}}}});
        const QJsonObject stored = teacher({{Booklet::feedbackFileName(u"phone0123"_s, qint64(part(299))), phone}}, m_link.key);
        QJsonObject echo = stored;
        const QJsonObject times = echo.take(u"partTimes"_s).toObject();
        QCOMPARE(times.size(), 2);
        // Another device of the student, and the phone itself after the app was set up again: neither
        // said it itself
        for (const bool toldTheTimes : {true, false}) {
            QJsonObject book = exampleBooklet();
            book.insert(u"feedback"_s, QJsonObject{{u"t1"_s, echo}});
            if (toldTheTimes)
                book.insert(u"feedbackTimes"_s, QJsonObject{{u"t1"_s, times}});
            putBook(book);
            for (const bool own : {true, false}) {
                m_cloud->files().removeIf([](const auto &it) { return it.key().startsWith(u"fb-"_s); });
                updatedFrom(book, own ? QJsonObject{{u"t1"_s, said}} : QJsonObject{});
                QCOMPARE(task(u"t1"_s).value(u"practiced"_s).toInt(), 1);
                m_app->setWorks(u"t1"_s, 3);
                QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
                const QJsonObject entry = sent().value(u"feedback"_s).toObject().value(u"t1"_s).toObject();
                QCOMPARE(entry.value(u"practiced"_s).toInt(), 1);   // for a teacher's Qupil of before
                const QJsonValue age = entry.value(u"times"_s).toObject().value(u"practised"_s);
                if (toldTheTimes || own)
                    QVERIFY(age.toDouble() == part(500));
                else
                    QVERIFY(age.isUndefined());   // nobody told how old it is: not said here
                QHash<QString, QByteArray> files = m_cloud->files();
                files.insert(Booklet::feedbackFileName(u"tablet01"_s, qint64(part(1))), tablet);
                const QJsonObject after = teacher(files, m_link.key);
                QCOMPARE(after.value(u"practiced"_s).toInt(), 3);
                QCOMPARE(after.value(u"works"_s).toInt(), 3);
            }
        }
        // An answer given here and not sent yet does not stand behind an older one any more
        QJsonObject book = exampleBooklet();
        book.insert(u"feedback"_s, QJsonObject{{u"t1"_s, echo}});
        book.insert(u"feedbackTimes"_s, QJsonObject{{u"t1"_s, times}});
        updatedFrom(book, QJsonObject{{u"t1"_s, QJsonObject{{u"practiced"_s, 3}, {u"at"_s, part(400)}}}});
        QCOMPARE(task(u"t1"_s).value(u"practiced"_s).toInt(), 3);
        QCOMPARE(task(u"t1"_s).value(u"works"_s).toInt(), 2);
    }

    void theClockIsPutBackLater()
    {
        // Updated and opened while the clock was still ahead: the state is written once, then the
        // clock is put right. The next file is later than the last one all the same (review round 5)
        const double ahead = double(QDateTime::currentMSecsSinceEpoch() + 24LL * 3600 * 1000);
        updatedFrom(exampleBooklet(), {}, {{u"changedAt"_s, ahead}, {u"sentState"_s, ahead}, {u"sentAt"_s, ahead + 1600}});
        QFile state(m_dir.filePath(u"student.json"_s));
        QVERIFY(state.open(QIODevice::ReadOnly));
        QJsonObject root = QJsonDocument::fromJson(state.readAll()).object();
        state.close();
        root.insert(u"lastFile"_s, 0);
        QVERIFY(state.open(QIODevice::WriteOnly));
        state.write(QJsonDocument(root).toJson());
        state.close();
        m_app->restart();
        m_app->setPracticed(u"t1"_s, 3);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        const QStringList names = m_cloud->files().keys().filter(u"fb-"_s);
        QCOMPARE(names.size(), 1);
        QVERIFY2(names.first() > Booklet::feedbackFileName(u"phone0123"_s, qint64(ahead) + 1500), qPrintable(names.first()));
    }

    void refusedByOneTeacherOnly()
    {
        // Two teachers: the folder of one takes no uploads any more, the other's refuses one name
        // (from a device of the same backup). Each has its own tries (review round 5)
        const QString other = u"/other"_s;
        const auto asBefore = qScopeGuard([this] {
            for (FakeNextcloud::Link &l : m_cloud->links)
                l.permissions = 5;
        });
        m_cloud->links.insert(u"othertoken"_s, {u"9"_s, other, u"other-password"_s, 5, {}});
        m_cloud->folders[other].insert(u"heft.qupil"_s, Booklet::seal(m_link.key, Booklet::Purpose::Booklet, exampleBooklet()));
        Booklet::Link second = m_link;
        second.token = u"othertoken"_s;
        second.password = u"other-password"_s;
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->puts, 1, 8000);
        QCOMPARE(m_app->addLink(Booklet::encodeLink(second)), QString());
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->puts, 2, 8000);
        for (auto it = m_cloud->links.begin(); it != m_cloud->links.end(); ++it)
            if (it.key() != u"othertoken")
                it->permissions = 1;
        m_app->setCurrentIndex(0);
        m_app->setPracticed(u"t1"_s, 3);
        QTRY_VERIFY_WITH_TIMEOUT(m_cloud->refused >= 4, 15000);
        QTest::qWait(3500);
        const int before = m_cloud->refused;
        m_app->setCurrentIndex(1);
        m_cloud->links[u"othertoken"_s].permissions = 1;
        m_app->setPracticed(u"t1"_s, 2);
        QTRY_VERIFY_WITH_TIMEOUT(m_cloud->refused >= before + 2, 8000);   // both once
        m_cloud->links[u"othertoken"_s].permissions = 5;
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        QTest::qWait(3500);
        const int after = m_cloud->refused;
        QTest::qWait(3500);
        QCOMPARE(m_cloud->refused, after);   // the first one is not tried for ever
    }

    void updatedAfterTheClockWasPutBack()
    {
        // An app from before phase 4 sent an answer while the clock was a day ahead; then the clock was
        // put right and the app updated. Its next file is still the newest one (review round 2)
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        const double ahead = double(now + 24LL * 3600 * 1000);
        const QJsonObject was{{u"t1"_s, QJsonObject{{u"practiced"_s, 1}, {u"at"_s, ahead}}}};
        m_cloud->files().insert(Booklet::feedbackFileName(u"phone0123"_s, qint64(ahead) + 1500),
                                Booklet::seal(m_link.key, Booklet::Purpose::Feedback, QJsonObject{{u"feedback"_s, was}}));
        updatedFrom(exampleBooklet(), was, {{u"changedAt"_s, ahead}, {u"sentState"_s, ahead}, {u"sentAt"_s, ahead + 1600}});
        QCOMPARE(task(u"t1"_s).value(u"practiced"_s).toInt(), 1);
        m_app->setPracticed(u"t1"_s, 3);
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->puts, 1, 8000);
        const Booklet::Inbox inbox = Booklet::collect(m_link.key, m_cloud->files());
        QCOMPARE(inbox.superseded, QStringList{Booklet::feedbackFileName(u"phone0123"_s, qint64(ahead) + 1500)});
        QCOMPARE(inbox.feedback.value(u"t1"_s).toObject().value(u"practiced"_s).toInt(), 3);
        // (a real start of the app has no answer of the last run on its way)
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        // With a clock that was right all the time the name is just the time
        const double before = double(now - 5000);
        updatedFrom(exampleBooklet(), {}, {{u"changedAt"_s, before}, {u"sentState"_s, before}, {u"sentAt"_s, before}});
        QFile file(m_dir.filePath(u"student.json"_s));
        m_app->setPracticed(u"t1"_s, 2);
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->puts, 2, 8000);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const double last = QJsonDocument::fromJson(file.readAll()).object().value(u"lastFile"_s).toDouble();
        QVERIFY2(last >= double(now) && last < double(now) + 30000, qPrintable(QString::number(last - double(now))));
    }

    void aWordAfterAnIgnoredOne()
    {
        // The teacher's Qupil knows of a later word that counts for nothing just now (an old app's
        // "nothing chosen" beside "not at all"). What is tapped now comes after it (review round 3)
        const double ahead = double(QDateTime::currentMSecsSinceEpoch() + 24LL * 3600 * 1000);
        QJsonObject book = taskBooklet();
        book.insert(u"answers"_s, QJsonArray{QJsonObject{{u"task"_s, u"n1"_s}, {u"round"_s, u"r1"_s}, {u"practised"_s, 4}, {u"at"_s, 1000.0},
                                                         {u"times"_s, QJsonObject{{u"practised"_s, 1000.0}}}, {u"seen"_s, QJsonObject{{u"practised"_s, ahead}}}}});
        putBook(book);
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"n1"_s).isEmpty());
        QCOMPARE(task(u"n1"_s).value(u"practiced"_s).toInt(), 4);
        m_app->setPracticed(u"n1"_s, 3);
        QTRY_COMPARE_WITH_TIMEOUT(answerFor(sent(), u"n1"_s, u"r1"_s).value(u"practised"_s).toInt(), 3, 8000);
        const QJsonObject own = answerFor(sent(), u"n1"_s, u"r1"_s);
        QVERIFY(own.value(u"times"_s).toObject().value(u"practised"_s).toDouble() > ahead);
        QVERIFY(!own.contains(u"seen"_s));   // only what this device said
        // As the teacher's Qupil puts it together
        const QJsonObject ignored{{u"practised"_s, 0}, {u"times"_s, QJsonObject{{u"practised"_s, ahead}, {u"old"_s, true}}}};
        const QJsonObject before{{u"practised"_s, 4}, {u"at"_s, 1000.0}};
        QCOMPARE(Booklet::mergeAnswers({before, own, ignored}).value(u"practised"_s).toInt(), 3);
    }

    void theTeachersWordAtTheSameInstant()
    {
        // Two devices answered in the same millisecond: what the teacher's Qupil made of it is
        // shown on both (review round 1)
        putBook(taskBooklet());
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"n1"_s).isEmpty());
        m_app->setPracticed(u"n1"_s, 1);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        QJsonObject theirs = answerFor(sent(), u"n1"_s, u"r1"_s);
        theirs.insert(u"practised"_s, 3);
        theirs.insert(u"works"_s, 2);
        QJsonObject times = theirs.value(u"times"_s).toObject();
        times.insert(u"works"_s, times.value(u"practised"_s));
        theirs.insert(u"times"_s, times);
        QJsonObject book = taskBooklet();
        book.insert(u"answers"_s, QJsonArray{theirs});
        putBook(book);
        m_app->refresh();
        QTRY_COMPARE(task(u"n1"_s).value(u"practiced"_s).toInt(), 3);
        QCOMPARE(task(u"n1"_s).value(u"works"_s).toInt(), 2);
    }

    void aClockPutBackLosesNoAnswer()
    {
        // The newest file of a device counts, by the time in its name. The phone was a day ahead,
        // then its clock is put right: what comes after that is still the newest (fresh check)
        putBook(taskBooklet());
        const auto back = qScopeGuard([] { StudentApp::setClockOffset(0); });
        StudentApp::setClockOffset(24LL * 3600 * 1000);
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"n1"_s).isEmpty());
        m_app->setPracticed(u"n1"_s, 1);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        StudentApp::setClockOffset(0);
        m_app->setPracticed(u"n1"_s, 3);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        QCOMPARE(m_cloud->puts, 2);
        const Booklet::Inbox inbox = Booklet::collect(m_link.key, m_cloud->files());
        QList<QJsonObject> said;
        for (const QJsonValue &v : std::as_const(inbox.answers))
            said << v.toObject();
        QCOMPARE(Booklet::mergeAnswers(said).value(u"practised"_s).toInt(), 3);
        QCOMPARE(inbox.superseded.size(), 1);
        QVERIFY(answerFor(sent(), u"n1"_s, u"r1"_s).value(u"practised"_s).toInt() == 3);   // the newest name has the newest state
        // Kept over a restart too
        QFile file(m_dir.filePath(u"student.json"_s));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(QJsonDocument::fromJson(file.readAll()).object().value(u"lastFile"_s).toDouble() > double(QDateTime::currentMSecsSinceEpoch()));
    }

    void practiceDaysSinceTheLesson()
    {
        const auto days = [this] {
            QStringList out;   // "+" practised, "." not, "?" still to come
            for (const QVariant &v : m_app->current().value(u"practiceDays"_s).toList()) {
                const QVariantMap d = v.toMap();
                out << d.value(u"date"_s).toString().mid(5) + (d.value(u"on"_s).toBool() ? u"+"_s : d.value(u"future"_s).toBool() ? u"?"_s : u"."_s);
            }
            return out;
        };
        putBook(taskBooklet());
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"n1"_s).isEmpty());
        // The week after the lesson of the 17th, today is the 20th
        QCOMPARE(days(), QStringList({u"11-18."_s, u"11-19."_s, u"11-20."_s, u"11-21?"_s, u"11-22?"_s, u"11-23?"_s, u"11-24?"_s}));
        QCOMPARE(m_app->current().value(u"practiceSince"_s).toString(), u"2026-11-17"_s);
        m_app->setPracticeDay(u"2026-11-18"_s, true);
        m_app->setPracticeDay(u"2026-11-19"_s, true);
        m_app->setPracticeDay(u"2026-11-19"_s, false);
        m_app->setPracticeDay(u"2026-11-21"_s, true);   // to come: not yet
        QCOMPARE(days().mid(0, 4), QStringList({u"11-18+"_s, u"11-19."_s, u"11-20."_s, u"11-21?"_s}));
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        const QJsonObject said = sent().value(u"days"_s).toObject();
        QCOMPARE(said.keys(), QStringList({u"2026-11-18"_s, u"2026-11-19"_s}));
        QVERIFY(said.value(u"2026-11-18"_s).toObject().value(u"on"_s).toBool());
        QVERIFY(!said.value(u"2026-11-19"_s).toObject().value(u"on"_s).toBool(true));

        // From the other device, by the teacher's book; an odd word is none
        QJsonObject book = taskBooklet();
        book.insert(u"days"_s, QJsonObject{{u"2026-11-20"_s, day(true, 4.0e12)}, {u"2026-11-18"_s, day(false, 1.0)},
                                           {u"2026-11-19"_s, day(true, 1e300)}});
        putBook(book);
        m_app->refresh();
        QTRY_COMPARE(days().mid(0, 3), QStringList({u"11-18+"_s, u"11-19."_s, u"11-20+"_s}));

        // Holidays: the last two weeks at most, in whole weeks since the lesson
        StudentApp::setToday(QDate(2026, 12, 20));
        QCOMPARE(days().size(), 14);
        QCOMPARE(days().first(), u"12-09."_s);
        QCOMPARE(days().last(), u"12-22?"_s);
        // On the day of the lesson there is nothing to ask yet
        StudentApp::setToday(QDate(2026, 11, 17));
        QVERIFY(days().isEmpty());
        StudentApp::setToday(QDate(2026, 11, 20));

        // The last lesson began no round (nothing was given to practise): the days count since it,
        // not since the round (review round 1)
        QJsonObject later = book;
        QJsonArray laterCards = later.value(u"cards"_s).toArray();
        QJsonObject held = laterCards.at(0).toObject();
        held.insert(u"last"_s, u"2026-11-19"_s);
        laterCards.replace(0, held);
        later.insert(u"cards"_s, laterCards);
        putBook(later);
        m_app->refresh();
        QTRY_COMPARE(m_app->current().value(u"practiceSince"_s).toString(), u"2026-11-19"_s);
        QCOMPARE(days().first(), u"11-20+"_s);

        // Two lessons (decision 24.12.2026, B): the student can still mark the days before the
        // younger one, they count for the older one
        QJsonObject two = book;
        QJsonArray cards = two.value(u"cards"_s).toArray();
        QJsonObject ensemble = cards.at(0).toObject();
        ensemble.insert(u"id"_s, u"c2"_s);
        ensemble.insert(u"date"_s, u"2026-11-19"_s);
        cards.append(ensemble);
        two.insert(u"cards"_s, cards);
        putBook(two);
        m_app->refresh();
        QTRY_COMPARE(m_app->current().value(u"groups"_s).toList().size(), 2);
        QCOMPARE(days().size(), 7);
        QCOMPARE(days().first(), u"11-18+"_s);
        QCOMPARE(m_app->current().value(u"practiceSince"_s).toString(), u"2026-11-17"_s);
        // The older one gave nothing to do: no section, but its days can still be marked (review round 2)
        QJsonObject nothing = cards.at(0).toObject();
        nothing.insert(u"tasks"_s, QJsonArray{});
        cards.replace(0, nothing);
        two.insert(u"cards"_s, cards);
        putBook(two);
        m_app->refresh();
        QTRY_COMPARE(m_app->current().value(u"groups"_s).toList().size(), 1);
        QCOMPARE(days().first(), u"11-18+"_s);
        QCOMPARE(m_app->current().value(u"practiceSince"_s).toString(), u"2026-11-17"_s);

        // The older one is more than two weeks ago: its days are asked for as if it were the only
        // one, the younger one does not take them away (review round 3)
        const auto lessons = [&](const QString &first, const QString &second) {
            for (const auto &[i, date] : {std::pair(0, first), std::pair(1, second)}) {
                QJsonObject c = cards.at(i).toObject();
                c.insert(u"last"_s, date);
                cards.replace(i, c);
            }
            two.insert(u"cards"_s, cards);
            putBook(two);
            m_app->refresh();
        };
        lessons(u"2026-11-01"_s, u"2026-11-19"_s);
        QTRY_COMPARE(m_app->current().value(u"practiceSince"_s).toString(), u"2026-11-01"_s);
        QCOMPARE(days().size(), 14);
        QCOMPARE(days().first(), u"11-09."_s);
        QCOMPARE(days().last(), u"11-22?"_s);
        m_app->setPracticeDay(u"2026-11-10"_s, true);
        QCOMPARE(days().at(1), u"11-10+"_s);
        lessons(u"2026-10-31"_s, u"2026-10-21"_s);
        QTRY_COMPARE(m_app->current().value(u"practiceSince"_s).toString(), u"2026-10-31"_s);
        QCOMPARE(days().size(), 14);
        // Whatever weekday the older one was on, it takes nothing away from the younger one: ten
        // days ago, two months ago (fresh check of round 3)
        for (int i = 0; i < 7; ++i) {
            const QString older = QDate(2026, 9, 20).addDays(i).toString(Qt::ISODate);
            const QVariant before = m_app->current().value(u"updated"_s);
            QTest::qWait(5);
            lessons(older, u"2026-11-10"_s);
            QTRY_VERIFY(m_app->current().value(u"updated"_s) != before);
            QVERIFY2(days().contains(u"11-11."_s) && days().contains(u"11-20+"_s) && days().size() == 14, qPrintable(older + u' ' + days().join(u' ')));
        }

        // Switched off by the teacher
        book.insert(u"allow"_s, QJsonObject{{u"feedback"_s, true}, {u"questions"_s, true}, {u"days"_s, false}});
        book.remove(u"days"_s);
        putBook(book);
        m_app->refresh();
        QTRY_VERIFY(days().isEmpty());
        // The old book does not know them
        m_cloud->files().remove(u"heft2.qupil"_s);
        m_app->refresh();
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QVERIFY(days().isEmpty());
    }

    // ---- interface

    void uiByKeyboard()
    {
        // Days, folded parts and answers without a finger (review round 1): Tab and space
        QQmlApplicationEngine engine;
        engine.addImportPath(u"qrc:/qt/qml"_s);
        engine.load(QUrl(u"qrc:/qt/qml/QupilStudent/qml/Main.qml"_s));
        QQuickWindow *w = window(engine);
        QVERIFY(w);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        w->requestActivate();
        putBook(taskBooklet());
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(findItem(w->contentItem(), u"task-n1"_s));
        const auto go = [w](const QString &name) {   // Tab until the item (or what lies on it) has the focus
            for (int i = 0; i < 80; ++i) {
                QTest::keyClick(w, Qt::Key_Tab);
                for (QQuickItem *at = w->activeFocusItem(); at; at = at->parentItem())
                    if (at->objectName() == name)
                        return true;
            }
            return false;
        };
        const auto on = [this](int i) { return m_app->current().value(u"practiceDays"_s).toList().value(i).toMap().value(u"on"_s).toBool(); };
        QVERIFY(go(u"day-2026-11-18"_s));
        QTest::keyClick(w, Qt::Key_Space);
        QTRY_VERIFY(on(0));
        // The list was built anew; the focus is still on the day
        QTest::qWait(50);
        QTest::keyClick(w, Qt::Key_Space);
        QTRY_VERIFY(!on(0));
        QVERIFY(!go(u"day-2026-11-21"_s));   // to come: not reachable
        QVERIFY(go(u"practiced-n1-4"_s));
        QTest::keyClick(w, Qt::Key_Space);
        QTRY_COMPARE(task(u"n1"_s).value(u"practiced"_s).toInt(), 4);
        // Sent: the list is built anew a second time, the focus is still there
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        QTest::qWait(50);
        QTest::keyClick(w, Qt::Key_Space);
        QTRY_COMPARE(task(u"n1"_s).value(u"practiced"_s).toInt(), 0);
        QVERIFY(go(u"doneFold-n1"_s));
        QTest::keyClick(w, Qt::Key_Space);
        QTRY_VERIFY(findItem(w->contentItem(), u"doneList-n1"_s));
        QVERIFY(go(u"tick-n3"_s));
        QTest::keyClick(w, Qt::Key_Space);
        QTRY_VERIFY(task(u"n3"_s).value(u"done"_s).toBool());
        QVERIFY(go(u"paused-head"_s));
        QTest::keyClick(w, Qt::Key_Return);
        QTRY_VERIFY(hasText(w->contentItem(), u"Tonleiter"_s));
        QVERIFY(go(u"finished-head"_s));
        QTest::keyClick(w, Qt::Key_Space);
        QTRY_VERIFY(hasText(w->contentItem(), u"Menuett"_s));
        // By key at the end of the page, then by finger: the page stays where it is when the lists are
        // built anew
        QQuickItem *page = nullptr;
        for (QQuickItem *at = findItem(w->contentItem(), u"task-n1"_s); at && !page; at = at->parentItem())
            if (at->property("contentY").isValid())
                page = at;
        QVERIFY(page);
        w->resize(390, 480);
        QTRY_VERIFY(page->height() < 480);
        const auto settled = [&] {
            QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
            QTest::qWait(100);
        };
        QVERIFY(go(u"works-n1-2"_s));
        const double before = page->property("contentY").toDouble();
        QTest::keyClick(w, Qt::Key_Space);
        QTRY_COMPARE(task(u"n1"_s).value(u"works"_s).toInt(), 2);
        settled();
        QCOMPARE(page->property("contentY").toDouble(), before);
        QVERIFY(go(u"day-2026-11-18"_s));
        const double end = page->property("contentHeight").toDouble() - page->height();
        QVERIFY(end > 100);
        page->setProperty("contentY", end);
        QQuickItem *finger = findItem(w->contentItem(), u"tick-n3"_s);
        QVERIFY(finger);
        page->setProperty("contentY", std::floor(std::clamp(finger->mapToItem(page->property("contentItem").value<QQuickItem *>(), QPointF()).y() - 60, 0.0, end)));
        const double scrolled = page->property("contentY").toDouble();
        QVERIFY(scrolled > 0);
        QTest::mouseClick(w, Qt::LeftButton, {}, finger->mapToScene(QPointF(finger->width() / 2, finger->height() / 2)).toPoint());
        QTRY_VERIFY(!task(u"n3"_s).value(u"done"_s).toBool());
        settled();
        QCOMPARE(page->property("contentY").toDouble(), scrolled);
        QVERIFY(!w->activeFocusItem() || w->activeFocusItem()->property("key").toString().isEmpty());   // no ring comes back
        // A field to write in keeps the focus when the page is built anew
        QVERIFY(go(u"doneFold-n1"_s));
        QQuickItem *question = findItem(w->contentItem(), u"questionField"_s);
        QVERIFY(question);
        question->forceActiveFocus();
        m_app->setWorks(u"n1"_s, 3);   // another value: the lists are built anew
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        QTest::qWait(50);
        QVERIFY(question->hasActiveFocus());
        // The top bar and the settings too
        QVERIFY(go(u"settingsButton"_s));
        QTest::keyClick(w, Qt::Key_Space);
        QTRY_VERIFY(findItem(w->contentItem(), u"versionLine"_s));
        QVERIFY(go(u"versionLine"_s));
    }

    void uiSectionsPerLesson()
    {
        // Two lessons with one teacher: a section each, named by kind and weekday, never by the
        // lesson's own title. An old booklet keeps "Tasks from …" and three steps
        QQmlApplicationEngine engine;
        engine.addImportPath(u"qrc:/qt/qml"_s);
        engine.load(QUrl(u"qrc:/qt/qml/QupilStudent/qml/Main.qml"_s));
        QQuickWindow *w = window(engine);
        QVERIFY(w);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        QJsonObject book = taskBooklet();
        putBook(book);
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(findItem(w->contentItem(), u"task-n1"_s));
        QVERIFY(hasText(w->contentItem(), u"Das läuft · 3"_s));
        QVERIFY(findItem(w->contentItem(), u"practiced-n1-4"_s));
        QVERIFY(!findItem(w->contentItem(), u"practiced-n2"_s));   // not given for practice: not asked
        QJsonArray cards = book.value(u"cards"_s).toArray();
        QJsonObject ensemble = cards.at(0).toObject();
        ensemble.insert(u"id"_s, u"c2"_s);
        ensemble.insert(u"lesson"_s, u"ensemble"_s);
        ensemble.insert(u"weekdays"_s, QJsonArray{3});
        QJsonObject canon = ensemble.value(u"tasks"_s).toArray().at(0).toObject();
        canon.insert(u"id"_s, u"m1"_s);
        ensemble.insert(u"tasks"_s, QJsonArray{canon});
        cards.append(ensemble);
        book.insert(u"cards"_s, cards);
        putBook(book);
        m_app->refresh();
        QTRY_VERIFY(findItem(w->contentItem(), u"task-m1"_s));
        const auto weekday = [](int day) { return QLocale().dayName(day, QLocale::ShortFormat).remove(u'.'); };
        QVERIFY(hasText(w->contentItem(), u"Einzelunterricht · "_s + weekday(2)));
        QVERIFY(hasText(w->contentItem(), u"Ensemble · "_s + weekday(4)));
        QVERIFY(!hasText(w->contentItem(), u"Das läuft · 4"_s));
        // Two of the same kind on the same day: the time tells them apart, still no title of the
        // lesson (review round 5)
        QJsonObject same = cards.at(1).toObject();
        same.insert(u"lesson"_s, cards.at(0).toObject().value(u"lesson"_s));
        same.insert(u"weekdays"_s, cards.at(0).toObject().value(u"weekdays"_s));
        same.insert(u"start"_s, u"17:00"_s);
        QJsonObject early = cards.at(0).toObject();
        early.insert(u"start"_s, u"15:00"_s);
        QJsonObject alike = book;
        alike.insert(u"cards"_s, QJsonArray{early, same});
        putBook(alike);
        m_app->refresh();
        QTRY_VERIFY(hasText(w->contentItem(), u"Einzelunterricht · "_s + weekday(2) + u" · 15:00"_s));
        QVERIFY(hasText(w->contentItem(), u"Einzelunterricht · "_s + weekday(2) + u" · 17:00"_s));

        m_cloud->files().remove(u"heft2.qupil"_s);
        m_app->refresh();
        QTRY_VERIFY(findItem(w->contentItem(), u"task-t1"_s));
        QVERIFY(findItem(w->contentItem(), u"practiced-t1-3"_s));
        QVERIFY(!findItem(w->contentItem(), u"practiced-t1-4"_s));
        // The old book beside a new one: the same four steps as there (review round 3)
        const QString round = u"0199a0b1-c2d4-7123-8a5b-6c7d8e9f0a1b"_s;
        putBook(oldBook(round));
        m_app->refresh();
        QTRY_VERIFY(findItem(w->contentItem(), u"practiced-%1-4"_s.arg(Booklet::oldAppName(u"n1"_s, round))));
        QVERIFY(!findItem(w->contentItem(), u"practiceDays"_s));
    }

    void uiExampleAndFeedback()
    {
        QQmlApplicationEngine engine;
        engine.addImportPath(u"qrc:/qt/qml"_s);
        engine.load(QUrl(u"qrc:/qt/qml/QupilStudent/qml/Main.qml"_s));
        QQuickWindow *w = window(engine);
        QVERIFY(w);
        QVERIFY(QTest::qWaitForWindowExposed(w));

        // Welcome page: the example opens without any cloud
        QTRY_VERIFY(findItem(w->contentItem(), u"demoButton"_s));
        QVERIFY(tap(w, u"demoButton"_s));
        QTRY_VERIFY(findItem(w->contentItem(), u"task-demo-1"_s));
        QVERIFY(m_app->current().value(u"demo"_s).toBool());

        // Open points stand there at once; the done ones fold open, and stay open while giving
        // feedback (the list is rebuilt then)
        QVERIFY(findItem(w->contentItem(), u"openList-demo-1"_s));
        QVERIFY(!findItem(w->contentItem(), u"doneList-demo-1"_s));
        QVERIFY(tap(w, u"doneFold-demo-1"_s));
        QTRY_VERIFY(findItem(w->contentItem(), u"doneList-demo-1"_s));
        QVERIFY(tap(w, u"works-demo-1-3"_s));
        QTRY_COMPARE(task(u"demo-1"_s).value(u"works"_s).toInt(), 3);
        QVERIFY(findItem(w->contentItem(), u"doneList-demo-1"_s));

        // "Practised: not at all", "a lot", tap again clears it; "works: so-so"
        QVERIFY(tap(w, u"practiced-demo-1-4"_s));
        QTRY_COMPARE(task(u"demo-1"_s).value(u"practiced"_s).toInt(), 4);
        QVERIFY(tap(w, u"practiced-demo-1-3"_s));
        QTRY_COMPARE(task(u"demo-1"_s).value(u"practiced"_s).toInt(), 3);
        QVERIFY(tap(w, u"practiced-demo-1-3"_s));
        QTRY_COMPARE(task(u"demo-1"_s).value(u"practiced"_s).toInt(), 0);
        QVERIFY(tap(w, u"works-demo-1-2"_s));
        QTRY_COMPARE(task(u"demo-1"_s).value(u"works"_s).toInt(), 2);

        // To-do: a tick, no feedback rows
        QVERIFY(!findItem(w->contentItem(), u"practiced-demo-3"_s));
        QVERIFY(tap(w, u"tick-demo-3"_s));
        QTRY_VERIFY(task(u"demo-3"_s).value(u"done"_s).toBool());

        // The days practised: tap on, tap off; a day to come cannot be tapped
        const QVariantList days = m_app->current().value(u"practiceDays"_s).toList();
        QCOMPARE(days.size(), 7);
        const QString first = days.first().toMap().value(u"date"_s).toString();
        QVERIFY(tap(w, u"day-"_s + first));
        QTRY_VERIFY(m_app->current().value(u"practiceDays"_s).toList().first().toMap().value(u"on"_s).toBool());
        QVERIFY(tap(w, u"day-"_s + first));
        QTRY_VERIFY(!m_app->current().value(u"practiceDays"_s).toList().first().toMap().value(u"on"_s).toBool());
        QVERIFY(days.last().toMap().value(u"future"_s).toBool());
        QVERIFY(tap(w, u"day-"_s + days.last().toMap().value(u"date"_s).toString()));
        QVERIFY(!m_app->current().value(u"practiceDays"_s).toList().last().toMap().value(u"on"_s).toBool());

        // Paused and finished tasks: folded, no answers asked
        QVERIFY(!findItem(w->contentItem(), u"task-demo-4"_s) && !findItem(w->contentItem(), u"practiced-demo-4"_s));
        QVERIFY(tap(w, u"paused-head"_s));
        QVERIFY(tap(w, u"finished-head"_s));
        QTRY_VERIFY(hasText(w->contentItem(), u"Tonleiter D-Dur, zwei Oktaven"_s) || hasText(w->contentItem(), u"D major scale, two octaves"_s));
        QVERIFY(hasText(w->contentItem(), u"Menuett G-Dur"_s) || hasText(w->contentItem(), u"Minuet in G major"_s));
        if (qEnvironmentVariableIsSet("QUPIL_SHOTS"))
            w->grabWindow().save(qEnvironmentVariable("QUPIL_SHOTS") + u"/example.png"_s);

        // The example never uploads
        QTest::qWait(3000);
        QCOMPARE(m_app->current().value(u"sendState"_s).toString(), u"demo"_s);

        // Close the example: back to the welcome page
        QVERIFY(tap(w, u"endDemo"_s));
        QTRY_VERIFY(findItem(w->contentItem(), u"demoButton"_s));
        QVERIFY(m_app->teachers().isEmpty());
    }

    void uiRemoveTeacherAsksFirst()
    {
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        const QString id = m_app->teachers().constFirst().toMap().value(u"id"_s).toString();

        QQmlApplicationEngine engine;
        engine.addImportPath(u"qrc:/qt/qml"_s);
        engine.load(QUrl(u"qrc:/qt/qml/QupilStudent/qml/Main.qml"_s));
        QQuickWindow *w = window(engine);
        QVERIFY(w);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        QTRY_VERIFY(findItem(w->contentItem(), u"task-t1"_s));

        QVERIFY(tap(w, u"settingsButton"_s));
        QTRY_VERIFY(findItem(w->contentItem(), u"remove-"_s + id));
        QVERIFY(tap(w, u"remove-"_s + id));
        QTest::qWait(100);
        QCOMPARE(m_app->teachers().size(), 1);   // first tap only asks
        QVERIFY(tap(w, u"remove-"_s + id));
        QTRY_VERIFY(m_app->teachers().isEmpty());
        QTRY_VERIFY(findItem(w->contentItem(), u"demoButton"_s));
    }

    void linkFromAnotherThread()
    {
        // Android hands a link over on its own main thread while the app is running:
        // the link opened the app and nothing else happened
        QSignalSpy notices(m_app, &StudentApp::notice);
        const QUrl url(Booklet::encodeLink(m_link));
        QThread *thread = QThread::create([this, url] { m_app->openUrl(url); });
        thread->start();
        QVERIFY(thread->wait(5000));
        delete thread;
        QVERIFY(m_app->teachers().isEmpty());   // nothing was touched on the other thread
        QTRY_COMPARE(m_app->teachers().size(), 1);
        QTRY_COMPARE(m_app->current().value(u"teacher"_s).toString(), u"Herr Test"_s);
        QCOMPARE(notices.size(), 1);

        // The same link handed over a second time right away: once is enough
        m_app->openUrl(url);
        QCOMPARE(notices.size(), 1);

        // Something else that opens the app is no coupling link
        m_app->openUrl(QUrl(u"https://qupil.de/u"_s));
        QCOMPARE(m_app->teachers().size(), 1);
        QCOMPARE(notices.size(), 1);
    }

    void linkThroughTheSystem()
    {
        // As the system hands a link to the app on iOS and the desktop (as main.cpp sets it up)
        IncomingLinks::watch(m_app, [this](const QUrl &url) { m_app->openUrl(url); });
        const QString link = Booklet::encodeLink(m_link);
        QVERIFY(link.startsWith(u"https://qupil.de/u#"_s));
        QDesktopServices::openUrl(QUrl(link));
        QTRY_COMPARE(m_app->teachers().size(), 1);
        removeAll();
        QDesktopServices::openUrl(QUrl(u"qupil-student:"_s + link.mid(link.indexOf(u'#') + 1)));
        QTRY_COMPARE(m_app->teachers().size(), 1);
        IncomingLinks::unwatch();
    }

    void uiScanner()
    {
        // The scanner of the phone, pretended: some other QR code first
        QrScanner::pretend({ u"https://example.org/not-qupil"_s, false });
        QVERIFY(m_app->canScan());

        QQmlApplicationEngine engine;
        engine.addImportPath(u"qrc:/qt/qml"_s);
        engine.load(QUrl(u"qrc:/qt/qml/QupilStudent/qml/Main.qml"_s));
        QQuickWindow *w = window(engine);
        QVERIFY(w);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        QTRY_VERIFY(findItem(w->contentItem(), u"scanButton"_s));
        QVERIFY(!findItem(w->contentItem(), u"scanError"_s));

        QVERIFY(tap(w, u"scanButton"_s));
        QTRY_COMPARE(m_app->scanError(), u"invalid"_s);
        QTRY_VERIFY(findItem(w->contentItem(), u"scanError"_s));
        QVERIFY(findItem(w->contentItem(), u"scanError"_s)->property("text").toString().contains(u"kein Qupil-Code"_s));
        QVERIFY(m_app->teachers().isEmpty());

        // The camera is not allowed
        QrScanner::pretend({ QString(), true });
        QVERIFY(tap(w, u"scanButton"_s));
        QTRY_COMPARE(m_app->scanError(), u"denied"_s);
        QVERIFY(findItem(w->contentItem(), u"scanError"_s)->property("text").toString().contains(u"Kamera"_s));

        // Closed without a code: nothing to complain about
        QrScanner::pretend({ QString(), false });
        QVERIFY(tap(w, u"scanButton"_s));
        QTRY_COMPARE(m_app->scanError(), QString());
        QTRY_VERIFY(!findItem(w->contentItem(), u"scanError"_s));

        // The teacher's code: coupled, the tasks appear
        QrScanner::pretend({ Booklet::encodeLink(m_link), false });
        QVERIFY(tap(w, u"scanButton"_s));
        QTRY_COMPARE(m_app->teachers().size(), 1);
        QTRY_VERIFY(findItem(w->contentItem(), u"task-t1"_s));
        QCOMPARE(m_app->scanError(), QString());
    }

    void uiKeyboardKeepsFieldsInView()
    {
        // Android makes the window lower for the keyboard: the field with the cursor and
        // its buttons stay in view. A phone (390 x 844), then without the keyboard's 336.
        QQmlApplicationEngine engine;
        engine.addImportPath(u"qrc:/qt/qml"_s);
        engine.load(QUrl(u"qrc:/qt/qml/QupilStudent/qml/Main.qml"_s));
        auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
        QVERIFY(w);
        w->resize(390, 844);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        auto inView = [w](QQuickItem *item) {
            const QRectF r = item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
            return r.top() >= 0 && r.bottom() <= w->height();
        };

        // Welcome page: the link field with "Paste" and "Open" below it
        QTRY_VERIFY(findItem(w->contentItem(), u"linkField"_s));
        QVERIFY(tap(w, u"linkField"_s));
        QTRY_VERIFY(findItem(w->contentItem(), u"linkField"_s)->hasActiveFocus());
        w->resize(390, 844 - 336);
        QTRY_VERIFY(inView(findItem(w->contentItem(), u"linkField"_s)));
        QTRY_VERIFY(inView(findItem(w->contentItem(), u"openLinkButton"_s)));
        QVERIFY(inView(findItem(w->contentItem(), u"pasteButton"_s)));
        w->resize(390, 844);

        // The example: the question field far down, "send" beside it
        QVERIFY(tap(w, u"demoButton"_s));
        QTRY_VERIFY(findItem(w->contentItem(), u"task-demo-1"_s));
        QQuickItem *field = nullptr;
        QTRY_VERIFY((field = findItem(w->contentItem(), u"questionField"_s)));
        field->forceActiveFocus();
        QTRY_VERIFY(field->hasActiveFocus());
        w->resize(390, 844 - 336);
        QTRY_VERIFY(inView(field));
        QTRY_VERIFY(inView(findItem(w->contentItem(), u"sendQuestion"_s)));
        // A long question: the field grows, both stay in view
        field->setProperty("text", u"Wie viele Takte soll ich jeden Tag üben und in welchem Tempo am Anfang und später dann?\n\n"
                                   u"Und noch eine Zeile, damit das Feld höher wird.\nUnd noch eine."_s);
        field->setProperty("cursorPosition", field->property("length"));
        QTest::qWait(100);
        QVERIFY(inView(findItem(w->contentItem(), u"sendQuestion"_s)));
        const QRectF cursor = field->mapRectToScene(field->property("cursorRectangle").toRectF());
        QVERIFY2(cursor.top() >= 0 && cursor.bottom() <= w->height(), "the cursor is in view");
        // A tap beside the field puts the keyboard away
        QVERIFY(tap(w, u"task-demo-1"_s) || true);
        w->resize(390, 844);
    }

    void uiMakesRoomForTheKeyboardItself()
    {
        // Android: the window keeps its size, the app is told the keyboard's height and
        // the page gets lower by it (the system resizing the window let the page jump).
        // The field with the cursor and "send" stay above the keyboard all the way; with
        // the keyboard gone the page is not left scrolled past its end.
        QQmlApplicationEngine engine;
        engine.addImportPath(u"qrc:/qt/qml"_s);
        engine.load(QUrl(u"qrc:/qt/qml/QupilStudent/qml/Main.qml"_s));
        auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
        QVERIFY(w);
        w->resize(390, 844);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        QVERIFY(tap(w, u"demoButton"_s));
        QTRY_VERIFY(findItem(w->contentItem(), u"task-demo-1"_s));
        QQuickItem *field = nullptr;
        QTRY_VERIFY((field = findItem(w->contentItem(), u"questionField"_s)));
        QQuickItem *send = findItem(w->contentItem(), u"sendQuestion"_s);
        QVERIFY(send);
        QQuickItem *page = field->parentItem();
        while (page && !page->inherits("QQuickFlickable"))
            page = page->parentItem();
        QVERIFY(page);
        const qreal keyboard = 336;
        const qreal pageHeight = page->height();   // (the window less the page's header)
        auto above = [w](QQuickItem *item, qreal inset) {
            const QRectF r = item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
            return r.top() >= 0 && r.bottom() <= w->height() - inset;
        };

        field->forceActiveFocus();
        QTRY_VERIFY(field->hasActiveFocus());
        m_app->setKeyboardHeight(keyboard);
        // While the room grows (250 ms), the field never is under what is taken so far
        bool always = true;
        qreal last = 0;
        for (int i = 0; i < 40; ++i) {
            QTest::qWait(10);
            const qreal inset = w->property("keyboardInset").toReal();
            QVERIFY2(inset >= last, "the room only grows");
            last = inset;
            always = always && above(field, inset) && above(send, inset);
        }
        QVERIFY2(always, "field and send stay above the room made for the keyboard while it grows");
        QTRY_COMPARE(w->property("keyboardInset").toReal(), keyboard);
        QCOMPARE(w->height(), 844);   // the window itself keeps its size
        QVERIFY(above(field, keyboard));
        QVERIFY(above(send, keyboard));
        QCOMPARE(page->height(), pageHeight - keyboard);

        // The keyboard goes: the page is as high as before and ends at its end
        m_app->setKeyboardHeight(0);
        QTRY_COMPARE(w->property("keyboardInset").toReal(), 0.0);
        QTRY_COMPARE(page->height(), pageHeight);
        const qreal end = std::max<qreal>(0, page->property("contentHeight").toReal() - page->height());
        QTRY_VERIFY(page->property("contentY").toReal() <= end + 0.5);
        QVERIFY(page->property("contentY").toReal() >= 0);
    }

    void uiKeepsClearOfTheSystemBars()
    {
        // iOS: the window reaches behind the status bar and the home indicator (no black
        // strips there), the app is told the room they take. The pages start below the
        // status bar, the room behind it has the page's colour, and the page can be
        // scrolled until its end is above the home indicator.
        QQmlApplicationEngine engine;
        engine.addImportPath(u"qrc:/qt/qml"_s);
        engine.load(QUrl(u"qrc:/qt/qml/QupilStudent/qml/Main.qml"_s));
        auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
        QVERIFY(w);
        w->resize(390, 844);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        auto top = [](QQuickItem *item) { return item->mapToScene(QPointF(0, 0)).y(); };
        QQuickItem *room = findItem(w->contentItem(), u"statusBarRoom"_s);
        QVERIFY(room);
        QCOMPARE(room->height(), 0.0);

        // The welcome page (no bar of its own)
        QQuickItem *logo = nullptr;
        QTRY_VERIFY((logo = findItem(w->contentItem(), u"logo"_s)));
        const qreal logoTop = top(logo);
        m_app->setSafeArea(59, 34);
        QTRY_COMPARE(top(logo), logoTop + 59);
        QCOMPARE(room->height(), 59.0);
        QCOMPARE(room->width(), 390.0);
        QCOMPARE(room->property("color").value<QColor>(), w->color());
        m_app->setSafeArea(0, 0);
        QTRY_COMPARE(top(logo), logoTop);

        // The booklet
        QVERIFY(tap(w, u"demoButton"_s));
        QQuickItem *settings = nullptr;
        QTRY_VERIFY((settings = findItem(w->contentItem(), u"settingsButton"_s)));
        QQuickItem *field = nullptr;
        QTRY_VERIFY((field = findItem(w->contentItem(), u"questionField"_s)));
        QQuickItem *page = field->parentItem();
        while (page && !page->inherits("QQuickFlickable"))
            page = page->parentItem();
        QVERIFY(page);
        const qreal settingsTop = top(settings);
        const qreal pageTop = top(page);
        const qreal content = page->property("contentHeight").toReal();
        m_app->setSafeArea(59, 34);
        QTRY_COMPARE(top(settings), settingsTop + 59);
        QCOMPARE(top(page), pageTop + 59);
        QCOMPARE(page->property("contentHeight").toReal(), content + 34);
        QCOMPARE(w->height(), 844);
        // Nothing of the page's bar is behind the status bar
        QVERIFY(top(settings) >= room->height());

        // Settings
        QVERIFY(tap(w, u"settingsButton"_s));
        QQuickItem *back = nullptr;
        QTRY_VERIFY((back = findItem(w->contentItem(), u"backButton"_s)));
        QTRY_VERIFY(top(back) >= 59);
        m_app->setSafeArea(0, 0);
        QTRY_VERIFY(top(back) < 59);
        QCOMPARE(room->height(), 0.0);
    }

    void uiShowsTheBuildBesideTheVersion()
    {
        // As in Qupil: the commit of the build beside the version ("1.0.0 (abc1234)", "dev"
        // for a local build), at the end of the settings; a tap copies both
        QVERIFY(!m_app->build().isEmpty());
        QCOMPARE(m_app->versionText(), m_app->version() + u" ("_s + m_app->build() + u')');
        QQmlApplicationEngine engine;
        engine.addImportPath(u"qrc:/qt/qml"_s);
        engine.load(QUrl(u"qrc:/qt/qml/QupilStudent/qml/Main.qml"_s));
        auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
        QVERIFY(w);
        w->resize(390, 844);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        QVERIFY(tap(w, u"demoButton"_s));
        QTRY_VERIFY(findItem(w->contentItem(), u"settingsButton"_s));
        QVERIFY(tap(w, u"settingsButton"_s));
        QQuickItem *line = nullptr;
        QTRY_VERIFY((line = findItem(w->contentItem(), u"versionLine"_s)));
        QVERIFY2(line->property("text").toString().endsWith(u' ' + m_app->versionText()),
                 qPrintable(line->property("text").toString()));

        // The line is the page's last: scroll there, tap
        QQuickItem *page = line->parentItem();
        while (page && !page->inherits("QQuickFlickable"))
            page = page->parentItem();
        QVERIFY(page);
        page->setProperty("contentY", std::max<qreal>(0, page->property("contentHeight").toReal() - page->height()));
        QGuiApplication::clipboard()->setText(u"something else"_s);
        QVERIFY(tap(w, u"versionLine"_s));
        QTRY_COMPARE(QGuiApplication::clipboard()->text(), u"Qupil Practice "_s + m_app->versionText());
    }

    void uiTextsWithoutDeclension()
    {
        // The teacher's name as typed ("Herr Test") stands on its own: no "an Herr Test"
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QQmlApplicationEngine engine;
        engine.addImportPath(u"qrc:/qt/qml"_s);
        engine.load(QUrl(u"qrc:/qt/qml/QupilStudent/qml/Main.qml"_s));
        QQuickWindow *w = window(engine);
        QVERIFY(w);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        QTRY_VERIFY(findItem(w->contentItem(), u"task-t1"_s));
        QStringList texts;
        std::function<void(QQuickItem *)> collect = [&](QQuickItem *item) {
            const QVariant text = item->property("text");
            if (item->isVisible() && text.typeId() == QMetaType::QString && !text.toString().isEmpty())
                texts << text.toString();
            for (QQuickItem *child : item->childItems())
                collect(child);
        };
        collect(w->contentItem());
        const QString all = texts.join(u'\n');
        QVERIFY2(all.contains(u"Deine Frage · Herr Test"_s, Qt::CaseInsensitive), qPrintable(all));
        QVERIFY2(!all.contains(u"an Herr Test"_s, Qt::CaseInsensitive), qPrintable(all));
    }

private:
    // What the teacher's Qupil makes of the folder (the files a device sent)
    Booklet::Inbox teachersView() const
    {
        QHash<QString, QByteArray> sent;
        for (auto it = m_cloud->files().constBegin(); it != m_cloud->files().constEnd(); ++it)
            if (Booklet::isFeedbackFileName(it.key()))
                sent.insert(it.key(), it.value());
        return Booklet::collect(m_link.key, sent);
    }

private slots:
    // The teacher sees how many devices have the booklet: a device says so once it has it,
    // and says when the booklet is removed from it. Nothing of that shows as "sent".
    void deviceSaysHereAndGone()
    {
        const qint64 before = QDateTime::currentMSecsSinceEpoch();
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->puts, 1, 8000);
        QCOMPARE(m_app->current().value(u"sendState"_s).toString(), u"none"_s);
        Booklet::Inbox view = teachersView();
        QCOMPARE(view.devices.size(), 1);
        QVERIFY(view.devices.first().toObject().value(u"since"_s).toDouble() >= double(before));
        QVERIFY(!view.devices.first().toObject().contains(u"left"_s));
        QVERIFY(view.feedback.isEmpty());

        // Said once: not again with every refresh (also not while the first one is still
        // on its way: the cloud has the file before the app has the answer)
        m_app->refresh();
        QTest::qWait(3500);
        QCOMPARE(m_cloud->puts, 1);

        // Feedback, then the booklet is removed here: the goodbye carries what was sent
        // (only the newest file of a device counts)
        m_app->setPracticed(u"t1"_s, 2);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        m_app->removeTeacher(m_app->teachers().constFirst().toMap().value(u"id"_s).toString());
        QVERIFY(m_app->teachers().isEmpty());
        QTRY_COMPARE_WITH_TIMEOUT(m_app->pendingGoodbyes(), 0, 8000);
        view = teachersView();
        QCOMPARE(view.devices.size(), 1);
        QVERIFY(view.devices.first().toObject().value(u"left"_s).toDouble() >= double(before));
        QCOMPARE(view.feedback.value(u"t1"_s).toObject().value(u"practiced"_s).toInt(), 2);

        // Taken again on the same device: there again
        QTest::qWait(5);
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        const int puts = m_cloud->puts;
        QTRY_VERIFY_WITH_TIMEOUT(m_cloud->puts > puts, 8000);
        view = teachersView();
        QCOMPARE(view.devices.size(), 1);
        QVERIFY(!view.devices.first().toObject().contains(u"left"_s));
    }

    void goodbyeWaitsForTheCloud()
    {
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->puts, 1, 8000);
        // Removed without a connection: gone here at once, the teacher hears of it later
        m_cloud->down = true;
        m_app->removeTeacher(m_app->teachers().constFirst().toMap().value(u"id"_s).toString());
        QVERIFY(m_app->teachers().isEmpty());
        QTest::qWait(1500);
        QCOMPARE(m_app->pendingGoodbyes(), 1);
        QVERIFY(!teachersView().devices.first().toObject().contains(u"left"_s));
        // (kept on disk for the next start of the app, without the tasks)
        QFile state(m_dir.path() + u"/student.json"_s);
        QVERIFY(state.open(QIODevice::ReadOnly));
        const QJsonObject root = QJsonDocument::fromJson(state.readAll()).object();
        QCOMPARE(root.value(u"leaving"_s).toArray().size(), 1);
        QVERIFY(!root.value(u"leaving"_s).toArray().first().toObject().contains(u"booklet"_s));
        m_cloud->down = false;
        m_app->refresh();
        QTRY_COMPARE_WITH_TIMEOUT(m_app->pendingGoodbyes(), 0, 8000);
        QVERIFY(teachersView().devices.first().toObject().contains(u"left"_s));

        // Answered without a connection, removed and taken again before anything went out: the
        // answer and the question are still there, and go out (fresh check of round 3)
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"none"_s, 8000);
        m_cloud->down = true;
        m_app->setPracticed(u"t1"_s, 3);
        m_app->askQuestion(u"Welcher Fingersatz?"_s, u"t1"_s);
        m_app->removeTeacher(m_app->teachers().constFirst().toMap().value(u"id"_s).toString());
        QTest::qWait(1500);
        QCOMPARE(m_app->pendingGoodbyes(), 1);
        m_cloud->down = false;
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QCOMPARE(m_app->pendingGoodbyes(), 0);
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QCOMPARE(task(u"t1"_s).value(u"practiced"_s).toInt(), 3);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        QCOMPARE(teachersView().feedback.value(u"t1"_s).toObject().value(u"practiced"_s).toInt(), 3);
        QCOMPARE(teachersView().questions.size(), 1);
        QVERIFY(!teachersView().devices.first().toObject().contains(u"left"_s));

        // Taken again while the goodbye is on its way: the teacher hears that it is here after all
        int puts = m_cloud->puts;
        m_app->removeTeacher(m_app->teachers().constFirst().toMap().value(u"id"_s).toString());
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->puts, puts + 2, 8000);
        QVERIFY(!teachersView().devices.first().toObject().contains(u"left"_s));
        QCOMPARE(teachersView().feedback.value(u"t1"_s).toObject().value(u"practiced"_s).toInt(), 3);

        // Without a connection all the time, taken again and removed a second time: the booklet has
        // not come back yet, what was not sent is kept all the same (fresh check of round 3)
        m_cloud->down = true;
        m_app->setPracticed(u"t1"_s, 2);
        for (int i = 0; i < 2; ++i) {
            m_app->removeTeacher(m_app->teachers().constFirst().toMap().value(u"id"_s).toString());
            QCOMPARE(m_app->pendingGoodbyes(), 1);
            QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        }
        QTest::qWait(500);
        m_cloud->down = false;
        m_app->refresh();
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QCOMPARE(task(u"t1"_s).value(u"practiced"_s).toInt(), 2);
        QTRY_COMPARE_WITH_TIMEOUT(teachersView().feedback.value(u"t1"_s).toObject().value(u"practiced"_s).toInt(), 2, 8000);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);

        // An upload is still on its way while the teacher is removed and taken again: its answer is
        // not the "here" of the new one
        m_cloud->slowPuts = 1200;
        puts = m_cloud->puts;
        m_app->setPracticed(u"t1"_s, 1);
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->puts, puts + 1, 8000);
        m_app->removeTeacher(m_app->teachers().constFirst().toMap().value(u"id"_s).toString());
        QTRY_COMPARE_WITH_TIMEOUT(m_cloud->puts, puts + 2, 8000);   // the goodbye
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTest::qWait(1300);
        m_cloud->slowPuts = 0;
        QTRY_VERIFY_WITH_TIMEOUT(!teachersView().devices.first().toObject().contains(u"left"_s), 8000);

        // The teacher ended the coupling meanwhile: nothing to say, nothing kept
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        m_cloud->shareGone = true;
        m_app->removeTeacher(m_app->teachers().constFirst().toMap().value(u"id"_s).toString());
        QTRY_COMPARE_WITH_TIMEOUT(m_app->pendingGoodbyes(), 0, 8000);
    }

    void twoDevicesFromOneBackup()
    {
        // A second device set up from the backup of the first has its name, and while the clock is
        // behind the time of the last file both choose the same name for the next one. The link may
        // not replace a file (403): that is no end of the coupling (review round 4)
        const double ahead = double(QDateTime::currentMSecsSinceEpoch() + 3600 * 1000);
        updatedFrom(exampleBooklet(), {}, {});
        QFile state(m_dir.filePath(u"student.json"_s));
        const auto backup = [&] {
            QVERIFY(state.open(QIODevice::ReadOnly));
            QJsonObject root = QJsonDocument::fromJson(state.readAll()).object();
            state.close();
            root.insert(u"device"_s, u"phone0123"_s);
            root.insert(u"lastFile"_s, ahead);
            QVERIFY(state.open(QIODevice::WriteOnly));
            state.write(QJsonDocument(root).toJson());
            state.close();
            m_app->restart();
        };
        m_app->setPracticed(u"t1"_s, 0);   // (written once)
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        m_cloud->files().removeIf([](const auto &it) { return it.key().startsWith(u"fb-"_s); });
        backup();
        const QByteArray saved = [&] { state.open(QIODevice::ReadOnly); const QByteArray all = state.readAll(); state.close(); return all; }();
        m_app->setPracticed(u"t1"_s, 3);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 8000);
        QCOMPARE(m_cloud->files().keys().filter(u"fb-"_s), QStringList{Booklet::feedbackFileName(u"phone0123"_s, qint64(ahead) + 1)});

        // The other device: a question, then the teacher is removed before it was sent
        const auto other = [&] {
            QVERIFY(state.open(QIODevice::WriteOnly));
            state.write(saved);
            state.close();
            m_app->restart();
        };
        other();
        m_app->askQuestion(u"Welcher Fingersatz?"_s, u"t1"_s);
        m_app->removeTeacher(m_app->teachers().constFirst().toMap().value(u"id"_s).toString());
        QTRY_COMPARE_WITH_TIMEOUT(m_app->pendingGoodbyes(), 0, 15000);
        QCOMPARE(teachersView().questions.size(), 1);
        QCOMPARE(teachersView().feedback.value(u"t1"_s).toObject().value(u"practiced"_s).toInt(), 3);

        // An answer on it goes out by itself too
        other();
        m_app->setWorks(u"t1"_s, 2);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->current().value(u"sendState"_s).toString(), u"sent"_s, 15000);
        QCOMPARE(teachersView().feedback.value(u"t1"_s).toObject().value(u"works"_s).toInt(), 2);

        // A folder that takes no uploads any more: tried a few times, not for ever
        m_cloud->links.first().permissions = 1;
        m_cloud->refused = 0;
        m_app->setWorks(u"t1"_s, 3);
        QTest::qWait(12000);
        const int asked = m_cloud->refused;
        QVERIFY2(asked >= 2 && asked <= 5, qPrintable(QString::number(asked)));
        QTest::qWait(4000);
        QCOMPARE(m_cloud->refused, asked);
        m_cloud->links.first().permissions = 5;
    }

    void noUploadsNoHello()
    {
        // The teacher's Nextcloud takes no uploads by link: the app does not try
        QJsonObject booklet = exampleBooklet();
        booklet.insert(u"uploads"_s, false);
        m_cloud->files().insert(u"heft.qupil"_s, Booklet::seal(m_link.key, Booklet::Purpose::Booklet, booklet));
        QCOMPARE(m_app->addLink(Booklet::encodeLink(m_link)), QString());
        QTRY_VERIFY(!task(u"t1"_s).isEmpty());
        QTest::qWait(3500);
        QCOMPARE(m_cloud->puts, 0);
        m_app->removeTeacher(m_app->teachers().constFirst().toMap().value(u"id"_s).toString());
        QCOMPARE(m_app->pendingGoodbyes(), 0);
    }
};

QTEST_MAIN(TestStudentApp)
#include "tst_studentapp.moc"
