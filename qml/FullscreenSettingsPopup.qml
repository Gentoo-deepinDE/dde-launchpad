// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import org.deepin.dtk 1.0 as D
import org.deepin.dtk.style 1.0 as DStyle

import org.deepin.launchpad 1.0

Popup {
    id: root
    objectName: "FullscreenSettingsPopup"
    Accessible.id: "FullscreenSettingsPopup"

    width: 320
    padding: 16
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: D.FloatingPanel {
        radius: DStyle.Style.popup.radius
        dropShadowColor: null
    }

    contentItem: ColumnLayout {
        spacing: 14

        Label {
            Layout.fillWidth: true
            text: qsTr("Launcher settings")
            font.pixelSize: 16
            font.weight: Font.Medium
            color: root.palette.windowText
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Label {
                Layout.fillWidth: true
                text: qsTr("Scroll direction")
                color: root.palette.windowText
            }

            D.ComboBox {
                id: scrollDirectionBox
                objectName: "FullscreenScrollDirectionBox"
                Accessible.id: "FullscreenSettingsPopup_ScrollDirection"
                Layout.preferredWidth: 140
                flat: true
                textRole: "text"
                valueRole: "value"
                model: [
                    { text: qsTr("Horizontal"), value: false },
                    { text: qsTr("Vertical"), value: true }
                ]
                currentIndex: LauncherController.fullscreenVerticalScroll ? 1 : 0
                onActivated: function(index) {
                    LauncherController.fullscreenVerticalScroll = model[index].value
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Label {
                Layout.fillWidth: true
                text: qsTr("App sorting")
                color: root.palette.windowText
            }

            D.ComboBox {
                id: sortModeBox
                objectName: "FullscreenSortModeBox"
                Accessible.id: "FullscreenSettingsPopup_SortMode"
                Layout.preferredWidth: 140
                flat: true
                textRole: "text"
                valueRole: "value"
                model: LauncherController.fullscreenVerticalScroll
                       ? [
                           { text: qsTr("Custom arrangement"), value: 0 },
                           { text: qsTr("Alphabetical"), value: 1 }
                         ]
                       : [
                           { text: qsTr("Custom arrangement"), value: 0 },
                           { text: qsTr("By category"), value: 2 }
                         ]
                currentIndex: LauncherController.fullscreenSortMode === 0 ? 0 : 1
                onActivated: function(index) {
                    LauncherController.fullscreenSortMode = index === 0 ? 0
                        : (LauncherController.fullscreenVerticalScroll ? 1 : 2)
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 2
            Layout.bottomMargin: 2
            height: 1
            color: Qt.rgba(1, 1, 1, 0.12)
        }

        Button {
            objectName: "FullscreenMoreSettingsButton"
            Accessible.id: "FullscreenSettingsPopup_MoreSettings"
            Layout.fillWidth: true
            text: qsTr("More launcher settings")
            onClicked: {
                root.close()
                LauncherController.openLauncherSettings()
            }
        }
    }
}
