#ifndef PLANTENUMS_H
#define PLANTENUMS_H
#include <QMetaType>

// Plant states, equipment states, approval states


enum class EquipmentState {
    Stopped = 0,
        Running,
        Faulted
};

//PlantStatus describes the overall production state.

enum class PlantHealthState {
    Normal = 0,
    Faulted,
    EmergencyStop
};

//EquipmentState describes individual equipment.

enum class PlantRunState {
    Idle = 0,
    BatchLoaded,
    Weighing,
    Mixing,
    Paused,
    Interrupted,
    Completed
};


Q_DECLARE_METATYPE(EquipmentState)
Q_DECLARE_METATYPE(PlantHealthState)
Q_DECLARE_METATYPE(PlantRunState)

#endif // PLANTENUMS_H
