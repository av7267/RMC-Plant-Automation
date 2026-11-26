#include "PlantSimulatorWorker.h"
#include <algorithm>

PlantSimulatorWorker::PlantSimulatorWorker(QObject *parent)
    : IPlantInterface(parent) {}

PlantSimulatorWorker::~PlantSimulatorWorker() = default;

void PlantSimulatorWorker::initialise() {
    m_simTimer = new QTimer(this);
    connect(m_simTimer, &QTimer::timeout, this, &PlantSimulatorWorker::simulationStep);
    m_simTimer->start(100);
}

void PlantSimulatorWorker::stopAllActuators() {
    m_telemetry.aggregateConveyor = EquipmentState::Stopped;
    m_telemetry.cementScrew       = EquipmentState::Stopped;
    m_telemetry.waterPump         = EquipmentState::Stopped;
    m_telemetry.admixturePump     = EquipmentState::Stopped;
    m_telemetry.mainMixer         = EquipmentState::Stopped;
}

void PlantSimulatorWorker::loadBatch(const BatchJob &job) {
    if (m_telemetry.healthState != PlantHealthState::Normal) {
        emit batchRejected("Cannot load batch: Plant health is not normal.");
        return;
    }
    if (m_telemetry.runState != PlantRunState::Idle && m_telemetry.runState != PlantRunState::Completed) {
        emit batchRejected("Cannot load batch: Plant is busy or not ready.");
        return;
    }

    m_currentJob = job;
    m_currentJob.state = BatchState::Queued;
    m_hasActiveJob = true;
    m_telemetry.runState = PlantRunState::BatchLoaded;

    // Tare scales
    m_telemetry.aggregateWeight = 0.0;
    m_telemetry.cementWeight    = 0.0;
    m_telemetry.waterWeight     = 0.0;
    m_telemetry.admixtureWeight = 0.0;
    m_telemetry.batchProgress   = 0.0;
    stopAllActuators();

    emit batchLoaded(job.batchId);
}

void PlantSimulatorWorker::startBatch() {
    if (!m_hasActiveJob || m_telemetry.runState != PlantRunState::BatchLoaded) {
        emit plantErrorOccurred("Cannot start: No batch is staged.");
        return;
    }
    if (m_telemetry.healthState != PlantHealthState::Normal) return;

    m_telemetry.runState = PlantRunState::Weighing;
    m_currentJob.state = BatchState::InProduction;

    // Feeder conveyors run; Mixer remains stopped during initial weighing
    m_telemetry.aggregateConveyor = EquipmentState::Running;
    m_telemetry.cementScrew       = EquipmentState::Running;
    m_telemetry.waterPump         = EquipmentState::Running;
    m_telemetry.admixturePump     = EquipmentState::Running;
    m_telemetry.mainMixer         = EquipmentState::Stopped;

    emit batchStarted(m_currentJob.batchId);
}

void PlantSimulatorWorker::pauseBatch() {
    if (m_telemetry.runState == PlantRunState::Weighing || m_telemetry.runState == PlantRunState::Mixing) {
        m_prePausedState = m_telemetry.runState;
        m_telemetry.runState = PlantRunState::Paused;
        stopAllActuators();
    }
}

void PlantSimulatorWorker::resumeBatch() {
    if (m_telemetry.healthState != PlantHealthState::Normal) {
        emit plantErrorOccurred("Cannot resume: Clear faults or E-Stop first.");
        return;
    }

    if (m_telemetry.runState == PlantRunState::Paused || m_telemetry.runState == PlantRunState::Interrupted) {
        m_telemetry.runState = m_prePausedState;
        m_currentJob.state = BatchState::InProduction;

        if (m_telemetry.runState == PlantRunState::Mixing) {
            m_telemetry.mainMixer = EquipmentState::Running;
        }
    }
}

void PlantSimulatorWorker::cancelBatch() {
    m_hasActiveJob = false;
    m_currentJob.state = BatchState::Cancelled;
    m_telemetry.runState = PlantRunState::Idle;
    m_telemetry.batchProgress = 0.0;
    stopAllActuators();
}

void PlantSimulatorWorker::triggerEmergencyStop() {
    m_telemetry.healthState = PlantHealthState::EmergencyStop;
    m_telemetry.activeAlarmText = "EMERGENCY STOP ENGAGED";
    stopAllActuators();
    m_telemetry.mainMixer = EquipmentState::Faulted;

    if (m_hasActiveJob) {
        m_prePausedState = m_telemetry.runState;
        m_telemetry.runState = PlantRunState::Interrupted;
        m_currentJob.state = BatchState::Exception;
    } else {
        m_telemetry.runState = PlantRunState::Idle;
    }
}

void PlantSimulatorWorker::resetEmergencyStop() {
    if (m_telemetry.healthState == PlantHealthState::EmergencyStop) {
        m_telemetry.healthState = PlantHealthState::Normal;
        m_telemetry.activeAlarmText = "";
        m_telemetry.mainMixer = EquipmentState::Stopped;
    }
}

void PlantSimulatorWorker::injectSimulatedFault(const QString &faultMessage) {
    m_telemetry.activeAlarmText = faultMessage;
    m_telemetry.healthState = PlantHealthState::Faulted;
    stopAllActuators();

    if (m_hasActiveJob) {
        m_prePausedState = m_telemetry.runState;
        m_telemetry.runState = PlantRunState::Interrupted;
        m_currentJob.state = BatchState::Exception;
    }
    emit plantErrorOccurred(faultMessage);
}

void PlantSimulatorWorker::clearFault() {
    if (m_telemetry.healthState == PlantHealthState::Faulted) {
        m_telemetry.healthState = PlantHealthState::Normal;
        m_telemetry.activeAlarmText = "";
    }
}

void PlantSimulatorWorker::simulationStep() {
    if (m_telemetry.healthState != PlantHealthState::Normal ||
        m_telemetry.runState == PlantRunState::Paused ||
        m_telemetry.runState == PlantRunState::Interrupted ||
        m_telemetry.runState == PlantRunState::BatchLoaded ||
        m_telemetry.runState == PlantRunState::Idle)
    {
        m_telemetry.timestampMs = QDateTime::currentMSecsSinceEpoch();
        emit telemetryUpdated(m_telemetry);
        return;
    }

    if (m_telemetry.runState == PlantRunState::Weighing) {
        bool aggDone = false, cemDone = false, watDone = false, admDone = false;

        // Aggregate
        if (m_telemetry.aggregateWeight < m_currentJob.targetAggregateWeight) {
            m_telemetry.aggregateWeight = std::min(m_telemetry.aggregateWeight + 25.0, m_currentJob.targetAggregateWeight);
            m_telemetry.aggregateConveyor = EquipmentState::Running;
        } else {
            m_telemetry.aggregateConveyor = EquipmentState::Stopped;
            aggDone = true;
        }

        // Cement
        if (m_telemetry.cementWeight < m_currentJob.targetCementWeight) {
            m_telemetry.cementWeight = std::min(m_telemetry.cementWeight + 8.0, m_currentJob.targetCementWeight);
            m_telemetry.cementScrew = EquipmentState::Running;
        } else {
            m_telemetry.cementScrew = EquipmentState::Stopped;
            cemDone = true;
        }

        // Water
        if (m_telemetry.waterWeight < m_currentJob.targetWaterWeight) {
            m_telemetry.waterWeight = std::min(m_telemetry.waterWeight + 6.0, m_currentJob.targetWaterWeight);
            m_telemetry.waterPump = EquipmentState::Running;
        } else {
            m_telemetry.waterPump = EquipmentState::Stopped;
            watDone = true;
        }

        // Admixture
        if (m_telemetry.admixtureWeight < m_currentJob.targetAdmixtureWeight) {
            m_telemetry.admixtureWeight = std::min(m_telemetry.admixtureWeight + 0.3, m_currentJob.targetAdmixtureWeight);
            m_telemetry.admixturePump = EquipmentState::Running;
        } else {
            m_telemetry.admixturePump = EquipmentState::Stopped;
            admDone = true;
        }

        double totalTarget = m_currentJob.targetAggregateWeight + m_currentJob.targetCementWeight +
                             m_currentJob.targetWaterWeight + m_currentJob.targetAdmixtureWeight;
        double currentTot  = m_telemetry.aggregateWeight + m_telemetry.cementWeight +
                            m_telemetry.waterWeight + m_telemetry.admixtureWeight;

        if (totalTarget > 0.0) {
            m_telemetry.batchProgress = (currentTot / totalTarget) * 75.0;
        }

        if (aggDone && cemDone && watDone && admDone) {
            m_telemetry.runState = PlantRunState::Mixing;
            m_telemetry.mainMixer = EquipmentState::Running;
            m_mixingTicksRemaining = 30; // 3 seconds
        }
    }
    else if (m_telemetry.runState == PlantRunState::Mixing) {
        m_telemetry.mainMixer = EquipmentState::Running;
        m_mixingTicksRemaining--;
        m_telemetry.batchProgress = 75.0 + ((30 - m_mixingTicksRemaining) / 30.0) * 25.0;

        if (m_mixingTicksRemaining <= 0) {
            m_telemetry.runState = PlantRunState::Completed;
            stopAllActuators();
            m_telemetry.batchProgress = 100.0;
            m_hasActiveJob = false;
            m_currentJob.state = BatchState::Completed;
            emit batchCompleted(m_currentJob.batchId);
        }
    }

    m_telemetry.timestampMs = QDateTime::currentMSecsSinceEpoch();
    emit telemetryUpdated(m_telemetry);
}