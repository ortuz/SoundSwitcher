import QtQuick

import "../Theme.js" as Theme

Item {
    id: root

    property bool checked: false
    signal toggled()

    implicitWidth: 42
    implicitHeight: 24
    opacity: enabled ? 1.0 : 0.4

    Rectangle {
        id: track
        anchors.fill: parent
        radius: height / 2
        color: root.checked ? appTheme.accent : Theme.track
        border.width: 1
        border.color: root.checked ? appTheme.accentText : Theme.borderStrong

        Behavior on color {
            ColorAnimation { duration: 140 }
        }
    }

    Rectangle {
        id: thumb
        width: 18
        height: 18
        radius: 9
        y: 3
        x: root.checked ? track.width - width - 3 : 3
        color: root.checked ? appTheme.onAccent : Theme.textSecondary

        Behavior on x {
            NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
        }
        Behavior on color {
            ColorAnimation { duration: 140 }
        }
    }

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        enabled: root.enabled
        onClicked: root.toggled()
    }
}
