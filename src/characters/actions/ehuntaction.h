#ifndef EHUNTACTION_H
#define EHUNTACTION_H

#include "eactionwithcomeback.h"

#include "characters/ehunter.h"

class eHuntingLodge;
class SaveArchive;

enum class eHuntActionStage {
    idle, findingResource, goingBack, waiting
};

class eHuntAction : public eActionWithComeback {
public:
    eHuntAction(eHuntingLodge* const b,
                eCharacter* const c);
    eHuntAction(eCharacter* const c);

    void increment(const int by) override;
    bool decide() override;

    eHuntActionStage stage() const { return mStage; }
    int waitRemaining() const { return mWaitRemaining; }

    // True when another hunter than `except` already stalks this animal.
    static bool sReserved(const eCharacter* const prey,
                          const eHuntAction* const except);
protected:
    void serializeFields(SaveArchive& ar) override;
    void resumeFromSavedState() override;
private:
    void rebuildCurrentStage();
    void findResourceDecision();
    void goBackDecision();
    void waitDecision();

    eHuntingLodge* mLodge = nullptr;
    eHunter* mHunter = nullptr;

    bool mNoResource = false;
    eHuntActionStage mStage = eHuntActionStage::idle;
    int mWaitRemaining = 0;
    stdptr<eCharacter> mPrey;
};

#endif // EHUNTACTION_H
