import QtQuick

Item {
    id: scene
    required property color accent
    property real approach: 0
    property real fade: 1
    opacity: fade

    Repeater {
        model: 10
        Rectangle {
            required property int index
            readonly property real angle: (index * 36 + 9) * Math.PI / 180
            width: scene.width * 0.075
            height: Math.max(3, scene.width * 0.012)
            radius: height / 2
            x: scene.width * (0.5 + 0.4 * Math.cos(angle)) - width / 2
            y: scene.height * (0.5 + 0.4 * Math.sin(angle)) - height / 2
            color: scene.accent
            rotation: index * 36 + 9
            opacity: Math.max(0, (scene.approach - 0.85) * 5)
        }
    }
    Image {
        anchors.centerIn: parent
        width: parent.width * 0.71; height: width
        source: "qrc:/fist.svg"
        sourceSize: Qt.size(width * 2, height * 2)
        scale: 0.18 + scene.approach * 0.82
        rotation: (1 - scene.approach) * -16
        y: 0
        anchors.verticalCenterOffset: (1 - scene.approach) * parent.height * 0.18
    }
    SequentialAnimation {
        running: true
        NumberAnimation { target: scene; property: "approach"; to: 1.08; duration: 290; easing.type: Easing.InCubic }
        NumberAnimation { target: scene; property: "approach"; to: 1; duration: 105; easing.type: Easing.OutQuad }
        PauseAnimation { duration: 210 }
        NumberAnimation { target: scene; property: "fade"; to: 0; duration: 190 }
        ScriptAction { script: scene.finished() }
    }
    signal finished()
}
