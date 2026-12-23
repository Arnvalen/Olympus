#ifndef EENEMYWARSHIPACTION_H
#define EENEMYWARSHIPACTION_H

#include "fighting-action.h"

class eTrireme;
class SaveArchive;

// A warship escorting an invasion: hunts the city's triremes, else guards the
// landing place and shoots at whoever stands within range. It leaves by itself
// once the invasion it came with is over.
class eEnemyWarshipAction : public FightingAction {
public:
    eEnemyWarshipAction(eCharacter* const c);

    void setTiles(eTile* const post, eTile* const exit);

    bool decide() override { return true; }
    void increment(const int by) override;

    void goHome() override { goAbroad(); }
    void goAbroad() override;

    using FightingAction::beingAttacked;
    void beingAttacked(int, int) override {} // the hunt below answers
    bool allowsSelfPositioning() const override { return false; }
protected:
    void serializeFields(SaveArchive& ar) override;
    void resumeFromSavedState() override;
private:
    void think();
    bool invasionGoesOn() const;
    eTrireme* nearestTrireme() const;
    void sail(const int x, const int y, const int dist);

    eTile* mPost = nullptr;
    eTile* mExit = nullptr;
    bool mLeaving = false;
    int mThink = 0;
    int mNoRoute = 0; // time left before hunting again
    int mAimX = -1;
    int mAimY = -1;
};

#endif // EENEMYWARSHIPACTION_H
