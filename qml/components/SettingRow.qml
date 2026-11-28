import QtQuick
import QtQuick.Layouts

import "../Theme.js" as Theme

Item {
    id: root

    property string title
    property string description
    property bool checked: false

    signal toggled()

    implicitHeight: rowLayout.implicitHeight + 12

    HoverHandler {
        id: rowHover
    }

    Rectangle {
        anchors.fill: parent
        radius: 9
        color: rowHover.hovered ? Theme.surfaceHover : "transparent"

        Behavior on color {
            ColorAnimation { duration: 120 }
        }
    }

    RowLayout {
        id: rowLayout
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: 6
        anchors.rightMargin: 6
        spacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                text: root.title
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: 13
                font.weight: Font.Medium
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                visible: root.description.length > 0
                text: root.description
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 11
                wrapMode: Text.WordWrap
                lineHeight: 1.15
                maximumLineCount: 2
                elide: Text.ElideRight
            }
        }

        Toggle {
            checked: root.checked
            onToggled: root.toggled()
        }
    }

}
