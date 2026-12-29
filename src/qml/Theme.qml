pragma Singleton

import QtQuick

import GladTranslate

QtObject {
    id: root

    readonly property bool dark: UiController.dark
    readonly property string language: UiController.language

    // --- Surfaces (back to front) ---
    readonly property color background: dark ? "#1c1c1c" : "#f2f2f2"
    readonly property color surface: dark ? "#242424" : "#fafafa"
    readonly property color surfaceAlt: dark ? "#2b2b2b" : "#ffffff"
    readonly property color surfaceSunken: dark ? "#161616" : "#e8e8e8"

    readonly property color divider: dark ? "#333333" : "#dcdcdc"
    readonly property color border: dark ? "#3d3d3d" : "#cfcfcf"

    readonly property color textPrimary: dark ? "#ececec" : "#1a1a1a"
    readonly property color textSecondary: dark ? "#b4b4b4" : "#4a4a4a"
    readonly property color textMuted: dark ? "#7a7a7a" : "#8c8c8c"

    readonly property color accent: dark ? "#b0b0b0" : "#4a4a4a"
    readonly property color selected: dark ? "#333333" : "#e2e2e2"
    readonly property color accentAttention: "#EF6C00"

    readonly property color error: "#c0392b"
    readonly property color success: "#27ae60"
    readonly property color warning: "#e6b800"
    readonly property color warningBg: dark ? "#3a2f12" : "#fdf3d7"
    readonly property color nothing: "#8a8a8a"

    readonly property color helpColor: textSecondary

    readonly property color cardSurface: dark ? "#2f2f2f" : "#ffffff"
    readonly property color cardSurfaceMuted: dark ? "#262626" : "#f1f5f9"
    readonly property color cardBorder: dark ? "#3f3f3f" : "#e2e8f0"
    readonly property color cardAccent: dark ? "#60a5fa" : "#3b82f6"
    readonly property color cardAccentBg: dark ? "#1c3450" : "#eff6ff"
    readonly property color panelHeaderBg: dark ? "#232323" : "#f6f7f9"
    readonly property color diffRemovedBg: dark ? "#4a2020" : "#fee2e2"
    readonly property color diffRemovedText: dark ? "#fca5a5" : "#991b1b"
    readonly property color diffAddedBg: dark ? "#123a25" : "#dcfce7"
    readonly property color diffAddedText: dark ? "#86efac" : "#166534"

    readonly property int spacingTiny: 2
    readonly property int spacingSmall: 4
    readonly property int spacing: 8
    readonly property int spacingMedium: 12
    readonly property int spacingLarge: 16
    readonly property int spacingXLarge: 24
    readonly property int paddingWindow: 24
    readonly property int rowHeightLarge: 36
    readonly property int rowHeightCompact: 30
    readonly property int radius: 4
    readonly property int dialogRadius: 6
    readonly property int controlHeight: 28
    readonly property int controlRadius: 3
    readonly property int panelMenuHeight: 36

    // Every size is a px value at scale 1 multiplied by the per-OS factor.
    readonly property real uiScaleMac: 1.0
    readonly property real uiScaleWindows: 1.0
    readonly property real uiScaleLinux: 1.0
    readonly property real uiScale: Qt.platform.os === "osx" ? uiScaleMac
                                  : Qt.platform.os === "windows" ? uiScaleWindows
                                  : uiScaleLinux

    function px(size) {
        return Math.round(size * uiScale)
    }

    readonly property int captionSize: px(11)
    readonly property int footnoteSize: px(12)
    readonly property int bodySmallSize: px(13)
    readonly property int bodySize: px(14)
    readonly property int subheadingSize: px(16)
    readonly property int headingSize3: px(18)
    readonly property int headingSize2: px(20)
    readonly property int headingSize1: px(24)

    readonly property int iconSizeSmall: px(12)
    readonly property int iconSizeControl: px(13)
    readonly property int iconSizeMedium: px(16)
    readonly property int iconSizeLarge: px(18)
    readonly property int iconSizeIndicator: px(24)

    readonly property color linkColor: accent

    readonly property font caption: Qt.font({
        pixelSize: captionSize
    })
    readonly property font bodySmall: Qt.font({
        pixelSize: bodySmallSize
    })
    readonly property font body: Qt.font({
        pixelSize: bodySize
    })
    readonly property font buttonSmall: Qt.font({
        pixelSize: bodySmallSize
    })
    readonly property font button: Qt.font({
        pixelSize: bodySize
    })
    readonly property font captionUpper: {
        const f = Qt.font({
            pixelSize: captionSize
        })
        f.capitalization = Font.AllUppercase
        f.letterSpacing = 0.6
        return f
    }

    readonly property string monoFamily: Qt.platform.os === "osx" ? "Menlo"
                                       : (Qt.platform.os === "windows" ? "Consolas" : "DejaVu Sans Mono")
    readonly property font mono: Qt.font({
        family: monoFamily,
        pixelSize: bodySmallSize
    })
    readonly property font monoSmall: Qt.font({
        family: monoFamily,
        pixelSize: captionSize
    })
}
