import QtQuick
import QtQuick.Layouts

import "../Theme.js" as Theme

Item {
    id: root

    property int deviceIndex: 0
    property string deviceId: ""
    property string deviceName: ""
    property string deviceDetail: ""
    property string stateText: ""
    property bool deviceActive: false
    property bool deviceDefault: false
    property bool firstItem: false
    property bool lastItem: false

    signal moveUp()
    signal moveDown()
    signal remove()
    signal switchTo()

    implicitHeight: 62

    Rectangle {
        anchors.fill: parent
        radius: 11
        color: root.deviceDefault
            ? appTheme.accentSoft
            : (hoverArea.containsMouse ? Theme.surfaceHover : Theme.surfaceRaised)
        border.width: 1
        border.color: root.deviceDefault ? appTheme.accentBorder : Theme.border

        Behavior on color {
            ColorAnimation { duration: 120 }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 8
        spacing: 11

        Rectangle {
            Layout.preferredWidth: 28
            Layout.preferredHeight: 28
            radius: 8
            color: root.deviceActive
                ? (root.deviceDefault ? Qt.lighter(appTheme.accentSoft, 1.6) : "#1d2935")
                : "#1a2028"

            Text {
                anchors.centerIn: parent
                text: root.deviceIndex + 1
                color: root.deviceActive ? Theme.text : Theme.textMuted
                font.family: Theme.monoFamily
                font.pixelSize: 12
                font.weight: Font.DemiBold
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 3

            RowLayout {
                Layout.fillWidth: true
                spacing: 7

                Text {
                    Layout.fillWidth: true
                    text: root.deviceName
                    color: root.deviceActive ? Theme.text : Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 13
                    font.weight: Font.Medium
                    elide: Text.ElideRight
                }

                Rectangle {
                    visible: root.deviceDefault
                    Layout.preferredHeight: 20
                    Layout.preferredWidth: defaultLabel.implicitWidth + 14
                    radius: 6
                    color: Qt.lighter(appTheme.accentSoft, 1.5)

                    Text {
                        id: defaultLabel
                        anchors.centerIn: parent
                        text: qsTr("По умолчанию")
                        color: appTheme.accentText
                        font.family: Theme.fontFamily
                        font.pixelSize: 10
                        font.weight: Font.DemiBold
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                text: {
                    if (!root.deviceActive)
                        return root.stateText.length > 0 ? root.stateText : qsTr("Недоступно");
                    if (root.deviceDetail.length > 0)
                        return root.stateText + "  ·  " + root.deviceDetail;
                    return root.stateText;
                }
                color: root.deviceActive ? Theme.textMuted : Theme.danger
                font.family: Theme.fontFamily
                font.pixelSize: 11
                elide: Text.ElideRight
            }
        }

        RowLayout {
            spacing: 2

            IconButton {
                iconSource: "qrc:/icons/svg/chevron-up.svg"
                tip: qsTr("Выше")
                buttonSize: 26
                iconSize: 13
                enabled: !root.firstItem
                onClicked: root.moveUp()
            }

            IconButton {
                iconSource: "qrc:/icons/svg/chevron-down.svg"
                tip: qsTr("Ниже")
                buttonSize: 26
                iconSize: 13
                enabled: !root.lastItem
                onClicked: root.moveDown()
            }

            IconButton {
                iconSource: "qrc:/icons/svg/trash.svg"
                tip: qsTr("Убрать из списка")
                danger: true
                buttonSize: 26
                iconSize: 13
                onClicked: root.remove()
            }
        }
    }

    MouseArea {
        id: hoverArea
        anchors.fill: parent
        anchors.rightMargin: 96
        hoverEnabled: true
        acceptedButtons: Qt.NoButton
    }
}
