// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include "ThisDevice.h"

#include <QSysInfo>
#include <QtGlobal>

#import <Foundation/Foundation.h>
#ifdef Q_OS_IOS
#import <UIKit/UIKit.h>
#endif

namespace ThisDevice {

QString id()
{
#ifdef Q_OS_IOS
    // Another one on every device; nil only before the device was unlocked after a restart
    NSUUID *vendor = [[UIDevice currentDevice] identifierForVendor];
    return vendor ? QString::fromNSString([vendor UUIDString]) : QString();
#else
    return QString::fromLatin1(QSysInfo::machineUniqueId().toHex());
#endif
}

void keepOutOfBackups(const QString &path)
{
    NSError *error = nil;
    NSURL *url = [NSURL fileURLWithPath:path.toNSString()];
    if (![url setResourceValue:@YES forKey:NSURLIsExcludedFromBackupKey error:&error])
        qWarning("The mark of this device is not kept out of backups: %s", [[error localizedDescription] UTF8String]);
}

bool isKeptOutOfBackups(const QString &path)
{
    NSNumber *out = nil;
    NSURL *url = [NSURL fileURLWithPath:path.toNSString()];
    return [url getResourceValue:&out forKey:NSURLIsExcludedFromBackupKey error:nil] && [out boolValue];
}

} // namespace ThisDevice
