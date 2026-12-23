#include "combat-timing.h"

#include "characters/echaracter.h"

namespace {
int sMeleeAnimationMs(const eCharacterType type) {
    switch(type) {
    case eCharacterType::rockThrower:
    case eCharacterType::greekRockThrower:
    case eCharacterType::hoplite:
    case eCharacterType::hoplitePoseidon:
    case eCharacterType::greekHoplite:
    case eCharacterType::watchman:
        return 160;
    case eCharacterType::horseman:
    case eCharacterType::greekHorseman:
    case eCharacterType::chariot:
    case eCharacterType::chariotPoseidon:
        return 240;
    case eCharacterType::trireme:
    case eCharacterType::enemyWarship:
        return 240;
    case eCharacterType::hydra:
        return 460;
    case eCharacterType::cerberus:
        return 260;
    case eCharacterType::cyclops:
        return 340;
    case eCharacterType::dragon:
        return 360;
    case eCharacterType::hector:
        return 320;
    case eCharacterType::kraken:
        return 720;
    case eCharacterType::maenads:
        return 420;
    case eCharacterType::minotaur:
        return 400;
    case eCharacterType::scylla:
        return 600;
    case eCharacterType::sphinx:
        return 520;
    case eCharacterType::talos:
        return 300;
    case eCharacterType::satyr:
        return 320;
    default:
        return 200;
    }
}
}

int CombatTiming::meleeCycleMs(const eCharacter& c) {
    // Not from the figure table: its column "j - Frequency" is the share of each
    // troop type in an army (60+20+20 for Greeks, 50+20+30 for Trojans, 100 for
    // Ares' warriors), and is 0 for the player's own soldiers.
    return sMeleeAnimationMs(c.type());
}

int CombatTiming::meleeAnimationMs(const eCharacter& c) {
    return sMeleeAnimationMs(c.type());
}
