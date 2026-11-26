import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: dashboard
    Component.onCompleted: {
        console.log("Dashboard controller:", plantController)
        console.log("Dashboard controller type:", typeof plantController)
    }

    property bool eStop: plantController.emergencyStopActive
    property bool isFaulted: plantController.isFaulted
    property bool mixer: plantController.mixerRunning
    property string alarmText: plantController.activeAlarmText
    property string batchStatus: plantController.batchStatusText
    property string batchId: plantController.currentBatchId

    property bool canStage: plantController.canStageBatch
    property bool canStart: plantController.canStartProduction
    property bool isPaused: plantController.isPaused
    property bool isInterrupted: plantController.isInterrupted

    property string validationError: ""

    Connections {
        target: plantController
        function onBatchValidationFailed(msg) { dashboard.validationError = msg; }
        function onBatchStagedSuccessfully(id) { dashboard.validationError = ""; }
        function onBatchStartedSuccessfully(id) { dashboard.validationError = ""; }
        function onBatchCompletedSuccessfully(id) { dashboard.validationError = ""; }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        // 1. Status & Alarm Banner
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 50
            radius: 6
            color: dashboard.eStop ? "#d32f2f" :
                   dashboard.isFaulted ? "#c62828" :
                   dashboard.isInterrupted ? "#e65100" : "#2b2b36"

            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                Text {
                    Layout.fillWidth: true
                    text: (dashboard.eStop || dashboard.isFaulted)
                          ? "ALARM: " + dashboard.alarmText
                          : "STATUS: " + dashboard.batchStatus + (dashboard.batchId !== "" ? " [" + dashboard.batchId + "]" : "")
                    color: "white"
                    font.bold: true
                    font.pixelSize: 15
                }
                Text {
                    text: "Mixer: " + (dashboard.mixer ? "RUNNING" : "STOPPED")
                    color: dashboard.mixer ? "#4caf50" : "#aaaaaa"
                    font.bold: true
                }
            }
        }

        // 2. Validation Feedback Banner
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 34
            radius: 4
            color: "#bf360c"
            visible: dashboard.validationError !== ""

            RowLayout {
                anchors.fill: parent
                anchors.margins: 8
                Text {
                    Layout.fillWidth: true
                    text: "⚠️ " + dashboard.validationError
                    color: "white"
                    font.bold: true
                }
                Button {
                    text: "✕"
                    flat: true
                    onClicked: dashboard.validationError = ""
                }
            }
        }

        // 3. Order Staging Panel
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 120
            color: "#252530"
            radius: 8

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 6

                Text { text: "PRODUCTION ORDER CREATION & STAGING"; color: "#8e8e9f"; font.bold: true; font.pixelSize: 11 }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 14

                    ColumnLayout {
                        Text { text: "Mix Design:"; color: "white"; font.pixelSize: 11 }
                        ComboBox {
                            id: recipeCombo
                            implicitWidth: 150
                            model: plantController.getApprovedRecipeCodes()
                            enabled: dashboard.canStage
                        }
                    }

                    ColumnLayout {
                        Text { text: "Volume (m³):"; color: "white"; font.pixelSize: 11 }
                        SpinBox {
                            id: volumeSpin
                            from: 5
                            to: 30
                            value: 15
                            stepSize: 5
                            editable: true
                            enabled: dashboard.canStage

                            property real realValue: value / 10.0
                            textFromValue: function(val, loc) { return (val / 10.0).toFixed(1) + " m³"; }
                            valueFromText: function(txt, loc) { return Math.round(parseFloat(txt) * 10); }
                        }
                    }

                    ColumnLayout {
                        id: previewColumn

                        Layout.fillWidth: true

                        Text {
                            text: "Calculated Target Breakdown:"
                            color: "#8e8e9f"
                            font.pixelSize: 11
                        }

                        readonly property var preview:
                            plantController.calculateBatchPreview(
                                recipeCombo.currentText,
                                volumeSpin.realValue
                            )

                        Text {
                            text: previewColumn.preview.valid
                                  ? "Agg: " + previewColumn.preview.targetAggregate.toFixed(0) + " kg | Cem: " +
                                    previewColumn.preview.targetCement.toFixed(0) + " kg | Wat: " +
                                    previewColumn.preview.targetWater.toFixed(0) + " kg | Adm: " +
                                    previewColumn.preview.targetAdmixture.toFixed(1) + " L"
                                  : "⚠️ " + previewColumn.preview.error

                            color: previewColumn.preview.valid ? "#00e5ff" : "#ff5252"
                            font.bold: true
                            font.pixelSize: 12
                        }
                    }

                    Button {
                        text: "STAGE BATCH"
                        enabled: dashboard.canStage
                        Layout.alignment: Qt.AlignBottom
                        background: Rectangle { color: parent.enabled ? "#1565c0" : "#424242"; radius: 4 }
                        contentItem: Text { text: parent.text; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                        onClicked: plantController.requestStageBatch(recipeCombo.currentText, volumeSpin.realValue)
                    }

                    Button {
                        text: "START PRODUCTION"
                        enabled: dashboard.canStart && !dashboard.eStop && !dashboard.isFaulted
                        Layout.alignment: Qt.AlignBottom
                        background: Rectangle { color: parent.enabled ? "#2e7d32" : "#424242"; radius: 4 }
                        contentItem: Text { text: parent.text; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                        onClicked: plantController.requestStartProduction()
                    }
                }
            }
        }

        // 4. Live Scale Telemetry (4 Scales)
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 110
            spacing: 12

            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true; color: "#2a2a35"; radius: 8
                ColumnLayout {
                    anchors.centerIn: parent
                    Text { text: "AGGREGATE SCALE"; color: "#8e8e9f"; font.pixelSize: 11 }
                    Text { text: plantController.aggregateWeight.toFixed(1) + " kg"; color: "#00e5ff"; font.pixelSize: 22; font.bold: true }
                    Text { text: "Target: " + plantController.targetAggregate.toFixed(1) + " kg"; color: "#6b6b7b"; font.pixelSize: 11 }
                }
            }
            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true; color: "#2a2a35"; radius: 8
                ColumnLayout {
                    anchors.centerIn: parent
                    Text { text: "CEMENT SCALE"; color: "#8e8e9f"; font.pixelSize: 11 }
                    Text { text: plantController.cementWeight.toFixed(1) + " kg"; color: "#ffab00"; font.pixelSize: 22; font.bold: true }
                    Text { text: "Target: " + plantController.targetCement.toFixed(1) + " kg"; color: "#6b6b7b"; font.pixelSize: 11 }
                }
            }
            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true; color: "#2a2a35"; radius: 8
                ColumnLayout {
                    anchors.centerIn: parent
                    Text { text: "WATER DOSING"; color: "#8e8e9f"; font.pixelSize: 11 }
                    Text { text: plantController.waterWeight.toFixed(1) + " kg"; color: "#29b6f6"; font.pixelSize: 22; font.bold: true }
                    Text { text: "Target: " + plantController.targetWater.toFixed(1) + " kg"; color: "#6b6b7b"; font.pixelSize: 11 }
                }
            }
            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true; color: "#2a2a35"; radius: 8
                ColumnLayout {
                    anchors.centerIn: parent
                    Text { text: "ADMIXTURE DOSING"; color: "#8e8e9f"; font.pixelSize: 11 }
                    Text { text: plantController.admixtureWeight.toFixed(1) + " L"; color: "#ab47bc"; font.pixelSize: 22; font.bold: true }
                    Text { text: "Target: " + plantController.targetAdmixture.toFixed(1) + " L"; color: "#6b6b7b"; font.pixelSize: 11 }
                }
            }
        }

        // 5. Overall Progress
        ColumnLayout {
            Layout.fillWidth: true
            Text { text: "Batch Production Progress: " + plantController.batchProgress.toFixed(0) + "%"; color: "white" }
            ProgressBar { Layout.fillWidth: true; value: plantController.batchProgress / 100.0 }
        }

        Item { Layout.fillHeight: true }

        // 6. Operator Controls
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Button {
                text: "PAUSE (HOLD)"
                enabled: !dashboard.canStage && !dashboard.canStart && !dashboard.isPaused && !dashboard.isInterrupted
                onClicked: plantController.requestPause()
            }

            Button {
                text: "RESUME"
                enabled: (dashboard.isPaused || dashboard.isInterrupted) && !dashboard.eStop && !dashboard.isFaulted
                onClicked: plantController.requestResume()
            }

            Button {
                text: "CANCEL BATCH"
                enabled: (!dashboard.canStage || dashboard.isInterrupted) && !dashboard.eStop
                background: Rectangle { color: parent.enabled ? "#c62828" : "#424242"; radius: 4 }
                contentItem: Text { text: parent.text; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                onClicked: plantController.requestCancel()
            }

            Button {
                text: "CLEAR FAULT"
                visible: dashboard.isFaulted
                background: Rectangle { color: "#f57c00"; radius: 4 }
                contentItem: Text { text: parent.text; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                onClicked: plantController.requestClearFault()
            }

            Button {
                text: "INJECT GATE FAULT"
                onClicked: plantController.requestTriggerFault("AGGREGATE GATE 2 TRIP")
            }

            Item { Layout.fillWidth: true }

            Button {
                text: dashboard.eStop ? "RESET E-STOP" : "EMERGENCY STOP"
                background: Rectangle { color: dashboard.eStop ? "#ff9800" : "#d32f2f"; radius: 4 }
                contentItem: Text { text: parent.text; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                onClicked: dashboard.eStop ? plantController.requestResetEStop() : plantController.requestEmergencyStop()
            }
        }
    }
}