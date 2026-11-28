import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts
import QtQuick.Window

import "Theme.js" as Theme
import "components"

Window {
    id: window

    width: 1000
    height: 760
    minimumWidth: 900
    minimumHeight: 700
    visible: false
    color: "transparent"
    title: qsTr("Sound Switcher")
    flags: Qt.Window | Qt.FramelessWindowHint

    readonly property var accentPresets: [
        { name: qsTr("Мята"), color: "#43e3a7" },
        { name: qsTr("Океан"), color: "#4aa8ff" },
        { name: qsTr("Фиалка"), color: "#a78bfa" },
        { name: qsTr("Роза"), color: "#ff7ab6" },
        { name: qsTr("Янтарь"), color: "#ffb547" },
        { name: qsTr("Коралл"), color: "#ff7a66" }
    ]

    readonly property var customAccentColors: {
        var colors = []
        for (var row = 0; row < 3; ++row) {
            var saturation = row === 0 ? 0.72 : (row === 1 ? 0.42 : 0.9)
            var value = row === 0 ? 0.95 : (row === 1 ? 1.0 : 0.68)
            for (var index = 0; index < 8; ++index)
                colors.push(Qt.hsva(index / 8.0, saturation, value, 1.0))
        }
        return colors
    }

    function hideToTray() {
        app.cancelAllHotkeyCaptures();
        window.hide();
    }

    function showToast(message, isError) {
        toast.messageText = message;
        toast.isError = isError;
        toast.opacity = 1;
        toastTimer.restart();
    }

    onClosing: function(close) {
        close.accepted = false;
        hideToTray();
    }

    onVisibilityChanged: function() {
        if (window.visibility === Window.Minimized) {
            window.hide();
        } else if (window.visibility === Window.Hidden) {
            app.cancelAllHotkeyCaptures();
            toast.opacity = 0;
        }
    }

    Rectangle {
        id: shell
        anchors.fill: parent
        radius: 16
        clip: true
        color: Theme.bg
        border.width: 1
        border.color: Theme.borderStrong

        Rectangle {
            anchors.fill: parent
            radius: shell.radius
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#0d1720" }
                GradientStop { position: 0.55; color: Theme.bg }
                GradientStop { position: 1.0; color: "#090e14" }
            }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: 2
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: "transparent" }
                GradientStop { position: 0.25; color: appTheme.accentBorder }
                GradientStop { position: 0.55; color: appTheme.accent }
                GradientStop { position: 0.8; color: appTheme.accentBorder }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // ---------------------------------------------------------------- title bar
            Item {
                id: titleBar
                Layout.fillWidth: true
                Layout.preferredHeight: 66
                z: 5

                MouseArea {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: parent.width - 260
                    acceptedButtons: Qt.LeftButton
                    onPressed: window.startSystemMove()
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 24
                    anchors.rightMargin: 14
                    spacing: 12

                    Image {
                        source: app.themeIconSource
                        sourceSize.width: 96
                        sourceSize.height: 96
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 34
                        fillMode: Image.PreserveAspectFit
                        cache: false
                    }

                    ColumnLayout {
                        spacing: 0

                        Text {
                            text: qsTr("Sound Switcher")
                            color: Theme.text
                            font.family: Theme.fontFamily
                            font.pixelSize: 15
                            font.weight: Font.DemiBold
                        }

                        Text {
                            text: qsTr("Аудиопереключатель")
                            color: Theme.textMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: 10
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Rectangle {
                        visible: app.trayAvailable
                        Layout.preferredHeight: 24
                        Layout.preferredWidth: trayStatus.implicitWidth + 22
                        radius: 12
                        color: appTheme.accentFaint
                        border.width: 1
                        border.color: appTheme.accentBorder

                        RowLayout {
                            id: trayStatus
                            anchors.centerIn: parent
                            spacing: 6

                            Rectangle {
                                Layout.preferredWidth: 6
                                Layout.preferredHeight: 6
                                radius: 3
                                color: appTheme.accent
                            }

                            Text {
                                text: qsTr("В трее")
                                color: Theme.textSecondary
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                        }
                        }
                    }

                    IconButton {
                        iconSource: "qrc:/icons/svg/minimize.svg"
                        tip: qsTr("Свернуть в трей")
                        buttonSize: 32
                        iconSize: 14
                        onClicked: window.hideToTray()
                    }

                    IconButton {
                        iconSource: "qrc:/icons/svg/close.svg"
                        tip: qsTr("Скрыть в трей (программа продолжит работать)")
                        buttonSize: 32
                        iconSize: 14
                        onClicked: window.hideToTray()
                    }
                }
            }

            // ------------------------------------------------------------------- content
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 24
                    anchors.rightMargin: 24
                    anchors.topMargin: 4
                    anchors.bottomMargin: 18
                    spacing: 16

                    // --------------------------------------------------------- current device
                    Rectangle {
                        id: hero
                        Layout.fillWidth: true
                        Layout.preferredHeight: 118
                        radius: Theme.radiusLarge
                        color: appTheme.accentFaint
                        border.width: 1
                        border.color: appTheme.accentBorder

                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop { position: 0.0; color: appTheme.accentFaint }
                            GradientStop { position: 0.55; color: Theme.surface }
                            GradientStop { position: 1.0; color: Theme.surfaceRaised }
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 22
                            anchors.rightMargin: 20
                            spacing: 18

                            Rectangle {
                                Layout.preferredWidth: 58
                                Layout.preferredHeight: 58
                                radius: 17
                                color: appTheme.accentSoft
                                border.width: 1
                                border.color: appTheme.accentBorder

                                Image {
                                    anchors.centerIn: parent
                                    source: "qrc:/icons/svg/speaker.svg"
                                    sourceSize.width: 52
                                    sourceSize.height: 52
                                    width: 27
                                    height: 27
                                    opacity: 0.95
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.minimumWidth: 180
                                spacing: 3

                                Text {
                                    text: qsTr("СЕЙЧАС В СИСТЕМЕ")
                                    color: appTheme.accentText
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 9
                                    font.weight: Font.DemiBold
                                    font.letterSpacing: 1.4
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: app.currentDeviceName
                                    color: Theme.text
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 22
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideRight
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: app.currentDeviceDetail
                                    color: Theme.textMuted
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 11
                                    elide: Text.ElideRight
                                }
                            }

                            Rectangle {
                                Layout.preferredWidth: 1
                                Layout.preferredHeight: 54
                                color: Theme.border
                            }

                            ColumnLayout {
                                Layout.preferredWidth: 170
                                spacing: 4

                                Text {
                                    text: qsTr("ДАЛЕЕ")
                                    color: Theme.textMuted
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 9
                                    font.weight: Font.DemiBold
                                    font.letterSpacing: 1.4
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: app.nextDeviceName
                                    color: Theme.textSecondary
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 12
                                    elide: Text.ElideRight
                                }

                                Item { Layout.fillHeight: true }
                            }

                            AppButton {
                                text: qsTr("Переключить")
                                iconSource: appTheme.darkOnAccent
                                    ? "qrc:/icons/svg/refresh-ink.svg"
                                    : "qrc:/icons/svg/refresh.svg"
                                accent: true
                                onClicked: app.switchNext()
                            }
                        }
                    }

                    // ---------------------------------------------------------- two columns
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 16

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            spacing: 14

                        Card {
                            id: devicesCard
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            padding: 18

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 12

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2

                                        Text {
                                            text: qsTr("Устройства вывода")
                                            color: Theme.text
                                            font.family: Theme.fontFamily
                                            font.pixelSize: 16
                                            font.weight: Font.DemiBold
                                        }

                                        Text {
                                            text: qsTr("ЛКМ по значку в трее переключает по кругу")
                                            color: Theme.textMuted
                                            font.family: Theme.fontFamily
                                            font.pixelSize: 10
                                            elide: Text.ElideRight
                                        }
                                    }

                                    Rectangle {
                                        Layout.preferredHeight: 24
                                        Layout.preferredWidth: activeCounter.implicitWidth + 18
                                        radius: 7
                                        color: "#17222d"

                                        Text {
                                            id: activeCounter
                                            anchors.centerIn: parent
                                            text: app.activeConfiguredCount + " / " + app.configuredCount
                                            color: Theme.textSecondary
                                            font.family: Theme.monoFamily
                                            font.pixelSize: 10
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 7

                                    ComboBox {
                                        id: devicePicker
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 38
                                        model: app.availableModel
                                        textRole: "name"
                                        valueRole: "deviceId"
                                        enabled: app.availableCount > 0
                                        leftPadding: 0
                                        rightPadding: 0
                                        topPadding: 0
                                        bottomPadding: 0
                                        displayText: count > 0 ? currentText : qsTr("Нет новых устройств")

                                        onCountChanged: {
                                            if (count > 0 && (currentIndex < 0 || currentIndex >= count))
                                                currentIndex = 0;
                                        }

                                        Component.onCompleted: {
                                            if (count > 0)
                                                currentIndex = 0;
                                        }

                                        background: Rectangle {
                                            radius: 9
                                            color: devicePicker.enabled
                                                ? (devicePicker.hovered ? Theme.surfaceHover : Theme.surfaceRaised)
                                                : "#111820"
                                            border.width: 1
                                            border.color: devicePicker.activeFocus
                                                ? appTheme.accent : Theme.border
                                        }

                                        contentItem: Text {
                                            leftPadding: 12
                                            rightPadding: 30
                                            text: devicePicker.displayText
                                            color: devicePicker.enabled ? Theme.text : Theme.textMuted
                                            font.family: Theme.fontFamily
                                            font.pixelSize: 12
                                            verticalAlignment: Text.AlignVCenter
                                            elide: Text.ElideRight
                                        }

                                        indicator: Image {
                                            x: devicePicker.width - width - 11
                                            y: (devicePicker.height - height) / 2
                                            width: 13
                                            height: 13
                                            source: "qrc:/icons/svg/chevron-down.svg"
                                            sourceSize.width: 26
                                            sourceSize.height: 26
                                            opacity: 0.55
                                        }

                                        popup: Popup {
                                            y: devicePicker.height + 6
                                            width: devicePicker.width
                                            padding: 6
                                            modal: true
                                            focus: true

                                            contentItem: ListView {
                                                implicitHeight: Math.min(contentHeight, 260)
                                                clip: true
                                                model: devicePicker.popup.visible
                                                    ? devicePicker.delegateModel : null
                                                currentIndex: devicePicker.highlightedIndex
                                                boundsBehavior: Flickable.StopAtBounds

                                                ScrollIndicator.vertical: ScrollIndicator {}
                                            }

                                            background: Rectangle {
                                                color: Theme.surfaceRaised
                                                radius: 10
                                                border.width: 1
                                                border.color: Theme.borderStrong
                                            }
                                        }

                                        delegate: ItemDelegate {
                                            id: pickerDelegate
                                            width: devicePicker.popup.width - 12
                                            height: 38

                                            contentItem: RowLayout {
                                                spacing: 8

                                                Text {
                                                    Layout.fillWidth: true
                                                    text: model.name
                                                    color: pickerDelegate.enabled
                                                        ? Theme.text : Theme.textMuted
                                                    font.family: Theme.fontFamily
                                                    font.pixelSize: 12
                                                    elide: Text.ElideRight
                                                }

                                            }

                                            background: Rectangle {
                                                radius: 7
                                                color: pickerDelegate.highlighted
                                                    ? Theme.surfaceHover : "transparent"
                                            }
                                        }
                                    }

                                    IconButton {
                                        iconSource: "qrc:/icons/svg/refresh.svg"
                                        tip: qsTr("Обновить список")
                                        buttonSize: 38
                                        iconSize: 15
                                        onClicked: app.refreshDevices()
                                    }

                                    AppButton {
                                        text: qsTr("Добавить")
                                        iconSource: "qrc:/icons/svg/plus.svg"
                                        enabled: app.availableCount > 0
                                        onClicked: {
                                            if (devicePicker.currentValue)
                                                app.addDevice(devicePicker.currentValue);
                                        }
                                    }
                                }

                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 1
                                    color: Theme.border
                                }

                                Item {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true

                                    ListView {
                                        id: deviceList
                                        anchors.fill: parent
                                        clip: true
                                        spacing: 7
                                        model: app.chainModel
                                        boundsBehavior: Flickable.StopAtBounds

                                        ScrollBar.vertical: ScrollBar {
                                            policy: ScrollBar.AsNeeded
                                            palette.mid: Theme.borderStrong
                                            palette.dark: Theme.textSecondary
                                        }

                                        delegate: DeviceRow {
                                            width: deviceList.width
                                            deviceIndex: index
                                            deviceName: model.name
                                            deviceDetail: model.detail
                                            stateText: model.stateLabel
                                            deviceActive: model.active
                                            deviceDefault: model.isDefault
                                            firstItem: index === 0
                                            lastItem: index === app.configuredCount - 1
                                            onMoveUp: app.moveDevice(index, -1)
                                            onMoveDown: app.moveDevice(index, 1)
                                            onRemove: app.removeDevice(index)
                                        }
                                    }

                                    ColumnLayout {
                                        anchors.centerIn: parent
                                        width: parent.width - 40
                                        spacing: 8
                                        visible: app.configuredCount === 0

                                        Text {
                                            Layout.alignment: Qt.AlignHCenter
                                            text: qsTr("Список пока пуст")
                                            color: Theme.textSecondary
                                            font.family: Theme.fontFamily
                                            font.pixelSize: 13
                                            font.weight: Font.Medium
                                        }

                                        Text {
                                            Layout.alignment: Qt.AlignHCenter
                                            Layout.fillWidth: true
                                            text: qsTr("Добавьте хотя бы одно устройство вывода из списка выше.")
                                            color: Theme.textMuted
                                            font.family: Theme.fontFamily
                                            font.pixelSize: 11
                                            horizontalAlignment: Text.AlignHCenter
                                            wrapMode: Text.WordWrap
                                        }
                                    }
                                }
                            }
                        }

                        Card {
                            id: hotkeysCard
                            Layout.fillWidth: true
                            padding: 16
                            implicitHeight: hotkeysColumn.implicitHeight + 32

                            ColumnLayout {
                                id: hotkeysColumn
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                spacing: 9

                                RowLayout {
                                    Layout.fillWidth: true

                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Горячие клавиши")
                                        color: Theme.text
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 14
                                        font.weight: Font.DemiBold
                                    }

                                    Text {
                                        text: qsTr("работают в любом приложении")
                                        color: Theme.textMuted
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 9
                                    }
                                }

                                HotkeyField {
                                    Layout.fillWidth: true
                                    action: "next"
                                    label: qsTr("Следующее")
                                    value: app.hotkeyNextText
                                    errorText: app.hotkeyNextError
                                }

                                HotkeyField {
                                    Layout.fillWidth: true
                                    action: "previous"
                                    label: qsTr("Предыдущее")
                                    value: app.hotkeyPreviousText
                                    errorText: app.hotkeyPreviousError
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Нажмите на поле и введите сочетание. Backspace — очистить, Esc — отмена.")
                                    color: Theme.textMuted
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 9
                                    wrapMode: Text.WordWrap
                                    lineHeight: 1.15
                                }
                            }
                        }

                        }

                        ScrollView {
                            id: settingsScroll
                            Layout.preferredWidth: 352
                            Layout.fillHeight: true
                            clip: true
                            contentWidth: availableWidth
                            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                            ScrollBar.vertical.policy: ScrollBar.AsNeeded
                            ScrollBar.vertical.palette.mid: Theme.borderStrong
                            ScrollBar.vertical.palette.dark: Theme.textSecondary
                            background: Item {}

                            ColumnLayout {
                                width: settingsScroll.availableWidth
                                spacing: 14

                                // ------------------------------------------------- appearance
                                Card {
                                    id: appearanceCard
                                    Layout.fillWidth: true
                                    padding: 14
                                    implicitHeight: appearanceColumn.implicitHeight + 28

                                    ColumnLayout {
                                        id: appearanceColumn
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.top: parent.top
                                        spacing: 8

                                        RowLayout {
                                            Layout.fillWidth: true

                                            Text {
                                                Layout.fillWidth: true
                                                text: qsTr("Внешний вид")
                                                color: Theme.text
                                                font.family: Theme.fontFamily
                                                font.pixelSize: 14
                                                font.weight: Font.DemiBold
                                            }

                                            Text {
                                                text: appTheme.baseHex.toUpperCase()
                                                color: Theme.textMuted
                                                font.family: Theme.monoFamily
                                                font.pixelSize: 9
                                            }
                                        }

                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 10

                                            Rectangle {
                                                Layout.preferredWidth: 44
                                                Layout.preferredHeight: 44
                                                radius: 11
                                                color: "#0d151d"
                                                border.width: 1
                                                border.color: Theme.border

                                                Image {
                                                    anchors.fill: parent
                                                    anchors.margins: 5
                                                    source: app.trayIconPreviewSource
                                                    sourceSize.width: 88
                                                    sourceSize.height: 88
                                                    fillMode: Image.PreserveAspectFit
                                                    cache: false
                                                }
                                            }

                                            ColumnLayout {
                                                Layout.fillWidth: true
                                                spacing: 2

                                                Text {
                                                    Layout.fillWidth: true
                                                    text: app.trayIconLabel
                                                    color: Theme.textSecondary
                                                    font.family: Theme.fontFamily
                                                    font.pixelSize: 10
                                                    elide: Text.ElideMiddle
                                                }

                                                Text {
                                                    Layout.fillWidth: true
                                                    text: qsTr("Иконка и цвет применяются сразу")
                                                    color: Theme.textMuted
                                                    font.family: Theme.fontFamily
                                                    font.pixelSize: 9
                                                    elide: Text.ElideRight
                                                }
                                            }

                                            IconButton {
                                                iconSource: "qrc:/icons/svg/folder.svg"
                                                tip: qsTr("Выбрать файл значка")
                                                buttonSize: 30
                                                iconSize: 14
                                                onClicked: iconDialog.open()
                                            }

                                            IconButton {
                                                iconSource: "qrc:/icons/svg/reset.svg"
                                                tip: qsTr("Вернуть стандартный значок")
                                                buttonSize: 30
                                                iconSize: 14
                                                visible: app.hasCustomTrayIcon
                                                onClicked: app.resetTrayIcon()
                                            }
                                        }

                                        Rectangle {
                                            Layout.fillWidth: true
                                            Layout.preferredHeight: 1
                                            color: Theme.border
                                        }

                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 7

                                            Text {
                                                text: qsTr("Цвет")
                                                color: Theme.textMuted
                                                font.family: Theme.fontFamily
                                                font.pixelSize: 10
                                            }

                                            Row {
                                                spacing: 6

                                                Repeater {
                                                    model: window.accentPresets

                                                    Item {
                                                        id: swatch
                                                        width: 26
                                                        height: 26

                                                        property bool selected:
                                                            appTheme.baseHex.toLowerCase() === modelData.color

                                                        Rectangle {
                                                            anchors.centerIn: parent
                                                            width: 26
                                                            height: 26
                                                            radius: 13
                                                            color: "transparent"
                                                            border.width: swatch.selected ? 1.5 : 0
                                                            border.color: Theme.text
                                                        }

                                                        Rectangle {
                                                            anchors.centerIn: parent
                                                            width: 20
                                                            height: 20
                                                            radius: 10
                                                            color: modelData.color
                                                            border.width: 1
                                                            border.color: "#40ffffff"
                                                        }

                                                        MouseArea {
                                                            id: swatchHover
                                                            anchors.fill: parent
                                                            hoverEnabled: true
                                                            cursorShape: Qt.PointingHandCursor
                                                            onClicked: app.setAccentColor(modelData.color)
                                                        }

                                                        ToolTip.visible: swatchHover.containsMouse
                                                        ToolTip.text: modelData.name
                                                        ToolTip.delay: 350
                                                    }
                                                }
                                            }

                                            Item { Layout.fillWidth: true }

                                            AppButton {
                                                text: qsTr("Свой…")
                                                quiet: true
                                                implicitHeight: 26
                                                implicitWidth: 64
                                                onClicked: accentPopup.openWith(appTheme.baseColor)
                                            }
                                        }
                                    }
                                }

                                // ---------------------------------------------------- behavior
                                Card {
                                    id: behaviorCard
                                    Layout.fillWidth: true
                                    padding: 16
                                    implicitHeight: behaviorColumn.implicitHeight + 32

                                    ColumnLayout {
                                        id: behaviorColumn
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.top: parent.top
                                        spacing: 2

                                        Text {
                                            text: qsTr("Поведение")
                                            color: Theme.text
                                            font.family: Theme.fontFamily
                                            font.pixelSize: 14
                                            font.weight: Font.DemiBold
                                        }

                                        SettingRow {
                                            Layout.fillWidth: true
                                            title: qsTr("Уведомления")
                                            description: qsTr("Показывать уведомление при переключении")
                                            checked: app.notificationsEnabled
                                            onToggled: app.notificationsEnabled = !app.notificationsEnabled
                                        }

                                        SettingRow {
                                            Layout.fillWidth: true
                                            title: qsTr("Запускать в трее")
                                            description: qsTr("Не открывать окно при запуске")
                                            checked: app.startMinimized
                                            onToggled: app.startMinimized = !app.startMinimized
                                        }

                                        SettingRow {
                                            Layout.fillWidth: true
                                            title: qsTr("Автозапуск")
                                            description: qsTr("Запускать вместе с Windows")
                                            checked: app.autostartEnabled
                                            onToggled: app.autostartEnabled = !app.autostartEnabled
                                        }

                                        SettingRow {
                                            Layout.fillWidth: true
                                            title: qsTr("Устройство связи")
                                            description: qsTr("Менять также вывод для звонков")
                                            checked: app.setCommunications
                                            onToggled: app.setCommunications = !app.setCommunications
                                        }

                                        Rectangle {
                                            Layout.fillWidth: true
                                            Layout.preferredHeight: 1
                                            Layout.topMargin: 6
                                            Layout.bottomMargin: 5
                                            color: Theme.border
                                        }

                                        RowLayout {
                                            Layout.fillWidth: true
                                            Layout.leftMargin: 6
                                            Layout.rightMargin: 6
                                            spacing: 8

                                            Text {
                                                Layout.fillWidth: true
                                                text: qsTr("Язык")
                                                color: Theme.text
                                                font.family: Theme.fontFamily
                                                font.pixelSize: 12
                                                font.weight: Font.Medium
                                            }

                                            Row {
                                                spacing: 2

                                                Repeater {
                                                    model: [
                                                        { value: "system", label: "AUTO" },
                                                        { value: "ru", label: "RU" },
                                                        { value: "en", label: "EN" }
                                                    ]

                                                    Rectangle {
                                                        id: languageSegment
                                                        width: 40
                                                        height: 26
                                                        radius: 7
                                                        color: app.languageSetting === modelData.value
                                                            ? appTheme.accentSoft : "transparent"
                                                        border.width: app.languageSetting === modelData.value ? 1 : 0
                                                        border.color: appTheme.accentBorder

                                                        Text {
                                                            anchors.centerIn: parent
                                                            text: modelData.label
                                                            color: app.languageSetting === modelData.value
                                                                ? appTheme.accentText : Theme.textMuted
                                                            font.family: Theme.monoFamily
                                                            font.pixelSize: 9
                                                            font.weight: Font.DemiBold
                                                        }

                                                        MouseArea {
                                                            anchors.fill: parent
                                                            cursorShape: Qt.PointingHandCursor
                                                            onClicked: app.setLanguage(modelData.value)
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }

                                Item {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 2
                                }
                            }
                        }
                    }
                }
            }

            // -------------------------------------------------------------------- footer
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 52
                color: "#0b1118"

                Rectangle {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.right: parent.right
                    height: 1
                    color: Theme.border
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 24
                    anchors.rightMargin: 16
                    spacing: 10

                    Rectangle {
                        Layout.preferredWidth: 6
                        Layout.preferredHeight: 6
                        radius: 3
                        color: appTheme.accent
                    }

                    Text {
                        text: qsTr("Автосохранение · правый клик по значку открывает меню")
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: 10
                        elide: Text.ElideRight
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        text: "v" + app.appVersion
                        color: "#4f5c6b"
                        font.family: Theme.monoFamily
                        font.pixelSize: 9
                    }

                    AppButton {
                        text: qsTr("Свернуть в трей")
                        iconSource: "qrc:/icons/svg/minimize.svg"
                        quiet: true
                        implicitHeight: 32
                        onClicked: window.hideToTray()
                    }
                }
            }
        }

        // -------------------------------------------------------------------------- toast
        Rectangle {
            id: toast
            z: 50
            property string messageText: ""
            property bool isError: false
            width: 380
            height: toastContent.implicitHeight + 22
            anchors.top: parent.top
            anchors.topMargin: 78
            anchors.right: parent.right
            anchors.rightMargin: 22
            radius: 12
            color: isError ? "#2b1a1f" : appTheme.accentFaint
            border.width: 1
            border.color: isError ? "#593139" : appTheme.accentBorder
            opacity: 0
            visible: opacity > 0

            Behavior on opacity {
                NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
            }

            RowLayout {
                id: toastContent
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: 13
                anchors.rightMargin: 13
                spacing: 9

                Image {
                    source: toast.isError
                        ? "qrc:/icons/svg/warning.svg"
                        : "qrc:/icons/svg/check.svg"
                    sourceSize.width: 30
                    sourceSize.height: 30
                    Layout.preferredWidth: 16
                    Layout.preferredHeight: 16
                }

                Text {
                    Layout.fillWidth: true
                    text: toast.messageText
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 11
                    wrapMode: Text.WordWrap
                    maximumLineCount: 3
                    elide: Text.ElideRight
                }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: toast.opacity = 0
            }

            Timer {
                id: toastTimer
                interval: 3200
                onTriggered: toast.opacity = 0
            }
        }
    }

    // ------------------------------------------------------------------ resize handles
    MouseArea {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 5
        cursorShape: Qt.SizeHorCursor
        onPressed: window.startSystemResize(Qt.LeftEdge)
    }

    MouseArea {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 5
        cursorShape: Qt.SizeHorCursor
        onPressed: window.startSystemResize(Qt.RightEdge)
    }

    MouseArea {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 5
        cursorShape: Qt.SizeVerCursor
        onPressed: window.startSystemResize(Qt.TopEdge)
    }

    MouseArea {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 5
        cursorShape: Qt.SizeVerCursor
        onPressed: window.startSystemResize(Qt.BottomEdge)
    }

    MouseArea {
        anchors.left: parent.left
        anchors.top: parent.top
        width: 10
        height: 10
        cursorShape: Qt.SizeFDiagCursor
        onPressed: window.startSystemResize(Qt.LeftEdge | Qt.TopEdge)
    }

    MouseArea {
        anchors.right: parent.right
        anchors.top: parent.top
        width: 10
        height: 10
        cursorShape: Qt.SizeBDiagCursor
        onPressed: window.startSystemResize(Qt.RightEdge | Qt.TopEdge)
    }

    MouseArea {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        width: 10
        height: 10
        cursorShape: Qt.SizeBDiagCursor
        onPressed: window.startSystemResize(Qt.LeftEdge | Qt.BottomEdge)
    }

    MouseArea {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        width: 10
        height: 10
        cursorShape: Qt.SizeFDiagCursor
        onPressed: window.startSystemResize(Qt.RightEdge | Qt.BottomEdge)
    }

    FileDialog {
        id: iconDialog
        title: qsTr("Выберите значок для трея")
        nameFilters: [
            qsTr("Иконки (*.ico *.png *.svg *.jpg *.jpeg *.bmp *.webp)"),
            qsTr("Все файлы (*.*)")
        ]
        onAccepted: app.setTrayIconFile(selectedFile)
    }

    Popup {
        id: accentPopup
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 336
        padding: 16
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape

        property color draftColor: appTheme.baseColor
        property bool hexValid: true

        function openWith(color) {
            draftColor = color;
            hexField.text = color.toString();
            hexValid = true;
            open();
            hexField.forceActiveFocus();
            hexField.selectAll();
        }

        function chooseColor(color) {
            draftColor = color;
            hexField.text = color.toString();
            hexValid = true;
        }

        onClosed: {
            hexField.focus = false;
        }

        Overlay.modal: Rectangle {
            color: "#99070b10"
        }

        background: Rectangle {
            radius: 16
            color: Theme.surface
            border.width: 1
            border.color: appTheme.accentBorder
        }

        contentItem: ColumnLayout {
            spacing: 12

            RowLayout {
                Layout.fillWidth: true

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Свой цвет")
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                }

                IconButton {
                    iconSource: "qrc:/icons/svg/close.svg"
                    tip: qsTr("Закрыть")
                    buttonSize: 28
                    iconSize: 13
                    onClicked: accentPopup.close()
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Rectangle {
                    Layout.preferredWidth: 42
                    Layout.preferredHeight: 42
                    radius: 11
                    color: accentPopup.draftColor
                    border.width: 1
                    border.color: "#40ffffff"
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 3

                    Text {
                        text: qsTr("HEX")
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: 9
                    }

                    TextField {
                        id: hexField
                        Layout.fillWidth: true
                        Layout.preferredHeight: 32
                        color: Theme.text
                        selectionColor: appTheme.accent
                        selectedTextColor: appTheme.onAccent
                        font.family: Theme.monoFamily
                        font.pixelSize: 12
                        placeholderText: "#43E3A7"
                        inputMethodHints: Qt.ImhNoPredictiveText

                        background: Rectangle {
                            radius: 8
                            color: Theme.surfaceRaised
                            border.width: 1
                            border.color: accentPopup.hexValid ? Theme.border : Theme.danger
                        }

                        onTextChanged: {
                            var raw = text.trim();
                            if (raw.startsWith("#"))
                                raw = raw.substring(1);
                            if (raw.length === 6) {
                                var candidate = "#" + raw;
                                accentPopup.draftColor = candidate;
                                accentPopup.hexValid = true;
                            } else {
                                accentPopup.hexValid = false;
                            }
                        }
                    }
                }
            }

            Grid {
                Layout.alignment: Qt.AlignHCenter
                columns: 8
                spacing: 7

                Repeater {
                    model: window.customAccentColors

                    Item {
                        id: customSwatch
                        width: 28
                        height: 28

                        property bool selected:
                            String(accentPopup.draftColor).toLowerCase()
                                === String(modelData).toLowerCase()

                        Rectangle {
                            anchors.fill: parent
                            radius: 8
                            color: modelData
                            border.width: customSwatch.selected ? 2 : 1
                            border.color: customSwatch.selected ? Theme.text : "#35ffffff"
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: accentPopup.chooseColor(modelData)
                        }
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("Выберите оттенок или введите HEX-код.")
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 9
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Item { Layout.fillWidth: true }

                AppButton {
                    text: qsTr("Отмена")
                    quiet: true
                    implicitHeight: 32
                    onClicked: accentPopup.close()
                }

                AppButton {
                    text: qsTr("Применить")
                    accent: true
                    implicitHeight: 32
                    enabled: accentPopup.hexValid
                    onClicked: {
                        app.setAccentColor(accentPopup.draftColor);
                        accentPopup.close();
                    }
                }
            }
        }
    }

    Connections {
        target: app

        function onToastRequested(message, error) {
            window.showToast(message, error);
        }
    }
}

