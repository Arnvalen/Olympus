#include "eenemywarshipaction.h"

#include "characters/actions/emovetoaction.h"
#include "characters/actions/walkable/walkable-object.h"
#include "characters/etrireme.h"
#include "characters/actions/ekillcharacterfinishfail.h"
#include "engine/board-city.h"
#include "engine/game-board.h"
#include "fileIO/save-archive.h"
#include "gameEvents/invasions/invasion-handler.h"
#include "numbers.h"

#include <algorithm>
#include <climits>
#include <cstdlib>

namespace {
const int thinkPeriod = 1500;
const int noRouteWait = 20*Numbers::sDayLength;
}

eEnemyWarshipAction::eEnemyWarshipAction(eCharacter* const c) :
    FightingAction(c, eCharActionType::enemyWarshipAction) {}

void eEnemyWarshipAction::setTiles(eTile* const post, eTile* const exit) {
    mPost = post;
    mExit = exit;
}

void eEnemyWarshipAction::increment(const int by) {
    const auto c = character();
    if(!mLeaving) {
        if(lookForEnemy(by) == LookForEnemyState::dead) return;
        mNoRoute = std::max(0, mNoRoute - by);
        mThink += by;
        if(mThink > thinkPeriod) {
            mThink = 0;
            think();
        }
        if(!currentAction() && !isAttacking() &&
           c->actionType() == eCharacterActionType::walk) {
            c->setActionType(eCharacterActionType::stand);
        }
    }
    eComplexAction::increment(by);
}

void eEnemyWarshipAction::think() {
    if(!invasionGoesOn()) return goAbroad();
    const auto c = character();
    const auto t = c->tile();
    if(!t) return;
    if(!mNoRoute) {
        const auto prey = nearestTrireme();
        if(prey) {
            const auto pt = prey->tile();
            const int reach = std::max(1, int(c->range()) - 2);
            const int d = std::max(std::abs(pt->x() - t->x()),
                                   std::abs(pt->y() - t->y()));
            if(d > reach) sail(pt->x(), pt->y(), reach);
            return;
        }
    }
    if(mPost) sail(mPost->x(), mPost->y(), 1);
}

void eEnemyWarshipAction::sail(const int x, const int y, const int dist) {
    // follow a moving ship without asking for a new route at every step
    if(currentAction() && std::max(std::abs(x - mAimX), std::abs(y - mAimY)) < 3) return;
    mAimX = x;
    mAimY = y;
    const stdptr<eEnemyWarshipAction> tptr(this);
    goTo(x, y, dist, [tptr]() {
        if(!tptr) return;
        tptr->mNoRoute = noRouteWait;
        tptr->mAimX = -1;
        const auto c = tptr->character();
        if(!tptr->isAttacking()) c->setActionType(eCharacterActionType::stand);
    });
}

eTrireme* eEnemyWarshipAction::nearestTrireme() const {
    const auto c = character();
    const auto t = c->tile();
    const auto tid = c->teamId();
    eTrireme* best = nullptr;
    int bestDist = INT_MAX;
    for(const auto o : FightingAction::board().characters()) {
        if(o->type() != eCharacterType::trireme || o->dead() || !o->tile()) continue;
        if(o->onCityId() != c->onCityId()) continue;
        if(!eTeamIdHelpers::isEnemy(o->teamId(), tid)) continue;
        const int dx = o->tile()->x() - t->x();
        const int dy = o->tile()->y() - t->y();
        const int d = dx*dx + dy*dy;
        if(d >= bestDist) continue;
        bestDist = d;
        best = static_cast<eTrireme*>(o);
    }
    return best;
}

bool eEnemyWarshipAction::invasionGoesOn() const {
    const auto c = character();
    const auto city = FightingAction::board().boardCityWithId(c->onCityId());
    if(!city) return false;
    for(const auto h : city->invasionHandlers()) {
        const auto s = h->stage();
        if(s != eInvasionStage::arrive && s != eInvasionStage::active) continue;
        if(h->attackerCityId() == c->cityId()) return true;
    }
    return false;
}

void eEnemyWarshipAction::goAbroad() {
    mLeaving = true;
    const auto c = character();
    if(isAttacking()) cancelAttack();
    if(!mExit) return c->kill();
    const stdptr<eCharacter> cptr(c);
    auto& board = FightingAction::board();
    const auto a = e::make_shared<eMoveToAction>(c);
    a->setStateRelevance(eStateRelevance::terrain);
    a->setFailAction(std::make_shared<eKillCharacterFinishFail>(board, c));
    a->setFinishAction(std::make_shared<eKillCharacterFinishFail>(board, c));
    a->setFindFailAction([cptr]() {
        if(cptr) cptr->kill();
    });
    setCurrentAction(a);
    c->setActionType(eCharacterActionType::walk);
    a->start(mExit, WalkableObject::sCreateDeepWater());
}

void eEnemyWarshipAction::serializeFields(SaveArchive& ar) {
    FightingAction::serializeFields(ar);
    ar.tileField("post", board(), mPost);
    ar.tileField("exit", board(), mExit);
    ar.field("leaving", mLeaving);
    ar.field("think", mThink);
    ar.field("noRoute", mNoRoute);
}

void eEnemyWarshipAction::resumeFromSavedState() {
    if(mLeaving) goAbroad();
    else FightingAction::resumeFromSavedState();
}
