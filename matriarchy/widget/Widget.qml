// SPDX-License-Identifier: AGPL-3.0-or-later
import QtQuick
import Quickshell
import Quickshell.Io
import qs.Commons as Commons
import qs.Ui

BarWidget {
    id: root
    moduleName: "matriarchy.kinfolk"
    implicitWidth: button.implicitWidth
    implicitHeight: button.implicitHeight
    property bool opened: false
    property var connections: []
    property string feedback: ""
    function open() {
        feedback = ""
        opened = true
        reader.running = true
    }
    function close() { opened = false }
    function toggle() { if (opened) close(); else open() }

    BarIconButton {
        id: button
        anchors.fill: parent
        bar: root.bar
        text: "󰢹"
        tooltipText: qsTr("Kinfolk remote desktops")
        onPressed: function(mouseButton) { if (mouseButton === Qt.LeftButton) root.toggle() }
    }
    Process {
        id: reader
        command: ["kinfolk", "--list-connections"]
        stdout: StdioCollector {
            onStreamFinished: {
                try { root.connections = JSON.parse(text) }
                catch (e) { root.connections = []; root.feedback = qsTr("Could not read saved connections.") }
            }
        }
    }
    Process {
        id: launcher
        onExited: function(code) {
            if (code === 0) root.close()
            else root.feedback = qsTr("Could not open that connection.")
        }
    }
    PopupCard {
        id: popup
        owner: root
        anchorItem: button
        bar: root.bar
        open: root.opened
        contentWidth: fittedContentWidth(Commons.Style.space(310))
        contentHeight: fittedContentHeight(column.implicitHeight)
        Column {
            id: column
            width: parent.width
            spacing: Commons.Style.space(4)
            Row {
                width: parent.width
                Text {
                    width: parent.width - expand.width
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Kinfolk"
                    font.family: Commons.Style.font.family
                    font.pixelSize: Commons.Style.font.subtitle
                    font.bold: true
                    color: Commons.Color.popups.text
                }
                PanelActionButton {
                    id: expand
                    iconText: "󰏌"
                    tooltipText: qsTr("Open Kinfolk as a tile")
                    Accessible.name: tooltipText
                    focusable: true
                    onClicked: { Quickshell.execDetached(["kinfolk", "--tile"]); root.close() }
                }
            }
            ListView {
                width: parent.width
                height: Math.min(contentHeight, Commons.Style.space(260))
                clip: true
                model: root.connections
                delegate: Button {
                    required property var modelData
                    width: ListView.view.width
                    text: modelData.name
                    tooltipText: modelData.protocol
                    leftAlign: true
                    focusable: true
                    enabled: !launcher.running
                    onClicked: {
                        launcher.command = ["kinfolk", "--connect-saved", modelData.id]
                        launcher.running = true
                    }
                }
            }
            Text {
                visible: !!root.feedback || (!reader.running && !root.connections.length)
                text: root.feedback || qsTr("No saved connections")
                color: Commons.Color.popups.text
                font.family: Commons.Style.font.family
            }
        }
    }
}
