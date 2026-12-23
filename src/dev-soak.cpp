#include "dev-soak.h"

#include "buildings/ebuilding.h"
#include "buildings/ehuntinglodge.h"
#include "buildings/eblackmarbleworkshop.h"
#include "buildings/efoundry.h"
#include "buildings/emasonryshop.h"
#include "buildings/emint.h"
#include "buildings/erefinery.h"
#include "buildings/etimbermill.h"
#include "buildings/small-house.h"
#include "buildings/trade-post.h"
#include "buildings/epier.h"
#include "buildings/elite-housing.h"
#include "characters/actions/character-action.h"
#include "characters/actions/ehuntaction.h"
#include "characters/actions/ewaitaction.h"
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

TradePost* buildPier(GameWidget* const gw, GameBoard& board, WorldCity& city, const eCityId cid) {
    std::vector<eTile*> tiles;
    board.iterateOverAllTiles([&](eTile* const t) { if(t->cityId() == cid) tiles.push_back(t); });
    const auto pid = board.personPlayer();
    for(const auto t : tiles) {
        const int x = t->x(), y = t->y();
        eDiagonalOrientation o;
        if(!gw->canBuildPierForDev(x, y, o, cid, pid)) continue;
        const auto b = e::make_shared<ePier>(board, o, cid);
        b->setCenterTile(t);
        b->setTileRect({x, y - 1, 2, 2});
        for(int px = x; px < x + 2; px++) for(int py = y - 1; py < y + 1; py++) {
            const auto pt = board.tile(px, py);
            if(!pt) continue;
            pt->setUnderBuilding(b);
            b->addUnderBuilding(pt);
        }
        const int dx = o == eDiagonalOrientation::bottomRight ? -3 : o == eDiagonalOrientation::topLeft ? 3 : 0;
        const int dy = o == eDiagonalOrientation::topRight ? 3 : o == eDiagonalOrientation::bottomLeft ? -3 : 0;
        const auto tp = e::make_shared<TradePost>(board, city, cid, eTradePostType::pier);
        tp->setOrientation(o);
        tp->setUnpackBuilding(b.get());
        board.build(x + dx, y + dy, 4, 4, cid, pid, false, [&]() { return tp; });
        b->setTradePost(tp.get());
        return tp.get();
    }
    return nullptr;
}

int tradersOut(GameBoard& board) {
    int n = 0;
    for(const auto c : board.characters())
        n += c && (c->type() == eCharacterType::trader || c->type() == eCharacterType::tradeBoat) && !c->dead();
    return n;
}

// Staffs and stocks every post for some days; returns the loads traded.
int keepTrading(GameWidget* const gw, GameBoard& board, const int days) {
    const auto used = [&]() {
        int r = 0;
        for(const auto& c : board.world().cities()) {
            if(!c) continue;
            for(const auto& b : c->buys()) r += b.used(board.personPlayer());
            for(const auto& b : c->sells()) r += b.used(board.personPlayer());
        }
        return r;
    };
    const int start = used();
    for(int d = 0; d < days; d++) {
        for(int i = 0; i < 16; i++) {
            for(const auto b : board.buildings()) {
                const auto p = dynamic_cast<TradePost*>(b);
                if(!p) continue;
                p->setMaxEmployees(24);
                p->setEmployed(24);
                if(i) continue;
                p->provide(eProvide::maintanance, 100);
                for(const auto& r : p->city().sells()) p->take(r.fType, 32);
                for(const auto& r : p->city().buys()) if(p->count(r.fType) < 8) p->addNotAccept(r.fType, 4);
            }
            gw->simulateForDev(41);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(3));
    }
    return used() - start;
}

// OLYMPUS_DEV_TRADE=1: a staffed trade post with every partner of the map in
// turn, watched for a year; its exports are kept in stock, its imports sold off.
bool tradeTest(GameWidget* const gw, GameBoard& board) {
    const auto cid = playerCity(board);
    const auto entry = board.entryPoint(cid);
    if(!entry) { printf("TRADE no entry point\n"); return false; }
    std::vector<std::pair<int, eTile*>> spots;
    board.iterateOverAllTiles([&](eTile* const t) {
        if(t->cityId() != cid) return;
        const int d = std::abs(entry->x() - t->x()) + std::abs(entry->y() - t->y());
        spots.push_back({std::abs(d - 40), t});
    });
    std::sort(spots.begin(), spots.end());
    bool ok = false;
    for(const auto& city : board.world().cities()) {
        if(!city || city->isOnBoard() || !city->trades() || false) continue;
        const bool sea = city->waterTrade(cid);
        if(city->buys().empty() && city->sells().empty()) continue;
        stdptr<TradePost> post;
        if(sea) post = buildPier(gw, board, *city, cid);
        else for(const auto& [d, t] : spots) {
            const bool r = board.build(t->x(), t->y(), 4, 4, cid, board.personPlayer(), false,
                                       [&]() { return e::make_shared<TradePost>(board, *city, cid); });
            if(!r) continue;
            post = static_cast<TradePost*>(t->underBuilding());
            break;
        }
        if(!post) { printf("TRADE %s: no room%s\n", city->name().c_str(), sea ? " for a pier" : ""); continue; }
        eResourceType imports = eResourceType::none, exports = eResourceType::none;
        int quota = 0;
        for(const auto& b : city->buys()) { exports = exports | b.fType; quota += b.fMax; }
        for(const auto& b : city->sells()) { imports = imports | b.fType; quota += b.fMax; }
        post->setOrders(imports, exports);
        const auto used = [&]() {
            int r = 0;
            for(const auto& b : city->buys()) r += b.used(board.personPlayer());
            for(const auto& b : city->sells()) r += b.used(board.personPlayer());
            return r;
        };
        const int start = used();
        int most = 0, trips = 0, last = 0, done = start, day = 0, fullDay = -1;
        const int year = board.date().year();
        while(post && day < 192 && board.date().year() == year) {
            for(int i = 0; i < 16 && post; i++) {
                post->setMaxEmployees(24);
                post->setEmployed(24); // nobody lives here: the city takes them back
                gw->simulateForDev(41); // a character moves one tile a step at most
            }
            day++;
            std::this_thread::sleep_for(std::chrono::milliseconds(3));
            if(!post) break;
            post->provide(eProvide::maintanance, 100);
            for(const auto& b : city->sells()) post->take(b.fType, 32);
            for(const auto& b : city->buys()) if(post->count(b.fType) < 8) post->addNotAccept(b.fType, 4);
            int now = 0;
            for(const auto c : board.characters()) now += c && (c->type() == eCharacterType::trader || c->type() == eCharacterType::tradeBoat) && !c->dead();
            trips += std::max(0, now - last);
            last = now;
            most = std::max(most, now);
            done = std::max(done, used());
            if(fullDay < 0 && done >= quota) fullDay = day;
        }
        printf("TRADE %s %s: %zu bought %zu sold, quota %d, %d loads in %d days (full on day %d), %d caravans, %d at once%s\n",
               sea ? "SEA" : "LAND", city->name().c_str(), city->buys().size(), city->sells().size(), quota, done - start, day,
               fullDay, trips, most, post ? "" : ", post DESTROYED");
        fflush(stdout);
        ok = ok || done > start;
        if(post) post->erase();
        while(board.date().year() == year) gw->simulateForDev(328); // quotas start afresh
    }
    return ok;
}

// A post left with traders under way, for the check of the saved game.
bool startTrade(GameWidget* const gw, GameBoard& board) {
    const auto cid = playerCity(board);
    const auto entry = board.entryPoint(cid);
    for(const auto& city : board.world().cities()) {
        if(!entry || !city || city->isOnBoard() || !city->trades()) continue;
        if(city->buys().empty() && city->sells().empty()) continue;
        TradePost* post = nullptr;
        if(city->waterTrade(cid)) post = buildPier(gw, board, *city, cid);
        else board.iterateOverAllTiles([&](eTile* const t) {
            if(post || t->cityId() != cid) return;
            if(std::abs(entry->x() - t->x()) + std::abs(entry->y() - t->y()) < 25) return;
            if(board.build(t->x(), t->y(), 4, 4, cid, board.personPlayer(), false,
                           [&]() { return e::make_shared<TradePost>(board, *city, cid); }))
                post = static_cast<TradePost*>(t->underBuilding());
        });
        if(!post) continue;
        eResourceType imports = eResourceType::none, exports = eResourceType::none;
        for(const auto& b : city->buys()) exports = exports | b.fType;
        for(const auto& b : city->sells()) imports = imports | b.fType;
        post->setOrders(imports, exports);
    }
    keepTrading(gw, board, 40);
    return tradersOut(board) > 0;
}

// OLYMPUS_DEV_MINES=n: one fully staffed mill, mine or quarry of each kind about
// n tiles from what it digs, emptied every day. Prints what it brings in a year.
bool mineTest(GameWidget* const gw, GameBoard& board) {
    const int wanted = std::atoi(std::getenv("OLYMPUS_DEV_MINES"));
    const auto cid = playerCity(board);
    struct Kind { const char* fName; eHasResourceObjectType fFrom; eBuildingType fType; stdptr<eResourceCollectBuilding> fB; int fDistance; };
    std::vector<Kind> kinds = {
        {"timber mill", eHasResourceObjectType::forest, eBuildingType::timberMill, nullptr, 0},
        {"foundry", eHasResourceObjectType::copper, eBuildingType::foundry, nullptr, 0},
        {"mint", eHasResourceObjectType::silver, eBuildingType::mint, nullptr, 0},
        {"refinery", eHasResourceObjectType::orichalc, eBuildingType::refinery, nullptr, 0},
        {"marble", eHasResourceObjectType::marble, eBuildingType::masonryShop, nullptr, 0},
        {"black marble", eHasResourceObjectType::blackMarble, eBuildingType::blackMarbleWorkshop, nullptr, 0}};
    int built = 0;
    for(auto& k : kinds) {
        const auto has = eHasResourceObject::sCreate(k.fFrom);
        std::vector<eTile*> from;
        std::vector<std::pair<int, eTile*>> spots;
        board.iterateOverAllTiles([&](eTile* const t) { if(t->cityId() == cid && has->has(t)) from.push_back(t); });
        if(from.empty()) continue;
        board.iterateOverAllTiles([&](eTile* const t) {
            if(t->cityId() != cid || t->underBuilding()) return;
            int best = INT_MAX;
            for(const auto f : from) best = std::min(best, std::max(std::abs(f->x() - t->x()), std::abs(f->y() - t->y())));
            spots.push_back({std::abs(best - wanted), t});
        });
        std::sort(spots.begin(), spots.end());
        for(const auto& [off, t] : spots) {
            if(off > 3) break;
            const bool r = board.build(t->x(), t->y(), 2, 2, cid, board.personPlayer(), false, [&]() -> stdsptr<eBuilding> {
                switch(k.fType) {
                case eBuildingType::timberMill: return e::make_shared<eTimberMill>(board, cid);
                case eBuildingType::foundry: return e::make_shared<eFoundry>(board, cid);
                case eBuildingType::mint: return e::make_shared<eMint>(board, cid);
                case eBuildingType::refinery: return e::make_shared<eRefinery>(board, cid);
                case eBuildingType::masonryShop: return e::make_shared<eMasonryShop>(board, cid);
                default: return e::make_shared<eBlackMarbleWorkshop>(board, cid);
                }
            });
            if(!r) continue;
            k.fB = static_cast<eResourceCollectBuilding*>(t->underBuilding());
            k.fDistance = wanted + off;
            built++;
            break;
        }
    }
    if(!built) { printf("MINES nothing to dig on this map\n"); return false; }
    int first[8] = {};
    const auto watch = [&](const int years) {
        const int end = board.totalTime() + years*192*656;
        while(board.totalTime() < end) {
            gw->simulateForDev(41);
            std::this_thread::sleep_for(std::chrono::microseconds(300)); // the walks are searched in the background
            for(size_t i = 0; i < kinds.size(); i++) {
                const auto& b = kinds[i].fB;
                if(!b) continue;
                b->setEmployed(b->maxEmployees());
                b->provide(eProvide::maintanance, 100);
                first[i] += b->take(b->resourceType(), 8);
            }
        }
    };
    watch(1);
    std::fill(std::begin(first), std::end(first), 0);
    const int before = board.drachmas(board.personPlayer());
    watch(2);
    for(size_t i = 0; i < kinds.size(); i++) {
        const auto& k = kinds[i];
        if(!k.fB) continue;
        if(k.fType == eBuildingType::mint)
            printf("MINES %s at %d tiles: %.1f loads of silver a year\n", k.fName, k.fDistance, double(k.fB->producedThisYear()));
        else printf("MINES %s at %d tiles: %.1f loads a year\n", k.fName, k.fDistance, first[i]/2.);
    }
    printf("MINES drachmas %+d in two years\n", board.drachmas(board.personPlayer()) - before);
    return true;
}

// OLYMPUS_DEV_WOLF=1: a sheep that stands still near a pack, alone, watched by
// a shepherd, then out of sight. Only the first one should be eaten.
bool wolfTest(GameWidget* const gw, GameBoard& board) {
    const auto wolves = [&]() {
        std::vector<eCharacter*> r;
        for(const auto c : board.characters())
            if(c && !c->dead() && c->tile() && c->type() == eCharacterType::wolf) r.push_back(c);
        return r;
    };
    const auto distance = [&](eTile* const t) {
        int best = INT_MAX;
        for(const auto w : wolves())
            best = std::min(best, std::max(std::abs(w->tile()->x() - t->x()), std::abs(w->tile()->y() - t->y())));
        return best;
    };
    const size_t pack = wolves().size();
    if(pack == 0) { printf("WOLF no wolves on this map\n"); return false; }
    struct Case { const char* fName; int fDistance; bool fShepherd; bool fEaten; };
    bool ok = true;
    for(const auto& k : {Case{"alone at 4 tiles", 4, false, true},
                         Case{"with a shepherd at 4 tiles", 4, true, false},
                         Case{"alone at 14 tiles", 14, false, false}}) {
        eTile* place = nullptr;
        eTile* beside = nullptr;
        const auto walkable = WalkableObject::sCreateDefault();
        board.iterateOverAllTiles([&](eTile* const t) {
            if(place || distance(t) != k.fDistance || !walkable->walkable(t)) return;
            const auto n = board.tile(t->x() + 1, t->y());
            if(!n || !walkable->walkable(n)) return;
            place = t;
            beside = n;
        });
        if(!place) { printf("WOLF %s: no room\n", k.fName); ok = false; continue; }
        const auto cid = place->cityId();
        const auto put = [&](const eCharacterType type, eTile* const t) {
            const auto c = eCharacter::sCreate(type, board);
            c->setBothCityIds(cid);
            c->changeTile(t);
            c->setAction(e::make_shared<eWaitAction>(c.get())); // stands still
            return stdptr<eCharacter>(c.get());
        };
        const auto sheep = put(eCharacterType::sheep, place);
        stdptr<eCharacter> shepherd;
        if(k.fShepherd) shepherd = put(eCharacterType::shepherd, beside);
        int day = -1;
        int closest = INT_MAX;
        for(int i = 0; i < 100*656/41 && day < 0; i++) {
            gw->simulateForDev(41);
            std::this_thread::sleep_for(std::chrono::microseconds(500));
            closest = std::min(closest, distance(place));
            if(!sheep || sheep->dead()) day = i*41/656;
        }
        const size_t left = wolves().size();
        printf("WOLF sheep %s: %s, closest wolf %d, %zu wolves of %zu%s\n", k.fName,
               day < 0 ? "alive after 100 days" : ("eaten on day " + std::to_string(day)).c_str(),
               closest, left, pack, (day >= 0) == k.fEaten ? "" : "  UNEXPECTED");
        ok = ok && (day >= 0) == k.fEaten && left >= pack;
        if(sheep) sheep->kill();
        if(shepherd) shepherd->kill();
        for(int i = 0; i < 20*656/41; i++) { // the pack goes home
            gw->simulateForDev(41);
            std::this_thread::sleep_for(std::chrono::microseconds(500));
        }
    }
    return ok;
}

// OLYMPUS_DEV_VILLA=1: what a villa of each level adds to its surroundings.
bool villaTest(GameWidget* const gw, GameBoard& board) {
    const auto cid = playerCity(board);
    stdptr<EliteHousing> villa;
    SDL_Rect r{0, 0, 0, 0};
    const auto wait = [&]() {
        for(int i = 0; i < 12; i++) {
            gw->simulateForDev(41);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    };
    const auto line = [&](const char* const name) {
        printf("VILLA %s:", name);
        for(int d = 1; d <= 5; d++) {
            const auto t = board.tile(r.x + r.w - 1 + d, r.y);
            printf(" %.0f", t ? board.appeal(t->dx(), t->dy()) : -99.);
        }
        printf("\n");
    };
    board.iterateOverAllTiles([&](eTile* const t) {
        if(villa || t->cityId() != cid) return;
        for(int x = -8; x < 14; x++) for(int y = -8; y < 14; y++) {
            const auto n = board.tile(t->x() + x, t->y() + y);
            if(!n || n->cityId() != cid || n->underBuilding() || n->hasWater()) return;
        }
        if(board.build(t->x(), t->y(), 4, 4, cid, board.personPlayer(), false,
                       [&]() { return e::make_shared<EliteHousing>(board, cid); })) {
            villa = static_cast<EliteHousing*>(t->underBuilding());
            r = villa->tileRect();
        }
    });
    if(!villa) { printf("VILLA no room\n"); return false; }
    wait(); line("vacant");
    for(const char* const name : {"residence", "mansion", "manor", "estate"}) {
        villa->moveIn(4);
        if(std::string(name) != "residence") villa->levelUp();
        const int level = villa->level();
        for(int i = 0; i < 12; i++) {
            while(villa->level() < level) villa->levelUp(); // nothing is delivered here
            gw->simulateForDev(41);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        line(name);
        while(villa->level() < level) villa->levelUp();
    }
    villa->erase();
    wait(); line("gone");
    return true;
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
        if(std::getenv("OLYMPUS_DEV_MINES")) {
            finish(window, mineTest(gw, board) ? "OK" : "FAILED nothing to dig");
            return false;
        }
        if(std::getenv("OLYMPUS_DEV_WOLF")) {
            finish(window, wolfTest(gw, board) ? "OK" : "FAILED the wolf test");
            return false;
        }
        if(std::getenv("OLYMPUS_DEV_VILLA")) {
            finish(window, villaTest(gw, board) ? "OK" : "FAILED to build a villa");
            return false;
        }
        if(const auto mode = std::getenv("OLYMPUS_DEV_TRADE")) {
            static bool sReloaded = false;
            if(std::string(mode) != "2") {
                finish(window, tradeTest(gw, board) ? "OK" : "FAILED to trade");
                return false;
            }
            if(!sReloaded) { // OLYMPUS_DEV_TRADE=2: saved with traders under way
                sReloaded = true;
                if(!startTrade(gw, board)) { finish(window, "FAILED to trade"); return false; }
                board.waitUntilFinished(); // as saveGame() does
                s.fBefore = summary(board, true);
                if(!window.saveGame(savePath)) { finish(window, "FAILED to save"); return false; }
                s.fCheckLoad = true;
                s.fReady = false;
                s.fFrames = 0;
                if(!window.loadGame(savePath)) { finish(window, "FAILED to load"); return false; }
                return true;
            }
            const int out = tradersOut(board);
            const int loads = keepTrading(gw, board, 60);
            printf("TRADE after reload: %d traders then %d, %d loads in 60 days\n", out, tradersOut(board), loads);
            finish(window, loads > 0 ? "OK" : "FAILED to trade");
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
            board.waitUntilFinished(); // as saveGame() does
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
