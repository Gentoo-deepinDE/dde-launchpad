// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Controls 2.15
import org.deepin.dtk 1.0 as D
import org.deepin.launchpad 1.0
import "."

ToolButton {
    id: control
    objectName: "AccountButton"
    Accessible.name: qsTr("Account")
    hoverEnabled: true
    padding: 0

    property int avatarSize: 24
    property string avatarSource: ""

    implicitWidth: avatarSize + 12
    implicitHeight: avatarSize + 12

    function refreshAvatar() {
        avatarSource = LauncherController.userAvatarUrl()
    }

    Component.onCompleted: refreshAvatar()

    Connections {
        target: LauncherController
        function onVisibleChanged(visible) {
            if (visible)
                control.refreshAvatar()
        }
    }

    background: ItemBackground {
        Accessible.ignored: true
        button: control
    }

    contentItem: Item {
        implicitWidth: control.avatarSize
        implicitHeight: control.avatarSize

        Item {
            anchors.centerIn: parent
            width: control.avatarSize
            height: control.avatarSize

            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: Qt.rgba(1, 1, 1, 0.18)
                visible: avatarImage.status !== Image.Ready
                border.width: 1
                border.color: Qt.rgba(1, 1, 1, 0.25)

                Text {
                    anchors.centerIn: parent
                    text: LauncherController.userName().substring(0, 1).toUpperCase()
                    color: control.palette.buttonText
                    font.pixelSize: Math.max(10, Math.round(control.avatarSize * 0.5))
                    font.bold: true
                }
            }

            Image {
                id: avatarImage
                anchors.fill: parent
                source: control.avatarSource
                sourceSize: Qt.size(width * Screen.devicePixelRatio, height * Screen.devicePixelRatio)
                fillMode: Image.PreserveAspectCrop
                smooth: true
                visible: status === Image.Ready
                layer.enabled: visible
                layer.effect: D.OpacityMask {
                    maskSource: Rectangle {
                        width: avatarImage.width
                        height: avatarImage.height
                        radius: width / 2
                        visible: false
                    }
                }
            }
        }
    }

    ToolTip.visible: hovered
    ToolTip.delay: 500
    ToolTip.text: qsTr("Account")
    onClicked: LauncherController.openAccountSettings()
}
