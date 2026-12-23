#include "einvasioneventwidget.h"

#include "engine/game-board.h"

#include "language.h"
#include "widgets/eswitchbutton.h"
#include "widgets/evaluebutton.h"
#include "widgets/elabeledwidget.h"

void eInvasionEventWidget::initialize(eInvasionEvent* const e) {
    const int p = padding();

    const auto hardcodedButton = new eSwitchButton(window());
    hardcodedButton->setUnderline(false);
    hardcodedButton->addValue(Language::text("hardcoded"));
    hardcodedButton->addValue(Language::text("automatic"));
    hardcodedButton->fitContent();
    hardcodedButton->setSwitchAction([this, e](const int h) {
        mHardcoded = h == 0;
        e->setHardcoded(mHardcoded);
    });
    mHardcoded = e->hardcoded();
    hardcodedButton->setValue(mHardcoded ? 0 : 1);
    addWidget(hardcodedButton);

    // escort, used when the invasion comes by sea (points 9 to 16)
    const auto warshipsL = new eLabeledWidget(window());
    const auto warshipsB = new eValueButton(window());
    warshipsB->setValueChangeAction([e](const int n) {
        e->setWarships(n);
    });
    warshipsB->initialize(0, 200);
    warshipsB->setValue(e->warships());
    warshipsL->setup(Language::text("warships") + ":", warshipsB);
    addWidget(warshipsL);

    stackVertically(p);
    fitContent();
}
