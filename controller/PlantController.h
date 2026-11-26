#pragma once
#include <QObject>
#include <QThread>
#include <QStringList>
#include <QVariantMap>

#include "../core/TelemetryData.h"
#include "../core/BatchData.h"
#include "../repositories/MixDesignRepository.h"
#include "../services/BatchValidator.h"
#include "../simulator/PlantSimulatorWorker.h"

class PlantController : public QObject {
    Q_OBJECT

    Q_PROPERTY(double aggregateWeight READ aggregateWeight NOTIFY telemetryChanged)
    Q_PROPERTY(double cementWeight READ cementWeight NOTIFY telemetryChanged)
    Q_PROPERTY(double waterWeight READ waterWeight NOTIFY telemetryChanged)
    Q_PROPERTY(double admixtureWeight READ admixtureWeight NOTIFY telemetryChanged)
    Q_PROPERTY(double batchProgress READ batchProgress NOTIFY telemetryChanged)
    Q_PROPERTY(bool emergencyStopActive READ emergencyStopActive NOTIFY telemetryChanged)
    Q_PROPERTY(QString activeAlarmText READ activeAlarmText NOTIFY telemetryChanged)
    Q_PROPERTY(bool mixerRunning READ mixerRunning NOTIFY telemetryChanged)

    Q_PROPERTY(QString currentBatchId READ currentBatchId NOTIFY batchStateChanged)
    Q_PROPERTY(QString batchStatusText READ batchStatusText NOTIFY batchStateChanged)
    Q_PROPERTY(double targetAggregate READ targetAggregate NOTIFY batchTargetsChanged)
    Q_PROPERTY(double targetCement READ targetCement NOTIFY batchTargetsChanged)
    Q_PROPERTY(double targetWater READ targetWater NOTIFY batchTargetsChanged)
    Q_PROPERTY(double targetAdmixture READ targetAdmixture NOTIFY batchTargetsChanged)

    Q_PROPERTY(bool canStageBatch READ canStageBatch NOTIFY plantStateChanged)
    Q_PROPERTY(bool canStartProduction READ canStartProduction NOTIFY plantStateChanged)
    Q_PROPERTY(bool isPaused READ isPaused NOTIFY plantStateChanged)
    Q_PROPERTY(bool isInterrupted READ isInterrupted NOTIFY plantStateChanged)
    Q_PROPERTY(bool isFaulted READ isFaulted NOTIFY plantStateChanged)

public:
    explicit PlantController(QObject *parent = nullptr);
    ~PlantController() override;

    double aggregateWeight() const { return m_latestTelemetry.aggregateWeight; }
    double cementWeight() const { return m_latestTelemetry.cementWeight; }
    double waterWeight() const { return m_latestTelemetry.waterWeight; }
    double admixtureWeight() const { return m_latestTelemetry.admixtureWeight; }
    double batchProgress() const { return m_latestTelemetry.batchProgress; }
    bool emergencyStopActive() const { return m_latestTelemetry.healthState == PlantHealthState::EmergencyStop; }
    QString activeAlarmText() const { return m_latestTelemetry.activeAlarmText; }
    bool mixerRunning() const { return m_latestTelemetry.mainMixer == EquipmentState::Running; }

    QString currentBatchId() const { return m_currentBatchId; }
    QString batchStatusText() const;
    double targetAggregate() const { return m_activeJob.targetAggregateWeight; }
    double targetCement() const { return m_activeJob.targetCementWeight; }
    double targetWater() const { return m_activeJob.targetWaterWeight; }
    double targetAdmixture() const { return m_activeJob.targetAdmixtureWeight; }

    bool canStageBatch() const;
    bool canStartProduction() const { return m_latestTelemetry.runState == PlantRunState::BatchLoaded; }
    bool isPaused() const { return m_latestTelemetry.runState == PlantRunState::Paused; }
    bool isInterrupted() const { return m_latestTelemetry.runState == PlantRunState::Interrupted; }
    bool isFaulted() const { return m_latestTelemetry.healthState == PlantHealthState::Faulted; }

public slots:
    Q_INVOKABLE void requestStageBatch(const QString &recipeCode, double volumeM3);
    Q_INVOKABLE void requestStartProduction();
    Q_INVOKABLE void requestPause();
    Q_INVOKABLE void requestResume();
    Q_INVOKABLE void requestCancel();
    Q_INVOKABLE void requestClearFault();
    Q_INVOKABLE void requestEmergencyStop();
    Q_INVOKABLE void requestResetEStop();
    Q_INVOKABLE void requestTriggerFault(const QString &message);

    Q_INVOKABLE QStringList getApprovedRecipeCodes() const;
    Q_INVOKABLE QVariantMap calculateBatchPreview(const QString &recipeCode, double volumeM3);

signals:
    void telemetryChanged();
    void batchStateChanged();
    void batchTargetsChanged();
    void plantStateChanged();

    void batchValidationFailed(const QString &errorMessage);
    void batchStagedSuccessfully(const QString &batchId);
    void batchStartedSuccessfully(const QString &batchId);
    void batchCompletedSuccessfully(const QString &batchId);

    void sigLoadBatch(const BatchJob &job);
    void sigStartBatch();
    void sigPauseBatch();
    void sigResumeBatch();
    void sigCancelBatch();
    void sigClearFault();
    void sigEStop();
    void sigResetEStop();
    void sigInjectFault(const QString &msg);

private slots:
    void onTelemetryReceived(const PlantTelemetry &telemetry);
    void onWorkerBatchLoaded(const QString &batchId);
    void onWorkerBatchStarted(const QString &batchId);
    void onWorkerBatchRejected(const QString &reason);
    void onWorkerBatchCompleted(const QString &batchId);

private:
    QThread m_workerThread;
    PlantSimulatorWorker *m_worker{nullptr};

    MixDesignRepository m_recipeRepo;
    BatchValidator m_validator;

    PlantTelemetry m_latestTelemetry;
    BatchJob m_activeJob;
    QString m_currentBatchId{""};
};