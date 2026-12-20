// SPDX-FileCopyrightText: 2023 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "appsmodel.h"

#include <QModelIndex>
#include <QString>

namespace LaunchpadSort {

// Compare two entries the same way the windowed alphabetical list does:
// sort by transliterated initial first, then by display name. ASCII names
// come before non-ASCII names within the same transliterated group.
inline bool alphabeticalLessThan(const QModelIndex &source_left, const QModelIndex &source_right)
{
    const QString l_transliterated = source_left.model()->data(source_left, AppsModel::TransliteratedRole).toString();
    const QString r_transliterated = source_right.model()->data(source_right, AppsModel::TransliteratedRole).toString();
    const QChar l_start = l_transliterated.isEmpty() ? QChar() : l_transliterated.constData()[0].toUpper();
    const QChar r_start = r_transliterated.isEmpty() ? QChar() : r_transliterated.constData()[0].toUpper();
    if (l_start == r_start) {
        const QString l_display = source_left.model()->data(source_left, Qt::DisplayRole).toString();
        const QString r_display = source_right.model()->data(source_right, Qt::DisplayRole).toString();
        const QChar ld_start = l_display.isEmpty() ? QChar() : l_display.constData()[0].toUpper();
        const QChar rd_start = r_display.isEmpty() ? QChar() : r_display.constData()[0].toUpper();
        if ((l_start == ld_start && ld_start == rd_start) || (l_start != ld_start && l_start != rd_start)) {
            // Display names both start with an ASCII letter, or both do not.
            // Use their transliterated form for sorting.
            if (!l_start.isNull() && !r_transliterated.isEmpty()
                    && l_transliterated.constData()[0] != r_transliterated.constData()[0]) {
                // In ASCII, 'A' is lower than 'a'; check explicitly so 'a' sorts first.
                return l_transliterated.constData()[0].isLower();
            }
            return l_transliterated < r_transliterated;
        }
        // One starts with an ASCII letter and the other does not. Put the ASCII one first.
        return l_start == ld_start;
    }
    return l_start < r_start;
}

} // namespace LaunchpadSort
