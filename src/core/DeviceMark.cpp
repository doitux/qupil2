// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "DeviceMark.h"

#include "Ids.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

using namespace Qt::StringLiterals;

namespace Qupil::DeviceMark {

namespace {

Platform s_platform;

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
    // (not known on one of the two sides: the file itself says it, no backup brings it along)
    const bool elsewhere = !here.isEmpty() && !there.isEmpty() && here != there;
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

} // namespace Qupil::DeviceMark
