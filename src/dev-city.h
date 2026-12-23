#ifndef DEV_CITY_H
#define DEV_CITY_H

#include <string>

class MainWindow;

// Unattended city and army run: grows a large supplied city, then leads its
// own soldiers against two invasions and sends them to conquer a city, with
// save/load round trips in the middle. Prints "CITY OK" at the end.
struct DevCityOptions {
    std::string fPak;
    int fYears = 8;       // of peace before the first battle
    int fBlocks = 4;      // copies of the stamp
    std::string fStamp;
    std::string fArmy;    // "amazon", "ares" or "navy": who fights
    std::string fShots;   // prefix of the pictures, none if empty
};

void startDevCity(MainWindow& window, const DevCityOptions& options);

#endif // DEV_CITY_H
