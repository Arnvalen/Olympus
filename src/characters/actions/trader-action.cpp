#include "trader-action.h"

#include "emovetoaction.h"
#include "ewaitaction.h"
#include "fileIO/save-archive.h"
#include "buildings/epier.h"

#include <algorithm>
#include <vector>

TraderAction::TraderAction(eCharacter* const c) :
    eActionWithComeback(c, eCharActionType::traderAction) {}

bool TraderAction::decide() {
    const bool r = eActionWithComeback::decide();
    if(r) return r;

    if(mFinishedTrade || !mTradePost || mNotFound) {
        setPierLoading(false);
        const auto c = character();
        c->setActionType(eCharacterActionType::walk);
        goBack(mWalkable);
    } else if(mAtTradePost) {
        trade();
    } else {
        goToTradePost();
    }
    return true;
}

void TraderAction::serializeFields(SaveArchive& ar) {
    eActionWithComeback::serializeFields(ar);
    ar.walkableField("walkable", mWalkable);
    ar.buildingAsField("tradePost", &board(), mTradePost);
    ar.buildingField("unpackBuilding", &board(), mUnpackBuilding);
    ar.field("atTradePost", mAtTradePost);
    ar.field("finishedTrade", mFinishedTrade);
    ar.field("notFound", mNotFound);
    struct TradeEntry {
        eResourceType resource;
        int count;
    };
    auto tradeMapField = [&ar](const char* const name,
                               std::map<eResourceType, int>& values) {
        std::vector<TradeEntry> entries;
        if(ar.writing()) {
            for(const auto& v : values) {
                entries.push_back({v.first, v.second});
            }
        }
        ar.arrayField(name, entries, [](SaveArchive& itemAr,
                                        TradeEntry& entry) {
            itemAr.field("resource", entry.resource);
            itemAr.field("count", entry.count, 0);
        });
        if(ar.reading()) {
            values.clear();
            for(const auto& entry : entries) {
                values[entry.resource] = entry.count;
            }
        }
    };
    tradeMapField("bought", mBought);
    tradeMapField("sold", mSold);
}

void TraderAction::setTradePost(TradePost* const tp) {
    mTradePost = tp;
}

void TraderAction::setUnpackBuilding(eBuilding* const b) {
    mUnpackBuilding = b;
}

void TraderAction::setWalkable(const stdsptr<WalkableObject>& w) {
    mWalkable = w;
}

void TraderAction::goToTradePost() {
    const auto c = character();

    const stdptr<TraderAction> tptr(this);
    const auto fail = std::make_shared<eTA_tradeFail>(
                          board(), this);
    stdptr<eCharacter> cptr(c);
    const auto finish = std::make_shared<eTA_goToTradePostFinish>(
                            board(), this);

    const auto a = e::make_shared<eMoveToAction>(c);
    a->setStateRelevance(eStateRelevance::buildings |
                         eStateRelevance::terrain);
    a->setFailAction(fail);
    a->setFinishAction(finish);
    a->setRemoveLastTurn(true);
    a->setFindFailAction([tptr, cptr, this]() {
        if(!tptr) return;
        mNotFound = true;
    });
    a->start(mUnpackBuilding, mWalkable);
    setCurrentAction(a);
    c->setActionType(eCharacterActionType::walk);
}

void TraderAction::trade() {
    const auto c = character();

    const stdptr<TraderAction> tptr(this);
    const auto fail = std::make_shared<eTA_tradeFail>(
                          board(), this);
    const auto finish = std::make_shared<eTA_tradeFinish>(
                            board(), this);
    const auto a = e::make_shared<eWaitAction>(c);
    a->setFailAction(fail);
    a->setFinishAction(finish);
    a->setTime(141*mLastRound); // 11 of the original's 51 daily steps
    setCurrentAction(a);
    c->setActionType(eCharacterActionType::stand);
}

void TraderAction::setPierLoading(const bool b) {
    if(const auto p = dynamic_cast<ePier*>(mUnpackBuilding.get())) {
        p->setLoading(b);
    }
}

void TraderAction::tradeIncrement() {
    if(!mTradePost) return;
    // Original: eight loads each way for a caravan, twelve for a ship.
    const bool boat = mTradePost->tpType() == eTradePostType::pier;
    const int maxLoads = boat ? 12 : 8;
    const auto loads = [](const std::map<eResourceType, int>& m) {
        int result = 0;
        for(const auto& r : m) result += r.second;
        return result;
    };
    const int bought = mTradePost->buy(maxLoads - loads(mBought), mBought);
    const int sold = mTradePost->sell(maxLoads - loads(mSold), mSold);
    if(bought == 0 && sold == 0) {
        mFinishedTrade = true;
        setPierLoading(false);
    } else {
        mLastRound = std::max(bought, sold);
        setPierLoading(true);
    }
}
