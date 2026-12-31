import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as C
import org.kde.plasma.plasmoid
import org.kde.taskmanager as Tasks
import org.kde.plasma.workspace.dbus as DBus

PlasmoidItem {
    id: root
    preferredRepresentation: fullRepresentation
    Plasmoid.constraintHints: Plasmoid.CanFillArea
    property string caption: "Desktop"
    property int browserPid: 0
    property int terminalPid: 0
    Layout.minimumWidth: strip.implicitWidth
    Layout.preferredWidth: Layout.minimumWidth
    Layout.maximumWidth: Layout.minimumWidth
    function send(command) {
        if (terminalPid) {
            DBus.SessionBus.asyncCall({service: "org.glacier.Terminal.p" + terminalPid, path: "/Menu",
                                       iface: "org.glacier.Terminal", member: command})
            return
        }
        if (!browserPid) return
        DBus.SessionBus.asyncCall({service: "org.glacier.Browser.p" + browserPid, path: "/Menu",
                                   iface: "org.glacier.Browser", member: command})
    }
    Tasks.TasksModel {
        id: apps
        groupMode: Tasks.TasksModel.GroupDisabled
        onCountChanged: reset.restart()
        onActiveTaskChanged: reset.restart()
    }
    Repeater {
        model: apps
        delegate: Item {
            required property var model
            readonly property bool current: model.IsActive
            readonly property string appId: model.AppId || ""
            readonly property int pid: model.AppPid || 0
            readonly property string appName: model.AppName || ""
            function updateName() {
                if (!current) return
                root.caption = appName || model.display || "Desktop"
                root.terminalPid = appId.startsWith("org.kde.konsole") ? pid : 0
                root.browserPid = appId.startsWith("org.glacier.browser") ? pid : 0
                if (root.browserPid) handshake.restart()
            }
            onCurrentChanged: current ? updateName() : reset.restart()
            onAppIdChanged: updateName()
            onAppNameChanged: updateName()
            onPidChanged: updateName()
            Component.onCompleted: updateName()
        }
    }
    Timer { id: handshake; interval: 120; onTriggered: root.send("Integrated") }
    Timer {
        id: reset
        interval: 180
        onTriggered: if (!apps.activeTask.valid) {
            root.caption = "Desktop"
            root.terminalPid = 0
            root.browserPid = 0
        }
    }
    Row {
        id: strip
        height: parent.height
        SystemMenu { height: strip.height }
        Text {
            visible: !root.terminalPid
            width: Math.min(200,implicitWidth+13)
            height: parent.height
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: root.caption
            color: "#151515"
            font.pixelSize: 13
            font.bold: true
            maximumLineCount: 1
            elide: Text.ElideRight
        }
        Repeater {
            model: root.terminalPid ? [
                ["Terminal", [["About Terminal","About",""],["Preferences…","Preferences","Ctrl+,"],["Minimize","Minimize",""]]]
            ] : root.browserPid ? [
                ["File", [["New Tab","NewTab","Ctrl+T"],["Open File…","OpenFile","Ctrl+O"],["Close Tab","CloseTab","Ctrl+W"]]],
                ["Edit", [["Cut","Cut","Ctrl+X"],["Copy","Copy","Ctrl+C"],["Paste","Paste","Ctrl+V"],["Find…","Find","Ctrl+F"]]],
                ["View", [["Reload Page","Reload","Ctrl+R"],["Zoom In","ZoomIn","Ctrl++"],["Zoom Out","ZoomOut","Ctrl+−"],["Actual Size","ActualSize","Ctrl+0"],["Show Tab Bar","ToggleTabs",""]]],
                ["History", [["Back","Back","Alt+←"],["Forward","Forward","Alt+→"],["Show Top Sites","TopSites",""],["Show All History","History","Ctrl+H"],["Clear History…","ClearHistory",""]]],
                ["Bookmarks", [["Show All Bookmarks","Bookmarks",""],["Add or Remove Bookmark","Bookmark","Ctrl+D"]]],
                ["Window", [["Minimize","Minimize","Ctrl+M"],["Zoom","Zoom",""],["Next Tab","Next","Ctrl+Tab"],["Previous Tab","Previous",""]]],
                ["Help", [["Browser Help","Help",""]]]
            ] : []
            delegate: Rectangle {
                id: heading
                required property var modelData
                height: strip.height
                width: title.implicitWidth + 15
                color: popup.visible ? "#326acc" : "transparent"
                Text {
                    id: title
                    anchors.centerIn: parent
                    text: heading.modelData[0]
                    font.bold: !!root.terminalPid
                    font.pixelSize: 13
                    color: popup.visible ? "white" : "#141414"
                }
                Accessible.role: Accessible.Button
                Accessible.name: title.text
                Accessible.onPressAction: popup.open()
                TapHandler { onTapped: popup.open() }
                C.Menu {
                    id: popup
                    y: heading.height
                    popupType: C.Popup.Window
                    width: 252
                    padding: 4
                    background: Rectangle { color: "#fcfcfc"; radius: 5; border.color: "#989898" }
                    Instantiator {
                        model: heading.modelData[1]
                        delegate: C.MenuItem {
                            id: action
                            required property var modelData
                            implicitHeight: 22
                            text: modelData[0]
                            background: Rectangle { color: action.highlighted ? "#346fce" : "transparent" }
                            contentItem: Text {
                                leftPadding: 12
                                text: action.text
                                font.pixelSize: 13
                                color: action.highlighted ? "white" : "#181818"
                                Text {
                                    anchors.right: parent.right
                                    anchors.rightMargin: 10
                                    font.pixelSize: 13
                                    text: action.modelData[2]
                                    color: parent.color
                                }
                            }
                            onTriggered: root.send(modelData[1])
                        }
                        onObjectAdded: (index, obj) => popup.insertItem(index, obj)
                        onObjectRemoved: (index, obj) => popup.removeItem(obj)
                    }
                }
            }
        }
    }
}
