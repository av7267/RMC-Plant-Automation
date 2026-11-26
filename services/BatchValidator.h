#pragma once
#include <QString>
#include "../core/MixDesign.h"
#include "../core/BatchData.h"
#include "../core/TelemetryData.h"

struct ValidationResult {
    bool isValid{false};   //Whether validation succeeded
    QString errorMessage{""};  //	Explains why validation failed
    BatchJob preparedJob;  //Contains the calculated batch if valid
};

struct PreviewResult {
    bool isValid{false};
    QString errorMessage{""};
    double targetAggregate{0.0};
    double targetCement{0.0};
    double targetWater{0.0};
    double targetAdmixture{0.0};
};

class BatchValidator {
public:
    static constexpr double MIN_BATCH_VOLUME_M3 = 0.5;
    static constexpr double MAX_BATCH_VOLUME_M3 = 3.0;

    PreviewResult validatePreview(const MixDesign &recipe, double volumeM3) const;

    ValidationResult validateAndCreateJob(
        const MixDesign &recipe,
        double requestedVolumeM3,
        const PlantTelemetry &currentTelemetry
        ) const;
};