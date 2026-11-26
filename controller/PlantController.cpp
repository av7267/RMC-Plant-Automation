#include "PlantController.h"

PlantController::PlantController(QObject *parent)
    : QObject(parent)
{
    m_worker = new PlantSimulatorWorker();
    m_worker->moveToThread(&m_workerThread);

    connect(&m_workerThread, &QThread::started, m_worker, &PlantSimulatorWorker::initialise);
    connect(&m_workerThread, &QThread::finished, m_worker, &QObject::deleteLater);

    // Command forwarders
    connect(this, &PlantController::sigLoadBatch, m_worker, &PlantSimulatorWorker::loadBatch, Qt::QueuedConnection);
    connect(this, &PlantController::sigStartBatch, m_worker, &PlantSimulatorWorker::startBatch, Qt::QueuedConnection);
    connect(this, &PlantController::sigPauseBatch, m_worker, &PlantSimulatorWorker::pauseBatch, Qt::QueuedConnection);
    connect(this, &PlantController::sigResumeBatch, m_worker, &PlantSimulatorWorker::resumeBatch, Qt::QueuedConnection);
    connect(this, &PlantController::sigCancelBatch, m_worker, &PlantSimulatorWorker::cancelBatch, Qt::QueuedConnection);
    connect(this, &PlantController::sigClearFault, m_worker, &PlantSimulatorWorker::clearFault, Qt::QueuedConnection);
    connect(this, &PlantController::sigEStop, m_worker, &PlantSimulatorWorker::triggerEmergencyStop, Qt::QueuedConnection);
    connect(this, &PlantController::sigResetEStop, m_worker, &PlantSimulatorWorker::resetEmergencyStop, Qt::QueuedConnection);
    connect(this, &PlantController::sigInjectFault, m_worker, &PlantSimulatorWorker::injectSimulatedFault, Qt::QueuedConnection);

    // Handshakes & Feedback
    connect(m_worker, &PlantSimulatorWorker::telemetryUpdated, this, &PlantController::onTelemetryReceived, Qt::QueuedConnection);
    connect(m_worker, &PlantSimulatorWorker::batchLoaded, this, &PlantController::onWorkerBatchLoaded, Qt::QueuedConnection);
    connect(m_worker, &PlantSimulatorWorker::batchStarted, this, &PlantController::onWorkerBatchStarted, Qt::QueuedConnection);
    connect(m_worker, &PlantSimulatorWorker::batchRejected, this, &PlantController::onWorkerBatchRejected, Qt::QueuedConnection);
    connect(m_worker, &PlantSimulatorWorker::batchCompleted, this, &PlantController::onWorkerBatchCompleted, Qt::QueuedConnection);

    m_workerThread.start();
}

PlantController::~PlantController() {
    m_workerThread.quit();
    m_workerThread.wait();
}

void PlantController::onTelemetryReceived(const PlantTelemetry &telemetry) {
    bool stateChanged = (m_latestTelemetry.runState != telemetry.runState ||
                         m_latestTelemetry.healthState != telemetry.healthState);
    m_latestTelemetry = telemetry;
    emit telemetryChanged();
    if (stateChanged) emit plantStateChanged();
}

void PlantController::onWorkerBatchLoaded(const QString &batchId) {
    m_currentBatchId = batchId;
    emit batchTargetsChanged();
    emit batchStateChanged();
    emit batchStagedSuccessfully(batchId);
}

void PlantController::onWorkerBatchStarted(const QString &batchId) {
    emit batchStateChanged();
    emit batchStartedSuccessfully(batchId);
}

void PlantController::onWorkerBatchRejected(const QString &reason) {
    emit batchValidationFailed("Worker rejected batch: " + reason);
    emit batchStateChanged();
}

void PlantController::onWorkerBatchCompleted(const QString &batchId) {
    emit batchStateChanged();
    emit batchCompletedSuccessfully(batchId);
}

QString PlantController::batchStatusText() const {
    if (m_latestTelemetry.healthState == PlantHealthState::EmergencyStop) return "EMERGENCY STOP";
    if (m_latestTelemetry.healthState == PlantHealthState::Faulted) return "PLANT FAULTED";

    switch (m_latestTelemetry.runState) {
    case PlantRunState::Idle: return "IDLE";
    case PlantRunState::BatchLoaded: return "BATCH STAGED (READY TO START)";
    case PlantRunState::Weighing: return "WEIGHING MATERIALS";
    case PlantRunState::Mixing: return "MIXING";
    case PlantRunState::Paused: return "PAUSED (HOLD)";
    case PlantRunState::Interrupted: return "INTERRUPTED (RECOVERY REQUIRED)";
    case PlantRunState::Completed: return "BATCH COMPLETED";
    }
    return "UNKNOWN";
}

bool PlantController::canStageBatch() const {
    return (m_latestTelemetry.healthState == PlantHealthState::Normal) &&
           (m_latestTelemetry.runState == PlantRunState::Idle ||
            m_latestTelemetry.runState == PlantRunState::Completed);
}

void PlantController::requestStageBatch(const QString &recipeCode, double volumeM3) {
    auto recipeOpt = m_recipeRepo.findByCode(recipeCode);
    if (!recipeOpt.has_value()) {
        emit batchValidationFailed("Selected recipe code does not exist.");
        return;
    }

    ValidationResult val = m_validator.validateAndCreateJob(recipeOpt.value(), volumeM3, m_latestTelemetry);
    if (!val.isValid) {
        emit batchValidationFailed(val.errorMessage);
        return;
    }

    m_activeJob = val.preparedJob;
    emit sigLoadBatch(m_activeJob);
}

void PlantController::requestStartProduction() {
    emit sigStartBatch();
}

void PlantController::requestPause() { emit sigPauseBatch(); }
void PlantController::requestResume() { emit sigResumeBatch(); }
void PlantController::requestCancel() {
    m_currentBatchId = "";
    emit sigCancelBatch();
}
void PlantController::requestClearFault() { emit sigClearFault(); }
void PlantController::requestEmergencyStop() { emit sigEStop(); }
void PlantController::requestResetEStop() { emit sigResetEStop(); }
void PlantController::requestTriggerFault(const QString &message) { emit sigInjectFault(message); }

QStringList PlantController::getApprovedRecipeCodes() const {
    QStringList list;
    for (const auto &r : m_recipeRepo.getAllApproved()) list.append(r.code);
    return list;
}

QVariantMap PlantController::calculateBatchPreview(const QString &recipeCode, double volumeM3) {
    QVariantMap map;
    auto recipeOpt = m_recipeRepo.findByCode(recipeCode);
    if (!recipeOpt.has_value()) {
        map["valid"] = false;
        map["error"] = "Recipe not found.";
        return map;
    }

    PreviewResult prev = m_validator.validatePreview(recipeOpt.value(), volumeM3);
    map["valid"] = prev.isValid;
    map["error"] = prev.errorMessage;
    map["targetAggregate"] = prev.targetAggregate;
    map["targetCement"] = prev.targetCement;
    map["targetWater"] = prev.targetWater;
    map["targetAdmixture"] = prev.targetAdmixture;
    return map;
}