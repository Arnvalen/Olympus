#include "vanilla-stats.h"

#include "characters/eamazon.h"
#include "characters/eenemyboat.h"
#include "characters/echaracterbase.h"
#include "engine/game-board.h"
#include "engine/difficulty.h"
#include "engine/model-data.h"

namespace VanillaStats {

const char* figureName(const eCharacterType type) {
    switch(type) {
    case eCharacterType::rockThrower:
    case eCharacterType::archer:
    case eCharacterType::archerPoseidon:
        return "Rabble/Archer";
    case eCharacterType::hoplite:
    case eCharacterType::hoplitePoseidon:
    case eCharacterType::watchman: // custom override: watchman uses hoplite stats
    case eCharacterType::gymnast: // custom override: gymnast uses hoplite stats
        return "Hoplite/Spearman";
    case eCharacterType::horseman:
    case eCharacterType::chariot:
    case eCharacterType::chariotPoseidon:
        return "Horseman/Chariot";
    case eCharacterType::trireme:
        return "Trireme";
    case eCharacterType::wolf:
        return "Wolf";
    case eCharacterType::boar:
        return "Boar";
    case eCharacterType::deer:
    case eCharacterType::sheep:
        return "Sheep";
    case eCharacterType::goat:
        return "Goat";
    case eCharacterType::cattle1:
    case eCharacterType::cattle2:
    case eCharacterType::cattle3:
        return "Cattle";
    case eCharacterType::hunter:
        return "Hunter";
    case eCharacterType::settler:
        return "Immigrant";
    case eCharacterType::homeless:
        return "Homeless";
    case eCharacterType::cartTransporter:
        return "Cart pusher";
    case eCharacterType::grower:
        return "Grower";
    case eCharacterType::taxCollector:
        return "Clerk";
    case eCharacterType::fireFighter:
        return "Superintendent";
    case eCharacterType::competitor:
        return "Competitor";
    case eCharacterType::philosopher:
        return "Philosopher";
    case eCharacterType::actor:
        return "Actor";
    case eCharacterType::trader:
        return "Caravan: Merchant";
    case eCharacterType::tradeBoat:
        return "Trade ship from";
    case eCharacterType::donkey:
        return "Caravan: Donkey";
    case eCharacterType::disgruntled:
        return "Disgruntled citizen";
    case eCharacterType::fishingBoat:
        return "Fishing boat";
    case eCharacterType::peddler:
        return "Peddler";
    case eCharacterType::shepherd:
        return "Shepherd";
    case eCharacterType::goatherd:
        return "Goat Herder";
    case eCharacterType::healer:
        return "Healer";
    case eCharacterType::eliteCitizen:
        return "Nobleman";
    case eCharacterType::horse:
        return "Horse/Jockey";
    case eCharacterType::urchinGatherer:
        return "Urchin Collector";
    case eCharacterType::lumberjack:
        return "Wood Cutter";
    case eCharacterType::artisan:
        return "Artisan";
    case eCharacterType::waterDistributor:
        return "Water Bearer";
    case eCharacterType::sick:
        return "Plagued Walker";
    case eCharacterType::silverMiner:
    case eCharacterType::marbleMiner:
    case eCharacterType::bronzeMiner:
    case eCharacterType::orichalcMiner:
        return "Miner";
    case eCharacterType::scholar:
        return "Scholar";
    case eCharacterType::astronomer:
        return "Astronomer";
    case eCharacterType::inventor:
        return "Inventor";
    case eCharacterType::curator:
        return "Curator";
    case eCharacterType::butcher:
        return "Rancher";
    case eCharacterType::priest:
        return "Priest";
        return "Hoplite/Spearman";
    case eCharacterType::aphrodite:
    case eCharacterType::apollo:
    case eCharacterType::ares:
    case eCharacterType::artemis:
    case eCharacterType::athena:
    case eCharacterType::atlas:
    case eCharacterType::demeter:
    case eCharacterType::dionysus:
    case eCharacterType::hades:
    case eCharacterType::hephaestus:
    case eCharacterType::hera:
    case eCharacterType::hermes:
    case eCharacterType::poseidon:
    case eCharacterType::zeus:
        return "God";
    case eCharacterType::calydonianBoar:
    case eCharacterType::cerberus:
    case eCharacterType::chimera:
    case eCharacterType::cyclops:
    case eCharacterType::dragon:
    case eCharacterType::echidna:
    case eCharacterType::harpies:
    case eCharacterType::hector:
    case eCharacterType::hydra:
    case eCharacterType::kraken:
    case eCharacterType::maenads:
    case eCharacterType::medusa:
    case eCharacterType::minotaur:
    case eCharacterType::scylla:
    case eCharacterType::sphinx:
    case eCharacterType::talos:
    case eCharacterType::satyr:
        return "Monster";
    case eCharacterType::achilles:
    case eCharacterType::atalanta:
    case eCharacterType::bellerophon:
    case eCharacterType::hercules:
    case eCharacterType::jason:
    case eCharacterType::odysseus:
    case eCharacterType::perseus:
    case eCharacterType::theseus:
        return "Hero";
    default:
        return nullptr;
    }
}

// Row of the "ALL ENEMIES" table in Figure_model_*.txt. Without a row a soldier
// keeps the placeholder numbers of its class (attack 0.5): weaker than any
// armor, so its blows do nothing at all.
// Six rows per nation: infantry, archers, cavalry, warship, transport, blank.
int nationShipRow(const eNationality n) {
    switch(n) {
    case eNationality::trojan: return 9;
    case eNationality::persian: return 15;
    case eNationality::centaur: return 21;
    case eNationality::amazon: return 27;
    case eNationality::egyptian: return 33;
    case eNationality::mayan: return 39;
    case eNationality::phoenician: return 45;
    case eNationality::oceanid: return 51;
    case eNationality::atlantean: return 57;
    default: return 3; // Greek
    }
}

int enemyFigureId(const eCharacterBase& c) {
    switch(c.type()) {
    case eCharacterType::trojanHoplite:
        return 6;
    case eCharacterType::trojanSpearthrower:
        return 7;
    case eCharacterType::trojanHorseman:
        return 8;
    case eCharacterType::persianHoplite:
        return 12;
    case eCharacterType::persianArcher:
        return 13;
    case eCharacterType::persianHorseman:
        return 14;
    case eCharacterType::centaurHorseman: // "Centaur Swordsman"
        return 18;
    case eCharacterType::centaurArcher:
        return 19;
    case eCharacterType::amazon: {
        const auto a = dynamic_cast<const eAmazon*>(&c);
        return a && a->isArcher() ? 25 : 24;
    }
    case eCharacterType::egyptianHoplite:
        return 30;
    case eCharacterType::egyptianArcher:
        return 31;
    case eCharacterType::egyptianChariot:
        return 32;
    case eCharacterType::mayanHoplite:
        return 36;
    case eCharacterType::mayanArcher:
        return 37;
    case eCharacterType::phoenicianArcher:
        return 43;
    case eCharacterType::phoenicianHorseman:
        return 44;
    case eCharacterType::oceanidHoplite:
        return 48;
    case eCharacterType::oceanidSpearthrower:
        return 49;
    case eCharacterType::atlanteanHoplite:
        return 54;
    case eCharacterType::atlanteanArcher:
        return 55;
    case eCharacterType::atlanteanChariot:
        return 56;
    case eCharacterType::aresWarrior:
        return 60;
    case eCharacterType::rockThrower:
    case eCharacterType::greekRockThrower:
        return 1;
    case eCharacterType::hoplite:
    case eCharacterType::hoplitePoseidon:
    case eCharacterType::greekHoplite:
        return 0;
    case eCharacterType::horseman:
    case eCharacterType::greekHorseman:
        return 2;
    case eCharacterType::enemyWarship:
    case eCharacterType::enemyBoat: {
        const auto s = dynamic_cast<const eEnemyShip*>(&c);
        const int row = nationShipRow(s ? s->nationality() : eNationality::greek);
        return c.type() == eCharacterType::enemyWarship ? row : row + 1;
    }
    case eCharacterType::trireme:
        return 3;
    default:
        return -1;
    }
}

void apply(eCharacterBase& c, const Difficulty d, const bool isPlayer) {
    const char* name = figureName(c.type());
    const int enemyId = enemyFigureId(c);
    if(!name && enemyId < 0) return;
    const auto& md = ModelData::instance();
    if(!md.loaded()) return;

    const FigureStats* primary = nullptr;
    const FigureStats* fallback = nullptr;
    if(isPlayer && name) {
        primary = md.figure(d, name);
        if(enemyId >= 0) fallback = md.enemyFigure(d, enemyId);
    } else if(enemyId >= 0) {
        primary = md.enemyFigure(d, enemyId);
    } else {
        primary = md.figure(d, name);
    }
    if(!primary) primary = fallback;
    if(!primary) return;

    const auto pick = [&](int pv, int fv) {
        return pv > 0 ? pv : (fallback ? fv : pv);
    };
    c.setHP(primary->hp);
    c.setAttack(primary->att);
    c.setArmor(primary->arm);
    c.setArmorVsMissiles(primary->avsm);
    c.setMissileAttack(primary->ma);
    c.setAttackFreq(pick(primary->frq, fallback ? fallback->frq : 0));
    c.setMissileFreq(pick(primary->mrf, fallback ? fallback->mrf : 0));
    const int spd = pick(primary->spd, fallback ? fallback->spd : 0);
    if(spd > 0) c.setSpeed(spd * 9.067);
    const int mr = pick(primary->mr, fallback ? fallback->mr : 0);
    if(mr > 0) c.setRange(mr);
}

void applyForCity(eCharacterBase& c, GameBoard& board) {
    const auto cid = c.cityId();
    const auto pid = board.cityIdToPlayerId(cid);
    const auto d = board.difficulty(pid);
    const bool isPlayer = pid == board.personPlayer();
    apply(c, d, isPlayer);
}

}
