// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

#include <functional>
#include <tuple>

#include "Cutover.h"
#include "CutoverManifestCodec.h"
#include "CutoverManifestCoordinator.h"
#include "CutoverManifestStore.h"
#include "CutoverManifestTransport.h"

using namespace Qupil;
using namespace Qt::StringLiterals;

namespace {

using ManifestReadState = CutoverManifestTransport::ReadState;
using ManifestWriteState = CutoverManifestTransport::WriteState;
using ManifestReadResult = CutoverManifestTransport::ReadResult;
using ManifestWriteResult = CutoverManifestTransport::WriteResult;

//! An in-memory server with the atomic preconditions of the transport contract.
struct FakeManifestServer
{
    bool available = true;
    bool present = false;
    QByteArray data;
    QByteArray revision;
    int revisionCounter = 0;
    int successfulCreates = 0;
    int successfulReplaces = 0;

    QByteArray nextRevision()
    {
        return QByteArray("rev-") + QByteArray::number(++revisionCounter);
    }

    ManifestReadResult read() const
    {
        if (!available)
            return { ManifestReadState::Unavailable, {}, {}, u"offline"_s };
        if (!present)
            return { ManifestReadState::Missing, {}, {}, {} };
        return { ManifestReadState::Found, data, revision, {} };
    }

    ManifestWriteResult createIfAbsent(const QByteArray &bytes)
    {
        if (!available)
            return { ManifestWriteState::Unavailable, u"offline"_s };
        if (present)
            return { ManifestWriteState::Conflict, u"already present"_s };
        present = true;
        data = bytes;
        revision = nextRevision();
        ++successfulCreates;
        return { ManifestWriteState::Written, {} };
    }

    ManifestWriteResult replaceIfRevision(const QByteArray &bytes, const QByteArray &expected)
    {
        if (!available)
            return { ManifestWriteState::Unavailable, u"offline"_s };
        if (!present || revision != expected)
            return { ManifestWriteState::Conflict, u"stale revision"_s };
        data = bytes;
        revision = nextRevision();
        ++successfulReplaces;
        return { ManifestWriteState::Written, {} };
    }

    void seed(const QByteArray &bytes, const QByteArray &rev = {})
    {
        present = true;
        data = bytes;
        revision = rev.isEmpty() ? nextRevision() : rev;
    }
};

//! A transport with injectable failures and a deterministic pre-write hook.
class FakeManifestTransport : public CutoverManifestTransport
{
public:
    explicit FakeManifestTransport(FakeManifestServer *server)
        : m_server(server)
    {
    }

    std::function<void()> beforeCreate;
    std::function<void()> beforeReplace;
    bool failNextRead = false;
    bool failReadAfterWrite = false;
    bool failNextCreate = false;
    bool failNextCreateAfterApply = false;
    bool failNextReplace = false;
    bool failNextReplaceAfterApply = false;
    bool reportWrittenWithoutApplyingCreate = false;
    bool reportWrittenWithoutApplyingReplace = false;
    int reads = 0;
    int writes = 0;

    ReadResult read() override
    {
        ++reads;
        if (failNextRead) {
            failNextRead = false;
            return { ReadState::Unavailable, {}, {}, u"read failed"_s };
        }
        return m_server->read();
    }

    WriteResult createIfAbsent(const QByteArray &data) override
    {
        ++writes;
        if (beforeCreate)
            beforeCreate();
        if (reportWrittenWithoutApplyingCreate) {
            reportWrittenWithoutApplyingCreate = false;
            return { WriteState::Written, {} };
        }
        if (failNextCreate) {
            failNextCreate = false;
            return { WriteState::Unavailable, u"create failed"_s };
        }
        if (failNextCreateAfterApply) {
            failNextCreateAfterApply = false;
            const WriteResult result = m_server->createIfAbsent(data);
            if (failReadAfterWrite)
                failNextRead = true;
            if (result.state == WriteState::Written)
                return { WriteState::Unavailable, u"response lost"_s };
            return result;
        }
        const WriteResult result = m_server->createIfAbsent(data);
        if (failReadAfterWrite)
            failNextRead = true;
        return result;
    }

    WriteResult replaceIfRevision(const QByteArray &data, const QByteArray &revision) override
    {
        ++writes;
        if (beforeReplace)
            beforeReplace();
        if (reportWrittenWithoutApplyingReplace) {
            reportWrittenWithoutApplyingReplace = false;
            return { WriteState::Written, {} };
        }
        if (failNextReplace) {
            failNextReplace = false;
            return { WriteState::Unavailable, u"replace failed"_s };
        }
        if (failNextReplaceAfterApply) {
            failNextReplaceAfterApply = false;
            const WriteResult result = m_server->replaceIfRevision(data, revision);
            if (failReadAfterWrite)
                failNextRead = true;
            if (result.state == WriteState::Written)
                return { WriteState::Unavailable, u"response lost"_s };
            return result;
        }
        const WriteResult result = m_server->replaceIfRevision(data, revision);
        if (failReadAfterWrite)
            failNextRead = true;
        return result;
    }

private:
    FakeManifestServer *m_server;
};

} // namespace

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

    QString path(const QString &name = {}) const
    {
        const QString base = name.isEmpty()
                                 ? QString::fromLatin1(QTest::currentTestFunction())
                                 : name;
        return m_tempDir.filePath(base + u".json"_s);
    }

    static bool writeRaw(const QString &filePath, const QByteArray &data)
    {
        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return false;
        return file.write(data) == data.size();
    }

    static QByteArray readBytes(const QString &filePath)
    {
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly))
            return {};
        return file.readAll();
    }

    static QByteArray rawManifest(const QString &state = u"prepared"_s,
                                  const QString &id = u"cutover-1"_s,
                                  const QString &devices = u"\"dev-a\", \"dev-b\", \"dev-c\""_s,
                                  int manifestVersion = 1,
                                  int sourceSchema = 8,
                                  int targetSchema = 9,
                                  int sourceFormat = 2,
                                  int targetFormat = 3,
                                  const QString &coordinator = u"dev-a"_s)
    {
        return QStringLiteral(R"({
  "manifest_version": %1,
  "id": "%2",
  "source_schema": %3,
  "target_schema": %4,
  "source_format": %5,
  "target_format": %6,
  "coordinator_device": "%7",
  "allowed_devices": [%8],
  "state": "%9"
}
)")
            .arg(manifestVersion)
            .arg(id)
            .arg(sourceSchema)
            .arg(targetSchema)
            .arg(sourceFormat)
            .arg(targetFormat)
            .arg(coordinator)
            .arg(devices)
            .arg(state)
            .toUtf8();
    }

    static QByteArray encodedManifest(const CutoverSpec &cutoverSpec, Cutover::State state)
    {
        return CutoverManifestCodec::encode(Cutover::Manifest { cutoverSpec, state });
    }

    static QStringList manyDevices(int count)
    {
        QStringList devices;
        devices.reserve(count + 1);
        devices.append(u"dev-a"_s);
        for (int i = 0; i < count; ++i) {
            QString device = QStringLiteral("dev-%1-").arg(i, 5, 10, QLatin1Char('0'));
            device += QString(100, QLatin1Char('x'));
            devices.append(device);
        }
        return devices;
    }

    QTemporaryDir m_tempDir;

private slots:
    void initTestCase()
    {
        QVERIFY(m_tempDir.isValid());
    }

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

    void persistedPreparedManifestCanBeAdopted()
    {
        const QString file = path(u"prepared"_s);
        CutoverManifestStore store(file);
        Cutover original;
        QString error;
        const CutoverSpec prepared = spec(8, 9, 2, 3);
        QVERIFY2(original.prepare(prepared, policy(), &error), qPrintable(error));
        QVERIFY2(store.save(original.manifest(), policy(), &error), qPrintable(error));

        const auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Loaded);
        QCOMPARE(loaded.manifest.state, Cutover::State::Prepared);
        QVERIFY(loaded.manifest.spec == prepared);

        Cutover restarted;
        QVERIFY2(restarted.adopt(loaded.manifest, policy(), &error), qPrintable(error));
        QCOMPARE(restarted.state(), Cutover::State::Prepared);

        const QJsonDocument document = QJsonDocument::fromJson(readBytes(file));
        QVERIFY(document.isObject());
        QCOMPARE(document.object().value(u"manifest_version"_s).toInt(), 1);
        QCOMPARE(document.object().value(u"state"_s).toString(), u"prepared"_s);
    }

    void preparedToCommittedSurvivesRestart()
    {
        const QString file = path(u"restart"_s);
        CutoverManifestStore store(file);
        Cutover original;
        QString error;
        const CutoverSpec prepared = spec(8, 9, 2, 3);
        QVERIFY2(original.prepare(prepared, policy(), &error), qPrintable(error));
        QVERIFY2(store.save(original.manifest(), policy(), &error), qPrintable(error));

        const auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Loaded);
        Cutover next;
        QVERIFY2(next.adopt(loaded.manifest, policy(), &error), qPrintable(error));
        QVERIFY2(next.commit(policy(), prepared.id, &error), qPrintable(error));
        QVERIFY2(store.save(next.manifest(), policy(), &error), qPrintable(error));

        const auto committed = store.load(policy());
        QVERIFY(committed.status == CutoverManifestStore::LoadStatus::Loaded);
        QCOMPARE(committed.manifest.state, Cutover::State::Committed);

        Cutover restored;
        QVERIFY2(restored.adopt(committed.manifest, policy(), &error), qPrintable(error));
        QCOMPARE(restored.state(), Cutover::State::Committed);
        QVERIFY(!restored.prepare(prepared, policy(), &error));
        QCOMPARE(restored.state(), Cutover::State::Committed);
    }

    void repeatedIdenticalStorageIsIdempotent()
    {
        const QString file = path(u"idempotent"_s);
        CutoverManifestStore store(file);
        Cutover cutover;
        QString error;
        const CutoverSpec prepared = spec(8, 9, 2, 3);
        QVERIFY2(cutover.prepare(prepared, policy(), &error), qPrintable(error));
        QVERIFY2(store.save(cutover.manifest(), policy(), &error), qPrintable(error));
        const QByteArray preparedBytes = readBytes(file);
        QVERIFY2(store.save(cutover.manifest(), policy(), &error), qPrintable(error));
        QCOMPARE(readBytes(file), preparedBytes);

        QVERIFY2(cutover.commit(policy(), prepared.id, &error), qPrintable(error));
        QVERIFY2(store.save(cutover.manifest(), policy(), &error), qPrintable(error));
        const QByteArray committedBytes = readBytes(file);
        QVERIFY2(store.save(cutover.manifest(), policy(), &error), qPrintable(error));
        QCOMPARE(readBytes(file), committedBytes);
    }

    void otherGenerationIsRejected()
    {
        const QString file = path(u"generation"_s);
        CutoverManifestStore store(file);
        QString error;
        const CutoverSpec first = spec(8, 9, 2, 3, u"cutover-a"_s);
        const CutoverSpec second = spec(8, 9, 2, 3, u"cutover-b"_s);
        QVERIFY2(store.save(Cutover::Manifest { first, Cutover::State::Prepared }, policy(), &error),
                 qPrintable(error));
        QVERIFY(!store.save(Cutover::Manifest { second, Cutover::State::Prepared }, policy(), &error));
        QVERIFY(!error.isEmpty());
        const auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Loaded);
        QCOMPARE(loaded.manifest.spec.id, u"cutover-a"_s);
    }

    void committedCannotBeResetToPrepared()
    {
        const QString file = path(u"committed"_s);
        CutoverManifestStore store(file);
        QString error;
        const CutoverSpec prepared = spec(8, 9, 2, 3, u"cutover-committed"_s);
        QVERIFY2(store.save(Cutover::Manifest { prepared, Cutover::State::Prepared }, policy(), &error),
                 qPrintable(error));
        QVERIFY2(store.save(Cutover::Manifest { prepared, Cutover::State::Committed }, policy(), &error),
                 qPrintable(error));
        const QByteArray committedBytes = readBytes(file);

        QVERIFY(!store.save(Cutover::Manifest { prepared, Cutover::State::Prepared }, policy(), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(readBytes(file), committedBytes);
        const auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Loaded);
        QCOMPARE(loaded.manifest.state, Cutover::State::Committed);
    }

    void differentContentUnderSameGenerationIsRejected()
    {
        const QString file = path(u"content"_s);
        CutoverManifestStore store(file);
        QString error;
        const CutoverSpec stored = spec(8, 9, 2, 3, u"cutover-content"_s,
                                        { u"dev-a"_s, u"dev-b"_s, u"dev-c"_s });
        CutoverSpec different = stored;
        different.allowedDevices = { u"dev-a"_s, u"dev-b"_s };
        QVERIFY2(store.save(Cutover::Manifest { stored, Cutover::State::Prepared }, policy(), &error),
                 qPrintable(error));
        QVERIFY(!store.save(Cutover::Manifest { different, Cutover::State::Prepared }, policy(), &error));
        QVERIFY(!error.isEmpty());
        const auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Loaded);
        QCOMPARE(loaded.manifest.spec.allowedDevices.size(), 3);
    }

    void invalidPolicyDoesNotCreateAFile()
    {
        const QString file = path(u"policy"_s);
        CutoverManifestStore store(file);
        CutoverPolicy unsupported;
        QString error;
        QVERIFY(!store.save(Cutover::Manifest { spec(8, 9, 2, 3), Cutover::State::Prepared },
                            unsupported, &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!QFileInfo::exists(file));
    }

    void unsupportedPolicyOnStoredManifestIsInvalid()
    {
        const QString file = path(u"policy-stored"_s);
        CutoverManifestStore store(file);
        QString error;
        QVERIFY2(store.save(Cutover::Manifest { spec(8, 9, 2, 3), Cutover::State::Prepared },
                            policy(), &error), qPrintable(error));
        CutoverPolicy later;
        later.supportedTransitions = { { 9, 10, 3, 3 } };
        const auto loaded = store.load(later);
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Invalid);
        QVERIFY(!loaded.error.isEmpty());
    }

    void missingFileIsNotAnApprovedCutover()
    {
        const QString file = path(u"missing"_s);
        CutoverManifestStore store(file);
        const auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Missing);
        QString error;
        QVERIFY(!store.save(Cutover::Manifest { spec(8, 9, 2, 3), Cutover::State::Committed },
                            policy(), &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!QFileInfo::exists(file));
    }

    void emptyAndTruncatedFilesAreMalformed()
    {
        const QString file = path(u"empty"_s);
        CutoverManifestStore store(file);
        QVERIFY(writeRaw(file, {}));
        auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Malformed);
        QVERIFY(!loaded.error.isEmpty());

        const QByteArray complete = rawManifest();
        QVERIFY(writeRaw(file, complete.left(complete.size() / 2)));
        loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Malformed);
        QVERIFY(!loaded.error.isEmpty());
    }

    void malformedJsonFieldsAreRejected()
    {
        const QString file = path(u"malformed-fields"_s);
        CutoverManifestStore store(file);
        const QByteArray base = rawManifest();
        QList<QByteArray> variants;
        QByteArray missing = base;
        missing.replace("\"manifest_version\": 1,", "");
        variants.append(missing);
        QByteArray unsupportedVersion = base;
        unsupportedVersion.replace("\"manifest_version\": 1", "\"manifest_version\": 99");
        variants.append(unsupportedVersion);
        QByteArray wrongType = base;
        wrongType.replace("\"source_schema\": 8", "\"source_schema\": \"8\"");
        variants.append(wrongType);
        QByteArray unknownState = base;
        unknownState.replace("\"state\": \"prepared\"", "\"state\": \"unknown\"");
        variants.append(unknownState);
        QByteArray unknownField = base;
        unknownField.replace("\"manifest_version\": 1,", "\"manifest_version\": 1, \"extra\": true,");
        variants.append(unknownField);
        QByteArray devicesType = base;
        devicesType.replace("\"allowed_devices\": [\"dev-a\", \"dev-b\", \"dev-c\"]",
                            "\"allowed_devices\": \"dev-a\"");
        variants.append(devicesType);

        for (const QByteArray &variant : variants) {
            QVERIFY(writeRaw(file, variant));
            const auto loaded = store.load(policy());
            QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Malformed);
            QVERIFY(!loaded.error.isEmpty());
            QVERIFY(!store.save(Cutover::Manifest { spec(8, 9, 2, 3), Cutover::State::Prepared },
                                policy()));
            QCOMPARE(readBytes(file), variant);
        }
    }

    void duplicateObjectKeysAreRejected()
    {
        const QString file = path(u"duplicate"_s);
        CutoverManifestStore store(file);
        QByteArray duplicate = rawManifest();
        duplicate.replace("\"manifest_version\": 1,",
                          "\"manifest_version\": 1, \"manifest_version\": 1,");
        QVERIFY(writeRaw(file, duplicate));
        const auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Malformed);
        QVERIFY(!loaded.error.isEmpty());
        QVERIFY(!store.save(Cutover::Manifest { spec(8, 9, 2, 3), Cutover::State::Prepared },
                            policy()));
        QCOMPARE(readBytes(file), duplicate);
    }

    void invalidManifestValuesAreRejected()
    {
        const QString file = path(u"invalid-values"_s);
        CutoverManifestStore store(file);
        const QList<QByteArray> variants {
            rawManifest(u"prepared"_s, u"Bad ID"_s),
            rawManifest(u"prepared"_s, u"cutover-1"_s, u"\"dev-a\", \"Bad Device\""_s),
            rawManifest(u"prepared"_s, u"cutover-1"_s, QString()),
            rawManifest(u"prepared"_s, u"cutover-1"_s, u"\"dev-a\", \"dev-b\", \"dev-c\""_s,
                        1, 8, 9, 2, 3, u"dev-x"_s),
        };
        for (const QByteArray &variant : variants) {
            QVERIFY(writeRaw(file, variant));
            const auto loaded = store.load(policy());
            QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Invalid);
            QVERIFY(!loaded.error.isEmpty());
            const QByteArray before = readBytes(file);
            QVERIFY(!store.save(Cutover::Manifest { spec(8, 9, 2, 3), Cutover::State::Prepared },
                                policy()));
            QCOMPARE(readBytes(file), before);
        }
    }

    void readErrorIsDistinctFromMissing()
    {
        const QString directory = path(u"directory"_s);
        QVERIFY(QDir().mkpath(directory));
        CutoverManifestStore store(directory);
        const auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::ReadError);
        QVERIFY(!loaded.error.isEmpty());
        QString error;
        QVERIFY(!store.save(Cutover::Manifest { spec(8, 9, 2, 3), Cutover::State::Prepared },
                            policy(), &error));
        QVERIFY(QFileInfo(directory).isDir());
    }

    void failedWritePreservesPreviousFile()
    {
        const QString file = path(u"write-failure"_s);
        CutoverManifestStore store(file);
        QString error;
        const CutoverSpec prepared = spec(8, 9, 2, 3, u"cutover-write"_s);
        QVERIFY2(store.save(Cutover::Manifest { prepared, Cutover::State::Prepared }, policy(), &error),
                 qPrintable(error));
        const QByteArray before = readBytes(file);

        CutoverManifestStore failing(file, [](const QString &, const QByteArray &, QString *writerError) {
            if (writerError)
                *writerError = u"simulated write abort"_s;
            return false;
        });
        QVERIFY(!failing.save(Cutover::Manifest { prepared, Cutover::State::Committed }, policy(), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(readBytes(file), before);
        const auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Loaded);
        QCOMPARE(loaded.manifest.state, Cutover::State::Prepared);
    }

    void corruptFileIsNotRepairedOrOverwritten()
    {
        const QString file = path(u"corrupt"_s);
        CutoverManifestStore store(file);
        const QByteArray corrupt = QByteArrayLiteral("{ this is not the manifest we are looking for");
        QVERIFY(writeRaw(file, corrupt));
        const auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Malformed);
        QString error;
        QVERIFY(!store.save(Cutover::Manifest { spec(8, 9, 2, 3), Cutover::State::Prepared },
                            policy(), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(readBytes(file), corrupt);
    }

    void laterSchemaTransitionsUseTheSameStore()
    {
        const QString firstFile = path(u"v8-v9"_s);
        CutoverManifestStore firstStore(firstFile);
        QString error;
        QVERIFY2(firstStore.save(Cutover::Manifest { spec(8, 9, 2, 3, u"cutover-v8"_s),
                                                     Cutover::State::Prepared },
                                 policy(), &error), qPrintable(error));
        const auto first = firstStore.load(policy());
        QVERIFY(first.status == CutoverManifestStore::LoadStatus::Loaded);
        QCOMPARE(first.manifest.spec.targetSchema, 9);
        QCOMPARE(first.manifest.spec.targetFormat, 3);

        const QString secondFile = path(u"v9-v10"_s);
        CutoverManifestStore secondStore(secondFile);
        QVERIFY2(secondStore.save(Cutover::Manifest { spec(9, 10, 3, 3, u"cutover-v9"_s),
                                                      Cutover::State::Prepared },
                                  policy(), &error), qPrintable(error));
        const auto second = secondStore.load(policy());
        QVERIFY(second.status == CutoverManifestStore::LoadStatus::Loaded);
        QCOMPARE(second.manifest.spec.sourceSchema, 9);
        QCOMPARE(second.manifest.spec.targetSchema, 10);
    }

    void deeplyNestedJsonIsRejected()
    {
        const QString file = path(u"deep"_s);
        const int depth = 128 * 1024;
        QByteArray deep(depth, '[');
        deep.append('0');
        deep.append(QByteArray(depth, ']'));
        QVERIFY(deep.size() < 1024 * 1024);
        QVERIFY(writeRaw(file, deep));

        CutoverManifestStore store(file);
        const auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Malformed);
        QVERIFY(loaded.error.contains(u"nesting"_s, Qt::CaseInsensitive));
        QVERIFY(!store.save(Cutover::Manifest { spec(8, 9, 2, 3), Cutover::State::Prepared },
                            policy()));
        QCOMPARE(readBytes(file), deep);
    }

    void validSymbolicLinkIsRejected()
    {
#if defined(Q_OS_UNIX)
        const QString target = path(u"symlink-target"_s);
        const QString link = path(u"symlink"_s);
        CutoverManifestStore targetStore(target);
        QString error;
        const CutoverSpec prepared = spec(8, 9, 2, 3, u"cutover-symlink"_s);
        QVERIFY2(targetStore.save(Cutover::Manifest { prepared, Cutover::State::Prepared },
                                  policy(), &error), qPrintable(error));
        if (!QFile::link(target, link))
            QSKIP("Symbolic links are not available in this environment.");
        QVERIFY(QFileInfo(link).isSymLink());

        CutoverManifestStore linkStore(link);
        const auto loaded = linkStore.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::ReadError);
        QVERIFY(loaded.error.contains(u"symbolic link"_s, Qt::CaseInsensitive));

        const QByteArray before = readBytes(target);
        QVERIFY(!linkStore.save(Cutover::Manifest { prepared, Cutover::State::Committed },
                                policy(), &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(QFileInfo(link).isSymLink());
        QCOMPARE(readBytes(target), before);
#else
        QSKIP("Symbolic links are only tested on Unix-like platforms.");
#endif
    }

    void danglingSymbolicLinkIsRejected()
    {
#if defined(Q_OS_UNIX)
        const QString target = path(u"missing-symlink-target"_s);
        const QString link = path(u"dangling-symlink"_s);
        QVERIFY(!QFileInfo::exists(target));
        if (!QFile::link(target, link))
            QSKIP("Symbolic links are not available in this environment.");
        QVERIFY(QFileInfo(link).isSymLink());

        CutoverManifestStore store(link);
        const auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::ReadError);
        QVERIFY(loaded.error.contains(u"symbolic link"_s, Qt::CaseInsensitive));

        QString error;
        QVERIFY(!store.save(Cutover::Manifest { spec(8, 9, 2, 3), Cutover::State::Prepared },
                            policy(), &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(QFileInfo(link).isSymLink());
        QVERIFY(!QFileInfo::exists(target));
#else
        QSKIP("Symbolic links are only tested on Unix-like platforms.");
#endif
    }

    void oversizedManifestIsRejectedWithoutWriting()
    {
        const QString file = path(u"oversized-save"_s);
        CutoverManifestStore store(file);
        QString error;
        const CutoverSpec huge = spec(8, 9, 2, 3, u"cutover-huge"_s, manyDevices(20000));
        QVERIFY(!store.save(Cutover::Manifest { huge, Cutover::State::Prepared }, policy(), &error));
        QVERIFY(error.contains(u"large"_s, Qt::CaseInsensitive));
        QVERIFY(!QFileInfo::exists(file));

        const CutoverSpec small = spec(8, 9, 2, 3, u"cutover-small"_s);
        QVERIFY2(store.save(Cutover::Manifest { small, Cutover::State::Prepared },
                            policy(), &error), qPrintable(error));
        const QByteArray before = readBytes(file);
        QVERIFY(!store.save(Cutover::Manifest { huge, Cutover::State::Committed }, policy(), &error));
        QVERIFY(error.contains(u"large"_s, Qt::CaseInsensitive));
        QCOMPARE(readBytes(file), before);
    }

    void largeManifestRoundTripsWithinLimit()
    {
        const QString file = path(u"large"_s);
        CutoverManifestStore store(file);
        QString error;
        const CutoverSpec large = spec(8, 9, 2, 3, u"cutover-large"_s, manyDevices(5000));
        QVERIFY2(store.save(Cutover::Manifest { large, Cutover::State::Prepared },
                            policy(), &error), qPrintable(error));
        const auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Loaded);
        QVERIFY(loaded.manifest.spec == large);
    }

    void oversizedStoredFileIsMalformed()
    {
        const QString file = path(u"oversized-file"_s);
        QVERIFY(writeRaw(file, QByteArray(1024 * 1024 + 1, 'x')));
        CutoverManifestStore store(file);
        const auto loaded = store.load(policy());
        QVERIFY(loaded.status == CutoverManifestStore::LoadStatus::Malformed);
        QVERIFY(loaded.error.contains(u"large"_s, Qt::CaseInsensitive));
    }

    void coordinatorPreparesMissingManifest()
    {
        FakeManifestServer server;
        FakeManifestTransport transport(&server);
        CutoverManifestCoordinator coordinator(&transport, policy());
        const CutoverSpec candidate = spec(8, 9, 2, 3);

        const auto result = coordinator.prepare(candidate);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Prepared);
        QVERIFY(result.wrote);
        QVERIFY(result.error.isEmpty());
        QVERIFY(server.present);
        QCOMPARE(server.successfulCreates, 1);
        QCOMPARE(transport.writes, 1);
        QCOMPARE(transport.reads, 2);

        const auto decoded = CutoverManifestCodec::decode(server.data, policy());
        QVERIFY(decoded.loaded());
        QVERIFY(decoded.manifest.spec == candidate);
        QCOMPARE(decoded.manifest.state, Cutover::State::Prepared);
    }

    void coordinatorPrepareIsIdempotent()
    {
        FakeManifestServer server;
        const CutoverSpec candidate = spec(8, 9, 2, 3);
        const QByteArray stored = encodedManifest(candidate, Cutover::State::Prepared);
        server.seed(stored);
        FakeManifestTransport transport(&server);
        CutoverManifestCoordinator coordinator(&transport, policy());

        const auto result = coordinator.prepare(candidate);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Prepared);
        QVERIFY(!result.wrote);
        QCOMPARE(transport.writes, 0);
        QCOMPARE(server.successfulCreates, 0);
        QCOMPARE(server.data, stored);
    }

    void coordinatorPrepareAcceptsCommittedWithoutReset()
    {
        FakeManifestServer server;
        const CutoverSpec candidate = spec(8, 9, 2, 3);
        const QByteArray stored = encodedManifest(candidate, Cutover::State::Committed);
        server.seed(stored);
        FakeManifestTransport transport(&server);
        CutoverManifestCoordinator coordinator(&transport, policy());

        const auto result = coordinator.prepare(candidate);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Committed);
        QVERIFY(!result.wrote);
        QCOMPARE(transport.writes, 0);
        QCOMPARE(server.data, stored);
    }

    void coordinatorPrepareRejectsDifferentSpec()
    {
        FakeManifestServer server;
        const CutoverSpec storedSpec =
            spec(8, 9, 2, 3, u"cutover-a"_s, { u"dev-a"_s, u"dev-b"_s });
        const CutoverSpec requested =
            spec(8, 9, 2, 3, u"cutover-b"_s, { u"dev-a"_s, u"dev-b"_s });
        const QByteArray stored = encodedManifest(storedSpec, Cutover::State::Prepared);
        server.seed(stored);
        FakeManifestTransport transport(&server);
        CutoverManifestCoordinator coordinator(&transport, policy());

        const auto result = coordinator.prepare(requested);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Conflict);
        QVERIFY(!result.wrote);
        QCOMPARE(transport.writes, 0);
        QCOMPARE(server.data, stored);
    }

    void coordinatorRejectsInvalidLocalRequestWithoutTransport()
    {
        FakeManifestServer server;
        FakeManifestTransport transport(&server);
        CutoverManifestCoordinator coordinator(&transport, policy());
        const CutoverSpec invalid;

        const auto prepared = coordinator.prepare(invalid);
        QCOMPARE(prepared.outcome, CutoverManifestCoordinator::Outcome::InvalidRequest);
        QVERIFY(!prepared.error.isEmpty());
        const auto committed = coordinator.commit(invalid);
        QCOMPARE(committed.outcome, CutoverManifestCoordinator::Outcome::InvalidRequest);
        QCOMPARE(transport.reads, 0);
        QCOMPARE(transport.writes, 0);

        CutoverManifestCoordinator withoutPolicy(&transport, CutoverPolicy {});
        const auto result = withoutPolicy.prepare(spec(8, 9, 2, 3));
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::InvalidRequest);
        QCOMPARE(transport.reads, 0);
        QCOMPARE(transport.writes, 0);
    }

    void coordinatorRejectsUnusableRemoteManifests()
    {
        const auto expectInvalidRemote = [&](const QByteArray &remote) {
            FakeManifestServer server;
            server.seed(remote);
            FakeManifestTransport transport(&server);
            CutoverManifestCoordinator coordinator(&transport, policy());
            const CutoverSpec candidate = spec(8, 9, 2, 3);
            const QByteArray before = server.data;

            const auto prepared = coordinator.prepare(candidate);
            QCOMPARE(prepared.outcome, CutoverManifestCoordinator::Outcome::InvalidRemote);
            QCOMPARE(transport.writes, 0);
            QCOMPARE(server.data, before);

            const auto committed = coordinator.commit(candidate);
            QCOMPARE(committed.outcome, CutoverManifestCoordinator::Outcome::InvalidRemote);
            QCOMPARE(transport.writes, 0);
            QCOMPARE(server.data, before);
        };

        expectInvalidRemote(QByteArray("{not json"));
        expectInvalidRemote(QByteArray(1024 * 1024 + 1, 'x'));
        expectInvalidRemote(encodedManifest(spec(8, 10, 2, 3), Cutover::State::Prepared));
    }

    void coordinatorCommitsPreparedManifest()
    {
        FakeManifestServer server;
        const CutoverSpec candidate = spec(8, 9, 2, 3);
        server.seed(encodedManifest(candidate, Cutover::State::Prepared));
        FakeManifestTransport transport(&server);
        CutoverManifestCoordinator coordinator(&transport, policy());

        const auto result = coordinator.commit(candidate);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Committed);
        QVERIFY(result.wrote);
        QCOMPARE(transport.writes, 1);
        QCOMPARE(transport.reads, 2);
        QCOMPARE(server.successfulReplaces, 1);

        const auto decoded = CutoverManifestCodec::decode(server.data, policy());
        QVERIFY(decoded.loaded());
        QVERIFY(decoded.manifest.spec == candidate);
        QCOMPARE(decoded.manifest.state, Cutover::State::Committed);
    }

    void coordinatorCommitIsIdempotent()
    {
        FakeManifestServer server;
        const CutoverSpec candidate = spec(8, 9, 2, 3);
        const QByteArray stored = encodedManifest(candidate, Cutover::State::Committed);
        server.seed(stored);
        FakeManifestTransport transport(&server);
        CutoverManifestCoordinator coordinator(&transport, policy());

        const auto result = coordinator.commit(candidate);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Committed);
        QVERIFY(!result.wrote);
        QCOMPARE(transport.writes, 0);
        QCOMPARE(server.data, stored);
    }

    void coordinatorCommitRequiresFullMatchingSpec()
    {
        FakeManifestServer server;
        const CutoverSpec storedSpec =
            spec(8, 9, 2, 3, u"cutover-a"_s, { u"dev-a"_s, u"dev-b"_s });
        const CutoverSpec sameIdDifferentDevices =
            spec(8, 9, 2, 3, u"cutover-a"_s, { u"dev-a"_s, u"dev-c"_s });
        const QByteArray stored = encodedManifest(storedSpec, Cutover::State::Prepared);
        server.seed(stored);
        FakeManifestTransport transport(&server);
        CutoverManifestCoordinator coordinator(&transport, policy());

        const auto result = coordinator.commit(sameIdDifferentDevices);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Conflict);
        QVERIFY(!result.wrote);
        QCOMPARE(transport.writes, 0);
        QCOMPARE(server.data, stored);
    }

    void coordinatorCommitWithoutPreparedIsConflict()
    {
        FakeManifestServer server;
        FakeManifestTransport transport(&server);
        CutoverManifestCoordinator coordinator(&transport, policy());

        const auto result = coordinator.commit(spec(8, 9, 2, 3));
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Conflict);
        QVERIFY(!result.wrote);
        QCOMPARE(transport.writes, 0);
    }

    void coordinatorPrepareRaceKeepsSingleWinner()
    {
        FakeManifestServer server;
        FakeManifestTransport first(&server);
        FakeManifestTransport second(&server);
        CutoverManifestCoordinator coordinator(&first, policy());
        const CutoverSpec firstSpec =
            spec(8, 9, 2, 3, u"cutover-a"_s, { u"dev-a"_s, u"dev-b"_s });
        const CutoverSpec secondSpec =
            spec(8, 9, 2, 3, u"cutover-b"_s, { u"dev-a"_s, u"dev-b"_s });
        const QByteArray secondBytes = encodedManifest(secondSpec, Cutover::State::Prepared);
        first.beforeCreate = [&] { (void)second.createIfAbsent(secondBytes); };

        const auto result = coordinator.prepare(firstSpec);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Conflict);
        QVERIFY(!result.wrote);
        QCOMPARE(server.successfulCreates, 1);
        QCOMPARE(first.writes, 1);
        QCOMPARE(second.writes, 1);
        QCOMPARE(server.data, secondBytes);
    }

    void coordinatorPrepareRaceWithIdenticalSpecIsIdempotent()
    {
        FakeManifestServer server;
        FakeManifestTransport first(&server);
        FakeManifestTransport second(&server);
        CutoverManifestCoordinator coordinator(&first, policy());
        const CutoverSpec candidate = spec(8, 9, 2, 3);
        const QByteArray bytes = encodedManifest(candidate, Cutover::State::Prepared);
        first.beforeCreate = [&] { (void)second.createIfAbsent(bytes); };

        const auto result = coordinator.prepare(candidate);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Prepared);
        QVERIFY(!result.wrote);
        QCOMPARE(server.successfulCreates, 1);
        QCOMPARE(first.writes, 1);
        QCOMPARE(second.writes, 1);
        QCOMPARE(server.data, bytes);
    }

    void coordinatorCommitRaceKeepsSingleWinner()
    {
        FakeManifestServer server;
        const CutoverSpec candidate = spec(8, 9, 2, 3);
        server.seed(encodedManifest(candidate, Cutover::State::Prepared));
        FakeManifestTransport first(&server);
        FakeManifestTransport second(&server);
        CutoverManifestCoordinator coordinator(&first, policy());
        const QByteArray committed = encodedManifest(candidate, Cutover::State::Committed);
        first.beforeReplace = [&] { (void)second.replaceIfRevision(committed, server.revision); };

        const auto result = coordinator.commit(candidate);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Committed);
        QVERIFY(!result.wrote);
        QCOMPARE(server.successfulReplaces, 1);
        QCOMPARE(first.writes, 1);
        QCOMPARE(second.writes, 1);
        QCOMPARE(server.data, committed);
    }

    void coordinatorCommitRaceWithDifferentSpecIsConflict()
    {
        FakeManifestServer server;
        const CutoverSpec firstSpec =
            spec(8, 9, 2, 3, u"cutover-a"_s, { u"dev-a"_s, u"dev-b"_s });
        const CutoverSpec secondSpec =
            spec(8, 9, 2, 3, u"cutover-b"_s, { u"dev-a"_s, u"dev-b"_s });
        server.seed(encodedManifest(firstSpec, Cutover::State::Prepared));
        FakeManifestTransport first(&server);
        FakeManifestTransport second(&server);
        CutoverManifestCoordinator coordinator(&first, policy());
        const QByteArray secondCommitted = encodedManifest(secondSpec, Cutover::State::Committed);
        first.beforeReplace = [&] { (void)second.replaceIfRevision(secondCommitted, server.revision); };

        const auto result = coordinator.commit(firstSpec);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Conflict);
        QVERIFY(!result.wrote);
        QCOMPARE(server.successfulReplaces, 1);
        QCOMPARE(first.writes, 1);
        QCOMPARE(second.writes, 1);
        QCOMPARE(server.data, secondCommitted);
    }

    void coordinatorCommitConflictOnPreparedDoesNotRetry()
    {
        FakeManifestServer server;
        const CutoverSpec candidate = spec(8, 9, 2, 3);
        const QByteArray prepared = encodedManifest(candidate, Cutover::State::Prepared);
        server.seed(prepared);
        FakeManifestTransport first(&server);
        FakeManifestTransport second(&server);
        CutoverManifestCoordinator coordinator(&first, policy());
        first.beforeReplace = [&] { (void)second.replaceIfRevision(prepared, server.revision); };

        const auto result = coordinator.commit(candidate);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Conflict);
        QVERIFY(!result.wrote);
        QCOMPARE(server.successfulReplaces, 1);
        QCOMPARE(first.writes, 1);
        QCOMPARE(second.writes, 1);
        QCOMPARE(server.data, prepared);
        const auto decoded = CutoverManifestCodec::decode(server.data, policy());
        QVERIFY(decoded.loaded());
        QCOMPARE(decoded.manifest.state, Cutover::State::Prepared);
    }

    void coordinatorLostCreateResponseStored()
    {
        FakeManifestServer server;
        FakeManifestTransport transport(&server);
        transport.failNextCreateAfterApply = true;
        CutoverManifestCoordinator coordinator(&transport, policy());
        const CutoverSpec candidate = spec(8, 9, 2, 3);

        const auto result = coordinator.prepare(candidate);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Prepared);
        QVERIFY(!result.wrote);
        QCOMPARE(transport.writes, 1);
        QCOMPARE(server.successfulCreates, 1);
        const auto decoded = CutoverManifestCodec::decode(server.data, policy());
        QVERIFY(decoded.loaded());
        QCOMPARE(decoded.manifest.state, Cutover::State::Prepared);
    }

    void coordinatorLostCreateResponseNotStored()
    {
        FakeManifestServer server;
        FakeManifestTransport transport(&server);
        transport.failNextCreate = true;
        CutoverManifestCoordinator coordinator(&transport, policy());

        const auto result = coordinator.prepare(spec(8, 9, 2, 3));
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Unavailable);
        QVERIFY(!result.wrote);
        QCOMPARE(transport.writes, 1);
        QVERIFY(!server.present);
        QCOMPARE(server.successfulCreates, 0);
    }

    void coordinatorLostCommitResponseStored()
    {
        FakeManifestServer server;
        const CutoverSpec candidate = spec(8, 9, 2, 3);
        server.seed(encodedManifest(candidate, Cutover::State::Prepared));
        FakeManifestTransport transport(&server);
        transport.failNextReplaceAfterApply = true;
        CutoverManifestCoordinator coordinator(&transport, policy());

        const auto result = coordinator.commit(candidate);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Committed);
        QVERIFY(!result.wrote);
        QCOMPARE(transport.writes, 1);
        QCOMPARE(server.successfulReplaces, 1);
        const auto decoded = CutoverManifestCodec::decode(server.data, policy());
        QVERIFY(decoded.loaded());
        QCOMPARE(decoded.manifest.state, Cutover::State::Committed);
    }

    void coordinatorLostCommitResponseNotStored()
    {
        FakeManifestServer server;
        const CutoverSpec candidate = spec(8, 9, 2, 3);
        const QByteArray prepared = encodedManifest(candidate, Cutover::State::Prepared);
        server.seed(prepared);
        FakeManifestTransport transport(&server);
        transport.failNextReplace = true;
        CutoverManifestCoordinator coordinator(&transport, policy());

        const auto result = coordinator.commit(candidate);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Conflict);
        QVERIFY(!result.wrote);
        QCOMPARE(transport.writes, 1);
        QCOMPARE(server.successfulReplaces, 0);
        QCOMPARE(server.data, prepared);
    }

    void coordinatorReadBackUnavailableIsNotSuccess()
    {
        const CutoverSpec candidate = spec(8, 9, 2, 3);

        FakeManifestServer prepareServer;
        FakeManifestTransport prepareTransport(&prepareServer);
        prepareTransport.failReadAfterWrite = true;
        CutoverManifestCoordinator prepareCoordinator(&prepareTransport, policy());
        const auto prepared = prepareCoordinator.prepare(candidate);
        QCOMPARE(prepared.outcome, CutoverManifestCoordinator::Outcome::Unavailable);
        QVERIFY(!prepared.wrote);
        QCOMPARE(prepareTransport.writes, 1);
        QVERIFY(prepareServer.present);

        FakeManifestTransport prepareRetryTransport(&prepareServer);
        CutoverManifestCoordinator prepareRetryCoordinator(&prepareRetryTransport, policy());
        const auto preparedRetry = prepareRetryCoordinator.prepare(candidate);
        QCOMPARE(preparedRetry.outcome, CutoverManifestCoordinator::Outcome::Prepared);
        QVERIFY(!preparedRetry.wrote);
        QCOMPARE(prepareRetryTransport.writes, 0);

        FakeManifestServer commitServer;
        commitServer.seed(encodedManifest(candidate, Cutover::State::Prepared));
        FakeManifestTransport commitTransport(&commitServer);
        commitTransport.failReadAfterWrite = true;
        CutoverManifestCoordinator commitCoordinator(&commitTransport, policy());
        const auto committed = commitCoordinator.commit(candidate);
        QCOMPARE(committed.outcome, CutoverManifestCoordinator::Outcome::Unavailable);
        QVERIFY(!committed.wrote);
        QCOMPARE(commitTransport.writes, 1);

        FakeManifestTransport commitRetryTransport(&commitServer);
        CutoverManifestCoordinator commitRetryCoordinator(&commitRetryTransport, policy());
        const auto committedRetry = commitRetryCoordinator.commit(candidate);
        QCOMPARE(committedRetry.outcome, CutoverManifestCoordinator::Outcome::Committed);
        QVERIFY(!committedRetry.wrote);
        QCOMPARE(commitRetryTransport.writes, 0);
    }

    void coordinatorUnavailableTransportDoesNotWrite()
    {
        FakeManifestServer server;
        server.available = false;
        FakeManifestTransport transport(&server);
        CutoverManifestCoordinator coordinator(&transport, policy());

        const auto prepared = coordinator.prepare(spec(8, 9, 2, 3));
        QCOMPARE(prepared.outcome, CutoverManifestCoordinator::Outcome::Unavailable);
        const auto committed = coordinator.commit(spec(8, 9, 2, 3));
        QCOMPARE(committed.outcome, CutoverManifestCoordinator::Outcome::Unavailable);
        QCOMPARE(transport.writes, 0);
    }

    void coordinatorMissingRevisionPreventsWrite()
    {
        FakeManifestServer server;
        const CutoverSpec candidate = spec(8, 9, 2, 3);
        server.seed(encodedManifest(candidate, Cutover::State::Prepared));
        server.revision.clear();
        FakeManifestTransport transport(&server);
        CutoverManifestCoordinator coordinator(&transport, policy());
        const QByteArray before = server.data;

        const auto prepared = coordinator.prepare(candidate);
        QCOMPARE(prepared.outcome, CutoverManifestCoordinator::Outcome::Unavailable);
        const auto committed = coordinator.commit(candidate);
        QCOMPARE(committed.outcome, CutoverManifestCoordinator::Outcome::Unavailable);
        QCOMPARE(transport.writes, 0);
        QCOMPARE(server.data, before);
    }

    void coordinatorUnconfirmedWriteIsNotSuccess()
    {
        const CutoverSpec candidate = spec(8, 9, 2, 3);

        FakeManifestServer prepareServer;
        FakeManifestTransport prepareTransport(&prepareServer);
        prepareTransport.reportWrittenWithoutApplyingCreate = true;
        CutoverManifestCoordinator prepareCoordinator(&prepareTransport, policy());
        const auto prepared = prepareCoordinator.prepare(candidate);
        QCOMPARE(prepared.outcome, CutoverManifestCoordinator::Outcome::Unavailable);
        QVERIFY(!prepared.wrote);
        QCOMPARE(prepareTransport.writes, 1);
        QVERIFY(!prepareServer.present);

        FakeManifestServer commitServer;
        commitServer.seed(encodedManifest(candidate, Cutover::State::Prepared));
        FakeManifestTransport commitTransport(&commitServer);
        commitTransport.reportWrittenWithoutApplyingReplace = true;
        CutoverManifestCoordinator commitCoordinator(&commitTransport, policy());
        const auto committed = commitCoordinator.commit(candidate);
        QCOMPARE(committed.outcome, CutoverManifestCoordinator::Outcome::Conflict);
        QVERIFY(!committed.wrote);
        QCOMPARE(commitTransport.writes, 1);
        const auto decoded = CutoverManifestCodec::decode(commitServer.data, policy());
        QVERIFY(decoded.loaded());
        QCOMPARE(decoded.manifest.state, Cutover::State::Prepared);
    }
};

QTEST_GUILESS_MAIN(TestCutover)

#include "tst_cutover.moc"
