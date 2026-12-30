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
        Image {
            anchors.centerIn: parent
            width: 17; height: 17
            source: "search.svg"
            sourceSize: Qt.size(34,34)
        }
        MouseArea { id: hit; anchors.fill: parent; onClicked: openSearch() }
    }
}
