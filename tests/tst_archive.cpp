// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Separated standard/internal student archives on the protected V9 test copy,
// the unchanged V8 path and the read-only old archive path. Invented data only.

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTest>
#include <QTranslator>

#include "DataService.h"
#include "Database.h"
#include "DocumentService.h"
#include "Store.h"
#include "StudentArchiveConsistency.h"
#include "TextPack.h"

using namespace Qupil;
using namespace Qt::StringLiterals;

namespace Qupil {
class DatabaseTestAccess
{
public:
    static bool openV9(Database &db, const QString &path, bool approved, QString *error)
    {
        return db.openInternal(path, 9, approved, error);
    }
};
} // namespace Qupil

class TestArchive : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    Database *m_db = nullptr;
    Store *m_store = nullptr;
    DataService *m_data = nullptr;
    DocumentService *m_docs = nullptr;
    QTranslator m_translator;

    static bool hasColumn(Database &db, const QString &table, const QString &column)
    {
        QSqlQuery q(db.connection());
        if (!q.exec(u"PRAGMA table_info(%1)"_s.arg(table)))
            return false;
        while (q.next())
            if (q.value(1).toString() == column)
                return true;
        return false;
    }

    QString makeStudent(const QString &suffix, bool full)
    {
        QVariantMap fields {
            { u"forename"_s, u"Lena"_s },
            { u"surname"_s, u"Muster"_s },
            { u"instrument"_s, u"Violine"_s },
            { u"first_lesson"_s, u"2016-09-01"_s },
        };
        if (full) {
            fields.insert(u"address"_s, u"ADDRESS_MARKER"_s);
            fields.insert(u"email"_s, u"EMAIL_MARKER"_s);
            fields.insert(u"phone"_s, u"PHONE_MARKER"_s);
            fields.insert(u"notes"_s, u"STUDENT_NOTE_MARKER"_s);
            fields.insert(u"mother_note"_s, u"MOTHER_NOTE_MARKER"_s);
            fields.insert(u"rental"_s, 1);
            fields.insert(u"rental_desc"_s, u"RENTAL_MARKER"_s);
            fields.insert(u"rental_since"_s, u"2020-01-01"_s);
        }
        QVariantMap withSuffix = fields;
        withSuffix.insert(u"surname"_s, u"Muster "_s + suffix);
        return m_store->create(u"student"_s, withSuffix);
    }

    QString makeMembership(const QString &student)
    {
        const QString lesson = m_store->create(u"lesson"_s, {
            { u"name"_s, u"Streicherensemble"_s }, { u"kind"_s, 2 }, { u"weekday"_s, 2 },
            { u"start_time"_s, u"15:00"_s }, { u"end_time"_s, u"15:45"_s },
        });
        return m_store->create(u"membership"_s, {
            { u"lesson_id"_s, lesson }, { u"student_id"_s, student }, { u"start_date"_s, u"2016-09-01"_s },
        });
    }

    QString addNote(const QString &membership, const QString &date, const QString &marker)
    {
        return m_store->create(u"note"_s, {
            { u"membership_id"_s, membership }, { u"date"_s, date }, { u"content"_s, u"<p>"_s + marker + u"</p>"_s },
        });
    }

    QString addPiece(const QString &membership, const QString &marker)
    {
        return m_store->create(u"piece"_s, {
            { u"membership_id"_s, membership }, { u"composer"_s, u"Komponist"_s }, { u"title"_s, marker },
            { u"genre"_s, u"Etüde"_s }, { u"start_date"_s, u"2020-01-01"_s }, { u"state"_s, 2 },
        });
    }

    QString addTask(const QString &membership, const QString &marker)
    {
        return m_store->create(u"task"_s, {
            { u"membership_id"_s, membership }, { u"date"_s, u"2026-11-17"_s },
            { u"since"_s, u"2026-11-17"_s }, { u"title"_s, marker }, { u"hints"_s, u"HINT_MARKER"_s },
            { u"kind"_s, 0 }, { u"position"_s, 1 },
            { u"feedback"_s, u"{\"practiced\":3,\"works\":2,\"at\":1234567890}"_s },
        });
    }

    QString addPlan(const QString &membership)
    {
        return m_store->create(u"plan"_s, {
            { u"membership_id"_s, membership }, { u"date"_s, u"2026-11-24"_s },
            { u"content"_s, u"<p>PLAN_MARKER</p>"_s },
        });
    }

    QString addEvent(const QString &piece)
    {
        const QString event = m_store->create(u"event"_s, {
            { u"title"_s, u"EVENT_MARKER"_s }, { u"date"_s, u"2026-06-01"_s }, { u"time"_s, u"16:00"_s },
            { u"location"_s, u"Saal"_s }, { u"state"_s, 1 },
        });
        m_store->create(u"event_item"_s, { { u"event_id"_s, event }, { u"piece_id"_s, piece }, { u"position"_s, 0 } });
        return event;
    }

    QVariantMap archive(const QString &student)
    {
        return m_store->get(u"student_archive"_s, student);
    }

    static QString unpack(const QVariantMap &row, const QString &field)
    {
        return TextPack::unpack(row.value(field).toString());
    }

    int changeCount()
    {
        QSqlQuery q(m_db->connection());
        if (!q.exec(u"SELECT COUNT(*) FROM change_log"_s) || !q.next())
            return -1;
        return q.value(0).toInt();
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_translator.load(u":/i18n/qupil_en.qm"_s));
        QCoreApplication::installTranslator(&m_translator);
    }

    void init()
    {
        const QString path = m_dir.filePath(QString::fromLatin1(QTest::currentTestFunction()) + u".db"_s);
        QFile::remove(path);
        m_db = new Database;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(*m_db, path, true, &error), qPrintable(error));
        m_store = new Store(m_db);
        m_data = new DataService(m_store, nullptr);
        m_docs = new DocumentService(m_data, nullptr);
    }

    void cleanup()
    {
        delete m_docs;
        m_docs = nullptr;
        delete m_data;
        m_data = nullptr;
        delete m_store;
        m_store = nullptr;
        delete m_db;
        m_db = nullptr;
    }

    void tasksOnlyStudentGetsBothArchives()
    {
        const QString student = makeStudent(u"nur Aufgaben"_s, false);
        const QString membership = makeMembership(student);
        addTask(membership, u"TASK_ONLY_MARKER"_s);

        QCOMPARE(m_docs->archiveStudent(student), student);
        const QVariantMap row = archive(student);
        QCOMPARE(row.value(u"format_version"_s).toInt(), DocumentService::StudentArchiveFormatVersion);
        const QString standard = unpack(row, u"content"_s);
        const QString internal = unpack(row, u"internal_content"_s);
        QVERIFY(standard.contains(u"TASK_ONLY_MARKER"_s));
        QVERIFY(internal.contains(u"TASK_ONLY_MARKER"_s));
        QVERIFY(standard.contains(u"Violine"_s));
        QVERIFY(internal.contains(u"Violine"_s));
        QVERIFY(m_docs->archiveHtml(u"student_archive"_s, student).contains(u"TASK_ONLY_MARKER"_s));
    }

    void standardExcludesPrivateContentAndInternalKeepsIt()
    {
        const QString student = makeStudent(u"privat"_s, true);
        const QString membership = makeMembership(student);
        addNote(membership, u"2026-11-03"_s, u"NOTE_MARKER"_s);
        const QString piece = addPiece(membership, u"PIECE_MARKER"_s);
        addTask(membership, u"TASK_MARKER"_s);
        addPlan(membership);
        addEvent(piece);
        m_store->create(u"activity"_s, {
            { u"student_id"_s, student }, { u"continuous"_s, 0 }, { u"description"_s, u"ACTIVITY_MARKER"_s },
            { u"date"_s, u"2026-02-01"_s }, { u"single_kind"_s, 0 },
        });
        m_store->create(u"coupling"_s, {
            { u"student_id"_s, student },
            { u"questions"_s,
              u"[{\"id\":\"q1\",\"text\":\"QUESTION_MARKER\",\"at\":1234567890,\"date\":\"2026-11-10\",\"read\":false}]"_s },
        });
        m_store->create(u"library_item"_s, {
            { u"author"_s, u"LIB_AUTHOR_MARKER"_s }, { u"title"_s, u"LIB_TITLE_MARKER"_s },
            { u"publisher"_s, u"Verlag"_s }, { u"number"_s, 7 }, { u"lent_to"_s, student },
            { u"lent_since"_s, u"2026-10-01"_s },
        });

        QCOMPARE(m_docs->archiveStudent(student), student);
        const QVariantMap row = archive(student);
        const QString standard = unpack(row, u"content"_s);
        const QString internal = unpack(row, u"internal_content"_s);

        for (const QString &marker : { u"NOTE_MARKER"_s, u"PIECE_MARKER"_s, u"TASK_MARKER"_s,
                                       u"ACTIVITY_MARKER"_s, u"EVENT_MARKER"_s, u"Violine"_s })
            QVERIFY2(standard.contains(marker), qPrintable(marker));
        for (const QString &marker : { u"ADDRESS_MARKER"_s, u"EMAIL_MARKER"_s, u"PHONE_MARKER"_s,
                                       u"STUDENT_NOTE_MARKER"_s, u"MOTHER_NOTE_MARKER"_s, u"RENTAL_MARKER"_s,
                                       u"PLAN_MARKER"_s, u"QUESTION_MARKER"_s, u"LIB_TITLE_MARKER"_s,
                                       u"1234567890"_s, u"\"practiced\""_s })
            QVERIFY2(!standard.contains(marker), qPrintable(marker));
        for (const QString &marker : { u"ADDRESS_MARKER"_s, u"EMAIL_MARKER"_s, u"PHONE_MARKER"_s,
                                       u"STUDENT_NOTE_MARKER"_s, u"MOTHER_NOTE_MARKER"_s, u"RENTAL_MARKER"_s,
                                       u"PLAN_MARKER"_s, u"QUESTION_MARKER"_s, u"LIB_TITLE_MARKER"_s,
                                       u"&quot;practiced&quot;"_s, u"1234567890"_s })
            QVERIFY2(internal.contains(marker), qPrintable(marker));

        QVERIFY(m_docs->archiveHtml(u"student_archive"_s, student).contains(u"ADDRESS_MARKER"_s));
    }

    void longHistoryKeepsBothVersionsComplete()
    {
        const QString student = makeStudent(u"lang"_s, false);
        const QString membership = makeMembership(student);
        for (int i = 0; i < 12; ++i)
            addNote(membership, QStringLiteral("2016-%1-01").arg(i % 9 + 1, 2, 10, QLatin1Char('0')),
                    u"LANG_NOTE_"_s + QString::number(i));
        for (int i = 0; i < 5; ++i)
            addPiece(membership, u"LANG_PIECE_"_s + QString::number(i));
        for (int i = 0; i < 4; ++i)
            m_store->create(u"activity"_s, {
                { u"student_id"_s, student }, { u"continuous"_s, 0 },
                { u"description"_s, u"LANG_ACTIVITY_"_s + QString::number(i) }, { u"date"_s, u"2020-01-01"_s },
                { u"single_kind"_s, 0 },
            });

        QCOMPARE(m_docs->archiveStudent(student), student);
        const QVariantMap row = archive(student);
        const QString standard = unpack(row, u"content"_s);
        const QString internal = unpack(row, u"internal_content"_s);
        for (int i = 0; i < 12; ++i)
            QVERIFY(standard.contains(u"LANG_NOTE_"_s + QString::number(i)));
        for (int i = 0; i < 5; ++i)
            QVERIFY(internal.contains(u"LANG_PIECE_"_s + QString::number(i)));
        for (int i = 0; i < 4; ++i)
            QVERIFY(internal.contains(u"LANG_ACTIVITY_"_s + QString::number(i)));
        QVERIFY(internal.size() >= standard.size());
    }

    void writeFailureRollsBackBothVersions()
    {
        const QString student = makeStudent(u"fehler"_s, true);
        const QString membership = makeMembership(student);
        addNote(membership, u"2026-11-03"_s, u"FAIL_OLD_NOTE"_s);
        QCOMPARE(m_docs->archiveStudent(student), student);
        const QVariantMap before = archive(student);
        addNote(membership, u"2026-11-10"_s, u"FAIL_NEW_NOTE"_s);
        const int changesBefore = changeCount();
        QVERIFY(changesBefore > 0);

        QSqlQuery trigger(m_db->connection());
        QVERIFY(trigger.exec(u"CREATE TRIGGER fail_archive_update BEFORE UPDATE OF internal_content "
                             u"ON student_archive WHEN NEW.internal_content <> '' BEGIN "
                             u"SELECT RAISE(ABORT, 'synthetic archive failure'); END"_s));

        QVERIFY(m_docs->archiveStudent(student).isEmpty());
        QCOMPARE(archive(student).value(u"content"_s).toString(), before.value(u"content"_s).toString());
        QCOMPARE(archive(student).value(u"internal_content"_s).toString(),
                 before.value(u"internal_content"_s).toString());
        QCOMPARE(archive(student).value(u"format_version"_s).toInt(),
                 before.value(u"format_version"_s).toInt());
        QCOMPARE(changeCount(), changesBefore);

        // A new archive must not leave a partially created row either.
        const QString fresh = makeStudent(u"fehler neu"_s, false);
        makeMembership(fresh);
        QVERIFY(m_docs->archiveStudent(fresh).isEmpty());
        QVERIFY(archive(fresh).isEmpty());
    }

    void unsupportedArchiveFormatsAreNotShown()
    {
        const QString student = makeStudent(u"FORMAT"_s, false);
        QVERIFY(!student.isEmpty());
        const auto addArchive = [&](qlonglong format, const QString &marker) {
            return m_store->create(u"student_archive"_s, {
                { u"id"_s, student + u'-' + QString::number(format) },
                { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s },
                { u"content"_s, TextPack::pack(u"<p>"_s + marker + u"</p>"_s) },
                { u"format_version"_s, format },
            });
        };
        const QString legacy = addArchive(0, u"FORMAT_ZERO_MARKER"_s);
        const QString one = addArchive(1, u"FORMAT_ONE_MARKER"_s);
        const QString negative = addArchive(-1, u"FORMAT_NEGATIVE_MARKER"_s);
        const QString huge = addArchive(999999999999LL, u"FORMAT_HUGE_MARKER"_s);
        QVERIFY(!legacy.isEmpty());
        QVERIFY(!one.isEmpty());
        QVERIFY(!negative.isEmpty());
        QVERIFY(!huge.isEmpty());

        // 0 is the only legacy format and stays readable.
        QVERIFY(m_docs->archiveHtml(u"student_archive"_s, legacy).contains(u"FORMAT_ZERO_MARKER"_s));
        // 1 and negative values are not legacy and must not be shown or exported.
        QVERIFY(m_docs->archiveHtml(u"student_archive"_s, one).isEmpty());
        QVERIFY(m_docs->archiveEntry(u"student_archive"_s, one).isEmpty());
        QVERIFY(m_docs->archiveHtml(u"student_archive"_s, negative).isEmpty());
        QVERIFY(m_docs->archiveEntry(u"student_archive"_s, negative).isEmpty());
        QVERIFY(m_docs->archiveHtml(u"student_archive"_s, huge).isEmpty());
        QVERIFY(m_docs->archiveEntry(u"student_archive"_s, huge).isEmpty());
    }

    void mixedArchivePairIsNotShownOrExported()
    {
        const QString student = makeStudent(u"PAIR"_s, true);
        QVERIFY(!student.isEmpty());
        QCOMPARE(m_docs->archiveStudent(student), student);
        QVariantMap row = archive(student);
        QCOMPARE(Qupil::StudentArchiveConsistency::check(row).status,
                 Qupil::StudentArchiveConsistency::Status::Complete);
        QVERIFY(QFileInfo(m_docs->archiveEntry(u"student_archive"_s, student).toLocalFile()).size() > 0);
        QVERIFY(!m_docs->archiveHtml(u"student_archive"_s, student).isEmpty());

        // A late/partly synced internal version no longer matches its hash.
        QSqlQuery corrupt(m_db->connection());
        corrupt.prepare(u"UPDATE student_archive SET internal_content = ? WHERE id = ?"_s);
        corrupt.addBindValue(TextPack::pack(u"<p>LATE_INTERNAL_MARKER</p>"_s));
        corrupt.addBindValue(student);
        QVERIFY(corrupt.exec());
        row = archive(student);
        QCOMPARE(Qupil::StudentArchiveConsistency::check(row).status,
                 Qupil::StudentArchiveConsistency::Status::Inconsistent);
        QVERIFY(m_docs->archiveHtml(u"student_archive"_s, student).isEmpty());
        QVERIFY(m_docs->archiveEntry(u"student_archive"_s, student).isEmpty());

        // A deliberate new archive repairs the pair and increments its revision.
        const int revision = row.value(u"archive_revision"_s).toInt();
        QCOMPARE(m_docs->archiveStudent(student), student);
        row = archive(student);
        QCOMPARE(Qupil::StudentArchiveConsistency::check(row).status,
                 Qupil::StudentArchiveConsistency::Status::Complete);
        QCOMPARE(row.value(u"archive_revision"_s).toInt(), revision + 1);
        QVERIFY(!m_docs->archiveHtml(u"student_archive"_s, student).isEmpty());
        QVERIFY(!m_docs->archiveEntry(u"student_archive"_s, student).isEmpty());
    }

    void v8AndOldArchivesRemainCompatible()
    {
        // Old V9 archive: readable, not silently overwritten by a new archive.
        const QString oldStudent = makeStudent(u"alt"_s, false);
        const QString oldContent = TextPack::pack(u"<html><body><p>ALT_MARKER</p></body></html>"_s);
        m_store->create(u"student_archive"_s, {
            { u"id"_s, oldStudent }, { u"surname"_s, u"Alt"_s }, { u"content"_s, oldContent },
            { u"internal_content"_s, QString() }, { u"format_version"_s, 0 },
        });
        QVERIFY(m_docs->archiveHtml(u"student_archive"_s, oldStudent).contains(u"ALT_MARKER"_s));
        QVERIFY(m_docs->archiveStudent(oldStudent).isEmpty());
        QCOMPARE(archive(oldStudent).value(u"content"_s).toString(), oldContent);

        // Productive V8 keeps the old single archive path.
        delete m_docs;
        m_docs = nullptr;
        Database v8;
        QVERIFY(v8.open(m_dir.filePath(u"v8.db"_s)));
        Store v8Store(&v8);
        DataService v8Data(&v8Store, nullptr);
        DocumentService v8Docs(&v8Data, nullptr);
        const QString v8Student = v8Store.create(u"student"_s, {
            { u"forename"_s, u"V8"_s }, { u"surname"_s, u"Test"_s },
        });
        const QString v8Membership = v8Store.create(u"membership"_s, {
            { u"lesson_id"_s, v8Store.create(u"lesson"_s, { { u"name"_s, u"V8-Lesson"_s } }) },
            { u"student_id"_s, v8Student }, { u"start_date"_s, u"2020-01-01"_s },
        });
        v8Store.create(u"note"_s, { { u"membership_id"_s, v8Membership }, { u"date"_s, u"2026-01-01"_s },
                                    { u"content"_s, u"<p>V8_NOTE</p>"_s } });
        QCOMPARE(v8Docs.archiveStudent(v8Student), v8Student);
        const QVariantMap v8Row = v8Store.get(u"student_archive"_s, v8Student);
        QCOMPARE(v8Row.value(u"content"_s).toString(), TextPack::pack(v8Docs.studentArchiveHtml(v8Student)));
        QVERIFY(!hasColumn(v8, u"student_archive"_s, u"internal_content"_s));
        QVERIFY(!hasColumn(v8, u"student_archive"_s, u"format_version"_s));
        QVERIFY(v8Docs.archiveHtml(u"student_archive"_s, v8Student).contains(u"V8_NOTE"_s));
    }
};

QTEST_MAIN(TestArchive)
#include "tst_archive.moc"
