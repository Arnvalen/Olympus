#ifndef DEV_SOAK_H
#define DEV_SOAK_H

#include <string>

class MainWindow;

// Unattended reliability run: plays an adventure at full speed with a stamped
// district, forced invasions, monsters and gods, a save/load round trip, then
// every remaining episode. Prints "SOAK OK" at the end.
struct DevSoakOptions {
    std::string fPak;
    int fYears = 6;        // first episode
    int fLaterYears = 1;   // each following episode
    std::string fStamp;
    bool fEvents = true;
};

// Lets the loaded game run for some years and reports on its houses.
void startDevWatch(MainWindow& window, const int years);

void startDevSoak(MainWindow& window, const DevSoakOptions& options);

#endif // DEV_SOAK_H
