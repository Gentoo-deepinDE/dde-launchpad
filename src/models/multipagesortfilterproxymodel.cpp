// SPDX-FileCopyrightText: 2023-2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "multipagesortfilterproxymodel.h"

#include <QDebug>
#include <QSet>

#include <numeric>

#include "alphabeticalsort.h"
#include "itemarrangementproxymodel.h"

namespace {
int categoryForIndex(const QModelIndex &index)
{
    const QVariant value = index.data(AppsModel::DDECategoryRole);
    bool ok = false;
    const int category = value.toInt(&ok);
    if (!ok || category < 0 || category > 10)
        return 10;
    return category;
}

QString sectionLabelForIndex(const QModelIndex &index)
{
    const QString transliterated = index.data(AppsModel::TransliteratedRole).toString();
    if (!transliterated.isEmpty()) {
        const QChar first = transliterated.constData()[0].toUpper();
        if (first.unicode() >= QLatin1Char('A').unicode() && first.unicode() <= QLatin1Char('Z').unicode())
            return QString(first);
    }
    return QStringLiteral("#");
}
}

MultipageSortFilterProxyModel::MultipageSortFilterProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
    , m_filterOnlyMode(false)
{
    setSortRole(ItemArrangementProxyModel::FolderIdNumberRole);
    setDynamicSortFilter(true);

    connect(this, &MultipageSortFilterProxyModel::onFolderIdChanged, this, [this](){
        #if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
        beginFilterChange();
        endFilterChange();
#else
        invalidateFilter();
#endif
    });

    connect(this, &MultipageSortFilterProxyModel::onPageIdChanged, this, [this](){
        #if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
        beginFilterChange();
        endFilterChange();
#else
        invalidateFilter();
#endif
    });

    const auto refreshOrder = [this]() {
        m_alphabeticalDirty = true;
        if (m_alphabeticalMode || m_categoryMode) {
            if (m_alphabeticalMode)
                rebuildAlphabeticalOrder();
            invalidate();
        } else {
            invalidateFilter();
        }
    };
    connect(this, &MultipageSortFilterProxyModel::onAlphabeticalModeChanged, this, refreshOrder);
    connect(this, &MultipageSortFilterProxyModel::onPageSizeChanged, this, refreshOrder);
    connect(this, &MultipageSortFilterProxyModel::onCategoryModeChanged, this, refreshOrder);
    connect(this, &MultipageSortFilterProxyModel::onSectionFilterChanged, this, [this]() {
        m_alphabeticalDirty = true;
        invalidate();
    });
    const auto refreshRange = [this]() { invalidate(); };
    connect(this, &MultipageSortFilterProxyModel::onSourceSortedChanged, this, refreshRange);
    connect(this, &MultipageSortFilterProxyModel::onSourceRowStartChanged, this, refreshRange);
    connect(this, &MultipageSortFilterProxyModel::onSourceRowCountChanged, this, refreshRange);

    const auto notifySections = [this]() {
        emit alphabetSectionsChanged();
        emit categoryPagesChanged();
    };
    connect(this, &QAbstractItemModel::rowsInserted, this, notifySections);
    connect(this, &QAbstractItemModel::rowsRemoved, this, notifySections);
    connect(this, &QAbstractItemModel::modelReset, this, notifySections);
    connect(this, &QAbstractItemModel::layoutChanged, this, notifySections);
    connect(this, &QAbstractItemModel::dataChanged, this, notifySections);
    connect(this, &MultipageSortFilterProxyModel::onPageIdChanged, this, notifySections);
    connect(this, &MultipageSortFilterProxyModel::onFolderIdChanged, this, notifySections);
    connect(this, &MultipageSortFilterProxyModel::onAlphabeticalModeChanged, this, notifySections);
    connect(this, &MultipageSortFilterProxyModel::onCategoryModeChanged, this, notifySections);
    connect(this, &MultipageSortFilterProxyModel::onPageSizeChanged, this, notifySections);
}

QVariantList MultipageSortFilterProxyModel::categoryPages() const
{
    QVariantList pages;
    if (!sourceModel())
        return pages;

    const int pageSize = qMax(1, m_pageSize);
    int currentCategory = -1;
    int currentStart = 0;
    int currentCount = 0;
    const auto appendPage = [&pages, &currentCategory, &currentStart, &currentCount]() {
        if (currentCount <= 0)
            return;
        pages.append(QVariantMap{
            {QStringLiteral("category"), currentCategory},
            {QStringLiteral("index"), currentStart},
            {QStringLiteral("count"), currentCount}
        });
    };
    for (int row = 0; row < rowCount(); ++row) {
        const int category = categoryForIndex(index(row, 0));
        if (currentCount > 0 && (category != currentCategory || currentCount >= pageSize)) {
            appendPage();
            currentCategory = category;
            currentStart = row;
            currentCount = 0;
        } else if (currentCount == 0) {
            currentCategory = category;
            currentStart = row;
        }
        ++currentCount;
    }
    appendPage();
    return pages;
}

QVariantList MultipageSortFilterProxyModel::alphabetSections() const
{
    QVariantList sections;
    if (!sourceModel())
        return sections;

    for (int row = 0; row < rowCount(); ++row) {
        const QString label = sectionLabelForIndex(index(row, 0));
        if (!sections.isEmpty()) {
            QVariantMap last = sections.last().toMap();
            if (last.value(QStringLiteral("letter")).toString() == label) {
                last.insert(QStringLiteral("count"), last.value(QStringLiteral("count")).toInt() + 1);
                sections[ sections.size() - 1 ] = last;
                continue;
            }
        }
        sections.append(QVariantMap{
            {QStringLiteral("letter"), label},
            {QStringLiteral("index"), row},
            {QStringLiteral("count"), 1}
        });
    }
    return sections;
}

MultipageSortFilterProxyModel::~MultipageSortFilterProxyModel()
{

}

void MultipageSortFilterProxyModel::setModel(QAbstractItemModel *model)
{
    if (model == sourceModel()) {
        return;
    }
    for (const auto &connection : std::as_const(m_sourceOrderConnections))
        disconnect(connection);
    m_sourceOrderConnections.clear();
    m_alphabeticalDirty = true;
    m_alphabeticalRank.clear();

    QSortFilterProxyModel::setSourceModel(model);

    if (model) {
        const auto refreshOrder = [this]() {
            m_alphabeticalDirty = true;
            if (!m_alphabeticalMode && !m_categoryMode)
                return;
            if (m_alphabeticalMode)
                rebuildAlphabeticalOrder();
            invalidate();
        };
        m_sourceOrderConnections << connect(model, &QAbstractItemModel::dataChanged, this,
                                            [refreshOrder](const QModelIndex &, const QModelIndex &, const QList<int> &) { refreshOrder(); });
        m_sourceOrderConnections << connect(model, &QAbstractItemModel::rowsInserted, this,
                                            [refreshOrder](const QModelIndex &, int, int) { refreshOrder(); });
        m_sourceOrderConnections << connect(model, &QAbstractItemModel::rowsRemoved, this,
                                            [refreshOrder](const QModelIndex &, int, int) { refreshOrder(); });
        m_sourceOrderConnections << connect(model, &QAbstractItemModel::modelReset, this, refreshOrder);
        m_sourceOrderConnections << connect(model, &QAbstractItemModel::layoutChanged, this, refreshOrder);
        m_sourceOrderConnections << connect(model, &QAbstractItemModel::rowsMoved, this,
                                            [refreshOrder](const QModelIndex &, int, int, const QModelIndex &, int) { refreshOrder(); });
    }
    sort(0);
}

void MultipageSortFilterProxyModel::rebuildAlphabeticalOrder() const
{
    m_alphabeticalRank.clear();
    m_alphabeticalDirty = false;
    if (!sourceModel())
        return;

    const int rows = sourceModel()->rowCount();
    QVector<int> order(rows);
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [this](int a, int b) {
        const QModelIndex left = sourceModel()->index(a, 0);
        const QModelIndex right = sourceModel()->index(b, 0);
        if (LaunchpadSort::alphabeticalLessThan(left, right))
            return true;
        if (LaunchpadSort::alphabeticalLessThan(right, left))
            return false;
        return a < b;
    });
    m_alphabeticalRank.resize(rows);
    for (int rank = 0; rank < rows; ++rank)
        m_alphabeticalRank[order[rank]] = rank;
}

void MultipageSortFilterProxyModel::ensureAlphabeticalOrder() const
{
    if (!m_alphabeticalDirty && m_alphabeticalRank.size() == (sourceModel() ? sourceModel()->rowCount() : 0))
        return;
    rebuildAlphabeticalOrder();
}

bool MultipageSortFilterProxyModel::filterAcceptsRow(int source_row, const QModelIndex &source_parent) const
{
    if (!sourceModel())
        return false;

    if (m_sourceRowStart >= 0) {
        return source_row >= m_sourceRowStart
                && (m_sourceRowCount < 0 || source_row < m_sourceRowStart + m_sourceRowCount);
    }

    if (m_categoryMode) {
        return sourceModel()->data(sourceModel()->index(source_row, 0, source_parent), ItemArrangementProxyModel::FolderIdNumberRole).toInt() == m_folderId;
    }

    if (m_alphabeticalMode) {
        if (m_folderId != 0)
            return false;
        if (!m_sectionFilter.isEmpty()) {
            const QModelIndex sourceIndex = sourceModel()->index(source_row, 0, source_parent);
            return sectionLabelForIndex(sourceIndex) == m_sectionFilter;
        }
        if (m_pageId < 0)
            return true;
        ensureAlphabeticalOrder();
        if (source_row < 0 || source_row >= m_alphabeticalRank.size())
            return false;
        return m_alphabeticalRank.at(source_row) / qMax(1, m_pageSize) == m_pageId;
    }

    return sourceModel()->data(sourceModel()->index(source_row, 0, source_parent), ItemArrangementProxyModel::FolderIdNumberRole).toInt() == m_folderId &&
           (m_pageId == -1 || sourceModel()->data(sourceModel()->index(source_row, 0, source_parent), ItemArrangementProxyModel::PageRole).toInt() == m_pageId);
}

bool MultipageSortFilterProxyModel::lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const
{
    if (m_sourceSorted)
        return source_left.row() < source_right.row();

    if (m_categoryMode) {
        const int leftCategory = categoryForIndex(source_left);
        const int rightCategory = categoryForIndex(source_right);
        if (leftCategory != rightCategory)
            return leftCategory < rightCategory;
        if (LaunchpadSort::alphabeticalLessThan(source_left, source_right))
            return true;
        if (LaunchpadSort::alphabeticalLessThan(source_right, source_left))
            return false;
        return source_left.row() < source_right.row();
    }

    if (m_alphabeticalMode) {
        if (LaunchpadSort::alphabeticalLessThan(source_left, source_right))
            return true;
        if (LaunchpadSort::alphabeticalLessThan(source_right, source_left))
            return false;
        return source_left.row() < source_right.row();
    }

    if (m_filterOnlyMode) {
        return QSortFilterProxyModel::lessThan(source_left, source_right);
    }

    if (source_left.data(ItemArrangementProxyModel::FolderIdNumberRole).toInt() < source_right.data(ItemArrangementProxyModel::FolderIdNumberRole).toInt()) {
        return true;
    } else if (source_left.data(ItemArrangementProxyModel::PageRole).toInt() < source_right.data(ItemArrangementProxyModel::PageRole).toInt()) {
        return true;
    } else if (source_left.data(ItemArrangementProxyModel::IndexInPageRole).toInt() < source_right.data(ItemArrangementProxyModel::IndexInPageRole).toInt()) {
        return true;
    } else {
        return false;
    }
}
