// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The practice book with the task model of schema 9 (docs/student-app.md, format 2): what goes
// to the student and what comes back. Only what Practice::studentState() gives leaves here.

#include "DataService.h"

#include <QJsonArray>
#include <QJsonObject>

using namespace Qt::StringLiterals;

QJsonObject DataService::practiceBooklet(const QString &) const
{
    return {};
}

bool DataService::bookletReady(const QString &) const
{
    return true;
}

bool DataService::applyAnswers(const QString &, const QVariantList &, const QVariantMap &)
{
    return false;
}

QVariantMap DataService::practiceDays(const QString &) const
{
    return {};
}
