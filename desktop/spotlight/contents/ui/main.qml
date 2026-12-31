import QtQuick
import QtCore
import QtQuick.Layouts
import QtQuick.Controls as C
import org.kde.plasma.plasmoid
import org.kde.plasma.workspace.dbus as DBus

PlasmoidItem {
    id: root
    preferredRepresentation: fullRepresentation
    readonly property string login: decodeURIComponent(String(StandardPaths.writableLocation(StandardPaths.HomeLocation)).split("/").pop())
    Layout.minimumWidth: row.implicitWidth
    Layout.preferredWidth: row.implicitWidth
    Layout.maximumWidth: row.implicitWidth
    function command(action) {
        DBus.SessionBus.asyncCall({service:"org.glacier.Shell",path:"/Shell",iface:"org.glacier.Shell",member:action})
    }
    function openSearch() { command("Search") }
    Row {
        id: row
        height:parent.height
        Rectangle {
            height:parent.height
            width:login.implicitWidth+19
            color: account.visible ? "#346fde":"transparent"
            Text {
                id:login;anchors.centerIn:parent
                text:root.login;font.weight:Font.DemiBold;font.pixelSize:14
                color:account.visible?"white":"#212121"
            }
            Accessible.role:Accessible.Button
            Accessible.name:root.login
            Accessible.onPressAction:account.open()
            TapHandler { onTapped:account.open() }
            C.Menu {
                id:account
                y:row.height
                popupType:C.Popup.Window
                C.MenuItem {text:root.login;enabled:false}
                C.MenuSeparator {}
                C.MenuItem {text:"Open Home Folder";onTriggered:DBus.SessionBus.asyncCall({
                    service:"org.glacier.Shell",path:"/Shell",iface:"org.glacier.Shell",member:"Finder",arguments:["Home"]})}
                C.MenuItem {text:"System Preferences…";onTriggered:root.command("Preferences")}
                C.MenuItem {text:"Lock Screen";onTriggered:DBus.SessionBus.asyncCall({
                    service:"org.freedesktop.ScreenSaver",path:"/ScreenSaver",iface:"org.freedesktop.ScreenSaver",member:"Lock"})}
            }
        }
        Rectangle {
            width:33;height:parent.height
            color: hit.pressed ? "#3474c7" : "transparent"
            Accessible.role:Accessible.Button
            Accessible.name:"Search"
            Accessible.onPressAction:root.openSearch()
            Image {
                anchors.centerIn: parent
                width: 17; height: 17
                source: "search.svg"
                sourceSize: Qt.size(34,34)
            }
            MouseArea { id: hit; anchors.fill: parent; onClicked: root.openSearch() }
        }
    }
}
