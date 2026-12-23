#include "dev-city.h"

#include "buildings/ehousebase.h"
#include "buildings/etriremewharf.h"
#include "characters/etrireme.h"
#include "characters/esettler.h"
#include "characters/actions/fighting-action.h"
#include "characters/actions/esettleraction.h"
#include "characters/esoldier.h"
#include "characters/soldier-banner.h"
#include "dev-launch.h"
#include "engine/board-city.h"
#include "engine/boardData/eemploymentdata.h"
#include "engine/ecampaign.h"
#include "engine/etile.h"
#include "engine/game-board.h"
#include "game-dir.h"
#include "gameEvents/conquest/player-conquest-event.h"
#include "gameEvents/invasions/invasion-event.h"
#include "gameEvents/invasions/invasion-handler.h"
#include "main-window.h"
#include "numbers.h"
#include "debug/perf-probe.h"
#include "buildings/epalace.h"
#include "widgets/game-widget.h"

#include <algorithm>
#include <chrono>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <thread>
#include <set>

namespace {

enum class Phase { grow, fight, abroad, after };

struct CityState {
    DevCityOptions fOptions;
    int fFrames = 0;
    bool fBuilt = false;
    Phase fPhase = Phase::grow;
    int fBattle = 0;
    int fDays = 0;        // since the phase began
    int fSub = 0;
    int fLastMonth = -1;
    int fPeaceYears = 0;
    bool fReloaded = false;  // in this phase
    bool fCheckLoad = false;
    bool fFailed = false;
    double fMs = 0;
    double fWorstMs = 0;
    int fMsDays = 0;
    int fPalace = -1;
    std::set<int> fDead[2]; // ours, theirs
    std::set<int> fSunk[2];
    std::set<int> fSunkWarships;
    std::string fBefore;
    std::multiset<std::string> fDetails;
    std::string fShot;    // take it after the next paint
};

struct Army { int banners = 0, abroad = 0, deployed = 0, rabble = 0, hoplites = 0, horsemen = 0, temple = 0;
              int onMap = 0, enemies = 0; };

Army army(GameBoard& board, const eCityId cid) {
    Army a;
    for(const auto& b : board.banners(cid)) {
        a.banners++;
        a.abroad += b->isAbroad();
        a.deployed += b->deployed();
        if(b->type() == eBannerType::rockThrower) a.rabble += b->count();
        if(b->type() == eBannerType::hoplite) a.hoplites += b->count();
        if(b->type() == eBannerType::horseman) a.horsemen += b->count();
        if(b->type() == eBannerType::amazon || b->type() == eBannerType::aresWarrior) a.temple += b->count();
    }
    for(const auto c : board.characters()) {
        if(!c->isSoldier() || c->dead()) continue;
        const bool ours = c->playerId() == board.personPlayer();
        if(!ours) a.enemies++;
        else a.onMap++;
    }
    return a;
}

std::string summary(GameBoard& board, const eCityId cid) {
    const auto a = army(board, cid);
    int common[7] = {}, elite[4] = {};
    int palace = -1; // its maintenance, -1 without a palace
    for(const auto b : board.buildings()) {
        if(b->type() == eBuildingType::palace) palace = b->maintenance();
        if(b->type() == eBuildingType::commonHouse)
            common[std::clamp(static_cast<eHouseBase*>(b)->level(), 0, 6)]++;
        if(b->type() == eBuildingType::eliteHousing)
            elite[std::clamp(static_cast<eHouseBase*>(b)->level(), 0, 3)]++;
    }
    const auto e = board.employmentData(cid);
    char buf[512];
    snprintf(buf, sizeof(buf), "%d/%d/%d pop=%d money=%d popularity=%d jobless=%d vacant jobs=%d "
             "houses=%d,%d,%d,%d,%d,%d,%d elite=%d,%d,%d,%d chars=%zu | army %d banners "
             "(%d abroad, %d out) %d throwers %d hoplites %d horsemen %d temple warriors, on map %d vs %d, palace %d",
             board.date().day(), int(board.date().month()) + 1, board.date().year(),
             board.population(cid), board.drachmas(board.personPlayer()),
             board.popularity(cid), e ? e->unemployed() : 0, e ? e->freeJobVacancies() : 0,
             common[0], common[1], common[2], common[3], common[4], common[5], common[6],
             elite[0], elite[1], elite[2], elite[3], board.characters().size(),
             a.banners, a.abroad, a.deployed, a.rabble, a.hoplites, a.horsemen, a.temple, a.onMap, a.enemies, palace);
    return buf;
}

// Who lives where and who walks where, to name what a reload changes.
std::multiset<std::string> details(GameBoard& board) {
    std::multiset<std::string> r;
    const auto at = [](eTile* const t) {
        return t ? std::to_string(t->x()) + "," + std::to_string(t->y()) : std::string("nowhere");
    };
    r.insert("time " + std::to_string(board.totalTime()));
    for(const auto b : board.buildings()) {
        if(b->type() != eBuildingType::commonHouse && b->type() != eBuildingType::eliteHousing) continue;
        const auto h = static_cast<eHouseBase*>(b);
        r.insert("house " + at(b->centerTile()) + " people " + std::to_string(h->people()));
    }
    std::map<int, int> types;
    for(const auto c : board.characters()) {
        if(!c) continue;
        types[int(c->type())]++;
        if(const auto p = dynamic_cast<eActionWithComeback*>(c->action())) {
            if(c->tile() && p->startTile() == c->tile()) r.insert("at its door: type " + std::to_string(int(c->type())));
        }
        const auto a = dynamic_cast<eSettlerAction*>(c->action());
        if(a) r.insert("settler type " + std::to_string(int(c->type())) + " at " + at(c->tile()) +
                       " with " + std::to_string(a->nPeople()) +
                       (c->type() == eCharacterType::settler && static_cast<eSettler*>(c)->emigrant() ? " leaving" : ""));
    }
    for(const auto& [t, n] : types) r.insert("characters type " + std::to_string(t) + ": " + std::to_string(n));
    return r;
}

// A family that stands at its door asks for its way, gets it and moves in. A load
// does this at once and a running game at its next step, so both are compared after it.
void nextStep(GameWidget* const gw, GameBoard& board) {
    for(int k = 0; k < 6; k++) {
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        board.handleFinishedTasks();
        if(k % 2) gw->simulateForDev(8);
    }
    board.handleFinishedTasks();
}

// The traders and farms this run does not build: fills the city's own stores.
void supply(GameBoard& board, const eCityId cid) {
    for(const auto r : {eResourceType::carrots, eResourceType::wheat, eResourceType::fleece,
                        eResourceType::oliveOil, eResourceType::wood}) {
        const int n = board.resourceCount(cid, r);
        if(n < 48) board.addResource(cid, r, 48 - n);
    }
    for(const auto b : board.buildings()) {
        if(b->type() == eBuildingType::commonHouse) {
            for(const auto p : {eProvide::water, eProvide::fleece, eProvide::oil,
                                eProvide::philosopherInventor, eProvide::actorAstronomer,
                                eProvide::gymnastScholar, eProvide::competitorCurator})
                b->provide(p, 8);
            b->provide(eProvide::hygiene, 100);
            b->provide(eProvide::food, 120);
        }
        if(b->type() == eBuildingType::triremeWharf) {
            const auto w = static_cast<eTriremeWharf*>(b);
            w->add(eResourceType::wood, 2);
            w->add(eResourceType::armor, 1);
            w->provide(eProvide::maintanance, 100);
            // years of work are not what is tested
            if(w->isBuildingTrireme()) w->timeChanged(24*Numbers::sDayLength);
        }
        if(b->type() != eBuildingType::eliteHousing) continue;
        for(const auto p : {eProvide::food, eProvide::fleece, eProvide::oil, eProvide::wine,
                            eProvide::arms, eProvide::horses, eProvide::philosopherInventor,
                            eProvide::actorAstronomer, eProvide::gymnastScholar,
                            eProvide::competitorCurator})
            b->provide(p, p == eProvide::food ? 60 : 8);
    }
}

// What a player does: muster, then send every company at the nearest enemies.
void command(GameBoard& board, const eCityId cid, const std::string& who) {
    // OLYMPUS_DEV_COMPANIES=n sends only n companies, for close battles
    const auto env = std::getenv("OLYMPUS_DEV_COMPANIES");
    int left = env ? std::atoi(env) : INT_MAX;
    for(const auto& b : board.banners(cid)) {
        if(b->isAbroad() || b->count() <= 0 || b->type() == eBannerType::trireme) continue;
        if(who == "amazon" && b->type() != eBannerType::amazon) continue;
        if(who == "ares" && b->type() != eBannerType::aresWarrior) continue;
        if(left-- <= 0) break;
        if(b->isHome()) b->backFromHome();
        const auto from = b->tile();
        if(!from) continue;
        eTile* best = nullptr;
        int dist = INT_MAX;
        for(const auto c : board.characters()) {
            if(!c->isSoldier() || c->dead() || !c->tile()) continue;
            const auto o = static_cast<eSoldier*>(c)->banner();
            if(!o || o->type() != eBannerType::enemy) continue;
            const int dx = c->tile()->x() - from->x(), dy = c->tile()->y() - from->y();
            if(dx*dx + dy*dy < dist) { dist = dx*dx + dy*dy; best = c->tile(); }
        }
        if(best && dist > 9) b->moveTo(best->x(), best->y());
    }
}

// Every ship sails at the nearest enemy boat.
void commandFleet(GameBoard& board) {
    std::vector<eTrireme*> fleet;
    std::vector<eTile*> boats;
    for(const auto c : board.characters()) {
        if(c->dead() || !c->tile()) continue;
        if(c->type() == eCharacterType::enemyBoat || c->type() == eCharacterType::enemyWarship) boats.push_back(c->tile());
        const auto t = c->type() == eCharacterType::trireme ? static_cast<eTrireme*>(c) : nullptr;
        if(t && t->playerId() == board.personPlayer() && t->selectable()) fleet.push_back(t);
    }
    for(const auto t : fleet) {
        eTile* best = nullptr;
        int dist = INT_MAX;
        for(const auto b : boats) {
            const int dx = b->x() - t->tile()->x(), dy = b->y() - t->tile()->y();
            if(dx*dx + dy*dy < dist) { dist = dx*dx + dy*dy; best = b; }
        }
        if(!best) t->goHome();
        else if(dist > 16) eTrireme::sPlace({t}, best->x(), best->y(), board, 3, 2);
    }
}

std::string fleet(GameBoard& board, const eCityId cid) {
    int ships = 0, home = 0, abroad = 0, building = 0, boats = 0, warships = 0;
    double hp = 0, boatHp = 0, warHp = 0;
    for(const auto b : board.buildings(cid, eBuildingType::triremeWharf)) {
        const auto w = static_cast<eTriremeWharf*>(b);
        ships += w->hasTrireme(); home += w->isAtWharf(); abroad += w->abroad(); building += w->isBuildingTrireme();
        if(w->trireme()) hp += w->trireme()->hp();
    }
    for(const auto c : board.characters()) {
        if(c->type() == eCharacterType::enemyBoat && !c->dead()) { boats++; boatHp += c->hp(); }
        if(c->type() == eCharacterType::enemyWarship && !c->dead()) { warships++; warHp += c->hp(); }
    }
    char buf[240];
    snprintf(buf, sizeof(buf), "%zu wharves, fleet %d ships (%d docked, %d abroad, %d being built), hp %.0f vs %d boats, hp %.0f, %d warships, hp %.0f",
             board.buildings(cid, eBuildingType::triremeWharf).size(), ships, home, abroad, building, hp, boats, boatHp, warships, warHp);
    return buf;
}

void setPhase(CityState& s, const Phase p) {
    s.fPhase = p;
    s.fDays = 0;
    s.fReloaded = false;
}

void lookAt(GameWidget* const gw, eTile* const t, const double zoom) {
    if(!t) return;
    gw->setZoomForDev(zoom);
    gw->viewTile(t);
}

bool startInvasion(GameWidget* const gw, GameBoard& board, const eCityId cid, const int count, const bool sea) {
    std::vector<stdsptr<WorldCity>> cities;
    for(const auto& c : board.world().cities()) {
        if(c && !c->isCurrentCity() && !c->isOnBoard()) cities.push_back(c);
    }
    // an ally would turn back at once
    std::stable_sort(cities.begin(), cities.end(), [](const auto& a, const auto& b) {
        return a->isRival() > b->isRival();
    });
    for(const auto& c : cities) {
        if(const auto n = std::getenv("OLYMPUS_DEV_NATION")) c->setNationality(static_cast<eNationality>(std::atoi(n)));
        const auto e = e::make_shared<eInvasionEvent>(cid, eGameEventBranch::root, board);
        e->initialize(c, count);
        e->initializeDate(board.date());
        if(sea) {
            e->setMinPointId(9);
            e->setMaxPointId(16);
            const auto env = std::getenv("OLYMPUS_DEV_WARSHIPS");
            e->setWarships(env ? std::atoi(env) : count/20);
        }
        board.addRootGameEvent(e);
        e->loadResources();
        e->trigger();
        e->respond(2); // fight
        printf(" INVASION of %d by %s (%s)\n", count, c->name().c_str(), c->isRival() ? "rival" : "not a rival");
        return true;
    }
    return false;
}

bool sendConquest(GameBoard& board, const eCityId cid) {
    stdsptr<WorldCity> target;
    for(const auto& c : board.world().cities()) {
        if(!c || c->isCurrentCity() || c->isOnBoard() || c->isDistant()) continue;
        if(!target || (c->isRival() && c->troops() > 0 && c->troops() < target->troops())) target = c;
    }
    if(!target) return false;
    eEnlistedForces forces;
    for(const auto& b : board.banners(cid)) {
        if(b->count() > 0 && (b->type() != eBannerType::rockThrower))
            forces.fSoldiers.push_back(b);
    }
    if(forces.fSoldiers.empty()) return false;
    printf(" CONQUEST of %s (%d troops) by %zu companies, strength %d\n", target->name().c_str(),
           target->troops(), forces.fSoldiers.size(), forces.strength());
    // same as the world map's "conquer" button
    board.enlistForces(forces);
    const auto e = e::make_shared<PlayerConquestEvent>(cid, eGameEventBranch::root, board);
    const int period = Numbers::sArmyTravelTime;
    const auto date = board.date() + period;
    e->initializeDate(date, period, 1);
    e->initialize(date, forces, target);
    board.addRootGameEvent(e);
    return true;
}

void finish(MainWindow& window, const char* const result) {
    printf("CITY %s\n", result);
    fflush(stdout);
    window.quit();
}

// One day. Returns true when the whole run is over.
bool day(GameWidget* const gw, GameBoard& board, CityState& s, const eCityId cid) {
    const auto handlers = board.boardCityWithId(cid)->invasionHandlers().size();
    const auto a = army(board, cid);
    s.fDays++;
    int palace = -1; // its maintenance, -1 without a palace
    for(const auto b : board.buildings()) {
        if(b->type() == eBuildingType::palace) palace = b->maintenance();
    }
    if(palace < 0 && s.fPalace >= 0) {
        printf(" PALACE LOST, maintenance was %d: %s\n", s.fPalace, summary(board, cid).c_str());
    }
    s.fPalace = palace;
    for(const auto c : board.characters()) {
        if(c->dead() && c->type() == eCharacterType::enemyWarship)
            s.fSunkWarships.insert(int(reinterpret_cast<uintptr_t>(c) >> 4));
        if(c->dead() && (c->type() == eCharacterType::trireme || c->type() == eCharacterType::enemyBoat))
            s.fSunk[c->type() == eCharacterType::enemyBoat].insert(int(reinterpret_cast<uintptr_t>(c) >> 4));
        if(!c->isSoldier() || !c->dead()) continue;
        const bool ours = c->playerId() == board.personPlayer();
        s.fDead[ours ? 0 : 1].insert(int(reinterpret_cast<uintptr_t>(c) >> 4));
    }
    switch(s.fPhase) {
    case Phase::grow:
        if(s.fPeaceYears < s.fOptions.fYears) return false;
        startInvasion(gw, board, cid, s.fBattle == 0 ? 20 : 70, s.fOptions.fArmy == "navy");
        s.fBattle++;
        s.fShot = "battle" + std::to_string(s.fBattle);
        setPhase(s, Phase::fight);
        break;
    case Phase::fight:
        if(s.fDays % 5 == 1) command(board, cid, s.fOptions.fArmy);
        if(s.fOptions.fArmy == "navy") {
            if(s.fDays % 2 == 1) commandFleet(board);
            if(s.fDays % 5 == 0) printf("  day %d: %s\n", s.fDays, fleet(board, cid).c_str());
        }
        if(s.fDays % 15 == 0) printf("  day %d: %s\n", s.fDays, summary(board, cid).c_str());
        if(!handlers) {
            if(s.fOptions.fArmy == "navy") printf(" SUNK %zu ours, %zu transports, %zu warships; %s\n", s.fSunk[0].size(), s.fSunk[1].size(), s.fSunkWarships.size(),
                                                  fleet(board, cid).c_str());
            s.fSunk[0].clear(); s.fSunk[1].clear(); s.fSunkWarships.clear();
            printf(" BATTLE %d over after %d days, dead: %zu ours, %zu theirs: %s\n", s.fBattle, s.fDays,
                   s.fDead[0].size(), s.fDead[1].size(), summary(board, cid).c_str());
            s.fDead[0].clear(); s.fDead[1].clear();
            board.sendAllSoldiersHome(cid);
            setPhase(s, Phase::after);
        } else if(s.fDays > 1500) {
            printf(" BATTLE %d never ended: %s\n", s.fBattle, summary(board, cid).c_str());
            s.fFailed = true;
            return true;
        }
        break;
    case Phase::after: // two years to go home and recover
        // Days pass here much faster than in play: let the queued walks be found.
        if(s.fDays == 2) std::this_thread::sleep_for(std::chrono::seconds(4));
        if(s.fDays == 250) {
            printf("  250 days later: %s\n", summary(board, cid).c_str());
            if(a.enemies || a.onMap) { printf("  PROBLEM soldiers left on the map\n"); s.fFailed = true; }
        }
        if(s.fDays < 720) return false;
        if(s.fBattle == 1) {
            s.fPeaceYears = s.fOptions.fYears;
            setPhase(s, Phase::grow);
        } else if(s.fBattle == 2) {
            s.fBattle = 3;
            if(!sendConquest(board, cid)) { printf(" no conquest possible\n"); s.fFailed = true; return true; }
            setPhase(s, Phase::abroad);
        } else return true;
        break;
    case Phase::abroad:
        if(s.fDays % 60 == 0) printf("  day %d: %s\n", s.fDays, summary(board, cid).c_str());
        if(s.fDays == 100 && std::getenv("OLYMPUS_DEV_WIPEOUT")) { // nobody survives
            for(const auto& b : board.banners(cid)) while(b->isAbroad() && b->count() > 0) b->decCount();
        }
        if(s.fDays > 5 && !a.abroad) {
            printf(" ARMY back after %d days: %s\n", s.fDays, summary(board, cid).c_str());
            setPhase(s, Phase::after);
        } else if(s.fDays > 1500) {
            printf(" ARMY never came back\n");
            s.fFailed = true;
            return true;
        }
        break;
    }
    return false;
}

bool step(MainWindow& window, CityState& s) {
    const auto gw = window.gameWidget();
    if(!gw || window.currentWidget() != gw) return true;
    if(++s.fFrames < 5) return true;
    auto& board = *gw->boardForDev();
    const auto cids = board.personPlayerCitiesOnBoard();
    if(cids.empty()) { finish(window, "FAILED: no city"); return false; }
    const auto cid = cids.front();
    const auto savePath = window.leaderSaveDir() + "city.ez2";
    if(!s.fBuilt) {
        s.fBuilt = true;
        board.incDrachmas(board.personPlayer(), 2000000, eFinanceTarget::giftsReceived);
        printf("%s\n", gw->buildCityForDev(s.fOptions.fStamp, s.fOptions.fBlocks, s.fOptions.fArmy).c_str());
        if(s.fOptions.fArmy == "navy") {
            int points = 0;
            for(int i = 9; i <= 16; i++) points += board.invasionTile(cid, i) != nullptr;
            if(!points || board.buildings(cid, eBuildingType::triremeWharf).empty()) { finish(window, "SKIPPED: no sea to invade from"); return false; }
            printf("%d sea invasion points\n", points);
            if(s.fOptions.fYears <= 0) { finish(window, "OK"); return false; }
        }
        s.fLastMonth = int(board.date().month());
        fflush(stdout);
    }
    if(s.fCheckLoad) {
        s.fCheckLoad = false;
        nextStep(gw, board);
        const auto after = summary(board, cid);
        const bool same = after == s.fBefore;
        printf("  reload %s\n    before %s\n", same ? "SAME" : "DIFFERENT", s.fBefore.c_str());
        if(!same) {
            printf("    after  %s\n", after.c_str());
            const auto now = details(board);
            for(const auto& l : s.fDetails) if(!now.count(l)) printf("    - %s\n", l.c_str());
            for(const auto& l : now) if(!s.fDetails.count(l)) printf("    + %s\n", l.c_str());
        }
    }
    if(!s.fShot.empty() && !s.fOptions.fShots.empty()) {
        // wait until both armies have met, then let two frames be painted
        const auto a = army(board, cid);
        eTile* sea = nullptr; // where one of their warships fights
        if(s.fShot[0] == 'b' && s.fSub == 0 && s.fOptions.fArmy == "navy") {
            for(const auto c : board.characters()) {
                if(c->type() != eCharacterType::enemyWarship || c->dead() || !c->tile() ||
                   c->actionType() != eCharacterActionType::fight2) continue;
                sea = c->tile();
                break;
            }
            if(sea) { lookAt(gw, sea, 1.5); s.fSub = 1; }
        }
        if(!sea && (s.fShot[0] != 'b' || (s.fDays > 20 && a.onMap && s.fSub == 0))) {
            if(s.fSub == 0 && s.fShot[0] == 'b') {
                for(const auto c : board.characters()) {
                    if(!c->isSoldier() || c->dead()) continue;
                    const bool ours = c->playerId() == board.personPlayer();
                    if(!ours) { lookAt(gw, c->tile(), 1.5); break; }
                }
            }
            if(s.fSub == 0 && s.fShot == "city") {
                lookAt(gw, board.palace(cid) ? board.palace(cid)->centerTile() : nullptr, 1);
                PerfProbe::sEnabled = true;
                PerfProbe::reset();
                s.fSub = -120; // paint the city for a while
            } else if(s.fSub == 0) s.fSub = 1;
        }
    }
    if(s.fSub != 0) {
        if(++s.fSub == 0) s.fSub = 1;
        if(s.fSub < 5) return true;
        if(PerfProbe::sEnabled) printf("%s", PerfProbe::report("city").c_str());
        PerfProbe::sEnabled = false;
        saveRendererShot(window, s.fOptions.fShots + s.fShot + ".png");
        s.fShot.clear();
        s.fSub = 0;
    }
    for(int i = 0; i < 5; i++) {
        const auto t0 = std::chrono::steady_clock::now();
        for(int left = Numbers::sDayLength; left > 0; left -= 50) gw->simulateForDev(std::min(left, 50));
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        s.fMs += ms;
        s.fWorstMs = std::max(s.fWorstMs, ms);
        s.fMsDays++;
        const int month = int(board.date().month());
        if(s.fMsDays % 6 == 0) supply(board, cid);
        if(month != s.fLastMonth) {
            if(month < s.fLastMonth) {
                s.fPeaceYears++;
                printf(" %s | %.1f ms/day, worst %.0f\n", summary(board, cid).c_str(),
                       s.fMs/s.fMsDays, s.fWorstMs);
                if(s.fOptions.fArmy == "navy") printf("   %s\n", fleet(board, cid).c_str());
                s.fMs = s.fWorstMs = s.fMsDays = 0;
                if(s.fPeaceYears == s.fOptions.fYears - 1 && s.fBattle == 0) s.fShot = "city";
                fflush(stdout);
            }
            s.fLastMonth = month;
        }
        if(board.episodeLost()) { finish(window, "FAILED: episode lost"); return false; }
        if(day(gw, board, s, cid)) { finish(window, s.fFailed ? "FAILED" : "OK"); return false; }
        const int when = s.fPhase == Phase::fight ? (s.fOptions.fArmy == "navy" ? 4 : 25) : s.fPhase == Phase::abroad ? 20 : 300;
        if(s.fPhase != Phase::grow && !s.fReloaded && s.fDays >= when) {
            s.fReloaded = true;
            if(!window.saveGame(savePath)) { finish(window, "FAILED to save"); return false; }
            nextStep(gw, board); // the same game without a reload, a moment later
            s.fBefore = summary(board, cid);
            s.fDetails = details(board);
            s.fCheckLoad = true;
            s.fFrames = 0;
            s.fSub = 0;
            if(!window.loadGame(savePath)) { finish(window, "FAILED to load"); return false; }
            return true;
        }
    }
    fflush(stdout);
    return true;
}

}

void startDevCity(MainWindow& window, const DevCityOptions& options) {
    const auto c = std::make_shared<eCampaign>();
    c->readPak("", GameDir::path("Adventures/" + options.fPak));
    if(!c->hasCurrentEpisode()) { finish(window, "FAILED to read the adventure"); return; }
    window.setLeader("soak-city-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    c->startEpisode();
    GameWidgetSettings settings;
    settings.fPaused = true; // time only advances in simulateForDev
    window.startGameAction(c, settings);
    const auto state = std::make_shared<CityState>();
    state->fOptions = options;
    const auto tick = std::make_shared<eSlot>();
    *tick = [&window, state, tick]() {
        if(step(window, *state)) window.addSlot(*tick);
    };
    window.addSlot(*tick);
}
