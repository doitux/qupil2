// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The teacher's side of the practice book, against a fake Nextcloud: links for a
// student's folder (with and without uploads, enforced expiry), and collecting what
// the student app(s) sent back. Invented data only.

#include "Booklet.h"
#include "BookletInbox.h"
#include "Crypto.h"
#include "FakeNextcloud.h"
#include "NextcloudShares.h"
#include "QrCode.h"

#include <QDir>

#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace Qupil;

namespace {

QByteArray feedbackFile(const QByteArray &key, const QJsonObject &feedback, const QJsonArray &questions = {})
{
    return Booklet::seal(key, Booklet::Purpose::Feedback,
                         QJsonObject{{u"device"_s, u"x"_s}, {u"feedback"_s, feedback}, {u"questions"_s, questions}});
}

QJsonObject entry(int practiced, int works, double at, bool done = false)
{
    return QJsonObject{{u"practiced"_s, practiced}, {u"works"_s, works}, {u"done"_s, done}, {u"at"_s, at}};
}

} // namespace

class TestTeacherSide : public QObject
{
    Q_OBJECT

    FakeNextcloud *m_cloud = nullptr;

    NextcloudShares shares() const
    {
        return NextcloudShares(QUrl(m_cloud->url()), m_cloud->teacherLogin, m_cloud->teacherPassword);
    }

    // What the student app does with the link: read the booklet, put a file
    int studentPut(const Booklet::Link &link, const QString &name, const QByteArray &data)
    {
        QNetworkAccessManager net;
        QNetworkRequest request(Booklet::fileUrl(link, name));
        request.setRawHeader("Authorization", Booklet::authorization(link));
        request.setRawHeader("X-Requested-With", "XMLHttpRequest");
        QNetworkReply *reply = net.put(request, data);
        QSignalSpy done(reply, &QNetworkReply::finished);
        done.wait(5000);
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        delete reply;
        return status;
    }

private slots:
    void init()
    {
        delete m_cloud;
        m_cloud = new FakeNextcloud;
        QVERIFY(m_cloud->isListening());
    }
    void cleanupTestCase() { delete m_cloud; }

    void linkWithUpload()
    {
        NextcloudShares api = shares();
        const QString path = u"/Qupil/Übeheft/a1b2"_s;
        const auto share = api.createLink(path, u"Lnk-pw-0123456789"_s);
        QVERIFY2(share.has_value(), qPrintable(api.lastError()));
        QCOMPARE(share->permissions, 5);   // read + create, nothing else
        QVERIFY(share->canReceive());
        QVERIFY(!share->expires.isValid());

        // The student app can read and add, but not overwrite or delete
        Booklet::Link link{m_cloud->url(), share->token, u"Lnk-pw-0123456789"_s, Crypto::randomBytes(Crypto::KeySize)};
        m_cloud->folders[path].insert(u"heft.qupil"_s, "sealed booklet");
        QCOMPARE(studentPut(link, u"fb-dev1-1.qupil"_s, "x"), 201);
        QCOMPARE(studentPut(link, u"heft.qupil"_s, "replaced"), 403);
        QCOMPARE(m_cloud->folders[path].value(u"heft.qupil"_s), QByteArray("sealed booklet"));

        // Found again, and ended
        const auto found = api.linksFor(path);
        QVERIFY(found.has_value());
        QCOMPARE(found->size(), 1);
        QCOMPARE(found->constFirst().token, share->token);
        QVERIFY(api.remove(share->id));
        QCOMPARE(api.linksFor(path)->size(), 0);
        QCOMPARE(studentPut(link, u"fb-dev1-2.qupil"_s, "x"), 404);
        QVERIFY(api.remove(share->id));   // already gone: fine
    }

    void linkWithoutUpload()
    {
        // The admin does not allow uploads by link: read only, no feedback
        m_cloud->uploadAllowed = false;
        NextcloudShares api = shares();
        const auto share = api.createLink(u"/Qupil/Übeheft/c3d4"_s, u"Lnk-pw-0123456789"_s);
        QVERIFY2(share.has_value(), qPrintable(api.lastError()));
        QCOMPARE(share->permissions, 1);
        QVERIFY(!share->canReceive());
    }

    void enforcedExpiry()
    {
        m_cloud->expiryEnforced = true;
        m_cloud->expiryDays = 30;
        NextcloudShares api = shares();
        const auto share = api.createLink(u"/Qupil/Übeheft/e5f6"_s, u"Lnk-pw-0123456789"_s);
        QVERIFY2(share.has_value(), qPrintable(api.lastError()));
        QCOMPARE(share->expires, QDate::currentDate().addDays(30));

        // Some days later: renewed to 30 days from then
        m_cloud->links[share->token].expires = QDate::currentDate().addDays(3);
        QVERIFY(api.renew(*share));
        QCOMPARE(m_cloud->links.value(share->token).expires, QDate::currentDate().addDays(30));
    }

    void wrongPassword()
    {
        NextcloudShares api(QUrl(m_cloud->url()), m_cloud->teacherLogin, u"wrong"_s);
        QVERIFY(!api.createLink(u"/Qupil/x"_s, u"Lnk-pw-0123456789"_s));
        QVERIFY(api.lastError().startsWith(u"HTTP 401"_s));
    }

    void inboxNewestPerDevice()
    {
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        QHash<QString, QByteArray> files;
        // Phone: an old and a new upload; the new one holds everything
        files.insert(u"fb-phone-1000.qupil"_s, feedbackFile(key, {{u"t1"_s, entry(1, 1, 1000)}}));
        files.insert(u"fb-phone-2000.qupil"_s, feedbackFile(key, {{u"t1"_s, entry(3, 2, 2000)}, {u"t2"_s, entry(0, 0, 1900, true)}},
                                                            QJsonArray{QJsonObject{{u"id"_s, u"q1"_s}, {u"text"_s, u"Wie schnell?"_s}, {u"at"_s, 1950.0}}}));
        // Tablet: a later answer for t1
        files.insert(u"fb-tablet-1500.qupil"_s, feedbackFile(key, {{u"t1"_s, entry(2, 3, 2500)}}));
        // Not ours
        files.insert(u"fb-other-3000.qupil"_s, feedbackFile(Crypto::randomBytes(Crypto::KeySize), {{u"t1"_s, entry(1, 1, 9999)}}));
        files.insert(u"heft.qupil"_s, "booklet");
        files.insert(u"notes.txt"_s, "?");

        const Booklet::Inbox inbox = Booklet::collect(key, files);
        QVERIFY(inbox.changed);
        QCOMPARE(inbox.superseded, QStringList{u"fb-phone-1000.qupil"_s});
        QCOMPARE(inbox.unreadable, QStringList{u"fb-other-3000.qupil"_s});
        QCOMPARE(inbox.feedback.value(u"t1"_s).toObject().value(u"practiced"_s).toInt(), 2);   // tablet is newer
        QCOMPARE(inbox.feedback.value(u"t1"_s).toObject().value(u"works"_s).toInt(), 3);
        QVERIFY(inbox.feedback.value(u"t2"_s).toObject().value(u"done"_s).toBool());
        QCOMPARE(inbox.questions.size(), 1);
        QCOMPARE(inbox.questions.at(0).toObject().value(u"text"_s).toString(), u"Wie schnell?"_s);

        // Again with what the teacher has now: nothing new
        const Booklet::Inbox again = Booklet::collect(key, files,
            QJsonObject{{u"feedback"_s, inbox.feedback}, {u"questions"_s, inbox.questions}});
        QVERIFY(!again.changed);
        QCOMPARE(again.questions.size(), 1);
    }

    void inboxAnswersAndDays()
    {
        // The task model (format 2): what each device said, one word per day. Which of the
        // answers counts is decided at one place (DataService::applyAnswers)
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const auto answer = [](const QString &task, const QString &round, int practised, int works, double at) {
            return QJsonObject{{u"task"_s, task}, {u"round"_s, round}, {u"practised"_s, practised}, {u"works"_s, works}, {u"done"_s, false}, {u"at"_s, at}};
        };
        const auto day = [](bool on, double at) { return QJsonObject{{u"on"_s, on}, {u"at"_s, at}}; };
        const auto file = [&key](const QJsonArray &answers, const QJsonObject &days) {
            return Booklet::seal(key, Booklet::Purpose::Feedback, QJsonObject{{u"answers"_s, answers}, {u"days"_s, days}});
        };
        QHash<QString, QByteArray> files;
        files.insert(u"fb-phone-1000.qupil"_s, file({answer(u"t1"_s, u"r1"_s, 1, 1, 1000)}, {}));
        files.insert(u"fb-phone-2000.qupil"_s, file({answer(u"t1"_s, u"r1"_s, 3, 2, 1500), answer(u"t1"_s, u"r2"_s, 4, 0, 2000)},
                                                    {{u"2026-11-18"_s, day(true, 1500)}, {u"2026-11-19"_s, day(true, 1600)}}));
        files.insert(u"fb-tablet-1800.qupil"_s, file({answer(u"t1"_s, u"r1"_s, 2, 3, 1800)},
                                                     {{u"2026-11-18"_s, day(false, 1700)}, {u"2026-11-19"_s, day(false, 1100)}}));
        // A third device, read last, with an older word about a day: does not count
        files.insert(u"fb-watch-1300.qupil"_s, file({answer(u"t1"_s, u"r1"_s, 1, 1, 1300)}, {{u"2026-11-19"_s, day(false, 1200)}}));
        // Odd values: out of range, without a round, not a date
        files.insert(u"fb-odd-1900.qupil"_s, file({answer(u"t2"_s, u"r1"_s, 99, -4, 1900), answer(u"t3"_s, QString(), 1, 1, 1900),
                                                   answer(QString(5000, u'x'), u"r1"_s, 1, 1, 1900),
                                                   // Not a whole number, a text, a time that no other could ever follow
                                                   QJsonObject{{u"task"_s, u"t4"_s}, {u"round"_s, u"r1"_s}, {u"practised"_s, 2.5}, {u"at"_s, 1900.0}},
                                                   QJsonObject{{u"task"_s, u"t5"_s}, {u"round"_s, u"r1"_s}, {u"works"_s, u"well"_s}, {u"at"_s, 1900.0}},
                                                   QJsonObject{{u"task"_s, u"t6"_s}, {u"round"_s, u"r1"_s}, {u"done"_s, u"yes"_s}, {u"at"_s, 1900.0}},
                                                   answer(u"t7"_s, u"r1"_s, 1, 1, 1e300)},
                                                  {{u"soon"_s, day(true, 1900)}, {u"2026-11-19"_s, day(false, 1e300)}, {u"2026-11-16"_s, QJsonObject{{u"on"_s, u"yes"_s}, {u"at"_s, 1900.0}}},
                                                   {u"2026-11-17"_s, QJsonObject{{u"on"_s, true}, {u"at"_s, 1900.0}, {u"script"_s, u"<b>"_s}}}}));
        const Booklet::Inbox inbox = Booklet::collect(key, files);
        QStringList said;
        for (const QJsonValue &v : std::as_const(inbox.answers)) {
            const QJsonObject a = v.toObject();
            said << u"%1 %2 %3 %4"_s.arg(a.value(u"task"_s).toString(), a.value(u"round"_s).toString())
                        .arg(a.value(u"practised"_s).toInt()).arg(a.value(u"at"_s).toDouble());
        }
        said.sort();
        // Every file that can be read, also the one that goes afterwards; an answer with a value nobody
        // can choose is no answer (as "nothing chosen" it would replace a good one)
        QCOMPARE(said, (QStringList{u"t1 r1 1 1000"_s, u"t1 r1 1 1300"_s, u"t1 r1 2 1800"_s, u"t1 r1 3 1500"_s, u"t1 r2 4 2000"_s}));
        QCOMPARE(inbox.days.keys(), (QStringList{u"2026-11-17"_s, u"2026-11-18"_s, u"2026-11-19"_s}));
        QVERIFY(!inbox.days.value(u"2026-11-18"_s).toObject().value(u"on"_s).toBool(true));   // taken back on the tablet
        QVERIFY(inbox.days.value(u"2026-11-19"_s).toObject().value(u"on"_s).toBool());        // the older word loses
        QVERIFY(!inbox.days.value(u"2026-11-17"_s).toObject().contains(u"script"_s));
        QCOMPARE(inbox.superseded, QStringList{u"fb-phone-1000.qupil"_s});
    }

    void inboxKeepsWhatWasNotSaid()
    {
        // What an answer does not hold is not "nothing chosen" (review round 1 of phase 4): a device
        // that only knows "works" says nothing about "practised"
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        QHash<QString, QByteArray> files;
        files.insert(u"fb-tablet-2000.qupil"_s, Booklet::seal(key, Booklet::Purpose::Feedback,
            QJsonObject{{u"answers"_s, QJsonArray{QJsonObject{{u"task"_s, u"t1"_s}, {u"round"_s, u"r1"_s}, {u"works"_s, 2}, {u"at"_s, 2000.0}}}}}));
        files.insert(u"fb-old-3000.qupil"_s, Booklet::seal(key, Booklet::Purpose::Feedback,
            QJsonObject{{u"feedback"_s, QJsonObject{{u"t1~r1"_s, QJsonObject{{u"works"_s, 3}, {u"at"_s, 3000.0}}},
                                                    {u"t9"_s, QJsonObject{{u"works"_s, 1}, {u"at"_s, 3000.0}}}}}}));
        const Booklet::Inbox inbox = Booklet::collect(key, files,
            QJsonObject{{u"feedback"_s, QJsonObject{{u"t9"_s, QJsonObject{{u"practiced"_s, 3}, {u"works"_s, 2}, {u"done"_s, false}, {u"at"_s, 1000.0}}}}}});
        QCOMPARE(inbox.answers.size(), 2);
        for (const QJsonValue &v : std::as_const(inbox.answers)) {
            const QJsonObject a = v.toObject();
            QVERIFY(!a.contains(u"practised"_s) && !a.contains(u"done"_s));
            QCOMPARE(a.value(u"works"_s).toInt(), a.contains(u"name"_s) ? 3 : 2);
            QCOMPARE(a.value(u"name"_s).toString(), a.contains(u"task"_s) ? QString() : u"t1~r1"_s);
        }
        // Names with a round belong to the task model only; the tasks of today as before, and
        // what the newer answer does not mention stays there too
        QCOMPARE(inbox.feedback.keys(), QStringList{u"t9"_s});
        QCOMPARE(inbox.feedback.value(u"t9"_s).toObject().value(u"practiced"_s).toInt(), 3);
        QCOMPARE(inbox.feedback.value(u"t9"_s).toObject().value(u"works"_s).toInt(), 1);
    }

    void inboxOldBookPartByPart()
    {
        // The book of today: the phone said "practised", the tablet later "works", neither knew of
        // the other. Both count, whichever file is read first or came first (review round 2). A 0
        // that was sent takes back
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const auto file = [&key](const QJsonObject &answer) { return feedbackFile(key, {{u"t1"_s, answer}}); };
        const QByteArray phone = file({{u"practiced"_s, 3}, {u"at"_s, 1000.0}});
        const QByteArray tablet = file({{u"works"_s, 2}, {u"at"_s, 2000.0}});
        const auto words = [](const Booklet::Inbox &inbox) {
            const QJsonObject a = inbox.feedback.value(u"t1"_s).toObject();
            return u"%1 %2 %3 @%4"_s.arg(a.value(u"practiced"_s).toInt()).arg(a.value(u"works"_s).toInt()).arg(a.value(u"done"_s).toBool() ? 1 : 0)
                .arg(a.value(u"at"_s).toDouble());
        };
        // Both at once, under names in both orders
        for (const auto &[a, b] : {std::pair(u"a"_s, u"b"_s), std::pair(u"b"_s, u"a"_s)}) {
            const QHash<QString, QByteArray> files{{u"fb-%1-1000.qupil"_s.arg(a), phone}, {u"fb-%1-2000.qupil"_s.arg(b), tablet}};
            const Booklet::Inbox inbox = Booklet::collect(key, files);
            QCOMPARE(words(inbox), u"3 2 0 @2000"_s);
            // Read once more: nothing new
            QVERIFY(!Booklet::collect(key, files, QJsonObject{{u"feedback"_s, inbox.feedback}}).changed);
        }
        // One after the other, the newer one first and the other way round
        for (const bool newerFirst : {true, false}) {
            QHash<QString, QByteArray> files;
            files.insert(newerFirst ? u"fb-t-2000.qupil"_s : u"fb-p-1000.qupil"_s, newerFirst ? tablet : phone);
            const Booklet::Inbox first = Booklet::collect(key, files);
            files.insert(newerFirst ? u"fb-p-1000.qupil"_s : u"fb-t-2000.qupil"_s, newerFirst ? phone : tablet);
            const Booklet::Inbox second = Booklet::collect(key, files, QJsonObject{{u"feedback"_s, first.feedback}});
            QVERIFY(second.changed);
            QCOMPARE(words(second), u"3 2 0 @2000"_s);
            // The tablet's file cannot be read once: what is known stays
            const Booklet::Inbox without = Booklet::collect(key, {{u"fb-p-1000.qupil"_s, phone}}, QJsonObject{{u"feedback"_s, second.feedback}});
            QVERIFY(!without.changed);
            QCOMPARE(words(without), u"3 2 0 @2000"_s);
            // Taken back on the tablet, sent as 0
            files.insert(u"fb-t-3000.qupil"_s, file({{u"practiced"_s, 0}, {u"works"_s, 2}, {u"at"_s, 3000.0}}));
            QCOMPARE(words(Booklet::collect(key, files, QJsonObject{{u"feedback"_s, second.feedback}})), u"0 2 0 @3000"_s);
        }
        // An app of now says when each part was said: the tapped one is new, the other is not
        QHash<QString, QByteArray> files{{u"fb-t-2000.qupil"_s, tablet}};
        files.insert(u"fb-p-3000.qupil"_s, file({{u"practiced"_s, 1}, {u"works"_s, 1}, {u"at"_s, 3000.0},
                                                 {u"times"_s, QJsonObject{{u"practised"_s, 3000.0}, {u"works"_s, 1500.0}}}}));
        const Booklet::Inbox inbox = Booklet::collect(key, files);
        QCOMPARE(words(inbox), u"1 2 0 @3000"_s);
        QVERIFY(!inbox.feedback.value(u"t1"_s).toObject().contains(u"times"_s));   // stored and sent back as always
        // What Qupil put together before with a hole (0 for what nobody said) is made good
        const QJsonObject hole{{u"t1"_s, QJsonObject{{u"practiced"_s, 0}, {u"works"_s, 2}, {u"done"_s, false}, {u"at"_s, 2000.0}}}};
        QCOMPARE(words(Booklet::collect(key, {{u"fb-p-1000.qupil"_s, phone}, {u"fb-t-2000.qupil"_s, tablet}}, QJsonObject{{u"feedback"_s, hole}})),
                 u"3 2 0 @2000"_s);
    }

    void inboxWithAFileMissing()
    {
        // The book of today keeps one time. A device's file cannot be read just now: an older word
        // of another one does not come back meanwhile (fresh check of round 2)
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const auto file = [&key](const QJsonObject &answer) { return feedbackFile(key, {{u"t1"_s, answer}}); };
        const auto phone = [&file](int practised, double at) {
            return file({{u"practiced"_s, practised}, {u"works"_s, 1}, {u"at"_s, at}, {u"times"_s, QJsonObject{{u"practised"_s, at}, {u"works"_s, 500.0}}}});
        };
        const auto words = [](const Booklet::Inbox &inbox) {
            const QJsonObject a = inbox.feedback.value(u"t1"_s).toObject();
            return u"%1 %2 @%3"_s.arg(a.value(u"practiced"_s).toInt()).arg(a.value(u"works"_s).toInt()).arg(a.value(u"at"_s).toDouble());
        };
        QHash<QString, QByteArray> files{{u"fb-p-2000.qupil"_s, phone(3, 2000)}, {u"fb-t-1000.qupil"_s, file({{u"works"_s, 3}, {u"at"_s, 1000.0}})}};
        const Booklet::Inbox all = Booklet::collect(key, files);
        QCOMPARE(words(all), u"3 3 @2000"_s);
        const QJsonObject known{{u"feedback"_s, all.feedback}};
        // Not downloaded (the caller says so), or damaged
        const QHash<QString, QByteArray> without{{u"fb-p-2000.qupil"_s, phone(3, 2000)}};
        QVERIFY(!Booklet::collect(key, without, known).changed);
        QVERIFY(!Booklet::collect(key, {{u"fb-p-2000.qupil"_s, phone(3, 2000)}, {u"fb-t-1000.qupil"_s, "?"}}, known).changed);
        // What is newer than all that is known counts at once, only that
        const QHash<QString, QByteArray> later{{u"fb-p-3000.qupil"_s, phone(1, 3000)}};
        QCOMPARE(words(Booklet::collect(key, later, known)), u"1 3 @3000"_s);
        // A part nobody had said is taken too
        const QJsonObject half{{u"feedback"_s, QJsonObject{{u"t1"_s, QJsonObject{{u"works"_s, 3}, {u"at"_s, 2000.0}}}}}};
        QCOMPARE(words(Booklet::collect(key, without, half)), u"3 3 @2000"_s);
    }

    void inboxDeletesOnlyWhatIsReplaced()
    {
        // The newest file of a device is damaged: the one before still holds the answer. It is
        // read, and stays until a good one replaces it (review round 2, both reviewers)
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const auto said = [](const Booklet::Inbox &inbox) { return inbox.feedback.value(u"t1"_s).toObject().value(u"practiced"_s).toInt(-1); };
        QHash<QString, QByteArray> files;
        files.insert(u"fb-phone-1000.qupil"_s, feedbackFile(key, {{u"t1"_s, entry(1, 1, 1000)}}));
        files.insert(u"fb-phone-2000.qupil"_s, feedbackFile(key, {{u"t1"_s, entry(2, 1, 2000)}}));
        files.insert(u"fb-phone-3000.qupil"_s, feedbackFile(key, {{u"t1"_s, entry(3, 1, 3000)}}).chopped(5));
        files.insert(u"fb-phone-4000.qupil"_s, QByteArray());
        Booklet::Inbox inbox = Booklet::collect(key, files);
        QCOMPARE(said(inbox), 2);
        QCOMPARE(inbox.superseded, QStringList{u"fb-phone-1000.qupil"_s});
        QCOMPARE(inbox.unreadable, (QStringList{u"fb-phone-3000.qupil"_s, u"fb-phone-4000.qupil"_s}));
        QCOMPARE(inbox.devices.size(), 1);
        QCOMPARE(inbox.devices.at(0).toObject().value(u"at"_s).toDouble(), 2000.0);
        QVERIFY(inbox.unread.isEmpty());
        // None readable: nothing goes, nothing is known of the device
        inbox = Booklet::collect(Crypto::randomBytes(Crypto::KeySize), files);
        QVERIFY(inbox.superseded.isEmpty() && inbox.devices.isEmpty());
        QCOMPARE(inbox.unread, QStringList{u"phone"_s});
        QCOMPARE(inbox.unreadable.size(), 4);
        // A good one again: what could be read before it can go. The damaged ones, perhaps only for a
        // while, wait as long as answers do (review round 4)
        files.insert(u"fb-phone-5000.qupil"_s, feedbackFile(key, {{u"t1"_s, entry(0, 1, 5000)}}));
        inbox = Booklet::collect(key, files);
        QCOMPARE(said(inbox), 0);
        QCOMPARE(inbox.superseded, (QStringList{u"fb-phone-1000.qupil"_s, u"fb-phone-2000.qupil"_s}));
        QCOMPARE(inbox.unreadable.size(), 2);
        inbox = Booklet::collect(key, files, {}, 4500);
        QCOMPARE(inbox.superseded.size(), 4);
        QVERIFY(inbox.unreadable.isEmpty());
        // Coupled again and nothing said yet, then a damaged one: the newest good one is the only
        // sign of the device being here again, it stays although it holds no answer
        const QHash<QString, QByteArray> again{
            {u"fb-phone-1000.qupil"_s, Booklet::seal(key, Booklet::Purpose::Feedback, QJsonObject{{u"left"_s, 900.0}})},
            {u"fb-phone-2000.qupil"_s, Booklet::seal(key, Booklet::Purpose::Feedback, QJsonObject{{u"since"_s, 1900.0}})},
            {u"fb-phone-3000.qupil"_s, "?"}};
        QCOMPARE(Booklet::collect(key, again).superseded, QStringList{u"fb-phone-1000.qupil"_s});
    }

    void inboxHoldsBackWhatIsNotTaken()
    {
        // The phone changed "practised" offline, sent it, was then taken off the teacher and coupled
        // again: its newest file knows nothing of that answer any more. Just now the tablet's file
        // cannot be fetched, so the answer has to wait – and its file with it (review round 3)
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const auto file = [&key](const QJsonObject &answer) {
            return feedbackFile(key, answer.isEmpty() ? QJsonObject{} : QJsonObject{{u"t1"_s, answer}});
        };
        const QString changed = u"fb-phone-2100.qupil"_s;
        const QString first = u"fb-phone-1000.qupil"_s;
        QHash<QString, QByteArray> files{{first, file({{u"practiced"_s, 1}, {u"at"_s, 1000.0}})},
                                         {changed, file({{u"practiced"_s, 3}, {u"at"_s, 2000.0}})},
                                         {u"fb-phone-4000.qupil"_s, file({})}};
        // (stored by a Qupil of before: nobody can tell how old each part is)
        const QJsonObject known{{u"feedback"_s, QJsonObject{{u"t1"_s, QJsonObject{{u"practiced"_s, 1}, {u"works"_s, 2}, {u"at"_s, 3000.0}}}}}};
        const Booklet::Inbox waiting = Booklet::collect(key, files, known);
        QVERIFY(!waiting.changed);
        QVERIFY(!waiting.superseded.contains(changed));
        QCOMPARE(waiting.superseded, QStringList{first});   // the same is known
        // A damaged file of the tablet is the same case
        QHash<QString, QByteArray> damaged = files;
        damaged.insert(u"fb-tablet-3000.qupil"_s, "?");
        QVERIFY(!Booklet::collect(key, damaged, known).superseded.contains(changed));
        // Stored by this one, before the phone's change came in: that is newer, whether the tablet's
        // file is there or not. Its own stays while it is the only one that says so
        const Booklet::Inbox before = Booklet::collect(key, {{first, files.value(first)}, {u"fb-tablet-3000.qupil"_s, file({{u"works"_s, 2}, {u"at"_s, 3000.0}})}});
        const Booklet::Inbox missing = Booklet::collect(key, files, {{u"feedback"_s, before.feedback}});
        QCOMPARE(missing.feedback.value(u"t1"_s).toObject().value(u"practiced"_s).toInt(), 3);
        QCOMPARE(missing.feedback.value(u"t1"_s).toObject().value(u"works"_s).toInt(), 2);
        QCOMPARE(missing.superseded, QStringList{first});
        files.insert(u"fb-tablet-3000.qupil"_s, file({{u"works"_s, 2}, {u"at"_s, 3000.0}}));
        const Booklet::Inbox all = Booklet::collect(key, files, {{u"feedback"_s, before.feedback}});
        QVERIFY(all.changed);
        QCOMPARE(all.feedback.value(u"t1"_s).toObject().value(u"practiced"_s).toInt(), 3);
        QCOMPARE(all.superseded, QStringList{first});
        // A newer word about the same, wherever it is said: now it can go
        files.insert(u"fb-tablet-5000.qupil"_s, file({{u"practiced"_s, 2}, {u"works"_s, 2}, {u"at"_s, 5000.0}}));
        QCOMPARE(Booklet::collect(key, files, known).superseded, (QStringList{first, changed, u"fb-tablet-3000.qupil"_s}));
        // The usual case: the device's newest file still says it, the older one is not needed
        const QHash<QString, QByteArray> usual{{changed, file({{u"practiced"_s, 3}, {u"at"_s, 2000.0}})},
                                               {u"fb-phone-2500.qupil"_s, file({{u"practiced"_s, 3}, {u"done"_s, true}, {u"at"_s, 2400.0}})}};
        QCOMPARE(Booklet::collect(key, usual, known).superseded, QStringList{changed});
    }

    void inboxKeepsTheOnlyFileOfAWord_data()
    {
        QTest::addColumn<QString>("second");
        QTest::newRow("coupled again") << u"tablet"_s;
        QTest::newRow("two devices with one name") << u"phone"_s;   // one set up from the other's backup
    }

    void inboxKeepsTheOnlyFileOfAWord()
    {
        // The book of today keeps one time per answer: how old each part is stands in the files
        // only. With every file there, "Klappt" of the tablet is newer than the phone's. Then the
        // tablet's newest file does not say it any more (coupled again, or another device of the
        // same name wrote it). When its older one goes, the phone's old "Klappt" comes back for good
        // (fresh check of round 3)
        QFETCH(QString, second);
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const auto file = [&key](const QJsonObject &answer) {
            return feedbackFile(key, answer.isEmpty() ? QJsonObject{} : QJsonObject{{u"t1"_s, answer}});
        };
        const QJsonObject phone{{u"practiced"_s, 3}, {u"works"_s, 1}, {u"at"_s, 20.0},
                                {u"times"_s, QJsonObject{{u"practised"_s, 20.0}, {u"works"_s, 5.0}}}};
        const QJsonObject tablet{{u"works"_s, 3}, {u"at"_s, 10.0}};
        const QString only = u"fb-%1-10.qupil"_s.arg(second);
        QHash<QString, QByteArray> files{{u"fb-phone-20.qupil"_s, file(phone)}, {only, file(tablet)}};
        QJsonObject known;
        const auto look = [&] {
            const Booklet::Inbox inbox = Booklet::collect(key, files, known);
            known = {{u"feedback"_s, inbox.feedback}};
            for (const QString &gone : inbox.superseded)
                files.remove(gone);
            return u"%1 %2"_s.arg(inbox.feedback.value(u"t1"_s).toObject().value(u"practiced"_s).toInt())
                             .arg(inbox.feedback.value(u"t1"_s).toObject().value(u"works"_s).toInt());
        };
        QCOMPARE(look(), u"3 3"_s);
        if (second == u"tablet")
            files.insert(u"fb-tablet-30.qupil"_s, file({}));
        for (int i = 0; i < 3; ++i)
            QCOMPARE(look(), u"3 3"_s);
        QVERIFY(files.contains(only));
        // Said again later: the old one is not needed any more, none piles up
        files.insert(u"fb-%1-40.qupil"_s.arg(second), file({{u"works"_s, 2}, {u"at"_s, 40.0}}));
        QCOMPARE(look(), u"3 2"_s);
        QVERIFY(!files.contains(only));
        QCOMPARE(look(), u"3 2"_s);
        QCOMPARE(files.size(), 2);
    }

    void inboxKeepsTheOnlyFileOfAQuestion()
    {
        // Questions and practice days are one field each, too: two devices of the teacher that took in
        // different files keep the one or the other. So the only file with a question, or with the
        // newest word of a day, stays (review round 8)
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const auto file = [&key](const QJsonArray &questions, const QJsonObject &days = {}) {
            return Booklet::seal(key, Booklet::Purpose::Feedback, QJsonObject{{u"questions"_s, questions}, {u"days"_s, days}});
        };
        const auto question = [](const QString &id, double at) { return QJsonObject{{u"id"_s, id}, {u"text"_s, u"Wann?"_s}, {u"at"_s, at}}; };
        const auto day = [](bool on, double at) { return QJsonObject{{u"on"_s, on}, {u"at"_s, at}}; };
        const QString before = u"fb-phone-1000.qupil"_s, now = u"fb-phone-3000.qupil"_s, later = u"fb-phone-4000.qupil"_s;
        const QJsonArray one{question(u"q1"_s, 900)}, two{question(u"q2"_s, 2900)}, both{question(u"q1"_s, 900), question(u"q2"_s, 2900)};
        // Known here already, still it stays; when it may not wait any longer it goes
        const QJsonObject known{{u"questions"_s, both}};
        QHash<QString, QByteArray> files{{before, file(one)}, {now, file(two)}};
        QCOMPARE(Booklet::collect(key, files, known).superseded, QStringList());
        QCOMPARE(Booklet::collect(key, files, known, 901).superseded, QStringList{before});
        // The other device of the teacher, which knows nothing: both are there
        QCOMPARE(Booklet::collect(key, files, {}).questions.size(), 2);
        // The usual case: the newest file has it too
        files.insert(later, file(both));
        QCOMPARE(Booklet::collect(key, files, known).superseded, (QStringList{before, now}));
        // Also when another device's file has it
        QCOMPARE(Booklet::collect(key, {{before, file(one)}, {now, file(two)}, {u"fb-tablet-2000.qupil"_s, file(one)}}, known).superseded, QStringList{before});
        // What is no question keeps no file
        QCOMPARE(Booklet::collect(key, {{before, file({QJsonObject{{u"id"_s, u"q9"_s}, {u"text"_s, u" "_s}, {u"at"_s, 900.0}}})}, {now, file(two)}}, known).superseded, QStringList{before});

        // Days: the newest word counts, also when it takes one back
        const QString tuesday = u"2026-11-17"_s, friday = u"2026-11-20"_s;
        const QByteArray old = file({}, {{tuesday, day(false, 900)}});
        QCOMPARE(Booklet::collect(key, {{before, old}, {now, file({}, {{friday, day(true, 2900)}})}}, {}).superseded, QStringList());
        QCOMPARE(Booklet::collect(key, {{before, old}, {now, file({}, {{friday, day(true, 2900)}})}}, {}, 901).superseded, QStringList{before});
        QCOMPARE(Booklet::collect(key, {{before, old}, {now, file({}, {{tuesday, day(true, 2900)}})}}, {}).superseded, QStringList{before});
    }

    void equalTimesOfPracticeDaysGiveTheSameResult()
    {
        // Two devices from one backup can say different things at one time. Whichever file is read
        // first, and whichever goes: "practised" counts (review round 9)
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const QString tuesday = u"2026-11-17"_s;
        const auto file = [&](bool on) {
            return Booklet::seal(key, Booklet::Purpose::Feedback, QJsonObject{{u"days"_s, QJsonObject{{tuesday, QJsonObject{{u"on"_s, on}, {u"at"_s, 900.0}}}}}});
        };
        for (const bool first : {false, true}) {
            const QHash<QString, QByteArray> files{{u"fb-phone-1000.qupil"_s, file(first)}, {u"fb-phone-3000.qupil"_s, file(!first)}};
            const Booklet::Inbox both = Booklet::collect(key, files, {});
            QCOMPARE(both.days.value(tuesday).toObject().value(u"on"_s), QJsonValue(true));
            QHash<QString, QByteArray> left = files;
            for (const QString &gone : both.superseded)
                left.remove(gone);
            QCOMPARE(Booklet::collect(key, left, {}).days.value(tuesday).toObject().value(u"on"_s), QJsonValue(true));
        }
    }

    void whatIsKnownKeepsItsAge_data()
    {
        QTest::addColumn<bool>("deleted");
        QTest::newRow("deleted by a Qupil of before") << true;
        QTest::newRow("damaged for a while") << false;
    }

    void whatIsKnownKeepsItsAge()
    {
        // The file that alone says "a lot" is gone: a Qupil of before on the teacher's other device
        // deleted it, or it cannot be opened just now. All files that are there can be read, still
        // they are not all there was: what is known and newer than their word stays (review round 4)
        QFETCH(bool, deleted);
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const auto file = [&key](const QJsonObject &answer) {
            return feedbackFile(key, answer.isEmpty() ? QJsonObject{} : QJsonObject{{u"t1"_s, answer}});
        };
        const QString only = u"fb-phone-100.qupil"_s;
        const QString tablet = u"fb-tablet-200.qupil"_s;
        const auto words = [](const Booklet::Inbox &inbox) {
            const QJsonObject a = inbox.feedback.value(u"t1"_s).toObject();
            return u"%1 %2 @%3"_s.arg(a.value(u"practiced"_s).toInt()).arg(a.value(u"works"_s).toInt()).arg(a.value(u"at"_s).toDouble());
        };
        QHash<QString, QByteArray> files{{only, file({{u"practiced"_s, 3}, {u"at"_s, 100.0}})},
                                         {tablet, file({{u"practiced"_s, 1}, {u"works"_s, 2}, {u"at"_s, 200.0},
                                                        {u"times"_s, QJsonObject{{u"practised"_s, 50.0}, {u"works"_s, 200.0}}}})},
                                         {u"fb-phone-300.qupil"_s, file({})}};
        Booklet::Inbox inbox = Booklet::collect(key, files);
        QCOMPARE(words(inbox), u"3 2 @200"_s);
        QVERIFY(!inbox.superseded.contains(only));
        QJsonObject known{{u"feedback"_s, inbox.feedback}};
        if (deleted)
            files.remove(only);
        else
            files.insert(only, "?");
        inbox = Booklet::collect(key, files, known);
        QCOMPARE(words(inbox), u"3 2 @200"_s);
        QVERIFY(!inbox.changed);
        QVERIFY(!inbox.superseded.contains(only));   // never read: nobody knows what it says
        // Stored by a Qupil that did not note how old each part is: as old as the whole answer, when
        // no file says the same
        QJsonObject plain = inbox.feedback.value(u"t1"_s).toObject();
        for (const QString &k : plain.keys())
            if (k != u"practiced" && k != u"works" && k != u"done" && k != u"at")
                plain.remove(k);
        known = {{u"feedback"_s, QJsonObject{{u"t1"_s, plain}}}};
        QCOMPARE(words(Booklet::collect(key, files, known)), u"3 2 @200"_s);
        // A newer word counts, only for what it says; the rest keeps its age
        files.insert(u"fb-tablet-400.qupil"_s, file({{u"practiced"_s, 1}, {u"works"_s, 3}, {u"at"_s, 400.0},
                                                     {u"times"_s, QJsonObject{{u"practised"_s, 50.0}, {u"works"_s, 400.0}}}}));
        inbox = Booklet::collect(key, files, known);
        QCOMPARE(words(inbox), u"3 3 @400"_s);
        files.insert(u"fb-phone-500.qupil"_s, file({{u"practiced"_s, 2}, {u"at"_s, 210.0}}));
        QCOMPARE(words(Booklet::collect(key, files, {{u"feedback"_s, inbox.feedback}})), u"2 3 @400"_s);
    }

    void nothingOfAQupilOfBeforeIsNoWord()
    {
        // A Qupil of before writes "nothing" for every part a file does not hold. The file it read is
        // gone by now, so nobody can see that any more: still it takes no answer away (fresh check
        // after round 4). What it wrote as chosen counts as said with the answer
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const QHash<QString, QByteArray> files{
            {u"fb-phone-20.qupil"_s, feedbackFile(key, {{u"t1"_s, QJsonObject{{u"practiced"_s, 2}, {u"works"_s, 3}, {u"done"_s, true}, {u"at"_s, 20.0},
                {u"times"_s, QJsonObject{{u"practised"_s, 20.0}, {u"works"_s, 10.0}, {u"done"_s, 10.0}}}}}})},
            {u"fb-tablet-35.qupil"_s, feedbackFile(key, {{u"t1"_s, QJsonObject{{u"practiced"_s, 2}, {u"at"_s, 35.0}}}})}};
        const QJsonObject known{{u"t1"_s, QJsonObject{{u"practiced"_s, 1}, {u"works"_s, 0}, {u"done"_s, false}, {u"at"_s, 30.0}}}};
        QJsonObject now = Booklet::collect(key, files, {{u"feedback"_s, known}}).feedback.value(u"t1"_s).toObject();
        QCOMPARE(now.value(u"practiced"_s).toInt(), 2);
        QCOMPARE(now.value(u"works"_s).toInt(), 3);
        QVERIFY(now.value(u"done"_s).toBool());
        now = Booklet::collect(key, {{u"fb-phone-20.qupil"_s, files.value(u"fb-phone-20.qupil"_s)}}, {{u"feedback"_s, known}}).feedback.value(u"t1"_s).toObject();
        QCOMPARE(now.value(u"practiced"_s).toInt(), 1);
        QCOMPARE(now.value(u"works"_s).toInt(), 3);
        // The very answer it took is there: then its parts are as old as that file says
        const QJsonObject whole{{u"practiced"_s, 1}, {u"works"_s, 2}, {u"at"_s, 200.0}, {u"times"_s, QJsonObject{{u"practised"_s, 50.0}, {u"works"_s, 200.0}}}};
        const QHash<QString, QByteArray> there{{u"fb-phone-100.qupil"_s, feedbackFile(key, {{u"t1"_s, QJsonObject{{u"practiced"_s, 3}, {u"at"_s, 100.0}}}})},
                                               {u"fb-tablet-200.qupil"_s, feedbackFile(key, {{u"t1"_s, whole}})}};
        const QJsonObject taken{{u"t1"_s, QJsonObject{{u"practiced"_s, 1}, {u"works"_s, 2}, {u"done"_s, false}, {u"at"_s, 200.0}}}};
        now = Booklet::collect(key, there, {{u"feedback"_s, taken}}).feedback.value(u"t1"_s).toObject();
        QCOMPARE(now.value(u"practiced"_s).toInt(), 3);
    }

    void inboxKeepsOneFileForAWord()
    {
        // Two older files say the same newest word: one of them is enough, the later one
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const QByteArray same = feedbackFile(key, {{u"t1"_s, QJsonObject{{u"works"_s, 3}, {u"at"_s, 1000.0}}}});
        const QHash<QString, QByteArray> files{{u"fb-phone-1000.qupil"_s, same}, {u"fb-phone-1500.qupil"_s, same},
                                               {u"fb-phone-2000.qupil"_s, feedbackFile(key, {})}};
        const QStringList superseded = Booklet::collect(key, files).superseded;
        QCOMPARE(superseded.size(), 1);
        QCOMPARE(superseded.first(), u"fb-phone-1000.qupil"_s);
    }

    void oldWordsKeepNoFile()
    {
        // Coupled again and again, each time after an answer to another task: every file alone says
        // something. After the days answers can wait it is stored long since and the file goes; what
        // it said stays (review round 4)
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        QHash<QString, QByteArray> files;
        for (int i = 1; i <= 5; ++i)
            files.insert(u"fb-phone-%1.qupil"_s.arg(i * 1000), feedbackFile(key, {{u"t%1"_s.arg(i), QJsonObject{{u"works"_s, 3}, {u"at"_s, i * 1000.0}}}}));
        files.insert(u"fb-phone-6000.qupil"_s, feedbackFile(key, {}));
        QJsonObject known;
        const auto look = [&](double oldest) {
            const Booklet::Inbox inbox = Booklet::collect(key, files, known, oldest);
            known = {{u"feedback"_s, inbox.feedback}};
            for (const QString &gone : inbox.superseded)
                files.remove(gone);
            return inbox.feedback.size();
        };
        QCOMPARE(look(0), 5);
        QCOMPARE(files.size(), 6);
        QCOMPARE(look(3000), 5);
        QCOMPARE(files.size(), 4);   // said at 3000 or later, and the newest file
        QCOMPARE(look(7000), 5);
        QCOMPARE(files.keys(), QStringList{u"fb-phone-6000.qupil"_s});
    }

    void inboxReadsBeforeItDeletes()
    {
        // The phone's clock was put back: the later upload has the earlier name. It is read before
        // it goes, whatever the names say (review round 2)
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const auto file = [&key](const QJsonObject &content) { return Booklet::seal(key, Booklet::Purpose::Feedback, content); };
        QHash<QString, QByteArray> files;
        files.insert(u"fb-phone-9000.qupil"_s, file({{u"feedback"_s, QJsonObject{{u"t1"_s, entry(1, 1, 9000)}}}}));
        files.insert(u"fb-phone-2000.qupil"_s, file({{u"feedback"_s, QJsonObject{{u"t1"_s, entry(3, 1, 9001)}}},
            {u"answers"_s, QJsonArray{QJsonObject{{u"task"_s, u"n1"_s}, {u"round"_s, u"r1"_s}, {u"works"_s, 2}, {u"at"_s, 9001.0}}}},
            {u"days"_s, QJsonObject{{u"2026-11-18"_s, QJsonObject{{u"on"_s, true}, {u"at"_s, 9001.0}}}}},
            {u"questions"_s, QJsonArray{QJsonObject{{u"id"_s, u"q1"_s}, {u"text"_s, u"Wie schnell?"_s}, {u"at"_s, 2000.0}}}}}));
        const Booklet::Inbox inbox = Booklet::collect(key, files);
        QCOMPARE(inbox.superseded, QStringList());   // it alone says what counts for t1
        // One in between with an older word is not kept beside it
        files.insert(u"fb-phone-9001.qupil"_s, file({}));
        QCOMPARE(Booklet::collect(key, files).superseded, QStringList{u"fb-phone-9000.qupil"_s});
        files.remove(u"fb-phone-9001.qupil"_s);
        const QJsonObject later{{u"feedback"_s, QJsonObject{{u"t1"_s, entry(3, 1, 9002)}}}};
        files.insert(u"fb-phone-9002.qupil"_s, file(later));
        QCOMPARE(Booklet::collect(key, files).superseded, QStringList{u"fb-phone-9000.qupil"_s});   // the day and the question
        QJsonObject all = later;
        all.insert(u"days"_s, QJsonObject{{u"2026-11-18"_s, QJsonObject{{u"on"_s, true}, {u"at"_s, 9001.0}}}});
        all.insert(u"questions"_s, QJsonArray{QJsonObject{{u"id"_s, u"q1"_s}, {u"text"_s, u"Wie schnell?"_s}, {u"at"_s, 2000.0}}});
        files.insert(u"fb-phone-9002.qupil"_s, file(all));
        QCOMPARE(Booklet::collect(key, files).superseded, (QStringList{u"fb-phone-2000.qupil"_s, u"fb-phone-9000.qupil"_s}));
        QCOMPARE(inbox.feedback.value(u"t1"_s).toObject().value(u"practiced"_s).toInt(), 3);
        QCOMPARE(inbox.answers.size(), 1);
        QCOMPARE(inbox.days.keys(), QStringList{u"2026-11-18"_s});
        QCOMPARE(inbox.questions.size(), 1);
    }

    void inboxDevices()
    {
        // Which devices have the booklet: the newest file of each says since when, and
        // whether the booklet was removed there. A file of an app before that still counts
        // as a device (it sent feedback); someone else's file does not.
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const auto file = [&key](double since, double left) {
            QJsonObject content{{u"device"_s, u"x"_s}, {u"feedback"_s, QJsonObject{}}, {u"questions"_s, QJsonArray{}}};
            if (since > 0)
                content.insert(u"since"_s, since);
            if (left > 0)
                content.insert(u"left"_s, left);
            return Booklet::seal(key, Booklet::Purpose::Feedback, content);
        };
        QHash<QString, QByteArray> files;
        files.insert(u"fb-phone-1000.qupil"_s, file(900, 0));
        files.insert(u"fb-tablet-1500.qupil"_s, file(1400, 0));
        files.insert(u"fb-tablet-2600.qupil"_s, file(1400, 2600));    // removed from the tablet
        files.insert(u"fb-old-1200.qupil"_s, feedbackFile(key, {{u"t1"_s, entry(1, 1, 1200)}}));
        files.insert(u"fb-other-3000.qupil"_s, feedbackFile(Crypto::randomBytes(Crypto::KeySize), {}));
        Booklet::Inbox inbox = Booklet::collect(key, files);
        QCOMPARE(inbox.devices.size(), 3);
        const auto device = [&inbox](const QString &name) {
            for (const QJsonValue &v : std::as_const(inbox.devices))
                if (v.toObject().value(u"device"_s).toString() == name)
                    return v.toObject();
            return QJsonObject();
        };
        QCOMPARE(device(u"phone"_s).value(u"since"_s).toDouble(), 900.0);
        QVERIFY(!device(u"phone"_s).contains(u"left"_s));
        QCOMPARE(device(u"tablet"_s).value(u"left"_s).toDouble(), 2600.0);
        QCOMPARE(device(u"tablet"_s).value(u"at"_s).toDouble(), 2600.0);
        QVERIFY(!device(u"old"_s).contains(u"since"_s) && !device(u"old"_s).contains(u"left"_s));
        QVERIFY(device(u"other"_s).isEmpty());
        // Taken again on the tablet: the newest file has no "left"
        files.insert(u"fb-tablet-3000.qupil"_s, file(3000, 0));
        inbox = Booklet::collect(key, files);
        QVERIFY(!device(u"tablet"_s).contains(u"left"_s));
        QCOMPARE(device(u"tablet"_s).value(u"since"_s).toDouble(), 3000.0);
    }

    void qrCode()
    {
        Booklet::Link link{u"https://cloud.musikschule.example.org"_s, u"AbCdEfGhIjKlMnO"_s,
                           u"Lnk-pw-ABCDEFGHIJKLMNOPQRST"_s, Crypto::randomBytes(Crypto::KeySize)};
        const QString text = Booklet::encodeLink(link);
        const QrCode::Code code = QrCode::encode(text);
        QVERIFY(!code.isEmpty());
        QVERIFY2(code.size <= 77, "small enough to scan from a phone screen at arm's length");   // version 15
        const QImage image = QrCode::toImage(code, 6);
        QCOMPARE(image.width(), (code.size + 8) * 6);
        QCOMPARE(image.pixelColor(2, 2), QColor(Qt::white));            // quiet zone
        QCOMPARE(image.pixelColor(4 * 6 + 1, 4 * 6 + 1), QColor(Qt::black));   // finder pattern
        QVERIFY(QrCode::toSvgPath(code).startsWith(u"M4 4h7v1h-7z"_s));
        // For checking it with a real reader by hand (zxing): QUPIL_QR_OUT=<file>.png
        if (qEnvironmentVariableIsSet("QUPIL_QR_OUT"))
            image.save(qEnvironmentVariable("QUPIL_QR_OUT"));
        QVERIFY(QrCode::encode(QString(5000, u'x')).isEmpty());
    }

    void inboxCleansValues()
    {
        // A changed app (or a broken file) cannot put odd values into the teacher's Qupil
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        QJsonObject odd{{u"practiced"_s, 99}, {u"works"_s, -4}, {u"at"_s, 10.0}, {u"script"_s, u"<b>x</b>"_s}};
        QHash<QString, QByteArray> files{{u"fb-a-10.qupil"_s, feedbackFile(key, {{u"t1"_s, odd}},
            QJsonArray{QJsonObject{{u"id"_s, u""_s}, {u"text"_s, u"no id"_s}},
                       QJsonObject{{u"id"_s, u"q2"_s}, {u"text"_s, u"   "_s}},
                       QJsonObject{{u"id"_s, u"q3"_s}, {u"text"_s, QString(5000, u'a')}, {u"at"_s, 5.0}}})}};
        const Booklet::Inbox inbox = Booklet::collect(key, files);
        const QJsonObject t1 = inbox.feedback.value(u"t1"_s).toObject();
        QCOMPARE(t1.value(u"practiced"_s).toInt(), 3);
        QCOMPARE(t1.value(u"works"_s).toInt(), 0);
        QVERIFY(!t1.contains(u"script"_s));
        QCOMPARE(inbox.questions.size(), 1);
        QCOMPARE(inbox.questions.at(0).toObject().value(u"text"_s).toString().size(), 1000);
    }
};

QTEST_MAIN(TestTeacherSide)
#include "tst_teacherside.moc"
