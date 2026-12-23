#include "eoptionsdata.h"

#include "main-window.h"
#include "settings.h"
#include "language.h"
#include "engine/game-board.h"
#include "widgets/game-widget.h"

namespace {
std::string aspectName(const eResolution& res) {
    const int w = res.width();
    const int h = res.height();
    if((w == 1138 && h == 600) ||
       (w == 1259 && h == 664) ||
       (w == 1395 && h == 736) ||
       (w == 1532 && h == 808) ||
       (w == 1668 && h == 880) ||
       (w == 1805 && h == 952) ||
       (w == 1942 && h == 1024) ||
       (w == 2078 && h == 1096) ||
       (w == 2214 && h == 1168) ||
       (w == 2493 && h == 1315)) {
        return "Bureau";
    }
    if(w * 3 == h * 4) return "4:3";
    if(w * 9 == h * 16) return "16:9";
    if(w * 10 == h * 16) return "16:10";
    return "Autre";
}

std::vector<int> resolutionIndicesForAspect(const std::string& aspect) {
    std::vector<int> result;
    for(int i = 0; i < static_cast<int>(eResolution::sResolutions.size()); i++) {
        if(aspectName(eResolution::sResolutions[i]) == aspect) {
            result.push_back(i);
        }
    }
    return result;
}

int bestResolutionForAspect(const std::string& aspect,
                            const eResolution& current) {
    const auto indices = resolutionIndicesForAspect(aspect);
    if(indices.empty()) return -1;

    int best = indices[0];
    int bestScore = 1000000000;
    for(const int i : indices) {
        const auto& res = eResolution::sResolutions[i];
        int score = std::abs(res.height() - current.height());
        if(res.uiScale() != current.uiScale()) score += 10000;
        if(score < bestScore) {
            best = i;
            bestScore = score;
        }
    }
    return best;
}

std::vector<std::string> aspectOptionsForDisplayMode(const DisplayMode mode) {
    if(mode == DisplayMode::window) {
        return {"Bureau"};
    }
    return {"4:3", "16:9", "16:10"};
}

std::string firstAllowedAspect(const std::vector<std::string>& options,
                               const std::string& currentAspect) {
    for(const auto& option : options) {
        if(option == currentAspect) return currentAspect;
    }
    if(options.empty()) return currentAspect;
    return options.front();
}

int bestResolutionForDisplayMode(const DisplayMode mode,
                                 const eResolution& current) {
    const auto options = aspectOptionsForDisplayMode(mode);
    const auto aspect = firstAllowedAspect(options, aspectName(current));
    return bestResolutionForAspect(aspect, current);
}
}

std::vector<eOptionsMenu::ePage> getOptionsPages(MainWindow* const window,
                                                 GameBoard* const board,
                                                 GameWidget* const gw) {
    const auto& settings = window->settings();
    const auto aspectOptions = aspectOptionsForDisplayMode(settings.fDisplayMode);
    const std::string currentAspect =
        firstAllowedAspect(aspectOptions, aspectName(settings.fRes));
    int aspectValue = 0;
    for(int i = 0; i < static_cast<int>(aspectOptions.size()); i++) {
        if(aspectOptions[i] == currentAspect) {
            aspectValue = i;
            break;
        }
    }

    const auto resolutionIndices = resolutionIndicesForAspect(currentAspect);
    std::vector<std::string> resolutionOptions;
    int resolutionValue = 0;
    for(int i = 0; i < static_cast<int>(resolutionIndices.size()); i++) {
        const auto globalIndex = resolutionIndices[i];
        const auto& res = eResolution::sResolutions[globalIndex];
        resolutionOptions.push_back(res.name());
        if(res == settings.fRes) resolutionValue = i;
    }
    std::vector<eOptionsMenu::eChoiceItem> displayChoices = {
        {"--- Interface ---", {}, 0, nullptr},
        {
            "Taille de l'interface",
            {"0.75x", "1x", "1.25x", "1.5x", "1.75x", "2x"},
            static_cast<int>(settings.fUiScale),
            [window](const int v) { window->setUiScale(v); }
        },
        {
            "Taille des barres",
            {"1", "2", "3", "4"},
            Settings::clampTopSidebarScale(settings.fTopSidebarScale),
            [window](const int v) { window->setTopSidebarScale(v); }
        },
        {"--- Résolution ---", {}, 0, nullptr}
    };
    if(settings.fDisplayMode != DisplayMode::window) {
        displayChoices.push_back({
            "Format",
            aspectOptions,
            aspectValue,
            [window, aspectOptions](const int v) {
                if(v < 0 || v >= static_cast<int>(aspectOptions.size())) return;
                const int resolution = bestResolutionForAspect(
                    aspectOptions[v],
                    window->settings().fRes);
                if(resolution >= 0) window->setResolution(resolution);
            }
        });
    }
    displayChoices.push_back({
        "Résolution",
        resolutionOptions,
        resolutionValue,
        [window, resolutionIndices](const int v) {
            if(v < 0 || v >= static_cast<int>(resolutionIndices.size())) return;
            window->setResolution(resolutionIndices[v]);
        }
    });
    displayChoices.push_back({
        "Affichage",
        {"Fenêtre", "Sans bordure", "Plein écran"},
        static_cast<int>(settings.fDisplayMode),
        [window](const int v) {
            const auto mode = static_cast<DisplayMode>(v);
            window->setDisplayMode(mode);
            const int resolution = bestResolutionForDisplayMode(
                mode,
                window->settings().fRes);
            if(resolution >= 0) window->setResolution(resolution);
        }
    });
    displayChoices.push_back({"--- Lissage ---", {}, 0, nullptr});
    displayChoices.push_back({
        "Filtre",
        {"Aucun", "Linéaire", "Hermite", "Cubique", "Lanczos"},
        static_cast<int>(settings.fInterpolation),
        [window](const int v) { window->setInterpolation(v); }
    });
    displayChoices.push_back({
        "Agrandissement",
        {"Aucun", "xBRZ", "ScaleHQ", "ScaleNx", "Eagle", "xSal", "xBRZ+xSal"},
        static_cast<int>(settings.fUpscale),
        [window](const int v) { window->setUpscale(v); }
    });
    displayChoices.push_back({
        "Facteur d'agrandissement",
        {"2x", "3x", "4x"},
        settings.fUpscaleFactor >= 4 ? 2 :
            (settings.fUpscaleFactor >= 3 ? 1 : 0),
        [window](const int v) { window->setUpscaleFactor(v == 2 ? 4 : (v == 1 ? 3 : 2)); }
    });
    std::vector<eOptionsMenu::ePage> pages = {
        {
            "Général",
            "Options générales",
            {
                {
                    "Vitesse de défilement",
                    Settings::sMinKeyScrollSpeed,
                    Settings::sMaxKeyScrollSpeed,
                    settings.fKeyScrollSpeed,
                    "",
                    [](const int v) {
                        return Settings::clampKeyScrollSpeed(v);
                    },
                    [window](const int speed) {
                        window->setKeyScrollSpeed(speed);
                    }
                }
            },
            {},
            {},
            {
                {
                    "Pas de défilement aux bords",
                    settings.fDisableEdgeScroll,
                    [window](const bool b) {
                        window->setDisableEdgeScroll(b);
                    },
                    "La souris au bord de l'écran ne fait plus défiler la carte."
                }
            }
        },
        {
            "Affichage",
            "Options d'affichage",
            {},
            {},
            {},
            {},
            {}, // fDifficulties
            displayChoices
        },
        {
            "Raccourcis",
            "Raccourcis",
            {},
            {
                {"Menu du jeu", HotkeyId::gameMenu, settings.fHotkeyGameMenu,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Pause", HotkeyId::pause, settings.fHotkeyPause,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"--- Vitesse ---", HotkeyId::speedUp, settings.fHotkeySpeedUp, nullptr},
                {"Accélérer le jeu", HotkeyId::speedUp, settings.fHotkeySpeedUp,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Ralentir le jeu", HotkeyId::speedDown, settings.fHotkeySpeedDown,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"--- Outils ---", HotkeyId::rotatePreview, settings.fHotkeyRotatePreview, nullptr},
                {"Pivoter le bâtiment", HotkeyId::rotatePreview, settings.fHotkeyRotatePreview,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Copier le bâtiment survolé", HotkeyId::copyBuilding, settings.fHotkeyCopyBuilding,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Démolir", HotkeyId::deleteTool, settings.fHotkeyDeleteTool,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Réparer", HotkeyId::repairTool, settings.fHotkeyRepairTool,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Annuler la dernière action", HotkeyId::undo, settings.fHotkeyUndo,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"--- Construction ---", HotkeyId::buildRoad, settings.fHotkeyBuildRoad, nullptr},
                {"Route", HotkeyId::buildRoad, settings.fHotkeyBuildRoad,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Barrage routier", HotkeyId::buildRoadblock, settings.fHotkeyBuildRoadblock,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Bureau d'entretien", HotkeyId::buildMaintenanceOffice, settings.fHotkeyBuildMaintenanceOffice,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Habitations communes", HotkeyId::buildCommonHousing, settings.fHotkeyBuildCommonHousing,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Poste de garde", HotkeyId::buildWatchpost, settings.fHotkeyBuildWatchpost,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Modèle de quartier", HotkeyId::buildStamp, settings.fHotkeyBuildStamp,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Gérer les modèles", HotkeyId::stampManager, settings.fHotkeyStampManager,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Voir les routes", HotkeyId::showRoadsOverlay, settings.fHotkeyShowRoadsOverlay,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"--- Caméra ---", HotkeyId::scrollLeft, settings.fHotkeyScrollLeft, nullptr},
                {"Défiler à gauche", HotkeyId::scrollLeft, settings.fHotkeyScrollLeft,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Défiler à droite", HotkeyId::scrollRight, settings.fHotkeyScrollRight,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Défiler en haut", HotkeyId::scrollUp, settings.fHotkeyScrollUp,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Défiler en bas", HotkeyId::scrollDown, settings.fHotkeyScrollDown,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"--- Repères ---", HotkeyId::bookmark1, settings.fHotkeyBookmark1, nullptr},
                {"Repère 1", HotkeyId::bookmark1, settings.fHotkeyBookmark1,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Repère 2", HotkeyId::bookmark2, settings.fHotkeyBookmark2,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Repère 3", HotkeyId::bookmark3, settings.fHotkeyBookmark3,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Repère 4", HotkeyId::bookmark4, settings.fHotkeyBookmark4,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"--- Onglets ---", HotkeyId::menuTab1, settings.fHotkeyMenuTab1, nullptr},
                {"Onglet Population", HotkeyId::menuTab1, settings.fHotkeyMenuTab1,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Onglet Agriculture", HotkeyId::menuTab2, settings.fHotkeyMenuTab2,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Onglet Industrie", HotkeyId::menuTab3, settings.fHotkeyMenuTab3,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Onglet Distribution", HotkeyId::menuTab4, settings.fHotkeyMenuTab4,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Onglet Hygiène et sécurité", HotkeyId::menuTab5, settings.fHotkeyMenuTab5,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Onglet Administration", HotkeyId::menuTab6, settings.fHotkeyMenuTab6,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Onglet Culture", HotkeyId::menuTab7, settings.fHotkeyMenuTab7,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Onglet Mythologie", HotkeyId::menuTab8, settings.fHotkeyMenuTab8,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Onglet Armée", HotkeyId::menuTab9, settings.fHotkeyMenuTab9,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Onglet Esthétique", HotkeyId::menuTab10, settings.fHotkeyMenuTab10,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Onglet Vue générale", HotkeyId::menuTab11, settings.fHotkeyMenuTab11,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }}
            },
            {
                "Pavé num. + : accélérer le jeu",
                "Pavé num. - : ralentir le jeu",
                "Flèches : défiler sur la carte",
                "Touche de repère : aller au repère",
                "Ctrl + touche de repère : placer le repère"
            }
        },
        {
            "Jeu",
            "Options de jeu",
            {},
            {},
            {},
            {
                {
                    "Entrepôts vides par défaut",
                    settings.fWarehouseDefaultAcceptNone,
                    [window](const bool b) {
                        window->setWarehouseDefaultAcceptNone(b);
                    },
                    "Un nouvel entrepôt n'accepte aucun produit par défaut."
                },
                {
                    "Chariots de double capacité",
                    settings.fDoubleCartCapacity,
                    [window](const bool b) {
                        window->setDoubleCartCapacity(b);
                    },
                    "Les chariots portent 8 unités au lieu de 4."
                },
                {
                    "Agoras servies par les comptoirs",
                    settings.fAgorasTakeFromTradingPosts,
                    [window](const bool b) {
                        window->setAgorasTakeFromTradingPosts(b);
                    },
                    "Les marchands des agoras peuvent se servir dans les comptoirs commerciaux. Sinon (par défaut), ils n'utilisent que les entrepôts et les greniers."
                },
                {
                    "Sauvegarde automatique annuelle",
                    settings.fEnableYearlyAutosaves,
                    [window](const bool b) {
                        window->setEnableYearlyAutosaves(b);
                    },
                    "Sauvegarde la partie au début de chaque année."
                },
                {
                    "Fenêtre pour les invasions",
                    settings.fPopupForInvasion,
                    [window](const bool b) {
                        window->setPopupForInvasion(b);
                    },
                    "Ouvre une fenêtre à chaque invasion. Sinon, le combat est automatique."
                },
                {
                    "Fenêtre pour les requêtes",
                    settings.fPopupForRequests,
                    [window](const bool b) {
                        window->setPopupForRequests(b);
                    },
                    "Ouvre une fenêtre à chaque requête ou don. Sinon, la réponse est reportée."
                },
                {
                    "Fenêtre pour les tributs",
                    settings.fPopupForTributes,
                    [window](const bool b) {
                        window->setPopupForTributes(b);
                    },
                    "Ouvre une fenêtre à chaque demande de tribut. Sinon, la réponse est reportée."
                },
                {
                    "Fenêtre pour les troupes",
                    settings.fPopupForTroops,
                    [window](const bool b) {
                        window->setPopupForTroops(b);
                    },
                    "Ouvre une fenêtre à chaque demande de troupes. Sinon, la réponse est reportée."
                }
            }
        },
        {
            "Son",
            "Options du son",
            {
                {
                    "Volume général",
                    Settings::sMinVolume,
                    Settings::sMaxVolume,
                    settings.fGeneralVolume,
                    "%",
                    [](const int v) {
                        return Settings::clampVolume(v);
                    },
                    [window](const int v) {
                        window->setGeneralVolume(v);
                    }
                },
                {
                    "Musique",
                    Settings::sMinVolume,
                    Settings::sMaxVolume,
                    settings.fMusicVolume,
                    "%",
                    [](const int v) {
                        return Settings::clampVolume(v);
                    },
                    [window](const int v) {
                        window->setMusicVolume(v);
                    }
                },
                {
                    "Voix",
                    Settings::sMinVolume,
                    Settings::sMaxVolume,
                    settings.fVoiceVolume,
                    "%",
                    [](const int v) {
                        return Settings::clampVolume(v);
                    },
                    [window](const int v) {
                        window->setVoiceVolume(v);
                    }
                },
                {
                    "Événements",
                    Settings::sMinVolume,
                    Settings::sMaxVolume,
                    settings.fEventVolume,
                    "%",
                    [](const int v) {
                        return Settings::clampVolume(v);
                    },
                    [window](const int v) {
                        window->setEventVolume(v);
                    }
                },
                {
                    "Ambiance",
                    Settings::sMinVolume,
                    Settings::sMaxVolume,
                    settings.fAmbientVolume,
                    "%",
                    [](const int v) {
                        return Settings::clampVolume(v);
                    },
                    [window](const int v) {
                        window->setAmbientVolume(v);
                    }
                }
            },
            {},
            {}
        }
    };

    if(board) {
        for(auto& page : pages) {
            if(page.fButtonLabel != "Jeu") continue;
            const auto pid = board->personPlayer();
            page.fDifficulties.push_back({
                Language::zeusText(44, 219),
                [board, pid]() { return board->difficulty(pid); },
                [board, gw](const Difficulty d) {
                    board->setDifficulty(d);
                    if(gw) gw->rebuildGameMenu();
                }
            });
        }
    }

    return pages;
}
