// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "DeviceMark.h"

#include "Ids.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutex>
#include <QSaveFile>
#include <QSettings>

using namespace Qt::StringLiterals;

namespace Qupil::DeviceMark {

namespace {

Platform s_platform;
const QString kSent = u"device/sent/"_s;
//! Without a place for settings (tests of the core alone, main() names it) kept until the process ends
QHash<QString, QString> s_sent;

bool hasSettings()
{
    return !QCoreApplication::organizationName().isEmpty();
}

} // namespace

void setPlatform(const Platform &platform)
{
    s_platform = platform;
}

QString of(const QString &dataDir)
{
    const QString path = QDir(dataDir).filePath(u"device-mark"_s);
    const QString name = s_platform.device ? s_platform.device() : QString();
    const QString here = name.isEmpty() ? QString()
                                        : QString::fromLatin1(QCryptographicHash::hash("Qupil/" + name.toUtf8(), QCryptographicHash::Sha256).toHex());
    QJsonObject o;
    if (QFile f(path); f.open(QIODevice::ReadOnly))
        o = QJsonDocument::fromJson(f.readAll()).object();
    QString mark = o.value(u"mark"_s).toString();
    const QString there = o.value(u"device"_s).toString();
    // (not known when it was written: the file itself says it, a backup does not bring it along)
    const bool elsewhere = !there.isEmpty() && here != there;
    if (mark.isEmpty() || elsewhere || (there.isEmpty() && !here.isEmpty())) {
        if (mark.isEmpty() || elsewhere)
            mark = newId();
        QSaveFile f(path);
        if (!f.open(QIODevice::WriteOnly) || f.write(QJsonDocument(QJsonObject { { u"mark"_s, mark }, { u"device"_s, here } }).toJson()) < 0 || !f.commit()) {
            qWarning("The mark of this device could not be written: %s", qPrintable(f.errorString()));
            return {};
        }
    }
    if (s_platform.keepOutOfBackups)
        s_platform.keepOutOfBackups(path);   // at every start: writing the file anew takes it off
    return mark;
}

bool noteSent(const QString &deviceId, qint64 seq, qint64 time)
{
    static QMutex mutex;   // the folder and Wi-Fi may send at the same time
    const QMutexLocker lock(&mutex);
    if (seq <= sent(deviceId).seq)
        return true;       // never less: older data are older ones also the next time
    const QString value = QString::number(seq) + u':' + QString::number(time);
    if (!hasSettings()) {
        s_sent.insert(deviceId, value);
        return true;
    }
    QSettings s;
    s.setValue(kSent + deviceId, value);
    s.sync();              // now, not when the app finds the time for it
    return s.status() == QSettings::NoError;
}

Sent sent(const QString &deviceId)
{
    const QString value = hasSettings() ? QSettings().value(kSent + deviceId).toString() : s_sent.value(deviceId);
    return { value.section(u':', 0, 0).toLongLong(), value.section(u':', 1, 1).toLongLong() };
}

} // namespace Qupil::DeviceMark
