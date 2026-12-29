pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Effects

import GladTranslate

// Monochrome SVG glyph from qrc:/icons/ui/<name>.svg, colorized at runtime so
// one asset set serves both themes. Source assets ship with white strokes so
// luminance colorization works on dark backgrounds.
Item {
    id: root

    property string name: ""
    property color color: Theme.textPrimary
    property int size: Theme.iconSizeLarge

    implicitWidth: root.size
    implicitHeight: root.size

    Image {
        id: glyph
        anchors.fill: parent
        source: root.name ? "qrc:/icons/ui/" + root.name + ".svg" : ""
        sourceSize: Qt.size(Math.max(1, root.size * 2), Math.max(1, root.size * 2))
        visible: false
        fillMode: Image.PreserveAspectFit
        mipmap: true
    }

    MultiEffect {
        anchors.fill: parent
        source: glyph
        colorizationColor: root.color
        colorization: 1.0
    }
}
