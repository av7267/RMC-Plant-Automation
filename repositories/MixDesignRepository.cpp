#include "MixDesignRepository.h"

MixDesignRepository::MixDesignRepository() {
    MixDesign m20;
    m20.recipeId = 1;
    m20.code = "M20-STD";
    m20.name = "M20 Standard Concrete";
    m20.status = RecipeStatus::Approved;
    m20.cementPerM3 = 300.0;
    m20.aggregatePerM3 = 1250.0;
    m20.waterPerM3 = 175.0;
    m20.admixturePerM3 = 2.5;
    m_recipes.append(m20);

    MixDesign m25;
    m25.recipeId = 2;
    m25.code = "M25-PUMP";
    m25.name = "M25 Pumpable Mix";
    m25.status = RecipeStatus::Approved;
    m25.cementPerM3 = 360.0;
    m25.aggregatePerM3 = 1180.0;
    m25.waterPerM3 = 180.0;
    m25.admixturePerM3 = 3.5;
    m_recipes.append(m25);

    MixDesign m40;
    m40.recipeId = 3;
    m40.code = "M40-DRAFT";
    m40.name = "M40 High Early Strength";
    m40.status = RecipeStatus::Draft;
    m40.cementPerM3 = 420.0;
    m40.aggregatePerM3 = 1120.0;
    m40.waterPerM3 = 160.0;
    m40.admixturePerM3 = 4.2;
    m_recipes.append(m40);
}

QList<MixDesign> MixDesignRepository::getAllApproved() const {
    QList<MixDesign> list;
    for (const auto &r : m_recipes) {
        if (r.status == RecipeStatus::Approved) list.append(r);
    }
    return list;
}

std::optional<MixDesign> MixDesignRepository::findByCode(const QString &code) const {
    for (const auto &r : m_recipes) {
        if (r.code.compare(code, Qt::CaseInsensitive) == 0) return r;
    }
    return std::nullopt;
}