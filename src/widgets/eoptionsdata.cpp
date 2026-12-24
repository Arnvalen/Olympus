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
        return uiText("Bureau", "Desktop");
    }
    if(w * 3 == h * 4) return "4:3";
    if(w * 9 == h * 16) return "16:9";
    if(w * 10 == h * 16) return "16:10";
    return uiText("Autre", "Other");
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
        return {uiText("Bureau", "Desktop")};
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
            uiText("Taille de l'interface", "UI scale"),
            {"0.75x", "1x", "1.25x", "1.5x", "1.75x", "2x"},
            static_cast<int>(settings.fUiScale),
            [window](const int v) { window->setUiScale(v); }
        },
        {
            uiText("Taille des barres", "Bar scale"),
            {"1", "2", "3", "4"},
            Settings::clampTopSidebarScale(settings.fTopSidebarScale),
            [window](const int v) { window->setTopSidebarScale(v); }
        },
        {uiText("--- Résolution ---", "--- Resolution ---"), {}, 0, nullptr}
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
        uiText("Résolution", "Resolution"),
        resolutionOptions,
        resolutionValue,
        [window, resolutionIndices](const int v) {
            if(v < 0 || v >= static_cast<int>(resolutionIndices.size())) return;
            window->setResolution(resolutionIndices[v]);
        }
    });
    displayChoices.push_back({
        uiText("Affichage", "Display"),
        {uiText("Fenêtre", "Window"), uiText("Sans bordure", "Borderless"), uiText("Plein écran", "Fullscreen")},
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
    displayChoices.push_back({uiText("--- Lissage ---", "--- Smoothing ---"), {}, 0, nullptr});
    displayChoices.push_back({
        uiText("Filtre", "Filter"),
        {uiText("Aucun", "None"), uiText("Linéaire", "Linear"), "Hermite", uiText("Cubique", "Cubic"), "Lanczos"},
        static_cast<int>(settings.fInterpolation),
        [window](const int v) { window->setInterpolation(v); }
    });
    displayChoices.push_back({
        uiText("Agrandissement", "Upscaling"),
        {uiText("Aucun", "None"), "xBRZ", "ScaleHQ", "ScaleNx", "Eagle", "xSal", "xBRZ+xSal"},
        static_cast<int>(settings.fUpscale),
        [window](const int v) { window->setUpscale(v); }
    });
    displayChoices.push_back({
        uiText("Facteur d'agrandissement", "Upscaling factor"),
        {"2x", "3x", "4x"},
        settings.fUpscaleFactor >= 4 ? 2 :
            (settings.fUpscaleFactor >= 3 ? 1 : 0),
        [window](const int v) { window->setUpscaleFactor(v == 2 ? 4 : (v == 1 ? 3 : 2)); }
    });
    std::vector<eOptionsMenu::ePage> pages = {
        {
            uiText("Général", "General"),
            uiText("Options générales", "General options"),
            {
                {
                    uiText("Vitesse de défilement", "Scroll speed"),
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
                    uiText("Pas de défilement aux bords", "Disable edge scrolling"),
                    settings.fDisableEdgeScroll,
                    [window](const bool b) {
                        window->setDisableEdgeScroll(b);
                    },
                    uiText("La souris au bord de l'écran ne fait plus défiler la carte.", "Moving the mouse to the screen edge no longer scrolls the map.")
                }
            },
            {}, // fDifficulties
            {
                {
                    eOptionsMenu::sLanguageLabel,
                    {"Français", "English"},
                    static_cast<int>(Language::current()),
                    [window](const int v) {
                        window->setLanguage(static_cast<eLanguage>(v));
                    }
                }
            }
        },
        {
            uiText("Affichage", "Display"),
            uiText("Options d'affichage", "Display options"),
            {},
            {},
            {},
            {},
            {}, // fDifficulties
            displayChoices
        },
        {
            uiText("Raccourcis", "Hotkeys"),
            uiText("Raccourcis", "Hotkeys"),
            {},
            {
                {uiText("Menu du jeu", "Game menu"), HotkeyId::gameMenu, settings.fHotkeyGameMenu,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {"Pause", HotkeyId::pause, settings.fHotkeyPause,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("--- Vitesse ---", "--- Speed ---"), HotkeyId::speedUp, settings.fHotkeySpeedUp, nullptr},
                {uiText("Accélérer le jeu", "Speed up"), HotkeyId::speedUp, settings.fHotkeySpeedUp,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Ralentir le jeu", "Slow down"), HotkeyId::speedDown, settings.fHotkeySpeedDown,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("--- Outils ---", "--- Tools ---"), HotkeyId::rotatePreview, settings.fHotkeyRotatePreview, nullptr},
                {uiText("Pivoter le bâtiment", "Rotate building"), HotkeyId::rotatePreview, settings.fHotkeyRotatePreview,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Copier le bâtiment survolé", "Copy hovered building"), HotkeyId::copyBuilding, settings.fHotkeyCopyBuilding,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Démolir", "Demolish"), HotkeyId::deleteTool, settings.fHotkeyDeleteTool,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Réparer", "Repair"), HotkeyId::repairTool, settings.fHotkeyRepairTool,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Annuler la dernière action", "Undo"), HotkeyId::undo, settings.fHotkeyUndo,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("--- Construction ---", "--- Building ---"), HotkeyId::buildRoad, settings.fHotkeyBuildRoad, nullptr},
                {uiText("Route", "Road"), HotkeyId::buildRoad, settings.fHotkeyBuildRoad,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Barrage routier", "Roadblock"), HotkeyId::buildRoadblock, settings.fHotkeyBuildRoadblock,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Bureau d'entretien", "Maintenance office"), HotkeyId::buildMaintenanceOffice, settings.fHotkeyBuildMaintenanceOffice,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Habitations communes", "Common housing"), HotkeyId::buildCommonHousing, settings.fHotkeyBuildCommonHousing,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Poste de garde", "Watchpost"), HotkeyId::buildWatchpost, settings.fHotkeyBuildWatchpost,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Modèle de quartier", "Stamp"), HotkeyId::buildStamp, settings.fHotkeyBuildStamp,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Gérer les modèles", "Stamp manager"), HotkeyId::stampManager, settings.fHotkeyStampManager,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Voir les routes", "Show roads"), HotkeyId::showRoadsOverlay, settings.fHotkeyShowRoadsOverlay,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("--- Caméra ---", "--- Camera ---"), HotkeyId::scrollLeft, settings.fHotkeyScrollLeft, nullptr},
                {uiText("Défiler à gauche", "Scroll left"), HotkeyId::scrollLeft, settings.fHotkeyScrollLeft,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Défiler à droite", "Scroll right"), HotkeyId::scrollRight, settings.fHotkeyScrollRight,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Défiler en haut", "Scroll up"), HotkeyId::scrollUp, settings.fHotkeyScrollUp,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Défiler en bas", "Scroll down"), HotkeyId::scrollDown, settings.fHotkeyScrollDown,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("--- Repères ---", "--- Bookmarks ---"), HotkeyId::bookmark1, settings.fHotkeyBookmark1, nullptr},
                {uiText("Repère 1", "Bookmark 1"), HotkeyId::bookmark1, settings.fHotkeyBookmark1,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Repère 2", "Bookmark 2"), HotkeyId::bookmark2, settings.fHotkeyBookmark2,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Repère 3", "Bookmark 3"), HotkeyId::bookmark3, settings.fHotkeyBookmark3,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Repère 4", "Bookmark 4"), HotkeyId::bookmark4, settings.fHotkeyBookmark4,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("--- Onglets ---", "--- Tabs ---"), HotkeyId::menuTab1, settings.fHotkeyMenuTab1, nullptr},
                {uiText("Onglet Population", "Population tab"), HotkeyId::menuTab1, settings.fHotkeyMenuTab1,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Onglet Agriculture", "Husbandry tab"), HotkeyId::menuTab2, settings.fHotkeyMenuTab2,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Onglet Industrie", "Industry tab"), HotkeyId::menuTab3, settings.fHotkeyMenuTab3,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Onglet Distribution", "Distribution tab"), HotkeyId::menuTab4, settings.fHotkeyMenuTab4,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Onglet Hygiène et sécurité", "Hygiene and Safety tab"), HotkeyId::menuTab5, settings.fHotkeyMenuTab5,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Onglet Administration", "Administration tab"), HotkeyId::menuTab6, settings.fHotkeyMenuTab6,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Onglet Culture", "Culture tab"), HotkeyId::menuTab7, settings.fHotkeyMenuTab7,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Onglet Mythologie", "Mythology tab"), HotkeyId::menuTab8, settings.fHotkeyMenuTab8,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Onglet Armée", "Military tab"), HotkeyId::menuTab9, settings.fHotkeyMenuTab9,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Onglet Esthétique", "Aesthetics tab"), HotkeyId::menuTab10, settings.fHotkeyMenuTab10,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }},
                {uiText("Onglet Vue générale", "Overview tab"), HotkeyId::menuTab11, settings.fHotkeyMenuTab11,
                 [window](const HotkeyId id, const SDL_Scancode key) {
                     window->setHotkey(id, key);
                 }}
            },
            {
                uiText("Pavé num. + : accélérer le jeu", "Numpad +: speed up"),
                uiText("Pavé num. - : ralentir le jeu", "Numpad -: slow down"),
                uiText("Flèches : défiler sur la carte", "Arrow keys: scroll the map"),
                uiText("Touche de repère : aller au repère", "Bookmark key: go to the bookmark"),
                uiText("Ctrl + touche de repère : placer le repère", "Ctrl + bookmark key: set the bookmark")
            }
        },
        {
            uiText("Jeu", "Game"),
            uiText("Options de jeu", "Game options"),
            {},
            {},
            {},
            {
                {
                    uiText("Entrepôts vides par défaut", "Warehouses accept nothing"),
                    settings.fWarehouseDefaultAcceptNone,
                    [window](const bool b) {
                        window->setWarehouseDefaultAcceptNone(b);
                    },
                    uiText("Un nouvel entrepôt n'accepte aucun produit par défaut.", "A new warehouse accepts no goods by default.")
                },
                {
                    uiText("Chariots de double capacité", "Double cart capacity"),
                    settings.fDoubleCartCapacity,
                    [window](const bool b) {
                        window->setDoubleCartCapacity(b);
                    },
                    uiText("Les chariots portent 8 unités au lieu de 4.", "Carts carry 8 units instead of 4.")
                },
                {
                    uiText("Agoras servies par les comptoirs", "Agoras take from trading posts"),
                    settings.fAgorasTakeFromTradingPosts,
                    [window](const bool b) {
                        window->setAgorasTakeFromTradingPosts(b);
                    },
                    uiText("Les marchands des agoras peuvent se servir dans les comptoirs commerciaux. Sinon (par défaut), ils n'utilisent que les entrepôts et les greniers.", "Agora vendors can take goods from trading posts. Otherwise (the default) they only use warehouses and granaries.")
                },
                {
                    uiText("Sauvegarde automatique annuelle", "Yearly autosave"),
                    settings.fEnableYearlyAutosaves,
                    [window](const bool b) {
                        window->setEnableYearlyAutosaves(b);
                    },
                    uiText("Sauvegarde la partie au début de chaque année.", "Saves the game at the start of every year.")
                },
                {
                    uiText("Fenêtre pour les invasions", "Popup for invasions"),
                    settings.fPopupForInvasion,
                    [window](const bool b) {
                        window->setPopupForInvasion(b);
                    },
                    uiText("Ouvre une fenêtre à chaque invasion. Sinon, le combat est automatique.", "Opens a window for every invasion. Otherwise the battle is automatic.")
                },
                {
                    uiText("Fenêtre pour les requêtes", "Popup for requests"),
                    settings.fPopupForRequests,
                    [window](const bool b) {
                        window->setPopupForRequests(b);
                    },
                    uiText("Ouvre une fenêtre à chaque requête ou don. Sinon, la réponse est reportée.", "Opens a window for every request or gift. Otherwise the answer is postponed.")
                },
                {
                    uiText("Fenêtre pour les tributs", "Popup for tributes"),
                    settings.fPopupForTributes,
                    [window](const bool b) {
                        window->setPopupForTributes(b);
                    },
                    uiText("Ouvre une fenêtre à chaque demande de tribut. Sinon, la réponse est reportée.", "Opens a window for every tribute demand. Otherwise the answer is postponed.")
                },
                {
                    uiText("Fenêtre pour les troupes", "Popup for troops"),
                    settings.fPopupForTroops,
                    [window](const bool b) {
                        window->setPopupForTroops(b);
                    },
                    uiText("Ouvre une fenêtre à chaque demande de troupes. Sinon, la réponse est reportée.", "Opens a window for every request for troops. Otherwise the answer is postponed.")
                }
            }
        },
        {
            uiText("Son", "Sound"),
            uiText("Options du son", "Sound options"),
            {
                {
                    uiText("Volume général", "Master volume"),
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
                    uiText("Musique", "Music"),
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
                    uiText("Voix", "Voices"),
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
                    uiText("Événements", "Events"),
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
                    uiText("Ambiance", "Ambience"),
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
