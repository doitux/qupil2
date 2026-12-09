// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "CutoverManifestStore.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSet>

#include <cmath>
#include <limits>
#include <utility>

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

constexpr int kManifestVersion = 1;
// The manifest format is flat. A conservative cap keeps the recursive scanner
// bounded even for a syntactically valid file within the size limit.
constexpr int kMaxJsonNestingDepth = 16;
constexpr qint64 kMaxManifestBytes = 1024 * 1024;

void setError(QString *error, const QString &message)
{
    if (error)
        *error = message;
}

QString stateName(Cutover::State state)
{
    switch (state) {
    case Cutover::State::Prepared:
        return u"prepared"_s;
    case Cutover::State::Committed:
        return u"committed"_s;
    case Cutover::State::Unknown:
        break;
    }
    return {};
}

bool stateFromName(const QString &name, Cutover::State *state)
{
    if (name == u"prepared"_s) {
        *state = Cutover::State::Prepared;
        return true;
    }
    if (name == u"committed"_s) {
        *state = Cutover::State::Committed;
        return true;
    }
    return false;
}

/*!
    Syntax and duplicate-key scanner.

    QJsonDocument accepts duplicate object keys and keeps the last value. The
    cutover format must not silently resolve such ambiguity, so this small
    scanner checks the raw JSON structure before QJsonDocument is used. It does
    not build the manifest values itself.
*/
class JsonStructureScanner
{
public:
    explicit JsonStructureScanner(const QByteArray &data)
        : m_data(data)
    {
    }

    bool check(QString *error)
    {
        skipWhitespace();
        if (!parseValue(error, 0))
            return false;
        skipWhitespace();
        if (m_position != m_data.size())
            return fail(error, u"Trailing data after the JSON value."_s);
        return true;
    }

private:
    bool fail(QString *error, const QString &message) const
    {
        setError(error, message);
        return false;
    }

    void skipWhitespace()
    {
        while (m_position < m_data.size()) {
            const char c = m_data.at(m_position);
            if (c != ' ' && c != '\t' && c != '\r' && c != '\n')
                break;
            ++m_position;
        }
    }

    bool consume(char c)
    {
        if (m_position >= m_data.size() || m_data.at(m_position) != c)
            return false;
        ++m_position;
        return true;
    }

    bool parseValue(QString *error, int depth)
    {
        skipWhitespace();
        if (m_position >= m_data.size())
            return fail(error, u"Unexpected end of JSON."_s);

        const char c = m_data.at(m_position);
        if (c == '"')
            return parseString(nullptr, error);
        if (c == '{')
            return parseObject(error, depth + 1);
        if (c == '[')
            return parseArray(error, depth + 1);
        if (c == 't')
            return parseLiteral("true", error);
        if (c == 'f')
            return parseLiteral("false", error);
        if (c == 'n')
            return parseLiteral("null", error);
        if (c == '-' || (c >= '0' && c <= '9'))
            return parseNumber(error);
        return fail(error, u"Unsupported JSON value."_s);
    }

    bool parseObject(QString *error, int depth)
    {
        if (depth > kMaxJsonNestingDepth)
            return fail(error, u"JSON nesting depth exceeds the supported limit."_s);
        ++m_position;
        QSet<QString> keys;
        skipWhitespace();
        if (consume('}'))
            return true;

        while (true) {
            skipWhitespace();
            if (m_position >= m_data.size() || m_data.at(m_position) != '"')
                return fail(error, u"An object key must be a JSON string."_s);

            QString key;
            if (!parseString(&key, error))
                return false;
            if (keys.contains(key))
                return fail(error, u"Duplicate JSON object key: %1"_s.arg(key));
            keys.insert(key);

            skipWhitespace();
            if (!consume(':'))
                return fail(error, u"Missing ':' after a JSON object key."_s);
            if (!parseValue(error, depth))
                return false;

            skipWhitespace();
            if (consume('}'))
                return true;
            if (!consume(','))
                return fail(error, u"Missing ',' or '}' in a JSON object."_s);
        }
    }

    bool parseArray(QString *error, int depth)
    {
        if (depth > kMaxJsonNestingDepth)
            return fail(error, u"JSON nesting depth exceeds the supported limit."_s);
        ++m_position;
        skipWhitespace();
        if (consume(']'))
            return true;

        while (true) {
            if (!parseValue(error, depth))
                return false;
            skipWhitespace();
            if (consume(']'))
                return true;
            if (!consume(','))
                return fail(error, u"Missing ',' or ']' in a JSON array."_s);
        }
    }

    bool parseNumber(QString *error)
    {
        const int start = m_position;
        while (m_position < m_data.size()) {
            const char c = m_data.at(m_position);
            if (c == '-' || c == '+' || c == '.' || c == 'e' || c == 'E'
                || (c >= '0' && c <= '9')) {
                ++m_position;
                continue;
            }
            break;
        }
        if (m_position == start)
            return fail(error, u"Invalid JSON number."_s);
        return true;
    }

    bool parseLiteral(const char *literal, QString *error)
    {
        const QByteArray expected(literal);
        if (m_data.mid(m_position, expected.size()) != expected)
            return fail(error, u"Invalid JSON literal."_s);
        m_position += expected.size();
        return true;
    }

    bool parseString(QString *decoded, QString *error)
    {
        if (m_position >= m_data.size() || m_data.at(m_position) != '"')
            return fail(error, u"Expected a JSON string."_s);
        ++m_position;

        QString value;
        int segmentStart = m_position;
        while (m_position < m_data.size()) {
            const char c = m_data.at(m_position);
            if (c == '"') {
                if (decoded)
                    value.append(QString::fromUtf8(m_data.constData() + segmentStart,
                                                   m_position - segmentStart));
                ++m_position;
                if (decoded)
                    *decoded = value;
                return true;
            }
            if (c == '\\') {
                if (decoded)
                    value.append(QString::fromUtf8(m_data.constData() + segmentStart,
                                                   m_position - segmentStart));
                ++m_position;
                if (m_position >= m_data.size())
                    return fail(error, u"Unterminated JSON escape."_s);
                const char escaped = m_data.at(m_position++);
                switch (escaped) {
                case '"':
                case '\\':
                case '/':
                    value.append(QChar::fromLatin1(escaped));
                    break;
                case 'b':
                    value.append(QChar::fromLatin1('\b'));
                    break;
                case 'f':
                    value.append(QChar::fromLatin1('\f'));
                    break;
                case 'n':
                    value.append(QChar::fromLatin1('\n'));
                    break;
                case 'r':
                    value.append(QChar::fromLatin1('\r'));
                    break;
                case 't':
                    value.append(QChar::fromLatin1('\t'));
                    break;
                case 'u': {
                    uint code = 0;
                    if (!parseHex4(&code, error))
                        return false;
                    if (code >= 0xd800 && code <= 0xdbff) {
                        if (m_position + 2 > m_data.size() || m_data.at(m_position) != '\\'
                            || m_data.at(m_position + 1) != 'u') {
                            return fail(error, u"Unpaired high surrogate in a JSON string."_s);
                        }
                        m_position += 2;
                        uint low = 0;
                        if (!parseHex4(&low, error))
                            return false;
                        if (low < 0xdc00 || low > 0xdfff)
                            return fail(error, u"Invalid low surrogate in a JSON string."_s);
                        code = 0x10000 + ((code - 0xd800) << 10) + (low - 0xdc00);
                    } else if (code >= 0xdc00 && code <= 0xdfff) {
                        return fail(error, u"Unpaired low surrogate in a JSON string."_s);
                    }
                    if (code <= 0xffff) {
                        value.append(QChar(static_cast<ushort>(code)));
                    } else {
                        value.append(QChar(QChar::highSurrogate(code)));
                        value.append(QChar(QChar::lowSurrogate(code)));
                    }
                    break;
                }
                default:
                    return fail(error, u"Invalid JSON escape."_s);
                }
                segmentStart = m_position;
                continue;
            }
            if (static_cast<unsigned char>(c) < 0x20)
                return fail(error, u"Unescaped control character in a JSON string."_s);
            ++m_position;
        }
        return fail(error, u"Unterminated JSON string."_s);
    }

    bool parseHex4(uint *value, QString *error)
    {
        if (m_position + 4 > m_data.size())
            return fail(error, u"Incomplete JSON unicode escape."_s);
        uint result = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = m_data.at(m_position++);
            uint digit = 0;
            if (c >= '0' && c <= '9')
                digit = static_cast<uint>(c - '0');
            else if (c >= 'a' && c <= 'f')
                digit = static_cast<uint>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F')
                digit = static_cast<uint>(c - 'A' + 10);
            else
                return fail(error, u"Invalid JSON unicode escape."_s);
            result = (result << 4) | digit;
        }
        *value = result;
        return true;
    }

    const QByteArray &m_data;
    int m_position = 0;
};

bool readJsonInt(const QJsonObject &object, const QString &name, int *value, QString *error)
{
    if (!object.contains(name)) {
        setError(error, u"Missing manifest field: %1"_s.arg(name));
        return false;
    }
    const QJsonValue field = object.value(name);
    if (!field.isDouble()) {
        setError(error, u"Manifest field is not a number: %1"_s.arg(name));
        return false;
    }
    const double number = field.toDouble();
    if (!std::isfinite(number) || std::floor(number) != number
        || number < std::numeric_limits<int>::min() || number > std::numeric_limits<int>::max()) {
        setError(error, u"Manifest field is not an integer: %1"_s.arg(name));
        return false;
    }
    *value = static_cast<int>(number);
    return true;
}

bool readJsonString(const QJsonObject &object, const QString &name, QString *value, QString *error)
{
    if (!object.contains(name)) {
        setError(error, u"Missing manifest field: %1"_s.arg(name));
        return false;
    }
    const QJsonValue field = object.value(name);
    if (!field.isString()) {
        setError(error, u"Manifest field is not a string: %1"_s.arg(name));
        return false;
    }
    *value = field.toString();
    return true;
}

bool readJsonStringArray(const QJsonObject &object, const QString &name, QStringList *values,
                         QString *error)
{
    if (!object.contains(name)) {
        setError(error, u"Missing manifest field: %1"_s.arg(name));
        return false;
    }
    const QJsonValue field = object.value(name);
    if (!field.isArray()) {
        setError(error, u"Manifest field is not an array: %1"_s.arg(name));
        return false;
    }
    const QJsonArray array = field.toArray();
    QStringList result;
    for (const QJsonValue &entry : array) {
        if (!entry.isString()) {
            setError(error, u"Manifest array contains a non-string value: %1"_s.arg(name));
            return false;
        }
        result.append(entry.toString());
    }
    *values = result;
    return true;
}

bool checkExactKeys(const QJsonObject &object, QString *error)
{
    static const QSet<QString> expected {
        u"manifest_version"_s,
        u"id"_s,
        u"source_schema"_s,
        u"target_schema"_s,
        u"source_format"_s,
        u"target_format"_s,
        u"coordinator_device"_s,
        u"allowed_devices"_s,
        u"state"_s,
    };
    if (object.size() != expected.size()) {
        setError(error, u"The manifest has unexpected fields."_s);
        return false;
    }
    for (const QString &key : object.keys()) {
        if (!expected.contains(key)) {
            setError(error, u"Unknown manifest field: %1"_s.arg(key));
            return false;
        }
    }
    return true;
}

CutoverManifestStore::LoadResult malformed(const QString &message)
{
    CutoverManifestStore::LoadResult result;
    result.status = CutoverManifestStore::LoadStatus::Malformed;
    result.error = message;
    return result;
}

CutoverManifestStore::LoadResult decodeManifest(const QByteArray &data, const CutoverPolicy &policy)
{
    if (data.isEmpty())
        return malformed(u"The cutover manifest is empty."_s);

    QString structureError;
    if (!JsonStructureScanner(data).check(&structureError))
        return malformed(structureError);

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        return malformed(parseError.error != QJsonParseError::NoError
                             ? u"Invalid JSON: %1"_s.arg(parseError.errorString())
                             : u"The cutover manifest must be a JSON object."_s);
    }

    const QJsonObject object = document.object();
    if (!checkExactKeys(object, &structureError))
        return malformed(structureError);

    int manifestVersion = 0;
    int sourceSchema = 0;
    int targetSchema = 0;
    int sourceFormat = 0;
    int targetFormat = 0;
    QString id;
    QString coordinatorDevice;
    QStringList allowedDevices;
    QString stateNameValue;
    if (!readJsonInt(object, u"manifest_version"_s, &manifestVersion, &structureError)
        || !readJsonString(object, u"id"_s, &id, &structureError)
        || !readJsonInt(object, u"source_schema"_s, &sourceSchema, &structureError)
        || !readJsonInt(object, u"target_schema"_s, &targetSchema, &structureError)
        || !readJsonInt(object, u"source_format"_s, &sourceFormat, &structureError)
        || !readJsonInt(object, u"target_format"_s, &targetFormat, &structureError)
        || !readJsonString(object, u"coordinator_device"_s, &coordinatorDevice, &structureError)
        || !readJsonStringArray(object, u"allowed_devices"_s, &allowedDevices, &structureError)
        || !readJsonString(object, u"state"_s, &stateNameValue, &structureError)) {
        return malformed(structureError);
    }
    if (manifestVersion != kManifestVersion)
        return malformed(u"Unsupported cutover manifest version: %1"_s.arg(manifestVersion));

    Cutover::State state = Cutover::State::Unknown;
    if (!stateFromName(stateNameValue, &state))
        return malformed(u"Unknown cutover manifest state: %1"_s.arg(stateNameValue));

    Cutover::Manifest manifest;
    manifest.spec.id = id;
    manifest.spec.sourceSchema = sourceSchema;
    manifest.spec.targetSchema = targetSchema;
    manifest.spec.sourceFormat = sourceFormat;
    manifest.spec.targetFormat = targetFormat;
    manifest.spec.coordinatorDevice = coordinatorDevice;
    manifest.spec.allowedDevices = allowedDevices;
    manifest.state = state;

    QString validationError;
    if (!Cutover::validate(manifest, policy, &validationError)) {
        CutoverManifestStore::LoadResult result;
        result.status = CutoverManifestStore::LoadStatus::Invalid;
        result.error = validationError;
        return result;
    }

    CutoverManifestStore::LoadResult result;
    result.status = CutoverManifestStore::LoadStatus::Loaded;
    result.manifest = manifest;
    return result;
}

QByteArray encodeManifest(const Cutover::Manifest &manifest)
{
    QJsonObject object;
    object.insert(u"manifest_version"_s, kManifestVersion);
    object.insert(u"id"_s, manifest.spec.id);
    object.insert(u"source_schema"_s, manifest.spec.sourceSchema);
    object.insert(u"target_schema"_s, manifest.spec.targetSchema);
    object.insert(u"source_format"_s, manifest.spec.sourceFormat);
    object.insert(u"target_format"_s, manifest.spec.targetFormat);
    object.insert(u"coordinator_device"_s, manifest.spec.coordinatorDevice);
    QJsonArray devices;
    for (const QString &device : manifest.spec.allowedDevices)
        devices.append(device);
    object.insert(u"allowed_devices"_s, devices);
    object.insert(u"state"_s, stateName(manifest.state));
    return QJsonDocument(object).toJson(QJsonDocument::Indented);
}

bool defaultAtomicWrite(const QString &path, const QByteArray &data, QString *error)
{
    QSaveFile file(path);
    // Never fall back to writing the destination directly: a failed write must
    // not destroy the previous valid manifest.
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(error, u"Cannot open the cutover manifest for writing: %1"_s.arg(file.errorString()));
        return false;
    }
    if (file.write(data) != data.size()) {
        file.cancelWriting();
        setError(error, u"Cannot write the complete cutover manifest: %1"_s.arg(file.errorString()));
        return false;
    }
    if (!file.commit()) {
        setError(error, u"Cannot commit the cutover manifest: %1"_s.arg(file.errorString()));
        return false;
    }
    return true;
}

} // namespace

CutoverManifestStore::CutoverManifestStore(QString filePath, AtomicWriter writer)
    : m_filePath(std::move(filePath))
    , m_writer(writer ? std::move(writer) : defaultAtomicWrite)
{
}

CutoverManifestStore::LoadResult CutoverManifestStore::load(const CutoverPolicy &policy) const
{
    LoadResult result;
    const QFileInfo info(m_filePath);
    if (info.isSymLink()) {
        result.status = LoadStatus::ReadError;
        result.error = u"The cutover manifest is a symbolic link; symbolic links are not supported."_s;
        return result;
    }
    if (!info.exists()) {
        result.status = LoadStatus::Missing;
        return result;
    }
    if (!info.isFile()) {
        result.status = LoadStatus::ReadError;
        result.error = u"The cutover manifest path is not a regular file."_s;
        return result;
    }

    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        result.status = LoadStatus::ReadError;
        result.error = u"Cannot read the cutover manifest: %1"_s.arg(file.errorString());
        return result;
    }
    if (file.size() > kMaxManifestBytes) {
        result.status = LoadStatus::Malformed;
        result.error = u"The cutover manifest is unreasonably large."_s;
        return result;
    }
    // Read one byte past the limit so a file that grew after the size query is
    // still detected without allocating its full size.
    const QByteArray data = file.read(kMaxManifestBytes + 1);
    if (file.error() != QFile::NoError) {
        result.status = LoadStatus::ReadError;
        result.error = u"Cannot read the complete cutover manifest: %1"_s.arg(file.errorString());
        return result;
    }
    if (data.size() > kMaxManifestBytes) {
        result.status = LoadStatus::Malformed;
        result.error = u"The cutover manifest is unreasonably large."_s;
        return result;
    }
    return decodeManifest(data, policy);
}

bool CutoverManifestStore::save(const Cutover::Manifest &manifest, const CutoverPolicy &policy,
                                QString *error)
{
    if (error)
        error->clear();
    if (!Cutover::validate(manifest, policy, error))
        return false;

    const QByteArray data = encodeManifest(manifest);
    if (data.size() > kMaxManifestBytes) {
        setError(error, u"The serialized cutover manifest is too large."_s);
        return false;
    }

    const LoadResult existing = load(policy);
    if (existing.status == LoadStatus::Missing) {
        if (manifest.state != Cutover::State::Prepared) {
            setError(error, u"A committed cutover cannot be created without a stored prepared manifest."_s);
            return false;
        }
    } else if (existing.status != LoadStatus::Loaded) {
        setError(error, u"The existing cutover manifest is not usable; refusing to overwrite: %1"_s
                            .arg(existing.error));
        return false;
    } else {
        if (existing.manifest.spec != manifest.spec) {
            setError(error, u"Another cutover generation or a different spec is already stored."_s);
            return false;
        }
        if (existing.manifest.state == Cutover::State::Committed
            && manifest.state == Cutover::State::Prepared) {
            setError(error, u"A committed cutover cannot be reset to prepared."_s);
            return false;
        }
        if (existing.manifest.state == manifest.state)
            return true;
        if (existing.manifest.state != Cutover::State::Prepared
            || manifest.state != Cutover::State::Committed) {
            setError(error, u"Unsupported local cutover state transition."_s);
            return false;
        }
    }

    if (!m_writer) {
        setError(error, u"No local manifest writer is configured."_s);
        return false;
    }
    return m_writer(m_filePath, data, error);
}

} // namespace Qupil
