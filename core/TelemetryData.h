#pragma once
#include <QMetaType>
#include <QString>
#include "PlantEnums.h"


struct PlantTelemetry {
    double aggregateWeight{0.0};
    double cementWeight{0.0};
    double waterWeight{0.0};
    double admixtureWeight{0.0};

    EquipmentState aggregateConveyor{EquipmentState::Stopped};
    EquipmentState cementScrew{EquipmentState::Stopped};
    EquipmentState waterPump{EquipmentState::Stopped};
    EquipmentState admixturePump{EquipmentState::Stopped};
    EquipmentState mainMixer{EquipmentState::Stopped};

    PlantHealthState healthState{PlantHealthState::Normal};
    PlantRunState runState{PlantRunState::Idle};

    double batchProgress{0.0};
    QString activeAlarmText{""};
    qint64 timestampMs{0};
};




Q_DECLARE_METATYPE(PlantTelemetry)