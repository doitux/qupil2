// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

// Archiving a student (D-29, I-20, S1): an entry counts only when it was stored and reads
// back exactly; archiving again never loses the earlier content. Invented data only.

#include <QGuiApplication>
#include <QTemporaryDir>
#include <QTest>

#include "Clock.h"
#include "DataService.h"
#include "Database.h"
#include "DocumentService.h"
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
        QCOMPARE(id, m_student);
        const QVariantMap entry = m_store->get(u"student_archive"_s, id);
        QCOMPARE(entry.value(u"deleted"_s).toInt(), 0);
        const QString html = TextPack::unpack(entry.value(u"content"_s).toString());
        QVERIFY(html.contains(u"Tonleiter D-Dur"_s));
        QVERIFY(html.contains(u"Lena"_s));
        QCOMPARE(entriesOf(u"Lena"_s).size(), 1);
    }

    void archivingAgainKeepsEarlierContent()
    {
        // First archive, then a new note, then archive again: the new entry has the new
        // note, and the earlier content is still there as an entry of its own
        QCOMPARE(m_docs->archiveStudent(m_student), m_student);
        const QString first = m_store->get(u"student_archive"_s, m_student).value(u"content"_s).toString();
        QVERIFY(!m_store->create(u"note"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-12-01"_s },
                                              { u"content"_s, u"Vorspiel Bourrée vorbereitet"_s } }).isEmpty());
        QCOMPARE(m_docs->archiveStudent(m_student), m_student);

        const QList<QVariantMap> entries = entriesOf(u"Lena"_s);
        QCOMPARE(entries.size(), 2);
        const QVariantMap current = m_store->get(u"student_archive"_s, m_student);
        QVERIFY(TextPack::unpack(current.value(u"content"_s).toString()).contains(u"Vorspiel Bourrée"_s));
        bool earlierKept = false;
        for (const QVariantMap &e : entries)
            if (e.value(u"id"_s).toString() != m_student) {
                QCOMPARE(e.value(u"content"_s).toString(), first);   // byte for byte
                earlierKept = true;
            }
        QVERIFY(earlierKept);
    }

    void sameContentAddsNoCopy()
    {
        // Archiving twice without any change in between: nothing could be lost, no second entry
        QCOMPARE(m_docs->archiveStudent(m_student), m_student);
        QCOMPARE(m_docs->archiveStudent(m_student), m_student);
        QCOMPARE(entriesOf(u"Lena"_s).size(), 1);
    }

    void deletedEntryIsReplacedWithoutCopy()
    {
        // An entry the teacher deleted before is not brought back as a copy; archiving again
        // makes the entry visible with the new content
        QCOMPARE(m_docs->archiveStudent(m_student), m_student);
        QVERIFY(m_store->remove(u"student_archive"_s, m_student));
        QCOMPARE(m_docs->archiveStudent(m_student), m_student);
        QCOMPARE(entriesOf(u"Lena"_s).size(), 1);
        QCOMPARE(m_store->get(u"student_archive"_s, m_student).value(u"deleted"_s).toInt(), 0);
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
    TestArchive t;
    return QTest::qExec(&t, argc, argv);
}

#include "tst_archive.moc"
