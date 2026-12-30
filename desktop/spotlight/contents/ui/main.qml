import QtQuick
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.workspace.dbus as DBus

PlasmoidItem {
    preferredRepresentation: fullRepresentation
    Layout.minimumWidth: 30
    Layout.preferredWidth: 30
    Layout.maximumWidth: 30
    toolTipMainText: "Search  ·  Meta+Space"
    function openSearch() {
        DBus.SessionBus.asyncCall({service:"org.glacier.Shell", path:"/Shell", iface:"org.glacier.Shell", member:"Search"})
    }
    Rectangle {
        anchors.fill: parent
        color: hit.pressed ? "#3474c7" : "transparent"
        Rectangle {
            x: 7; y: (parent.height - 14)/2; width: 11; height: 11; radius: 6
            border.width: 2; border.color: hit.pressed ? "white" : "#242424"; color: "transparent"
            Rectangle {
                x: 8; y: 11; width: 8; height: 2; radius: 1; rotation: 45; color: parent.border.color
            }
        }
        MouseArea { id: hit; anchors.fill: parent; onClicked: openSearch() }
    }
}
