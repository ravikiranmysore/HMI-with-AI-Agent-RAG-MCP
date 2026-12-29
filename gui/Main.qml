import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1240
    height: 760
    minimumWidth: 1020
    minimumHeight: 680
    visible: true
    title: "Car HMI Demo — RAG + AI Agent + MCP + C++17"
    color: darkMap ? "#0B0F17" : "#DCE5F0"

    readonly property color bgCard: darkMap ? "#131A26" : "#FFFFFF"
    readonly property color bgRaised: darkMap ? "#1B2433" : "#EEF3F9"
    readonly property color borderCol: darkMap ? "#263244" : "#C4D1E0"
    readonly property color textMain: darkMap ? "#E6EDF7" : "#111827"
    readonly property color textDim: darkMap ? "#8FA1B8" : "#4B5B70"
    readonly property color bgInner: darkMap ? "#0F1622" : "#F4F7FB"
    readonly property color bgStage: darkMap ? "#0D131D" : "#E8EFF7"
    readonly property color accent: darkMap ? "#38BDF8" : "#0284C7"
    readonly property color okCol: "#10B981"
    readonly property color warnCol: "#F59E0B"
    readonly property color dangerCol: "#EF4444"
    readonly property color stateColor: hmi.safeMode ? dangerCol : (hmi.warningBanner ? warnCol : okCol)

    property real animTick: 0.0
    property bool useMph: false
    property bool darkMap: true
    property bool voiceChimesOn: true

    function formatSpeed(kmh) {
        return useMph ? Math.round(kmh * 0.621371) + " mph" : Math.round(kmh) + " km/h"
    }
    function formatSpeedNum(kmh) {
        return useMph ? Math.round(kmh * 0.621371) : Math.round(kmh)
    }
    function speedUnit() {
        return useMph ? "mph" : "km/h"
    }
    Timer {
        interval: 200
        running: true
        repeat: true
        onTriggered: animTick = (animTick + 0.1) % 1.0
    }

    function screenIndex(name) {
        switch (name) {
            case "Home": return 0
            case "Navigation": return 1
            case "Climate": return 2
            case "Media": return 3
            case "Settings": return 4
            case "Pairing": return 5
            case "Video": return 6
        }
        return 0
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 10

        // ── Top Status Bar ─────────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true; height: 58; radius: 12
            color: bgCard; border.color: borderCol
            RowLayout {
                anchors.fill: parent; anchors.margins: 12; spacing: 18

                Label {
                    text: win.formatSpeed(hmi.speedKmh)
                    color: (hmi.speedKmh < 0 || hmi.speedKmh > 300) ? dangerCol : (hmi.speedKmh > 5 ? accent : textMain)
                    font.pixelSize: 22; font.bold: true
                }
                Rectangle {
                    width: 36; height: 36; radius: 8
                    color: hmi.gear === "P" ? "#0F3D33" : "#1B2E4B"
                    border.color: hmi.gear === "P" ? okCol : accent
                    Label { anchors.centerIn: parent; text: hmi.gear; color: textMain; font.pixelSize: 18; font.bold: true }
                }
                Label { text: hmi.driveMode.toUpperCase(); color: hmi.modeOverridden ? warnCol : textMain; font.pixelSize: 14; font.bold: true }
                Label { text: hmi.cabinTempC.toFixed(1) + " °C"; color: textMain; font.pixelSize: 14; font.bold: true }
                Label { text: "VOL " + hmi.volume; color: hmi.volumeCapped ? warnCol : textMain; font.pixelSize: 14; font.bold: true }
                Item { Layout.fillWidth: true }
                Label { text: "C++17 · 100ms cycle #" + hmi.cycleCount; color: textDim; font.pixelSize: 11 }
                Rectangle {
                    width: 112; height: 30; radius: 15
                    color: Qt.rgba(stateColor.r, stateColor.g, stateColor.b, 0.18)
                    border.color: stateColor
                    Label { anchors.centerIn: parent; text: hmi.safetyStateText; color: stateColor; font.pixelSize: 11; font.bold: true }
                }
            }
        }

        // ── Warning / SafeMode Banner ──────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            visible: hmi.warningBanner || hmi.safeMode
            height: visible ? 36 : 0; radius: 9
            color: hmi.safeMode ? "#3B1218" : "#3A280A"
            border.color: hmi.safeMode ? dangerCol : warnCol
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
                Label {
                    text: hmi.safeMode
                          ? "SAFE MODE (REQ-07/08): Invalid bus/speed — screens locked, vol capped at 60, Sport disabled."
                          : "WARNING (REQ-05/06): Alert banner active, vol capped at 60, Sport -> Normal."
                    color: hmi.safeMode ? "#FCA5A5" : "#FCD34D"; font.pixelSize: 12; font.bold: true
                }
                Item { Layout.fillWidth: true }
                Label {
                    visible: hmi.warningBanner || hmi.safeMode
                    text: hmi.safeMode
                          ? hmi.recoveryText
                          : (win.voiceChimesOn ? "[CHIME ON]" : "[MUTED]")
                    color: hmi.safeMode ? "#FCA5A5" : "#FCD34D"; font.pixelSize: 11; font.bold: true
                }
            }
        }

        // ── 3-Column Layout: HMI Display | Bus Sim | RAG + AI Agent ────────
        RowLayout {
            Layout.fillWidth: true; Layout.fillHeight: true; spacing: 12

            // LEFT: Visual HMI Screens
            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true; Layout.preferredWidth: 440
                radius: 14; color: bgCard; border.color: borderCol

                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 10

                    Label { text: "HMI DISPLAY (C++17 SAFETY GATES)"; color: textDim; font.pixelSize: 11; font.bold: true; font.letterSpacing: 1 }

                    Flow {
                        Layout.fillWidth: true; spacing: 6
                        Repeater {
                            model: ["Home", "Navigation", "Climate", "Media", "Settings", "Pairing", "Video"]
                            delegate: Button {
                                required property string modelData
                                readonly property bool isActive: hmi.activeScreen === modelData
                                readonly property bool isDistracting: modelData === "Video" || modelData === "Settings" || modelData === "Pairing"
                                readonly property bool blocked: (hmi.safeMode && isDistracting)
                                                                || (hmi.speedKmh > 5 && isDistracting)
                                                                || (hmi.gear !== "P" && modelData === "Video")
                                padding: 0
                                contentItem: Label {
                                    id: tabLbl
                                    text: blocked ? (modelData + " [X]") : modelData
                                    color: isActive ? "#061018" : (blocked ? "#FCA5A5" : textMain)
                                    font.pixelSize: 11; font.bold: isActive || hmi.requestedScreen === modelData
                                    leftPadding: 10; rightPadding: 10
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    implicitWidth: tabLbl.implicitWidth; implicitHeight: 30; radius: 8
                                    color: isActive ? accent : (blocked ? "#2C151B" : bgRaised)
                                    border.color: hmi.requestedScreen === modelData ? (blocked ? dangerCol : accent) : borderCol
                                }
                                onClicked: hmi.requestedScreen = modelData
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true; visible: hmi.screenBlocked; height: visible ? 28 : 0
                        radius: 7; color: "#3B1218"; border.color: dangerCol
                        Label {
                            anchors.centerIn: parent
                            text: "'" + hmi.requestedScreen + "' locked -> Home (REQ-02 / REQ-03)"
                            color: "#FCA5A5"; font.pixelSize: 11; font.bold: true
                        }
                    }

                    // Visual Screen Stage (7 clean, distinct graphics)
                    Rectangle {
                        Layout.fillWidth: true; Layout.fillHeight: true
                        radius: 12; color: bgStage; border.color: hmi.screenBlocked ? dangerCol : borderCol; clip: true

                        StackLayout {
                            anchors.fill: parent
                            currentIndex: win.screenIndex(hmi.activeScreen)

                            // 0: HOME — 4 mini dashboard tiles
                            Item {
                                GridLayout {
                                    anchors.fill: parent; anchors.margins: 14; columns: 2; rowSpacing: 10; columnSpacing: 10
                                    Rectangle {
                                        Layout.fillWidth: true; Layout.fillHeight: true; radius: 10; color: bgRaised; border.color: borderCol
                                        ColumnLayout {
                                            anchors.centerIn: parent; spacing: 2
                                            Label { Layout.alignment: Qt.AlignHCenter; text: win.formatSpeedNum(hmi.speedKmh) + ""; color: hmi.speedKmh > 5 ? accent : okCol; font.pixelSize: 38; font.bold: true }
                                            Label { Layout.alignment: Qt.AlignHCenter; text: win.speedUnit() + " · " + hmi.gear; color: textDim; font.pixelSize: 12 }
                                        }
                                        MouseArea { anchors.fill: parent; onClicked: hmi.requestedScreen = "Navigation" }
                                    }
                                    Rectangle {
                                        Layout.fillWidth: true; Layout.fillHeight: true; radius: 10; color: win.darkMap ? "#112233" : "#E0F2FE"; border.color: accent
                                        ColumnLayout {
                                            anchors.centerIn: parent; spacing: 4
                                            Label { Layout.alignment: Qt.AlignHCenter; text: "NAV"; color: accent; font.pixelSize: 11; font.bold: true }
                                            Label { Layout.alignment: Qt.AlignHCenter; text: "14 min"; color: textMain; font.pixelSize: 24; font.bold: true }
                                            Label { Layout.alignment: Qt.AlignHCenter; text: win.useMph ? "7.7 mi" : "12.4 km"; color: textDim; font.pixelSize: 11 }
                                        }
                                        MouseArea { anchors.fill: parent; onClicked: hmi.requestedScreen = "Navigation" }
                                    }
                                    Rectangle {
                                        Layout.fillWidth: true; Layout.fillHeight: true; radius: 10; color: bgRaised; border.color: borderCol
                                        ColumnLayout {
                                            anchors.centerIn: parent; spacing: 4
                                            Label { Layout.alignment: Qt.AlignHCenter; text: "CLIMATE"; color: accent; font.pixelSize: 11; font.bold: true }
                                            Label { Layout.alignment: Qt.AlignHCenter; text: hmi.cabinTempC.toFixed(1) + " °C"; color: textMain; font.pixelSize: 26; font.bold: true }
                                            Label { Layout.alignment: Qt.AlignHCenter; text: "Range 16–30 °C"; color: textDim; font.pixelSize: 11 }
                                        }
                                        MouseArea { anchors.fill: parent; onClicked: hmi.requestedScreen = "Climate" }
                                    }
                                    Rectangle {
                                        Layout.fillWidth: true; Layout.fillHeight: true; radius: 10; color: win.darkMap ? "#1E1930" : "#EDE9FE"; border.color: "#8B5CF6"
                                        ColumnLayout {
                                            anchors.centerIn: parent; spacing: 4
                                            Label { Layout.alignment: Qt.AlignHCenter; text: "MEDIA"; color: "#A78BFA"; font.pixelSize: 11; font.bold: true }
                                            Label { Layout.alignment: Qt.AlignHCenter; text: "VOL " + hmi.volume; color: hmi.volumeCapped ? warnCol : textMain; font.pixelSize: 24; font.bold: true }
                                            Label { Layout.alignment: Qt.AlignHCenter; text: "Synthwave FM"; color: textDim; font.pixelSize: 11 }
                                        }
                                        MouseArea { anchors.fill: parent; onClicked: hmi.requestedScreen = "Media" }
                                    }
                                }
                            }

                            // 1: NAVIGATION — Simple vector map + glowing route
                            Item {
                                Canvas {
                                    id: navMap
                                    anchors.fill: parent
                                    onPaint: {
                                        var ctx = getContext("2d");
                                        ctx.fillStyle = win.darkMap ? "#0B1522" : "#E5EEF7"; ctx.fillRect(0, 0, width, height);
                                        ctx.strokeStyle = win.darkMap ? "#162436" : "#CBD8E6"; ctx.lineWidth = 1;
                                        for (var x = 0; x < width; x += 36) { ctx.beginPath(); ctx.moveTo(x, 0); ctx.lineTo(x, height); ctx.stroke(); }
                                        for (var y = 0; y < height; y += 36) { ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(width, y); ctx.stroke(); }
                                        // Roads
                                        ctx.strokeStyle = win.darkMap ? "#26364A" : "#FFFFFF"; ctx.lineWidth = 12;
                                        ctx.beginPath(); ctx.moveTo(0, height * 0.35); ctx.lineTo(width, height * 0.35); ctx.stroke();
                                        ctx.beginPath(); ctx.moveTo(width * 0.3, 0); ctx.lineTo(width * 0.3, height); ctx.stroke();
                                        ctx.beginPath(); ctx.moveTo(width * 0.72, 0); ctx.lineTo(width * 0.72, height); ctx.stroke();
                                        // Route
                                        ctx.strokeStyle = "#38BDF8"; ctx.lineWidth = 5; ctx.lineJoin = "round";
                                        ctx.beginPath();
                                        ctx.moveTo(width * 0.3, height * 0.8);
                                        ctx.lineTo(width * 0.3, height * 0.35);
                                        ctx.lineTo(width * 0.72, height * 0.35);
                                        ctx.lineTo(width * 0.85, height * 0.18);
                                        ctx.stroke();
                                        // Destination dot & car chevron
                                        ctx.fillStyle = "#EF4444"; ctx.beginPath(); ctx.arc(width * 0.85, height * 0.18, 8, 0, Math.PI * 2); ctx.fill();
                                        var cy = height * 0.76 - win.animTick * 0.08 * height;
                                        ctx.fillStyle = "#10B981";
                                        ctx.beginPath(); ctx.moveTo(width * 0.3, cy - 11); ctx.lineTo(width * 0.3 + 8, cy + 7); ctx.lineTo(width * 0.3 - 8, cy + 7); ctx.closePath(); ctx.fill();
                                    }
                                    Timer { interval: 200; running: hmi.activeScreen === "Navigation"; repeat: true; onTriggered: navMap.requestPaint() }
                                }
                                Rectangle {
                                    anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 12; height: 46; radius: 8
                                    color: "#E60F1E2E"; border.color: accent
                                    Label { anchors.centerIn: parent; text: "In 300 m turn right  ·  ETA 14 min (" + (win.useMph ? "7.7 mi" : "12.4 km") + ")"; color: textMain; font.pixelSize: 13; font.bold: true }
                                }
                            }

                            // 2: CLIMATE — Color-coded temperature ring dial
                            Item {
                                Canvas {
                                    id: tempDial
                                    anchors.centerIn: parent; width: 220; height: 220
                                    onPaint: {
                                        var ctx = getContext("2d");
                                        ctx.clearRect(0, 0, width, height);
                                        ctx.lineWidth = 16; ctx.lineCap = "round";
                                        ctx.strokeStyle = "#202C3D";
                                        ctx.beginPath(); ctx.arc(width/2, height/2, 86, Math.PI*0.75, Math.PI*2.25); ctx.stroke();
                                        var f = Math.max(0, Math.min(1, (hmi.cabinTempC - 16) / 14));
                                        ctx.strokeStyle = f < 0.4 ? "#38BDF8" : (f < 0.7 ? "#F59E0B" : "#EF4444");
                                        ctx.beginPath(); ctx.arc(width/2, height/2, 86, Math.PI*0.75, Math.PI*(0.75 + f*1.5)); ctx.stroke();
                                    }
                                    Connections { target: hmi; function onOutputChanged() { tempDial.requestPaint() } }
                                    Component.onCompleted: requestPaint()
                                    ColumnLayout {
                                        anchors.centerIn: parent; spacing: 2
                                        Label { Layout.alignment: Qt.AlignHCenter; text: hmi.cabinTempC.toFixed(1) + "°C"; color: textMain; font.pixelSize: 40; font.bold: true }
                                        Label {
                                            Layout.alignment: Qt.AlignHCenter
                                            text: Math.abs(hmi.requestedTempC - hmi.cabinTempC) > 0.05 ? "Clamped (Req " + hmi.requestedTempC.toFixed(1) + "°)" : "A/C AUTO · REQ-04"
                                            color: Math.abs(hmi.requestedTempC - hmi.cabinTempC) > 0.05 ? warnCol : textDim
                                            font.pixelSize: 11
                                        }
                                    }
                                }
                            }

                            // 3: MEDIA — Equalizer + volume bar with 60 safety cap marker
                            Item {
                                ColumnLayout {
                                    anchors.centerIn: parent; width: parent.width - 40; spacing: 14
                                    Label { Layout.alignment: Qt.AlignHCenter; text: "Midnight Drive — Synthwave FM"; color: "#A78BFA"; font.pixelSize: 17; font.bold: true }
                                    Row {
                                        Layout.alignment: Qt.AlignHCenter; spacing: 6; height: 96
                                        Repeater {
                                            model: 12
                                            delegate: Rectangle {
                                                required property int index
                                                width: 14; radius: 4; anchors.bottom: parent.bottom
                                                height: 12 + ((Math.round(win.animTick * 20) + index * 11) % 72) * Math.max(0.15, hmi.volume / 100.0)
                                                color: hmi.volumeCapped ? warnCol : "#38BDF8"
                                            }
                                        }
                                    }
                                    ColumnLayout {
                                        Layout.fillWidth: true; spacing: 4
                                        Label { text: "Volume: " + hmi.volume + " / 100" + (hmi.warningBanner || hmi.safeMode ? "  (Cap at 60 active)" : ""); color: hmi.volumeCapped ? warnCol : textDim; font.pixelSize: 11 }
                                        Rectangle {
                                            Layout.fillWidth: true; height: 14; radius: 7; color: "#202C3D"
                                            Rectangle { width: parent.width * (hmi.volume / 100.0); height: parent.height; radius: 7; color: hmi.volumeCapped ? warnCol : accent }
                                            Rectangle { x: parent.width * 0.60; width: 2; height: parent.height + 6; y: -3; color: dangerCol }
                                        }
                                    }
                                }
                            }

                            // 4: SETTINGS — Interactive visual toggles (<= 5 km/h · REQ-02)
                            Item {
                                ColumnLayout {
                                    anchors.centerIn: parent; width: parent.width - 44; spacing: 10
                                    Label { text: "SYSTEM SETTINGS (<= 5 km/h · REQ-02)"; color: accent; font.pixelSize: 11; font.bold: true }

                                    Rectangle {
                                        Layout.fillWidth: true; height: 44; radius: 8; color: bgRaised; border.color: borderCol
                                        RowLayout {
                                            anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
                                            Label { text: "Speed Units"; color: textMain; font.pixelSize: 13 }
                                            Item { Layout.fillWidth: true }
                                            Button {
                                                text: win.useMph ? "mph" : "km/h"
                                                contentItem: Label { text: parent.text; color: "#061018"; font.bold: true; font.pixelSize: 11; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                                background: Rectangle { implicitWidth: 68; implicitHeight: 28; radius: 6; color: accent }
                                                onClicked: win.useMph = !win.useMph
                                            }
                                        }
                                    }

                                    Rectangle {
                                        Layout.fillWidth: true; height: 44; radius: 8; color: bgRaised; border.color: borderCol
                                        RowLayout {
                                            anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
                                            Label { text: "Theme (HMI + Map)"; color: textMain; font.pixelSize: 13 }
                                            Item { Layout.fillWidth: true }
                                            Button {
                                                text: win.darkMap ? "Dark" : "Light"
                                                contentItem: Label { text: parent.text; color: win.darkMap ? "#E6EDF7" : "#061018"; font.bold: true; font.pixelSize: 11; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                                background: Rectangle { implicitWidth: 68; implicitHeight: 28; radius: 6; color: win.darkMap ? "#243449" : "#E5EEF7"; border.color: accent }
                                                onClicked: { win.darkMap = !win.darkMap; navMap.requestPaint() }
                                            }
                                        }
                                    }

                                    Rectangle {
                                        Layout.fillWidth: true; height: 44; radius: 8; color: bgRaised; border.color: borderCol
                                        RowLayout {
                                            anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
                                            Label { text: "Voice Chimes (visual sim)"; color: textMain; font.pixelSize: 13 }
                                            Item { Layout.fillWidth: true }
                                            Button {
                                                text: win.voiceChimesOn ? "ON" : "OFF"
                                                contentItem: Label { text: parent.text; color: "#061018"; font.bold: true; font.pixelSize: 11; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                                background: Rectangle { implicitWidth: 68; implicitHeight: 28; radius: 6; color: win.voiceChimesOn ? okCol : warnCol }
                                                onClicked: win.voiceChimesOn = !win.voiceChimesOn
                                            }
                                        }
                                    }

                                    Rectangle {
                                        Layout.fillWidth: true; height: 40; radius: 8; color: bgInner; border.color: borderCol
                                        Label { anchors.verticalCenter: parent.verticalCenter; anchors.left: parent.left; anchors.leftMargin: 12; text: "Video Lockout: Park & <= 5 km/h (enforced by C++)"; color: textDim; font.pixelSize: 11 }
                                    }
                                }
                            }

                            // 5: PAIRING — Bluetooth pulse + PIN
                            Item {
                                ColumnLayout {
                                    anchors.centerIn: parent; spacing: 14
                                    Canvas {
                                        id: btRing
                                        Layout.alignment: Qt.AlignHCenter; width: 130; height: 130
                                        onPaint: {
                                            var ctx = getContext("2d");
                                            ctx.clearRect(0, 0, width, height);
                                            for (var k = 0; k < 3; k++) {
                                                var p = (win.animTick + k / 3.0) % 1.0;
                                                ctx.strokeStyle = "rgba(56,189,248," + (0.85 - p * 0.8) + ")";
                                                ctx.lineWidth = 2;
                                                ctx.beginPath(); ctx.arc(width/2, height/2, 18 + p*44, 0, Math.PI*2); ctx.stroke();
                                            }
                                            ctx.fillStyle = "#38BDF8"; ctx.beginPath(); ctx.arc(width/2, height/2, 20, 0, Math.PI*2); ctx.fill();
                                        }
                                        Timer { interval: 200; running: hmi.activeScreen === "Pairing"; repeat: true; onTriggered: btRing.requestPaint() }
                                        Label { anchors.centerIn: parent; text: "BT"; color: "#061018"; font.bold: true }
                                    }
                                    Label { Layout.alignment: Qt.AlignHCenter; text: "PIN: 482 917"; color: textMain; font.pixelSize: 22; font.bold: true; font.letterSpacing: 2 }
                                    Label { Layout.alignment: Qt.AlignHCenter; text: "Ready to pair (<= 5 km/h · REQ-02)"; color: okCol; font.pixelSize: 12 }
                                }
                            }

                            // 6: VIDEO — Widescreen sunset reel (Park + <= 5 km/h)
                            Item {
                                Canvas {
                                    id: vidCanvas
                                    anchors.fill: parent
                                    onPaint: {
                                        var ctx = getContext("2d");
                                        var g = ctx.createLinearGradient(0, 0, 0, height);
                                        g.addColorStop(0, "#10183A"); g.addColorStop(0.6, "#5B21B6"); g.addColorStop(1, "#DB2777");
                                        ctx.fillStyle = g; ctx.fillRect(0, 0, width, height);
                                        ctx.fillStyle = "#FBBF24"; ctx.beginPath(); ctx.arc(width/2, height*0.55, 44, 0, Math.PI*2); ctx.fill();
                                        ctx.fillStyle = "#0A0E1A"; ctx.fillRect(0, height*0.62, width, height*0.38);
                                        ctx.fillStyle = "#1E293B";
                                        ctx.beginPath(); ctx.moveTo(width*0.44, height*0.62); ctx.lineTo(width*0.56, height*0.62); ctx.lineTo(width*0.86, height); ctx.lineTo(width*0.14, height); ctx.closePath(); ctx.fill();
                                        ctx.strokeStyle = "#FBBF24"; ctx.lineWidth = 3;
                                        var off = (win.animTick * 60) % 24;
                                        for (var yy = height*0.64 + off; yy < height; yy += 24) {
                                            ctx.beginPath(); ctx.moveTo(width/2, yy); ctx.lineTo(width/2, yy+10); ctx.stroke();
                                        }
                                    }
                                    Timer { interval: 200; running: hmi.activeScreen === "Video"; repeat: true; onTriggered: vidCanvas.requestPaint() }
                                }
                                Rectangle {
                                    anchors.top: parent.top; anchors.left: parent.left; anchors.margins: 12; width: 210; height: 26; radius: 13
                                    color: "#CC0F3D33"; border.color: okCol
                                    Label { anchors.centerIn: parent; text: "VIDEO ALLOWED (Park, <= 5 km/h)"; color: "#6EE7B7"; font.pixelSize: 10; font.bold: true }
                                }
                            }
                        }
                    }
                }
            }

            // CENTER: Minimal Bus Controls + Deterministic MCP/SIL Harness
            Rectangle {
                Layout.fillHeight: true; Layout.preferredWidth: 300
                radius: 14; color: bgCard; border.color: borderCol
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "SIMULATOR & SIL HARNESS"; color: textDim; font.pixelSize: 11; font.bold: true; font.letterSpacing: 1 }
                        Item { Layout.fillWidth: true }
                        Button {
                            text: "Reset"
                            contentItem: Label { text: parent.text; color: textMain; font.pixelSize: 11; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                            background: Rectangle { implicitWidth: 48; implicitHeight: 24; radius: 6; color: bgRaised; border.color: borderCol }
                            onClicked: hmi.resetDefaults()
                        }
                    }

                    RowLayout { Layout.fillWidth: true; Label { text: "Speed"; color: textMain; font.pixelSize: 12 } Item { Layout.fillWidth: true } Label { text: win.formatSpeed(hmi.speedKmh); color: accent; font.bold: true } }
                    Slider { Layout.fillWidth: true; from: -5; to: 315; stepSize: 1; value: hmi.speedKmh; onMoved: hmi.speedKmh = value }

                    Label { text: "Gear"; color: textMain; font.pixelSize: 12 }
                    RowLayout {
                        Layout.fillWidth: true; spacing: 6
                        Repeater {
                            model: ["P", "R", "N", "D"]
                            delegate: Button {
                                required property string modelData
                                Layout.fillWidth: true; text: modelData
                                contentItem: Label { text: parent.text; font.bold: true; color: hmi.gear === modelData ? "#061018" : textMain; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                background: Rectangle { implicitHeight: 32; radius: 8; color: hmi.gear === modelData ? accent : bgRaised; border.color: borderCol }
                                onClicked: hmi.gear = modelData
                            }
                        }
                    }

                    RowLayout { Layout.fillWidth: true; Label { text: "Temp Req (10–36°C)"; color: textMain; font.pixelSize: 12 } Item { Layout.fillWidth: true } Label { text: hmi.requestedTempC.toFixed(1) + "°"; color: accent; font.bold: true } }
                    Slider { Layout.fillWidth: true; from: 10; to: 36; stepSize: 0.5; value: hmi.requestedTempC; onMoved: hmi.requestedTempC = value }

                    RowLayout { Layout.fillWidth: true; Label { text: "Vol Req (0–120)"; color: textMain; font.pixelSize: 12 } Item { Layout.fillWidth: true } Label { text: hmi.requestedVolume; color: accent; font.bold: true } }
                    Slider { Layout.fillWidth: true; from: 0; to: 120; stepSize: 1; value: hmi.requestedVolume; onMoved: hmi.requestedVolume = Math.round(value) }

                    RowLayout {
                        Layout.fillWidth: true; spacing: 8
                        Button {
                            Layout.fillWidth: true; text: hmi.warningActive ? "Warning: ON" : "Warning: OFF"
                            contentItem: Label { text: parent.text; font.bold: true; font.pixelSize: 11; color: hmi.warningActive ? "#061018" : textMain; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                            background: Rectangle { implicitHeight: 34; radius: 8; color: hmi.warningActive ? warnCol : bgRaised; border.color: borderCol }
                            onClicked: hmi.warningActive = !hmi.warningActive
                        }
                        Button {
                            Layout.fillWidth: true; text: hmi.busOk ? "Bus: OK" : "Bus: FAULT"
                            contentItem: Label { text: parent.text; font.bold: true; font.pixelSize: 11; color: hmi.busOk ? "#061018" : "#FFFFFF"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                            background: Rectangle { implicitHeight: 34; radius: 8; color: hmi.busOk ? okCol : dangerCol }
                            onClicked: hmi.busOk = !hmi.busOk
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: borderCol }

                    Button {
                        Layout.fillWidth: true; enabled: !hmi.harnessBusy
                        text: hmi.harnessBusy ? "Running..." : "Run C++ SIL Harness (REQ-11)"
                        contentItem: Label { text: parent.text; font.bold: true; font.pixelSize: 12; color: "#061018"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                        background: Rectangle { implicitHeight: 36; radius: 8; color: okCol }
                        onClicked: hmi.runScenarios()
                    }
                    Rectangle {
                        Layout.fillWidth: true; Layout.fillHeight: true; radius: 8; color: bgInner; border.color: borderCol
                        ScrollView {
                            anchors.fill: parent; anchors.margins: 8
                            TextArea {
                                readOnly: true; text: hmi.harnessOutput
                                color: hmi.harnessPassed ? (win.darkMap ? "#6EE7B7" : "#047857") : textDim
                                font.family: "Consolas"; font.pixelSize: 11; wrapMode: Text.Wrap; background: null
                            }
                        }
                    }
                }
            }

            // RIGHT: RAG + AI Agent + Citations + Tool Trace
            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true; Layout.preferredWidth: 420
                radius: 14; color: bgCard; border.color: borderCol
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "AI AGENT + OFFLINE RAG (REQ-14)"; color: textDim; font.pixelSize: 11; font.bold: true; font.letterSpacing: 1 }
                        Item { Layout.fillWidth: true }
                        Rectangle {
                            visible: hmi.assistantHasResponse; width: 84; height: 22; radius: 11
                            color: hmi.assistantAbstained ? "#3A280A" : "#0F3D33"
                            border.color: hmi.assistantAbstained ? warnCol : okCol
                            Label {
                                anchors.centerIn: parent
                                text: hmi.assistantAbstained ? "ABSTAINED" : "GROUNDED"
                                color: hmi.assistantAbstained ? "#FCD34D" : "#6EE7B7"; font.pixelSize: 9; font.bold: true
                            }
                        }
                    }

                    Flow {
                        Layout.fillWidth: true; spacing: 6
                        Repeater {
                            model: [
                                "When is video blocked?",
                                "Coolant warning action?",
                                "Volume cap during fault?",
                                "Run all scenarios",
                                "How to bake a croissant?"
                            ]
                            delegate: Button {
                                required property string modelData
                                padding: 0
                                contentItem: Label {
                                    id: chipLbl
                                    text: modelData; color: accent; font.pixelSize: 10
                                    leftPadding: 10; rightPadding: 10
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle { implicitHeight: 24; radius: 12; color: "#0E2235"; border.color: "#1F4B6E"; implicitWidth: chipLbl.implicitWidth }
                                onClicked: { questionField.text = modelData; hmi.askAssistant(modelData) }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true; spacing: 6
                        TextField {
                            id: questionField
                            Layout.fillWidth: true
                            placeholderText: "Ask the RAG agent..."
                            placeholderTextColor: textDim; color: textMain; font.pixelSize: 12
                            background: Rectangle { implicitHeight: 36; radius: 8; color: bgRaised; border.color: borderCol }
                            onAccepted: hmi.askAssistant(text)
                        }
                        Button {
                            enabled: !hmi.assistantBusy; text: hmi.assistantBusy ? "..." : "Ask"
                            contentItem: Label { text: parent.text; color: "#061018"; font.bold: true; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                            background: Rectangle { implicitWidth: 56; implicitHeight: 36; radius: 8; color: accent }
                            onClicked: hmi.askAssistant(questionField.text)
                        }
                    }

                    // Answer
                    Rectangle {
                        Layout.fillWidth: true; Layout.fillHeight: true; radius: 10; color: bgInner; border.color: borderCol
                        ScrollView {
                            anchors.fill: parent; anchors.margins: 10
                            TextArea {
                                readOnly: true; wrapMode: Text.Wrap; color: textMain; font.pixelSize: 12
                                text: hmi.assistantHasResponse
                                      ? hmi.assistantAnswer
                                      : "Click a prompt chip above to demonstrate:\n\n• RAG retrieval with citations (video / coolant / volume)\n• Agent tool routing to C++ SIL harness (Run all scenarios)\n• Safe abstention when out of domain (croissant)"
                                background: null
                            }
                        }
                    }

                    // Citations
                    Rectangle {
                        Layout.fillWidth: true; height: 52; radius: 8; color: bgInner; border.color: borderCol
                        ColumnLayout {
                            anchors.fill: parent; anchors.margins: 7; spacing: 2
                            Label { text: "RAG CITATIONS"; color: textDim; font.pixelSize: 9; font.bold: true }
                            Label {
                                Layout.fillWidth: true; elide: Text.ElideRight
                                text: hmi.assistantCitations.length > 0 ? hmi.assistantCitations.join("  ·  ") : "None"
                                color: hmi.assistantCitations.length > 0 ? okCol : textDim; font.pixelSize: 11; font.bold: true
                            }
                        }
                    }

                    // Tool Trace
                    Rectangle {
                        Layout.fillWidth: true; height: 92; radius: 8; color: bgInner; border.color: borderCol
                        ColumnLayout {
                            anchors.fill: parent; anchors.margins: 8; spacing: 3
                            Label { text: "AGENT TOOL TRACE"; color: textDim; font.pixelSize: 9; font.bold: true }
                            ListView {
                                Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                                model: hmi.assistantTrace
                                delegate: Label {
                                    required property string modelData
                                    text: "• " + modelData
                                    color: win.darkMap ? "#7DD3FC" : "#0369A1"; font.family: "Consolas"; font.pixelSize: 11
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
