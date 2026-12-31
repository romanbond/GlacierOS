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
    property bool stack: false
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
    // The light falls away under the icon instead of making an opaque strip.
    Canvas {
        anchors.horizontalCenter:parent.horizontalCenter
        anchors.bottom:parent.bottom;anchors.bottomMargin:16
        width:tile.width*1.17;height:15
        opacity:.9-tile.lift*.035
        onWidthChanged:requestPaint()
        onPaint:{
            const c=getContext("2d")
            c.reset();c.scale(width,height)
            const g=c.createRadialGradient(.5,.5,0,.5,.5,.5)
            g.addColorStop(0,"rgba(15,7,22,.38)")
            g.addColorStop(1,"rgba(18,8,22,0)")
            c.fillStyle=g;c.fillRect(0,0,1,1)
        }
    }
    Repeater {
        model:tile.stack?3:0
        Rectangle{
            required property int index
            width:picture.width*(.52+index*.07);height:width
            anchors.horizontalCenter:picture.horizontalCenter
            anchors.bottom:picture.bottom;anchors.bottomMargin:picture.height*(.42-index*.11)
            radius:tile.label==="Applications"?width/2:2
            rotation:tile.label==="Applications"?-7:0
            color:index===1?"#ccd0d7":"#fffdfb";border.color:"#65616c"
        }
    }
    K.Icon {
        id: picture
        source: tile.artwork
        width: Math.min(tile.height-20, tile.width*1.005+tile.zoom*17)
        height: width
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 18+tile.lift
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
        width: picture.width; height:17; clip:true
        K.Icon {
            source: picture.source; width: picture.width; height:width
            transform: Scale { yScale:-1; origin.y:picture.height/2 }
            opacity:.35
        }
    }
    Canvas {
        visible: tile.running
        anchors.horizontalCenter:parent.horizontalCenter
        anchors.bottom: parent.bottom;anchors.bottomMargin:1
        width:22;height:12
        onPaint:{
            const c=getContext("2d")
            c.reset();c.scale(1,.54)
            const g=c.createRadialGradient(11,11,0,11,11,11)
            g.addColorStop(0,"#ffffff");g.addColorStop(.29,"#f5ffff")
            g.addColorStop(.54,"rgba(110,205,255,.88)");g.addColorStop(1,"rgba(80,172,255,0)")
            c.fillStyle=g;c.fillRect(0,0,22,22)
        }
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
