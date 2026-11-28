import QtQuick
import QtQuick.Layouts

import "../Theme.js" as Theme

Item {
    id: root

    property string action
    property string label
    property string value
    property string errorText

    property bool capturing: false

    implicitHeight: layout.implicitHeight

    function startCapture() {
        if (root.capturing)
            return;
        root.capturing = true;
        app.beginHotkeyCapture(root.action);
        keyField.forceActiveFocus();
    }

    function cancelCapture() {
        if (!root.capturing)
            return;
        root.capturing = false;
        app.cancelHotkeyCapture(root.action);
    }

    ColumnLayout {
        id: layout
        anchors.left: parent.left
        anchors.right: parent.right
        spacing: 5

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                Layout.fillWidth: true
                text: root.label
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: 12
            }

            Rectangle {
                id: keyField
                Layout.preferredWidth: 250
                Layout.preferredHeight: 36
                radius: 9
                color: root.capturing ? appTheme.accentFaint : Theme.surfaceRaised
                border.width: 1
                border.color: root.capturing ? appTheme.accent : Theme.border
                focus: root.capturing

                Behavior on border.color {
                    ColorAnimation { duration: 120 }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.startCapture()
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 6
                    spacing: 7

                    Image {
                        source: "qrc:/icons/svg/keyboard.svg"
                        sourceSize.width: 30
                        sourceSize.height: 30
                        Layout.preferredWidth: 15
                        Layout.preferredHeight: 15
                        opacity: 0.6
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.capturing
                            ? qsTr("Нажмите комбинацию…")
                            : (root.value && root.value !== qsTr("Не назначено")
                                   ? root.value : qsTr("Не назначено"))
                        color: root.capturing
                            ? appTheme.accentText
                            : (root.value && root.value !== qsTr("Не назначено")
                                   ? Theme.text : Theme.textMuted)
                        font.family: root.capturing ? Theme.fontFamily : Theme.monoFamily
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }

                    IconButton {
                        visible: !root.capturing
                                 && root.value.length > 0
                                 && root.value !== qsTr("Не назначено")
                        iconSource: "qrc:/icons/svg/close.svg"
                        tip: qsTr("Очистить")
                        buttonSize: 24
                        iconSize: 11
                        onClicked: {
                            root.capturing = false;
                            app.clearHotkey(root.action);
                        }
                    }
                }

                Keys.onPressed: function(event) {
                    if (!root.capturing)
                        return;

                    if (event.isAutoRepeat)
                        return;

                    if (event.key === Qt.Key_Escape) {
                        root.capturing = false;
                        app.cancelHotkeyCapture(root.action);
                        event.accepted = true;
                        return;
                    }

                    if (event.key === Qt.Key_Backspace || event.key === Qt.Key_Delete) {
                        root.capturing = false;
                        app.clearHotkey(root.action);
                        event.accepted = true;
                        return;
                    }

                    if (event.key === Qt.Key_Control || event.key === Qt.Key_Shift
                            || event.key === Qt.Key_Alt || event.key === Qt.Key_Meta) {
                        event.accepted = true;
                        return;
                    }

                    root.capturing = false;
                    app.assignHotkey(root.action, event.nativeVirtualKey,
                                     event.key, event.modifiers);
                    event.accepted = true;
                }

                onActiveFocusChanged: {
                    if (!activeFocus && root.capturing) {
                        root.capturing = false;
                        app.cancelHotkeyCapture(root.action);
                    }
                }
            }
        }

        Text {
            Layout.fillWidth: true
            visible: root.errorText.length > 0 && !root.capturing
            text: root.errorText
            color: Theme.danger
            font.family: Theme.fontFamily
            font.pixelSize: 10
            wrapMode: Text.WordWrap
        }
    }
}
