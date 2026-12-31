import "Artwork.js" as Art
import QtQuick
import QtCore
import QtQuick.Layouts
import org.kde.kirigami as K
import QtQuick.Controls as C
import org.kde.plasma.plasmoid
import org.kde.plasma.workspace.dbus as DBus
import org.kde.taskmanager as Tasks
import org.kde.pipewire as PipeWire
import org.kde.plasma.private.taskmanager as Backend

PlasmoidItem {
    id: root
    preferredRepresentation: fullRepresentation
    Plasmoid.constraintHints: Plasmoid.CanFillArea
    property real pointer: -1
    property bool zoom: Plasmoid.configuration.magnify
    property bool motion: Plasmoid.configuration.bounce
    property int step: Math.max(24, Math.min(66, Math.floor((Plasmoid.containment.screenGeometry.width-104)/(apps.count+4))))
    Layout.minimumWidth: step*(apps.count+4)+94
    Layout.preferredWidth: Layout.minimumWidth
    Layout.maximumWidth: Layout.minimumWidth
    Layout.fillHeight: true
    function invoke(method) {
        DBus.SessionBus.asyncCall({service:"org.glacier.Shell",path:"/Shell",iface:"org.glacier.Shell",member:method})
    }
    readonly property var bundled: ({
        "im.kaidan.kaidan": Qt.resolvedUrl("chat.svg"),
        "org.glacier.contacts": Qt.resolvedUrl("book.svg"),
        "org.glacier.calendar": Qt.resolvedUrl("date.svg"),
        "org.glacier.dashboard": Qt.resolvedUrl("dashboard.svg")
    })
    Tasks.TasksModel {
        id: apps
        groupMode: Tasks.TasksModel.GroupDisabled
        sortMode: Tasks.TasksModel.SortManual
        hideActivatedLaunchers: true
        launchInPlace: true
        separateLaunchers: false
        property bool initialized: false
        Component.onCompleted: {
            launcherList = Plasmoid.configuration.pins
            initialized = true
        }
        onLauncherListChanged: if (initialized) Plasmoid.configuration.pins = launcherList
    }
    Backend.Backend { id: helper }
    Canvas {
        anchors.fill: parent
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onPaint: {
            const c=getContext("2d"), w=width, h=height
            c.reset()
            let s=c.createLinearGradient(0,h-50,0,h-4)
            s.addColorStop(0,"rgba(208,209,222,.52)")
            s.addColorStop(.18,"rgba(166,167,182,.61)")
            s.addColorStop(.65,"rgba(200,201,214,.58)")
            s.addColorStop(1,"rgba(244,244,253,.68)")
            c.beginPath()
            c.moveTo(31,h-50); c.lineTo(w-31,h-50)
            c.lineTo(w-2,h-5); c.lineTo(2,h-5); c.closePath()
            c.fillStyle=s; c.fill()
            c.strokeStyle="rgba(255,255,255,.83)"; c.lineWidth=1; c.stroke()
            c.fillStyle="#708399"; c.fillRect(2,h-5,w-4,4)
            c.fillStyle="#f0f6ff"; c.fillRect(2,h-5,w-4,1)
            c.fillStyle="#384360"; c.fillRect(2,h-1,w-4,1)
        }
    }
    Row {
        anchors.centerIn: parent
        height: parent.height
        Repeater {
            model: apps
            delegate: Tile {
                id: entry
                required property int index
                required property var model
                dock: root
                label: model.AppName || model.display || "Application"
                readonly property string desktopId: String(model.AppId || launchUrl || "").replace(/^.*[:/]/,"").replace(/\.desktop$/,"")
                calendar: desktopId === "org.glacier.calendar"
                artwork: Art.images[desktopId] || root.bundled[desktopId] || model.decoration || "application-x-executable"
                running: model.IsWindow
                minimized: model.IsMinimized
                property var launchUrl: model.LauncherUrlWithoutIcon
                function idx() {return apps.makeModelIndex(index)}
                function locate() {
                    if (running && visible && width>0) apps.requestPublishDelegateGeometry(idx(), helper.globalRect(entry), entry)
                }
                onXChanged: locate()
                onRunningChanged: locate()
                Component.onCompleted: Qt.callLater(locate)
                onActivated: {
                    if (!running) bounce()
                    if (model.IsActive && model.IsMinimizable) apps.requestToggleMinimized(idx())
                    else apps.requestActivate(idx())
                }
                onOptions: menu.popup()
                onFilesDropped: urls => {
                    if (String(urls[0]).endsWith(".desktop")) apps.requestAddLauncher(urls[0])
                    else apps.requestOpenUrls(idx(),urls)
                }
                C.Menu {
                    id: menu
                    popupType: C.Popup.Window
                    C.MenuItem {
                        text:"Open New Window"
                        onTriggered: apps.requestNewInstance(entry.idx())
                    }
                    C.MenuItem {
                        property bool pinned: apps.launcherPosition(entry.launchUrl) >= 0
                        text: pinned ? "Remove from Dock" : "Keep in Dock"
                        onTriggered: {
                            if (pinned) apps.requestRemoveLauncher(entry.launchUrl)
                            else apps.requestAddLauncher(entry.launchUrl)
                        }
                    }
                    C.MenuItem {
                        text:"Move Left"; enabled:entry.index>0
                        onTriggered: { apps.move(entry.index,entry.index-1);apps.syncLaunchers() }
                    }
                    C.MenuItem {
                        text:"Close Window"; enabled:entry.running
                        onTriggered: apps.requestClose(entry.idx())
                    }
                    C.MenuSeparator {}
                    C.MenuItem {
                        text:"Magnification"; checkable:true; checked:root.zoom
                        onTriggered: Plasmoid.configuration.magnify = !root.zoom
                    }
                    C.MenuItem {
                        text:"Launch animation"; checkable:true; checked:root.motion
                        onTriggered: Plasmoid.configuration.bounce = !root.motion
                    }
                }
                property bool showing: false
                onToolTipVisibleChanged: shown => showing = shown
                // A click dismisses the current tooltip even if the cursor remains
                // on the same tile. Reopen once the minimize animation ends.
                Timer {
                    interval: 500
                    running: entry.minimized && root.pointer>=0 && entry.distance<entry.width/2 && !menu.opened
                    onTriggered: entry.showToolTip()
                }
                interactive: minimized
                mainItem: minimized ? thumbnail : null
                property Item thumbnail: Column {
                    visible: entry.showing && entry.minimized
                    width: 204
                    spacing: 4
                    Item {
                        width: 204; height: 118
                        K.Icon {
                            anchors.centerIn: parent
                            width: 68; height: 68
                            source: entry.artwork
                            visible: !stream.item?.ready
                        }
                        Loader {
                            id: stream
                            anchors.fill: parent
                            active: entry.showing && entry.minimized && entry.model.WinIdList.length>0
                            sourceComponent: PipeWire.PipeWireSourceItem {
                                nodeId: request.nodeId
                                Tasks.ScreencastingRequest { id:request; uuid:entry.model.WinIdList[0] }
                            }
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: {entry.hideToolTip(); apps.requestActivate(entry.idx())}
                        }
                    }
                    C.Label {
                        text: entry.model.display || entry.label
                        width: 204
                        horizontalAlignment: Text.AlignHCenter
                        elide: Text.ElideMiddle
                    }
                }
            }
        }
        Item {
            width:32; height:parent.height
            Column {
                anchors.bottom:parent.bottom; anchors.bottomMargin:7
                anchors.horizontalCenter:parent.horizontalCenter
                spacing:3
                Repeater {
                    model:6
                    Rectangle {
                        required property int index
                        anchors.horizontalCenter:parent.horizontalCenter
                        width:12+index*2; height:4; color:"#65ffffff"
                    }
                }
            }
        }
        Tile {
            dock:root; label:"Applications"; artwork:Qt.resolvedUrl("book.svg")
            onActivated: DBus.SessionBus.asyncCall({service:"org.kde.plasmashell", path:"/PlasmaShell",
                iface:"org.kde.PlasmaShell",member:"activateLauncherMenu"})
        }
        Tile {
            dock:root; label:"Documents"; artwork:Qt.resolvedUrl("documents.svg")
            onActivated: Qt.openUrlExternally(StandardPaths.writableLocation(StandardPaths.DocumentsLocation))
        }
        Tile {
            dock:root; label:"Downloads";artwork:Art.images["org.glacier.downloads"] || Qt.resolvedUrl("stack.svg")
            onActivated: root.invoke("Stack")
            onOptions: root.invoke("Downloads")
        }
        Tile {
            dock:root; label:"Trash";artwork:Art.images["org.glacier.trash"] || Qt.resolvedUrl("trash.svg")
            onActivated: root.invoke("Trash")
        }
    }
}
