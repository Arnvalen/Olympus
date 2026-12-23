#ifndef DEV_LAUNCH_H
#define DEV_LAUNCH_H

#include <string>

class MainWindow;

struct DevLaunchOptions {
    bool fLoadRecent = false;
    bool fPerf = false;
    bool fCycleDirs = false;
    bool fWorldMap = false;
    std::string fWorldMapShotPath;
    std::string fTradeMenuShotPath;
    // --dev-city-shot <pak path> <zoom> <png>: start an adventure, save its city
    std::string fCityShotPak;
    double fCityShotZoom = 1.0;
    std::string fCityShotPath;
    std::string fCityShotStamp; // --dev-stamp <file>: build it and wait for people
    std::string fUi; // --dev-ui <name>: open this panel before the shot
    std::string fSoakPak; // --dev-soak <pak> <years>, see dev-soak.h
    int fSoakYears = 6;
    std::string fDevCityPak; // --dev-city <pak> <years> <blocks>, see dev-city.h
    int fDevCityYears = 8;
    int fDevCityBlocks = 4;
    std::string fDevCityArmy;
    std::string fDevCityShots; // --dev-shots <prefix>
    std::string fClickCity; // dev: select this city before the shot
};

void applyDevLaunchOptions(MainWindow& window,
                           const DevLaunchOptions& options);

bool saveRendererShot(MainWindow& window, const std::string& path);

#endif // DEV_LAUNCH_H
