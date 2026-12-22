// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Reminders popping up: a tick in the pop-up of data that closed meanwhile deletes nothing in
// the data open now, even when that data holds the same reminder (a replaced copy) – OP-67.

#include <QTemporaryDir>
#include <QTest>

#include "DataService.h"
#include "Database.h"
#include "ReminderAlert.h"
#include "Store.h"

using namespace Qt::StringLiterals;
using namespace Qupil;

class TestReminders : public QObject
{
    Q_OBJECT

private slots:
    void aTickOfClosedDataDeletesNothing()
    {
        QTemporaryDir dir;
        Database db;
        QString error;
        QVERIFY2(db.open(dir.filePath(u"reminders.db"_s), &error), qPrintable(error));
        Store store(&db);
        DataService data(&store, nullptr);
        ReminderAlert alert(&data, nullptr);
        const QString student = store.create(u"student"_s, { { u"forename"_s, u"Lena"_s }, { u"surname"_s, u"Beispiel"_s } });
        const QString reminder = store.create(u"reminder"_s, { { u"mode"_s, 2 }, { u"student_id"_s, student },
                                                                { u"text"_s, u"Noten mitbringen"_s }, { u"sound"_s, 0 } });
        QVERIFY(!reminder.isEmpty());
        const auto dataRun = [&] { return alert.pending().value(0).toMap().value(u"dataRun"_s, -7).toInt(); };

        alert.showAll();
        QCOMPARE(alert.pending().size(), 1);
        const int old = dataRun();
        alert.forgetPending();   // the data closes; the pop-up's answer is still on its way
        alert.showAll();         // the data open now holds the same reminder and shows it
        QCOMPARE(alert.pending().size(), 1);
        QVERIFY(dataRun() != old);

        alert.acknowledge(old, { reminder });
        QCOMPARE(data.reminders().size(), 1);
        QCOMPARE(alert.pending().size(), 1);   // the new pop-up still waits to be shown

        alert.acknowledge(dataRun(), { reminder });
        QCOMPARE(data.reminders().size(), 0);
        QCOMPARE(alert.pending().size(), 0);
    }

    void closingDataWithoutPopUpsCountsToo()
    {
        // The pop-up was shown and answered, nothing waits any more: a late second answer (its
        // number is old) does nothing in the next data
        QTemporaryDir dir;
        Database db;
        QString error;
        QVERIFY2(db.open(dir.filePath(u"reminders.db"_s), &error), qPrintable(error));
        Store store(&db);
        DataService data(&store, nullptr);
        ReminderAlert alert(&data, nullptr);
        const QString reminder = store.create(u"reminder"_s, { { u"mode"_s, 0 }, { u"text"_s, u"Stimmgerät"_s }, { u"sound"_s, 0 } });
        alert.showAll();
        const int old = alert.pending().value(0).toMap().value(u"dataRun"_s).toInt();
        alert.acknowledge(old, {});
        QCOMPARE(alert.pending().size(), 0);
        alert.forgetPending();
        alert.showAll();
        alert.acknowledge(old, { reminder });
        QCOMPARE(data.reminders().size(), 1);
        QCOMPARE(alert.pending().size(), 1);
    }
};

QTEST_MAIN(TestReminders)
#include "tst_reminders.moc"
