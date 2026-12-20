// SPDX-FileCopyrightText: 2024 - 2026 UnionTech Software Technology Co., Ltd.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "itemspagemodel.h"
#include "itemarrangementproxymodel.h"

ItemsPageModel::ItemsPageModel(QObject *parent) : QAbstractListModel(parent), m_sourceModel(nullptr) {}
int ItemsPageModel::rowCount(const QModelIndex &parent) const { return parent.isValid() ? 0 : m_count; }
QVariant ItemsPageModel::data(const QModelIndex &, int) const { return {}; }

int ItemsPageModel::pageCountForSource() const
{
    if (m_overridePageCount >= 0)
        return m_overridePageCount;
    auto arrangement = qobject_cast<ItemArrangementProxyModel *>(m_sourceModel.data());
    if (!arrangement)
        return 0;
    if (m_alphabeticalMode) {
        const int size = qMax(1, m_pageSize);
        return (arrangement->rowCount() + size - 1) / size;
    }
    return arrangement->pageCount();
}

void ItemsPageModel::updatePageCount()
{
    const int count = pageCountForSource();
    if (m_count == count)
        return;
    if (count > m_count) {
        beginInsertRows({}, m_count, count - 1);
        m_count = count;
        endInsertRows();
    } else {
        beginRemoveRows({}, count, m_count - 1);
        m_count = count;
        endRemoveRows();
    }
}

void ItemsPageModel::setAlphabeticalMode(bool enabled)
{
    if (m_alphabeticalMode == enabled)
        return;
    m_alphabeticalMode = enabled;
    updatePageCount();
    emit alphabeticalModeChanged(enabled);
}

void ItemsPageModel::setPageSize(int size)
{
    size = qMax(1, size);
    if (m_pageSize == size)
        return;
    m_pageSize = size;
    updatePageCount();
    emit pageSizeChanged(size);
}

void ItemsPageModel::setOverridePageCount(int count)
{
    count = count < 0 ? -1 : count;
    if (m_overridePageCount == count)
        return;
    m_overridePageCount = count;
    updatePageCount();
    emit overridePageCountChanged(count);
}

void ItemsPageModel::setSourceModel(QAbstractItemModel *model)
{
    if (model == m_sourceModel && (model || !m_count)) return;
    if (m_sourceModel) disconnect(m_sourceModel, nullptr, this, nullptr);
    m_sourceModel = model;
    auto arrangement = qobject_cast<ItemArrangementProxyModel *>(model);
    if (arrangement) {
        connect(arrangement, &ItemArrangementProxyModel::topLevelPageCountChanged, this, &ItemsPageModel::updatePageCount);
        connect(arrangement, &QAbstractItemModel::rowsInserted, this, &ItemsPageModel::updatePageCount);
        connect(arrangement, &QAbstractItemModel::rowsRemoved, this, &ItemsPageModel::updatePageCount);
        connect(arrangement, &QAbstractItemModel::modelReset, this, &ItemsPageModel::updatePageCount);
        connect(arrangement, &QAbstractItemModel::layoutChanged, this, &ItemsPageModel::updatePageCount);
        // Removing pages can re-enter the QML delegate filters while the source
        // is being destroyed. Let those proxies detach before removing pages.
        connect(arrangement, &QObject::destroyed, this, [this] {
            if (!m_sourceModel) {
                setSourceModel(nullptr);
            }
        }, Qt::QueuedConnection);
    }
    updatePageCount();
    emit sourceModelChanged(model);
}
