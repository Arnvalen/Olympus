#include "difficulty.h"

#include <algorithm>

#include "characters/echaracterbase.h"
#include "model-data.h"

std::string DifficultyHelpers::name(const Difficulty diff)
{
    switch (diff)
    {
    case Difficulty::beginner:
        return "débutant";
    case Difficulty::mortal:
        return "mortal";
    case Difficulty::hero:
        return "héros";
    case Difficulty::titan:
        return "titan";
    case Difficulty::olympian:
        return "olympien";
    }
}

// Row of the original Zeus_Model_*.txt that describes a building.
// The values hard-coded below are only a fallback when the file is missing.
static const char* modelName(const eBuildingType type)
{
    switch (type)
    {
    case eBuildingType::armory: return "BUILD_ARMORY";
    case eBuildingType::armsVendor: return "BUILD_FOOD_VENDOR";
    case eBuildingType::artisansGuild: return "BUILD_ARTISANS_GUILD";
    case eBuildingType::avenue: return "BUILD_AVENUE";
    case eBuildingType::baths: return "BUILD_BATHS";
    case eBuildingType::bench: return "BUILD_BENCH";
    case eBuildingType::bibliotheke: return "BUILD_BIBLIOTHEKE";
    case eBuildingType::birdBath: return "BUILD_BIRD_BATH";
    case eBuildingType::blackMarbleWorkshop: return "BUILD_BLACK_MARBLE_SHOP";
    case eBuildingType::bridge: return "BUILD_LARGE_BRIDGE";
    case eBuildingType::cardingShed: return "BUILD_SHEEP_FARM";
    case eBuildingType::carrotsFarm: return "BUILD_CARROT_FARM";
    case eBuildingType::cattle: return "BUILD_CATTLE";
    case eBuildingType::chariotFactory: return "BUILD_CHARIOT_WORKSHOP";
    case eBuildingType::chariotVendor: return "BUILD_CHARIOT_VENDOR";
    case eBuildingType::college: return "BUILD_COLLEGE";
    case eBuildingType::commonAgora: return "BUILD_AGORA_SMALL";
    case eBuildingType::commonHouse: return "BUILD_HOUSE1_HUT";
    case eBuildingType::corinthianColumn: return "BUILD_CORINTHIAN_COLUMN";
    case eBuildingType::corral: return "BUILD_CORRAL_SLAUGHTER";
    case eBuildingType::crosswalk: return "BUILD_CROSSWALK";
    case eBuildingType::dairy: return "BUILD_GOAT_FARM";
    case eBuildingType::dolphinSculpture: return "BUILD_DOLPHIN_SCULPTURE";
    case eBuildingType::doricColumn: return "BUILD_DORIC_COLUMN";
    case eBuildingType::dramaSchool: return "BUILD_DRAMA_SCHOOL";
    case eBuildingType::eliteHousing: return "BUILD_ELITE_VACANT";
    case eBuildingType::erase: return "BUILD_DIG";
    case eBuildingType::fishPond: return "BUILD_FISH_POND";
    case eBuildingType::fishery: return "BUILD_FISHING_WHARF";
    case eBuildingType::fleeceVendor: return "BUILD_FOOD_VENDOR";
    case eBuildingType::flowerGarden: return "BUILD_FLOWER_GARDEN";
    case eBuildingType::foodVendor: return "BUILD_FOOD_VENDOR";
    case eBuildingType::foundry: return "BUILD_FOUNDRY";
    case eBuildingType::fountain: return "BUILD_FOUNTAIN";
    case eBuildingType::gatehouse: return "BUILD_GATEHOUSE";
    case eBuildingType::gazebo: return "BUILD_GAZEBO";
    case eBuildingType::goat: return "BUILD_GOAT";
    case eBuildingType::granary: return "BUILD_GRANARY";
    case eBuildingType::grandAgora: return "BUILD_AGORA_LARGE";
    case eBuildingType::growersLodge: return "BUILD_GROWERS_LODGE";
    case eBuildingType::gymnasium: return "BUILD_GYMNASIUM";
    case eBuildingType::hedgeMaze: return "BUILD_HEDGE_MAZE";
    case eBuildingType::hippodromePiece: return "BUILD_RACE_TRACK";
    case eBuildingType::horseRanch: return "BUILD_HORSE_RANCH";
    case eBuildingType::horseTrainer: return "BUILD_HORSE_TRAINER";
    case eBuildingType::hospital: return "BUILD_INFIRMARY";
    case eBuildingType::huntingLodge: return "BUILD_HUNTING_LODGE";
    case eBuildingType::inventorsWorkshop: return "BUILD_INVENTORS_WORKSHOP";
    case eBuildingType::ionicColumn: return "BUILD_IONIC_COLUMN";
    case eBuildingType::laboratory: return "BUILD_LABORATORY";
    case eBuildingType::maintenanceOffice: return "BUILD_SUPER_OFFICE";
    case eBuildingType::masonryShop: return "BUILD_MARBLE_QUARRY";
    case eBuildingType::mint: return "BUILD_MINT";
    case eBuildingType::museum: return "BUILD_MUSUEM";
    case eBuildingType::observatory: return "BUILD_OBSERVATORY";
    case eBuildingType::oilVendor: return "BUILD_FOOD_VENDOR";
    case eBuildingType::olivePress: return "BUILD_OIL_PRESS";
    case eBuildingType::oliveTree: return "BUILD_OLIVE_TREE";
    case eBuildingType::onionsFarm: return "BUILD_ONION_FARM";
    case eBuildingType::orangeTendersLodge: return "BUILD_FRUIT_GROWERS_LODGE";
    case eBuildingType::orangeTree: return "BUILD_FRUIT_TREE";
    case eBuildingType::orrery: return "BUILD_ORRERY";
    case eBuildingType::palace: return "BUILD_PALACE";
    case eBuildingType::park: return "BUILD_GARDENS";
    case eBuildingType::pier: return "BUILD_DOCK";
    case eBuildingType::podium: return "BUILD_PODIUM";
    case eBuildingType::refinery: return "BUILD_ORICHALC_REFINERY";
    case eBuildingType::road: return "BUILD_ROAD";
    case eBuildingType::roadblock: return "BUILD_NO_ACCESS";
    case eBuildingType::sculptureStudio: return "BUILD_SCULPTURE_STUDIO";
    case eBuildingType::sheep: return "BUILD_SHEEP";
    case eBuildingType::shellGarden: return "BUILD_SHELL_GARDEN";
    case eBuildingType::shortObelisk: return "BUILD_SHORT_OBELISK";
    case eBuildingType::spring: return "BUILD_SPRING";
    case eBuildingType::stadium: return "BUILD_STADIUM";
    case eBuildingType::stoneCircle: return "BUILD_STONE_CIRCLE";
    case eBuildingType::sundial: return "BUILD_SUNDIAL";
    case eBuildingType::tallObelisk: return "BUILD_TALL_OBELISK";
    case eBuildingType::taxOffice: return "BUILD_TAX_OFFICE";
    case eBuildingType::templeAphrodite: return "BUILD_LARGE_SANC_APHRODITE";
    case eBuildingType::templeApollo: return "BUILD_LARGE_SANC_APOLLO";
    case eBuildingType::templeAres: return "BUILD_LARGE_SANC_ARES";
    case eBuildingType::templeArtemis: return "BUILD_LARGE_SANC_ARTEMIS";
    case eBuildingType::templeAthena: return "BUILD_LARGE_SANC_ATHENA";
    case eBuildingType::templeAtlas: return "BUILD_LARGE_SANC_ATLAS";
    case eBuildingType::templeDemeter: return "BUILD_LARGE_SANC_DEMETER";
    case eBuildingType::templeDionysus: return "BUILD_LARGE_SANC_DIONYSUS";
    case eBuildingType::templeHades: return "BUILD_LARGE_SANC_HADES";
    case eBuildingType::templeHephaestus: return "BUILD_LARGE_SANC_HEPHAISTOS";
    case eBuildingType::templeHera: return "BUILD_LARGE_SANC_HERA";
    case eBuildingType::templeHermes: return "BUILD_LARGE_SANC_HERMES";
    case eBuildingType::templePoseidon: return "BUILD_LARGE_SANC_POSEIDON";
    case eBuildingType::templeZeus: return "BUILD_LARGE_SANC_ZEUS";
    case eBuildingType::theater: return "BUILD_THEATRE";
    case eBuildingType::timberMill: return "BUILD_TIMBER_MILL";
    case eBuildingType::topiary: return "BUILD_TOPIARY";
    case eBuildingType::tower: return "BUILD_TOWER";
    case eBuildingType::tradePost: return "BUILD_TRADING_POST";
    case eBuildingType::triremeWharf: return "BUILD_WARSHIP_WHARF";
    case eBuildingType::university: return "BUILD_UNIVERSITY";
    case eBuildingType::urchinQuay: return "BUILD_URCHIN_COLLECTOR";
    case eBuildingType::vine: return "BUILD_GRAPEVINE";
    case eBuildingType::wall: return "BUILD_WALL";
    case eBuildingType::warehouse: return "BUILD_STOREHOUSE";
    case eBuildingType::watchPost: return "BUILD_GUARDPOST";
    case eBuildingType::waterPark: return "BUILD_WATER_PARK";
    case eBuildingType::wheatFarm: return "BUILD_WHEAT_FARM";
    case eBuildingType::wineVendor: return "BUILD_FOOD_VENDOR";
    case eBuildingType::winery: return "BUILD_WINERY";
    default: return nullptr;
    }
}

static const BuildingModelStats* buildingModel(const Difficulty diff,
                                               const eBuildingType type)
{
    const auto name = modelName(type);
    if (!name)
        return nullptr;
    return ModelData::instance().building(diff, name);
}

int costBase(const eBuildingType type)
{
    switch (type)
    {
    case eBuildingType::none:
        return 0;
    case eBuildingType::erase:
        return 1;
    case eBuildingType::road:
    case eBuildingType::roadblock:
        return 2;
    case eBuildingType::bridge:
        return 5;
    case eBuildingType::commonHouse:
        return 10;
    case eBuildingType::eliteHousing:
        return 100;

    case eBuildingType::vine:
    case eBuildingType::oliveTree:
    case eBuildingType::orangeTree:
        return 3;

    case eBuildingType::goat:
    case eBuildingType::sheep:
        return 4;
    case eBuildingType::cattle:
        return 8;

    case eBuildingType::carrotsFarm:
    case eBuildingType::onionsFarm:
    case eBuildingType::wheatFarm:
        return 20;
    case eBuildingType::cardingShed:
        return 16;
    case eBuildingType::dairy:
        return 16;
    case eBuildingType::fishery:
        return 30;
    case eBuildingType::growersLodge:
        return 25;
    case eBuildingType::orangeTendersLodge:
        return 20;
    case eBuildingType::huntingLodge:
        return 20;
    case eBuildingType::corral:
        return 75;
    case eBuildingType::urchinQuay:
        return 30;

    case eBuildingType::foundry:
        return 60;
    case eBuildingType::masonryShop:
        return 75;
    case eBuildingType::refinery:
        return 65;
    case eBuildingType::blackMarbleWorkshop:
        return 75;
    case eBuildingType::mint:
        return 100;
    case eBuildingType::olivePress:
        return 45;
    case eBuildingType::sculptureStudio:
        return 100;
    case eBuildingType::timberMill:
        return 35;
    case eBuildingType::winery:
        return 45;

    case eBuildingType::wall:
        return 2;
    case eBuildingType::gatehouse:
        return 20;
    case eBuildingType::tower:
        return 50;

    case eBuildingType::granary:
        return 50;
    case eBuildingType::warehouse:
        return 25;

    case eBuildingType::tradePost:
        return 100;
    case eBuildingType::pier:
        return 100;

    case eBuildingType::commonAgora:
        return 25;
    case eBuildingType::grandAgora:
        return 50;
    case eBuildingType::foodVendor:
    case eBuildingType::fleeceVendor:
    case eBuildingType::oilVendor:
    case eBuildingType::wineVendor:
    case eBuildingType::armsVendor:
    case eBuildingType::horseTrainer:
    case eBuildingType::chariotVendor:
        return 10;

    case eBuildingType::fountain:
        return 16;
    case eBuildingType::hospital:
        return 35;
    case eBuildingType::maintenanceOffice:
        return 10;
    case eBuildingType::watchPost:
        return 20;

    case eBuildingType::palace:
        return 125;
    case eBuildingType::taxOffice:
        return 25;

    case eBuildingType::college:
        return 30;
    case eBuildingType::dramaSchool:
        return 16;
    case eBuildingType::gymnasium:
        return 30;
    case eBuildingType::stadium:
        return 200;
    case eBuildingType::podium:
        return 15;
    case eBuildingType::theater:
        return 60;

    case eBuildingType::bibliotheke:
        return 18;
    case eBuildingType::observatory:
        return 75;
    case eBuildingType::university:
        return 30;
    case eBuildingType::laboratory:
        return 65;
    case eBuildingType::inventorsWorkshop:
        return 40;
    case eBuildingType::museum:
        return 225;

    case eBuildingType::artisansGuild:
        return 35;

    case eBuildingType::armory:
        return 40;
    case eBuildingType::triremeWharf:
        return 75;
    case eBuildingType::horseRanch:
        return 100;

    case eBuildingType::park:
        return 6;
    case eBuildingType::doricColumn:
    case eBuildingType::ionicColumn:
    case eBuildingType::corinthianColumn:
        return 8;
    case eBuildingType::avenue:
        return 10;

    case eBuildingType::bench:
        return 6;
    case eBuildingType::flowerGarden:
        return 20;
    case eBuildingType::gazebo:
        return 24;
    case eBuildingType::hedgeMaze:
        return 40;
    case eBuildingType::fishPond:
        return 60;

    case eBuildingType::waterPark:
        return 16;

    case eBuildingType::birdBath:
        return 6;
    case eBuildingType::shortObelisk:
        return 10;
    case eBuildingType::tallObelisk:
        return 12;
    case eBuildingType::shellGarden:
        return 20;
    case eBuildingType::sundial:
        return 20;
    case eBuildingType::dolphinSculpture:
        return 40;
    case eBuildingType::orrery:
        return 40;
    case eBuildingType::spring:
        return 40;
    case eBuildingType::topiary:
        return 38;
    case eBuildingType::baths:
        return 60;
    case eBuildingType::stoneCircle:
        return 60;

    case eBuildingType::modestPyramid:
        return 0;
    case eBuildingType::pyramid:
        return 0;
    case eBuildingType::greatPyramid:
        return 0;
    case eBuildingType::majesticPyramid:
        return 0;

    case eBuildingType::smallMonumentToTheSky:
        return 0;
    case eBuildingType::monumentToTheSky:
        return 0;
    case eBuildingType::grandMonumentToTheSky:
        return 0;

    case eBuildingType::minorShrineAphrodite:
    case eBuildingType::minorShrineApollo:
    case eBuildingType::minorShrineAres:
    case eBuildingType::minorShrineArtemis:
    case eBuildingType::minorShrineAthena:
    case eBuildingType::minorShrineAtlas:
    case eBuildingType::minorShrineDemeter:
    case eBuildingType::minorShrineDionysus:
    case eBuildingType::minorShrineHades:
    case eBuildingType::minorShrineHephaestus:
    case eBuildingType::minorShrineHera:
    case eBuildingType::minorShrineHermes:
    case eBuildingType::minorShrinePoseidon:
    case eBuildingType::minorShrineZeus:
        return 0;
    case eBuildingType::shrineAphrodite:
    case eBuildingType::shrineApollo:
    case eBuildingType::shrineAres:
    case eBuildingType::shrineArtemis:
    case eBuildingType::shrineAthena:
    case eBuildingType::shrineAtlas:
    case eBuildingType::shrineDemeter:
    case eBuildingType::shrineDionysus:
    case eBuildingType::shrineHades:
    case eBuildingType::shrineHephaestus:
    case eBuildingType::shrineHera:
    case eBuildingType::shrineHermes:
    case eBuildingType::shrinePoseidon:
    case eBuildingType::shrineZeus:
        return 0;
    case eBuildingType::majorShrineAphrodite:
    case eBuildingType::majorShrineApollo:
    case eBuildingType::majorShrineAres:
    case eBuildingType::majorShrineArtemis:
    case eBuildingType::majorShrineAthena:
    case eBuildingType::majorShrineAtlas:
    case eBuildingType::majorShrineDemeter:
    case eBuildingType::majorShrineDionysus:
    case eBuildingType::majorShrineHades:
    case eBuildingType::majorShrineHephaestus:
    case eBuildingType::majorShrineHera:
    case eBuildingType::majorShrineHermes:
    case eBuildingType::majorShrinePoseidon:
    case eBuildingType::majorShrineZeus:
        return 0;

    case eBuildingType::pyramidOfThePantheon:
        return 0;
    case eBuildingType::altarOfOlympus:
        return 0;
    case eBuildingType::templeOfOlympus:
        return 0;
    case eBuildingType::observatoryKosmika:
        return 0;
    case eBuildingType::museumAtlantika:
        return 0;

    case eBuildingType::templeZeus:
        return 2920;
    case eBuildingType::templePoseidon:
        return 2480;
    case eBuildingType::templeHades:
        return 1320;
    case eBuildingType::templeHera:
        return 1760;
    case eBuildingType::templeDemeter:
        return 840;
    case eBuildingType::templeAthena:
        return 2160;
    case eBuildingType::templeArtemis:
        return 1520;
    case eBuildingType::templeApollo:
        return 920;
    case eBuildingType::templeAtlas:
        return 1760;
    case eBuildingType::templeAres:
        return 960;
    case eBuildingType::templeHephaestus:
        return 760;
    case eBuildingType::templeAphrodite:
        return 720;
    case eBuildingType::templeHermes:
        return 640;
    case eBuildingType::templeDionysus:
        return 400;

    case eBuildingType::chariotFactory:
        return 110;

    case eBuildingType::agoraSpace:
    case eBuildingType::ruins:
    case eBuildingType::placeholder:
    case eBuildingType::horseRanchEnclosure:
    case eBuildingType::commemorative:
    case eBuildingType::palaceTile:
    case eBuildingType::godMonument:
    case eBuildingType::godMonumentTile:

    case eBuildingType::temple:
    case eBuildingType::templeTile:
    case eBuildingType::templeStatue:
    case eBuildingType::templeMonument:
    case eBuildingType::templeAltar:

    case eBuildingType::achillesHall:
    case eBuildingType::atalantaHall:
    case eBuildingType::bellerophonHall:
    case eBuildingType::herculesHall:
    case eBuildingType::jasonHall:
    case eBuildingType::odysseusHall:
    case eBuildingType::perseusHall:
    case eBuildingType::theseusHall:

    case eBuildingType::pyramidPart:
    case eBuildingType::pyramidWall:
    case eBuildingType::pyramidTop:
    case eBuildingType::pyramidStatue:
    case eBuildingType::pyramidMonument:
    case eBuildingType::pyramidTile:
    case eBuildingType::pyramidAltar:
    case eBuildingType::pyramidTemple:
    case eBuildingType::pyramidObservatory:
    case eBuildingType::pyramidMuseum:
        return 0;

    case eBuildingType::hippodromePiece:
        return 30;
    case eBuildingType::crosswalk:
        return 25;
    }
}

double DifficultyHelpers::costMultiplier(const Difficulty diff)
{
    switch (diff)
    {
    case Difficulty::beginner:
        return 1.0;
    case Difficulty::mortal:
        return 1.5;
    case Difficulty::hero:
        return 2.0;
    case Difficulty::titan:
        return 2.5;
    case Difficulty::olympian:
        return 3.0;
    }
    return 1;
}

int DifficultyHelpers::buildingCost(
    const Difficulty diff,
    const eBuildingType type)
{
    if (const auto m = buildingModel(diff, type))
        return m->cost;
    const int base = costBase(type);
    const int min = static_cast<int>(eBuildingType::templeAphrodite);
    const int max = static_cast<int>(eBuildingType::templeZeus);
    const int bi = static_cast<int>(type);
    if (bi >= min && bi <= max)
        return base;
    const double mult = DifficultyHelpers::costMultiplier(diff);
    return std::round(mult * base);
}

int fireRiskBase(const eBuildingType type)
{
    switch (type)
    {
    case eBuildingType::commonHouse:
        return 8;
    case eBuildingType::eliteHousing:
        return 8;

    case eBuildingType::carrotsFarm:
    case eBuildingType::onionsFarm:
    case eBuildingType::wheatFarm:
        return 5;
    case eBuildingType::cardingShed:
        return 5;
    case eBuildingType::dairy:
        return 5;
    case eBuildingType::fishery:
        return 5;
    case eBuildingType::growersLodge:
        return 5;
    case eBuildingType::orangeTendersLodge:
        return 8;
    case eBuildingType::huntingLodge:
        return 8;
    case eBuildingType::corral:
        return 8;
    case eBuildingType::urchinQuay:
        return 5;

    case eBuildingType::sculptureStudio:
        return 1;
    case eBuildingType::timberMill:
        return 10;

    case eBuildingType::granary:
        return 8;
    case eBuildingType::warehouse:
        return 5;

    case eBuildingType::foodVendor:
    case eBuildingType::fleeceVendor:
    case eBuildingType::oilVendor:
    case eBuildingType::wineVendor:
    case eBuildingType::armsVendor:
    case eBuildingType::horseTrainer:
    case eBuildingType::chariotVendor:
        return 6;

    case eBuildingType::bibliotheke:
        return 5;
    case eBuildingType::inventorsWorkshop:
    case eBuildingType::laboratory:
        return 8;
    case eBuildingType::museum:
        return 4;

    case eBuildingType::hospital:
        return 5;
    case eBuildingType::maintenanceOffice:
        return 3;

    case eBuildingType::palace:
        return 3;
    case eBuildingType::taxOffice:
        return 5;

    case eBuildingType::artisansGuild:
        return 5;

    case eBuildingType::armory:
        return 8;
    case eBuildingType::triremeWharf:
        return 5;
    case eBuildingType::horseRanch:
        return 5;
    case eBuildingType::chariotFactory:
        return 6;

    default:
        return 0;
    }
}

double fireRiskMultiplier(const Difficulty diff)
{
    switch (diff)
    {
    case Difficulty::beginner:
        return 1.0;
    case Difficulty::mortal:
        return 1.5;
    case Difficulty::hero:
        return 1.875;
    case Difficulty::titan:
        return 2.25;
    case Difficulty::olympian:
        return 2.5;
    }
    return 1;
}

int DifficultyHelpers::fireRisk(
    const Difficulty diff,
    const eBuildingType type)
{
    // The agora is made of roads and stalls here: only the stalls can burn, so
    // they carry the fire risk that the original gives to the whole agora.
    switch (type)
    {
    case eBuildingType::commonAgora:
    case eBuildingType::grandAgora:
        return 0;
    case eBuildingType::foodVendor:
    case eBuildingType::fleeceVendor:
    case eBuildingType::oilVendor:
    case eBuildingType::wineVendor:
    case eBuildingType::armsVendor:
    case eBuildingType::horseTrainer:
    case eBuildingType::chariotVendor:
        if (const auto m = buildingModel(diff, eBuildingType::commonAgora))
            return m->fireRisk;
        break;
    default:
        if (const auto m = buildingModel(diff, type))
            return m->fireRisk;
        break;
    }
    const double mult = fireRiskMultiplier(diff);
    const int base = fireRiskBase(type);
    return std::round(mult * base);
}

int DifficultyHelpers::eliteFireRisk(const Difficulty diff, const int level)
{
    static const char* const names[] = {"BUILD_ELITE_HOUSE1_RESIDENCE",
                                        "BUILD_ELITE_HOUSE2_MANSION",
                                        "BUILD_ELITE_HOUSE3_MANOR",
                                        "BUILD_ELITE_HOUSE4_ESTATE"};
    const auto name = names[std::clamp(level, 0, 3)];
    if (const auto m = ModelData::instance().building(diff, name))
        return m->fireRisk;
    return fireRisk(diff, eBuildingType::eliteHousing);
}

int DifficultyHelpers::houseDiseaseRisk(const Difficulty diff,
                                         const int level, const bool elite)
{
    const auto r = ModelData::instance().houseReq(diff, level, elite);
    if (!r) return 0;
    return r->diseaseRisk;
}

int DifficultyHelpers::houseCrimeRisk(const Difficulty diff,
                                       const int level, const bool elite)
{
    const auto r = ModelData::instance().houseReq(diff, level, elite);
    if (!r) return 0;
    return r->crimeBase + r->crimeInc;
}

int damageRiskBase(const eBuildingType type)
{
    switch (type)
    {
    case eBuildingType::carrotsFarm:
    case eBuildingType::onionsFarm:
    case eBuildingType::wheatFarm:
        return 5;

    case eBuildingType::fishery:
        return 5;
    case eBuildingType::huntingLodge:
        return 5;
    case eBuildingType::corral:
        return 5;
    case eBuildingType::urchinQuay:
        return 5;

    case eBuildingType::foundry:
        return 10;
    case eBuildingType::masonryShop:
        return 10;
    case eBuildingType::refinery:
        return 10;
    case eBuildingType::blackMarbleWorkshop:
        return 10;
    case eBuildingType::mint:
        return 10;
    case eBuildingType::olivePress:
        return 8;
    case eBuildingType::sculptureStudio:
        return 2;
    case eBuildingType::winery:
        return 5;

    case eBuildingType::granary:
        return 8;

    case eBuildingType::fountain:
        return 8;
    case eBuildingType::hospital:
        return 5;
    case eBuildingType::watchPost:
        return 5;

    case eBuildingType::palace:
        return 5;

    case eBuildingType::college:
        return 6;
    case eBuildingType::dramaSchool:
        return 8;
    case eBuildingType::gymnasium:
        return 5;
    case eBuildingType::stadium:
        return 8;
    case eBuildingType::podium:
        return 5;
    case eBuildingType::theater:
        return 8;

    case eBuildingType::museum:
        return 8;
    case eBuildingType::university:
        return 6;
    case eBuildingType::observatory:
        return 8;

    case eBuildingType::triremeWharf:
        return 5;
    case eBuildingType::chariotFactory:
        return 6;

    default:
        return 0;
    }
}

double damageRiskMultiplier(const Difficulty diff)
{
    switch (diff)
    {
    case Difficulty::beginner:
        return 1.0;
    case Difficulty::mortal:
        return 1.25;
    case Difficulty::hero:
        return 1.5;
    case Difficulty::titan:
        return 2.0;
    case Difficulty::olympian:
        return 2.5;
    }
    return 1;
}

int DifficultyHelpers::damageRisk(
    const Difficulty diff,
    const eBuildingType type)
{
    if (const auto m = buildingModel(diff, type))
        return m->damageRisk;
    const double mult = damageRiskMultiplier(diff);
    const int base = damageRiskBase(type);
    return std::round(mult * base);
}

int DifficultyHelpers::taxMultiplier(
    const Difficulty diff,
    const eBuildingType type,
    const int level)
{
    const bool elite = (type == eBuildingType::eliteHousing);
    if(type != eBuildingType::commonHouse && !elite) return 0;
    const int lvl = elite ? std::clamp(level, 0, 3) : std::clamp(level, 0, 6);
    if(const auto r = ModelData::instance().houseReq(diff, lvl, elite)) {
        return r->taxMult;
    }
    return 0;
}

int DifficultyHelpers::taxSentiment(
    const Difficulty diff,
    const eTaxRate taxRate)
{
    const int id = static_cast<int>(taxRate);
    switch (diff)
    {
    case Difficulty::beginner:
    {
        const int vals[]{7, 5, 3, 2, 0, -1, -2};
        return vals[id];
    }
    case Difficulty::mortal:
    {
        const int vals[]{4, 3, 1, 0, 0, -2, -4};
        return vals[id];
    }
    case Difficulty::hero:
    {
        const int vals[]{3, 2, 1, 0, -1, -3, -5};
        return vals[id];
    }
    case Difficulty::titan:
    {
        const int vals[]{2, 1, 0, 0, -2, -4, -6};
        return vals[id];
    }
    case Difficulty::olympian:
    {
        const int vals[]{1, 1, 0, 0, -3, -5, -7};
        return vals[id];
    }
    }
}

double DifficultyHelpers::workerFrac(
    const Difficulty diff, const eWageRate wageRate)
{
    switch (wageRate)
    {
    case eWageRate::none:
    {
        switch (diff)
        {
        case Difficulty::beginner:
            return 0.42;
        case Difficulty::mortal:
            return 0.37;
        case Difficulty::hero:
            return 0.32;
        case Difficulty::titan:
            return 0.29;
        case Difficulty::olympian:
            return 0.27;
        }
    }
    case eWageRate::veryLow:
    {
        switch (diff)
        {
        case Difficulty::beginner:
            return 0.46;
        case Difficulty::mortal:
            return 0.41;
        case Difficulty::hero:
            return 0.36;
        case Difficulty::titan:
            return 0.33;
        case Difficulty::olympian:
            return 0.31;
        }
    }
    case eWageRate::low:
    {
        switch (diff)
        {
        case Difficulty::beginner:
            return 0.49;
        case Difficulty::mortal:
            return 0.44;
        case Difficulty::hero:
            return 0.39;
        case Difficulty::titan:
            return 0.36;
        case Difficulty::olympian:
            return 0.34;
        }
    }
    case eWageRate::normal:
    {
        switch (diff)
        {
        case Difficulty::beginner:
            return 0.52;
        case Difficulty::mortal:
            return 0.47;
        case Difficulty::hero:
            return 0.42;
        case Difficulty::titan:
            return 0.39;
        case Difficulty::olympian:
            return 0.37;
        }
    }
    case eWageRate::high:
    {
        switch (diff)
        {
        case Difficulty::beginner:
            return 0.55;
        case Difficulty::mortal:
            return 0.50;
        case Difficulty::hero:
            return 0.45;
        case Difficulty::titan:
            return 0.42;
        case Difficulty::olympian:
            return 0.4;
        }
    }
    case eWageRate::veryHigh:
    {
        switch (diff)
        {
        case Difficulty::beginner:
            return 0.57;
        case Difficulty::mortal:
            return 0.52;
        case Difficulty::hero:
            return 0.47;
        case Difficulty::titan:
            return 0.44;
        case Difficulty::olympian:
            return 0.42;
        }
    }
    }
    return 0;
}

double soliderBribeMultiplier(const Difficulty diff)
{
    switch (diff)
    {
    case Difficulty::beginner:
        return 0.25;
    case Difficulty::mortal:
        return 0.5;
    case Difficulty::hero:
        return 1;
    case Difficulty::titan:
        return 1.25;
    case Difficulty::olympian:
        return 1.5;
    }
    return 1;
}

int DifficultyHelpers::soliderBribe(const Difficulty diff,
                                     const eCharacterType type)
{
    const double mult = soliderBribeMultiplier(diff);
    int base = 0;
    switch (type)
    {
    case eCharacterType::rockThrower:
        base = 25;
        break;
    case eCharacterType::hoplite:
        base = 25;
        break;
    case eCharacterType::horseman:
        base = 50;
        break;
    default:
        return 25;
    }
    return static_cast<int>(mult * base);
}

DifficultyHelpers::eHouseLevelReq
DifficultyHelpers::houseLevelReq(const Difficulty diff,
                                  const bool elite,
                                  const int level)
{
    if(const auto mr = ModelData::instance().houseReq(diff, level, elite)) {
        eHouseLevelReq r;
        r.fAppD = mr->desLow;
        r.fAppE = mr->desHigh;
        r.fEnt  = mr->culture;
        return r;
    }
    return {0, 0, 0};
}
