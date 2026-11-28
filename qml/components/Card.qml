import QtQuick

import "../Theme.js" as Theme

Rectangle {
    id: root

    property int padding: 18
    property color fillColor: Theme.surface
    property color strokeColor: Theme.border

    default property alias contentData: contentArea.data

    color: fillColor
    radius: Theme.radiusLarge
    border.width: 1
    border.color: strokeColor
    implicitWidth: 240
    implicitHeight: 160

    Item {
        id: contentArea
        anchors.fill: parent
        anchors.margins: root.padding
    }
}
