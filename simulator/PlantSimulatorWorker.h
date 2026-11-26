#pragma once
#include "IPlantInterface.h"
#include <QTimer>
#include <QDateTime>

// this performs the plant silumation

class PlantSimulatorWorker : public IPlantInterface {
    Q_OBJECT
public:
    explicit PlantSimulatorWorker(QObject *parent = nullptr);
    ~PlantSimulatorWorker() override;

public slots:
    void initialise();
    void loadBatch(const BatchJob &job) override;
    void startBatch() override;
    void pauseBatch() override;
    void resumeBatch() override;
    void cancelBatch() override;
    void triggerEmergencyStop() override;
    void resetEmergencyStop() override;
    void injectSimulatedFault(const QString &faultMessage) override;
    void clearFault() override;

private slots:
    void simulationStep();

private:
    void stopAllActuators();

    QTimer *m_simTimer{nullptr};
    PlantTelemetry m_telemetry;
    BatchJob m_currentJob;
    bool m_hasActiveJob{false};
    PlantRunState m_prePausedState{PlantRunState::Idle};
    int m_mixingTicksRemaining{0};
};