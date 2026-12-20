// SPDX-FileCopyrightText: 2023 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QtQml/qqml.h>
#include <QSortFilterProxyModel>
#include <QVector>

class MultipageSortFilterProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *sourceModel READ sourceModel WRITE setModel NOTIFY sourceModelChanged)
    Q_PROPERTY(int folderId MEMBER m_folderId NOTIFY onFolderIdChanged)
    Q_PROPERTY(int pageId MEMBER m_pageId NOTIFY onPageIdChanged)
    Q_PROPERTY(bool filterOnlyMode MEMBER m_filterOnlyMode NOTIFY onFilterOnlyModeChanged)
    Q_PROPERTY(bool alphabeticalMode MEMBER m_alphabeticalMode NOTIFY onAlphabeticalModeChanged)
    Q_PROPERTY(int pageSize MEMBER m_pageSize NOTIFY onPageSizeChanged)
    Q_PROPERTY(QString sectionFilter MEMBER m_sectionFilter NOTIFY onSectionFilterChanged)
    Q_PROPERTY(bool sourceSorted MEMBER m_sourceSorted NOTIFY onSourceSortedChanged)
    Q_PROPERTY(int sourceRowStart MEMBER m_sourceRowStart NOTIFY onSourceRowStartChanged)
    Q_PROPERTY(int sourceRowCount MEMBER m_sourceRowCount NOTIFY onSourceRowCountChanged)
    Q_PROPERTY(bool categoryMode MEMBER m_categoryMode NOTIFY onCategoryModeChanged)
    Q_PROPERTY(QVariantList alphabetSections READ alphabetSections NOTIFY alphabetSectionsChanged)
    Q_PROPERTY(QVariantList categoryPages READ categoryPages NOTIFY categoryPagesChanged)
    QML_NAMED_ELEMENT(MultipageSortFilterProxyModel)

public:
    explicit MultipageSortFilterProxyModel(QObject *parent = nullptr);
    ~MultipageSortFilterProxyModel();

    void setModel(QAbstractItemModel *model);
    QVariantList alphabetSections() const;
    QVariantList categoryPages() const;

protected:
    bool filterAcceptsRow(int source_row, const QModelIndex &source_parent) const override;
    bool lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const override;

signals:
    void onFolderIdChanged(int);
    void onPageIdChanged(int);
    void sourceModelChanged(QObject *);
    void onFilterOnlyModeChanged(bool);
    void onAlphabeticalModeChanged(bool);
    void onPageSizeChanged(int);
    void onSectionFilterChanged(QString);
    void onSourceSortedChanged(bool);
    void onSourceRowStartChanged(int);
    void onSourceRowCountChanged(int);
    void onCategoryModeChanged(bool);
    void alphabetSectionsChanged();
    void categoryPagesChanged();

private:
    void rebuildAlphabeticalOrder() const;
    void ensureAlphabeticalOrder() const;

    int m_folderId = 0;
    int m_pageId = -1;
    bool m_filterOnlyMode = false;
    bool m_alphabeticalMode = false;
    int m_pageSize = 32;
    QString m_sectionFilter;
    bool m_sourceSorted = false;
    int m_sourceRowStart = -1;
    int m_sourceRowCount = -1;
    bool m_categoryMode = false;
    mutable bool m_alphabeticalDirty = true;
    mutable QVector<int> m_alphabeticalRank;
    QList<QMetaObject::Connection> m_sourceOrderConnections;
};
