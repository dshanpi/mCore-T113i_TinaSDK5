import QtQuick 2.9
import QtQuick.Controls 2.2

ApplicationWindow {
    visible: true
    width: 1920
    height: 1080
    title: "T113-i Qt5 smoke test"
    color: "#10243c"

    Column {
        anchors.centerIn: parent
        spacing: 36

        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "T113-i / Qt 5.11 / LinuxFB"
            color: "white"
            font.pixelSize: 64
        }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 720
            height: 180
            radius: 24
            color: "#35b779"

            Text {
                anchors.centerIn: parent
                text: "QML + Quick Controls 2 OK"
                color: "#081c15"
                font.pixelSize: 42
            }
        }
    }
}
