// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include <QTest>

#include <tuple>

#include "Cutover.h"

using namespace Qupil;
using namespace Qt::StringLiterals;

class TestCutover : public QObject
{
    Q_OBJECT

private:
    static CutoverSpec spec(int sourceSchema, int targetSchema, int sourceFormat, int targetFormat,
                            const QString &id = u"cutover-1"_s,
                            const QStringList &devices = { u"dev-a"_s, u"dev-b"_s, u"dev-c"_s })
    {
        CutoverSpec s;
        s.id = id;
        s.sourceSchema = sourceSchema;
        s.targetSchema = targetSchema;
        s.sourceFormat = sourceFormat;
        s.targetFormat = targetFormat;
        s.coordinatorDevice = devices.isEmpty() ? QString() : devices.first();
        s.allowedDevices = devices;
        return s;
    }

    static CutoverPolicy policy()
    {
        CutoverPolicy p;
        p.supportedTransitions = {
            { 8, 9, 2, 3 },
            { 9, 10, 3, 3 },
            { 10, 11, 3, 3 },
            { 11, 12, 3, 3 },
            { 12, 13, 3, 4 },
        };
        return p;
    }

private slots:
    void validPreparation()
    {
        Cutover cutover;
        QString error;
        QVERIFY2(cutover.prepare(spec(8, 9, 2, 3), policy(), &error), qPrintable(error));
        QCOMPARE(cutover.state(), Cutover::State::Prepared);
        QCOMPARE(cutover.manifest().spec.sourceSchema, 8);
        QCOMPARE(cutover.manifest().spec.targetSchema, 9);
        QCOMPARE(cutover.manifest().spec.sourceFormat, 2);
        QCOMPARE(cutover.manifest().spec.targetFormat, 3);
        QVERIFY(cutover.manifest().state != Cutover::State::Committed);
    }

    void laterVersionsUseTheSameLogic()
    {
        for (const auto &[source, target, sourceFormat, targetFormat] :
             { std::tuple { 9, 10, 3, 3 }, std::tuple { 11, 12, 3, 3 } }) {
            Cutover cutover;
            QString error;
            QVERIFY2(cutover.prepare(spec(source, target, sourceFormat, targetFormat), policy(), &error),
                     qPrintable(error));
            QCOMPARE(cutover.state(), Cutover::State::Prepared);
        }
    }

    void oneDeviceAndManyDevicesAreAllowed()
    {
        Cutover one;
        QString error;
        QVERIFY2(one.prepare(spec(8, 9, 2, 3, u"cutover-one"_s, { u"dev-a"_s }), policy(), &error),
                 qPrintable(error));
        QCOMPARE(one.manifest().spec.allowedDevices.size(), 1);

        Cutover many;
        const QStringList devices { u"dev-a"_s, u"dev-b"_s, u"dev-c"_s, u"dev-d"_s, u"dev-e"_s };
        QVERIFY2(many.prepare(spec(8, 9, 2, 3, u"cutover-many"_s, devices), policy(), &error),
                 qPrintable(error));
        QCOMPARE(many.manifest().spec.allowedDevices.size(), 5);
    }

    void invalidVersionsAreRejected()
    {
        const QList<CutoverSpec> invalid {
            spec(0, 9, 2, 3),
            spec(-1, 9, 2, 3),
            spec(8, 0, 2, 3),
            spec(9, 8, 3, 3),
            spec(8, 8, 2, 2),
            spec(8, 9, 0, 3),
            spec(8, 9, 2, 0),
        };
        for (const CutoverSpec &candidate : invalid) {
            Cutover cutover;
            QString error;
            QVERIFY(!cutover.prepare(candidate, policy(), &error));
            QVERIFY(!error.isEmpty());
            QCOMPARE(cutover.state(), Cutover::State::Unknown);
        }
    }

    void unsupportedTransitionIsRejected()
    {
        Cutover cutover;
        QString error;
        QVERIFY(!cutover.prepare(spec(8, 10, 2, 3), policy(), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(cutover.state(), Cutover::State::Unknown);

        QVERIFY(!cutover.prepare(spec(8, 9, 2, 2), policy(), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(cutover.state(), Cutover::State::Unknown);
    }

    void unknownStateIsRejected()
    {
        Cutover::Manifest manifest { spec(8, 9, 2, 3), Cutover::State::Unknown };
        QString error;
        QVERIFY(!Cutover::validate(manifest, policy(), &error));
        QVERIFY(!error.isEmpty());

        Cutover cutover;
        QVERIFY(!cutover.adopt(manifest, policy(), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(cutover.state(), Cutover::State::Unknown);
    }

    void invalidDevicesAreRejected()
    {
        QList<CutoverSpec> invalid;
        invalid << spec(8, 9, 2, 3, u"cutover-devices"_s, {});
        invalid << spec(8, 9, 2, 3, u"cutover-devices"_s, { QString(), u"dev-b"_s });
        invalid << spec(8, 9, 2, 3, u"cutover-devices"_s, { u"dev-a"_s, u"dev-a"_s });
        CutoverSpec missingCoordinator = spec(8, 9, 2, 3);
        missingCoordinator.coordinatorDevice.clear();
        CutoverSpec unapprovedCoordinator = spec(8, 9, 2, 3);
        unapprovedCoordinator.coordinatorDevice = u"dev-x"_s;
        invalid << missingCoordinator << unapprovedCoordinator;

        for (const CutoverSpec &candidate : invalid) {
            Cutover cutover;
            QString error;
            QVERIFY(!cutover.prepare(candidate, policy(), &error));
            QVERIFY(!error.isEmpty());
            QCOMPARE(cutover.state(), Cutover::State::Unknown);
        }
    }

    void invalidIdentifiersAreRejected()
    {
        const QStringList invalidIds {
            QString(),
            u" "_s,
            u"cutover 1"_s,
            u"cutover\t1"_s,
            u"../Qupil"_s,
            u"a/b"_s,
            u"a\\b"_s,
            u"."_s,
            u".."_s,
            u"cutover.1"_s,
            u"-cutover"_s,
            u"cutover-"_s,
            u"Cutover"_s,
            u"cutover-ä"_s,
            QString(129, u'a'),
        };
        for (const QString &id : invalidIds) {
            Cutover cutover;
            QString error;
            QVERIFY(!cutover.prepare(spec(8, 9, 2, 3, id), policy(), &error));
            QVERIFY(!error.isEmpty());
            QCOMPARE(cutover.state(), Cutover::State::Unknown);
        }

        // Normal technical ids, including UUIDs, remain valid.
        for (const QString &id : { u"a"_s, u"cutover_1"_s,
                                   u"0190a0b0-1111-7000-8000-000000000001"_s }) {
            Cutover cutover;
            QString error;
            QVERIFY2(cutover.prepare(spec(8, 9, 2, 3, id), policy(), &error), qPrintable(error));
            QCOMPARE(cutover.state(), Cutover::State::Prepared);
        }
    }

    void mixedGenerationsAreRejected()
    {
        Cutover cutover;
        QString error;
        QVERIFY2(cutover.prepare(spec(8, 9, 2, 3, u"cutover-a"_s), policy(), &error), qPrintable(error));
        QVERIFY(!cutover.commit(policy(), u"cutover-b"_s, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(cutover.state(), Cutover::State::Prepared);
        QVERIFY2(cutover.commit(policy(), u"cutover-a"_s, &error), qPrintable(error));
        QCOMPARE(cutover.state(), Cutover::State::Committed);
        QVERIFY(!cutover.commit(policy(), u"cutover-b"_s, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(cutover.state(), Cutover::State::Committed);
    }

    void repeatedOperationIsIdempotent()
    {
        Cutover cutover;
        QString error;
        const CutoverSpec prepared = spec(8, 9, 2, 3);
        QVERIFY2(cutover.prepare(prepared, policy(), &error), qPrintable(error));
        QVERIFY2(cutover.prepare(prepared, policy(), &error), qPrintable(error));
        QCOMPARE(cutover.state(), Cutover::State::Prepared);

        QVERIFY(!cutover.prepare(spec(8, 9, 2, 3, u"cutover-other"_s), policy(), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(cutover.state(), Cutover::State::Prepared);

        QVERIFY2(cutover.commit(policy(), prepared.id, &error), qPrintable(error));
        QVERIFY2(cutover.commit(policy(), prepared.id, &error), qPrintable(error));
        QCOMPARE(cutover.state(), Cutover::State::Committed);
    }

    void committedCutoverIsRevalidated()
    {
        Cutover cutover;
        QString error;
        const CutoverSpec prepared = spec(8, 9, 2, 3);
        QVERIFY2(cutover.prepare(prepared, policy(), &error), qPrintable(error));
        QVERIFY2(cutover.commit(policy(), prepared.id, &error), qPrintable(error));
        QCOMPARE(cutover.state(), Cutover::State::Committed);

        CutoverPolicy unsupported;
        unsupported.supportedTransitions = { { 9, 10, 3, 3 } };
        QVERIFY(!cutover.commit(unsupported, prepared.id, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(cutover.state(), Cutover::State::Committed);
        QCOMPARE(cutover.manifest().spec.targetSchema, 9);
        QCOMPARE(cutover.manifest().spec.targetFormat, 3);
    }

    void committedCutoverCannotBeReset()
    {
        Cutover cutover;
        QString error;
        const CutoverSpec prepared = spec(8, 9, 2, 3);
        QVERIFY2(cutover.prepare(prepared, policy(), &error), qPrintable(error));
        QVERIFY2(cutover.commit(policy(), prepared.id, &error), qPrintable(error));
        QCOMPARE(cutover.state(), Cutover::State::Committed);

        QVERIFY(!cutover.prepare(prepared, policy(), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(cutover.state(), Cutover::State::Committed);
    }

    void illegalStateTransitionsAreRejected()
    {
        Cutover cutover;
        QString error;
        QVERIFY(!cutover.commit(policy(), u"cutover-1"_s, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(cutover.state(), Cutover::State::Unknown);

        QVERIFY2(cutover.prepare(spec(8, 9, 2, 3), policy(), &error), qPrintable(error));
        QVERIFY(!cutover.adopt(Cutover::Manifest { spec(8, 9, 2, 3, u"other"_s), Cutover::State::Prepared },
                              policy(), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(cutover.state(), Cutover::State::Prepared);

        Cutover invalidAdopt;
        QVERIFY(!invalidAdopt.adopt(Cutover::Manifest { spec(8, 9, 2, 3), Cutover::State::Unknown },
                                    policy(), &error));
        QVERIFY(!error.isEmpty());
    }

    void interruptedPreparationLeavesNoPartialState()
    {
        Cutover cutover;
        QString error;
        QVERIFY(!cutover.prepare(spec(8, 9, 2, 3, u"cutover-1"_s, {}), policy(), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(cutover.state(), Cutover::State::Unknown);

        QVERIFY2(cutover.prepare(spec(8, 9, 2, 3), policy(), &error), qPrintable(error));
        QCOMPARE(cutover.state(), Cutover::State::Prepared);
    }

    void adoptedPreparedAndCommittedManifests()
    {
        Cutover first;
        QString error;
        const CutoverSpec prepared = spec(8, 9, 2, 3, u"cutover-adopt"_s);
        QVERIFY2(first.prepare(prepared, policy(), &error), qPrintable(error));

        Cutover second;
        QVERIFY2(second.adopt(first.manifest(), policy(), &error), qPrintable(error));
        QCOMPARE(second.state(), Cutover::State::Prepared);
        QVERIFY2(second.commit(policy(), prepared.id, &error), qPrintable(error));
        QCOMPARE(second.state(), Cutover::State::Committed);

        Cutover third;
        QVERIFY2(third.adopt(second.manifest(), policy(), &error), qPrintable(error));
        QCOMPARE(third.state(), Cutover::State::Committed);
        QVERIFY(!third.prepare(prepared, policy(), &error));
    }
};

QTEST_GUILESS_MAIN(TestCutover)

#include "tst_cutover.moc"
