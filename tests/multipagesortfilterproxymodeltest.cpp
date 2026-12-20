// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QTest>
#include <QStandardItem>
#include <QStandardItemModel>

#include "multipagesortfilterproxymodel.h"
#include "itemarrangementproxymodel.h"
#include "appsmodel.h"

namespace {

constexpr int NameRole = Qt::UserRole + 10;
}

class TestMultipageSortFilterProxyModel : public QObject
{
    Q_OBJECT
private slots:
    void filtersByFolderAndPage();
    void noMatchYieldsEmpty();
    void filterOnlyModeChangesSorting();
    void filterOnlyModeToggleDoesNotAutoResort();
    void alphabeticalModePaginatesAndSorts();
    void alphabeticalModeUpdatesOnSourceChanges();
    void alphabetSectionsAndSectionSlices();
    void categoryModeSortsAndPaginates();
};

// build the source in the order: Z, Y, X, W (so the proxy actually has to sort)
static QStandardItem *makeArrangedItem(const QString &name, int folderId, int page, int indexInPage)
{
    auto item = new QStandardItem;
    item->setData(name, NameRole);
    item->setData(folderId, ItemArrangementProxyModel::FolderIdNumberRole);
    item->setData(page, ItemArrangementProxyModel::PageRole);
    item->setData(indexInPage, ItemArrangementProxyModel::IndexInPageRole);
    return item;
}

static void populateSource(QStandardItemModel &source)
{
    source.appendRow(makeArrangedItem(QStringLiteral("Z"), 0, 1, 0)); // source row 0
    source.appendRow(makeArrangedItem(QStringLiteral("Y"), 0, 0, 1)); // source row 1
    source.appendRow(makeArrangedItem(QStringLiteral("X"), 0, 0, 0)); // source row 2
    source.appendRow(makeArrangedItem(QStringLiteral("W"), 1, 0, 0)); // source row 3
}

static QStandardItem *makeAlphabeticalItem(const QString &name)
{
    auto item = new QStandardItem(name);
    item->setData(name, AppsModel::TransliteratedRole);
    item->setData(0, ItemArrangementProxyModel::FolderIdNumberRole);
    item->setData(0, ItemArrangementProxyModel::PageRole);
    item->setData(0, ItemArrangementProxyModel::IndexInPageRole);
    return item;
}

void TestMultipageSortFilterProxyModel::filtersByFolderAndPage()
{
    QStandardItemModel source;
    populateSource(source);

    MultipageSortFilterProxyModel proxy;
    // folderId / pageId members are not initialized by the constructor, set them up front.
    proxy.setProperty("folderId", 0);
    QCOMPARE(proxy.property("folderId").toInt(), 0);
    proxy.setProperty("pageId", -1);
    QCOMPARE(proxy.property("pageId").toInt(), -1);
    proxy.setProperty("filterOnlyMode", false);
    QCOMPARE(proxy.property("filterOnlyMode").toBool(), false);
    proxy.setModel(&source);

    // folder 0, all pages -> X(0,0,0), Y(0,0,1), Z(0,1,0)
    QCOMPARE(proxy.rowCount(), 3);
    QCOMPARE(proxy.data(proxy.index(0, 0), NameRole).toString(), QStringLiteral("X"));
    QCOMPARE(proxy.data(proxy.index(1, 0), NameRole).toString(), QStringLiteral("Y"));
    QCOMPARE(proxy.data(proxy.index(2, 0), NameRole).toString(), QStringLiteral("Z"));

    // restrict to page 0 -> X, Y
    proxy.setProperty("pageId", 0);
    QCOMPARE(proxy.property("pageId").toInt(), 0);
    QCOMPARE(proxy.rowCount(), 2);
    QCOMPARE(proxy.data(proxy.index(0, 0), NameRole).toString(), QStringLiteral("X"));
    QCOMPARE(proxy.data(proxy.index(1, 0), NameRole).toString(), QStringLiteral("Y"));

    // restrict to page 1 -> Z
    proxy.setProperty("pageId", 1);
    QCOMPARE(proxy.property("pageId").toInt(), 1);
    QCOMPARE(proxy.rowCount(), 1);
    QCOMPARE(proxy.data(proxy.index(0, 0), NameRole).toString(), QStringLiteral("Z"));

    // switch to folder 1, all pages -> W
    proxy.setProperty("folderId", 1);
    QCOMPARE(proxy.property("folderId").toInt(), 1);
    proxy.setProperty("pageId", -1);
    QCOMPARE(proxy.property("pageId").toInt(), -1);
    QCOMPARE(proxy.rowCount(), 1);
    QCOMPARE(proxy.data(proxy.index(0, 0), NameRole).toString(), QStringLiteral("W"));
}

void TestMultipageSortFilterProxyModel::noMatchYieldsEmpty()
{
    QStandardItemModel source;
    populateSource(source);

    MultipageSortFilterProxyModel proxy;
    proxy.setProperty("folderId", 999);
    QCOMPARE(proxy.property("folderId").toInt(), 999);
    proxy.setProperty("pageId", -1);
    QCOMPARE(proxy.property("pageId").toInt(), -1);
    proxy.setModel(&source);
    QCOMPARE(proxy.rowCount(), 0);
}

void TestMultipageSortFilterProxyModel::filterOnlyModeChangesSorting()
{
    QStandardItemModel source;
    populateSource(source);

    MultipageSortFilterProxyModel proxy;
    proxy.setProperty("folderId", 0);
    QCOMPARE(proxy.property("folderId").toInt(), 0);
    proxy.setProperty("pageId", -1);
    QCOMPARE(proxy.property("pageId").toInt(), -1);
    proxy.setProperty("filterOnlyMode", false);
    QCOMPARE(proxy.property("filterOnlyMode").toBool(), false);
    proxy.setModel(&source);
    // default ordering (filterOnlyMode=false) by page then index-in-page -> X, Y, Z
    QCOMPARE(proxy.data(proxy.index(0, 0), NameRole).toString(), QStringLiteral("X"));
    QCOMPARE(proxy.data(proxy.index(1, 0), NameRole).toString(), QStringLiteral("Y"));
    QCOMPARE(proxy.data(proxy.index(2, 0), NameRole).toString(), QStringLiteral("Z"));

    // Switching filterOnlyMode updates the member (read back to prove it took effect)...
    proxy.setProperty("filterOnlyMode", true);
    QCOMPARE(proxy.property("filterOnlyMode").toBool(), true);
    // ...but onFilterOnlyModeChanged is not wired to any re-sort/invalidate in the source,
    // so the order does NOT change yet (see filterOnlyModeToggleDoesNotAutoResort).
    QCOMPARE(proxy.data(proxy.index(0, 0), NameRole).toString(), QStringLiteral("X"));
    QCOMPARE(proxy.data(proxy.index(1, 0), NameRole).toString(), QStringLiteral("Y"));
    QCOMPARE(proxy.data(proxy.index(2, 0), NameRole).toString(), QStringLiteral("Z"));

    // Force a re-evaluation: invalidate() re-runs the sort with the now-active
    // filterOnlyMode==true lessThan (QSortFilterProxyModel::lessThan by sortRole,
    // which is FolderIdNumberRole == 0 for all rows) -> stable source order Z, Y, X.
    // (sort(0) alone would short-circuit: column/order equal to the sort(0) done in setModel.)
    proxy.invalidate();
    QCOMPARE(proxy.rowCount(), 3);
    QCOMPARE(proxy.data(proxy.index(0, 0), NameRole).toString(), QStringLiteral("Z"));
    QCOMPARE(proxy.data(proxy.index(1, 0), NameRole).toString(), QStringLiteral("Y"));
    QCOMPARE(proxy.data(proxy.index(2, 0), NameRole).toString(), QStringLiteral("X"));
}

void TestMultipageSortFilterProxyModel::filterOnlyModeToggleDoesNotAutoResort()
{
    QStandardItemModel source;
    populateSource(source);

    MultipageSortFilterProxyModel proxy;
    proxy.setProperty("folderId", 0);
    QCOMPARE(proxy.property("folderId").toInt(), 0);
    proxy.setProperty("pageId", -1);
    QCOMPARE(proxy.property("pageId").toInt(), -1);
    proxy.setProperty("filterOnlyMode", false);
    QCOMPARE(proxy.property("filterOnlyMode").toBool(), false);
    proxy.setModel(&source);
    // filterOnlyMode=false ordering: X, Y, Z
    QCOMPARE(proxy.data(proxy.index(0, 0), NameRole).toString(), QStringLiteral("X"));
    QCOMPARE(proxy.data(proxy.index(2, 0), NameRole).toString(), QStringLiteral("Z"));

    // Toggling filterOnlyMode emits onFilterOnlyModeChanged, but the source never
    // connects it to invalidate()/invalidateFilter(). The member is updated (read
    // back below), yet no re-sort/re-filter is triggered, so the visible order is
    // unchanged.
    proxy.setProperty("filterOnlyMode", true);
    QCOMPARE(proxy.property("filterOnlyMode").toBool(), true);
    proxy.sort(0); // short-circuits: same column/order as the sort(0) inside setModel
    QCOMPARE(proxy.data(proxy.index(0, 0), NameRole).toString(), QStringLiteral("X"));
    QCOMPARE(proxy.data(proxy.index(1, 0), NameRole).toString(), QStringLiteral("Y"));
    QCOMPARE(proxy.data(proxy.index(2, 0), NameRole).toString(), QStringLiteral("Z"));

    // Even flipping the sort order does NOT yield source order here: with
    // filterOnlyMode==true the sortRole (FolderIdNumberRole) is identical for every
    // row, so the stable sort preserves the *current* proxy mapping (X, Y, Z)
    // rather than re-deriving source order. Only invalidate() re-builds from the
    // source (see filterOnlyModeChangesSorting for that case).
    proxy.sort(0, Qt::DescendingOrder);
    QCOMPARE(proxy.data(proxy.index(0, 0), NameRole).toString(), QStringLiteral("X"));
    QCOMPARE(proxy.data(proxy.index(1, 0), NameRole).toString(), QStringLiteral("Y"));
    QCOMPARE(proxy.data(proxy.index(2, 0), NameRole).toString(), QStringLiteral("Z"));
}

void TestMultipageSortFilterProxyModel::alphabeticalModePaginatesAndSorts()
{
    QStandardItemModel source;
    // Deliberately unsorted and with a different arrangement page/index.
    source.appendRow(makeAlphabeticalItem(QStringLiteral("Charlie")));
    source.appendRow(makeAlphabeticalItem(QStringLiteral("Echo")));
    source.appendRow(makeAlphabeticalItem(QStringLiteral("Alpha")));
    source.appendRow(makeAlphabeticalItem(QStringLiteral("Delta")));
    source.appendRow(makeAlphabeticalItem(QStringLiteral("Bravo")));

    MultipageSortFilterProxyModel proxy;
    proxy.setProperty("folderId", 0);
    proxy.setProperty("filterOnlyMode", false);
    proxy.setProperty("alphabeticalMode", true);
    proxy.setProperty("pageSize", 2);
    proxy.setProperty("pageId", 0);
    proxy.setModel(&source);

    QCOMPARE(proxy.rowCount(), 2);
    QCOMPARE(proxy.data(proxy.index(0, 0), Qt::DisplayRole).toString(), QStringLiteral("Alpha"));
    QCOMPARE(proxy.data(proxy.index(1, 0), Qt::DisplayRole).toString(), QStringLiteral("Bravo"));

    proxy.setProperty("pageId", 1);
    QCOMPARE(proxy.rowCount(), 2);
    QCOMPARE(proxy.data(proxy.index(0, 0), Qt::DisplayRole).toString(), QStringLiteral("Charlie"));
    QCOMPARE(proxy.data(proxy.index(1, 0), Qt::DisplayRole).toString(), QStringLiteral("Delta"));

    proxy.setProperty("pageId", 2);
    QCOMPARE(proxy.rowCount(), 1);
    QCOMPARE(proxy.data(proxy.index(0, 0), Qt::DisplayRole).toString(), QStringLiteral("Echo"));

    proxy.setProperty("pageSize", 3);
    proxy.setProperty("pageId", 1);
    QCOMPARE(proxy.rowCount(), 2);
    QCOMPARE(proxy.data(proxy.index(0, 0), Qt::DisplayRole).toString(), QStringLiteral("Delta"));
    QCOMPARE(proxy.data(proxy.index(1, 0), Qt::DisplayRole).toString(), QStringLiteral("Echo"));

    proxy.setProperty("pageId", 99);
    QCOMPARE(proxy.rowCount(), 0);
}

void TestMultipageSortFilterProxyModel::alphabeticalModeUpdatesOnSourceChanges()
{
    QStandardItemModel source;
    source.appendRow(makeAlphabeticalItem(QStringLiteral("Charlie")));
    source.appendRow(makeAlphabeticalItem(QStringLiteral("Echo")));
    source.appendRow(makeAlphabeticalItem(QStringLiteral("Alpha")));

    MultipageSortFilterProxyModel proxy;
    proxy.setProperty("folderId", 0);
    proxy.setProperty("alphabeticalMode", true);
    proxy.setProperty("pageSize", 2);
    proxy.setProperty("pageId", 0);
    proxy.setModel(&source);
    QCOMPARE(proxy.rowCount(), 2);
    QCOMPARE(proxy.data(proxy.index(0, 0), Qt::DisplayRole).toString(), QStringLiteral("Alpha"));
    QCOMPARE(proxy.data(proxy.index(1, 0), Qt::DisplayRole).toString(), QStringLiteral("Charlie"));

    // Renaming Echo to Bravo moves it onto page 0 and pushes Charlie to page 1.
    auto *echo = source.item(1);
    echo->setData(QStringLiteral("Bravo"), Qt::DisplayRole);
    echo->setData(QStringLiteral("Bravo"), AppsModel::TransliteratedRole);
    QCOMPARE(proxy.rowCount(), 2);
    QCOMPARE(proxy.data(proxy.index(0, 0), Qt::DisplayRole).toString(), QStringLiteral("Alpha"));
    QCOMPARE(proxy.data(proxy.index(1, 0), Qt::DisplayRole).toString(), QStringLiteral("Bravo"));
    proxy.setProperty("pageId", 1);
    QCOMPARE(proxy.rowCount(), 1);
    QCOMPARE(proxy.data(proxy.index(0, 0), Qt::DisplayRole).toString(), QStringLiteral("Charlie"));

    // Inserting a new first entry shifts pagination on every page.
    proxy.setProperty("pageId", 0);
    source.insertRow(0, makeAlphabeticalItem(QStringLiteral("Aaron")));
    QCOMPARE(proxy.rowCount(), 2);
    QCOMPARE(proxy.data(proxy.index(0, 0), Qt::DisplayRole).toString(), QStringLiteral("Aaron"));
    QCOMPARE(proxy.data(proxy.index(1, 0), Qt::DisplayRole).toString(), QStringLiteral("Alpha"));
    proxy.setProperty("pageId", 1);
    QCOMPARE(proxy.rowCount(), 2);
    QCOMPARE(proxy.data(proxy.index(0, 0), Qt::DisplayRole).toString(), QStringLiteral("Bravo"));
    QCOMPARE(proxy.data(proxy.index(1, 0), Qt::DisplayRole).toString(), QStringLiteral("Charlie"));
}

void TestMultipageSortFilterProxyModel::alphabetSectionsAndSectionSlices()
{
    QStandardItemModel source;
    source.appendRow(makeAlphabeticalItem(QStringLiteral("Bravo")));
    source.appendRow(makeAlphabeticalItem(QStringLiteral("Alpha")));
    source.appendRow(makeAlphabeticalItem(QStringLiteral("123")));
    source.appendRow(makeAlphabeticalItem(QStringLiteral("Beta")));
    source.appendRow(makeAlphabeticalItem(QStringLiteral("Apple")));
    // makeAlphabeticalItem uses the name as transliteration; mark the numeric name as '#'
    source.item(2)->setData(QStringLiteral("#123"), AppsModel::TransliteratedRole);

    MultipageSortFilterProxyModel proxy;
    proxy.setProperty("folderId", 0);
    proxy.setProperty("alphabeticalMode", true);
    proxy.setProperty("pageId", -1);
    proxy.setModel(&source);

    const QVariantList sections = proxy.alphabetSections();
    QCOMPARE(sections.size(), 3);
    QCOMPARE(sections.at(0).toMap().value("letter").toString(), QStringLiteral("#"));
    QCOMPARE(sections.at(0).toMap().value("index").toInt(), 0);
    QCOMPARE(sections.at(0).toMap().value("count").toInt(), 1);
    QCOMPARE(sections.at(1).toMap().value("letter").toString(), QStringLiteral("A"));
    QCOMPARE(sections.at(1).toMap().value("index").toInt(), 1);
    QCOMPARE(sections.at(1).toMap().value("count").toInt(), 2);
    QCOMPARE(sections.at(2).toMap().value("letter").toString(), QStringLiteral("B"));
    QCOMPARE(sections.at(2).toMap().value("index").toInt(), 3);
    QCOMPARE(sections.at(2).toMap().value("count").toInt(), 2);

    MultipageSortFilterProxyModel sectionProxy;
    sectionProxy.setProperty("folderId", 0);
    sectionProxy.setProperty("alphabeticalMode", true);
    sectionProxy.setProperty("sourceSorted", true);
    sectionProxy.setProperty("sourceRowStart", 1);
    sectionProxy.setProperty("sourceRowCount", 2);
    sectionProxy.setProperty("pageId", -1);
    sectionProxy.setModel(&proxy);
    QCOMPARE(sectionProxy.rowCount(), 2);
    QCOMPARE(sectionProxy.data(sectionProxy.index(0, 0), Qt::DisplayRole).toString(), QStringLiteral("Alpha"));
    QCOMPARE(sectionProxy.data(sectionProxy.index(1, 0), Qt::DisplayRole).toString(), QStringLiteral("Apple"));

    sectionProxy.setProperty("sourceRowStart", 3);
    QCOMPARE(sectionProxy.rowCount(), 2);
    QCOMPARE(sectionProxy.data(sectionProxy.index(0, 0), Qt::DisplayRole).toString(), QStringLiteral("Beta"));
    QCOMPARE(sectionProxy.data(sectionProxy.index(1, 0), Qt::DisplayRole).toString(), QStringLiteral("Bravo"));
}

void TestMultipageSortFilterProxyModel::categoryModeSortsAndPaginates()
{
    QStandardItemModel source;
    auto add = [&source](const QString &name, int category) {
        auto *item = makeAlphabeticalItem(name);
        if (category >= 0)
            item->setData(category, AppsModel::DDECategoryRole);
        source.appendRow(item);
    };
    add(QStringLiteral("Zeta"), 1);
    add(QStringLiteral("Alpha"), 1);
    add(QStringLiteral("Bravo"), 0);
    add(QStringLiteral("Charlie"), 2);
    add(QStringLiteral("Delta"), 2);
    add(QStringLiteral("Echo"), 2);
    add(QStringLiteral("Folder"), -1);

    MultipageSortFilterProxyModel proxy;
    proxy.setProperty("folderId", 0);
    proxy.setProperty("categoryMode", true);
    proxy.setProperty("pageSize", 2);
    proxy.setProperty("pageId", -1);
    proxy.setModel(&source);

    QCOMPARE(proxy.rowCount(), 7);
    const QStringList expectedOrder = {
        QStringLiteral("Bravo"), QStringLiteral("Alpha"), QStringLiteral("Zeta"),
        QStringLiteral("Charlie"), QStringLiteral("Delta"), QStringLiteral("Echo"),
        QStringLiteral("Folder")
    };
    for (int row = 0; row < expectedOrder.size(); ++row)
        QCOMPARE(proxy.data(proxy.index(row, 0), Qt::DisplayRole).toString(), expectedOrder.at(row));

    const QVariantList pages = proxy.categoryPages();
    QCOMPARE(pages.size(), 5);
    QCOMPARE(pages.at(0).toMap().value("category").toInt(), 0);
    QCOMPARE(pages.at(0).toMap().value("index").toInt(), 0);
    QCOMPARE(pages.at(0).toMap().value("count").toInt(), 1);
    QCOMPARE(pages.at(1).toMap().value("category").toInt(), 1);
    QCOMPARE(pages.at(1).toMap().value("index").toInt(), 1);
    QCOMPARE(pages.at(1).toMap().value("count").toInt(), 2);
    QCOMPARE(pages.at(2).toMap().value("category").toInt(), 2);
    QCOMPARE(pages.at(2).toMap().value("index").toInt(), 3);
    QCOMPARE(pages.at(2).toMap().value("count").toInt(), 2);
    QCOMPARE(pages.at(3).toMap().value("category").toInt(), 2);
    QCOMPARE(pages.at(3).toMap().value("index").toInt(), 5);
    QCOMPARE(pages.at(3).toMap().value("count").toInt(), 1);
    QCOMPARE(pages.at(4).toMap().value("category").toInt(), 10);
    QCOMPARE(pages.at(4).toMap().value("index").toInt(), 6);
    QCOMPARE(pages.at(4).toMap().value("count").toInt(), 1);

    MultipageSortFilterProxyModel pageProxy;
    pageProxy.setProperty("folderId", 0);
    pageProxy.setProperty("sourceSorted", true);
    pageProxy.setProperty("sourceRowStart", 3);
    pageProxy.setProperty("sourceRowCount", 2);
    pageProxy.setProperty("pageId", -1);
    pageProxy.setModel(&proxy);
    QCOMPARE(pageProxy.rowCount(), 2);
    QCOMPARE(pageProxy.data(pageProxy.index(0, 0), Qt::DisplayRole).toString(), QStringLiteral("Charlie"));
    QCOMPARE(pageProxy.data(pageProxy.index(1, 0), Qt::DisplayRole).toString(), QStringLiteral("Delta"));
}

QTEST_MAIN(TestMultipageSortFilterProxyModel)
#include "multipagesortfilterproxymodeltest.moc"
