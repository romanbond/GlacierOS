import QtQuick
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.taskmanager as Tasks

PlasmoidItem {
    id: root
    preferredRepresentation: fullRepresentation
    property string caption: "Desktop"
    Layout.minimumWidth: title.implicitWidth + 12
    Layout.preferredWidth: Layout.minimumWidth
    Layout.maximumWidth: Layout.minimumWidth
    Tasks.TasksModel { id: apps; groupMode: Tasks.TasksModel.GroupDisabled }
    Repeater {
        model: apps
        delegate: Item {
            required property var model
            readonly property bool current: model.IsActive
            function updateName() {
                if (current) root.caption = model.AppName || model.display || "Desktop"
            }
            onCurrentChanged: {
                if (!current) reset.restart()
                else updateName()
            }
            Component.onCompleted: updateName()
        }
    }
    Timer {
        id: reset
        interval: 150
        onTriggered: if (!apps.activeTask.valid) root.caption = "Desktop"
    }
    Text {
        id: title
        anchors.centerIn: parent
        text: root.caption
        color: "#171717"
        font.pixelSize: 13
        font.bold: true
        maximumLineCount: 1
        elide: Text.ElideRight
        width: Math.min(190, implicitWidth)
    }
}
