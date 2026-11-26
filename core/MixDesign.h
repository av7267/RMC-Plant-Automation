#pragma once
#include <QString>
#include <QMetaType>

enum class RecipeStatus {
    Draft = 0,
    Approved,
    Deprecated
};

struct MixDesign {
    int recipeId{0};
    QString code{""};
    QString name{""};
    int revision{1};
    RecipeStatus status{RecipeStatus::Draft};

    double cementPerM3{0.0};
    double aggregatePerM3{0.0};
    double waterPerM3{0.0};
    double admixturePerM3{0.0};

    bool isApproved() const { return status == RecipeStatus::Approved; }
};

Q_DECLARE_METATYPE(RecipeStatus)
Q_DECLARE_METATYPE(MixDesign)