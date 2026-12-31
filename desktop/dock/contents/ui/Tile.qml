import QtQuick
import org.kde.plasma.core as PlasmaCore
import org.kde.kirigami as K

PlasmaCore.ToolTipArea {
    id: tile
    mainText: label
    required property var dock
    required property var artwork
    required property string label
    property bool running: false
    property bool calendar: false
    property bool minimized: false
    property real distance: Math.abs(dock.pointer-x-width/2)
    property real zoom: dock.zoom && dock.pointer>=0 ? Math.max(0,1-distance/(width*1.65)) : 0
    property real lift: 0
    signal activated()
    signal options()
    signal filesDropped(var urls)
    width: dock.step
    height: parent.height
    z: zoom
    Accessible.role: Accessible.Button
    Accessible.name: label
    Accessible.onPressAction: activated()
    activeFocusOnTab: true
    Keys.onReturnPressed: activated()
    Keys.onSpacePressed: activated()
    function bounce() { if (dock.motion) hop.restart() }
    SequentialAnimation {
        id: hop
        NumberAnimation { target: tile; property:"lift"; to: 16; duration: 170; easing.type: Easing.OutQuad }
        NumberAnimation { target: tile; property:"lift"; to: 0; duration: 380; easing.type: Easing.OutBounce }
    }
    K.Icon {
        id: picture
        source: tile.artwork
        width: Math.min(tile.height-20, tile.width*.98+tile.zoom*12)
        height: width
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20+tile.lift
        opacity: mouse.pressed ? .58 : 1
        smooth: true
        Loader {
            anchors.fill: parent
            active: tile.calendar
            sourceComponent: Item {
                rotation: -10
                property date today: new Date()
                Timer {
                    interval: 60000; running: true; repeat: true
                    onTriggered: parent.today = new Date()
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height*.202
                    text: Qt.formatDate(parent.today, "MMM").toUpperCase()
                    color: "white"; font.bold: true; font.pixelSize: parent.width*.12
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height*.295
                    text: parent.today.getDate()
                    color: "#282531"; font.bold: true; font.pixelSize: parent.width*.44
                }
            }
        }
        Behavior on width { NumberAnimation { duration: 90 } }
    }
    Item {
        anchors.top: picture.bottom
        anchors.topMargin: 1+2*tile.lift
        anchors.horizontalCenter: parent.horizontalCenter
        width: picture.width; height:19; clip:true
        K.Icon {
            source: picture.source; width: picture.width; height:width
            transform: Scale { yScale:-1; origin.y:picture.height/2 }
            opacity:.31
        }
    }
    Rectangle {
        visible: tile.running
        width:13; height:7; radius:4
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom; anchors.bottomMargin:4
        color:"#7000caff"
        Rectangle { anchors.centerIn: parent; width:7; height:4; radius:2; color:"#dcffff" }
    }
    Rectangle {
        anchors.fill: picture; radius:4; visible:tile.activeFocus || target.containsDrag
        color:"transparent"; border.color:"white"; border.width:2
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled:true
        acceptedButtons:Qt.LeftButton | Qt.RightButton
        onPositionChanged: ev => tile.dock.pointer = tile.x+ev.x
        onEntered: tile.dock.pointer = tile.x+mouseX
        onExited: tile.dock.pointer = -1
        onClicked: ev => ev.button===Qt.RightButton ? tile.options() : tile.activated()
    }
    DropArea {
        id: target
        anchors.fill: parent
        onDropped: drop => {
            if(drop.hasUrls && drop.urls.length) {
                tile.filesDropped(drop.urls)
                drop.acceptProposedAction()
            }
        }
    }
}
