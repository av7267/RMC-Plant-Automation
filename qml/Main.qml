import QtQuick
import QtQuick.Controls


ApplicationWindow {
    id: window
    width: 1080
    height: 760
    visible: true
    title: "RMC Plant Automation — SCADA Edge Console"
    color: "#18181f"

    PlantDashboard {
        anchors.fill: parent
        objectName: "plantDashboard"
    }
    Component.onCompleted: {
        console.log("plantController:", plantController)
        console.log("plantController type:", typeof plantController)
    }
}