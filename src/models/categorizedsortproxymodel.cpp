// SPDX-FileCopyrightText: 2023 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "appsmodel.h"
#include "alphabeticalsort.h"
#include "categorizedsortproxymodel.h"

#include <QGuiApplication>
#include <QSet>
#include <QLoggingCategory>

#include <DConfig>

Q_DECLARE_LOGGING_CATEGORY(logModels)

DCORE_USE_NAMESPACE

void CategorizedSortProxyModel::setCategoryType(CategoryType categoryType)
{
    if (categoryType < Alphabetary || categoryType > FreeCategory)
        categoryType = FreeCategory;
    CategoryType oldCategoryType = this->categoryType();

    isFreeSort = (categoryType == FreeCategory);
    int targetSortRole = sortRole();
    switch (categoryType) {
    case Alphabetary:
        targetSortRole = AppsModel::TransliteratedRole;
        break;
    case DDECategory:
        targetSortRole = AppsModel::DDECategoryRole;
        break;
    default:
        break;
    }

    // Update the section criteria before sorting. QQuickListView recalculates
    // sections synchronously, while layout changes are applied during polish.
    // Publishing the role first avoids recalculating sections against pending
    // layout changes.
    const QString targetSectionRoleName = QString(sourceModel()->roleNames().value(targetSortRole));
    if (m_sectionRoleName != targetSectionRoleName) {
        m_sectionRoleName = targetSectionRoleName;
        emit sectionRoleNameChanged();
    }

    if (sortRole() != targetSortRole)
        setSortRole(targetSortRole);

    // The proxy starts with no sort column. Establish it once; subsequent
    // setSortRole() calls perform the single required layout update.
    if (sortColumn() < 0)
        sort(0);

    if (oldCategoryType != categoryType && m_config && m_config->isValid())
        m_config->setValue("categoryType", static_cast<int>(categoryType));

    qCInfo(logModels) << "Category type changed to:" << categoryType;
    emit categoryTypeChanged();
}

CategorizedSortProxyModel::CategoryType CategorizedSortProxyModel::categoryType() const
{
    if (isFreeSort) return FreeCategory;
    if (sortRole() == AppsModel::TransliteratedRole) return CategorizedSortProxyModel::Alphabetary;
    return CategorizedSortProxyModel::DDECategory;
}

QString CategorizedSortProxyModel::sortRoleName() const
{
    return QString(sourceModel()->roleNames().value(sortRole()));
}

QList<QString> CategorizedSortProxyModel::alphabetarySections() const
{
    // If ‘&’ or ‘#’ appears, put it at the front. If they appear at the same time, ‘&’ will put it at the front.
    auto customLessThan = [](const QString &s1, const QString &s2) {
        if (s1 == "&" && s2 == "#")
            return true;
        else if (s1 == "#" && s2 == "&")
            return false;
        else
            return s1 < s2;
    };

    QSet<QString> charset;
    for (int i = 0; i < rowCount(); i++) {
        QString transliterated = data(index(i, 0), AppsModel::TransliteratedRole).toString();
        if (!transliterated.isEmpty()) {
            charset.insert(transliterated.constData()[0].toUpper());
        }
    }

    QList<QString> values = charset.values();
    std::sort(values.begin(), values.end(), customLessThan);

    return values;
}

QList<int> CategorizedSortProxyModel::DDECategorySections() const
{
    QSet<int> ddeCategorySet;

    for (int i = 0; i < rowCount(); i++) {
        auto value = data(index(i, 0), AppsModel::DDECategoryRole);
        if (value.isValid()) {
            ddeCategorySet.insert(value.toInt());
        }
    }

    // 排序，以便和显示顺序一致
    QList<int> values = ddeCategorySet.values();
    std::sort(values.begin(), values.end());

    return values;
}

bool CategorizedSortProxyModel::lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const
{
    if (sortRole() == AppsModel::TransliteratedRole)
        return LaunchpadSort::alphabeticalLessThan(source_left, source_right);

    return QSortFilterProxyModel::lessThan(source_left, source_right);
}

CategorizedSortProxyModel::CategorizedSortProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
    , m_config(DConfig::create("org.deepin.dde.shell", "org.deepin.ds.launchpad", QString(), this))
{
    setSortCaseSensitivity(Qt::CaseInsensitive);
    setSourceModel(&AppsModel::instance());
    CategoryType categoryType = FreeCategory;
    if (m_config && m_config->isValid()) {
        categoryType = CategoryType(m_config->value("categoryType", FreeCategory).toInt());
        if (categoryType < Alphabetary || categoryType > FreeCategory)
            categoryType = FreeCategory;
        connect(m_config, &DConfig::valueChanged, this, [this](const QString &key) {
            if (key != QLatin1String("categoryType"))
                return;
            const CategoryType type = CategoryType(m_config->value("categoryType", FreeCategory).toInt());
            if (type >= Alphabetary && type <= FreeCategory && type != this->categoryType())
                setCategoryType(type);
        });
    }
    isFreeSort = (categoryType == FreeCategory);
    setCategoryType(categoryType);
    qCDebug(logModels) << "CategoryType by DConfig:" << categoryType;
}
