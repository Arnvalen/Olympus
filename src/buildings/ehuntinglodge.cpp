#include "ehuntinglodge.h"

#include "characters/ehunter.h"
#include "textures/game-textures.h"
#include "characters/actions/ehuntaction.h"
#include "engine/game-board.h"
#include "numbers.h"
#include "fileIO/save-archive.h"

#include <algorithm>

eHuntingLodge::eHuntingLodge(GameBoard& board,
                             const eCityId cid) :
    eResourceCollectBuildingBase(board, eBuildingType::huntingLodge,
                          2, 2, 8, eResourceType::meat, cid) {
    GameTextures::loadHuntingLodge();
    setMaxResource(sMaxStock);
}

eHuntingLodge::~eHuntingLodge() {
    for(const auto& h : mHunters) {
        if(h) h->kill();
    }
}

std::shared_ptr<Texture> eHuntingLodge::getTexture(const eTileSize size) const {
    const int sizeId = static_cast<int>(size);
    return GameTextures::buildings()[sizeId].fHuntingLodge;
}

std::vector<Overlay> eHuntingLodge::getOverlays(const eTileSize size) const {
    const int sizeId = static_cast<int>(size);
    const auto& texs = GameTextures::buildings()[sizeId];
    const auto& coll = texs.fHuntingLodgeOverlay;
    const int texId = textureTime() % coll.size();
    Overlay o;
    o.fTex = coll.getTexture(texId);
    o.fX = -1.95;
    o.fY = -2.4;
    if(resource() > 0) {
        Overlay meat;
        const int res = std::clamp(resource() - 1, 0, 4);
        meat.fTex = texs.fWaitingMeat.getTexture(res);
        meat.fX = -0.5;
        meat.fY = -2;

        return std::vector<Overlay>({o, meat});
    }
    return std::vector<Overlay>({o});
}

void eHuntingLodge::timeChanged(const int by) {
    eResourceCollectBuildingBase::timeChanged(by);
    int hunters = 0;
    stdptr<eHunter>* free = nullptr;
    for(auto& h : mHunters) {
        if(h) hunters++;
        else if(!free) free = &h;
    }
    if(!free || hunters >= allowedHunters()) return;

    const double filled = vacanciesFilledFraction();
    // Blessings and curses keep speeding up or slowing down the lodge.
    const double divine = filled > 0 ? effectiveness()/filled : 0;
    mSpawnTime += by*divine;
    const int wait = spawnWaitDays()*Numbers::sHuntingLodgeWaitPeriod;
    if(mSpawnTime <= wait) return;
    mSpawnTime = 0;
    if(!hasFreePrey()) {
        setNoTarget(true);
        return;
    }
    spawn(*free);
}

// Original lodge: three hunters at full staff, two from 75%, one from 25%,
// never more than the storage can still take.
int eHuntingLodge::allowedHunters() const {
    if(!enabled() || shutDown()) return 0;
    const double filled = vacanciesFilledFraction();
    int result = 0;
    if(filled >= 1) result = 3;
    else if(filled >= 0.75) result = 2;
    else if(filled >= 0.25) result = 1;
    return std::min(result, std::max(0, sMaxStock - resource()));
}

int eHuntingLodge::spawnWaitDays() const {
    const double filled = vacanciesFilledFraction();
    if(filled >= 1) return 1;
    if(filled >= 0.75) return 4;
    if(filled >= 0.5) return 16;
    return 32;
}

bool eHuntingLodge::hasFreePrey() const {
    const auto cid = cityId();
    for(const auto c : getBoard().characters()) {
        if(!c || c->dead()) continue;
        const auto ct = c->type();
        if(ct != eCharacterType::boar &&
           ct != eCharacterType::deer) continue;
        const auto t = c->tile();
        if(!t || t->cityId() != cid) continue;
        if(!eHuntAction::sReserved(c, nullptr)) return true;
    }
    return false;
}

void eHuntingLodge::serializeFields(SaveArchive& ar) {
    eResourceCollectBuildingBase::serializeFields(ar);
    ar.field("spawnTime", mSpawnTime);
    ar.characterField("hunter", &getBoard(), mHunters[0]);
    // Older saves only knew one hunter per lodge.
    int hunters = mHunters.size();
    ar.field("hunterCount", hunters, 1);
    if(hunters > 1) ar.characterField("hunter2", &getBoard(), mHunters[1]);
    if(hunters > 2) ar.characterField("hunter3", &getBoard(), mHunters[2]);
}

void eHuntingLodge::hunterDelivered(const eResourceType type, const int count) {
    const int c = addProduced(type, count);
    trackProduced(c);
}

bool eHuntingLodge::spawn(stdptr<eHunter>& hunter) {
    const auto t = centerTile();
    const auto h = e::make_shared<eHunter>(getBoard());
    hunter = h.get();
    h->setBothCityIds(cityId());
    h->setAtlantean(atlantean());
    h->changeTile(t);
    const auto a = e::make_shared<eHuntAction>(this, h.get());
    h->setAction(a);
    return true;
}
