import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

import "../Theme.js" as Theme

Button {
    id: root

    property string iconSource
    property bool accent: false
    property bool quiet: false
    property int iconSize: 15

    implicitHeight: 38
    implicitWidth: Math.max(76, contentRow.implicitWidth + 28)
    leftPadding: 14
    rightPadding: 14
    topPadding: 0
    bottomPadding: 0
    opacity: enabled ? 1.0 : 0.45

    background: Rectangle {
        radius: Theme.radiusSmall + 2
        color: {
            if (!root.enabled)
                return root.accent ? appTheme.accentSoft : Theme.surfaceRaised;
            if (root.accent)
                return root.hovered ? appTheme.accentHover : appTheme.accent;
            if (root.quiet)
                return root.hovered ? Theme.surfaceHover : "transparent";
            return root.hovered ? Theme.surfaceHover : Theme.surfaceRaised;
        }
        border.width: root.accent || root.quiet ? 0 : 1
        border.color: Theme.border

        Behavior on color {
            ColorAnimation { duration: 120 }
        }
    }

    contentItem: RowLayout {
        id: contentRow
        spacing: 8

        Image {
            visible: root.iconSource.length > 0
            source: root.iconSource
            sourceSize.width: root.iconSize * 2
            sourceSize.height: root.iconSize * 2
            Layout.preferredWidth: root.iconSize
            Layout.preferredHeight: root.iconSize
            fillMode: Image.PreserveAspectFit
            opacity: 0.9
        }

        Text {
            text: root.text
            color: root.accent ? appTheme.onAccent : Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 12
            font.weight: Font.DemiBold
            verticalAlignment: Text.AlignVCenter
        }
    }
}
