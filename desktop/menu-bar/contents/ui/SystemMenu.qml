import QtQuick
import QtQuick.Controls as C
import org.kde.kirigami as K
import org.kde.plasma.workspace.dbus as DBus

Rectangle {
    id: system
    width: 37
    color: menu.visible ? "#3472ce" : "transparent"
    Accessible.role: Accessible.Button
    Accessible.name: "System menu"
    Accessible.onPressAction: menu.open()
    activeFocusOnTab: true
    Keys.onSpacePressed: menu.open()
    Keys.onReturnPressed: menu.open()
    Image {
        anchors.centerIn: parent
        width: 20; height: 20
        sourceSize: Qt.size(40,40)
        source: menu.visible ? "apple-active.svg" : "apple.svg"
    }
    TapHandler { onTapped: menu.open() }
    function command(action) {
        let endpoint=["org.glacier.Shell","/Shell","org.glacier.Shell"]
        if (action.startsWith("prompt"))
            endpoint=["org.kde.LogoutPrompt","/LogoutPrompt","org.kde.LogoutPrompt"]
        else if (action === "activateLauncherMenu")
            endpoint=["org.kde.plasmashell","/PlasmaShell","org.kde.PlasmaShell"]
        else if (action === "Lock")
            endpoint=["org.freedesktop.ScreenSaver","/ScreenSaver","org.freedesktop.ScreenSaver"]
        DBus.SessionBus.asyncCall({service:endpoint[0],path:endpoint[1],iface:endpoint[2],member:action})
    }
    C.Menu {
        id: menu
        popupType: C.Popup.Window
        y: system.height
        width: 244
        padding: 5
        background: Rectangle { color: "#fcfcfc"; radius: 5; border.color: "#999" }
        Instantiator {
            model: [
                ["About This Computer","About",""],
                ["","",""],
                ["System Preferences…","Preferences","glacier-preferences"],
                ["Dock…","DockSettings",""],
                ["Applications…","activateLauncherMenu",""],
                ["","",""],
                ["Browser","Browser","glacier-browser"],
                ["Terminal","Terminal","glacier-terminal"],
                ["Activity Monitor","Monitor","glacier-monitor"],
                ["","",""],
                ["Lock Screen","Lock",""],
                ["Restart…","promptReboot",""],
                ["Shut Down…","promptShutDown",""],
                ["","",""],
                ["Log Out…","promptLogout",""]
            ]
            delegate: C.MenuItem {
                id: item
                required property var modelData
                enabled: !!modelData[1]
                text: modelData[0]
                implicitHeight: enabled ? 23 : 9
                background: Rectangle {
                    color: item.highlighted && item.enabled ? "#346ecc" : "transparent"
                    Rectangle { visible: !item.enabled; anchors.centerIn: parent; width: parent.width-6; height: 1; color: "#cacaca" }
                }
                contentItem: Item {
                    K.Icon {
                        width: 17; height: 17
                        x: 3; anchors.verticalCenter: parent.verticalCenter
                        source: item.modelData[2]
                        visible: !!item.modelData[2]
                    }
                    Text {
                        x: 26; anchors.verticalCenter: parent.verticalCenter
                        text: item.text
                        color: item.highlighted ? "white" : "#151515"
                        font.pixelSize: 13
                    }
                }
                onTriggered: system.command(modelData[1])
            }
            onObjectAdded: (index, obj) => menu.insertItem(index,obj)
            onObjectRemoved: (index, obj) => menu.removeItem(obj)
        }
    }
}
