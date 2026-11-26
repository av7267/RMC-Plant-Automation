#include "BatchValidator.h"
#include <QUuid>
#include <cmath>

PreviewResult BatchValidator::validatePreview(const MixDesign &recipe, double volumeM3) const {
    PreviewResult res;

    if (recipe.status != RecipeStatus::Approved) {
        res.isValid = false;
        res.errorMessage = QString("Recipe '%1' is not approved.").arg(recipe.code);
        return res;
    }

    if (std::isnan(volumeM3) || !std::isfinite(volumeM3) ||
        volumeM3 < MIN_BATCH_VOLUME_M3 || volumeM3 > MAX_BATCH_VOLUME_M3) {
        res.isValid = false;
        res.errorMessage = QString("Volume must be between %1 and %2 m³.")
                               .arg(MIN_BATCH_VOLUME_M3, 0, 'f', 1)
                               .arg(MAX_BATCH_VOLUME_M3, 0, 'f', 1);
        return res;
    }

    if (!std::isfinite(recipe.aggregatePerM3) || recipe.aggregatePerM3 < 0.0 ||
        !std::isfinite(recipe.cementPerM3)    || recipe.cementPerM3 < 0.0 ||
        !std::isfinite(recipe.waterPerM3)     || recipe.waterPerM3 < 0.0 ||
        !std::isfinite(recipe.admixturePerM3) || recipe.admixturePerM3 < 0.0) {
        res.isValid = false;
        res.errorMessage = "Recipe contains invalid or negative ingredient quantities.";
        return res;
    }

    res.isValid = true;
    res.targetAggregate = std::round(recipe.aggregatePerM3 * volumeM3 * 10.0) / 10.0;
    res.targetCement    = std::round(recipe.cementPerM3 * volumeM3 * 10.0) / 10.0;
    res.targetWater     = std::round(recipe.waterPerM3 * volumeM3 * 10.0) / 10.0;
    res.targetAdmixture = std::round(recipe.admixturePerM3 * volumeM3 * 10.0) / 10.0;
    return res;
}

ValidationResult BatchValidator::validateAndCreateJob(
    const MixDesign &recipe,
    double requestedVolumeM3,
    const PlantTelemetry &currentTelemetry) const
{
    ValidationResult result;

    if (currentTelemetry.healthState != PlantHealthState::Normal) {
        result.isValid = false;
        result.errorMessage = "Cannot batch: Plant is not in Normal health (Fault or E-Stop active).";
        return result;
    }

    bool isReady = (currentTelemetry.runState == PlantRunState::Idle ||
                    currentTelemetry.runState == PlantRunState::Completed);
    if (!isReady) {
        result.isValid = false;
        result.errorMessage = "Cannot batch: Plant is currently busy executing another batch.";
        return result;
    }

    PreviewResult prev = validatePreview(recipe, requestedVolumeM3);
    if (!prev.isValid) {
        result.isValid = false;
        result.errorMessage = prev.errorMessage;
        return result;
    }

    result.isValid = true;
    BatchJob job;
    job.batchId = "BATCH-" + QUuid::createUuid().toString(QUuid::WithoutBraces).left(8).toUpper();
    job.recipeSnapshot = recipe;
    job.requestedVolume = requestedVolumeM3;
    job.state = BatchState::Validated;
    job.targetAggregateWeight = prev.targetAggregate;
    job.targetCementWeight = prev.targetCement;
    job.targetWaterWeight = prev.targetWater;
    job.targetAdmixtureWeight = prev.targetAdmixture;

    result.preparedJob = job;
    return result;
}