// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "FolderSync.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSysInfo>

#include <algorithm>
#include <limits>

#include "Crypto.h"
#include "Database.h"
#include "Ids.h"
#include "Schema.h"
#include "Store.h"
#include "TakeOver.h"

using namespace Qt::StringLiterals;

namespace Qupil {

// ---------------------------------------------------------------------------- format

namespace SyncFormat {

/*
    Version 2: {"v":2,"changes":[[device, seq, ms, counter, entity, id, {field: value, …}], …]}
    Version 1 (until October 2026): one field per change,
    [device, seq, "<ms>.<counter>.<device>", entity, id, field, "[value]"]
    Version 3 (separate, not yet used by FolderSync/Wi-Fi):
    {"v":3,"changes":[[device, seq, ms, counter, entity, id, fields, schema], …]}
*/
QByteArray encode(const QList<Change> &changes)
{
    QJsonArray list;
    for (const Change &c : changes) {
        list.append(QJsonArray { c.origin, double(c.seq), double(c.time >> 16), double(c.time & 0xFFFF), c.entity,
                                 c.rowId, QJsonObject::fromVariantMap(c.fields) });
    }
    const QJsonObject root { { u"v"_s, Version }, { u"changes"_s, list } };
    return qCompress(QJsonDocument(root).toJson(QJsonDocument::Compact), 6);
}

std::optional<QList<Change>> decode(const QByteArray &data, int *version)
{
    const QByteArray json = qUncompress(data);
    if (json.isEmpty())
        return std::nullopt;
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject())
        return std::nullopt;
    const int v = doc.object().value(u"v"_s).toInt();
    if (version)
        *version = v;
    if (v != 1 && v != Version)
        return std::nullopt;
    QList<Change> out;
    for (const QJsonValue &item : doc.object().value(u"changes"_s).toArray()) {
        const QJsonArray a = item.toArray();
        if (a.size() != 7)
            return std::nullopt;
        Change c;
        c.origin = a.at(0).toString();
        c.seq = qint64(a.at(1).toDouble());
        if (v == 1) {
            if (!HybridClock::parse(a.at(2).toString(), &c.time))
                return std::nullopt;
            c.entity = a.at(3).toString();
            c.rowId = a.at(4).toString();
            c.fields.insert(a.at(5).toString(), Store::decodeValue(a.at(6).toString()));
        } else {
            if (!a.at(6).isObject())
                return std::nullopt;
            c.time = HybridClock::make(qint64(a.at(2).toDouble()), a.at(3).toInt());
            c.entity = a.at(4).toString();
            c.rowId = a.at(5).toString();
            c.fields = a.at(6).toObject().toVariantMap();
        }
        out.append(c);
    }
    return out;
}

QByteArray encodeV3(const QList<Change> &changes)
{
    QJsonArray list;
    for (const Change &c : changes) {
        if (c.schema != Change::SchemaUnknown && c.schema < 1)
            return {};
        const QJsonValue schema = c.schema == Change::SchemaUnknown ? QJsonValue(QJsonValue::Null)
                                                                    : QJsonValue(double(c.schema));
        list.append(QJsonArray { c.origin, double(c.seq), double(c.time >> 16), double(c.time & 0xFFFF), c.entity,
                                 c.rowId, QJsonObject::fromVariantMap(c.fields), schema });
    }
    const QJsonObject root { { u"v"_s, Version3 }, { u"changes"_s, list } };
    return qCompress(QJsonDocument(root).toJson(QJsonDocument::Compact), 6);
}

std::optional<QList<Change>> decodeV3(const QByteArray &data, int *version)
{
    const QByteArray json = qUncompress(data);
    if (json.isEmpty())
        return std::nullopt;
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject())
        return std::nullopt;
    const int v = doc.object().value(u"v"_s).toInt();
    if (version)
        *version = v;
    if (v != Version3 || !doc.object().value(u"changes"_s).isArray())
        return std::nullopt;
    QList<Change> out;
    for (const QJsonValue &item : doc.object().value(u"changes"_s).toArray()) {
        const QJsonArray a = item.toArray();
        if (a.size() != 8 || !a.at(6).isObject())
            return std::nullopt;
        int schema = Change::SchemaUnknown;
        if (!a.at(7).isNull()) {
            if (!a.at(7).isDouble())
                return std::nullopt;
            const double raw = a.at(7).toDouble();
            if (raw < 1 || raw > double(std::numeric_limits<int>::max()) || raw != double(int(raw)))
                return std::nullopt;
            schema = int(raw);
        }
        Change c;
        c.origin = a.at(0).toString();
        c.seq = qint64(a.at(1).toDouble());
        c.time = HybridClock::make(qint64(a.at(2).toDouble()), a.at(3).toInt());
        c.entity = a.at(4).toString();
        c.rowId = a.at(5).toString();
        c.fields = a.at(6).toObject().toVariantMap();
        c.schema = schema;
        out.append(c);
    }
    return out;
}

} // namespace SyncFormat

// ---------------------------------------------------------------------------- folder sync

namespace {

const QByteArray kCheckText = "qupil-sync-key";
const QByteArray kCheckAd = "qupil-key-check";
const QByteArray kDeviceAd = "qupil-device";

struct Batch
{
    QString name;
    qint64 first = 0;
    qint64 last = 0;
};

//! "000000000001-000000002000.bin"
std::optional<Batch> parseBatch(const QString &name)
{
    static const QRegularExpression pattern(u"^(\\d{12})-(\\d{12})\\.bin$"_s);
    const auto m = pattern.match(name);
    if (!m.hasMatch())
        return std::nullopt;
    return Batch { name, m.captured(1).toLongLong(), m.captured(2).toLongLong() };
}

QString batchName(qint64 first, qint64 last)
{
    return u"%1-%2.bin"_s.arg(first, 12, 10, QLatin1Char('0')).arg(last, 12, 10, QLatin1Char('0'));
}

} // namespace

FolderSync::FolderSync(Store *store, RemoteFolder *remote, const QString &root)
    : m_store(store)
    , m_remote(remote)
    , m_root(root)
{
}

bool FolderSync::fail(const QString &message)
{
    m_error = message;
    return false;
}

QString FolderSync::path(const QString &relative) const
{
    return relative.isEmpty() ? m_root : m_root + u'/' + relative;
}

std::optional<bool> FolderSync::isSetUp()
{
    const auto files = m_remote->list(m_root);
    if (!files) {
        m_error = m_remote->lastError();
        return std::nullopt;
    }
    return files->contains(u"key.json"_s);
}

std::optional<QStringList> FolderSync::origins()
{
    const auto entries = m_remote->list(path(u"changes"_s));
    if (!entries) {
        m_error = m_remote->lastError();
        return std::nullopt;
    }
    QStringList out;
    for (const QString &entry : *entries)
        if (entry.endsWith(u'/'))
            out << entry.chopped(1);
    return out;
}

FolderSync::Loaded FolderSync::loadInto(const QString &path, RemoteFolder *remote, const QByteArray &key,
                                        const QString &deviceName, const QString &app, const QString &root)
{
    Loaded out;
    TakeOver::removeDatabaseFiles(path);   // nothing of an earlier attempt
    if (QFileInfo::exists(path)) {
        out.error = u"%1 could not be removed"_s.arg(path);
        return out;   // never load into what is left of an earlier attempt
    }
    QDir().mkpath(QFileInfo(path).path());
    {
        Database db;
        if (!db.open(path, &out.error)) {
            TakeOver::removeDatabaseFiles(path);   // nothing of a database that did not open
            return out;
        }
        Store store(&db);
        FolderSync sync(&store, remote, root);
        sync.setAppVersion(app);
        sync.m_readOnly = true;
        Stats stats;
        out.status = sync.run(key, deviceName, &stats);
        out.applied = stats.applied;
        // Default lists alone (the first device of a folder writes them at once) are no data:
        // replacing a full device by them would empty it – the same measure as "has data here"
        out.hasData = out.status == Status::Ok && !db.isEmpty();
        // Not empty, only not to be read by this Qupil (OP-75)
        if (out.status == Status::Ok && !out.hasData && store.heldBack() > 0)
            out.status = Status::Outdated;
        out.error = sync.error();
        db.close();
    }
    if (!out.complete())
        TakeOver::removeDatabaseFiles(path);   // the device's data stay as they are
    return out;
}

//! Empty, no JSON or without the parts every key file has: opens for no password, like one that
//! is gone (fresh check of round 4, OP-85). A newer format may hold other parts: not broken
static bool brokenKeyFile(const QByteArray &file)
{
    const QJsonObject info = QJsonDocument::fromJson(file).object();
    if (info.value(u"v"_s).toInt() > 1)
        return false;
    // The check is sealed: nonce (24) and MAC (16) come before the text
    return QByteArray::fromBase64(info.value(u"salt"_s).toString().toLatin1()).size() < Crypto::SaltSize
           || QByteArray::fromBase64(info.value(u"check"_s).toString().toLatin1()).size() <= 24 + 16;
}

QByteArray FolderSync::unlock(const QString &password, Status *status, Want want)
{
    *status = Status::Failed;
    if (want != Want::Existing && !m_remote->makeFolder(m_root)) {
        fail(m_remote->lastError());
        return {};
    }
    const auto existing = m_remote->read(path(u"key.json"_s));
    const bool broken = existing && brokenKeyFile(*existing);
    if (existing && !broken && want == Want::New) {
        fail(u"key.json is there"_s);
        *status = Status::AlreadyThere;
        return {};
    }
    if (existing && !broken) {
        const QJsonObject info = QJsonDocument::fromJson(*existing).object();
        const QByteArray salt = QByteArray::fromBase64(info.value(u"salt"_s).toString().toLatin1());
        Crypto::KdfParams params;
        params.memoryKiB = info.value(u"memoryKiB"_s).toInt(params.memoryKiB);
        params.passes = info.value(u"passes"_s).toInt(params.passes);
        QByteArray key = Crypto::deriveKey(password, salt, params);
        const auto check = Crypto::open(key, QByteArray::fromBase64(info.value(u"check"_s).toString().toLatin1()), kCheckAd);
        if (!check || *check != kCheckText) {
            Crypto::wipe(key);
            *status = Status::WrongPassword;
            return {};
        }
        *status = Status::Ok;
        return key;
    }
    if (!broken && !m_remote->lastErrorWasNotFound()) {
        fail(m_remote->lastError());
        return {};
    }
    if (want == Want::Existing) {
        fail(u"key.json missing"_s);
        *status = Status::NoPassword;
        return {};
    }

    // Data without its key file (deleted on the server): encrypted with a key nobody has any more.
    // It is kept as it is under a new name; a new key never comes on top of it (review round 4).
    // The list decides: another device may have set up the folder since the look at the file
    const auto entries = m_remote->list(m_root);
    if (!entries) {
        fail(m_remote->lastError());
        return {};
    }
    if (!broken && entries->contains(u"key.json"_s)) {
        fail(u"key.json is there"_s);
        *status = Status::AlreadyThere;
        return {};
    }
    if (broken || entries->contains(u"changes/"_s) || entries->contains(u"devices/"_s)) {
        m_keptAs = moveAside();
        if (m_keptAs.isEmpty())
            return {};
        if (!m_remote->makeFolder(m_root)) {
            fail(m_remote->lastError());
            return {};
        }
    }

    // First device: set up the folder for this password
    const QByteArray salt = Crypto::randomBytes(Crypto::SaltSize);
    const Crypto::KdfParams params;
    QByteArray key = Crypto::deriveKey(password, salt, params);
    const QJsonObject info {
        { u"v"_s, 1 }, { u"kdf"_s, u"argon2id"_s }, { u"memoryKiB"_s, params.memoryKiB }, { u"passes"_s, params.passes },
        { u"salt"_s, QString::fromLatin1(salt.toBase64()) },
        { u"check"_s, QString::fromLatin1(Crypto::seal(key, kCheckText, kCheckAd).toBase64()) },
        { u"created"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODate) },
    };
    // Never over a key file that appeared meanwhile: what is encrypted with it could not be read
    // any more
    const QByteArray keyFile = QJsonDocument(info).toJson();
    if (!m_remote->create(path(u"key.json"_s), keyFile)) {
        const bool there = m_remote->lastErrorWasThere();
        fail(m_remote->lastError());
        // Written, only the answer got lost (or it was sent twice): then the file is this one
        if (m_remote->read(path(u"key.json"_s)) == keyFile) {
            *status = Status::Ok;
            return key;
        }
        Crypto::wipe(key);
        if (there)
            *status = Status::AlreadyThere;
        return {};
    }
    *status = Status::Ok;
    return key;
}

QString FolderSync::moveAside()
{
    const QString aside = m_root + u'-' + QDateTime::currentDateTime().toString(u"yyyy-MM-dd-HHmmss"_s);
    if (m_remote->move(m_root, aside))
        return aside;
    fail(m_remote->lastError());
    return {};
}

QByteArray FolderSync::startOver(const QString &password, Status *status)
{
    *status = Status::Failed;
    const auto setUp = isSetUp();
    if (!setUp)
        return {};
    if (*setUp) {
        m_keptAs = moveAside();   // told also when the set-up fails after it (OP-86)
        if (m_keptAs.isEmpty())
            return {};
        m_keptByStartingOver = true;
    }
    return unlock(password, status, Want::New);
}

FolderSync::Status FolderSync::checkKey(const QByteArray &key)
{
    const auto info = m_remote->read(path(u"key.json"_s));
    if (!info) {
        if (m_remote->lastErrorWasNotFound())
            return fail(u"key.json missing"_s), Status::NoPassword;
        return fail(m_remote->lastError()), Status::Failed;
    }
    if (brokenKeyFile(*info))
        return fail(u"key.json is broken"_s), Status::NoPassword;
    const QJsonObject o = QJsonDocument::fromJson(*info).object();
    const auto check = Crypto::open(key, QByteArray::fromBase64(o.value(u"check"_s).toString().toLatin1()), kCheckAd);
    if (!check || *check != kCheckText)
        return fail(u"The sync password was changed"_s), Status::WrongPassword;
    return Status::Ok;
}

FolderSync::Status FolderSync::run(const QByteArray &key, const QString &deviceName, Stats *stats)
{
    Stats local;
    Stats &s = stats ? *stats : local;
    Database *db = m_store->database();
    const QString me = db->deviceId();
    if (!db->isSettled())
        return fail(u"the device id could not be changed"_s), Status::Failed;

    // Never write into a folder that belongs to another password
    if (const Status keyStatus = checkKey(key); keyStatus != Status::Ok)
        return keyStatus;

    for (const QString &folder : { u"devices"_s, u"changes"_s }) {
        if (!m_readOnly && !m_remote->makeFolder(path(folder)))
            return fail(m_remote->lastError()), Status::Failed;
    }

    // What is in the folder: per device (origin) the covered sequence range
    const auto origins = m_remote->list(path(u"changes"_s));
    if (!origins)
        return fail(m_remote->lastError()), Status::Failed;
    QHash<QString, QList<Batch>> remote;
    for (const QString &entry : *origins) {
        if (!entry.endsWith(u'/'))
            continue;
        const QString origin = entry.chopped(1);
        const auto files = m_remote->list(path(u"changes/"_s + origin));
        if (!files)
            return fail(m_remote->lastError()), Status::Failed;
        QList<Batch> batches;
        for (const QString &f : *files)
            if (const auto b = parseBatch(f))
                batches << *b;
        std::sort(batches.begin(), batches.end(), [](const Batch &a, const Batch &b) { return a.first < b.first; });
        remote.insert(origin, batches);
    }
    auto remoteMax = [&remote](const QString &origin) {
        qint64 max = 0;
        for (const Batch &b : remote.value(origin))
            max = std::max(max, b.last);
        return max;
    };

    // 1. Download what is new for us (before uploading, so relayed changes are complete)
    m_store->beginSync();
    const VersionVector known = m_store->versionVector();
    bool oldFormat = false;
    for (auto it = remote.cbegin(); it != remote.cend(); ++it) {
        const qint64 have = known.value(it.key(), 0);
        for (const Batch &b : it.value()) {
            if (b.last <= have)
                continue;
            const QString file = u"changes/"_s + it.key() + u'/' + b.name;
            const auto sealed = m_remote->read(path(file));
            if (!sealed)
                return fail(m_remote->lastError()), Status::Failed;
            const auto plain = Crypto::open(key, *sealed, (it.key() + u'/' + b.name).toUtf8());
            if (!plain)
                return fail(u"Could not decrypt %1"_s.arg(file)), Status::WrongPassword;
            int version = 0;
            const auto changes = SyncFormat::decode(*plain, &version);
            if (!changes) {
                if (version > SyncFormat::Version)
                    return fail(u"%1 comes from a newer version of Qupil"_s.arg(file)), Status::Outdated;
                return fail(u"Unreadable sync file %1"_s.arg(file)), Status::Failed;
            }
            oldFormat = oldFormat || version < SyncFormat::Version;
            const int applied = m_store->applyRemote(*changes);
            if (applied < 0)
                return fail(m_store->lastError()), Status::Failed;
            s.downloaded += int(changes->size());
            s.applied += applied;
            for (const Change &c : *changes)
                s.maxTime = std::max(s.maxTime, c.time);
        }
    }
    // Files of older versions bring one change per field: compact them like an updated database
    if (oldFormat && !db->compactChangeLog(&m_error))
        return Status::Failed;

    s.broughtBack = m_store->bringBackHidden();   // all of the folder is known here now

    if (m_readOnly)
        return Status::Ok;   // loadInto: only what is in the folder, nothing of its own into it

    // 2. Upload every change the folder does not have yet – ours and those we got
    //    from other devices by Wi-Fi, so devices that only use the folder get them too
    const VersionVector mine = m_store->versionVector();
    for (auto it = mine.cbegin(); it != mine.cend(); ++it) {
        const QString origin = it.key();
        qint64 covered = remoteMax(origin);
        if (it.value() <= covered)
            continue;
        if (!m_remote->makeFolder(path(u"changes/"_s + origin)))
            return fail(m_remote->lastError()), Status::Failed;
        while (covered < it.value()) {
            const QList<Change> batch = m_store->changesOf(origin, covered, BatchSize);
            if (batch.isEmpty())   // not all of it is in the folder: never told as done
                return fail(u"changes could not be read"_s), Status::Failed;
            const QString name = batchName(batch.first().seq, batch.last().seq);
            const QByteArray sealed = Crypto::seal(key, SyncFormat::encode(batch), (origin + u'/' + name).toUtf8());
            if (!m_remote->write(path(u"changes/"_s + origin + u'/' + name), sealed))
                return fail(m_remote->lastError()), Status::Failed;
            s.uploaded += int(batch.size());
            covered = batch.last().seq;
        }
    }

    // 3. Who else syncs here, with which Qupil (a device that is behind shows less: tell it)
    const QJsonObject device {
        { u"id"_s, me }, { u"name"_s, deviceName }, { u"platform"_s, QSysInfo::prettyProductName() },
        { u"lastSync"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODate) },
        { u"app"_s, m_app }, { u"schema"_s, Schema::Version }, { u"format"_s, SyncFormat::Version },
    };
    if (!m_remote->write(path(u"devices/"_s + me + u".bin"_s),
                         Crypto::seal(key, QJsonDocument(device).toJson(QJsonDocument::Compact), kDeviceAd)))
        return fail(m_remote->lastError()), Status::Failed;
    // Device files of ids no longer in use (this device's earlier ones, removed by hand)
    for (const QString &id : std::as_const(m_removeDevices)) {
        if (id.isEmpty() || id == me || id.contains(u'/'))
            continue;
        if (m_remote->remove(path(u"devices/"_s + id + u".bin"_s)))
            s.removedDevices << id;
    }
    if (const auto devices = m_remote->list(path(u"devices"_s))) {
        for (const QString &f : *devices) {
            if (!f.endsWith(u".bin"_s) || f == me + u".bin"_s)
                continue;
            if (const auto sealed = m_remote->read(path(u"devices/"_s + f))) {
                if (const auto plain = Crypto::open(key, *sealed, kDeviceAd)) {
                    const QJsonObject o = QJsonDocument::fromJson(*plain).object();
                    s.devices << Device { o.value(u"id"_s).toString(f.chopped(4)), o.value(u"name"_s).toString(),
                                          o.value(u"platform"_s).toString(), o.value(u"app"_s).toString(),
                                          o.value(u"lastSync"_s).toString(),
                                          o.contains(u"schema"_s) ? o.value(u"schema"_s).toInt() : -1 };
                }
            }
        }
    }
    return Status::Ok;
}

} // namespace Qupil
