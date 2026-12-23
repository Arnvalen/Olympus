#include "eresourcecollectbuilding.h"

#include "characters/eresourcecollector.h"
#include "characters/actions/ecollectresourceaction.h"
#include "textures/game-textures.h"
#include "engine/game-board.h"
#include "numbers.h"
#include "fileIO/save-archive.h"

// A day of the original game: 51 steps, 16 days a month.
static constexpr int sOriginalDay = 656;

eResourceCollectBuilding::eResourceCollectBuilding(
        GameBoard& board,
        const eBaseTex baseTex,
        const double overlayX,
        const double overlayY,
        const eOverlays overlays,
        const int waitingOO,
        const double waitingOX,
        const double waitingOY,
        const eCharGenerator& charGen,
        const eBuildingType type,
        const stdsptr<eHasResourceObject>& hr,
        const int sw, const int sh,
        const int maxEmployees,
        const eResourceType resType,
        const eCityId cid) :
    eResourceCollectBuildingBase(board, type, sw, sh,
                                 maxEmployees, resType, cid),
    mCharGenerator(charGen),
    mTextures(GameTextures::buildings()),
    mBaseTex(baseTex), mOverlays(overlays),
    mOverlayX(overlayX), mOverlayY(overlayY),
    mWaitingOO(waitingOO),
    mWaitingOX(waitingOX), mWaitingOY(waitingOY),
    mHasRes(hr) {
    GameTextures::loadWaitingOverlay();
}

eResourceCollectBuilding::~eResourceCollectBuilding() {
    if(mCollector) mCollector->kill();
    for(const auto& c : mTeam) if(c) c->kill();
}

std::shared_ptr<Texture> eResourceCollectBuilding::getTexture(const eTileSize size) const {
    const int sizeId = static_cast<int>(size);
    return mTextures[sizeId].*mBaseTex;
}

std::vector<Overlay> eResourceCollectBuilding::
    getOverlays(const eTileSize size) const {
    std::vector<Overlay> result;
    const int sizeId = static_cast<int>(size);
    const auto& btexs = GameTextures::buildings()[sizeId];
    if(usesTeam() ? mUnits <= 0 && resource() <= 0 : mRawCount <= 0) {
        Overlay& o = result.emplace_back();
        const int wo = seed() % 2;
        const std::vector<TextureCollection>* coll;
        if(wo) {
            coll = &btexs.fWaitingOverlay0;
        } else {
            coll = &btexs.fWaitingOverlay1;
        }
        const auto& ov = (*coll)[mWaitingOO];
        const int t = textureTime();
        const int id = t % ov.size();
        o.fTex = ov.getTexture(id);
        o.fX = mWaitingOX;
        o.fY = mWaitingOY;
        result.push_back(o);
    } else if(mOverlays) {
        const auto& coll = btexs.*mOverlays;
        const int texId = textureTime() % coll.size();
        Overlay& o = result.emplace_back();
        o.fTex = coll.getTexture(texId);
        o.fX = mOverlayX;
        o.fY = mOverlayY;
    }
    if(resource() > 0) {
        const auto& texs = mTextures[sizeId];
        const TextureCollection* coll = nullptr;
        double x = -0.5;
        double y = -2;
        switch(resourceType()) {
        case eResourceType::meat:
            coll = &texs.fWaitingMeat;
            break;
        case eResourceType::cheese:
            coll = &texs.fWaitingCheese;
            break;
        case eResourceType::wheat:
            coll = &texs.fWaitingWheat;
            break;
        case eResourceType::wood:
            coll = &texs.fWaitingWood;
            x += 0.25;
            y -= 0.50;
            break;
        case eResourceType::bronze:
            coll = &texs.fWaitingBronze;
            break;
        case eResourceType::orichalc:
            x += 0.25;
            y -= 0.50;
            coll = &texs.fWaitingOrichalc;
            break;
        case eResourceType::grapes:
            coll = &texs.fWaitingGrapes;
            break;
        case eResourceType::olives:
            coll = &texs.fWaitingOlives;
            break;
        case eResourceType::armor:
            coll = &texs.fWaitingArmor;
            break;
        default: break;
        }

        if(coll) {
            const int resMax = coll->size() - 1;
            const int res = std::clamp(resource() - 1, 0, resMax);
            Overlay& resO = result.emplace_back();
            resO.fTex = coll->getTexture(res);
            resO.fX = x;
            resO.fY = y;
        }
    }
    return result;
}

void eResourceCollectBuilding::timeChanged(const int by) {
    eResourceBuildingBase::timeChanged(by);
    if(usesTeam()) {
        teamTimeChanged(by);
        return;
    }
    if(enabled()) {
        if(mRawCount > 0) {
            mProcessTime += by*effectiveness();
            if(mProcessTime > mProcessDuration) {
                mProcessTime -= mProcessDuration;
                const auto type = resourceType();
                if(type == eResourceType::silver) {
                    auto& brd = getBoard();
                    const auto pid = playerId();
                    brd.incDrachmas(pid, Numbers::sMintDrachmasPerSilver,
                                    eFinanceTarget::minedSilver);
                    trackProduced(1);
                    mRawCount--;
                } else {
                    const int c = addProduced(type, 1);
                    trackProduced(c);
                    mRawCount -= c;
                }
                if(mRawCount <= mRawCountCollect) enableSpawn();
            }
        }

        if(!mCollector && mSpawnEnabled) {
            mSpawnTime += by*effectiveness();
            if(mSpawnTime > mWaitTime) {
                mSpawnTime -= mWaitTime;
                spawn();
            }
        }
    }
}

void eResourceCollectBuilding::serializeFields(SaveArchive& ar) {
    eResourceCollectBuildingBase::serializeFields(ar);
    ar.field("collectedAction", mCollectedAction);
    ar.characterField("collector", &getBoard(), mCollector);
    ar.field("spawnEnabled", mSpawnEnabled);
    ar.field("addResource", mAddResource);
    ar.field("rawCount", mRawCount);
    ar.field("rawCountCollect", mRawCountCollect);
    ar.field("rawInc", mRawInc);
    ar.field("processDuration", mProcessDuration);
    ar.field("processTime", mProcessTime);
    ar.field("waitTime", mWaitTime);
    ar.field("spawnTime", mSpawnTime);
    if(usesTeam()) {
        ar.field("teamTime", mTeamTime, 0);
        ar.field("teamWait", mTeamWait, 0);
        ar.field("teamLeaving", mTeamLeaving, 0);
        ar.field("units", mUnits, 0);
        ar.field("mintTime", mMintTime, 0);
        for(size_t i = 0; i < mTeam.size(); i++)
            ar.characterField(("team." + std::to_string(i)).c_str(), &getBoard(), mTeam[i]);
    }
}

void eResourceCollectBuilding::setTeam(const std::array<int, 5>& byStaff, const int checkPeriod) {
    mTeamByStaff = byStaff;
    mTeamPeriod = checkPeriod;
}

int eResourceCollectBuilding::staffIndex() const {
    const double f = vacanciesFilledFraction();
    return f >= 1 ? 0 : f >= 0.75 ? 1 : f >= 0.5 ? 2 : f >= 0.25 ? 3 : 4;
}

int eResourceCollectBuilding::teamSize() const {
    const int space = 100*(maxResource() - resource()) - mUnits;
    return std::min(mTeamByStaff[staffIndex()], std::max(0, space/25));
}

void eResourceCollectBuilding::teamTimeChanged(const int by) {
    const bool silver = resourceType() == eResourceType::silver;
    if(mRawCount > 0) { // a save from before the teams
        mUnits += 100*mRawCount;
        mRawCount = 0;
    }
    if(!silver && mUnits >= 100 && resource() < maxResource()) {
        const int c = addProduced(resourceType(), 1);
        trackProduced(c);
        mUnits -= 100*c;
    }
    if(!enabled()) return;
    if(silver && mUnits >= 200) { // 17 days for two loads with a full staff
        static constexpr int sRate[5] = {6, 4, 3, 1, 0};
        mMintTime += by*sRate[staffIndex()];
        if(mMintTime >= 100*sOriginalDay) {
            mMintTime = 0;
            mUnits -= 200;
            getBoard().incDrachmas(playerId(), 2*Numbers::sMintDrachmasPerSilver,
                                   eFinanceTarget::minedSilver);
            trackProduced(2);
        }
    }

    int out = mCollector ? 1 : 0; // the only one of an older save
    for(const auto& c : mTeam) if(c) out++;
    mTeamTime += by;
    if(mTeamTime > mTeamPeriod) {
        mTeamTime = 0;
        mTeamLeaving = std::max(0, teamSize() - out);
    }
    mTeamWait = std::max(0, mTeamWait - by);
    if(mTeamLeaving <= 0 || mTeamWait > 0) return;
    mTeamLeaving--;
    if(out >= teamSize()) return;
    for(auto& c : mTeam) {
        if(c) continue;
        c = spawnCollector().get();
        mTeamWait = 200;
        break;
    }
}

bool eResourceCollectBuilding::spawn() {
    if(resource() >= maxResource()) return false;
    if(!mSpawnEnabled) return false;
    mCollector = spawnCollector().get();
    return true;
}

stdsptr<eResourceCollectorBase> eResourceCollectBuilding::spawnCollector() {
    const auto t = centerTile();
    const auto c = mCharGenerator();
    c->setBothCityIds(cityId());
    c->changeTile(t);

    const auto a = e::make_shared<eCollectResourceAction>(
                       this, c.get(), mHasRes);
    a->setAddResource(mAddResource);
    a->setCollectedAction(mCollectedAction);
    switch(resourceType()) {
    case eResourceType::silver:
    case eResourceType::bronze:
        a->setGetAtTile(false);
    default: break;
    }
    c->setAction(a);
    return c;
}

void eResourceCollectBuilding::addRaw() {
    if(usesTeam()) {
        const int percent = blessed() ? 150 : cursed() ? 50 : 100;
        mUnits += 25*percent/100;
        return;
    }
    mRawCount += mRawInc;
    if(mRawCount > mRawCountCollect) disableSpawn();
}

void eResourceCollectBuilding::setCollectedAction(const eTileActionType a) {
    mCollectedAction = a;
}
