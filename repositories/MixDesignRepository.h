#ifndef MIXDESIGNREPOSITORY_H
#define MIXDESIGNREPOSITORY_H

#include <QList>
#include <QString>
#include <optional>
#include "../core/MixDesign.h"


// The repository should manage recipe storage and retrieval, not perform batch validation.
// Manage recipe storage and provide methods to retrieve or update recipes.

using namespace std;


class MixDesignRepository {
public:
    MixDesignRepository();

    // Query methods help Retrieve recipes without modifying the collection.
    QList<MixDesign> getAllApproved() const;
    std::optional<MixDesign> findByCode(const QString &code) const;

private:
    QList<MixDesign> m_recipes; //Stores all recipes currently held by this repository.
};





#endif // MIXDESIGNREPOSITORY_H
