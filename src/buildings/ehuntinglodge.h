#ifndef EHUNTINGLODGE_H
#define EHUNTINGLODGE_H

#include "eresourcecollectbuildingbase.h"

#include <array>

class eHunter;
class SaveArchive;

class eHuntingLodge : public eResourceCollectBuildingBase {
public:
    eHuntingLodge(GameBoard& board, const eCityId cid);
    ~eHuntingLodge();

    std::shared_ptr<Texture> getTexture(const eTileSize size) const override;
    std::vector<Overlay> getOverlays(const eTileSize size) const override;

    void timeChanged(const int by) override;

    void addRaw() override {}
    void hunterDelivered(const eResourceType type, const int count);

    // The original lodge stops hunting at five loads of meat.
    static constexpr int sMaxStock = 5;
protected:
    void serializeFields(SaveArchive& ar) override;
private:
    bool spawn(stdptr<eHunter>& hunter);
    int allowedHunters() const;
    int spawnWaitDays() const;
    bool hasFreePrey() const;

    // Up to three hunters at full staff, as in the original.
    std::array<stdptr<eHunter>, 3> mHunters;
    double mSpawnTime = 1000000;
};

#endif // EHUNTINGLODGE_H
