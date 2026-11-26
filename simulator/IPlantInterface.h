#pragma once
#include <QObject>
#include <QString>
#include "../core/TelemetryData.h"
#include "../core/BatchData.h"


//this defines what a plant must do

class IPlantInterface : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual ~IPlantInterface() = default;

public slots:
    virtual void loadBatch(const BatchJob &job) = 0;
    virtual void startBatch() = 0;
    virtual void pauseBatch() = 0;
    virtual void resumeBatch() = 0;
    virtual void cancelBatch() = 0;
    virtual void triggerEmergencyStop() = 0;
    virtual void resetEmergencyStop() = 0;
    virtual void injectSimulatedFault(const QString &faultMessage) = 0;
    virtual void clearFault() = 0;

signals:
    void telemetryUpdated(const PlantTelemetry &telemetry);
    void batchLoaded(const QString &batchId);
    void batchStarted(const QString &batchId);
    void batchRejected(const QString &reason);
    void batchCompleted(const QString &batchId);
    void plantErrorOccurred(const QString &error);
};