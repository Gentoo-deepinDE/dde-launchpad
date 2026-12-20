// SPDX-FileCopyrightText: 2024-2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef ITEMSPAGEMODEL_H
#define ITEMSPAGEMODEL_H

#include <QtQml/qqml.h>
#include <QAbstractListModel>

#include <QPointer>

class ItemsPageModel : public QAbstractListModel
{
    Q_OBJECT

    Q_PROPERTY(QAbstractItemModel *sourceModel READ sourceModel WRITE setSourceModel NOTIFY sourceModelChanged)
    Q_PROPERTY(bool alphabeticalMode READ alphabeticalMode WRITE setAlphabeticalMode NOTIFY alphabeticalModeChanged)
    Q_PROPERTY(int pageSize READ pageSize WRITE setPageSize NOTIFY pageSizeChanged)
    Q_PROPERTY(int overridePageCount READ overridePageCount WRITE setOverridePageCount NOTIFY overridePageCountChanged)
    QML_NAMED_ELEMENT(ItemsPageModel)

public:
    explicit ItemsPageModel(QObject *parent = nullptr);

    Q_INVOKABLE int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    QAbstractItemModel *sourceModel() { return m_sourceModel; }
    void setSourceModel(QAbstractItemModel *model);
    bool alphabeticalMode() const { return m_alphabeticalMode; }
    void setAlphabeticalMode(bool enabled);
    int pageSize() const { return m_pageSize; }
    void setPageSize(int size);
    int overridePageCount() const { return m_overridePageCount; }
    void setOverridePageCount(int count);

signals:
    void sourceModelChanged(QObject *);
    void alphabeticalModeChanged(bool);
    void pageSizeChanged(int);
    void overridePageCountChanged(int);

private:
    int pageCountForSource() const;
    void updatePageCount();

    int m_count = 0;
    bool m_alphabeticalMode = false;
    int m_pageSize = 32;
    int m_overridePageCount = -1;
    QPointer<QAbstractItemModel> m_sourceModel;
};

#endif // ITEMSPAGEMODEL_H
