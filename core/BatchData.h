#pragma once
#include <QString>
#include <QMetaType>
#include "MixDesign.h"

enum class BatchState {
    Draft = 0,
    Validated,
    Approved,
    Queued,
    InProduction,
    Completed,
    Cancelled,
    Exception
};

struct BatchJob {
    QString batchId{""};
    MixDesign recipeSnapshot;
    double requestedVolume{0.0};

    double targetAggregateWeight{0.0};
    double targetCementWeight{0.0};
    double targetWaterWeight{0.0};
    double targetAdmixtureWeight{0.0};

    BatchState state{BatchState::Draft};
};

Q_DECLARE_METATYPE(BatchState)
Q_DECLARE_METATYPE(BatchJob)