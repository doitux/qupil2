// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include "ThisDevice.h"

#include <QCoreApplication>
#include <QJniObject>

using namespace Qt::StringLiterals;

namespace ThisDevice {

QString id()
{
    // Of this app on this device (and for this user of it); another one after a factory reset
    const QJniObject context = QNativeInterface::QAndroidApplication::context();
    if (!context.isValid())
        return {};
    const QJniObject resolver = context.callObjectMethod("getContentResolver", "()Landroid/content/ContentResolver;");
    if (!resolver.isValid())
        return {};
    const QJniObject id = QJniObject::callStaticObjectMethod("android/provider/Settings$Secure", "getString",
        "(Landroid/content/ContentResolver;Ljava/lang/String;)Ljava/lang/String;",
        resolver.object(), QJniObject::fromString(u"android_id"_s).object<jstring>());
    return id.isValid() ? id.toString() : QString();
}

void keepOutOfBackups(const QString &) { }   // none are made (allowBackup="false")

bool isKeptOutOfBackups(const QString &)
{
    return true;
}

} // namespace ThisDevice
