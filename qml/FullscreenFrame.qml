// SPDX-FileCopyrightText: 2023-2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

//import QtCore
import QtQml.Models 2.15
import QtQuick 2.15
import QtQuick.Layouts 1.15
import QtQuick.Controls 2.15
import QtQuick.Window 2.15
import org.deepin.dtk 1.0
import org.deepin.ds 1.0

import org.deepin.launchpad 1.0
import org.deepin.launchpad.models 1.0
import 'windowed' as WindowedLaunchpad

InputEventItem {
    anchors.fill: parent
    objectName: "FullscreenFrame-InputEventItem"
    inputMethodSource: searchEdit

    property Palette appTextColor: Palette {
        normal {
            common: Qt.rgba(0, 0, 0, 1)
            crystal: Qt.rgba(1, 1, 1, 1)
        }
        normalDark {
            common: Qt.rgba(1, 1, 1, 0.7)
            crystal: Qt.rgba(1, 1, 1, 0.7)
        }
    }

    // ----------- Drag and Drop related functions START -----------
    Label {
        property string currentlyDraggedId
        property string currentlyDraggedIconName

        property bool mergeAnimPending: false
        //被拖拽图标
        property string mergeAnimTargetIcon: ""
        //放下的图标或文件夹
        property string mergeAnimTargetIcon2: ""
        // 鼠标松手位置（窗口坐标）
        property real mergeAnimStartX: 0
        property real mergeAnimStartY: 0

        property real mergeSize: 0
        signal dragEnded()

        id: dndItem
        visible: DebugHelper.qtDebugEnabled
        text: "DnD DEBUG"

        Drag.onActiveChanged: {
            if (Drag.active) {
                text = "Dragging " + currentlyDraggedId
            } else {
                currentlyDraggedId = ""
                currentlyDraggedIconName = ""
                dragEnded()
            }
        }
    }

    function dropOnItem(dragId, dropId, op) {
        dndItem.text = "drag " + dragId + " onto " + dropId + " with " + op
        ItemArrangementProxyModel.commitDndOperation(dragId, dropId, op)
    }

    function dropOnPage(dragId, dropFolderId, pageNumber) {
        dndItem.text = "drag " + dragId + " into " + dropFolderId + " at page " + pageNumber
        ItemArrangementProxyModel.commitDndOperation(dragId, dropFolderId, ItemArrangementProxyModel.DndJoin, pageNumber)
    }
    // ----------- Drag and Drop related functions  END  -----------

    Control {
        Accessible.id: "FullscreenFrame_Control"
        id: baseLayer
        visible: true
        anchors.fill: parent
        focus: true
        objectName: "FullscreenFrame-BaseLayer"

        Window.onActiveChanged: {
            if (Window.active)
                baseLayer.forceActiveFocus()
        }
        
        property real iconScaleFactor: DesktopIntegration.iconScaleFactor
        readonly property bool verticalScroll: LauncherController.fullscreenVerticalScroll
        readonly property bool groupedSort: LauncherController.fullscreenSortMode !== 0
        readonly property bool alphabeticalMode: verticalScroll && groupedSort
        readonly property bool categoryMode: !verticalScroll && groupedSort
        readonly property int pageColumns: 8
        readonly property int pageRows: 4
        readonly property int pageSize: pageColumns * pageRows

        Behavior on iconScaleFactor {
            NumberAnimation {
                duration: 200
                easing.type: Easing.OutQuad
            }
        }

        Shortcut {
            context: Qt.ApplicationShortcut
            sequences: [StandardKey.HelpContents, "F1"]
            onActivated: LauncherController.showHelp()
            onActivatedAmbiguously: LauncherController.showHelp()
        }

        Shortcut {
            context: Qt.ApplicationShortcut
            sequences: ["Ctrl++", "Ctrl+="]
            onActivated: baseLayer.increaseIconScale()
        }

        Shortcut {
            context: Qt.ApplicationShortcut
            sequences: ["Ctrl+-"]
            onActivated: baseLayer.decreaseIconScale()
        }

        readonly property bool isHorizontalDock: DesktopIntegration.dockPosition === Qt.UpArrow || DesktopIntegration.dockPosition === Qt.DownArrow
        readonly property int dockSpacing: {
            var dock = DS.applet("org.deepin.ds.dock")
            return isHorizontalDock ? dock.rootObject.height : dock.rootObject.width 
        }
        leftPadding: (DesktopIntegration.dockPosition === Qt.LeftArrow ? dockSpacing : 0)
        rightPadding: (DesktopIntegration.dockPosition === Qt.RightArrow ? dockSpacing : 0)
        topPadding: (DesktopIntegration.dockPosition === Qt.UpArrow ? dockSpacing : 0) + 20
        bottomPadding: (DesktopIntegration.dockPosition === Qt.DownArrow ? dockSpacing : 0) + 20

        property Palette textColor: appTextColor
        palette.windowText: ColorSelector.textColor

        function increaseIconScale() {
            if (DesktopIntegration.iconScaleFactor < 1.0) {
                DesktopIntegration.iconScaleFactor = Math.min(DesktopIntegration.iconScaleFactor + 0.1, 1.0)
            }
        }

        function decreaseIconScale() {
            if (DesktopIntegration.iconScaleFactor > 0.5) {
                DesktopIntegration.iconScaleFactor = Math.max(DesktopIntegration.iconScaleFactor - 0.1, 0.5)
            }
        }

        function focusCurrentView() {
            if (verticalScroll) {
                if (alphabeticalMode)
                    alphabeticalSectionListView.forceActiveFocus()
                else
                    verticalGridViewContainer.focusView()
            } else {
                listviewPage.focus = true
            }
        }

        function tryToRemoveEmptyPage() {
            ItemArrangementProxyModel.removeEmptyPage()
        }

        DropArea {
            id: dropArea
            property int pageIntent: 0
            readonly property real paddingColumns: 0.5
            readonly property int horizontalPadding:  searchResultGridViewContainer.cellWidth * paddingColumns
            readonly property int verticalPadding: searchResultGridViewContainer.cellHeight * paddingColumns
            anchors.fill: parent
            z: -1
            enabled: !baseLayer.alphabeticalMode && !baseLayer.categoryMode

            property bool createdEmptyPage: false
            function checkDragMove() {
                if (baseLayer.verticalScroll) {
                    if (drag.y < verticalPadding) {
                        pageIntent = -1
                    } else if (drag.y > (height - searchResultGridViewContainer.cellHeight)) {
                        let isLastPage = listviewPage.currentIndex === listviewPage.count - 1
                        if (isLastPage && dropArea.createdEmptyPage) {
                            return
                        }
                        pageIntent = 1
                    } else {
                        pageIntent = 0
                    }
                    return
                }
                if (drag.x < horizontalPadding) {
                    pageIntent = -1
                } else if (drag.x > (width - searchResultGridViewContainer.cellWidth)) {
                    let isLastPage = listviewPage.currentIndex === listviewPage.count - 1
                    if (isLastPage && dropArea.createdEmptyPage) {
                        return
                    }
                    pageIntent = 1
                } else {
                    pageIntent = 0
                }
            }

            keys: ["text/x-dde-launcher-dnd-desktopId"]
            onEntered: {
                if (folderGridViewPopup.opened) {
                    folderGridViewPopup.close()
                }
            }
            onPositionChanged: {
                checkDragMove()
            }
            onDropped: (drop) => {
                           // drop over the left or right boundary of the page, do nothing
                           if (pageIntent !== 0) {
                               pageIntent = 0
                               return
                           }
                           // drop into current page
                           let dragId = drop.getDataAsString("text/x-dde-launcher-dnd-desktopId")
                           dropOnPage(dragId, "internal/folders/0", listviewPage.currentIndex)
                           pageIntent = 0
                       }
            onExited: {
                pageIntent = 0
            }
            onPageIntentChanged: {
                if (pageIntent !== 0) {
                    dndMovePageTimer.restart()
                } else {
                    dndMovePageTimer.stop()
                }
            }

            Timer {
                id: dndMovePageTimer
                interval: 1000
                onTriggered: {
                    if (parent.pageIntent > 0) {
                        let isLastPage = listviewPage.currentIndex === listviewPage.count - 1
                        if (isLastPage && !dropArea.createdEmptyPage) {
                            let newPageIndex = ItemArrangementProxyModel.creatEmptyPage()
                            dropArea.createdEmptyPage = true
                            listviewPage.setCurrentIndex(newPageIndex)
                            parent.pageIntent = 0
                            return
                        } else {
                            incrementPageIndex(listviewPage)
                        }
                    } else if (parent.pageIntent < 0) {
                        decrementPageIndex(listviewPage)
                    }

                    parent.pageIntent = 0
                    if (listviewPage.currentIndex !== 0) {
                        parent.checkDragMove()
                    }
                }
            }

            Connections {
                target: dndItem
                function onDragEnded() {
                    if (dropArea.createdEmptyPage) {
                        baseLayer.tryToRemoveEmptyPage()
                        dropArea.createdEmptyPage = false
                    }
                }
            }
        }

        Timer {
            id: flipPageDelay
            interval: 400
            repeat: false
        }

        background: Image {
            source: DesktopIntegration.isTreeLand() ? undefined : DesktopIntegration.backgroundUrl
            sourceSize: Qt.size(width / 3, height / 3)

            Rectangle {
                Accessible.id: "FullscreenFrame_Rectangle"
                anchors.fill: parent
                color: folderGridViewPopup.visible ? Qt.rgba(0, 0, 0, 0.6)
                                                   : DesktopIntegration.isTreeLand()
                                                       ? "transparent"
                                                       : Qt.rgba(0, 0, 0, 0.5)

                MouseArea {
                    anchors.fill: parent
                    scrollGestureEnabled: false
                    enabled: !folderGridViewPopup.visible
                    onClicked: {
                        if (!DebugHelper.avoidHideWindow) {
                            LauncherController.visible = false
                        }
                    }
                    // TODO: this might not be the correct way to handle wheel
                    onWheel: function(wheel) {
                        // Handle Ctrl+Wheel for icon scaling
                        if (wheel.modifiers & Qt.ControlModifier) {
                            let yDelta = wheel.angleDelta.y / 8
                            if (yDelta > 0) {
                                // Scroll up with Ctrl: increase icon size
                                baseLayer.increaseIconScale()
                            } else if (yDelta < 0) {
                                // Scroll down with Ctrl: decrease icon size
                                baseLayer.decreaseIconScale()
                            }
                            return
                        }
                        
                        // Normal wheel behavior: page switching
                        if (flipPageDelay.running) return
                        let xDelta = wheel.angleDelta.x / 8
                        let yDelta = wheel.angleDelta.y / 8
                        let toPage = 0; // -1 prev, +1 next, 0 don't change
                        if (yDelta !== 0) {
                            toPage = (yDelta > 0) ? -1 : 1
                        } else if (xDelta !== 0) {
                            toPage = (xDelta > 0) ? 1 : -1
                        }
                        if (toPage < 0) {
                            flipPageDelay.start()
                            if (!searchEdit.focus) { // reset keyboard focus when using mouse to flip page, but keep searchEdit focus
                                baseLayer.focus = true
                            }
                            listviewPage.changedByNonKeyboard = true
                            decrementPageIndex(listviewPage)
                        } else if (toPage > 0) {
                            flipPageDelay.start()
                            if (!searchEdit.focus) { // reset keyboard focus when using mouse to flip page, but keep searchEdit focus
                                baseLayer.focus = true
                            }
                            listviewPage.changedByNonKeyboard = true
                            incrementPageIndex(listviewPage)
                        }
                    }
                }
            }
        }

        contentItem: ColumnLayout {

            Control {
                Layout.fillWidth: true
                Layout.fillHeight: false

                leftPadding: 20
                rightPadding: 20

                contentItem: Rectangle {
                    id: fullscreenHeader
                    implicitHeight: 64
                    opacity: folderGridViewPopup.visible ? 0.4 : 1
                    color: "transparent"

                    WindowedLaunchpad.AvatarButton {
                        id: fullscreenAccountBtn
                        objectName: "FullscreenAccountButton"
                        Accessible.id: "FullscreenFrame_AccountButton"
                        avatarSize: 40
                        showUserName: true
                        nameMaxWidth: 220
                        nameSpacing: 10
                        namePixelSize: 16
                        anchors.left: fullscreenHeader.left
                        anchors.verticalCenter: fullscreenHeader.verticalCenter
                        ColorSelector.family: Palette.CrystalColor
                    }

                    ToolButton {
                        id: fullscreenSettingsBtn
                        objectName: "FullscreenSettingsBtn"
                        Accessible.id: "FullscreenFrame_SettingsButton"
                        Accessible.name: qsTr("Launcher settings")
                        width: 44
                        height: 44
                        anchors.right: exitFullscreenBtn.left
                        anchors.rightMargin: 4
                        anchors.verticalCenter: fullscreenHeader.verticalCenter
                        ColorSelector.family: Palette.CrystalColor
                        icon.name: "setting"
                        icon.width: 24
                        icon.height: 24
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                        ToolTip.text: qsTr("Launcher settings")
                        background: WindowedLaunchpad.ItemBackground {
                            Accessible.ignored: true
                            button: fullscreenSettingsBtn
                        }
                        onClicked: {
                            if (fullscreenSettingsPopup.opened) {
                                fullscreenSettingsPopup.close()
                                return
                            }
                            let pos = fullscreenSettingsBtn.mapToItem(baseLayer, 0, 0)
                            fullscreenSettingsPopup.x = Math.max(12, Math.min(baseLayer.width - fullscreenSettingsPopup.width - 12, pos.x + fullscreenSettingsBtn.width - fullscreenSettingsPopup.width))
                            fullscreenSettingsPopup.y = pos.y + fullscreenSettingsBtn.height + 6
                            fullscreenSettingsPopup.open()
                        }
                    }

                    ToolButton {
                        id: exitFullscreenBtn
                        objectName: "ExitFullscreenBtn"
                        Accessible.name: "Exit fullscreen"
                        width: 44
                        height: 44
                        anchors.right: fullscreenHeader.right
                        anchors.verticalCenter: fullscreenHeader.verticalCenter
                        ColorSelector.family: Palette.CrystalColor
                        icon.name: "launcher_exit_fullscreen"
                        icon.width: 24
                        icon.height: 24
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                        ToolTip.text: qsTr("Window Mode")
                        background: WindowedLaunchpad.ItemBackground {
                            Accessible.ignored: true
                            button: exitFullscreenBtn
                        }
                        onClicked: {
                            searchEdit.text = ""
                            LauncherController.setCurrentFrameToWindowedFrame()
                        }
                    }

                    PageIndicator {
                        Accessible.id: "FullscreenFrame_PageIndicator"
                        id: indicator
                        objectName: "Indicator"

                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.verticalCenter: parent.verticalCenter
                        visible: !baseLayer.verticalScroll && count !== 1
                        count: searchResultGridViewContainer.visible ? 1 : listviewPage.count
                        currentIndex: searchResultGridViewContainer.visible ? 1 : listviewPage.currentIndex
                        interactive: true
                        spacing: 12
                        delegate: Rectangle {
                            width: 10
                            height: 10

                            radius: width / 2
                            color: Qt.rgba(255, 255, 255, index === indicator.currentIndex ? 0.9 : pressed ? 0.5 : 0.2)
                            OutsideBoxBorder {
                                anchors.fill: parent
                                radius: parent.radius
                                width: 1
                                color: Qt.rgba(0, 0, 0, 0.1)
                            }
                        }
                        onCurrentIndexChanged: {
                            if (listviewPage.currentIndex !== currentIndex) {
                                listviewPage.changedByNonKeyboard = true
                            }
                        }
                    }
                }
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true

                MultipageSortFilterProxyModel {
                    id: horizontalCategoryModel
                    sourceModel: ItemArrangementProxyModel
                    filterOnlyMode: false
                    categoryMode: true
                    pageId: -1
                    pageSize: baseLayer.pageSize
                    folderId: 0
                }

                ItemsPageModel {
                    id: itemPageModel
                    sourceModel: ItemArrangementProxyModel
                    alphabeticalMode: baseLayer.alphabeticalMode
                    pageSize: baseLayer.pageSize
                    overridePageCount: baseLayer.categoryMode ? horizontalCategoryModel.categoryPages.length : -1
                }

                ListView {
                    Accessible.id: "FullscreenFrame_ListView"
                    id: listviewPage
                    objectName: "ListviewPage"

                    anchors.fill: parent
                    snapMode: ListView.SnapOneItem
                    orientation: baseLayer.verticalScroll ? ListView.Vertical : ListView.Horizontal
                    highlightRangeMode: ListView.StrictlyEnforceRange
                    highlightFollowsCurrentItem: true
                    highlightMoveDuration: 200
                    highlightMoveVelocity: -1
                    cacheBuffer: (orientation === ListView.Vertical ? height : width) * 2

                    activeFocusOnTab: !baseLayer.verticalScroll
                    focus: !baseLayer.verticalScroll
                    visible: searchEdit.text === "" && !baseLayer.verticalScroll
                    interactive: !folderGridViewPopup.visible && dndItem.currentlyDraggedId === ""

                    currentIndex: indicator.currentIndex

                    property bool isDragging: false

                    onFlickStarted: {
                        if (!isDragging) {
                            cancelFlick()
                            if (orientation === ListView.Vertical)
                                contentY = currentIndex * height
                            else
                                contentX = currentIndex * width
                        }
                    }
                    onDragStarted: {
                        isDragging = true
                    }
                    onMovementEnded: {
                        isDragging = false
                    }
                    
                    function setCurrentIndex(index) {
                        listviewPage.currentIndex = index
                        listviewPage.currentIndex = Qt.binding(function() { return indicator.currentIndex })
                    }

                    function resetToFirstPage() {
                        Qt.callLater(function() {
                            changedByNonKeyboard = true
                            previousIndex = -1
                            setCurrentIndex(0)
                            positionViewAtBeginning()
                        })
                    }

                    property int previousIndex: -1
                    property bool changedByNonKeyboard: false
                    model: itemPageModel

                    delegate: FocusScope {
                        Accessible.id: "FullscreenFrame_FocusScope"
                        id: listItem
                        width: listviewPage.width
                        height: listviewPage.height

                        property int viewIndex: index
                        property alias gridViewIndex: gridViewContainer.currentIndex
                        readonly property var categoryPages: horizontalCategoryModel.categoryPages
                        readonly property var categoryInfo: baseLayer.categoryMode && viewIndex < categoryPages.length ? categoryPages[viewIndex] : null
                        readonly property string categoryTitle: categoryInfo ? getCategoryName(categoryInfo.category) : ""
                        readonly property var currentProxyModel: baseLayer.categoryMode ? categoryPageProxy : arrangedProxyModel

                        SortProxyModel {
                            id: arrangedProxyModel
                            sourceModel: MultipageSortFilterProxyModel {
                                filterOnlyMode: true
                                sourceModel: ItemArrangementProxyModel
                                pageId: listItem.viewIndex
                                folderId: 0
                            }
                            sortRole: ItemArrangementProxyModel.IndexInPageRole
                            sortColumn: 0
                        }

                        MultipageSortFilterProxyModel {
                            id: categoryPageProxy
                            sourceModel: horizontalCategoryModel
                            filterOnlyMode: false
                            sourceSorted: true
                            sourceRowStart: listItem.categoryInfo ? listItem.categoryInfo.index : -1
                            sourceRowCount: listItem.categoryInfo ? listItem.categoryInfo.count : 0
                            pageId: -1
                            pageSize: 1
                            folderId: 0
                        }

                        Text {
                            objectName: "HorizontalCategoryTitle"
                            visible: baseLayer.categoryMode && listItem.categoryTitle !== ""
                            text: listItem.categoryTitle
                            x: listItem.width / 18 + 14
                            y: 8
                            color: Qt.rgba(1, 1, 1, 0.95)
                            font.pixelSize: 26
                            font.weight: Font.DemiBold
                            z: 2
                        }

                        MouseArea {
                            anchors.fill: parent
                            acceptedButtons: Qt.RightButton | Qt.LeftButton
                            enabled: !folderGridViewPopup.visible
                            onClicked: function(mouse) {
                                // FIXME: prevent the bug:https://bugreports.qt.io/browse/QTBUG-125139;
                                if (mouse.button === Qt.RightButton) {
                                    mouse.accepted = false;
                                } else if (!DebugHelper.avoidHideWindow) {
                                    LauncherController.visible = false
                                }
                            }
                        }

                        GridViewContainer {
                            Accessible.id: "FullscreenFrame_Pane"
                            id: gridViewContainer
                            objectName: "gridViewContainer"
                            anchors.fill: parent
                            anchors.topMargin: baseLayer.categoryMode ? 44 : 0
                            rows: 4
                            columns: 8
                            paddingColumns: 0.5
                            model: currentProxyModel
                            padding: 10
                            interactive: false
                            focus: true

                            function checkPageSwitchState() {
                                if (listItem.viewIndex !== listviewPage.currentIndex)
                                    return
                                if (listviewPage.previousIndex === -1) {
                                    listviewPage.previousIndex = listviewPage.currentIndex
                                    return
                                }
                                // 如果是通过非键盘方式(滚轮/indicator)翻页，始终将焦点设置到第一个应用
                                if (listviewPage.changedByNonKeyboard) {
                                    gridViewContainer.setPreviousPageSwitch(false)
                                    listviewPage.changedByNonKeyboard = false
                                } else if (listviewPage.currentIndex + 1 === listviewPage.previousIndex || (listviewPage.previousIndex === 0 && listviewPage.currentIndex === listviewPage.count - 1)) {
                                    gridViewContainer.setPreviousPageSwitch(true)
                                } else {
                                    gridViewContainer.setPreviousPageSwitch(false)
                                }
                                // 延迟更新previousIndex，避免重复处理
                                Qt.callLater(function() {
                                    if (typeof listviewPage !== "undefined" && listviewPage)
                                        listviewPage.previousIndex = listviewPage.currentIndex
                                })
                            }
                            function previousPage(selectLastItem) {
                                let pageCount = itemPageModel.rowCount()
                                if (pageCount <= 1) {
                                    gridViewContainer.currentIndex = selectLastItem ? currentProxyModel.count - 1 : 0
                                    return
                                }
                                listviewPage.changedByNonKeyboard = false
                                listviewPage.previousIndex = listItem.viewIndex
                                if (listItem.viewIndex === 0) {
                                    listviewPage.setCurrentIndex(pageCount - 1)
                                } else {
                                    listviewPage.setCurrentIndex(listItem.viewIndex - 1)
                                }
                            }

                            function nextPage() {
                                let pageCount = itemPageModel.rowCount()
                                if (pageCount <= 1) {
                                    gridViewContainer.currentIndex = 0
                                    return
                                }
                                listviewPage.changedByNonKeyboard = false
                                if (listItem.viewIndex === (pageCount - 1) && pageCount > 1) {
                                    listviewPage.previousIndex = 0
                                    listviewPage.setCurrentIndex(0)
                                } else {
                                    let nextPageIndex = listItem.viewIndex + 1
                                    listviewPage.previousIndex = nextPageIndex
                                    listviewPage.setCurrentIndex(nextPageIndex)
                                }
                            }

                            Keys.onLeftPressed: function(event) {
                                if (baseLayer.verticalScroll)
                                    return
                                event.accepted = true

                                let count = currentProxyModel.count
                                if (count === 0) {
                                    return
                                }

                                let current = gridViewContainer.currentIndex
                                if (current > 0) {
                                    gridViewContainer.currentIndex = current - 1
                                    return
                                }

                                previousPage(true)
                            }
                            Keys.onRightPressed: function(event) {
                                if (baseLayer.verticalScroll)
                                    return
                                event.accepted = true

                                let count = currentProxyModel.count
                                if (count === 0) {
                                    return
                                }

                                let current = gridViewContainer.currentIndex
                                if (current < count - 1) {
                                    gridViewContainer.currentIndex = current + 1
                                    return
                                }

                                nextPage()
                            }
                            Keys.onUpPressed: function(event) {
                                if (!baseLayer.verticalScroll)
                                    return
                                event.accepted = true

                                let count = currentProxyModel.count
                                if (count === 0) {
                                    return
                                }

                                let current = gridViewContainer.currentIndex
                                let columns = gridViewContainer.columns
                                if (current >= columns) {
                                    gridViewContainer.currentIndex = current - columns
                                    return
                                }

                                previousPage(true)
                            }
                            Keys.onDownPressed: function(event) {
                                if (!baseLayer.verticalScroll)
                                    return
                                event.accepted = true

                                let count = currentProxyModel.count
                                if (count === 0) {
                                    return
                                }

                                let current = gridViewContainer.currentIndex
                                let columns = gridViewContainer.columns
                                if (current + columns < count) {
                                    gridViewContainer.currentIndex = current + columns
                                    return
                                }

                                nextPage()
                            }
                            opacity: folderGridViewPopup.visible ? 0.2 : 1
                            Behavior on opacity {
                                NumberAnimation { duration: 200; easing.type: Easing.OutQuad }
                            }
                            activeGridViewFocusOnTab: listviewPage.ListView.isCurrentItem
                            itemMove: Transition {
                                id: itemMoveTransition
                                enabled: false
                                NumberAnimation {
                                    properties: "x,y"
                                    duration: 200
                                    easing.type: Easing.OutQuad
                                }
                            }
                            delegate: DropArea {
                                Keys.forwardTo: [iconItemDelegate]

                                property bool isDragHover: false

                                visible: !folderGridViewPopup.visible || folderGridViewPopup.currentFolderId !== Number(model.desktopId.replace("internal/folders/", ""))
                                width: gridViewContainer.cellWidth
                                height: gridViewContainer.cellHeight
                                onEntered: function (drag) {
                                    if (folderGridViewPopup.opened) {
                                        folderGridViewPopup.close()
                                    }
                                    let dragId = drag.getDataAsString("text/x-dde-launcher-dnd-desktopId")
                                    if (dragId !== model.desktopId) {
                                        isDragHover = true
                                    }
                                    dndDropEnterTimer.dragId = dragId
                                    dndDropEnterTimer.restart()
                                }
                                onExited: {
                                    isDragHover = false
                                    dndDropEnterTimer.stop()
                                    dndDropEnterTimer.dragId = ""
                                }
                                onDropped: function (drop) {
                                    isDragHover = false
                                    dndDropEnterTimer.stop()
                                    dndDropEnterTimer.dragId = ""
                                    let dragId = drop.getDataAsString("text/x-dde-launcher-dnd-desktopId")
                                    let op = 0
                                    let sideOpPadding = width / 4
                                    if (drop.x < sideOpPadding) {
                                        op = -1
                                    } else if (drop.x > (width - sideOpPadding)) {
                                        op = 1
                                    }
                                    if (op === 0) {
                                        dndItem.mergeAnimTargetIcon = dndItem.currentlyDraggedIconName
                                        dndItem.mergeAnimTargetIcon2 = !folderIcons ? iconItemDelegate.iconSource : ""
                                        let cursorScene = mapToItem(null, drop.x, drop.y)
                                        let hs = dndItem.Drag.hotSpot
                                        dndItem.mergeAnimStartX = cursorScene.x - hs.x + dndItem.mergeSize / 2
                                        dndItem.mergeAnimStartY = cursorScene.y - hs.y + dndItem.mergeSize / 2
                                        dndItem.mergeAnimPending = true
                                    }
                                    dropOnItem(dragId, model.desktopId, op)
                                    arrangedProxyModel.sort(0)
                                }

                                Timer {
                                    id: dndDropEnterTimer
                                    interval: 400
                                    property string dragId: ""
                                    onTriggered: function() {
                                        if (dragId === "") return
                                        let op = 0
                                        let sideOpPadding = width / 4
                                        if (drag.x < sideOpPadding) {
                                            op = -1
                                        } else if (drag.x > (width - sideOpPadding)) {
                                            op = 1
                                        }
                                        if (op === 0) {
                                            dndDropEnterTimer.restart()
                                            return
                                        }
                                        dropOnItem(dragId, model.desktopId, op)
                                        arrangedProxyModel.sort(0)
                                    }
                                }

                                IconItemDelegate {
                                    Accessible.id: "FullscreenFrame_Pane_2"
                                    id: iconItemDelegate
                                    anchors {
                                        fill: parent
                                        margins: 5
                                    }
                                    enabled: !folderGridViewPopup.visible
                                    dndEnabled: !folderGridViewPopup.opened && !baseLayer.alphabeticalMode && !baseLayer.categoryMode
                                    isDragHover: parent.isDragHover
                                    Drag.mimeData: Helper.generateDragMimeData(model.desktopId)
                                    opacity: dndItem.currentlyDraggedId !== model.desktopId ? 1 : 0
                                    iconSource: (iconName && iconName !== "") ? iconName : "application-x-desktop"
                                    icons: folderIcons
                                    iconScaleFactor: baseLayer.iconScaleFactor
                                    transformOrigin: Item.Center
                                    onItemClicked: {
                                        launchApp(desktopId)
                                    }
                                    onFolderClicked: {
                                        let idStr = model.desktopId
                                        let idNum = Number(idStr.replace("internal/folders/", ""))
                                        let itemPos = mapToItem(baseLayer, x, y)
                                        folderGridViewPopup.currentFolderId = idNum
                                        folderGridViewPopup.startPointX = itemPos.x + width / 2
                                        folderGridViewPopup.startPointY = itemPos.y + height / 2
                                        folderGridViewPopup.open()
                                        folderGridViewPopup.folderName = model.display.startsWith("internal/category/") ? getCategoryName(model.display.substring(18)) : model.display
                                        console.log("open folder id:" + idNum)
                                    }
                                    onMenuTriggered: {
                                        showContextMenu(this, model, { hideMoveToTopMenu: baseLayer.alphabeticalMode || baseLayer.categoryMode })
                                        baseLayer.focus = true
                                    }
                                }
                            }
                            Connections {
                                target: listviewPage
                                function onCurrentIndexChanged() {
                                    gridViewContainer.checkPageSwitchState()
                                }
                            }
                            Connections {
                                target: dropArea
                                function onDropped() {
                                    gridViewContainer.checkPageSwitchState()
                                }
                            }
                            Timer {
                                id: delayedEnableItemMoveTimer
                                interval: 100
                                onTriggered: function() {
                                    itemMoveTransition.enabled = true
                                }
                            }
                            Connections {
                                target: LauncherController
                                function onCurrentFrameChanged() {
                                    // Disable itemMoveTransition on launch for bug https://pms.uniontech.com/bug-view-270945.html
                                    if (LauncherController.currentFrame === "WindowedFrame") {
                                        itemMoveTransition.enabled = false
                                    } else {
                                        delayedEnableItemMoveTimer.restart()
                                    }
                                }
                            }
                            Component.onCompleted: {
                                if (LauncherController.currentFrame === "FullscreenFrame") {
                                    itemMoveTransition.enabled = true
                                }
                                gridViewContainer.checkPageSwitchState()
                            }
                            Component.onDestruction: {
                            }                            
                        }
                    }

                    Component.onCompleted: {
                        listviewPage.setCurrentIndex(0)
                    }
                }

                FreeSortProxyModel {
                    id: verticalArrangedModel
                    sourceModel: ItemArrangementProxyModel
                    sortColumn: 0
                }

                MultipageSortFilterProxyModel {
                    id: verticalAlphabeticalModel
                    filterOnlyMode: false
                    alphabeticalMode: true
                    pageId: -1
                    pageSize: baseLayer.pageSize
                    sourceModel: ItemArrangementProxyModel
                    folderId: 0
                }

                GridViewContainer {
                    Accessible.id: "FullscreenFrame_VerticalPane"
                    id: verticalGridViewContainer
                    objectName: "VerticalGridViewContainer"
                    anchors.fill: parent
                    visible: searchEdit.text === "" && baseLayer.verticalScroll && !baseLayer.alphabeticalMode
                    activeFocusOnTab: baseLayer.verticalScroll && !baseLayer.alphabeticalMode
                    focus: baseLayer.verticalScroll && !baseLayer.alphabeticalMode
                    rows: 0
                    columns: baseLayer.pageColumns
                    paddingColumns: 0.5
                    padding: 10
                    interactive: !folderGridViewPopup.visible
                    model: verticalArrangedModel
                    vScrollBar: ScrollBar {
                        Accessible.id: "FullscreenFrame_VerticalScrollBar"
                        objectName: "VerticalGridViewContainer_ScrollBar"
                        policy: ScrollBar.AsNeeded
                    }

                    delegate: Item {
                        Accessible.id: "FullscreenFrame_VerticalItem"
                        width: verticalGridViewContainer.cellWidth
                        height: verticalGridViewContainer.cellHeight

                        IconItemDelegate {
                            anchors {
                                fill: parent
                                margins: 5
                            }
                            enabled: !folderGridViewPopup.visible
                            dndEnabled: false
                            isDragHover: false
                            iconSource: (iconName && iconName !== "") ? iconName : "application-x-desktop"
                            icons: folderIcons
                            iconScaleFactor: baseLayer.iconScaleFactor
                            transformOrigin: Item.Center
                            onItemClicked: {
                                launchApp(desktopId)
                            }
                            onFolderClicked: {
                                let idStr = model.desktopId
                                let idNum = Number(idStr.replace("internal/folders/", ""))
                                let itemPos = mapToItem(baseLayer, x, y)
                                folderGridViewPopup.currentFolderId = idNum
                                folderGridViewPopup.startPointX = itemPos.x + width / 2
                                folderGridViewPopup.startPointY = itemPos.y + height / 2
                                folderGridViewPopup.open()
                                folderGridViewPopup.folderName = model.display.startsWith("internal/category/") ? getCategoryName(model.display.substring(18)) : model.display
                            }
                            onMenuTriggered: {
                                showContextMenu(this, model, { hideMoveToTopMenu: false })
                                baseLayer.focus = true
                            }
                        }
                    }
                }

                ListView {
                    Accessible.id: "FullscreenFrame_AlphabeticalSectionList"
                    id: alphabeticalSectionListView
                    objectName: "AlphabeticalSectionListView"
                    anchors.fill: parent
                    visible: searchEdit.text === "" && baseLayer.verticalScroll && baseLayer.alphabeticalMode
                    clip: true
                    focus: baseLayer.verticalScroll && baseLayer.alphabeticalMode
                    activeFocusOnTab: baseLayer.verticalScroll && baseLayer.alphabeticalMode
                    interactive: !folderGridViewPopup.visible
                    boundsBehavior: Flickable.StopAtBounds
                    spacing: 8
                    cacheBuffer: 1200
                    model: verticalAlphabeticalModel.alphabetSections
                    ScrollBar.vertical: ScrollBar {
                        Accessible.id: "FullscreenFrame_AlphabeticalScrollBar"
                        objectName: "AlphabeticalSectionListView_ScrollBar"
                        policy: ScrollBar.AsNeeded
                    }

                    delegate: Item {
                        id: alphabeticalSectionDelegate
                        readonly property var sectionInfo: modelData
                        width: alphabeticalSectionListView.width
                        height: sectionAppsGrid.height

                        Text {
                            objectName: "AlphabeticalSectionLetter_" + alphabeticalSectionDelegate.sectionInfo.letter
                            x: Math.max(10, alphabeticalSectionDelegate.width / 36 - width / 2)
                            y: Math.max(8, Math.round(sectionAppsGrid.cellHeight * 0.28))
                            text: alphabeticalSectionDelegate.sectionInfo.letter
                            color: Qt.rgba(1, 1, 1, 0.92)
                            font.pixelSize: 36
                            font.weight: Font.DemiBold
                        }

                        MultipageSortFilterProxyModel {
                            id: sectionAppsModel
                            sourceModel: verticalAlphabeticalModel
                            filterOnlyMode: false
                            alphabeticalMode: true
                            sourceSorted: true
                            sourceRowStart: alphabeticalSectionDelegate.sectionInfo.index
                            sourceRowCount: alphabeticalSectionDelegate.sectionInfo.count
                            pageId: -1
                            pageSize: 1
                            folderId: 0
                        }

                        GridViewContainer {
                            id: sectionAppsGrid
                            objectName: "AlphabeticalSectionGrid_" + alphabeticalSectionDelegate.sectionInfo.letter
                            width: parent.width
                            height: Math.ceil(alphabeticalSectionDelegate.sectionInfo.count / baseLayer.pageColumns) * sectionAppsGrid.cellHeight
                            rows: 0
                            columns: baseLayer.pageColumns
                            paddingColumns: 0.5
                            padding: 10
                            interactive: false
                            focus: false
                            model: sectionAppsModel

                            delegate: Item {
                                Accessible.id: "FullscreenFrame_AlphabeticalItem"
                                width: sectionAppsGrid.cellWidth
                                height: sectionAppsGrid.cellHeight

                                IconItemDelegate {
                                    anchors {
                                        fill: parent
                                        margins: 5
                                    }
                                    enabled: !folderGridViewPopup.visible
                                    dndEnabled: false
                                    isDragHover: false
                                    iconSource: (iconName && iconName !== "") ? iconName : "application-x-desktop"
                                    icons: folderIcons
                                    iconScaleFactor: baseLayer.iconScaleFactor
                                    transformOrigin: Item.Center
                                    onItemClicked: {
                                        launchApp(desktopId)
                                    }
                                    onFolderClicked: {
                                        let idStr = model.desktopId
                                        let idNum = Number(idStr.replace("internal/folders/", ""))
                                        let itemPos = mapToItem(baseLayer, x, y)
                                        folderGridViewPopup.currentFolderId = idNum
                                        folderGridViewPopup.startPointX = itemPos.x + width / 2
                                        folderGridViewPopup.startPointY = itemPos.y + height / 2
                                        folderGridViewPopup.open()
                                        folderGridViewPopup.folderName = model.display.startsWith("internal/category/") ? getCategoryName(model.display.substring(18)) : model.display
                                    }
                                    onMenuTriggered: {
                                        showContextMenu(this, model, { hideMoveToTopMenu: true })
                                        baseLayer.focus = true
                                    }
                                }
                            }
                        }
                    }
                }

                DelegateModel {
                    id: delegateSearchResultModel
                    model: SearchFilterProxyModel
                    delegate: IconItemDelegate {
                        Accessible.id: "FullscreenFrame_Pane_5"
                        iconSource: iconName
                        width: searchResultGridViewContainer.cellWidth
                        height: searchResultGridViewContainer.cellHeight
                        padding: 5
                        iconScaleFactor: baseLayer.iconScaleFactor
                        transformOrigin: Item.Center
                        onItemClicked: {
                            launchApp(desktopId)
                        }
                        onMenuTriggered: {
                            showContextMenu(this, model)
                        }
                    }
                }

                GridViewContainer {
                    Accessible.id: "FullscreenFrame_Pane_6"
                    id: searchResultGridViewContainer
                    objectName: "SearchResultGridViewContainer"
                    Accessible.role: Accessible.Pane

                    anchors.fill: parent
                    visible: searchEdit.text !== ""
                    activeFocusOnTab: visible && gridViewFocus
                    focus: true
                    alwaysShowHighlighted: true

                    rows: 4
                    columns: 8
                    paddingColumns: 0.5
                    placeholderIcon: "search_no_result"
                    placeholderText: qsTranslate("SearchResultView", "No search results")
                    placeholderIconSize: 256
                    model: delegateSearchResultModel
                    padding: 10
                    interactive: true
                    vScrollBar: ScrollBar {
                        Accessible.id: "FullscreenFrame_ScrollBar"
                        objectName: "GridViewContainer_ScrollBar"
                        visible: parent.model.count > 4 * 8
                        active: parent.model.count > 4 * 8
                    }
                }
            }


            SearchEdit {
                Accessible.id: "FullscreenFrame_SearchEdit"
                id: searchEdit
                objectName: "FullscreenSearchEdit"

                Layout.alignment: Qt.AlignHCenter
                implicitWidth: (parent.width / 2) > 280 ? 280 : (parent.width / 2)
                opacity: folderGridViewPopup.visible ? 0.4 : 1

                property Palette iconPalette: Palette {
                    normal {
                        crystal: Qt.rgba(1, 1, 1, 1)
                    }
                    normalDark {
                        crystal: Qt.rgba(1, 1, 1, 1)
                    }
                }
                placeholderTextColor: palette.brightText
                palette.windowText: ColorSelector.iconPalette

                KeyNavigation.up: searchEdit.text === "" ? (baseLayer.verticalScroll ? (baseLayer.alphabeticalMode ? alphabeticalSectionListView : verticalGridViewContainer) : listviewPage) : searchResultGridViewContainer
                KeyNavigation.down: KeyNavigation.up
                Keys.onReturnPressed: {
                    if (searchEdit.text === "") {
                        baseLayer.focusCurrentView()
                    } else {
                        searchResultGridViewContainer.currentItem?.itemClicked()
                    }
                }
                onTextChanged: {
                    searchEdit.focus = true
                    SearchFilterProxyModel.setFilterRegularExpression(text.trim())
                    // reset highlighted item
                    if (searchResultGridViewContainer.visible) {
                        if (delegateSearchResultModel.count > 0) {
                            searchResultGridViewContainer.currentIndex = 0
                        }
                    }
                }
            }
        }

        FullscreenSettingsPopup {
            id: fullscreenSettingsPopup
            objectName: "FullscreenSettingsPopup"
        }

        FolderGridViewPopup {
            id: folderGridViewPopup
            objectName: "FolderGridViewPopup"
            cs: searchResultGridViewContainer.cellHeight
            centerPosition: Qt.point(curPointX, curPointY)

            property int startPointX: 0
            property int startPointY: 0
            readonly property point endPoint: Qt.point((parent.width - parent.rightPadding + parent.leftPadding) / 2, (parent.height - parent.bottomPadding + parent.topPadding) / 2)
            property int curPointX: 0
            property int curPointY: 0

            enter: Transition {
                ParallelAnimation {
                    NumberAnimation {
                        duration: 200
                        properties: "scale"
                        easing.type: Easing.OutQuad
                        from: 0.2
                        to: 1
                    }
                    NumberAnimation {
                        duration: 200
                        properties: "curPointX"
                        easing.type: Easing.OutQuad
                        from: folderGridViewPopup.startPointX
                        to: folderGridViewPopup.endPoint.x
                    }
                    NumberAnimation {
                        duration: 200
                        properties: "curPointY"
                        easing.type: Easing.OutQuad
                        from: folderGridViewPopup.startPointY
                        to: folderGridViewPopup.endPoint.y
                    }
                }
            }

            exit: Transition {
                ParallelAnimation {
                    NumberAnimation {
                        duration: 200
                        properties: "scale"
                        easing.type: Easing.InQuad
                        from: 1
                        to: 0.2
                    }
                    NumberAnimation {
                        duration: 200
                        properties: "curPointX"
                        easing.type: Easing.InQuad
                        to: folderGridViewPopup.startPointX
                        from: folderGridViewPopup.endPoint.x
                    }
                    NumberAnimation {
                        duration: 200
                        properties: "curPointY"
                        easing.type: Easing.InQuad
                        to: folderGridViewPopup.startPointY
                        from: folderGridViewPopup.endPoint.y
                    }
                }
            }
        }

        Keys.forwardTo: [searchEdit]
        Keys.onPressed: function(event) {
            if (baseLayer.focus === true) {
                // the SearchEdit will catch the key event first, and events that it won't accept will then got here
                switch (event.key) {
                case Qt.Key_Up:
                case Qt.Key_Down:
                case Qt.Key_Left:
                case Qt.Key_Right:
                case Qt.Key_Enter:
                case Qt.Key_Return:
                    baseLayer.focusCurrentView()
                }
            }
        }

        Keys.onEscapePressed: {
            if (!DebugHelper.avoidHideWindow) {
                LauncherController.visible = false;
            }
        }

        Connections {
            target: LauncherController
            function onVisibleChanged() {
                if (LauncherController.visible) {
                    if (LauncherController.currentFrame !== "FullscreenFrame")
                        return
                    baseLayer.forceActiveFocus()
                    Qt.callLater(() => {
                        if (baseLayer.Window.active && !baseLayer.activeFocus && !searchEdit.activeFocus) {
                            console.warn("[LaunchpadFocus] FullscreenFrame: BUG_WARNING - baseLayer failed to acquire activeFocus after forceActiveFocus()!")
                        }
                        if (baseLayer.verticalScroll) {
                            verticalGridViewContainer.resetView()
                            alphabeticalSectionListView.currentIndex = 0
                            alphabeticalSectionListView.positionViewAtBeginning()
                        } else {
                            listviewPage.positionViewAtBeginning()
                        }
                    })
                    return
                }
                // clear searchEdit text
                searchEdit.text = ""
                if (listviewPage.currentItem) {
                    listviewPage.currentItem.gridViewIndex = 0
                }
                verticalGridViewContainer.resetView()
                alphabeticalSectionListView.positionViewAtBeginning()
                // close folder popup
                if (folderGridViewPopup.visible) folderGridViewPopup.close()
                // reset(remove) keyboard focus
                baseLayer.focus = true
            }
            function onCurrentFrameChanged() {
                if (LauncherController.currentFrame === "FullscreenFrame") {
                    listviewPage.changedByNonKeyboard = true
                    listviewPage.setCurrentIndex(0)
                }
            }
            function resetVerticalViews() {
                Qt.callLater(function() {
                    verticalGridViewContainer.resetView()
                    alphabeticalSectionListView.positionViewAtBeginning()
                })
            }
            function onFullscreenVerticalScrollChanged() {
                if (LauncherController.currentFrame === "FullscreenFrame") {
                    listviewPage.resetToFirstPage()
                    resetVerticalViews()
                }
            }
            function onFullscreenSortModeChanged() {
                if (LauncherController.currentFrame === "FullscreenFrame") {
                    listviewPage.resetToFirstPage()
                    resetVerticalViews()
                }
            }
        }
    }
    onInputReceived: function(text){
        if (searchEdit.text !== "" || searchEdit.focus !== true) {
            searchEdit.text = text
            searchEdit.focus = true
        }
    }
}


