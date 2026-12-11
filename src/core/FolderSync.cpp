// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "FolderSync.h"

#include <QDateTime>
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
#include "LegacySyncGuard.h"
#include "Schema.h"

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
const QString kStoreFile = QStringLiteral("store.json");
const QString kDirMarker = QStringLiteral(".qupil-store");
constexpr int kStoreLayoutVersion = 1;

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

QString FolderSync::dataPath(const QString &relative) const
{
    return m_streamPrefix.isEmpty() ? path(relative) : path(m_streamPrefix + u'/' + relative);
}

bool FolderSync::setStreamPrefix(const QString &prefix)
{
    QString clean = prefix;
    while (clean.endsWith(u'/'))
        clean.chop(1);
    if (clean.isEmpty() || clean.startsWith(u'/') || clean.contains(u".."_s) || clean.contains(u'\\')
        || clean.contains(u"//"_s)) {
        m_streamPrefix.clear();
        return prefix.isEmpty();
    }
    for (const QString &part : clean.split(u'/'))
        if (part.isEmpty() || part == u"."_s)
            return false;
    m_streamPrefix = clean;
    return true;
}

bool FolderSync::ensureFolder(const QString &relative)
{
    QString current = m_root;
    if (!m_remote->makeFolder(current))
        return fail(m_remote->lastError());
    for (const QString &part : relative.split(u'/', Qt::SkipEmptyParts)) {
        current += u'/' + part;
        if (!m_remote->makeFolder(current))
            return fail(m_remote->lastError());
    }
    return true;
}

bool FolderSync::createStoreLayout(QString *error)
{
    if (!ensureFolder(u"changes"_s) || !ensureFolder(u"devices"_s)) {
        if (error)
            *error = m_error;
        return false;
    }
    const auto writeMarker = [this](const QString &dir) {
        const QJsonObject marker { { u"v"_s, kStoreLayoutVersion }, { u"dir"_s, dir } };
        return m_remote->write(path(dir + u'/' + kDirMarker),
                               QJsonDocument(marker).toJson(QJsonDocument::Compact));
    };
    if (!writeMarker(u"changes"_s) || !writeMarker(u"devices"_s)) {
        if (error)
            *error = m_remote->lastError();
        return false;
    }
    const QJsonObject store {
        { u"v"_s, kStoreLayoutVersion },
        { u"layout"_s, kStoreLayoutVersion },
        { u"created"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODate) },
    };
    if (!m_remote->write(path(kStoreFile), QJsonDocument(store).toJson(QJsonDocument::Compact))) {
        if (error)
            *error = m_remote->lastError();
        return false;
    }
    return true;
}

FolderSync::StoreLayoutState FolderSync::checkStoreLayout(QString *error)
{
    const auto storeBytes = m_remote->read(path(kStoreFile));
    if (!storeBytes) {
        if (m_remote->lastErrorWasNotFound())
            return StoreLayoutState::Missing;
        if (error)
            *error = m_remote->lastError();
        return StoreLayoutState::Error;
    }
    QJsonParseError parseError;
    const QJsonDocument store = QJsonDocument::fromJson(*storeBytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !store.isObject()
        || store.object().value(u"v"_s).toInt() != kStoreLayoutVersion
        || store.object().value(u"layout"_s).toInt() != kStoreLayoutVersion) {
        if (error)
            *error = u"The sync folder layout marker is unreadable"_s;
        return StoreLayoutState::Damaged;
    }
    for (const QString &dir : { u"changes"_s, u"devices"_s }) {
        const auto markerBytes = m_remote->read(path(dir + u'/' + kDirMarker));
        if (!markerBytes) {
            if (m_remote->lastErrorWasNotFound()) {
                if (error)
                    *error = u"The sync folder is incomplete: %1 is missing"_s.arg(dir);
                return StoreLayoutState::Damaged;
            }
            if (error)
                *error = m_remote->lastError();
            return StoreLayoutState::Error;
        }
        const QJsonDocument marker = QJsonDocument::fromJson(*markerBytes, &parseError);
        if (parseError.error != QJsonParseError::NoError || !marker.isObject()
            || marker.object().value(u"v"_s).toInt() != kStoreLayoutVersion
            || marker.object().value(u"dir"_s).toString() != dir) {
            if (error)
                *error = u"The sync folder layout marker for %1 is unreadable"_s.arg(dir);
            return StoreLayoutState::Damaged;
        }
    }
    return StoreLayoutState::Present;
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
    const auto entries = m_remote->list(dataPath(u"changes"_s));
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

QByteArray FolderSync::unlock(const QString &password, Status *status)
{
    *status = Status::Failed;
    // Setting up or unlocking a folder writes key.json on the remote. A
    // protected or inconsistent local database must not reach that path.
    if (!m_store || !m_store->database()) {
        fail(u"The local database is not available"_s);
        return {};
    }
    const LegacySyncGuard::Result guard = LegacySyncGuard::check(*m_store->database());
    if (!guard.allowed()) {
        fail(guard.error);
        *status = guard.status == LegacySyncGuard::Status::Protected ? Status::V9Protected : Status::Failed;
        return {};
    }
    if (!m_remote->makeFolder(m_root)) {
        fail(m_remote->lastError());
        return {};
    }
    const auto existing = m_remote->read(path(u"key.json"_s));
    if (existing) {
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(*existing, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            fail(u"The sync folder key.json is unreadable"_s);
            *status = Status::Damaged;
            return {};
        }
        const QJsonObject info = document.object();
        const QByteArray salt = QByteArray::fromBase64(info.value(u"salt"_s).toString().toLatin1());
        const QByteArray sealedCheck = QByteArray::fromBase64(info.value(u"check"_s).toString().toLatin1());
        if (salt.size() != Crypto::SaltSize || sealedCheck.size() < 24 + 16) {
            fail(u"The sync folder key.json is incomplete"_s);
            *status = Status::Damaged;
            return {};
        }
        Crypto::KdfParams params;
        params.memoryKiB = info.value(u"memoryKiB"_s).toInt(params.memoryKiB);
        params.passes = info.value(u"passes"_s).toInt(params.passes);
        QByteArray key = Crypto::deriveKey(password, salt, params);
        const auto check = Crypto::open(key, sealedCheck, kCheckAd);
        if (!check || *check != kCheckText) {
            Crypto::wipe(key);
            *status = Status::WrongPassword;
            return {};
        }
        *status = Status::Ok;
        return key;
    }
    if (!m_remote->lastErrorWasNotFound()) {
        fail(m_remote->lastError());
        return {};
    }

    // A folder without key.json is only a new store when it is completely
    // empty. Anything else is an incomplete or damaged store; creating a new
    // key here would silently turn it into a fresh, empty exchange area.
    const auto entries = m_remote->list(m_root);
    if (!entries) {
        fail(m_remote->lastError());
        return {};
    }
    if (!entries->isEmpty()) {
        fail(u"The sync folder has data but no key.json"_s);
        *status = Status::Damaged;
        return {};
    }

    QString layoutError;
    if (!createStoreLayout(&layoutError)) {
        fail(layoutError);
        return {};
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
    if (!m_remote->write(path(u"key.json"_s), QJsonDocument(info).toJson())) {
        Crypto::wipe(key);
        fail(m_remote->lastError());
        return {};
    }
    *status = Status::Ok;
    return key;
}

QByteArray FolderSync::startOver(const QString &password, Status *status)
{
    *status = Status::Failed;
    if (!m_store || !m_store->database()) {
        fail(u"The local database is not available"_s);
        return {};
    }
    const LegacySyncGuard::Result guard = LegacySyncGuard::check(*m_store->database());
    if (!guard.allowed()) {
        fail(guard.error);
        *status = guard.status == LegacySyncGuard::Status::Protected ? Status::V9Protected : Status::Failed;
        return {};
    }
    const auto setUp = isSetUp();
    if (!setUp)
        return {};
    if (*setUp) {
        const QString aside = m_root + u'-' + QDateTime::currentDateTime().toString(u"yyyy-MM-dd-HHmmss"_s);
        if (!m_remote->move(m_root, aside)) {
            fail(m_remote->lastError());
            return {};
        }
    }
    return unlock(password, status);
}

FolderSync::Status FolderSync::checkKey(const QByteArray &key)
{
    const auto info = m_remote->read(path(u"key.json"_s));
    if (!info) {
        // A previously known store must never look like a fresh empty folder.
        // The caller keeps its key and local data; only an explicit startOver
        // may replace the store.
        if (m_remote->lastErrorWasNotFound())
            return fail(u"key.json of the sync folder is missing"_s), Status::StoreMissing;
        return fail(m_remote->lastError()), Status::Failed;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(*info, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return fail(u"The sync folder key.json is unreadable"_s), Status::Damaged;
    const QJsonObject o = document.object();
    const QByteArray sealedCheck = QByteArray::fromBase64(o.value(u"check"_s).toString().toLatin1());
    if (sealedCheck.size() < 24 + 16)
        return fail(u"The sync folder key.json is incomplete"_s), Status::Damaged;
    const auto check = Crypto::open(key, sealedCheck, kCheckAd);
    if (!check || *check != kCheckText)
        return fail(u"The sync password was changed"_s), Status::WrongPassword;
    return Status::Ok;
}

FolderSync::Status FolderSync::run(const QByteArray &key, const QString &deviceName, Stats *stats)
{
    Stats local;
    Stats &s = stats ? *stats : local;
    Database *db = m_store->database();

    // A protected V9 or inconsistent database must not use the legacy
    // transport. Check before reading or writing anything on the remote.
    const LegacySyncGuard::Result guard = LegacySyncGuard::check(*db);
    if (!guard.allowed()) {
        fail(guard.error);
        return guard.status == LegacySyncGuard::Status::Protected ? Status::V9Protected : Status::Failed;
    }

    const QString me = db->deviceId();

    // Never write into a folder that belongs to another password
    if (const Status keyStatus = checkKey(key); keyStatus != Status::Ok)
        return keyStatus;

    // A new store carries store.json and a marker in both subfolders. A
    // previously known store with a missing marker is damaged and is never
    // silently rebuilt. Stores created before this marker are upgraded once;
    // after that the same check protects them.
    QString layoutError;
    const StoreLayoutState layout = checkStoreLayout(&layoutError);
    if (layout == StoreLayoutState::Damaged) {
        fail(layoutError);
        return Status::Damaged;
    }
    if (layout == StoreLayoutState::Error) {
        fail(layoutError);
        return Status::Failed;
    }
    if (layout == StoreLayoutState::Missing && !createStoreLayout(&layoutError)) {
        fail(layoutError);
        return Status::Failed;
    }

    for (const QString &folder : { u"devices"_s, u"changes"_s }) {
        if (!ensureFolder(m_streamPrefix.isEmpty() ? folder : m_streamPrefix + u'/' + folder))
            return Status::Failed;
    }

    // What is in the folder: per device (origin) the covered sequence range
    const auto origins = m_remote->list(dataPath(u"changes"_s));
    if (!origins)
        return fail(m_remote->lastError()), Status::Failed;
    QHash<QString, QList<Batch>> remote;
    for (const QString &entry : *origins) {
        if (!entry.endsWith(u'/'))
            continue;
        const QString origin = entry.chopped(1);
        const auto files = m_remote->list(dataPath(u"changes/"_s + origin));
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
    const VersionVector known = m_store->versionVector();
    bool oldFormat = false;
    for (auto it = remote.cbegin(); it != remote.cend(); ++it) {
        const qint64 have = known.value(it.key(), 0);
        for (const Batch &b : it.value()) {
            if (b.last <= have)
                continue;
            const QString file = u"changes/"_s + it.key() + u'/' + b.name;
            const auto sealed = m_remote->read(dataPath(file));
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

    // 2. Upload every change the folder does not have yet – ours and those we got
    //    from other devices by Wi-Fi, so devices that only use the folder get them too
    const VersionVector mine = m_store->versionVector();
    for (auto it = mine.cbegin(); it != mine.cend(); ++it) {
        const QString origin = it.key();
        qint64 covered = remoteMax(origin);
        if (it.value() <= covered)
            continue;
        if (!ensureFolder((m_streamPrefix.isEmpty() ? QString() : m_streamPrefix + u'/') + u"changes/"_s + origin))
            return Status::Failed;
        while (true) {
            const QList<Change> batch = m_store->changesOf(origin, covered, BatchSize);
            if (batch.isEmpty())
                break;
            const QString name = batchName(batch.first().seq, batch.last().seq);
            const QByteArray sealed = Crypto::seal(key, SyncFormat::encode(batch), (origin + u'/' + name).toUtf8());
            if (!m_remote->write(dataPath(u"changes/"_s + origin + u'/' + name), sealed))
                return fail(m_remote->lastError()), Status::Failed;
            s.uploaded += int(batch.size());
            covered = batch.last().seq;
        }
    }

    // 3. Who else syncs here, with which Qupil (a device that is behind shows less: tell it)
    QStringList capabilities = m_capabilities;
    capabilities.removeDuplicates();
    std::sort(capabilities.begin(), capabilities.end());
    const QJsonObject device {
        { u"id"_s, me }, { u"name"_s, deviceName }, { u"platform"_s, QSysInfo::prettyProductName() },
        { u"lastSync"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODate) },
        { u"app"_s, m_app }, { u"schema"_s, Schema::Version }, { u"format"_s, SyncFormat::Version },
        { u"caps"_s, QJsonArray::fromStringList(capabilities) }, { u"epoch"_s, double(m_epoch) },
    };
    if (!m_remote->write(dataPath(u"devices/"_s + me + u".bin"_s),
                         Crypto::seal(key, QJsonDocument(device).toJson(QJsonDocument::Compact), kDeviceAd)))
        return fail(m_remote->lastError()), Status::Failed;
    // Device files of ids no longer in use (this device's earlier ones, removed by hand)
    for (const QString &id : std::as_const(m_removeDevices)) {
        if (id.isEmpty() || id == me || id.contains(u'/'))
            continue;
        if (m_remote->remove(dataPath(u"devices/"_s + id + u".bin"_s)))
            s.removedDevices << id;
    }
    if (const auto devices = m_remote->list(dataPath(u"devices"_s))) {
        for (const QString &f : *devices) {
            if (!f.endsWith(u".bin"_s) || f == me + u".bin"_s)
                continue;
            if (const auto sealed = m_remote->read(dataPath(u"devices/"_s + f))) {
                if (const auto plain = Crypto::open(key, *sealed, kDeviceAd)) {
                    const QJsonObject o = QJsonDocument::fromJson(*plain).object();
                    QStringList caps;
                    for (const QJsonValue &value : o.value(u"caps"_s).toArray())
                        if (value.isString())
                            caps << value.toString();
                    s.devices << Device { o.value(u"id"_s).toString(f.chopped(4)), o.value(u"name"_s).toString(),
                                          o.value(u"platform"_s).toString(), o.value(u"app"_s).toString(),
                                          o.value(u"lastSync"_s).toString(),
                                          o.contains(u"schema"_s) ? o.value(u"schema"_s).toInt() : -1,
                                          caps, qint64(o.value(u"epoch"_s).toDouble(0)) };
                }
            }
        }
    }
    return Status::Ok;
}

} // namespace Qupil
