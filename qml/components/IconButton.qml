import QtQuick
import QtQuick.Controls.Basic

import "../Theme.js" as Theme

Item {
    id: root

    property string iconSource
    property string tip
    property bool danger: false
    property int buttonSize: 30
    property int iconSize: 15

    signal clicked()

    implicitWidth: buttonSize
    implicitHeight: buttonSize
    opacity: enabled ? 1.0 : 0.35

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: hoverArea.containsMouse
            ? (root.danger ? Theme.dangerSoft : Theme.surfaceHover)
            : "transparent"
        border.width: hoverArea.containsMouse ? 1 : 0
        border.color: root.danger ? "#553038" : Theme.border

        Behavior on color {
            ColorAnimation { duration: 120 }
        }
    }

    Image {
        anchors.centerIn: parent
        width: root.iconSize
        height: root.iconSize
        source: root.iconSource
        sourceSize.width: root.iconSize * 2
        sourceSize.height: root.iconSize * 2
        fillMode: Image.PreserveAspectFit
        opacity: root.danger && hoverArea.containsMouse ? 1.0 : 0.82
    }

    MouseArea {
        id: hoverArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        enabled: root.enabled
        onClicked: root.clicked()
    }

    ToolTip.visible: hoverArea.containsMouse && root.tip.length > 0
    ToolTip.text: root.tip
    ToolTip.delay: 450
}
