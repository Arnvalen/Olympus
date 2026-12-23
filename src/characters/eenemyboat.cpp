#include "eenemyboat.h"

#include "etrireme.h"
#include "engine/vanilla-stats.h"
#include "fileIO/save-archive.h"
#include "textures/game-textures.h"

void eEnemyShip::setNationality(const eNationality n) {
    mNationality = n;
    VanillaStats::applyForCity(*this, getBoard());
}

void eEnemyShip::serializeFields(SaveArchive& ar) {
    eBoatBase::serializeFields(ar);
    eNationality n = mNationality;
    ar.field("nationality", n, eNationality::greek);
    if(ar.reading()) {
        const double damaged = hp(); // just read, do not repair on load
        setNationality(n);
        setHP(damaged);
    }
}

eEnemyBoat::eEnemyBoat(GameBoard& board) :
    eEnemyShip(board, &CharacterTextures::fEnemyTransport,
               eCharacterType::enemyBoat) {
    GameTextures::loadEnemyBoat();
}

eEnemyWarship::eEnemyWarship(GameBoard& board) :
    eEnemyShip(board, &CharacterTextures::fEnemyTrireme,
               eCharacterType::enemyWarship),
    eFightingCharacter(this) {
    GameTextures::loadEnemyBoat();
    setHasSecondaryTexture(true);
}

void eEnemyWarship::setNationality(const eNationality n) {
    eEnemyShip::setNationality(n);
    // only the Greeks have a trireme of their own
    setCharTexs(n == eNationality::greek ? &CharacterTextures::fEnemyTrireme :
                                           &CharacterTextures::fEnemyBoat);
}

Overlay eEnemyWarship::getSecondaryTexture(const eTileSize size) const {
    if(nationality() != eNationality::greek) return {};
    return eTrireme::sMarines(*this, size);
}
