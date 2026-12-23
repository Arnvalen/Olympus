#include "dev-soak.h"

#include "buildings/ebuilding.h"
#include "buildings/ehuntinglodge.h"
#include "buildings/small-house.h"
#include "characters/actions/character-action.h"
#include "characters/actions/ehuntaction.h"
#include "characters/echaracter.h"
#include "characters/gods/god-type.h"
#include "characters/monsters/emonstertype.h"
#include "engine/ecampaign.h"
#include "engine/game-board.h"
#include "game-dir.h"
#include "gameEvents/gods/egodattackevent.h"
#include "engine/board-city.h"
#include "gameEvents/invasions/invasion-handler.h"
#include "gameEvents/invasions/invasion-event.h"
#include "gameEvents/invasions/monster-invasion-event.h"
#include "main-window.h"
#include "widgets/game-widget.h"

#include <algorithm>
#include <chrono>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <filesystem>
#include <map>
#include <memory>

namespace {

struct SoakState {
    DevSoakOptions fOptions;
    int fEpisode = 0;
    int fFrames = 0;       // since this episode's board appeared
    int fWaiting = 0;      // frames without a board
    int fStartYear = 0;
    int fLastYear = 0;
    bool fReady = false;
    bool fSaved = false;
    bool fCheckLoad = false;
    bool fWon = false;
    int fMaxSoldiers = 0;
    int fMaxGods = 0;
    int fMaxMonsters = 0;
    int fMaxWarships = 0;
    std::string fBefore;
};

eCityId playerCity(GameBoard& board) {
    const auto cids = board.personPlayerCitiesOnBoard();
    return cids.empty() ? board.personPlayerCapital() : cids.front();
}

std::string summary(GameBoard& board, const bool detail = false) {
    const auto pid = board.personPlayer();
    int soldiers = 0, gods = 0, monsters = 0;
    for(const auto c : board.characters()) {
        soldiers += c->isSoldier();
        gods += c->isGod();
        monsters += c->isMonster();
    }
    char buf[256];
    snprintf(buf, sizeof(buf), "y%d m%d d%d pop=%d money=%d buildings=%zu chars=%zu "
             "soldiers=%d gods=%d monsters=%d",
             board.date().year(), int(board.date().month()), board.date().day(),
             board.population(pid), board.drachmas(pid), board.buildings().size(),
             board.characters().size(), soldiers, gods, monsters);
    std::map<int, int> types;
    for(const auto c : board.characters()) types[int(c->type())]++;
    std::string r = buf;
    if(detail) for(const auto c : board.characters()) {
        const auto a = c->action();
        if(!c->tile() || c->dead() || !a)
            printf("    odd character type %d tile %d dead %d action %d\n", int(c->type()),
                   c->tile() ? 1 : 0, c->dead() ? 1 : 0, a ? int(a->type()) : -1);
    }
    if(detail) r += " types";
    if(detail) for(const auto& [t, n] : types) r += " " + std::to_string(t) + "x" + std::to_string(n);
    return r;
}

void force(GameBoard& board, const stdsptr<eGameEvent>& e, const char* const name) {
    e->initializeDate(board.date());
    board.addRootGameEvent(e);
    e->loadResources();
    printf("  event %s\n", name);
    fflush(stdout);
    e->trigger();
}

void yearlyEvents(GameBoard& board, const int year) {
    const auto cid = playerCity(board);
    const auto root = eGameEventBranch::root;
    if(year % 3 == 1) {
        for(const auto& c : board.world().cities()) {
            if(!c || c->isCurrentCity() || c->isOnBoard()) continue;
            const auto e = e::make_shared<eInvasionEvent>(cid, root, board);
            e->initialize(c, 12);
            force(board, e, "invasion");
            e->respond(2); // fight
            break;
        }
    } else if(year % 3 == 2) {
        const auto e = e::make_shared<eMonsterInvasionEvent>(cid, root, board);
        const auto m = static_cast<eMonsterType>((year * 5) % 17);
        e->setMonsterTypes({m});
        force(board, e, "monster");
    } else {
        const auto e = e::make_shared<eGodAttackEvent>(cid, root, board);
        e->setTypes({static_cast<GodType>((year * 5) % 14)});
        force(board, e, "god attack");
    }
}

// Fights now the sea invasions that the author of the adventure has written.
void authoredFleets(GameBoard& board) {
    const auto cid = playerCity(board);
    const auto all = board.allGameEvents(); // the list changes meanwhile
    for(const auto ev : all) {
        const auto e = dynamic_cast<eInvasionEvent*>(ev);
        if(!e || !e->warships() || e->cityId() != cid || e->maxPointId() < 9) continue;
        const auto keep = e->ref<eInvasionEvent>();
        e->loadResources();
        e->trigger();
        e->respond(2);
        const auto t = e->invasionTile();
        printf("  AUTHORED points %d-%d warships %d by sea %d from %s\n", e->minPointId(), e->maxPointId(),
               e->warships(), t && t->hasWater(), e->city() ? e->city()->name().c_str() : "NOBODY");
        if(!e->city()) for(int i = e->minCityId(); i <= e->maxCityId(); i++) {
            const auto c = board.world().cityWithId(static_cast<eCityId>(i));
            if(c) printf("    candidate %d %s rival %d relationship %d active %d team %d ours %d\n", i, c->name().c_str(),
                         c->isRival(), int(c->relationship()), c->active(),
                         int(board.cityIdToTeamId(c->cityId())), int(board.cityIdToTeamId(cid)));
            else printf("    candidate %d missing\n", i);
        }
        fflush(stdout);
    }
}

// OLYMPUS_DEV_HUNT=n: a staffed hunting lodge, n tiles away from the nearest
// game, watched for two years.
bool huntTest(GameWidget* const gw, GameBoard& board) {
    const int wanted = std::atoi(std::getenv("OLYMPUS_DEV_HUNT"));
    const auto cid = playerCity(board);
    const auto isPrey = [cid](eCharacter* const c) {
        return c && !c->dead() && c->tile() && c->tile()->cityId() == cid &&
               (c->type() == eCharacterType::boar || c->type() == eCharacterType::deer);
    };
    std::vector<eTile*> herd;
    for(const auto c : board.characters()) if(isPrey(c)) herd.push_back(c->tile());
    if(herd.empty()) {
        printf("HUNT no game on this map, lodge %s\n",
               board.availableBuilding(cid, eBuildingType::huntingLodge) ? "ALLOWED" : "not allowed");
        return false;
    }
    std::vector<std::pair<int, eTile*>> spots;
    board.iterateOverAllTiles([&](eTile* const t) {
        if(t->cityId() != cid) return;
        int best = INT_MAX;
        for(const auto h : herd) best = std::min(best, std::abs(h->x() - t->x()) + std::abs(h->y() - t->y()));
        spots.push_back({std::abs(best - wanted), t});
    });
    std::sort(spots.begin(), spots.end());
    stdptr<eHuntingLodge> lodge;
    eTile* place = nullptr;
    int off = 0;
    for(const auto& [d, t] : spots) {
        const bool r = board.build(t->x(), t->y(), 2, 2, cid, board.personPlayer(), false,
                                   [&]() { return e::make_shared<eHuntingLodge>(board, cid); });
        if(!r) continue;
        lodge = static_cast<eHuntingLodge*>(t->underBuilding());
        off = d;
        place = t;
        break;
    }
    if(!lodge) { printf("HUNT no room\n"); return false; }
    printf("HUNT lodge about %d tiles from the game (%d off), %zu animals\n", wanted, off, herd.size());
    const int start = board.date().year();
    int month = -1, total = 0, monthMeat = 0, maxHunters = 0;
    while(board.date().year() < start + 2) {
        for(int i = 0; i < 10 && lodge; i++) {
            if(lodge->isOnFire()) printf("  lodge on fire, maintenance %d\n", lodge->maintenance());
            gw->simulateForDev(35);
        }
        if(!lodge) {
            printf("HUNT lodge destroyed in month %d after %d loads, now type %d there\n",
                   int(board.date().month()) + 1, total, int(place->underBuildingType()));
            return total > 0;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(3)); // the walks are searched in the background
        lodge->setMaxEmployees(8);
        lodge->setEmployed(8);
        lodge->provide(eProvide::maintanance, 100);
        const int got = lodge->take(eResourceType::meat, 8);
        total += got; monthMeat += got;
        int hunters = 0, prey = 0;
        for(const auto c : board.characters()) {
            hunters += c && c->type() == eCharacterType::hunter && !c->dead();
            prey += isPrey(c);
        }
        maxHunters = std::max(maxHunters, hunters);
        if(int(board.date().month()) != month) {
            if(month >= 0) printf("  month %d: meat %d, hunters now %d (max %d), animals %d, %s\n", month + 1, monthMeat,
                                  hunters, maxHunters, prey, lodge->noTarget() ? "no game found" : "hunting");
            month = int(board.date().month());
            monthMeat = maxHunters = 0;
            fflush(stdout);
        }
    }
    printf("HUNT total %d loads in two years\n", total);
    return total > 0;
}

bool nextEpisode(MainWindow& window) {
    const auto c = window.campaign();
    c->episodeFinished();
    if(c->finished()) return false;
    if(c->currentEpisodeType() == eEpisodeType::colony) {
        const auto left = c->colonyEpisodesLeft();
        if(left.empty()) return false;
        c->setCurrentColonyEpisode(left.front());
    }
    c->startEpisode();
    GameWidgetSettings settings;
    settings.fPaused = true;
    window.startGameAction(c, settings);
    return true;
}

void finish(MainWindow& window, const char* const result) {
    printf("SOAK %s\n", result);
    fflush(stdout);
    window.quit();
}

// Returns false once the run is over.
bool step(MainWindow& window, SoakState& s) {
    const auto gw = window.gameWidget();
    if(!gw || window.currentWidget() != gw) {
        if(++s.fWaiting > 3000) { finish(window, "STUCK without a board"); return false; }
        return true;
    }
    s.fWaiting = 0;
    if(++s.fFrames < 5) return true;
    auto& board = *gw->boardForDev();
    const auto savePath = window.leaderSaveDir() + "soak.ez2";
    if(s.fCheckLoad) {
        s.fCheckLoad = false;
        const auto after = summary(board, true);
        printf("  reload %s\n    before %s\n    after  %s\n",
               after == s.fBefore ? "SAME" : "DIFFERENT", s.fBefore.c_str(), after.c_str());
        const auto again = window.leaderSaveDir() + "soak2.ez2";
        window.saveGame(again);
        printf("  save sizes %lld / %lld\n",
               (long long)std::filesystem::file_size(savePath),
               (long long)std::filesystem::file_size(again));
        const auto st = &s;
        board.setEpisodeFinishedHandler([st]() { st->fWon = true; });
    }
    if(!s.fReady) {
        s.fReady = true;
        s.fStartYear = s.fLastYear = board.date().year();
        const auto st = &s;
        board.setEpisodeFinishedHandler([st]() { st->fWon = true; });
        board.incDrachmas(board.personPlayer(), 50000, eFinanceTarget::giftsReceived);
        printf("episode %d: %s\n", s.fEpisode, summary(board).c_str());
        if(std::getenv("OLYMPUS_DEV_HUNT")) {
            finish(window, huntTest(gw, board) ? "OK" : "FAILED to hunt");
            return false;
        }
        if(!s.fOptions.fStamp.empty()) gw->buildStampForDev(s.fOptions.fStamp);
        if(std::getenv("OLYMPUS_DEV_AUTHORED")) authoredFleets(board);
        fflush(stdout);
    }
    const int years = s.fEpisode == 0 ? s.fOptions.fYears : s.fOptions.fLaterYears;
    bool over = false;
    for(int i = 0; i < 40 && !over; i++) {
        gw->simulateForDev(60);
        int soldiers = 0, gods = 0, monsters = 0, warships = 0;
        for(const auto c : board.characters()) {
            soldiers += c->isSoldier(); gods += c->isGod(); monsters += c->isMonster();
            warships += c->type() == eCharacterType::enemyWarship && !c->dead();
        }
        s.fMaxSoldiers = std::max(s.fMaxSoldiers, soldiers);
        s.fMaxGods = std::max(s.fMaxGods, gods);
        s.fMaxMonsters = std::max(s.fMaxMonsters, monsters);
        s.fMaxWarships = std::max(s.fMaxWarships, warships);
        const int year = board.date().year();
        if(year != s.fLastYear) {
            s.fLastYear = year;
            const int n = year - s.fStartYear;
            for(const auto h : board.boardCityWithId(playerCity(board))->invasionHandlers())
                printf("  invasion stage %d\n", int(h->stage()));
            printf(" %s | max soldiers=%d gods=%d monsters=%d warships=%d\n", summary(board).c_str(),
                   s.fMaxSoldiers, s.fMaxGods, s.fMaxMonsters, s.fMaxWarships);
            s.fMaxSoldiers = s.fMaxGods = s.fMaxMonsters = s.fMaxWarships = 0;
            fflush(stdout);
            for(const auto r : {eResourceType::carrots, eResourceType::fleece, eResourceType::oliveOil,
                                eResourceType::wood, eResourceType::marble})
                board.addResource(playerCity(board), r, 16);
            over = n >= years;
            if(!over && s.fOptions.fEvents) yearlyEvents(board, n);
        }
        if(board.episodeLost()) { printf(" episode lost\n"); over = true; }
        if(s.fWon) { printf(" goals met: %s\n", summary(board).c_str()); s.fWon = false; over = true; }
        // a few weeks after a forced event: armies and gods are on the map
        const int n = year - s.fStartYear;
        if(!over && !s.fSaved && n >= std::max(1, years / 2) && int(board.date().month()) >= 1) {
            s.fSaved = true;
            s.fBefore = summary(board, true);
            if(!window.saveGame(savePath)) { finish(window, "FAILED to save"); return false; }
            s.fCheckLoad = true;
            s.fFrames = 0;
            if(!window.loadGame(savePath)) { finish(window, "FAILED to load"); return false; }
            return true;
        }
    }
    if(over) {
        s.fEpisode++;
        s.fFrames = 0;
        s.fReady = false;
        s.fSaved = false;
        if(s.fEpisode > 30 || !nextEpisode(window)) { finish(window, "OK"); return false; }
    }
    return true;
}

}

void startDevWatch(MainWindow& window, const int years) {
    struct State { int fFrames = 0; int fMonth = -1; int fMonths = 0; };
    const auto s = std::make_shared<State>();
    const auto tick = std::make_shared<eSlot>();
    *tick = [&window, years, s, tick]() {
        const auto gw = window.gameWidget();
        if(!gw || window.currentWidget() != gw || ++s->fFrames < 30) { window.addSlot(*tick); return; }
        auto& board = *gw->boardForDev();
        if(!gw->pausedForDev()) gw->pauseGame();
        for(int i = 0; i < 25; i++) {
            const int m = int(board.date().month());
            if(m != s->fMonth) {
                s->fMonth = m;
                if(s->fMonths++ % 3 == 0) {
                    int levels[7] = {}, dry = 0, hunters = 0, lodges = 0, ruins = 0;
                    for(const auto b : board.buildings()) {
                        ruins += b->type() == eBuildingType::ruins;
                        lodges += b->type() == eBuildingType::huntingLodge;
                        if(b->type() != eBuildingType::commonHouse) continue;
                        const auto h = static_cast<SmallHouse*>(b);
                        if(h->people() <= 0) continue;
                        levels[std::clamp(h->level(), 0, 6)]++;
                        dry += h->water() <= 0;
                    }
                    for(const auto c : board.characters()) hunters += c->type() == eCharacterType::hunter;
                    printf("WATCH %s | houses %d,%d,%d,%d,%d,%d,%d without water %d, ruins %d, lodges %d hunters %d meat %d\n",
                           summary(board).c_str(), levels[0], levels[1], levels[2], levels[3], levels[4], levels[5], levels[6],
                           dry, ruins, lodges, hunters, board.resourceCount(playerCity(board), eResourceType::meat));
                    for(const auto b : board.buildings()) {
                        if(b->type() != eBuildingType::huntingLodge) continue;
                        const auto l = static_cast<eHuntingLodge*>(b);
                        const auto t = l->centerTile();
                        printf("    lodge %d,%d staff %d/%d stock %d this year %d enabled %d target %d road %d\n", t->x(), t->y(),
                               l->employed(), l->maxEmployees(), l->resource(), l->producedThisYear(), l->enabled(), !l->noTarget(),
                               int(l->surroundingRoad(false, true).size()));
                    }
                    for(const auto c : board.characters()) {
                        const auto ct = c->type();
                        if(!c->tile() || (ct != eCharacterType::hunter && ct != eCharacterType::boar && ct != eCharacterType::deer)) continue;
                        const auto a = dynamic_cast<eHuntAction*>(c->action());
                        printf("    %s %d,%d city %d %s\n", ct == eCharacterType::hunter ? "hunter" : ct == eCharacterType::boar ? "boar" : "deer",
                               c->tile()->x(), c->tile()->y(), int(c->tile()->cityId()), c->dead() ? "dead" : "");
                        if(a) printf("      stage %d wait %d\n", int(a->stage()), a->waitRemaining());
                    }
                    fflush(stdout);
                }
                if(s->fMonths > years*12) { finish(window, "OK"); return; }
            }
            for(int j = 0; j < 5; j++) gw->simulateForDev(35);
        }
        window.addSlot(*tick);
    };
    window.addSlot(*tick);
}

void startDevSoak(MainWindow& window, const DevSoakOptions& options) {
    const auto c = std::make_shared<eCampaign>();
    c->readPak("", GameDir::path("Adventures/" + options.fPak));
    if(!c->hasCurrentEpisode()) { finish(window, "FAILED to read the adventure"); return; }
    window.setLeader("soak-" + std::to_string(std::hash<std::string>{}(options.fPak)));
    c->startEpisode();
    GameWidgetSettings settings;
    settings.fPaused = true; // time only advances in simulateForDev
    window.startGameAction(c, settings);
    const auto state = std::make_shared<SoakState>();
    state->fOptions = options;
    const auto tick = std::make_shared<eSlot>();
    *tick = [&window, state, tick]() {
        if(step(window, *state)) window.addSlot(*tick);
    };
    window.addSlot(*tick);
}
