#ifndef EENEMYBOAT_H
#define EENEMYBOAT_H

#include "eboatbase.h"
#include "efightingcharacter.h"

#include "engine/world-city.h"

class SaveArchive;

// A ship of a foreign fleet; its nation decides its row in the figure table.
class eEnemyShip : public eBoatBase {
public:
    using eBoatBase::eBoatBase;

    eNationality nationality() const { return mNationality; }
    virtual void setNationality(const eNationality n);
protected:
    void serializeFields(SaveArchive& ar) override;
private:
    eNationality mNationality = eNationality::greek;
};

// Unarmed transport carrying the troops.
class eEnemyBoat : public eEnemyShip {
public:
    eEnemyBoat(GameBoard& board);
};

class eEnemyWarship : public eEnemyShip,
                      public eFightingCharacter {
public:
    eEnemyWarship(GameBoard& board);

    void setNationality(const eNationality n) override;
    Overlay getSecondaryTexture(const eTileSize size) const override;
};

#endif // EENEMYBOAT_H
