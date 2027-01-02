// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

// Archiving a student (D-29, I-20, S1): an entry counts only when it was stored and reads
// back exactly; archiving again never loses the earlier content. Invented data only.

#include <QRegularExpression>
#include <QGuiApplication>
#include <QSemaphore>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>
#include <QTranslator>

#include <memory>
#include <utility>

#include "ArchiveFormat.h"
#include "Clock.h"
#include "DataService.h"
#include "Database.h"
#include "DocumentService.h"
#include "LegacyFixture.h"
#include "LegacyImporter.h"
#include "Schema.h"
#include "Store.h"
#include "TextPack.h"

using namespace Qt::StringLiterals;
using namespace Qupil;

class TestArchive : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    Database *m_db = nullptr;
    Store *m_store = nullptr;
    DataService *m_data = nullptr;
    DocumentService *m_docs = nullptr;
    QString m_student, m_membership;

    QList<QVariantMap> entriesOf(const QString &forename) const
    {
        return m_store->select(u"student_archive"_s, u"deleted = 0 AND forename = ?"_s, { forename }, u"archived_on, id"_s);
    }

private slots:
    void init()
    {
        delete m_docs;
        delete m_data;
        delete m_store;
        delete m_db;
        QFile::remove(m_dir.filePath(u"q.db"_s));
        m_db = new Database;
        QVERIFY(m_db->open(m_dir.filePath(u"q.db"_s)));
        m_store = new Store(m_db);
        m_data = new DataService(m_store, nullptr);
        m_docs = new DocumentService(m_data, nullptr);
        m_student = m_store->create(u"student"_s, { { u"forename"_s, u"Lena"_s }, { u"surname"_s, u"Beispiel"_s } });
        const QString lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 1 }, { u"start_time"_s, u"14:00"_s },
                                                              { u"end_time"_s, u"14:45"_s }, { u"active"_s, 1 } });
        m_membership = m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, m_student },
                                                          { u"start_date"_s, u"2024-09-01"_s } });
        QVERIFY(!m_store->create(u"note"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-11-03"_s },
                                              { u"content"_s, u"Tonleiter D-Dur, zwei Oktaven"_s } }).isEmpty());
    }
    void cleanupTestCase()
    {
        delete m_docs;
        delete m_data;
        delete m_store;
        delete m_db;
    }

    void archiveReadsBack()
    {
        const QString id = m_docs->archiveStudent(m_student);
        QVERIFY(!id.isEmpty());
        const QVariantMap entry = m_store->get(u"student_archive"_s, id);
        QCOMPARE(entry.value(u"deleted"_s).toInt(), 0);
        const QString html = TextPack::unpack(entry.value(u"content"_s).toString());
        QVERIFY(html.contains(u"Tonleiter D-Dur"_s));
        QVERIFY(html.contains(u"Lena"_s));
        QCOMPARE(entriesOf(u"Lena"_s).size(), 1);
    }

    void theArchiveHasWhatTheSyncJustBrought_data()
    {
        QTest::addColumn<bool>("ofEvent");
        QTest::newRow("student") << false;
        QTest::newRow("event") << true;
    }

    void theArchiveHasWhatTheSyncJustBrought()
    {
        // "Archivieren und löschen" while the sync writes from its own connection: archiving waits,
        // and the archive holds what is there then. The deletion takes all of it, so a note that
        // came during the wait would be nowhere (S1, review round 14)
        QFETCH(bool, ofEvent);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Wintervorspiel"_s }, { u"date"_s, u"2026-12-11"_s } });
        const QString tablet = u"0190a0b0-0000-7000-8000-0000000000d4"_s;
        const qint64 time = HybridClock::make(QDateTime::currentMSecsSinceEpoch() + 1000, 0);
        const QVariantMap note { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-12-01"_s }, { u"content"_s, u"Bourrée auswendig"_s } };
        const Change came = ofEvent ? Change { tablet, 1, time, u"event"_s, event, { { u"location"_s, u"Bourrée-Saal"_s } } }
                                    : Change { tablet, 1, time, u"note"_s, u"0190a0b0-2222-7000-8000-00000000000a"_s, note };
        QSemaphore written;
        bool synced = false;
        std::unique_ptr<QThread> sync(QThread::create([&] {
            Database other;
            if (!other.open(m_dir.filePath(u"q.db"_s))) {
                written.release();
                return;
            }
            Store theirs(&other);
            theirs.beginBatch();
            const bool ok = theirs.applyRemote({ came }) == 1;
            written.release();
            QThread::msleep(300);
            synced = theirs.endBatch(ok);
        }));
        sync->start();
        written.acquire();
        const QString id = ofEvent ? m_docs->archiveEvent(event) : m_docs->archiveStudent(m_student);
        QVERIFY(sync->wait());
        QVERIFY(synced && !id.isEmpty());
        const QString html = TextPack::unpack(m_store->get(ofEvent ? u"event_archive"_s : u"student_archive"_s, id).value(u"content"_s).toString());
        QVERIFY(html.contains(u"Bourrée"_s));
    }

    void archivingAgainKeepsEarlierContent()
    {
        // First archive, then a new note, then archive again: the new entry has the new
        // note, and the earlier content is still there as an entry of its own
        const QString one = m_docs->archiveStudent(m_student);
        const QString first = m_store->get(u"student_archive"_s, one).value(u"content"_s).toString();
        QVERIFY(!first.isEmpty());
        QVERIFY(!m_store->create(u"note"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-12-01"_s },
                                              { u"content"_s, u"Vorspiel Bourrée vorbereitet"_s } }).isEmpty());
        const QString two = m_docs->archiveStudent(m_student);
        QVERIFY(!two.isEmpty() && two != one);

        const QList<QVariantMap> entries = entriesOf(u"Lena"_s);
        QCOMPARE(entries.size(), 2);
        QVERIFY(TextPack::unpack(m_store->get(u"student_archive"_s, two).value(u"content"_s).toString()).contains(u"Vorspiel Bourrée"_s));
        QCOMPARE(m_store->get(u"student_archive"_s, one).value(u"content"_s).toString(), first);   // byte for byte
    }

    void sameContentAddsNoCopy()
    {
        // Archiving twice without any change in between: nothing could be lost, no second entry
        const QString one = m_docs->archiveStudent(m_student);
        QVERIFY(!one.isEmpty());
        QCOMPARE(m_docs->archiveStudent(m_student), one);
        QCOMPARE(entriesOf(u"Lena"_s).size(), 1);
    }

    void readErrorStopsArchiving()
    {
        // A table that cannot be read (here: gone) must not look like "no tasks": nothing is
        // archived, so nothing can be deleted on an incomplete archive (S1)
        QSqlQuery q(m_db->connection());
        QVERIFY(q.exec(u"ALTER TABLE task RENAME TO task_unreadable"_s));
        QVERIFY(m_docs->archiveStudent(m_student).isEmpty());
        QVERIFY(m_store->select(u"student_archive"_s).isEmpty());
        QVERIFY(q.exec(u"ALTER TABLE task_unreadable RENAME TO task"_s));
        QVERIFY(!m_docs->archiveStudent(m_student).isEmpty());   // readable again: archived
    }

    void noProgrammeReplacesAnotherInTheArchive()
    {
        // Two events of the same day, time and title, and one archived again after its programme was
        // emptied: every programme stays in the archive (S1, fresh check after review round 14)
        const auto event = [this](const QString &piece) {
            const QString id = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-12-11"_s } });
            return m_data->addExternal(id, { { u"title"_s, piece } }) ? id : QString();
        };
        const QString one = event(u"Bourrée"_s), two = event(u"Gavotte"_s);
        QVERIFY(!one.isEmpty() && !two.isEmpty());
        const auto archived = [this] {
            QStringList all;
            for (const QVariantMap &e : m_store->select(u"event_archive"_s, u"deleted = 0"_s))
                all << TextPack::unpack(e.value(u"content"_s).toString());
            return all;
        };
        QVERIFY(!m_docs->archiveEvent(one).isEmpty());
        QVERIFY(!m_docs->archiveEvent(two).isEmpty());
        QCOMPARE(archived().filter(u"Bourrée"_s).size(), 1);
        QCOMPARE(archived().filter(u"Gavotte"_s).size(), 1);

        // Without a change no second entry
        const QString again = m_docs->archiveEvent(one);
        QVERIFY(!again.isEmpty());
        QCOMPARE(archived().size(), 2);

        const QVariantList programme = m_data->event(one).value(u"programme"_s).toList();
        QVERIFY(m_data->removeFromProgramme(programme.first().toMap().value(u"itemId"_s).toString()));
        QVERIFY(!m_docs->archiveEvent(one).isEmpty());
        QCOMPARE(archived().size(), 3);
        QCOMPARE(archived().filter(u"Bourrée"_s).size(), 1);
    }

    void aSingleRecordThatCannotBeReadStopsArchiving()
    {
        // Not only a list: one record read by its id, too (fresh check after review round 14)
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-12-11"_s } });
        QVERIFY(m_data->addExternal(event, { { u"title"_s, u"Bourrée"_s } }));
        QSqlQuery q(m_db->connection());
        QVERIFY(q.exec(u"ALTER TABLE external_piece RENAME TO external_piece_unreadable"_s));
        const QString refused = m_docs->archiveEvent(event);
        QVERIFY(q.exec(u"ALTER TABLE external_piece_unreadable RENAME TO external_piece"_s));
        QCOMPARE(refused, QString());
        QVERIFY(m_store->select(u"event_archive"_s, u"deleted = 0"_s).isEmpty());
    }

    void anUnchangedProgrammeAcrossNewYearAddsNoCopy()
    {
        // The page's foot holds the year and Qupil's version, a player's age changes with a birthday:
        // neither makes another programme (OP-114)
        const auto now = qScopeGuard([] { Clock::pretend({}); });
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-12-11"_s } });
        QVERIFY(m_store->update(u"student"_s, m_student, { { u"birthday"_s, u"2015-12-30"_s } }));
        const QString piece = m_data->addPiece(m_membership, { { u"title"_s, u"Bourrée"_s } }, false);
        QVERIFY(m_data->addToProgramme(event, { piece }));
        Clock::pretend(QDate(2026, 12, 29), QTime(12, 0));
        const QString first = m_docs->archiveEvent(event);
        QVERIFY(!first.isEmpty());
        Clock::pretend(QDate(2027, 1, 2), QTime(12, 0));
        QCOMPARE(m_docs->archiveEvent(event), first);
        QCOMPARE(m_store->select(u"event_archive"_s, u"deleted = 0"_s).size(), 1);
        // Another programme is another entry
        QVERIFY(m_data->addExternal(event, { { u"title"_s, u"Gavotte"_s } }));
        QVERIFY(m_docs->archiveEvent(event) != first);
        QCOMPARE(m_store->select(u"event_archive"_s, u"deleted = 0"_s).size(), 2);
    }

    void anUnchangedStudentOnAnotherDayAddsNoCopy()
    {
        const auto now = qScopeGuard([] { Clock::pretend({}); });
        Clock::pretend(QDate(2026, 12, 29), QTime(12, 0));
        const QString first = m_docs->archiveStudent(m_student);
        QVERIFY(!first.isEmpty());
        Clock::pretend(QDate(2027, 1, 2), QTime(12, 0));
        QCOMPARE(m_docs->archiveStudent(m_student), first);
        QCOMPARE(entriesOf(u"Lena"_s).size(), 1);
    }

    void twoDevicesArchiveTheSameStudent()
    {
        // Each device has a note the other does not know yet. Whichever archive comes last, the
        // other stays (S1, OP-103)
        const QString mine = m_docs->archiveStudent(m_student);
        QVERIFY(!mine.isEmpty());
        Database other;
        QVERIFY(other.open(m_dir.filePath(u"tablet.db"_s)));
        Store theirs(&other);
        QVERIFY(theirs.applyRemote(m_store->changesSince({})) > 0);
        {
            // One DataService at a time
            delete std::exchange(m_docs, nullptr);
            delete std::exchange(m_data, nullptr);
            DataService data(&theirs, nullptr);
            DocumentService docs(&data, nullptr);
            QVERIFY(!theirs.create(u"note"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-12-01"_s },
                                               { u"content"_s, u"Bourrée auswendig"_s } }).isEmpty());
            QVERIFY(!docs.archiveStudent(m_student).isEmpty());
        }
        m_data = new DataService(m_store, nullptr);
        m_docs = new DocumentService(m_data, nullptr);
        QVERIFY(!m_store->create(u"note"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-12-02"_s },
                                              { u"content"_s, u"Gavotte langsam"_s } }).isEmpty());
        QVERIFY(!m_docs->archiveStudent(m_student).isEmpty());
        QVERIFY(m_store->applyRemote(theirs.changesSince({})) > 0);
        QStringList all;
        for (const QVariantMap &e : entriesOf(u"Lena"_s))
            all << TextPack::unpack(e.value(u"content"_s).toString());
        QVERIFY(!all.filter(u"Bourrée auswendig"_s).isEmpty());
        QVERIFY(!all.filter(u"Gavotte langsam"_s).isEmpty());
        QFile::remove(m_dir.filePath(u"tablet.db"_s));
    }

    void differentStudentsHaveTheirOwnEntries()
    {
        // Two students of the same name with the same few entries (review round 1 of PR #33)
        QStringList students;
        for (int i = 0; i < 2; ++i)
            students << m_store->create(u"student"_s, { { u"forename"_s, u"Alex"_s }, { u"surname"_s, u"Beispiel"_s }, { u"instrument"_s, u"Geige"_s } });
        const QString first = m_docs->archiveStudent(students.at(0));
        QVERIFY(!first.isEmpty());
        QCOMPARE(m_docs->archiveStudent(students.at(0)), first);   // unchanged: the entry that is there
        QVERIFY(m_data->deleteStudent(students.at(0)));
        const QString second = m_docs->archiveStudent(students.at(1));
        QVERIFY(!second.isEmpty() && second != first);
        QCOMPARE(m_docs->archiveStudent(students.at(1)), second);
        QCOMPARE(m_store->select(u"student_archive"_s, u"deleted = 0 AND forename = 'Alex'"_s).size(), 2);
        // Taken out of the archive and archived again: it is there
        QVERIFY(m_store->remove(u"student_archive"_s, second));
        const QString again = m_docs->archiveStudent(students.at(1));
        QCOMPARE(m_store->get(u"student_archive"_s, again).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(m_store->select(u"student_archive"_s, u"deleted = 0 AND forename = 'Alex'"_s).size(), 2);
    }

    void whatTheArchiveShowsIsInTheList()
    {
        // Schema::archived is the list the sync goes by: each field of theirs the archive shows must be
        // in it, also one added later. Found by changing one after the other and looking at the archive
        m_store->update(u"student"_s, m_student, { { u"rental"_s, 1 } });
        const QString piece = m_data->addPiece(m_membership, { { u"title"_s, u"Menuett"_s }, { u"duration"_s, 3 } }, false);
        const QHash<QString, QStringList> ids {
            { u"student"_s, { m_student } }, { u"membership"_s, { m_membership } }, { u"piece"_s, { piece } },
            { u"note"_s, { m_data->addNote(m_membership, u"2026-11-03"_s, u"Tonleiter"_s, false) } },
            { u"plan"_s, { m_store->create(u"plan"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-11-10"_s }, { u"content"_s, u"Vibrato"_s } }) } },
            { u"task"_s, { m_store->create(u"task"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-11-03"_s }, { u"title"_s, u"Etüde"_s } }) } },
            { u"activity"_s, { m_store->create(u"activity"_s, { { u"student_id"_s, m_student }, { u"description"_s, u"Orchester"_s }, { u"continuous"_s, 1 } }),
                               m_store->create(u"activity"_s, { { u"student_id"_s, m_student }, { u"description"_s, u"Vorspiel"_s } }) } },
            { u"reminder"_s, { m_store->create(u"reminder"_s, { { u"student_id"_s, m_student }, { u"mode"_s, 2 }, { u"text"_s, u"Saiten"_s } }) } },
            { u"coupling"_s, { m_store->create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"ended"_s, u"2026-11-01"_s } }) } },
            { u"library_item"_s, { m_store->create(u"library_item"_s, { { u"title"_s, u"Duette"_s }, { u"lent_to"_s, m_student } }) } } };
        // Whose it is, and what is somebody else's too: the music itself stays in the library
        const QStringList apart { u"membership/student_id"_s, u"membership/lesson_id"_s, u"note/membership_id"_s, u"piece/membership_id"_s,
                                  u"plan/membership_id"_s, u"task/membership_id"_s, u"activity/student_id"_s, u"reminder/student_id"_s,
                                  u"reminder/mode"_s, u"coupling/student_id"_s, u"library_item/author"_s, u"library_item/title"_s,
                                  u"library_item/lent_since"_s };   // comes with lent_to
        const auto other = [](const Qupil::FieldDef &f, const QVariant &now) -> QVariant {
            if (f.type == u"INTEGER"_s)
                return now.toInt() == 1 ? 0 : 1;
            if (f.name == u"feedback"_s)
                return u"{\"practiced\":3,\"works\":2,\"done\":true,\"at\":1}"_s;
            if (f.name == u"questions"_s)
                return u"[{\"id\":\"q1\",\"text\":\"Wie?\",\"at\":1,\"read\":false}]"_s;
            if (f.name.contains(u"date"_s) || f.name.contains(u"since"_s) || f.name == u"closed"_s || f.name == u"birthday"_s || f.name == u"first_lesson"_s)
                return u"2026-09-09"_s;
            return f.name == u"time"_s ? u"17:17"_s : u"Zz "_s + f.name;
        };
        int shown = 0;
        for (auto it = ids.cbegin(); it != ids.cend(); ++it) {
            for (const QString &id : it.value()) {
                for (const Qupil::FieldDef &f : Qupil::Schema::entity(it.key())->fields) {
                    if (!Qupil::Schema::entity(it.key())->hasField(f.name, 8))
                        continue;
                    const QVariant now = m_store->get(it.key(), id).value(f.name);
                    const QString before = m_docs->studentArchiveHtml(m_student);   // anew: a question once asked stays
                    QVERIFY(m_store->update(it.key(), id, { { f.name, other(f, now) } }));
                    const bool seen = m_docs->studentArchiveHtml(m_student) != before;
                    QVERIFY(m_store->update(it.key(), id, { { f.name, now } }));
                    const QString name = it.key() + u'/' + f.name;
                    shown += seen;
                    QVERIFY2(!seen || apart.contains(name) || Qupil::Schema::archived(it.key()).contains(f.name), qPrintable(name));
                }
            }
        }
        QVERIFY2(shown > 45, qPrintable(QString::number(shown)));
    }

    void whatTheArchiveOfAnEventShowsIsInTheList()
    {
        // The same for an event and its programme
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        QVERIFY(m_data->addExternal(event, { { u"title"_s, u"Menuett"_s } }));
        QVERIFY(m_data->addToProgramme(event, { m_data->addPiece(m_membership, { { u"title"_s, u"Bourrée"_s } }, false) }));
        const auto items = m_store->select(u"event_item"_s, u"event_id = ?"_s, { event }, u"position"_s);
        const QList<QPair<QString, QString>> records { { u"event"_s, event }, { u"event_item"_s, items.at(0).value(u"id"_s).toString() },
                                                       { u"event_item"_s, items.at(1).value(u"id"_s).toString() },
                                                       { u"external_piece"_s, items.at(0).value(u"external_id"_s).toString() } };
        const QStringList apart { u"event_item/event_id"_s };   // whose it is
        int shown = 0;
        for (const auto &[entity, id] : records) {
            for (const Qupil::FieldDef &f : Qupil::Schema::entity(entity)->fields) {
                const QVariant now = m_store->get(entity, id).value(f.name);
                const QString before = m_docs->programmeHtml(event);
                QVERIFY(m_store->update(entity, id, { { f.name, f.type == u"INTEGER"_s ? QVariant(now.toInt() + 7) : f.name == u"date"_s ? QVariant(u"2026-09-09"_s) : QVariant(u"Zz "_s + f.name) } }));
                const bool seen = m_docs->programmeHtml(event) != before;
                QVERIFY(m_store->update(entity, id, { { f.name, now } }));
                shown += seen;
                QVERIFY2(!seen || apart.contains(entity + u'/' + f.name) || Qupil::Schema::archived(entity).contains(f.name), qPrintable(entity + u'/' + f.name));
            }
        }
        QVERIFY2(shown > 11, qPrintable(QString::number(shown)));
    }

    void whatTheArchiveShowsBringsTheStudentBack_data()
    {
        QTest::addColumn<QString>("entity");
        QTest::addColumn<QVariantMap>("change");
        const auto row = [](const char *name, const QString &entity, const QVariantMap &change) { QTest::newRow(name) << entity << change; };
        row("a new phone number", u"student"_s, { { u"phone"_s, u"0123"_s } });
        row("rented once more", u"student"_s, { { u"rental"_s, 1 } });   // its description is there already
        row("the day of birth", u"student"_s, { { u"birthday"_s, u"2015-04-01"_s } });
        row("a rented instrument", u"student"_s, { { u"rental"_s, 1 }, { u"rental_since"_s, u"2026-10-01"_s } });
        row("the time of an activity", u"activity"_s, { { u"time"_s, u"18:00"_s } });
        row("the end of a piece", u"piece"_s, { { u"state"_s, 4 }, { u"end_date"_s, u"2026-11-30"_s } });
        row("the day of a note", u"note"_s, { { u"date"_s, u"2026-11-04"_s } });
        row("the end of the lesson", u"membership"_s, { { u"end_date"_s, u"2026-11-30"_s }, { u"previous_name"_s, u"Di 14:00"_s } });
        row("lent music", u"library_item"_s, {});
        row("nothing: sent again", u""_s, {});
    }

    void whatTheArchiveShowsBringsTheStudentBack()
    {
        // Not a list of texts: whatever the archive would show and did not know at the deletion counts
        // (S1, fresh check of 30.12.2026). Lent music would look as if it were here
        QFETCH(QString, entity);
        QFETCH(QVariantMap, change);
        QHash<QString, QString> ids { { u"student"_s, m_student }, { u"membership"_s, m_membership } };
        QVERIFY(m_store->update(u"student"_s, m_student, { { u"rental_desc"_s, u"Geige 3/4"_s } }));
        ids.insert(u"activity"_s, m_store->create(u"activity"_s, { { u"student_id"_s, m_student }, { u"description"_s, u"Orchester"_s }, { u"continuous"_s, 1 } }));
        ids.insert(u"piece"_s, m_data->addPiece(m_membership, { { u"title"_s, u"Menuett"_s } }, false));
        ids.insert(u"note"_s, m_data->addNote(m_membership, u"2026-11-03"_s, u"Tonleiter"_s, false));
        ids.insert(u"library_item"_s, m_store->create(u"library_item"_s, { { u"title"_s, u"Etüden"_s } }));
        if (entity == u"library_item"_s)
            change = { { u"lent_to"_s, m_student }, { u"lent_since"_s, u"2026-11-01"_s } };
        Database d;
        const QString file = u"shows-%1.db"_s.arg(QString::fromLatin1(QTest::currentDataTag()).remove(u' ').remove(u':'));
        QVERIFY(d.open(m_dir.filePath(file)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        if (!entity.isEmpty())
            QVERIFY(tablet.update(entity, ids.value(entity), change));
        else   // a colour of the timetable or a setting is in no archive; the same number again is nothing new
            QVERIFY(tablet.update(u"student"_s, m_student, { { u"recital_interval"_s, 3 } }));
        QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        m_store->beginSync();
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) >= 0);
        QCOMPARE(m_store->bringBackHidden().size(), entity.isEmpty() ? 0 : 1);
        QCOMPARE(m_store->get(u"student"_s, m_student).value(u"deleted"_s).toInt() != 0, entity.isEmpty());
        for (auto it = change.cbegin(); it != change.cend(); ++it)
            QCOMPARE(m_store->get(entity, ids.value(entity)).value(it.key()).toString(), it.value().toString());
        if (!entity.isEmpty())
            QCOMPARE(m_store->get(entity, ids.value(entity)).value(u"deleted"_s).toInt(), 0);
        QFile::remove(m_dir.filePath(file));
    }

    void aReminderGivenElsewhereStaysWithoutTheStudent_data()
    {
        QTest::addColumn<bool>("ofLesson");
        QTest::addColumn<QString>("to");
        QTest::addColumn<bool>("newText");
        for (const bool ofLesson : { false, true })
            for (const QString &to : { u"all"_s, u"lesson"_s, u"student"_s, u"deleted student"_s })
                for (const bool text : { false, true })
                    QTest::newRow(qPrintable(u"%1 to %2%3"_s.arg(ofLesson ? u"lesson"_s : u"student"_s, to, text ? u", new text"_s : QString()))) << ofLesson << to << text;
    }

    void aReminderGivenElsewhereStaysWithoutTheStudent()
    {
        // The reminder of a student (or of a lesson) is made one for somebody else on the tablet; the laptop
        // does not know and deletes it with the first (fresh check of 30.12.2026)
        QFETCH(bool, ofLesson);
        QFETCH(QString, to);
        QFETCH(bool, newText);
        QString other;
        const QString max = m_store->create(u"student"_s, { { u"forename"_s, u"Max"_s }, { u"surname"_s, u"Beispiel"_s } });
        const QString first = m_store->create(u"lesson"_s, { { u"name"_s, u"Mo 14:00"_s } }), second = m_store->create(u"lesson"_s, { { u"name"_s, u"Di 15:00"_s } });
        const QString id = m_store->create(u"reminder"_s, { { u"mode"_s, ofLesson ? 3 : 2 }, { u"student_id"_s, ofLesson ? QString() : m_student },
                                                            { u"lesson_id"_s, ofLesson ? first : QString() }, { u"text"_s, u"Saiten"_s } });
        QFile::remove(m_dir.filePath(u"moved.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"moved.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        QVariantMap f { { u"mode"_s, to == u"all"_s ? 0 : to == u"lesson"_s ? 3 : 2 }, { u"student_id"_s, to.endsWith(u"student"_s) ? max : QString() },
                        { u"lesson_id"_s, to == u"lesson"_s ? second : QString() } };
        if (newText)
            f.insert(u"text"_s, u"Notenständer mitbringen"_s);
        QVERIFY(tablet.update(u"reminder"_s, id, f));
        if (ofLesson)
            QVERIFY(m_data->deleteLesson(first));
        else
            QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        if (to == u"deleted student"_s)
            QVERIFY(m_data->deleteStudent(max));
        const auto sync = [](Store &into, const Store &from) {
            into.beginSync();
            into.applyRemote(from.changesSince({}));
            return into.bringBackHidden();
        };
        const QStringList back = sync(*m_store, tablet);
        QCOMPARE(back, to == u"deleted student"_s ? QStringList { u"Max Beispiel"_s } : QStringList());
        sync(tablet, *m_store);
        for (const Store *s : { m_store, &tablet }) {
            const QVariantMap r = s->get(u"reminder"_s, id);
            QCOMPARE(r.value(u"deleted"_s).toInt(), 0);
            QCOMPARE(r.value(u"text"_s).toString(), newText ? u"Notenständer mitbringen"_s : u"Saiten"_s);
            QCOMPARE(r.value(u"mode"_s).toInt(), f.value(u"mode"_s).toInt());
            QCOMPARE(s->get(u"student"_s, m_student).value(u"deleted"_s).toInt() != 0, !ofLesson);
        }
        // Somebody else's once more and then taken out over there, both unknown here: stays out
        const QString third = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        QVERIFY(m_store->update(u"reminder"_s, id, { { u"mode"_s, 2 }, { u"student_id"_s, third } }));
        sync(tablet, *m_store);
        QVERIFY(tablet.update(u"reminder"_s, id, { { u"mode"_s, 0 }, { u"student_id"_s, QString() } }));
        QVERIFY(m_data->deleteStudent(third));
        QTest::qSleep(2);
        QVERIFY(tablet.remove(u"reminder"_s, id));
        sync(*m_store, tablet);
        QCOMPARE(m_store->get(u"reminder"_s, id).value(u"deleted"_s).toInt(), 1);
    }

    void aReminderWithANewTextStaysWithoutItsLesson()
    {
        // The same for one whose text alone was changed: no archive has it. Sent again as it was, or given
        // to everybody and back, it is nothing new (fresh check of 30.12.2026)
        const QString lesson = m_store->create(u"lesson"_s, { { u"name"_s, u"Mo 14:00"_s } });
        const QString max = m_store->create(u"student"_s, { { u"forename"_s, u"Max"_s } });
        const auto reminder = [&](const QVariantMap &whose) {
            QVariantMap f = whose;
            f.insert(u"text"_s, u"Saiten"_s);
            return m_store->create(u"reminder"_s, f);
        };
        const QString changed = reminder({ { u"mode"_s, 3 }, { u"lesson_id"_s, lesson } }), same = reminder({ { u"mode"_s, 3 }, { u"lesson_id"_s, lesson } }),
                      back = reminder({ { u"mode"_s, 2 }, { u"student_id"_s, max } });
        QFile::remove(m_dir.filePath(u"text.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"text.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        QVERIFY(tablet.update(u"reminder"_s, changed, { { u"text"_s, u"Notenständer"_s } }));
        QVERIFY(tablet.update(u"reminder"_s, same, { { u"sound"_s, 1 } }));
        QVERIFY(tablet.update(u"reminder"_s, back, { { u"mode"_s, 0 }, { u"student_id"_s, QString() } }));
        QVERIFY(tablet.update(u"reminder"_s, back, { { u"mode"_s, 2 }, { u"student_id"_s, max } }));
        QVERIFY(m_data->deleteLesson(lesson));
        QVERIFY(m_data->deleteStudent(max));
        m_store->beginSync();
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) >= 0);
        QCOMPARE(m_store->bringBackHidden(), QStringList());
        QCOMPARE(m_store->get(u"reminder"_s, changed).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(m_store->get(u"reminder"_s, changed).value(u"text"_s).toString(), u"Notenständer"_s);
        QCOMPARE(m_store->get(u"reminder"_s, same).value(u"deleted"_s).toInt(), 1);
        QCOMPARE(m_store->get(u"reminder"_s, back).value(u"deleted"_s).toInt(), 1);
    }

    void nothingNewBringsNobodyBack()
    {
        // The next lesson moves an open task on: the archive says the same day as before; lent and given
        // back before the sync is not lent (fresh check of 30.12.2026)
        const QString task = m_store->create(u"task"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-11-03"_s }, { u"title"_s, u"Etüde"_s } });
        const QString music = m_store->create(u"library_item"_s, { { u"title"_s, u"Duette"_s } });
        QFile::remove(m_dir.filePath(u"same.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"same.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        QVERIFY(tablet.update(u"task"_s, task, { { u"date"_s, u"2026-11-10"_s }, { u"since"_s, u"2026-11-03"_s } }));
        QVERIFY(tablet.update(u"library_item"_s, music, { { u"lent_to"_s, m_student } }));
        QVERIFY(tablet.update(u"library_item"_s, music, { { u"lent_to"_s, QString() } }));
        // An instrument that is not rented: the archive does not show it (review round 3 of PR #33)
        QVERIFY(tablet.update(u"student"_s, m_student, { { u"rental_desc"_s, u"Geige 3/4"_s }, { u"rental_since"_s, u"2026-11-01"_s } }));
        QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        m_store->beginSync();
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) >= 0);
        QCOMPARE(m_store->bringBackHidden(), QStringList());
    }

    void aPointAddedToAPlanThatWasTakenOver_data()
    {
        QTest::addColumn<QString>("way");
        QTest::addColumn<bool>("changed");
        for (const char *way : { "note", "tasks", "note, rest", "tasks, rest", "note, rest joined", "postponed", "deleted" })
            for (const bool changed : { true, false })
                QTest::addRow("%s, %s", way, changed ? "with a point more" : "as it was") << QString::fromLatin1(way) << changed;
    }
    void aPointAddedToAPlanThatWasTakenOver()
    {
        // The laptop makes a note of the plan; the tablet had added a point it does not know. Nobody
        // deleted that point, so the plan is there again (S1, fresh check of 30.12.2026). Deleted on purpose
        // it stays deleted
        QFETCH(QString, way);
        QFETCH(bool, changed);
        const QString rest = way.contains(u"rest"_s) ? u"Etüde"_s : QString(), day = u"2026-11-17"_s;
        const QString text = u"Tonleiter"_s + (rest.isEmpty() ? QString() : u"\n\nEtüde"_s), longer = text + u"\n\n**Vibrato**\nTakt 5"_s;
        const QString next = m_data->nextLessonDate(m_membership, day);
        const auto another = [&] {
            return !m_store->create(u"plan"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, next }, { u"content"_s, u"Bogen"_s } }).isEmpty();
        };
        const QString plan = m_store->create(u"plan"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, day }, { u"content"_s, text } });
        QFile::remove(m_dir.filePath(u"plan.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"plan.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        if (changed)
            QVERIFY(tablet.update(u"plan"_s, plan, { { u"content"_s, longer } }));
        if (way.endsWith(u"joined"_s))
            QVERIFY(another());
        if (way.startsWith(u"note"_s))
            QVERIFY(!m_data->planToNote(plan, u"Tonleiter"_s, rest, false, text).isEmpty());
        else if (way.startsWith(u"tasks"_s))
            QVERIFY(m_data->planToTasks(plan, u"Tonleiter"_s, rest, false, {}, text));
        else if (way == u"deleted"_s)
            QVERIFY(m_data->deletePlan(plan, false));
        else
            QVERIFY(another() && !m_data->postponePlan(plan, false).isEmpty());
        QCOMPARE(m_store->get(u"plan"_s, plan).value(u"deleted"_s).toInt(), 1);
        const auto sync = [](Store &into, const Store &from) {
            into.beginSync();
            into.applyRemote(from.changesSince({}));
            return into.bringBackHidden();
        };
        for (int i = 0; i < 2; ++i) {
            QCOMPARE(sync(*m_store, tablet), QStringList());   // nobody was gone: nothing to tell
            QCOMPARE(sync(tablet, *m_store), QStringList());
        }
        for (const Store *s : { m_store, &tablet }) {
            const QVariantMap p = s->get(u"plan"_s, plan);
            QCOMPARE(p.value(u"deleted"_s).toInt(), changed && way != u"deleted"_s ? 0 : 1);
            QCOMPARE(p.value(u"content"_s).toString(), changed ? longer : text);
            if (!rest.isEmpty()) {   // what is left is planned for the next lesson
                const auto left = s->select(u"plan"_s, u"date = ?"_s, { next });
                QCOMPARE(left.size(), 1);
                QCOMPARE(left.first().value(u"content"_s).toString(), way.endsWith(u"joined"_s) ? u"Bogen\nEtüde"_s : u"Etüde"_s);
            }
        }
        // Taken over once more, with the point: it stays gone
        if (changed && way == u"note"_s) {
            QVERIFY(!m_data->planToNote(plan, longer, QString(), false, longer).isEmpty());
            sync(tablet, *m_store);
            sync(*m_store, tablet);
            QCOMPARE(m_store->get(u"plan"_s, plan).value(u"deleted"_s).toInt(), 1);
        }
    }

    void aPlanOnlyMovedElsewhereStaysTakenOver()
    {
        // Moved to another day on the tablet, no point more: what it says is in the note
        const QString plan = m_store->create(u"plan"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-11-17"_s }, { u"content"_s, u"Tonleiter"_s } });
        QFile::remove(m_dir.filePath(u"moved-plan.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"moved-plan.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        QVERIFY(tablet.update(u"plan"_s, plan, { { u"date"_s, u"2026-11-24"_s } }));
        QVERIFY(!m_data->planToNote(plan, u"Tonleiter"_s, QString(), false, u"Tonleiter"_s).isEmpty());
        m_store->beginSync();
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) >= 0);
        m_store->bringBackHidden();
        QCOMPARE(m_store->get(u"plan"_s, plan).value(u"deleted"_s).toInt(), 1);
    }

    void whatIsSavedForADeletedStudentIsSeen_data()
    {
        QTest::addColumn<bool>("gone");
        for (const char *what : { "note", "piece", "plan", "task", "activity", "reminder", "loan", "membership" })
            QTest::newRow(what) << true;
        QTest::newRow("plan, only the lesson") << false;
    }
    void whatIsSavedForADeletedStudentIsSeen()
    {
        // A window is open for something new while the sync brings that the student was deleted on another device.
        // Saved, it must not disappear under somebody nobody sees: they are there again, as when it had
        // come from another device (review round 9 of PR #33)
        QFETCH(bool, gone);
        const QString what = QString::fromLatin1(QTest::currentDataTag()).section(u',', 0, 0), day = u"2026-11-17"_s;
        const QString item = m_store->create(u"library_item"_s, { { u"title"_s, u"Schule"_s } });
        const QString tuesday = m_store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"name"_s, u"Di 15:00"_s }, { u"active"_s, 1 } });
        QFile::remove(m_dir.filePath(u"gone.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"gone.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        for (const QVariantMap &n : tablet.select(u"note"_s, u"membership_id = ?"_s, { m_membership }))
            QVERIFY(tablet.remove(u"note"_s, n.value(u"id"_s).toString()));
        QVERIFY(tablet.remove(u"membership"_s, m_membership) && (!gone || tablet.remove(u"student"_s, m_student)));
        m_store->beginSync();
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) > 0);
        QVERIFY(m_store->bringBackHidden().isEmpty());
        QCOMPARE(m_data->student(m_student).isEmpty(), gone);

        QString id, entity = what;
        if (what == u"note"_s)
            id = m_data->addNote(m_membership, day, u"Bogenhaltung"_s, false);
        else if (what == u"piece"_s)
            id = m_data->addPiece(m_membership, { { u"title"_s, u"Menuett"_s } }, false);
        else if (what == u"plan"_s)
            id = m_data->savePlan(m_membership, {}, day, u"Etüde"_s, false, {});
        else if (what == u"task"_s) {
            QVERIFY(m_data->saveTasks(m_membership, day, { QVariantMap { { u"title"_s, u"Tonleiter"_s } } }, false));
            id = m_data->tasksOn(m_membership, day).value(0).toMap().value(u"id"_s).toString();
        } else if (what == u"activity"_s)
            id = m_data->create(entity, { { u"student_id"_s, m_student }, { u"description"_s, u"Vorspiel"_s } });
        else if (what == u"reminder"_s)
            id = m_data->create(entity, { { u"student_id"_s, m_student }, { u"mode"_s, 2 }, { u"text"_s, u"Saiten"_s } });
        else if (what == u"membership"_s)
            id = m_data->create(entity, { { u"student_id"_s, m_student }, { u"lesson_id"_s, tuesday }, { u"start_date"_s, day } });
        else {
            entity = u"library_item"_s;
            id = m_data->lendLibraryItem(item, m_student) ? item : QString();
        }
        QVERIFY(!id.isEmpty());
        QCOMPARE(m_store->get(entity, id).value(u"deleted"_s).toInt(), 0);
        QVERIFY(!m_data->student(m_student).isEmpty());
        if (what != u"activity"_s && what != u"reminder"_s && what != u"loan"_s) {
            const QVariantMap m = m_store->get(u"membership"_s, what == u"membership"_s ? id : m_membership);
            QCOMPARE(m.value(u"deleted"_s).toInt(), 0);
            QCOMPARE(m.value(u"end_date"_s).toString(), Clock::today().toString(Qt::ISODate));   // without a lesson time
        }
        QCOMPARE(m_store->takeBroughtBack(), gone ? QStringList { u"Lena Beispiel"_s } : QStringList());
        // Something more is nothing new to tell, and the other device gets it all
        QVERIFY(!m_data->create(u"activity"_s, { { u"student_id"_s, m_student }, { u"description"_s, u"Konzert"_s } }).isEmpty());
        QVERIFY(m_store->takeBroughtBack().isEmpty());
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        QCOMPARE(tablet.get(u"student"_s, m_student).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(tablet.get(entity, id).value(u"deleted"_s).toInt(), 0);
    }

    void aPieceDeletedElsewhereIsNotSavedUnseen()
    {
        // Its window is open, the piece was deleted on another device: not saved is said, what was typed stays
        // in the window, as with the forms (check before review round 10 of PR #33)
        const QString piece = m_data->addPiece(m_membership, { { u"title"_s, u"Menuett"_s } }, false);
        QVERIFY(m_data->updatePiece(piece, { { u"title"_s, u"Menuett in G"_s } }, false));
        QVERIFY(m_store->remove(u"piece"_s, piece));
        QVERIFY(!m_data->updatePiece(piece, { { u"title"_s, u"Gavotte"_s } }, false));
        QCOMPARE(m_store->get(u"piece"_s, piece).value(u"title"_s).toString(), u"Menuett in G"_s);
    }

    void aLessonDeletedElsewhereIsNotSavedUnseen()
    {
        // The same with a lesson that has been held: deleted, it only counts as one of before, and its window
        // said saved (check before review round 10 of PR #33)
        const QString id = m_store->get(u"membership"_s, m_membership).value(u"lesson_id"_s).toString();
        QVariantMap loaded;
        for (const QString &field : { u"kind"_s, u"weekday"_s, u"start_time"_s, u"end_time"_s, u"location"_s, u"irregular"_s, u"name"_s, u"auto_name"_s })
            loaded.insert(field, m_store->get(u"lesson"_s, id).value(field));
        QVariantMap fields = loaded;
        fields.insert(u"location"_s, u"Saal"_s);
        QVERIFY(m_data->saveLesson(id, fields, { m_student }, loaded, { m_student }).isEmpty());
        QVERIFY(m_data->deleteLesson(id));
        QCOMPARE(m_store->get(u"lesson"_s, id).value(u"active"_s).toInt(), 0);
        fields.insert(u"location"_s, u"Raum 3"_s);
        QVERIFY(!m_data->saveLesson(id, fields, { m_student }, loaded, { m_student }).isEmpty());
        QCOMPARE(m_store->get(u"lesson"_s, id).value(u"location"_s).toString(), u"Saal"_s);
    }

    void anOldPlanChangedForADeletedLessonIsSeen_data()
    {
        QTest::addColumn<bool>("old");
        QTest::addColumn<QString>("text");
        QTest::addColumn<bool>("seen");
        QTest::newRow("changed") << true << u"Etüde in Terzen"_s << true;
        QTest::newRow("added to as a new one") << false << u"Tonleiter"_s << true;
        QTest::newRow("saved unchanged") << true << u"Etüde"_s << false;
    }
    void anOldPlanChangedForADeletedLessonIsSeen()
    {
        QFETCH(bool, old);
        QFETCH(QString, text);
        QFETCH(bool, seen);
        // The plan was not known on the tablet, where the lesson was taken out. It goes with its lesson; but
        // changed in a window that is open, it must be seen like a new one (review round 10 of PR #33)
        QFile::remove(m_dir.filePath(u"plan.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"plan.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        const QString day = u"2026-11-17"_s, plan = m_data->savePlan(m_membership, {}, day, u"Etüde"_s, false, {});
        for (const QVariantMap &n : tablet.select(u"note"_s, u"membership_id = ?"_s, { m_membership }))
            QVERIFY(tablet.remove(u"note"_s, n.value(u"id"_s).toString()));
        QVERIFY(tablet.remove(u"membership"_s, m_membership));
        m_store->beginSync();
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) > 0 && m_store->bringBackHidden().isEmpty());
        QCOMPARE(m_store->get(u"membership"_s, m_membership).value(u"deleted"_s).toInt(), 1);
        QVERIFY(!m_data->savePlan(m_membership, old ? plan : QString(), day, text, false, {}).isEmpty());
        if (!seen)   // (the store itself as well: savePlan does not even ask it)
            QVERIFY(m_store->update(u"plan"_s, plan, { { u"content"_s, m_store->get(u"plan"_s, plan).value(u"content"_s) } }));
        const QVariantMap m = m_store->get(u"membership"_s, m_membership);
        QCOMPARE(m.value(u"deleted"_s).toInt() == 0, seen);
        if (seen)
            QCOMPARE(m.value(u"end_date"_s).toString(), Clock::today().toString(Qt::ISODate));
        QCOMPARE(m_store->select(u"plan"_s).size(), 1);
        QVERIFY(m_store->get(u"plan"_s, plan).value(u"content"_s).toString().contains(text));
    }

    void aPieceDeletedElsewhereIsNotPutInAProgrammeUnseen()
    {
        // Chosen in the window while it was deleted on another device: refused, not an item nobody sees
        const QString piece = m_data->addPiece(m_membership, { { u"title"_s, u"Menuett"_s } }, false), other = m_data->addPiece(m_membership, { { u"title"_s, u"Gavotte"_s } }, false);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, Clock::today().addDays(20).toString(Qt::ISODate) } });
        QVERIFY(m_store->remove(u"piece"_s, piece));
        QVERIFY(!m_data->addToProgramme(event, { other, piece }));
        QCOMPARE(m_store->select(u"event_item"_s).size(), 0);
        QVERIFY(m_data->addToProgramme(event, { other }));
        QCOMPARE(m_data->event(event).value(u"programme"_s).toList().size(), 1);
        // Put in on another device meanwhile: it is there, once
        QVERIFY(m_data->addToProgramme(event, { other }));
        QCOMPARE(m_data->event(event).value(u"programme"_s).toList().size(), 1);
        // And then the event was deleted there: not "added" with nothing to be seen
        QVERIFY(m_store->removeWhole(u"event"_s, event));
        QVERIFY(!m_data->addToProgramme(event, { other }));
    }

    void aNewPieceAndAnOldOneInADeletedEvent_data()
    {
        QTest::addColumn<bool>("newFirst");
        QTest::newRow("the new one first") << true;
        QTest::newRow("the old one first") << false;
    }
    void aNewPieceAndAnOldOneInADeletedEvent()
    {
        // One of the two chosen is in the programme already, and the event was deleted on another device: with
        // the new one it is there again, whichever was chosen first (OP-127)
        QFETCH(bool, newFirst);
        const QString old = m_data->addPiece(m_membership, { { u"title"_s, u"Menuett"_s } }, false), fresh = m_data->addPiece(m_membership, { { u"title"_s, u"Gavotte"_s } }, false);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, Clock::today().addDays(20).toString(Qt::ISODate) } });
        QVERIFY(m_data->addToProgramme(event, { old }) && m_store->removeWhole(u"event"_s, event));
        QVERIFY(m_data->addToProgramme(event, newFirst ? QStringList { fresh, old } : QStringList { old, fresh }));
        QCOMPARE(m_data->event(event).value(u"programme"_s).toList().size(), 2);
    }

    void aContributionToADeletedEventIsSeen()
    {
        // The same with a contribution from outside, typed while the event was deleted on another device
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        QFile::remove(m_dir.filePath(u"gone-event.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"gone-event.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0 && tablet.removeWhole(u"event"_s, event));
        m_store->beginSync();
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) > 0 && m_store->bringBackHidden().isEmpty());
        QVERIFY(m_data->event(event).isEmpty());
        QVERIFY(m_data->addExternal(event, { { u"title"_s, u"Lied"_s }, { u"performer"_s, u"Chor"_s } }));
        QCOMPARE(m_data->event(event).value(u"programme"_s).toList().size(), 1);
        QCOMPARE(m_store->takeBroughtBack(true), QStringList { u"Vorspiel"_s });
    }

    void twoOfOneNameAreBothTold()
    {
        // Two students of one name and two events of one title come back in one sync (review round 9 of PR #33)
        QFile::remove(m_dir.filePath(u"names.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"names.db"_s)));
        Store tablet(&d);
        QStringList students, events;
        for (int i : { 1, 2 }) {
            students << m_store->create(u"student"_s, { { u"forename"_s, u"Mia"_s }, { u"surname"_s, u"Muster"_s } });
            events << m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-%1"_s.arg(20 + i) } });
        }
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        for (const QString &s : students)
            QVERIFY(m_data->deleteStudent(s) && !tablet.create(u"activity"_s, { { u"student_id"_s, s }, { u"description"_s, u"Konzert"_s } }).isEmpty());
        for (const QString &e : events)
            QVERIFY(m_store->removeWhole(u"event"_s, e) && tablet.update(u"event"_s, e, { { u"location"_s, u"Saal"_s } }));
        m_store->beginSync();
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) > 0);
        QCOMPARE(m_store->bringBackHidden().size(), 4);
        QCOMPARE(m_store->takeBroughtBack(), QStringList({ u"Mia Muster"_s, u"Mia Muster"_s }));
        QCOMPARE(m_store->takeBroughtBack(true), QStringList({ u"Vorspiel"_s, u"Vorspiel"_s }));
    }

    void aNewLessonAloneBringsTheStudentBack()
    {
        // Added to a lesson on the tablet, nothing written there yet: the archive does not know it
        // (review round 3 of PR #33). One without anything that was known brings nobody back
        const QString max = m_store->create(u"student"_s, { { u"forename"_s, u"Max"_s } });
        const QString known = m_store->create(u"membership"_s, { { u"lesson_id"_s, m_store->create(u"lesson"_s, { { u"name"_s, u"Mo 14:00"_s } }) },
                                                                 { u"student_id"_s, max }, { u"start_date"_s, u"2025-09-01"_s } });
        const QString lesson = m_store->create(u"lesson"_s, { { u"name"_s, u"Di 15:00"_s } });
        QFile::remove(m_dir.filePath(u"lesson.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"lesson.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        const auto sync = [&] {
            m_store->beginSync();
            m_store->applyRemote(tablet.changesSince({}));
            return m_store->bringBackHidden();
        };
        QVERIFY(m_docs->archiveAndDeleteStudent(max).isEmpty());
        QVERIFY(tablet.update(u"membership"_s, known, { { u"shared_key"_s, u"zusammen"_s } }));
        QCOMPARE(sync(), QStringList());
        const QString late = tablet.create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, max }, { u"start_date"_s, u"2026-12-01"_s } });
        QCOMPARE(sync(), QStringList { u"Max"_s });
        QCOMPARE(m_store->get(u"student"_s, max).value(u"deleted"_s).toInt(), 0);
        const QVariantMap m = m_store->get(u"membership"_s, late);
        QCOMPARE(m.value(u"previous_name"_s).toString(), u"Di 15:00"_s);
        QCOMPARE(m.value(u"end_date"_s).toString(), Clock::today().toString(Qt::ISODate));
        QVERIFY(m_docs->studentArchiveHtml(max).contains(u"Di 15:00"_s));
        QVERIFY(m_docs->archiveAndDeleteStudent(max).isEmpty());
        QCOMPARE(sync(), QStringList());
    }

    void aLateProgrammeItemBringsTheEventBack_data()
    {
        QTest::addColumn<QString>("what");
        QTest::addColumn<bool>("tabletFirst");
        for (const QString &what : { u"external"_s, u"piece"_s, u"title"_s, u"text"_s, u"order"_s, u"numbers"_s, u"nothing"_s })
            for (const bool first : { false, true })
                QTest::newRow(qPrintable(what + (first ? u", the tablet syncs first"_s : u", the laptop syncs first"_s))) << what << first;
    }
    void aLateProgrammeItemBringsTheEventBack()
    {
        // As for a student (user's decision of 30.12.2026, variant A): the event is there again, whole,
        // and is archived once more
        QFETCH(QString, what);
        QFETCH(bool, tabletFirst);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        QVERIFY(m_data->addExternal(event, { { u"title"_s, u"Menuett"_s }, { u"performer"_s, u"Gast"_s } }));
        QVERIFY(m_data->addToProgramme(event, { m_data->addPiece(m_membership, { { u"title"_s, u"Bourrée"_s } }, false) }));
        const QString file = u"event-%1.db"_s.arg(QString::fromLatin1(QTest::currentDataTag()).remove(u' ').remove(u','));
        QFile::remove(m_dir.filePath(file));
        Database d;
        QVERIFY(d.open(m_dir.filePath(file)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        const auto first = tablet.select(u"external_piece"_s, {}, {}).value(0).value(u"id"_s).toString();
        QStringList expected { u"Menuett"_s, u"Bourrée"_s };
        QString title = u"Vorspiel"_s;
        if (what == u"external"_s) {
            const QString guest = tablet.create(u"external_piece"_s, { { u"title"_s, u"Gavotte"_s } });
            QVERIFY(!tablet.create(u"event_item"_s, { { u"event_id"_s, event }, { u"external_id"_s, guest }, { u"position"_s, 2 } }).isEmpty());
            QVERIFY(tablet.update(u"event"_s, event, { { u"state"_s, 1 } }));   // and it was finished there: it is, then
            expected << u"Gavotte"_s;
        } else if (what == u"piece"_s) {
            const QString piece = tablet.create(u"piece"_s, { { u"membership_id"_s, m_membership }, { u"title"_s, u"Gigue"_s } });
            QVERIFY(!tablet.create(u"event_item"_s, { { u"event_id"_s, event }, { u"piece_id"_s, piece }, { u"position"_s, 2 } }).isEmpty());
            expected << u"Gigue"_s;
        } else if (what == u"title"_s) {
            QVERIFY(tablet.update(u"event"_s, event, { { u"title"_s, title = u"Sommervorspiel"_s } }));
        } else if (what == u"text"_s) {
            QVERIFY(tablet.update(u"external_piece"_s, first, { { u"title"_s, u"Menuett in G"_s } }));
            expected.first() = u"Menuett in G"_s;
        } else if (what == u"order"_s) {
            // The programme is what is played in which order (review round 6 of PR #33)
            const auto items = tablet.select(u"event_item"_s, {}, {}, u"position"_s);
            QVERIFY(tablet.update(u"event_item"_s, items.at(1).value(u"id"_s).toString(), { { u"position"_s, 0 } }));
            QVERIFY(tablet.update(u"event_item"_s, items.at(0).value(u"id"_s).toString(), { { u"position"_s, 1 } }));
            expected = { u"Bourrée"_s, u"Menuett"_s };
        } else if (what == u"numbers"_s) {   // other numbers, the same order
            const auto items = tablet.select(u"event_item"_s, {}, {}, u"position"_s);
            QVERIFY(tablet.update(u"event_item"_s, items.at(1).value(u"id"_s).toString(), { { u"position"_s, 5 } }));
            QVERIFY(tablet.update(u"event_item"_s, items.at(0).value(u"id"_s).toString(), { { u"position"_s, 2 } }));
        }
        const auto remove = [&] { return m_docs->archiveAndDeleteEvent(event).isEmpty(); };
        const auto sync = [](Store &into, const Store &from) {
            into.beginSync();
            into.applyRemote(from.changesSince({}));
            return into.bringBackHidden();
        };
        QVERIFY(remove());
        QStringList told;
        for (int i = 0; i < 4; ++i)
            told += (i % 2 == 0) == tabletFirst ? sync(tablet, *m_store) : sync(*m_store, tablet);
        const bool back = what != u"nothing"_s && what != u"numbers"_s;
        told.removeDuplicates();
        QCOMPARE(told, back ? QStringList { title } : QStringList());
        for (const Store *s : { m_store, &tablet })
            QCOMPARE(s->get(u"event"_s, event).value(u"deleted"_s).toInt() != 0, !back);
        QCOMPARE(m_store->select(u"event_archive"_s, {}, {}).size(), 1);   // the first entry stays
        if (!back)
            return;
        QStringList shown;
        for (const QVariant &v : m_data->event(event).value(u"programme"_s).toList())
            shown << v.toMap().value(u"title"_s).toString();
        QCOMPARE(shown, expected);
        QCOMPARE(m_data->event(event).value(u"title"_s).toString(), title);
        for (const Store *s : { m_store, &tablet })
            QCOMPARE(s->get(u"event"_s, event).value(u"state"_s).toInt(), what == u"external"_s ? 1 : 0);
        QCOMPARE(tablet.select(u"event_item"_s, u"event_id = ?"_s, { event }).size(), expected.size());
        // Archived and deleted once more: it stays deleted, on both
        QVERIFY(remove());
        for (int i = 0; i < 4; ++i)
            QCOMPARE((i % 2 == 0) == tabletFirst ? sync(tablet, *m_store) : sync(*m_store, tablet), QStringList());
        for (const Store *s : { m_store, &tablet })
            QVERIFY(s->get(u"event"_s, event).value(u"deleted"_s).toInt() != 0);
        QCOMPARE(m_store->select(u"event_archive"_s, {}, {}).size(), 2);
        QFile::remove(m_dir.filePath(file));
    }

    void anEventIsBackWholeInEveryOrder_data()
    {
        QTest::addColumn<bool>("relayFirst");
        QTest::addColumn<bool>("archived");
        for (const bool relay : { false, true })
            for (const bool archived : { true, false })
                QTest::addRow("%s, %s", relay ? "what the third device says comes first" : "the piece comes first", archived ? "archived" : "only deleted") << relay << archived;
    }
    void anEventIsBackWholeInEveryOrder()
    {
        // Three devices; the changes of each come in their own package, in any order, as from the folder and
        // over Wi-Fi (review round 4 of PR #33). What was taken out on purpose stays out, wherever that was
        QFETCH(bool, relayFirst);
        QFETCH(bool, archived);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        for (const QString &title : { u"Menuett"_s, u"Marsch"_s, u"Walzer"_s })
            QVERIFY(m_data->addExternal(event, { { u"title"_s, title } }));
        const auto itemAt = [&](int position) { return m_store->select(u"event_item"_s, u"position = ?"_s, { position }).value(0).value(u"id"_s).toString(); };
        const QString outThere = itemAt(2);
        QVERIFY(m_data->removeFromProgramme(itemAt(1)));   // the march, here
        QFile::remove(m_dir.filePath(u"order-b.db"_s));
        QFile::remove(m_dir.filePath(u"order-c.db"_s));
        Database d, e;
        QVERIFY(d.open(m_dir.filePath(u"order-b.db"_s)) && e.open(m_dir.filePath(u"order-c.db"_s)));
        Store tablet(&d), phone(&e);
        for (Store *s : { &tablet, &phone })
            QVERIFY(s->applyRemote(m_store->changesSince({})) > 0);
        QVERIFY(tablet.remove(u"event_item"_s, outThere));   // the waltz, there
        QTest::qSleep(2);
        const QString guest = tablet.create(u"external_piece"_s, { { u"title"_s, u"Gavotte"_s } });
        QVERIFY(!tablet.create(u"event_item"_s, { { u"event_id"_s, event }, { u"external_id"_s, guest }, { u"position"_s, 3 } }).isEmpty());
        QTest::qSleep(2);
        QVERIFY(archived ? m_docs->archiveAndDeleteEvent(event).isEmpty() : m_data->deleteEvent(event));
        const auto from = [](const Store &s, const Database &whose) {
            QList<Change> out;
            for (const Change &c : s.changesSince({}))
                if (c.origin == whose.deviceId())
                    out << c;
            return out;
        };
        const auto receive = [](Store &into, const QList<QList<Change>> &packages) {
            into.beginSync();
            for (const QList<Change> &p : packages)
                into.applyRemote(p);
            return into.bringBackHidden();
        };
        const auto titles = [&](const Store &s) {
            QStringList out;
            if (s.get(u"event"_s, event).value(u"deleted"_s).toInt() != 0)
                return out;
            for (const QVariantMap &item : s.select(u"event_item"_s, u"event_id = ?"_s, { event }, u"position"_s))
                if (const QVariantMap x = s.get(u"external_piece"_s, item.value(u"external_id"_s).toString()); x.value(u"deleted"_s).toInt() == 0)
                    out << x.value(u"title"_s).toString();
            return out;
        };
        const QStringList whole { u"Menuett"_s, u"Gavotte"_s };
        receive(phone, { from(*m_store, *m_db), from(tablet, d) });
        if (!titles(phone).isEmpty())   // never with a part only
            QCOMPARE(titles(phone), whole);
        if (relayFirst)
            receive(*m_store, { from(phone, e), from(tablet, d) });
        else
            receive(*m_store, { from(tablet, d), from(phone, e) });
        QCOMPARE(titles(*m_store), whole);
        for (Store *s : { &tablet, &phone }) {
            receive(*s, { from(*m_store, *m_db), from(phone, e), from(tablet, d) });
            QCOMPARE(titles(*s), whole);
        }
        QStringList shown;
        for (const QVariant &v : m_data->event(event).value(u"programme"_s).toList())
            shown << v.toMap().value(u"title"_s).toString();
        QCOMPARE(shown, whole);
    }

    void whoPlayedIsNamedWhenTheEventIsBack_data()
    {
        QTest::addColumn<bool>("older");
        QTest::newRow("the event was deleted when the student was") << false;
        QTest::newRow("an older Qupil deleted the student") << true;
    }
    void whoPlayedIsNamedWhenTheEventIsBack()
    {
        // A group's piece: Ben still has his copy, so the programme takes the names from there. Lena played, too
        // (user's decision of 28.12.2026; fresh check of 30.12.2026)
        QFETCH(bool, older);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } }), key = u"duo"_s;
        const QString bens = m_store->create(u"membership"_s, { { u"student_id"_s, ben }, { u"start_date"_s, u"2025-09-01"_s } });
        QStringList copies;
        for (const QString &m : { bens, m_membership })
            copies << m_store->create(u"piece"_s, { { u"membership_id"_s, m }, { u"group_key"_s, key }, { u"title"_s, u"Duo"_s } });
        QVERIFY(m_data->addToProgramme(event, { copies.first() }));
        const auto names = [&] { return m_data->event(event).value(u"programme"_s).toList().value(0).toMap().value(u"performers"_s).toString(); };
        const QString both = names();
        QVERIFY(both.contains(u"Ben"_s) && both.contains(u"Lena"_s));
        if (older) {
            QVERIFY(m_store->remove(u"piece"_s, copies.last()) && m_store->remove(u"membership"_s, m_membership) && m_store->remove(u"student"_s, m_student));
        } else {
            QVERIFY(m_data->deleteEvent(event));
            QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
            QVERIFY(m_store->update(u"event"_s, event, { { u"deleted"_s, 0 } }));   // as after a sync
        }
        QCOMPARE(names(), both);
        // Named by mistake and taken out: a copy deleted by itself, the student is still there
        const QString cleo = m_store->create(u"student"_s, { { u"forename"_s, u"Cleo"_s } });
        const QString hers = m_store->create(u"piece"_s, { { u"membership_id"_s, m_store->create(u"membership"_s, { { u"student_id"_s, cleo }, { u"start_date"_s, u"2025-09-01"_s } }) },
                                                           { u"group_key"_s, key }, { u"title"_s, u"Duo"_s } });
        QVERIFY(names().contains(u"Cleo"_s));
        QVERIFY(m_data->deletePiece(hers, false));
        QCOMPARE(names(), both);
        // Still to come, she does not play
        QVERIFY(m_store->update(u"event"_s, event, { { u"date"_s, Clock::today().addDays(30).toString(Qt::ISODate) } }));
        QVERIFY(!names().contains(u"Lena"_s) && names().contains(u"Ben"_s));
    }

    void aPieceAddedAndTakenOutAgain()
    {
        // On the tablet, before the sync: nothing is new when it is done
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        QFile::remove(m_dir.filePath(u"again.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"again.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        const QString guest = tablet.create(u"external_piece"_s, { { u"title"_s, u"Gavotte"_s } });
        const QString item = tablet.create(u"event_item"_s, { { u"event_id"_s, event }, { u"external_id"_s, guest } });
        QVERIFY(tablet.remove(u"event_item"_s, item) && tablet.remove(u"external_piece"_s, guest));
        QVERIFY(m_data->deleteEvent(event));
        m_store->beginSync();
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) > 0);
        QCOMPARE(m_store->bringBackHidden(), QStringList());
    }

    void anEventWithoutStudentsIsNoFirstSync()
    {
        // Qupil used only for an event with guests so far: that is not a new device (review round 4 of PR #33)
        for (const char *name : { "guests-a.db", "guests-b.db", "guests-new.db" })
            QFile::remove(m_dir.filePath(QString::fromLatin1(name)));
        Database a, b, n;
        QVERIFY(a.open(m_dir.filePath(u"guests-a.db"_s)) && b.open(m_dir.filePath(u"guests-b.db"_s)) && n.open(m_dir.filePath(u"guests-new.db"_s)));
        Store laptop(&a), tablet(&b), fresh(&n);
        const QString event = laptop.create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        QVERIFY(tablet.applyRemote(laptop.changesSince({})) > 0);
        const QString guest = tablet.create(u"external_piece"_s, { { u"title"_s, u"Gavotte"_s } });
        QVERIFY(!tablet.create(u"event_item"_s, { { u"event_id"_s, event }, { u"external_id"_s, guest } }).isEmpty());
        QVERIFY(laptop.removeWhole(u"event"_s, event));
        // A new device has its settings at most: what it gets was sorted out on the others
        QVERIFY(!fresh.create(u"setting"_s, { { u"id"_s, u"booklet_teacher_name"_s }, { u"value"_s, u"Muster"_s } }).isEmpty());
        fresh.beginSync();
        QCOMPARE(n.meta(u"first_sync"_s), u"1"_s);
        laptop.beginSync();
        QCOMPARE(a.meta(u"first_sync"_s), QString());
        QVERIFY(laptop.applyRemote(tablet.changesSince({})) > 0);
        QCOMPARE(laptop.bringBackHidden(), QStringList { u"Vorspiel"_s });
        QCOMPARE(laptop.get(u"event"_s, event).value(u"deleted"_s).toInt(), 0);
    }

    void anEventAnOlderQupilDeletedStaysDeleted_data()
    {
        QTest::addColumn<QString>("change");
        QTest::addColumn<bool>("updated");
        for (const bool updated : { false, true })
            for (const char *change : { "a new piece", "another title", "a piece taken out" })
                QTest::addRow("%s%s", change, updated ? ", the older one has the update by now" : "") << QString::fromLatin1(change) << updated;
    }
    void anEventAnOlderQupilDeletedStaysDeleted()
    {
        // It takes the programme out with the event and does not say what it knew: nothing is guessed, deleted
        // is deleted (user's decision of 31.12.2026, variant A, OP-119)
        QFETCH(QString, change);
        QFETCH(bool, updated);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        for (const QString &title : { u"Menuett"_s, u"Marsch"_s })
            QVERIFY(m_data->addExternal(event, { { u"title"_s, title } }));
        QFile::remove(m_dir.filePath(u"old-event.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"old-event.db"_s)));
        Store older(&d);
        QVERIFY(older.applyRemote(m_store->changesSince({})) > 0);
        const auto items = older.select(u"event_item"_s, u"event_id = ?"_s, { event }, u"position"_s);
        if (change == u"a new piece"_s)
            QVERIFY(m_data->addExternal(event, { { u"title"_s, u"Gavotte"_s } }));
        else if (change == u"another title"_s)
            QVERIFY(m_store->update(u"event"_s, event, { { u"title"_s, u"Sommervorspiel"_s } }));
        else
            QVERIFY(m_data->removeFromProgramme(items.at(0).value(u"id"_s).toString()));
        for (const QVariantMap &item : items)
            QVERIFY(older.remove(u"event_item"_s, item.value(u"id"_s).toString()) && older.remove(u"external_piece"_s, item.value(u"external_id"_s).toString()));
        QVERIFY(older.remove(u"event"_s, event));
        Store &here = updated ? older : *m_store, &there = updated ? *m_store : older;
        here.beginSync();
        QVERIFY(here.applyRemote(there.changesSince({})) >= 0);
        QCOMPARE(here.bringBackHidden(), QStringList());
        QVERIFY(here.get(u"event"_s, event).value(u"deleted"_s).toInt() != 0);
    }

    void aProgrammeWithAPieceOfADeletedStudent_data()
    {
        QTest::addColumn<QString>("date");
        QTest::addColumn<bool>("tabletFirst");
        QTest::addColumn<QString>("then");   // on the tablet, before the sync
        for (const QString &date : { u"2026-06-20"_s, u"2027-06-19"_s })
            for (const bool first : { false, true })
                for (const char *then : { "", "taken out again", "event deleted" })
                    QTest::addRow("%s, %s syncs first %s", qPrintable(date), first ? "tablet" : "laptop", then) << date << first << QString::fromLatin1(then);
    }
    void aProgrammeWithAPieceOfADeletedStudent()
    {
        // The tablet puts a piece in a programme whose student the laptop has deleted: the archive does not
        // say that they play, and nothing shows it (review round 4 of PR #33)
        const auto now = qScopeGuard([] { Clock::pretend({}); });
        Clock::pretend(QDate(2026, 12, 30), QTime(12, 0));
        QFETCH(QString, date);
        QFETCH(bool, tabletFirst);
        QFETCH(QString, then);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, date } });
        const QString piece = m_data->addPiece(m_membership, { { u"title"_s, u"Bourrée"_s } }, false);
        QFile::remove(m_dir.filePath(u"plays.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"plays.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        const QString item = tablet.create(u"event_item"_s, { { u"event_id"_s, event }, { u"piece_id"_s, piece }, { u"position"_s, 0 } });
        if (!then.isEmpty())
            QVERIFY(then == u"event deleted"_s ? tablet.remove(u"event"_s, event) : tablet.remove(u"event_item"_s, item));
        QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        const auto sync = [](Store &into, const Store &from) {
            into.beginSync();
            into.applyRemote(from.changesSince({}));
            return into.bringBackHidden();
        };
        QStringList told;
        for (int i = 0; i < 4; ++i)
            told += (i % 2 == 0) == tabletFirst ? sync(tablet, *m_store) : sync(*m_store, tablet);
        QCOMPARE(told, then.isEmpty() ? QStringList { u"Lena Beispiel"_s } : QStringList());
        for (const Store *s : { m_store, &tablet })
            QCOMPARE(s->get(u"student"_s, m_student).value(u"deleted"_s).toInt() != 0, !then.isEmpty());
        if (!then.isEmpty())
            return;
        QCOMPARE(m_data->event(event).value(u"programme"_s).toList().value(0).toMap().value(u"title"_s).toString(), u"Bourrée"_s);
        QVERIFY(m_docs->studentArchiveHtml(m_student).contains(u"Vorspiel"_s));
        // Archived and deleted once more: as decided for programmes, and nobody is back
        QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        QCOMPARE(sync(tablet, *m_store) + sync(*m_store, tablet) + sync(tablet, *m_store), QStringList());
        QCOMPARE(m_data->event(event).value(u"programme"_s).toList().size(), date < u"2026-12-30"_s ? 1 : 0);
    }

    void aGroupsPieceWhosePlayersAreDeletedOnTwoDevices()
    {
        // Lena on the tablet, Ben here: the tablet lets the programme name Ben's copy instead. Nobody put him in
        // anew (fresh check of 30.12.2026)
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, Clock::today().addDays(30).toString(Qt::ISODate) } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QString bens = m_store->create(u"membership"_s, { { u"student_id"_s, ben }, { u"start_date"_s, u"2025-09-01"_s } });
        QStringList copies;
        for (const QString &m : { m_membership, bens })
            copies << m_store->create(u"piece"_s, { { u"membership_id"_s, m }, { u"group_key"_s, u"duo"_s }, { u"title"_s, u"Duo"_s } });
        QVERIFY(m_data->addToProgramme(event, { copies.first() }));
        QFile::remove(m_dir.filePath(u"players.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"players.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        QVERIFY(tablet.update(u"event_item"_s, tablet.select(u"event_item"_s).value(0).value(u"id"_s).toString(), { { u"piece_id"_s, copies.last() } }));
        QVERIFY(m_docs->archiveAndDeleteStudent(ben).isEmpty());
        m_store->beginSync();
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) >= 0);
        QCOMPARE(m_store->bringBackHidden(), QStringList());
    }

    void anEventDeletedElsewhereIsNotFinished()
    {
        // Its page asks "finish?" while the deletion comes from another device: the programme is still under
        // the event, but nobody gets an activity, and no piece is finished (review round 5 of PR #33)
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        const QString piece = m_store->create(u"piece"_s, { { u"membership_id"_s, m_membership }, { u"group_key"_s, u"solo"_s }, { u"title"_s, u"Menuett"_s } });
        QVERIFY(m_data->addToProgramme(event, { piece }) && m_data->deleteEvent(event));
        QVERIFY(!m_data->setEventState(event, 1, true, true));
        QCOMPARE(m_store->get(u"event"_s, event).value(u"state"_s).toInt(), 0);
        QVERIFY(m_store->select(u"activity"_s).isEmpty());
        QVERIFY(m_store->get(u"piece"_s, piece).value(u"state"_s).toInt() != 4);
    }

    void aRemovedPlayerDoesNotReturn_data()
    {
        QTest::addColumn<QString>("then");
        QTest::newRow("the student is deleted later") << u"student"_s;
        QTest::newRow("and is there again") << u"back"_s;
        QTest::newRow("the lesson is taken away as a mistake") << u"lesson"_s;
    }
    void aRemovedPlayerDoesNotReturn()
    {
        // Lena did not play the group's piece, her copy was taken out. What becomes of her afterwards says
        // nothing about that day (review round 5 of PR #33)
        QFETCH(QString, then);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QString bens = m_store->create(u"membership"_s, { { u"student_id"_s, ben }, { u"start_date"_s, u"2025-09-01"_s } });
        const QString trio = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } });
        const QString hers = m_store->create(u"membership"_s, { { u"lesson_id"_s, trio }, { u"student_id"_s, m_student }, { u"start_date"_s, Clock::today().toString(Qt::ISODate) } });
        QStringList copies;
        for (const QString &m : { bens, hers })
            copies << m_store->create(u"piece"_s, { { u"membership_id"_s, m }, { u"group_key"_s, u"duo"_s }, { u"title"_s, u"Duo"_s } });
        QVERIFY(m_data->addToProgramme(event, { copies.first() }));
        const auto names = [&] { return m_data->event(event).value(u"programme"_s).toList().value(0).toMap().value(u"performers"_s).toString(); };
        QVERIFY(names().contains(u"Lena"_s));
        QVERIFY(m_data->deletePiece(copies.last(), false));
        const QString before = names();
        QVERIFY(before.contains(u"Ben"_s) && !before.contains(u"Lena"_s));
        if (then == u"lesson"_s) {
            QVERIFY(m_data->deleteLesson(trio));
            QVERIFY(m_store->get(u"membership"_s, hers).value(u"deleted"_s).toInt() != 0);
        } else {
            QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        }
        QVERIFY(then != u"back"_s || m_store->update(u"student"_s, m_student, { { u"deleted"_s, 0 } }));
        QCOMPARE(names(), before);
    }

    void aRemovedPlayerIsAskedForAnotherRecital()
    {
        // Her copy of the group's piece was taken out: the event is not hers, in no list
        QVERIFY(m_store->update(u"student"_s, m_student, { { u"recital_interval"_s, 1 }, { u"first_lesson"_s, u"2024-09-01"_s } }));
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, Clock::today().addDays(20).toString(Qt::ISODate) } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QString bens = m_store->create(u"membership"_s, { { u"student_id"_s, ben }, { u"start_date"_s, u"2025-09-01"_s } });
        QStringList copies;
        for (const QString &m : { bens, m_membership })
            copies << m_store->create(u"piece"_s, { { u"membership_id"_s, m }, { u"group_key"_s, u"duo"_s }, { u"title"_s, u"Duo"_s } });
        QVERIFY(m_data->addToProgramme(event, { copies.first() }));
        const auto asked = [&] {
            const QVariantList all = m_data->recitalCandidates();
            return std::any_of(all.cbegin(), all.cend(), [&](const QVariant &v) { return v.toMap().value(u"id"_s).toString() == m_student; });
        };
        QVERIFY(!asked());
        QVERIFY(m_docs->studentArchiveHtml(m_student).contains(u"Vorspiel"_s));
        QVERIFY(m_data->deletePiece(copies.last(), false));
        QVERIFY(asked());
        QVERIFY(!m_docs->studentArchiveHtml(m_student).contains(u"Vorspiel"_s));
    }

    void whatWasDeletedThereAfterwardsStaysDeleted_data()
    {
        QTest::addColumn<QString>("what");
        QTest::addColumn<QString>("how");
        for (const QString &what : { u"note"_s, u"activity"_s, u"lesson"_s, u"student"_s })
            for (const QString &how : { u"in one package"_s, u"in two packages"_s, u"the sync broke off between"_s })
                QTest::newRow(qPrintable(what + u", "_s + how)) << what << how;
    }
    void whatWasDeletedThereAfterwardsStaysDeleted()
    {
        // The laptop archives and deletes the student. The tablet does not know, changes something of theirs and
        // then deletes that on purpose: the last word is "deleted" (review round 6 of PR #33)
        QFETCH(QString, what);
        QFETCH(QString, how);
        const QString trio = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } });
        const QString second = m_store->create(u"membership"_s, { { u"lesson_id"_s, trio }, { u"student_id"_s, m_student }, { u"start_date"_s, u"2025-09-01"_s } });
        const QHash<QString, QString> ids { { u"note"_s, m_data->addNote(m_membership, u"2026-11-03"_s, u"Tonleiter"_s, false) },
                                            { u"activity"_s, m_store->create(u"activity"_s, { { u"student_id"_s, m_student }, { u"description"_s, u"Orchester"_s }, { u"continuous"_s, 1 } }) },
                                            { u"lesson"_s, second }, { u"student"_s, m_student } };
        const QString file = u"afterwards-%1.db"_s.arg(QString::fromLatin1(QTest::currentDataTag()).remove(u' ').remove(u','));
        QFile::remove(m_dir.filePath(file));
        Database d;
        QVERIFY(d.open(m_dir.filePath(file)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        QTest::qWait(5);   // afterwards: a fast computer does both in one millisecond
        const QString entity = what == u"lesson"_s ? u"membership"_s : what, id = ids.value(what);
        const QVariantMap change = what == u"note"_s ? QVariantMap { { u"content"_s, u"Etüde"_s } } : what == u"activity"_s ? QVariantMap { { u"description"_s, u"Chor"_s } }
                                   : what == u"lesson"_s ? QVariantMap { { u"end_date"_s, u"2026-11-30"_s } } : QVariantMap { { u"phone"_s, u"0123"_s } };
        QVERIFY(tablet.update(entity, id, change));
        const auto edited = tablet.changesOf(d.deviceId(), 0);
        QVERIFY(tablet.remove(entity, id));
        const auto all = tablet.changesOf(d.deviceId(), 0);
        QCOMPARE(all.size(), edited.size() + 1);
        m_store->beginSync();
        if (how != u"in one package"_s)
            QVERIFY(m_store->applyRemote(edited) >= 0);
        if (how == u"the sync broke off between"_s)
            m_store->beginSync();
        QVERIFY(m_store->applyRemote(all) >= 0);
        QCOMPARE(m_store->bringBackHidden(), QStringList());
        QVERIFY(m_store->get(entity, id).value(u"deleted"_s).toInt() != 0);
        QVERIFY(m_store->get(u"student"_s, m_student).value(u"deleted"_s).toInt() != 0);
        QFile::remove(m_dir.filePath(file));
    }

    void aFinishedProgrammeNamesWhoPlayed_data()
    {
        QTest::addColumn<QString>("date");
        QTest::addColumn<bool>("group");
        QTest::addColumn<bool>("all");
        const QString later = Clock::today().addDays(30).toString(Qt::ISODate);
        QTest::newRow("no day, a group's piece") << QString() << true << false;
        QTest::newRow("no day, nobody of the group is left") << QString() << true << true;
        QTest::newRow("no day, one student's piece") << QString() << false << false;
        QTest::newRow("a day to come, a group's piece") << later << true << false;
        QTest::newRow("a day to come, nobody of the group is left") << later << true << true;
        QTest::newRow("a day to come, one student's piece") << later << false << false;
        QTest::newRow("a day that is past, nobody of the group is left") << u"2026-06-20"_s << true << true;
    }
    void aFinishedProgrammeNamesWhoPlayed()
    {
        // Finished is past, whatever its day says. The event was deleted when the students were, so nothing
        // was written in, and is there again (user's decision of 28.12.2026, review round 5 of PR #33)
        QFETCH(QString, date);
        QFETCH(bool, group);
        QFETCH(bool, all);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, date } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QString bens = m_store->create(u"membership"_s, { { u"student_id"_s, ben }, { u"start_date"_s, u"2025-09-01"_s } });
        const QString hers = m_store->create(u"piece"_s, { { u"membership_id"_s, m_membership }, { u"group_key"_s, group ? u"duo"_s : u"solo"_s }, { u"title"_s, u"Duo"_s } });
        if (group)
            QVERIFY(!m_store->create(u"piece"_s, { { u"membership_id"_s, bens }, { u"group_key"_s, u"duo"_s }, { u"title"_s, u"Duo"_s } }).isEmpty());
        QVERIFY(m_data->addToProgramme(event, { hers }) && m_data->setEventState(event, 1, false, false));
        const auto names = [&] { return m_data->event(event).value(u"programme"_s).toList().value(0).toMap().value(u"performers"_s).toString(); };
        const QString before = names();
        QVERIFY(before.contains(u"Lena"_s) && before.contains(u"Ben"_s) == group);
        QTest::qWait(5);
        QVERIFY(m_data->deleteEvent(event));
        QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        QVERIFY(!all || m_docs->archiveAndDeleteStudent(ben).isEmpty());
        QVERIFY(m_store->update(u"event"_s, event, { { u"deleted"_s, 0 } }));   // as after a sync
        QCOMPARE(names(), before);
    }

    void whoLeftBeforeItWasFinishedDidNotPlay()
    {
        // Without a day: who was deleted before the event was finished is not among them. The clock of another
        // device is ahead: until then everything written here has the same millisecond (CI of 31.12.2026)
        m_db->clock().observe(HybridClock::make(QDateTime::currentMSecsSinceEpoch() + 120'000, 0));
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QString bens = m_store->create(u"membership"_s, { { u"student_id"_s, ben }, { u"start_date"_s, u"2025-09-01"_s } });
        QStringList copies;
        for (const QString &m : { bens, m_membership })
            copies << m_store->create(u"piece"_s, { { u"membership_id"_s, m }, { u"group_key"_s, u"duo"_s }, { u"title"_s, u"Duo"_s } });
        QVERIFY(m_data->addToProgramme(event, { copies.first() }));
        QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        QVERIFY(m_data->setEventState(event, 1, false, false));
        const QString names = m_data->event(event).value(u"programme"_s).toList().value(0).toMap().value(u"performers"_s).toString();
        QVERIFY2(names.contains(u"Ben"_s) && !names.contains(u"Lena"_s), qPrintable(names));
    }

    void aLessonThatIsThereAgainIsShown()
    {
        // The student was never away, so nobody is told; the open page has to show it all the same
        const QString trio = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } });
        const QString hers = m_store->create(u"membership"_s, { { u"lesson_id"_s, trio }, { u"student_id"_s, m_student }, { u"start_date"_s, Clock::today().toString(Qt::ISODate) } });
        QFile::remove(m_dir.filePath(u"lesson.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"lesson.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        QVERIFY(m_data->deleteLesson(trio));
        QVERIFY(!tablet.create(u"note"_s, { { u"membership_id"_s, hers }, { u"date"_s, u"2026-11-17"_s }, { u"content"_s, u"Etüde"_s } }).isEmpty());
        m_store->beginSync();
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) > 0);
        QCOMPARE(m_store->bringBackHidden(), QStringList());
        QCOMPARE(m_store->get(u"membership"_s, hers).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(m_db->meta(u"views_outdated"_s), u"1"_s);
    }

    void deletedAgainItStaysAsItWas()
    {
        // The piece went with its student, on another device; the window for the piece is still open here
        const QString piece = m_store->create(u"piece"_s, { { u"membership_id"_s, m_membership }, { u"title"_s, u"Menuett"_s } });
        QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        QCOMPARE(m_store->get(u"piece"_s, piece).value(u"deleted"_s).toInt(), Store::Whole);
        QVERIFY(m_data->deletePiece(piece, false) && m_store->removeWhole(u"student"_s, m_student));
        QCOMPARE(m_store->get(u"piece"_s, piece).value(u"deleted"_s).toInt(), Store::Whole);
        // And the other way round: taken out by itself
        const QString other = m_store->create(u"piece"_s, { { u"membership_id"_s, m_membership }, { u"title"_s, u"Marsch"_s } });
        QVERIFY(m_store->remove(u"piece"_s, other) && m_store->removeWhole(u"piece"_s, other));
        QCOMPARE(m_store->get(u"piece"_s, other).value(u"deleted"_s).toInt(), 1);
    }

    void onlyWhoDeletedTheEventDecides()
    {
        // The laptop knew the tablet's piece when it deleted the event. The phone hears of the deletion first and
        // of the piece in the next sync: news there, but not where it was deleted
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        QFile::remove(m_dir.filePath(u"decides-tablet.db"_s));
        QFile::remove(m_dir.filePath(u"decides-phone.db"_s));
        Database a, b;
        QVERIFY(a.open(m_dir.filePath(u"decides-tablet.db"_s)) && b.open(m_dir.filePath(u"decides-phone.db"_s)));
        Store tablet(&a), phone(&b);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0 && phone.applyRemote(m_store->changesSince({})) > 0);
        QVERIFY(!tablet.create(u"event_item"_s, { { u"event_id"_s, event }, { u"external_id"_s, tablet.create(u"external_piece"_s, { { u"title"_s, u"Gavotte"_s } }) } }).isEmpty());
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) > 0);
        QVERIFY(m_data->deleteEvent(event));
        phone.beginSync();
        QVERIFY(phone.applyRemote(m_store->changesOf(m_db->deviceId(), 0)) > 0);
        QCOMPARE(phone.bringBackHidden(), QStringList());
        phone.beginSync();
        QVERIFY(phone.applyRemote(tablet.changesSince({})) > 0);
        QCOMPARE(phone.bringBackHidden(), QStringList());
        QCOMPARE(phone.get(u"event"_s, event).value(u"deleted"_s).toInt(), Store::Whole);
    }

    void aPieceTakenOutOnTwoDevicesIsOut_data()
    {
        QTest::addColumn<bool>("students");
        QTest::newRow("both copies taken out") << false;
        QTest::newRow("both students deleted") << true;
    }
    void aPieceTakenOutOnTwoDevicesIsOut()
    {
        // Each device takes out one player of a duo and still knows the other: the item is there, but nobody
        // plays it (review round 7 of PR #33). Deleted with their students they played it all the same
        QFETCH(bool, students);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QString bens = m_store->create(u"membership"_s, { { u"student_id"_s, ben }, { u"start_date"_s, u"2025-09-01"_s } });
        QStringList copies;
        for (const QString &m : { m_membership, bens })
            copies << m_store->create(u"piece"_s, { { u"membership_id"_s, m }, { u"group_key"_s, u"duo"_s }, { u"title"_s, u"Duo"_s } });
        QVERIFY(m_data->addToProgramme(event, { copies.first() }));
        QFile::remove(m_dir.filePath(u"both.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"both.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        {
            delete std::exchange(m_docs, nullptr);
            delete std::exchange(m_data, nullptr);
            DataService there(&tablet, nullptr);
            QVERIFY(students ? there.deleteStudent(ben) : there.deletePiece(copies.last(), false));
        }
        m_data = new DataService(m_store, nullptr);
        m_docs = new DocumentService(m_data, nullptr);
        QVERIFY(students ? m_data->deleteStudent(m_student) : m_data->deletePiece(copies.first(), false));
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) > 0);
        const QVariantList programme = m_data->event(event).value(u"programme"_s).toList();
        QCOMPARE(programme.size(), students ? 1 : 0);
        if (students)
            for (const QString &name : { u"Lena"_s, u"Ben"_s })
                QVERIFY(programme.first().toMap().value(u"performers"_s).toString().contains(name));
    }

    void whatIsChangedInAPastProgrammeArrives_data()
    {
        QTest::addColumn<bool>("removed");
        QTest::addColumn<bool>("before");
        for (const bool removed : { false, true })
            for (const bool before : { false, true })
                QTest::addRow("%s, %s the student is deleted here", removed ? "taken out" : "another order", before ? "before" : "after") << removed << before;
    }
    void whatIsChangedInAPastProgrammeArrives()
    {
        // The student is deleted here, so what was played is written in. On the tablet the programme is put right:
        // it is the same item, what is changed at it counts (review round 7 of PR #33)
        QFETCH(bool, removed);
        QFETCH(bool, before);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        for (const QString &title : { u"Menuett"_s, u"Gavotte"_s })
            QVERIFY(m_data->addExternal(event, { { u"title"_s, title } }));
        QVERIFY(m_data->addToProgramme(event, { m_store->create(u"piece"_s, { { u"membership_id"_s, m_membership }, { u"group_key"_s, u"solo"_s }, { u"title"_s, u"Walzer"_s } }) }));
        QFile::remove(m_dir.filePath(u"right.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"right.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        QStringList items;
        for (const QVariantMap &i : tablet.select(u"event_item"_s, u"event_id = ?"_s, { event }, u"position"_s))
            items << i.value(u"id"_s).toString();
        const auto change = [&] {
            if (removed)
                return tablet.remove(u"event_item"_s, items.at(2));
            return tablet.update(u"event_item"_s, items.at(2), { { u"position"_s, 0 } }) && tablet.update(u"event_item"_s, items.at(0), { { u"position"_s, 1 } })
                   && tablet.update(u"event_item"_s, items.at(1), { { u"position"_s, 2 } });
        };
        QTest::qWait(5);
        QVERIFY(!before || change());
        QTest::qWait(5);
        QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        QTest::qWait(5);
        QVERIFY(before || change());
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) >= 0 && tablet.applyRemote(m_store->changesSince({})) >= 0);
        QStringList shown;
        for (const QVariant &v : m_data->event(event).value(u"programme"_s).toList())
            shown << v.toMap().value(u"title"_s).toString();
        QCOMPARE(shown, removed ? QStringList({ u"Menuett"_s, u"Gavotte"_s }) : QStringList({ u"Walzer"_s, u"Menuett"_s, u"Gavotte"_s }));
        const auto order = [&](const Store &s) {
            QStringList out;
            for (const QVariantMap &i : s.select(u"event_item"_s, u"event_id = ?"_s, { event }, u"position, id"_s))
                out << i.value(u"id"_s).toString();
            return out;
        };
        QCOMPARE(order(tablet), order(*m_store));
    }

    void aPieceDeletedElsewhereStaysInAPastProgramme_data()
    {
        QTest::addColumn<bool>("synced");
        QTest::newRow("the tablet knows of the student") << true;
        QTest::newRow("the tablet was offline") << false;
    }
    void aPieceDeletedElsewhereStaysInAPastProgramme()
    {
        // Anna is deleted here, the duo she played with Ben is written in. On the tablet the duo is deleted for all,
        // before or after the sync: the past programme is the same either way (check before review round 8 of PR #33)
        QFETCH(bool, synced);
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s }, { u"surname"_s, u"Probe"_s } });
        const QString his = m_store->create(u"membership"_s, { { u"lesson_id"_s, m_store->get(u"membership"_s, m_membership).value(u"lesson_id"_s) }, { u"student_id"_s, ben }, { u"start_date"_s, u"2026-01-01"_s } });
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        const QString hers = m_store->create(u"piece"_s, { { u"membership_id"_s, m_membership }, { u"group_key"_s, u"duo"_s }, { u"title"_s, u"Duo"_s } });
        const QString other = m_store->create(u"piece"_s, { { u"membership_id"_s, his }, { u"group_key"_s, u"duo"_s }, { u"title"_s, u"Duo"_s } });
        QVERIFY(m_data->addToProgramme(event, { hers }));
        QFile::remove(m_dir.filePath(u"duo.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"duo.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        QTest::qWait(5);
        QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        QVERIFY(!synced || tablet.applyRemote(m_store->changesSince({})) > 0);
        QTest::qWait(5);
        const auto programme = [&event](const DataService &on) { return on.event(event).value(u"programme"_s).toList(); };
        const auto on = [&](Store *store, const std::function<void(DataService &)> &what) {   // one at a time
            delete std::exchange(m_docs, nullptr);
            delete std::exchange(m_data, nullptr);
            {
                DataService one(store, nullptr);
                what(one);
            }
            m_data = new DataService(m_store, nullptr);
            m_docs = new DocumentService(m_data, nullptr);
        };
        bool deleted = false;
        QVariantList afterwards;
        on(&tablet, [&](DataService &there) {
            deleted = there.deletePiece(other, true) && (synced || there.deletePiece(hers, true));
            afterwards = programme(there);
        });
        QVERIFY(deleted);
        QCOMPARE(afterwards.size(), synced ? 1 : 0);   // deleted by hand: not shown there any more
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) >= 0 && tablet.applyRemote(m_store->changesSince({})) >= 0);
        on(&tablet, [&](DataService &there) { afterwards = programme(there); });
        for (const QVariantList &shown : { programme(*m_data), afterwards }) {
            QCOMPARE(shown.size(), 1);
            QCOMPARE(shown.first().toMap().value(u"title"_s).toString(), u"Duo"_s);
        }
    }

    void aPostponedEventIsStillToCome_data()
    {
        QTest::addColumn<bool>("group");
        QTest::newRow("a piece of her own") << false;
        QTest::newRow("a group's piece") << true;
    }
    void aPostponedEventIsStillToCome()
    {
        // It was to be yesterday and did not take place. The student was deleted before the date was put right:
        // what was written in for her is no word on an event to come (review round 7 of PR #33)
        QFETCH(bool, group);
        const auto now = qScopeGuard([] { Clock::pretend({}); });
        const QDate today = Clock::today();
        const auto day = [&](int days) { return today.addDays(days).toString(Qt::ISODate); };
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, day(-1) } });
        const QString hers = m_store->create(u"piece"_s, { { u"membership_id"_s, m_membership }, { u"group_key"_s, u"duo"_s }, { u"title"_s, u"Duo"_s } });
        if (group) {
            const QString bens = m_store->create(u"membership"_s, { { u"student_id"_s, m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } }) }, { u"start_date"_s, u"2025-09-01"_s } });
            QVERIFY(!m_store->create(u"piece"_s, { { u"membership_id"_s, bens }, { u"group_key"_s, u"duo"_s }, { u"title"_s, u"Duo"_s } }).isEmpty());
        }
        QVERIFY(m_data->addToProgramme(event, { hers }));
        QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        const auto names = [&] {
            const QVariantList programme = m_data->event(event).value(u"programme"_s).toList();
            return programme.isEmpty() ? u"-"_s : programme.first().toMap().value(u"performers"_s).toString();
        };
        QVERIFY(names().contains(u"Lena"_s));
        const auto withoutHer = [&] { return !names().contains(u"Lena"_s) && names().contains(group ? u"Ben"_s : u"-"_s); };
        QVERIFY(m_store->update(u"event"_s, event, { { u"date"_s, day(20) } }));
        QVERIFY2(withoutHer(), qPrintable(names()));
        Clock::pretend(today.addDays(30), QTime(12, 0));   // it took place, without her
        QVERIFY2(withoutHer(), qPrintable(names()));
        Clock::pretend({});
        QVERIFY(m_store->update(u"event"_s, event, { { u"date"_s, day(-2) } }));   // a wrong date, nothing more: she played
        QVERIFY(names().contains(u"Lena"_s));
    }

    void composersOfADeletedEventAreNotOffered()
    {
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s } });
        QVERIFY(m_data->addExternal(event, { { u"title"_s, u"Menuett"_s }, { u"composer"_s, u"Musterkomponist"_s } }));
        QVERIFY(m_data->composers().contains(u"Musterkomponist"_s));
        QVERIFY(m_data->deleteEvent(event));
        QVERIFY(!m_data->composers().contains(u"Musterkomponist"_s));
    }

    void aPlanTakenOverLongAgo()
    {
        // The tablet lay in a drawer for two years with its point (review round 4 of PR #33)
        static qint64 later = 0;
        const QString plan = m_store->create(u"plan"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-11-17"_s }, { u"content"_s, u"Tonleiter"_s } });
        const QString other = m_store->create(u"plan"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-11-24"_s }, { u"content"_s, u"Etüde"_s } });
        QFile::remove(m_dir.filePath(u"drawer.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"drawer.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        QVERIFY(tablet.update(u"plan"_s, plan, { { u"content"_s, u"Tonleiter\n\nVibrato"_s } }));
        QVERIFY(!m_data->planToNote(plan, u"Tonleiter"_s, QString(), false, u"Tonleiter"_s).isEmpty());
        later = QDateTime::currentMSecsSinceEpoch() + qint64(730) * 24 * 3600 * 1000;
        m_db->clock().setWallClock([] { return later; });
        QVERIFY(!m_data->planToNote(other, u"Etüde"_s, QString(), false, u"Etüde"_s).isEmpty());
        m_store->beginSync();
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) > 0);
        m_store->bringBackHidden();
        QCOMPARE(m_store->get(u"plan"_s, plan).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(m_store->get(u"plan"_s, other).value(u"deleted"_s).toInt(), 1);
        // The open page has to show it, though nobody is told (the sync that brought it may have ended before)
        QCOMPARE(m_db->meta(u"views_outdated"_s), u"1"_s);
    }

    void lentMusicIsSeenWhereItWasLent()
    {
        // The other device, an older Qupil, deleted without looking for what it did not know
        const QString max = m_store->create(u"student"_s, { { u"forename"_s, u"Max"_s } });   // nothing else of theirs
        const QString music = m_store->create(u"library_item"_s, { { u"title"_s, u"Duette"_s } });
        QFile::remove(m_dir.filePath(u"older.db"_s));
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"older.db"_s)));
        Store older(&d);
        QVERIFY(older.applyRemote(m_store->changesSince({})) > 0);
        QVERIFY(m_store->update(u"library_item"_s, music, { { u"lent_to"_s, max } }));
        QVERIFY(older.remove(u"student"_s, max));
        m_store->beginSync();
        QVERIFY(m_store->applyRemote(older.changesSince({})) >= 0);
        QCOMPARE(m_store->bringBackHidden().size(), 1);
        QCOMPARE(m_store->get(u"student"_s, max).value(u"deleted"_s).toInt(), 0);
    }

    void aRenamedStudentKeepsTheirEntry()
    {
        // Archived as "Alex", corrected to "Alexander". Another student is called Alex now, with the
        // same few entries: the name does not tell whose an entry is (review round 2 of PR #33)
        const auto alex = [&] { return m_store->create(u"student"_s, { { u"forename"_s, u"Alex"_s }, { u"surname"_s, u"Beispiel"_s }, { u"instrument"_s, u"Geige"_s } }); };
        const QString first = alex(), entry = m_docs->archiveStudent(first);
        QVERIFY(!entry.isEmpty() && m_store->update(u"student"_s, first, { { u"forename"_s, u"Alexander"_s } }));
        const QString second = alex(), own = m_docs->archiveStudent(second);
        QVERIFY(!own.isEmpty() && own != entry);
        QCOMPARE(m_docs->archiveAndDeleteStudent(second), QString());
        QCOMPARE(m_store->get(u"student_archive"_s, entry).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(m_store->select(u"student_archive"_s, u"deleted = 0 AND forename = 'Alex'"_s).size(), 2);
        // An event moved to another day, and a new one on the old day
        const auto recital = [&] { return m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } }); };
        const QString june = recital(), programme = m_docs->archiveEvent(june);
        QVERIFY(!programme.isEmpty() && m_store->update(u"event"_s, june, { { u"date"_s, u"2026-07-04"_s } }));
        QCOMPARE(m_docs->archiveAndDeleteEvent(recital()), QString());
        QCOMPARE(m_store->get(u"event_archive"_s, programme).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(m_store->select(u"event_archive"_s, u"deleted = 0"_s).size(), 2);
    }

    void aLateAnswerBringsTheStudentBack_data()
    {
        QTest::addColumn<QString>("what");
        QTest::addColumn<bool>("tabletFirst");
        for (const char *what : { "question", "feedback" })
            for (const bool first : { false, true })
                QTest::addRow("%s, %s", what, first ? "the tablet syncs first" : "the laptop syncs first") << QString::fromLatin1(what) << first;
    }

    void aLateAnswerBringsTheStudentBack()
    {
        // The tablet stored a question and an answer to a task from the booklet. The laptop, without
        // them, ended the coupling, archived and deleted: they are in no archive (S1, review round 2 of PR #33)
        QFETCH(QString, what);
        QFETCH(bool, tabletFirst);
        const QString known = uR"([{"id":"q1","text":"Welcher Bogen?","at":1}])"_s;
        const QString coupling = m_store->create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"share_id"_s, u"7"_s }, { u"created"_s, u"2026-10-01"_s },
                                                                  { u"questions"_s, known } });
        const QString task = m_store->create(u"task"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-11-03"_s }, { u"title"_s, u"Tonleiter"_s },
                                                          { u"feedback"_s, uR"({"practiced":1,"at":1})"_s } });
        Database d;
        const QString file = u"answer-%1-%2.db"_s.arg(what).arg(int(tabletFirst));
        QVERIFY(d.open(m_dir.filePath(file)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        const auto sync = [](Store &to, Store &from) {
            to.beginSync();
            return to.applyRemote(from.changesSince({})) >= 0 ? to.bringBackHidden() : QStringList { u"failed"_s };
        };
        const auto remove = [&] {
            return m_store->update(u"coupling"_s, coupling, { { u"ended"_s, u"2026-12-20"_s }, { u"share_id"_s, QString() } })
                   && m_docs->archiveAndDeleteStudent(m_student).isEmpty();
        };
        // Only read there, or the same answer again: nothing new
        QVERIFY(tablet.update(u"coupling"_s, coupling, { { u"questions"_s, uR"([{"id":"q1","text":"Welcher Bogen?","at":1,"read":true}])"_s } }));
        QVERIFY(tablet.update(u"task"_s, task, { { u"feedback"_s, uR"({"practiced":1,"at":2})"_s } }));
        QVERIFY(remove());
        QVERIFY(sync(*m_store, tablet).isEmpty());
        Database p;
        const QString phoneFile = u"phone-"_s + file;
        QVERIFY(p.open(m_dir.filePath(phoneFile)));
        Store phone(&p);   // knows of the deletion, not of what comes now
        QVERIFY(phone.applyRemote(m_store->changesSince({})) > 0);

        QVERIFY(what == u"question"_s
                    ? tablet.update(u"coupling"_s, coupling, { { u"questions"_s, uR"([{"id":"q1","text":"Welcher Bogen?","at":1},{"id":"q2","text":"Welche Saiten?","at":2}])"_s } })
                    : tablet.update(u"task"_s, task, { { u"feedback"_s, uR"({"practiced":3,"works":2,"at":3})"_s } }));
        if (tabletFirst)
            QVERIFY(sync(tablet, *m_store).isEmpty());
        QCOMPARE(sync(*m_store, tablet).size(), 1);
        const QString html = m_docs->studentArchiveHtml(m_student);
        QVERIFY(what == u"question"_s ? html.contains(u"Welche Saiten?"_s) : m_store->get(u"task"_s, task).value(u"deleted"_s).toInt() == 0);
        // Read, archived and deleted again: it stays, and the tablet follows
        QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        QVERIFY(sync(tablet, *m_store).isEmpty());
        QVERIFY(sync(*m_store, tablet).isEmpty());
        // New to the phone, but it was not the one that deleted: archived long ago
        QVERIFY(sync(phone, *m_store).isEmpty());
        for (Store *s : { m_store, &tablet, &phone })
            QVERIFY(s->get(u"student"_s, m_student).value(u"deleted"_s).toInt() != 0);
        QFile::remove(m_dir.filePath(file));
        QFile::remove(m_dir.filePath(phoneFile));
    }

    void theEntryOfADeletedStudentIsItsOwn()
    {
        // Archived before without deleting. The tablet takes that entry out of the archive, here the
        // student is archived with the same content and deleted: there is an entry (S1, fresh check of 29.12.2026)
        const QString first = m_docs->archiveStudent(m_student);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        const QString programme = m_docs->archiveEvent(event);
        QVERIFY(!first.isEmpty() && !programme.isEmpty());
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"entry.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        QCOMPARE(m_docs->archiveAndDeleteStudent(m_student), QString());
        QCOMPARE(m_docs->archiveAndDeleteEvent(event), QString());
        QCOMPARE(entriesOf(u"Lena"_s).size(), 1);   // and not two of the same
        QCOMPARE(m_store->select(u"event_archive"_s, u"deleted = 0"_s).size(), 1);
        QVERIFY(tablet.remove(u"student_archive"_s, first) && tablet.remove(u"event_archive"_s, programme));
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) >= 0 && tablet.applyRemote(m_store->changesSince({})) > 0);
        QCOMPARE(entriesOf(u"Lena"_s).size(), 1);
        QCOMPARE(tablet.select(u"student_archive"_s, u"deleted = 0"_s).size(), 1);
        QCOMPARE(m_store->select(u"event_archive"_s, u"deleted = 0"_s).size(), 1);
        QFile::remove(m_dir.filePath(u"entry.db"_s));
    }

    void theEntryOfADeletedOneIsNobodyElses()
    {
        // The tablet archives an event as well, without knowing of the archive here, and takes it
        // out again. An older Qupil 2 writes its longer archive of a student into the entry with the
        // student's id. Neither may take what was archived here before the deletion, or the other way round
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        const QString old = m_docs->studentArchiveHtml(m_student);
        QCOMPARE(m_store->create(u"student_archive"_s, { { u"id"_s, m_student }, { u"forename"_s, u"Lena"_s }, { u"surname"_s, m_store->get(u"student"_s, m_student).value(u"surname"_s) },
                                                         { u"content"_s, TextPack::pack(old) } }), m_student);
        Database d;
        QVERIFY(d.open(m_dir.filePath(u"others.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        QCOMPARE(m_docs->archiveAndDeleteEvent(event), QString());
        QCOMPARE(m_docs->archiveAndDeleteStudent(m_student), QString());
        {
            delete std::exchange(m_docs, nullptr);
            delete std::exchange(m_data, nullptr);
            DataService data(&tablet, nullptr);
            DocumentService docs(&data, nullptr);
            const QString theirs = docs.archiveEvent(event);
            QVERIFY(!theirs.isEmpty() && tablet.remove(u"event_archive"_s, theirs));
            QVERIFY(tablet.update(u"student_archive"_s, m_student, { { u"content"_s, TextPack::pack(old + u"<p>Gavotte langsam</p>"_s) } }));
        }
        m_data = new DataService(m_store, nullptr);
        m_docs = new DocumentService(m_data, nullptr);
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) >= 0);
        QCOMPARE(m_store->select(u"event_archive"_s, u"deleted = 0"_s).size(), 1);
        QStringList all;
        for (const QVariantMap &e : entriesOf(u"Lena"_s))
            all << TextPack::unpack(e.value(u"content"_s).toString());
        QVERIFY(!all.filter(u"Gavotte langsam"_s).isEmpty());
        QFile::remove(m_dir.filePath(u"others.db"_s));
    }

    void anEditOfWhatWasDeletedComesBack_data()
    {
        QTest::addColumn<QString>("entity");
        QTest::addColumn<QVariantMap>("record");
        QTest::addColumn<QString>("text");
        QTest::newRow("activity") << u"activity"_s << QVariantMap { { u"description"_s, u"Orchester"_s } } << u"description"_s;
        QTest::newRow("reminder") << u"reminder"_s << QVariantMap { { u"text"_s, u"Saiten"_s }, { u"mode"_s, 2 } } << u"text"_s;
    }

    void anEditOfWhatWasDeletedComesBack()
    {
        // Known here and deleted with the student; its new text comes later (review round 1 of PR #33)
        QFETCH(QString, entity);
        QFETCH(QVariantMap, record);
        QFETCH(QString, text);
        record.insert(u"student_id"_s, m_student);
        const QString id = m_store->create(entity, record), other = m_store->create(entity, record);
        Database d;
        QVERIFY(d.open(m_dir.filePath(entity + u"-edit.db"_s)));
        Store tablet(&d);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0);
        QVERIFY(tablet.update(entity, id, { { text, u"ab 18 Uhr"_s } }));
        QVERIFY(m_data->deleteStudent(m_student));
        m_store->beginSync();
        QVERIFY(m_store->applyRemote(tablet.changesSince({})) > 0);
        QCOMPARE(m_store->bringBackHidden().size(), 1);
        QCOMPARE(m_store->get(u"student"_s, m_student).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(m_store->get(entity, id).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(m_store->get(entity, id).value(text).toString(), u"ab 18 Uhr"_s);
        QCOMPARE(m_store->get(entity, other).value(u"deleted"_s).toInt(), 1);   // nothing new in it: it is in the archive
        QFile::remove(m_dir.filePath(entity + u"-edit.db"_s));
    }

    void anotherEditComesAfterTheStudentIsBack()
    {
        // Three devices one after another: a new note brings the student back, then the tablet
        // brings its edits of what went with the student. What had been taken out on purpose stays out
        const auto note = [&](const QString &text) {
            return m_store->create(u"note"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-11-03"_s }, { u"content"_s, text } });
        };
        const QString scale = note(u"Tonleiter"_s), onPurpose = note(u"Irrtum"_s);
        const QString activity = m_store->create(u"activity"_s, { { u"student_id"_s, m_student }, { u"description"_s, u"Orchester"_s } });
        const QString plan = m_store->create(u"plan"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-11-10"_s }, { u"content"_s, u"Vibrato"_s } });
        Database d, e;
        QVERIFY(d.open(m_dir.filePath(u"back-tablet.db"_s)) && e.open(m_dir.filePath(u"back-phone.db"_s)));
        Store tablet(&d), phone(&e);
        QVERIFY(tablet.applyRemote(m_store->changesSince({})) > 0 && phone.applyRemote(m_store->changesSince({})) > 0);
        QVERIFY(tablet.update(u"note"_s, scale, { { u"content"_s, u"Tonleiter in Terzen"_s } }));
        QVERIFY(tablet.update(u"note"_s, onPurpose, { { u"content"_s, u"Irrtum."_s } }));
        QVERIFY(tablet.update(u"activity"_s, activity, { { u"description"_s, u"Orchester ab 18 Uhr"_s } }));
        QVERIFY(tablet.update(u"plan"_s, plan, { { u"content"_s, u"Vibrato langsam"_s } }));
        QVERIFY(!phone.create(u"note"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-11-04"_s }, { u"content"_s, u"Bourrée"_s } }).isEmpty());
        QVERIFY(m_store->remove(u"note"_s, onPurpose));
        QVERIFY(m_data->deleteStudent(m_student));
        const auto sync = [&](Store &from) {
            m_store->beginSync();
            const bool ok = m_store->applyRemote(from.changesSince({})) > 0;
            return ok ? m_store->bringBackHidden() : QStringList { u"failed"_s };
        };
        QCOMPARE(sync(phone).size(), 1);
        QCOMPARE(m_store->get(u"note"_s, scale).value(u"deleted"_s).toInt(), 1);   // nothing new in it yet
        QCOMPARE(sync(tablet).size(), 1);   // told again: there is more to read
        const auto there = [&](const QString &entity, const QString &id) { return m_store->get(entity, id).value(u"deleted"_s).toInt() == 0; };
        QVERIFY(there(u"note"_s, scale) && there(u"activity"_s, activity) && there(u"plan"_s, plan) && there(u"membership"_s, m_membership));
        QVERIFY(!there(u"note"_s, onPurpose));
        // Taken out now, on purpose: another edit does not bring it back
        QVERIFY(m_store->remove(u"note"_s, scale));
        QVERIFY(tablet.update(u"note"_s, scale, { { u"content"_s, u"Tonleiter in Sexten"_s } }));
        QVERIFY(sync(tablet).isEmpty());
        QVERIFY(!there(u"note"_s, scale));
        QFile::remove(m_dir.filePath(u"back-tablet.db"_s));
        QFile::remove(m_dir.filePath(u"back-phone.db"_s));
    }

    void archivedAndDeletedIsOneStep_data()
    {
        QTest::addColumn<bool>("ofEvent");
        QTest::newRow("student") << false;
        QTest::newRow("event") << true;
    }

    void archivedAndDeletedIsOneStep()
    {
        // Between "archived" and "deleted" the sync could bring a note, which was deleted and in no
        // archive. When the archive entry is there for others, the student is gone too (S1, OP-103)
        QFETCH(bool, ofEvent);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-12-11"_s } });
        const QString entity = ofEvent ? u"event"_s : u"student"_s, id = ofEvent ? event : m_student;
        QList<int> deletedThen;
        connect(m_store, &Store::dataChanged, this, [&] {
            if (!m_store->select(entity + u"_archive"_s, u"deleted = 0"_s).isEmpty())
                deletedThen << m_store->get(entity, id).value(u"deleted"_s).toInt();
        });
        const QString problem = ofEvent ? m_docs->archiveAndDeleteEvent(event) : m_docs->archiveAndDeleteStudent(m_student);
        m_store->disconnect(this);
        QCOMPARE(problem, QString());
        QVERIFY(!deletedThen.isEmpty());
        QVERIFY(!deletedThen.contains(0));
    }

    void whatIsNotDeletedIsNotArchivedEither()
    {
        // A coupled student is not deleted: the step is given up as a whole and says why
        QVERIFY(!m_store->create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"created"_s, u"2026-11-01"_s },
                                                  { u"share_id"_s, u"7"_s } }).isEmpty());
        QCOMPARE(m_docs->archiveAndDeleteStudent(m_student), u"delete"_s);
        QCOMPARE(m_store->get(u"student"_s, m_student).value(u"deleted"_s).toInt(), 0);
        QVERIFY(entriesOf(u"Lena"_s).isEmpty());
        QCOMPARE(m_docs->archiveAndDeleteStudent(u"no-such-student"_s), u"archive"_s);
    }

    void aPastProgrammeKeepsADeletedStudent()
    {
        // Decision of 28.12.2026 (variant A, OP-113): a past programme stays complete, with piece and
        // name, also in its archive; from one still to come the piece goes
        const auto now = qScopeGuard([] { Clock::pretend({}); });
        Clock::pretend(QDate(2026, 12, 29), QTime(12, 0));
        const QString past = m_store->create(u"event"_s, { { u"title"_s, u"Sommervorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        const QString next = m_store->create(u"event"_s, { { u"title"_s, u"Frühjahrsvorspiel"_s }, { u"date"_s, u"2027-03-20"_s } });
        const QString piece = m_data->addPiece(m_membership, { { u"title"_s, u"Bourrée"_s } }, false);
        QVERIFY(m_data->addToProgramme(past, { piece }) && m_data->addToProgramme(next, { piece }));
        QVERIFY(m_data->deleteStudent(m_student));

        const QVariantList programme = m_data->event(past).value(u"programme"_s).toList();
        QCOMPARE(programme.size(), 1);
        QCOMPARE(programme.first().toMap().value(u"title"_s).toString(), u"Bourrée"_s);
        QVERIFY(programme.first().toMap().value(u"performers"_s).toString().contains(u"Lena"_s));
        const QString html = m_docs->archiveHtml(u"event_archive"_s, m_docs->archiveEvent(past));
        QVERIFY(html.contains(u"Bourrée"_s) && html.contains(u"Lena"_s));
        QVERIFY(m_data->event(next).value(u"programme"_s).toList().isEmpty());
    }

    void aPastProgrammeWhenTheStudentComesBack_data()
    {
        QTest::addColumn<bool>("clockAhead");
        QTest::newRow("clocks agree") << false;
        QTest::newRow("another device's clock is five minutes ahead") << true;
    }

    void aPastProgrammeWhenTheStudentComesBack()
    {
        // Deleted, back because a note came from the tablet, deleted again a day later (decision of
        // 29.12.2026): the past programme has piece and name all the time (decision of 28.12.2026)
        QFETCH(bool, clockAhead);
        const auto now = qScopeGuard([] { Clock::pretend({}); });
        Clock::pretend(QDate(2026, 12, 29), QTime(12, 0));
        const QString tablet = u"0190a0b0-0000-7000-8000-0000000000d4"_s;
        const QString past = m_store->create(u"event"_s, { { u"title"_s, u"Sommervorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        const QString piece = m_data->addPiece(m_membership, { { u"title"_s, u"Menuett"_s } }, false);
        QVERIFY(m_data->addToProgramme(past, { piece }));
        const auto programme = [&] {
            const QVariantList all = m_data->event(past).value(u"programme"_s).toList();
            const QVariantMap first = all.value(0).toMap();
            return u"%1 %2 %3"_s.arg(all.size()).arg(first.value(u"title"_s).toString()).arg(int(first.value(u"performers"_s).toString().contains(u"Lena"_s)));
        };
        if (clockAhead) {
            // The tablet, its clock ahead, was the last to change something of her; the sync wrote it
            // from its own connection, so this one has not heard of that time
            Database other;
            QVERIFY(other.open(m_dir.filePath(u"q.db"_s)));
            QCOMPARE(Store(&other).applyRemote({ Change { tablet, 1, HybridClock::make(QDateTime::currentMSecsSinceEpoch() + 5 * 60 * 1000, 0), u"student"_s,
                                                          m_student, { { u"phone"_s, u"0123"_s } } } }), 1);
        }
        QCOMPARE(programme(), u"1 Menuett 1"_s);
        QVERIFY(m_data->deleteStudent(m_student));
        QCOMPARE(programme(), u"1 Menuett 1"_s);

        m_store->beginSync();
        QCOMPARE(m_store->applyRemote({ Change { tablet, 2, HybridClock::make(QDateTime::currentMSecsSinceEpoch(), 0), u"note"_s,
                                                 u"0190a0b0-2222-7000-8000-00000000000c"_s,
                                                 { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-12-28"_s }, { u"content"_s, u"Bourrée"_s } } } }), 1);
        QCOMPARE(m_store->bringBackHidden().size(), 1);
        QCOMPARE(programme(), u"1 Menuett 1"_s);

        m_db->clock().observe(HybridClock::make(QDateTime::currentMSecsSinceEpoch() + 24 * 3600 * 1000, 0));
        QVERIFY(m_data->deleteStudent(m_student));
        QCOMPARE(programme(), u"1 Menuett 1"_s);
        QVERIFY(m_docs->archiveHtml(u"event_archive"_s, m_docs->archiveEvent(past)).contains(u"Lena"_s));
    }

    void programmesPastAndToCome()
    {
        // A piece of two and one of her own, in a past programme and in one to come. Whoever is deleted
        // before the day does not play, also when the day is over; whoever played stays
        const auto now = qScopeGuard([] { Clock::pretend({}); });
        // (Counted from today: the clock of the data never goes back behind what was written before)
        const QDate today = QDate::currentDate(), summer = today.addDays(-200), newYear = today.addDays(4);
        const auto iso = [](const QDate &d) { return d.toString(Qt::ISODate); };
        const QString born = iso(summer.addYears(-11).addDays(30));   // 10 years old in the summer, 11 now
        Clock::pretend(today, QTime(23, 59));
        m_db->clock().setWallClock([] { return Clock::now().toMSecsSinceEpoch(); });   // what is written has that time too
        const QString lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } });
        const auto join = [&](const QString &name) {
            const QString s = m_store->create(u"student"_s, { { u"forename"_s, name }, { u"surname"_s, u"Beispiel"_s }, { u"birthday"_s, born } });
            return std::pair { s, m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, s }, { u"start_date"_s, u"2025-09-01"_s } }) };
        };
        const auto [ada, adas] = join(u"Ada"_s);
        const auto [ben, bens] = join(u"Ben"_s);
        const QString duo = m_data->addPiece(adas, { { u"title"_s, u"Duo"_s }, { u"composer"_s, u"Muster"_s }, { u"duration"_s, 4 } }, true);
        const QString solo = m_data->addPiece(adas, { { u"title"_s, u"Solo"_s } }, false);
        const QString past = m_store->create(u"event"_s, { { u"title"_s, u"Sommervorspiel"_s }, { u"date"_s, iso(summer) } });
        const QString next = m_store->create(u"event"_s, { { u"title"_s, u"Neujahrsvorspiel"_s }, { u"date"_s, iso(newYear) } });
        for (const QString &e : { past, next })
            QVERIFY(m_data->addToProgramme(e, { duo, solo }));
        const auto programme = [&](const QString &event) {
            QStringList all;
            for (const QVariant &v : m_data->event(event).value(u"programme"_s).toList()) {
                const QVariantMap r = v.toMap();
                const QString who = r.value(u"performers"_s).toString();
                all << r.value(u"title"_s).toString() + (who.contains(u"Ada"_s) ? u" Ada"_s : QString()) + (who.contains(u"Ben"_s) ? u" Ben"_s : QString())
                           + (who.contains(u"(10)"_s) ? u" 10"_s : QString()) + (who.contains(u"(11)"_s) ? u" 11"_s : QString())
                           + (r.value(u"external"_s).toBool() ? u" extern"_s : QString());
            }
            return all.join(u", "_s);
        };
        const QString played = u"Duo Ada Ben 10, Solo Ada 10"_s;   // as old as in June
        QCOMPARE(programme(past), played);
        QCOMPARE(programme(next), u"Duo Ada Ben 11, Solo Ada 11"_s);
        QVERIFY(m_data->deleteStudent(ada));
        QCOMPARE(programme(past), played);
        QCOMPARE(programme(next), u"Duo Ben 11"_s);
        QCOMPARE(m_data->event(past).value(u"externalCount"_s).toInt(), 0);
        QCOMPARE(m_data->event(past).value(u"playingMinutes"_s).toInt(), 4);
        Clock::pretend(newYear.addDays(1), QTime(12, 0));
        QCOMPARE(programme(past), played);
        QCOMPARE(programme(next), u"Duo Ben 11"_s);
        QVERIFY(m_data->deleteStudent(ben));   // and the last of the two
        QCOMPARE(programme(past), played);
        QCOMPARE(programme(next), u"Duo Ben 11"_s);
        // Deleted, nothing shows it any more; what it was made of stays with it
        QVERIFY(m_data->deleteEvent(past));
        QVERIFY(m_data->event(past).isEmpty());
        QCOMPARE(m_store->select(u"event_item"_s, u"event_id = ?"_s, { past }).size(), 2);
    }

    void deletedOnTheDayOfTheEvent_data()
    {
        QTest::addColumn<int>("minutes");   // the event began that long before the deletion
        QTest::addColumn<bool>("timed");
        QTest::addColumn<bool>("played");
        // Minutes, so that both are on the same day (two hours were not, late in the evening)
        QTest::newRow("it began before") << 3 << true << true;
        QTest::newRow("no time given") << 0 << false << true;
        QTest::newRow("before it began") << -3 << true << false;
    }

    void deletedOnTheDayOfTheEvent()
    {
        // The event is not marked as finished yet (fresh check of 29.12.2026). Deleted before it
        // began, the student did not play, the next day neither (review round 1 of PR #33)
        QFETCH(int, minutes);
        QFETCH(bool, timed);
        QFETCH(bool, played);
        const auto now = qScopeGuard([] { Clock::pretend({}); });
        const QDateTime begin = QDateTime::currentDateTime().addSecs(-60 * minutes);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, begin.date().toString(Qt::ISODate) },
                                                            { u"time"_s, timed ? begin.toString(u"HH:mm"_s) : QString() } });
        const QString open = m_store->create(u"event"_s, { { u"title"_s, u"Irgendwann"_s } });
        const QString piece = m_data->addPiece(m_membership, { { u"title"_s, u"Menuett"_s } }, false);
        QVERIFY(m_data->addToProgramme(event, { piece }) && m_data->addToProgramme(open, { piece }));
        QVERIFY(m_data->deleteStudent(m_student));
        const auto shown = [&] { return m_data->event(event).value(u"programme"_s).toList().size(); };
        QCOMPARE(shown(), played ? 1 : 0);
        Clock::pretend(QDate::currentDate().addDays(2), QTime(12, 0));
        QCOMPARE(shown(), played ? 1 : 0);
        QVERIFY(m_data->setEventState(event, 1, false, false) && m_data->setEventState(open, 1, false, false));
        QCOMPARE(shown(), played ? 1 : 0);
        const QString archived = m_docs->archiveEvent(event);
        QCOMPARE(TextPack::unpack(m_store->get(u"event_archive"_s, archived).value(u"content"_s).toString()).contains(u"Menuett"_s), played);
        QVERIFY(m_data->event(open).value(u"programme"_s).toList().isEmpty());   // without a day: it was still to come,
        QVERIFY(m_store->select(u"event_item"_s, u"event_id = ?"_s, { open }).isEmpty());   // so it is not kept either
    }

    void aProgrammeToComeHasThePieceAgainWhenTheStudentIsBack()
    {
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, QDate::currentDate().addDays(4).toString(Qt::ISODate) } });
        const QString piece = m_data->addPiece(m_membership, { { u"title"_s, u"Menuett"_s } }, false);
        QVERIFY(m_data->addToProgramme(event, { piece }) && m_data->deleteStudent(m_student));
        QVERIFY(m_data->event(event).value(u"programme"_s).toList().isEmpty());
        // Another device had changed the piece: both are back, and so is the piece in the programme
        for (const auto &[entity, id] : { std::pair { u"student"_s, m_student }, { u"membership"_s, m_membership }, { u"piece"_s, piece } })
            QVERIFY(m_store->update(entity, id, { { u"deleted"_s, 0 } }));
        QCOMPARE(m_data->event(event).value(u"programme"_s).toList().size(), 1);
    }

    void theListCountsWhatTheProgrammeShows()
    {
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, QDate::currentDate().addDays(4).toString(Qt::ISODate) } });
        const QString piece = m_data->addPiece(m_membership, { { u"title"_s, u"Menuett"_s } }, false);
        QVERIFY(m_data->addToProgramme(event, { piece }) && m_data->addExternal(event, { { u"title"_s, u"Gast"_s } }));
        QCOMPARE(m_data->events().first().toMap().value(u"itemCount"_s).toInt(), 2);
        QVERIFY(m_data->deleteStudent(m_student));
        QCOMPARE(m_data->event(event).value(u"programme"_s).toList().size(), 1);
        QCOMPARE(m_data->events().first().toMap().value(u"itemCount"_s).toInt(), 1);
    }

    void anEventNotYetHereLosesNothing()
    {
        // Its sync was broken off: nothing says whether it is past, so nothing is taken out
        const QString piece = m_data->addPiece(m_membership, { { u"title"_s, u"Menuett"_s } }, false);
        const QString item = m_store->create(u"event_item"_s, { { u"event_id"_s, u"not-here-yet"_s }, { u"piece_id"_s, piece } });
        QVERIFY(m_data->deleteStudent(m_student));
        QCOMPARE(m_store->get(u"event_item"_s, item).value(u"deleted"_s).toInt(), 0);
    }

    void whatWasShownIsWrittenIn()
    {
        // The copies of a group's piece differ: the programme keeps what it showed, so archiving it
        // again adds no entry. Two devices that delete the same student write it in once. And taking
        // out the other player's copy later does not take the entry along
        const auto now = qScopeGuard([] { Clock::pretend({}); });
        Clock::pretend(QDate(2026, 12, 29), QTime(12, 0));
        const QString lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        for (const QString &s : { m_student, ben })
            QVERIFY(!m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, s }, { u"start_date"_s, u"2025-09-01"_s } }).isEmpty());
        const QString bens = m_store->select(u"membership"_s, u"student_id = ?"_s, { ben }).value(0).value(u"id"_s).toString();
        const QString piece = m_data->addPiece(bens, { { u"title"_s, u"Duo"_s }, { u"duration"_s, 3 } }, true);
        QVERIFY(m_data->updatePiece(piece, { { u"title"_s, u"Duo, 2. Satz"_s }, { u"duration"_s, 5 } }, false));
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Sommervorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        QVERIFY(m_data->addToProgramme(event, { piece }));
        const QString archived = m_docs->archiveEvent(event);
        const QVariantList before = m_data->event(event).value(u"programme"_s).toList();
        QCOMPARE(before.size(), 1);

        // An older Qupil, offline since then, takes Ben's piece out of his repertoire: its items go along, by
        // their ids. What it deleted is deleted, the entry too (OP-119, user's decision of 31.12.2026)
        Database offline;
        QVERIFY(offline.open(m_dir.filePath(u"offline.db"_s)));
        Store older(&offline);
        QVERIFY(older.applyRemote(m_store->changesSince({})) > 0);
        for (const QVariantMap &i : older.select(u"event_item"_s, u"deleted = 0 AND piece_id = ?"_s, { piece }))
            QVERIFY(older.remove(u"event_item"_s, i.value(u"id"_s).toString()));
        QVERIFY(older.remove(u"piece"_s, piece));
        // Another device deletes her as well, from the same state
        Database other;
        QVERIFY(other.open(m_dir.filePath(u"second.db"_s)));
        Store theirs(&other);
        QVERIFY(theirs.applyRemote(m_store->changesSince({})) > 0);
        {
            delete std::exchange(m_docs, nullptr);
            delete std::exchange(m_data, nullptr);
            DataService data(&theirs, nullptr);
            QVERIFY(data.deleteStudent(m_student));
        }
        m_data = new DataService(m_store, nullptr);
        m_docs = new DocumentService(m_data, nullptr);
        QVERIFY(m_data->deleteStudent(m_student));
        QVERIFY(m_store->applyRemote(theirs.changesSince({})) >= 0);   // the same entry, nothing new
        const QVariantList after = m_data->event(event).value(u"programme"_s).toList();
        QCOMPARE(after.size(), 1);
        for (const QString &key : { u"title"_s, u"duration"_s, u"performers"_s })
            QCOMPARE(after.first().toMap().value(key), before.first().toMap().value(key));
        QCOMPARE(m_store->select(u"external_piece"_s).size(), 1);
        QCOMPARE(m_docs->archiveEvent(event), archived);
        // What was played is the same everywhere: in Ben's archive and in the performance that is
        // noted for him (review round 3 of PR #33)
        QVERIFY2(!m_docs->studentArchiveHtml(ben).contains(QRegularExpression(u">\\s*Duo\\s*<"_s)), qPrintable(m_docs->studentArchiveHtml(ben)));
        QVERIFY(m_data->setEventState(event, 1, true, false));
        const QList<QVariantMap> played = m_store->select(u"activity"_s, u"student_id = ?"_s, { ben });
        QCOMPARE(played.size(), 1);
        QVERIFY2(played.first().value(u"description"_s).toString().endsWith(u"Duo, 2. Satz"_s), qPrintable(played.first().value(u"description"_s).toString()));
        // She is back and hers is taken out while Ben has his: the entry does not name his from then on
        const QString named = m_store->select(u"event_item"_s, u"deleted = 0 AND event_id = ?"_s, { event }).value(0).value(u"piece_id"_s).toString();
        QVERIFY(m_store->update(u"piece"_s, named, { { u"deleted"_s, 0 } }) && m_data->deletePiece(named, false));
        // As an older Qupil takes Ben's piece out: with every item that names it (review round 1 of PR #33)
        for (const QVariantMap &i : m_store->select(u"event_item"_s, u"deleted = 0 AND piece_id = ?"_s, { piece }))
            QVERIFY(m_store->remove(u"event_item"_s, i.value(u"id"_s).toString()));
        QVERIFY(m_data->deletePiece(piece, false));
        QCOMPARE(m_data->event(event).value(u"programme"_s).toList().size(), 1);
        QCOMPARE(m_data->event(event).value(u"programme"_s).toList().first().toMap().value(u"performers"_s), before.first().toMap().value(u"performers"_s));
        QCOMPARE(m_data->event(event).value(u"externalCount"_s).toInt(), 0);
        // She is back with her piece, and it is taken out: what was played was played
        const QString hers = m_store->select(u"event_item"_s, u"deleted = 0 AND event_id = ?"_s, { event }).value(0).value(u"piece_id"_s).toString();
        QVERIFY(!hers.isEmpty() && hers != piece && m_store->update(u"piece"_s, hers, { { u"deleted"_s, 0 } }));
        QVERIFY(m_data->deletePiece(hers, false));
        QCOMPARE(m_data->event(event).value(u"programme"_s).toList().size(), 1);
        QVERIFY(m_store->applyRemote(older.changesSince({})) >= 0 && older.applyRemote(m_store->changesSince({})) > 0);
        QVERIFY(m_data->event(event).value(u"programme"_s).toList().isEmpty());
        QFile::remove(m_dir.filePath(u"offline.db"_s));
        QFile::remove(m_dir.filePath(u"second.db"_s));
    }

    void aProgrammeAnOlderQupilLeftBehind()
    {
        const QString past = m_store->create(u"event"_s, { { u"title"_s, u"Sommervorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        const QString later = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, QDate::currentDate().addDays(3).toString(Qt::ISODate) } });
        const QString piece = m_data->addPiece(m_membership, { { u"title"_s, u"Menuett"_s } }, false);
        QVERIFY(m_data->addToProgramme(past, { piece }) && m_data->addToProgramme(later, { piece }));
        QVERIFY(m_store->remove(u"piece"_s, piece) && m_store->remove(u"membership"_s, m_membership) && m_store->remove(u"student"_s, m_student));
        const auto now = qScopeGuard([] { Clock::pretend({}); });
        Clock::pretend(QDate::currentDate().addDays(10), QTime(12, 0));
        const QVariantList programme = m_data->event(past).value(u"programme"_s).toList();
        QCOMPARE(programme.size(), 1);
        QVERIFY(programme.first().toMap().value(u"performers"_s).toString().contains(u"Lena"_s));
        QVERIFY(m_data->event(later).value(u"programme"_s).toList().isEmpty());
    }

    void aPieceOutsideAnyGroupKeepsItsName()
    {
        // From Qupil 1 or an import: no group key, nothing to look for copies by
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        const QString piece = m_store->create(u"piece"_s, { { u"membership_id"_s, m_membership }, { u"title"_s, u"Menuett"_s } });
        QVERIFY(m_data->addToProgramme(event, { piece }) && m_data->deleteEvent(event));
        QVERIFY(m_docs->archiveAndDeleteStudent(m_student).isEmpty());
        QVERIFY(m_store->update(u"event"_s, event, { { u"deleted"_s, 0 } }));   // as after a sync
        const QVariantMap row = m_data->event(event).value(u"programme"_s).toList().value(0).toMap();
        QCOMPARE(row.value(u"title"_s).toString(), u"Menuett"_s);
        QVERIFY(row.value(u"performers"_s).toString().contains(u"Lena"_s));
    }

    void aPastProgrammeNamesWhoPlayed()
    {
        // Ada's own copy of the group's piece was taken out long before she was deleted: she did not
        // play it. And an event that is finished is past, also without a date or on the same day
        const auto now = qScopeGuard([] { Clock::pretend({}); });
        const QDate today = QDate::currentDate();   // the times of the deletions are real ones
        const QString lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } });
        const auto join = [&](const QString &name) {
            const QString s = m_store->create(u"student"_s, { { u"forename"_s, name }, { u"surname"_s, u"Beispiel"_s } });
            return std::pair { s, m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, s }, { u"start_date"_s, u"2025-09-01"_s } }) };
        };
        const auto [ada, adas] = join(u"Ada"_s);
        const auto [ben, bens] = join(u"Ben"_s);
        const QString piece = m_data->addPiece(bens, { { u"title"_s, u"Kanon"_s } }, true);
        const QString key = m_store->get(u"piece"_s, piece).value(u"group_key"_s).toString();
        const QString copy = m_store->select(u"piece"_s, u"membership_id = ? AND group_key = ?"_s, { adas, key }).value(0).value(u"id"_s).toString();
        QVERIFY(!copy.isEmpty());
        const QString past = m_store->create(u"event"_s, { { u"title"_s, u"Sommervorspiel"_s }, { u"date"_s, today.addDays(1).toString(Qt::ISODate) } });
        const QString own = m_data->addPiece(adas, { { u"title"_s, u"Menuett"_s } }, false);
        const QString undated = m_store->create(u"event"_s, { { u"title"_s, u"Hauskonzert"_s }, { u"state"_s, 1 } });
        QVERIFY(m_data->addToProgramme(past, { piece }) && m_data->addToProgramme(undated, { own }));
        QVERIFY(m_data->deletePiece(copy, false));
        QTest::qWait(5);
        Clock::pretend(today.addDays(30), QTime(12, 0));
        QVERIFY(m_store->update(u"student"_s, ada, { { u"phone"_s, u"1"_s } }));
        m_db->clock().observe(HybridClock::make(QDateTime::currentMSecsSinceEpoch() + qint64(30) * 24 * 3600 * 1000, 0));   // a month later
        QVERIFY(m_data->deleteStudent(ada));
        const QString performers = m_data->event(past).value(u"programme"_s).toList().value(0).toMap().value(u"performers"_s).toString();
        QVERIFY2(performers.contains(u"Ben"_s) && !performers.contains(u"Ada"_s), qPrintable(performers));
        const QVariantMap played = m_data->event(undated).value(u"programme"_s).toList().value(0).toMap();
        QCOMPARE(played.value(u"title"_s).toString(), u"Menuett"_s);
        QVERIFY(played.value(u"performers"_s).toString().contains(u"Ada"_s));
        Q_UNUSED(ben)
    }

    void anEventIsNotArchivedWithAFailedRead()
    {
        // The same for an event: "Archivieren und löschen" goes by the answer (review round 14)
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Wintervorspiel"_s }, { u"date"_s, u"2026-12-11"_s } });
        QSqlQuery q(m_db->connection());
        QVERIFY(q.exec(u"ALTER TABLE event_item RENAME TO event_item_unreadable"_s));
        const QString refused = m_docs->archiveEvent(event);
        QVERIFY(q.exec(u"ALTER TABLE event_item_unreadable RENAME TO event_item"_s));
        QCOMPARE(refused, QString());
        QVERIFY(m_store->select(u"event_archive"_s, u"deleted = 0"_s).isEmpty());
        QVERIFY(!m_docs->archiveEvent(event).isEmpty());
    }

    void legacyUpkeepNeedsCheckedBackup()
    {
        // S2: entries of Qupil 1.x are changed in place only after a checked safety backup;
        // without one they stay as they are and are still shown (converted only for showing)
        const QString legacy = u"<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.0//EN\"><html><body>"
                               u"<p>Archiv Ben Beispiel</p><p>Etüde Nr. 3</p></body></html>"_s;
        const QString id = m_store->create(u"student_archive"_s, { { u"forename"_s, u"Ben"_s }, { u"surname"_s, u"Beispiel"_s },
                                                                    { u"content"_s, legacy }, { u"archived_on"_s, u"2019-07-01"_s } });
        QVERIFY(!id.isEmpty());
        int asked = 0;
        m_docs->setRewriteGuard([&asked] { ++asked; return false; });
        m_docs->convertLegacyArchives();
        QVERIFY(m_docs->archiveHtml(u"student_archive"_s, id).contains(u"Etüde Nr. 3"_s));   // still shown
        QTest::qWait(400);
        QCOMPARE(m_store->get(u"student_archive"_s, id).value(u"content"_s).toString(), legacy);   // unchanged
        QCOMPARE(asked, 1);   // asked once in this run, not again for every entry shown

        // The next start, with a checked backup: the entry gets the compact layout
        delete m_docs;   // one instance only
        m_docs = new DocumentService(m_data, nullptr);
        bool backedUp = false;
        m_docs->setRewriteGuard([&backedUp] { backedUp = true; return true; });
        m_docs->convertLegacyArchives();
        QTRY_VERIFY_WITH_TIMEOUT(m_store->get(u"student_archive"_s, id).value(u"content"_s).toString() != legacy, 10000);
        QVERIFY(backedUp);
        QVERIFY(!ArchiveFormat::isLegacy(TextPack::unpack(m_store->get(u"student_archive"_s, id).value(u"content"_s).toString())));
        m_docs->setRewriteGuard({});
    }

    void rewriteAnswerHoldsOnlyForItsData()
    {
        // A checked backup counts for the data it was made of: after a restore, an import or
        // leaving the test mode (other data), the next change in place asks again (S2)
        const auto legacyEntry = [this](const QString &name) {
            return m_store->create(u"student_archive"_s, { { u"forename"_s, name }, { u"surname"_s, u"Beispiel"_s },
                                                           { u"content"_s, u"<!DOCTYPE HTML><html><body><p>"_s + name + u"</p></body></html>"_s },
                                                           { u"archived_on"_s, u"2019-07-01"_s } });
        };
        const QString first = legacyEntry(u"Ida"_s);
        QString data = u"sample data|test"_s;
        bool backupWorks = true;
        int asked = 0;
        m_docs->setRewriteGuard([&] { ++asked; return backupWorks; }, [&data] { return data; });
        m_docs->convertLegacyArchives();
        QTRY_VERIFY_WITH_TIMEOUT(!ArchiveFormat::isLegacy(TextPack::unpack(m_store->get(u"student_archive"_s, first).value(u"content"_s).toString())), 10000);
        QCOMPARE(asked, 1);

        // Other data now, and its backup fails: nothing is changed
        const QString second = legacyEntry(u"Ole"_s);
        const QString stored = m_store->get(u"student_archive"_s, second).value(u"content"_s).toString();
        data = u"real data"_s;
        backupWorks = false;
        m_docs->convertLegacyArchives();
        QTest::qWait(400);
        QCOMPARE(asked, 2);
        QCOMPARE(m_store->get(u"student_archive"_s, second).value(u"content"_s).toString(), stored);
        m_docs->setRewriteGuard({});
    }

    void lateEntryNeedsItsOwnBackup()
    {
        // An entry that came after the backup (a sync, an import into the same data) is not in
        // it: it is changed only after a new checked backup, and not at all when that fails
        const auto legacyEntry = [this](const QString &name) {
            return m_store->create(u"student_archive"_s, { { u"forename"_s, name }, { u"surname"_s, u"Beispiel"_s },
                                                           { u"content"_s, u"<!DOCTYPE HTML><html><body><p>"_s + name + u"</p></body></html>"_s },
                                                           { u"archived_on"_s, u"2019-07-01"_s } });
        };
        const auto isLegacyNow = [this](const QString &id) {
            return ArchiveFormat::isLegacy(TextPack::unpack(m_store->get(u"student_archive"_s, id).value(u"content"_s).toString()));
        };
        const QString first = legacyEntry(u"Ida"_s);
        bool backupWorks = true;
        int asked = 0;
        m_docs->setRewriteGuard([&] { ++asked; return backupWorks; }, [] { return u"same data"_s; });
        m_docs->convertLegacyArchives();
        QTRY_VERIFY_WITH_TIMEOUT(!isLegacyNow(first), 10000);
        QCOMPARE(asked, 1);

        // Later, into the same data: a new backup first
        const QString second = legacyEntry(u"Ole"_s);
        m_docs->convertLegacyArchives();
        QTRY_VERIFY_WITH_TIMEOUT(!isLegacyNow(second), 10000);
        QCOMPARE(asked, 2);

        // Once more, and this time the backup fails: stays as it is
        const QString third = legacyEntry(u"Pia"_s);
        backupWorks = false;
        m_docs->convertLegacyArchives();
        QTest::qWait(400);
        QVERIFY(isLegacyNow(third));
        QCOMPARE(asked, 3);
        m_docs->setRewriteGuard({});
    }

    void deletedEntryIsReplacedWithoutCopy()
    {
        // An entry the teacher deleted before is not brought back as a copy; archiving again
        // makes a new one
        const QString one = m_docs->archiveStudent(m_student);
        QVERIFY(m_store->remove(u"student_archive"_s, one));
        const QString two = m_docs->archiveStudent(m_student);
        QVERIFY(!two.isEmpty() && two != one);
        QCOMPARE(entriesOf(u"Lena"_s).size(), 1);
    }

    void archiveIsComplete()
    {
        // D-29: tasks with hints and answers, recitals, lent music, reminders; open plans and
        // the student's questions in the internal part, which the PDF leaves out (D-34, E8)
        QVERIFY(!m_store->create(u"task"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-11-10"_s },
                                              { u"since"_s, u"2026-11-03"_s }, { u"title"_s, u"Bourrée Takt 17–24"_s },
                                              { u"hints"_s, u"Metronom 60"_s }, { u"kind"_s, 0 },
                                              { u"feedback"_s, u"{\"practiced\":3,\"works\":2}"_s } }).isEmpty());
        const QString piece = m_store->create(u"piece"_s, { { u"membership_id"_s, m_membership }, { u"title"_s, u"Menuett G-Dur"_s },
                                                            { u"composer"_s, u"Petzold"_s }, { u"start_date"_s, u"2026-09-01"_s } });
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Wintervorspiel"_s }, { u"date"_s, u"2026-12-11"_s } });
        QVERIFY(!m_store->create(u"event_item"_s, { { u"event_id"_s, event }, { u"piece_id"_s, piece } }).isEmpty());
        QVERIFY(!m_store->create(u"library_item"_s, { { u"title"_s, u"Suzuki Band 2"_s }, { u"lent_to"_s, m_student },
                                                      { u"lent_since"_s, u"2026-10-01"_s } }).isEmpty());
        QVERIFY(!m_store->create(u"reminder"_s, { { u"text"_s, u"Anmeldung Wettbewerb"_s }, { u"mode"_s, 2 },
                                                  { u"student_id"_s, m_student } }).isEmpty());
        QVERIFY(!m_store->create(u"plan"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-12-22"_s },
                                              { u"content"_s, u"Vibrato vorbereiten"_s } }).isEmpty());
        QVERIFY(!m_store->create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"created"_s, u"2026-11-01"_s }, { u"ended"_s, u"2026-12-01"_s },
                                                  { u"questions"_s, u"[{\"id\":\"q1\",\"text\":\"Welcher Fingersatz?\",\"at\":1763600000000,\"read\":true}]"_s } }).isEmpty());
        // Coupled a second time: the same question stands there too, not read there
        QVERIFY(!m_store->create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"created"_s, u"2026-11-02"_s }, { u"ended"_s, u"2026-12-01"_s },
                                                  { u"questions"_s, u"[{\"id\":\"q1\",\"text\":\"Welcher Fingersatz?\",\"at\":1763600000000}]"_s } }).isEmpty());

        const QString html = m_docs->archiveHtml(u"student_archive"_s, m_docs->archiveStudent(m_student));
        const QString practiced = qtTrId("task.feedback.practiced").arg(qtTrId("task.practiced.3")).toHtmlEscaped();
        const QString works = qtTrId("task.feedback.works").arg(qtTrId("task.works.2")).toHtmlEscaped();
        for (const QString &part : { u"Bourrée Takt 17–24"_s, u"Metronom 60"_s, practiced, works,
                                     u"Wintervorspiel"_s, u"Menuett G-Dur"_s, u"Suzuki Band 2"_s, u"Anmeldung Wettbewerb"_s,
                                     u"Vibrato vorbereiten"_s, u"Welcher Fingersatz?"_s, u"Tonleiter D-Dur"_s })
            QVERIFY2(html.contains(part), qPrintable(part));
        // The question of both couplings once, and read
        QCOMPARE(html.count(u"Welcher Fingersatz?"_s), 1);
        QVERIFY(html.section(u"Welcher Fingersatz?"_s, 1).section(u"</tr>"_s, 0, 0).contains(qtTrId("common.yes").toHtmlEscaped()));

        const QString pdf = ArchiveFormat::standardVersion(html);
        for (const QString &kept : { u"Bourrée Takt 17–24"_s, practiced, u"Wintervorspiel"_s, u"Tonleiter D-Dur"_s,
                                     u"Suzuki Band 2"_s })
            QVERIFY2(pdf.contains(kept), qPrintable(kept));
        for (const QString &internal : { u"Vibrato vorbereiten"_s, u"Welcher Fingersatz?"_s })
            QVERIFY2(!pdf.contains(internal), qPrintable(internal));
    }

    void legacyThenQupil2ThenArchive()
    {
        // Test path B (datenbewahrung §6): data taken over from Qupil 1.4.1, used further in
        // Qupil 2 (a task with an answer, a plan, questions, a new note), then every student
        // archived and deleted. Each archive holds what belongs to its student and nothing of
        // the others; the old 1.x archive entry stays as it was.
        delete m_docs; delete m_data; delete m_store; delete m_db;
        m_docs = nullptr; m_data = nullptr; m_store = nullptr;
        const QString legacy = m_dir.filePath(u"legacy/qupil.db"_s);
        QDir().mkpath(m_dir.filePath(u"legacy"_s));
        QCOMPARE(LegacyFixture::create(legacy), QString());
        QFile::remove(m_dir.filePath(u"b.db"_s));
        m_db = new Database;
        QVERIFY(m_db->open(m_dir.filePath(u"b.db"_s)));
        m_store = new Store(m_db);
        LegacyImporter importer;
        const LegacyImporter::Result r = importer.run(legacy, m_store, QString());
        QVERIFY2(r.ok, qPrintable(r.error));
        m_data = new DataService(m_store, nullptr);
        m_docs = new DocumentService(m_data, nullptr);

        const QString lena = m_store->select(u"student"_s, u"forename = 'Lena'"_s).first().value(u"id"_s).toString();
        const QString jonas = m_store->select(u"student"_s, u"forename = 'Jonas'"_s).first().value(u"id"_s).toString();
        const QString lenaLesson = m_store->select(u"membership"_s, u"student_id = ? AND end_date = ''"_s, { lena }).first().value(u"id"_s).toString();
        QVERIFY(!m_store->create(u"task"_s, { { u"membership_id"_s, lenaLesson }, { u"date"_s, u"2026-12-01"_s },
                                              { u"title"_s, u"Vibrato auf der D-Saite"_s }, { u"feedback"_s, u"{\"practiced\":2}"_s } }).isEmpty());
        QVERIFY(!m_store->create(u"plan"_s, { { u"membership_id"_s, lenaLesson }, { u"date"_s, u"2026-12-22"_s },
                                              { u"content"_s, u"Weihnachtslied begleiten"_s } }).isEmpty());
        QVERIFY(!m_store->create(u"note"_s, { { u"membership_id"_s, lenaLesson }, { u"date"_s, u"2026-12-08"_s },
                                              { u"content"_s, u"Doppelgriffe langsam"_s } }).isEmpty());
        QVERIFY(!m_store->create(u"coupling"_s, { { u"student_id"_s, lena }, { u"created"_s, u"2026-11-01"_s }, { u"ended"_s, u"2026-12-10"_s },
                                                  { u"questions"_s, u"[{\"id\":\"q\",\"text\":\"Wie lange üben?\",\"at\":1765000000000}]"_s } }).isEmpty());
        const QVariantMap oldEntry = m_store->select(u"student_archive"_s).first();

        QMap<QString, QString> archives;
        QString lenasEntry;
        for (const QVariantMap &st : m_store->select(u"student"_s, u"deleted = 0"_s)) {
            const QString id = st.value(u"id"_s).toString();
            const QString entry = m_docs->archiveStudent(id);
            QVERIFY(!entry.isEmpty());
            if (id == lena)
                lenasEntry = entry;
            archives.insert(st.value(u"forename"_s).toString(), m_docs->archiveHtml(u"student_archive"_s, entry));
            QVERIFY(m_data->deleteStudent(id));
        }
        QCOMPARE(archives.size(), 4);
        // Lena: 1.x notes and piece, loan, the Qupil 2 additions; internal part not in the PDF
        const QString l = archives.value(u"Lena"_s);
        for (const QString &part : { u"G-Dur-Tonleiter"_s, u"Neue Etüde"_s, u"Bourrée"_s, u"Doppelgriffe langsam"_s,
                                     u"Vibrato auf der D-Saite"_s, u"Weihnachtslied begleiten"_s, u"Wie lange üben?"_s, u"Leihgeige Nr. 7"_s })
            QVERIFY2(l.contains(part), qPrintable(part));
        QVERIFY(!ArchiveFormat::standardVersion(l).contains(u"Weihnachtslied begleiten"_s));
        QVERIFY(!ArchiveFormat::standardVersion(l).contains(u"Wie lange üben?"_s));
        // Jonas: the group note, nothing of Lena
        const QString j = archives.value(u"Jonas"_s);
        QVERIFY(j.contains(u"Bogenwechsel an der Spitze"_s));
        for (const QString &foreign : { u"G-Dur-Tonleiter"_s, u"Vibrato auf der D-Saite"_s, u"Wie lange üben?"_s, u"Lindenweg"_s })
            QVERIFY2(!j.contains(foreign), qPrintable(foreign));
        // Tom: the ended lesson under the name it had then
        QVERIFY(archives.value(u"Tom"_s).contains(u"EU - 30 Min. - TomPro"_s));
        // The 1.x archive entry is untouched, the new ones are there and readable after deleting
        QCOMPARE(m_store->get(u"student_archive"_s, oldEntry.value(u"id"_s).toString()).value(u"content"_s), oldEntry.value(u"content"_s));
        QCOMPARE(m_store->select(u"student_archive"_s, u"deleted = 0"_s).size(), 5);
        QVERIFY(m_docs->archiveHtml(u"student_archive"_s, lenasEntry).contains(u"Vibrato auf der D-Saite"_s));
        Q_UNUSED(jonas)
    }

    void unknownStudentIsNotArchived()
    {
        QVERIFY(m_docs->archiveStudent(u"no-such-student"_s).isEmpty());
        QCOMPARE(m_store->select(u"student_archive"_s, u"deleted = 0"_s).size(), 0);
    }
};

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    // The texts of the archive in German, as the teacher sees them (built next to the test)
    QTranslator german;
    if (german.load(QCoreApplication::applicationDirPath() + u"/qupil_de.qm"_s))
        QCoreApplication::installTranslator(&german);
    TestArchive t;
    return QTest::qExec(&t, argc, argv);
}

#include "tst_archive.moc"
