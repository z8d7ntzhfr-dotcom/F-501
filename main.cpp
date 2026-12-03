#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <vector>
#include <string>
#include "converter.hpp"

static void DrawRect(SDL_Renderer* r, int x, int y, int w, int h, SDL_Color c, bool fill = true) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_Rect rect{ x, y, w, h };
    if (fill) SDL_RenderFillRect(r, &rect);
    else SDL_RenderDrawRect(r, &rect);
}

static void DrawText(SDL_Renderer* r, TTF_Font* font, const std::string& text, int x, int y, SDL_Color color) {
    if (!font || text.empty()) return;
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (!surf) return;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(r, surf);
    SDL_Rect dst{ x, y, surf->w, surf->h };
    SDL_RenderCopy(r, tex, nullptr, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
}

int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0) return -1;
    TTF_Init();

    SDL_Window* window = SDL_CreateWindow("F-501 Mod Hub & Converter",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1920, 1080, SDL_WINDOW_SHOWN);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    TTF_Font* fontTitle = TTF_OpenFont("/app0/assets/font.ttf", 30);
    TTF_Font* fontBody  = TTF_OpenFont("/app0/assets/font.ttf", 22);
    TTF_Font* fontSmall = TTF_OpenFont("/app0/assets/font.ttf", 18);

    SDL_GameController* controller = nullptr;
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            controller = SDL_GameControllerOpen(i);
            break;
        }
    }

    ModConverterEngine engine;
    std::vector<std::string> sourcePaths = { "/mnt/usb0", "/mnt/usb1", "/data/mods_in" };
    int currentSourceIdx = 0;

    auto presetCategories = engine.GetPresetGameCategories();
    int selectedCatIdx = 0;
    auto currentPresets = presetCategories.empty()
        ? std::vector<PresetMod>{}
        : engine.GetPresetsForCategory(presetCategories[selectedCatIdx]);
    int selectedPresetIdx = 0;

    auto games = engine.ScanInstalledGames();
    auto incomingMods = engine.ScanIncomingMods(sourcePaths[currentSourceIdx]);
    auto installedMods = engine.LoadInstalledRegistry();

    int activeTab = 0;
    int focusCol  = 0;
    int selectedModIdx  = 0;
    int selectedGameIdx = 0;
    int selectedInstIdx = 0;

    std::string statusBanner = "F-501 Ready | L1/R1: Tabs | D-Pad: Navigate | X: Install/Convert/Toggle | Square: Switch USB";

    bool running = true;
    SDL_Event e;

    while (running) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;

            if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                switch (e.cbutton.button) {
                    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                        activeTab = (activeTab + 2) % 3;
                        focusCol = 0;
                        installedMods = engine.LoadInstalledRegistry();
                        break;

                    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                        activeTab = (activeTab + 1) % 3;
                        focusCol = 0;
                        installedMods = engine.LoadInstalledRegistry();
                        break;

                    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                        if (activeTab == 0 || activeTab == 1) focusCol = 1 - focusCol;
                        break;

                    case SDL_CONTROLLER_BUTTON_DPAD_UP:
                        if (activeTab == 0) {
                            if (focusCol == 0 && !presetCategories.empty()) {
                                selectedCatIdx = (selectedCatIdx - 1 + presetCategories.size()) % presetCategories.size();
                                currentPresets = engine.GetPresetsForCategory(presetCategories[selectedCatIdx]);
                                selectedPresetIdx = 0;
                            } else if (focusCol == 1 && !currentPresets.empty()) {
                                selectedPresetIdx = (selectedPresetIdx - 1 + currentPresets.size()) % currentPresets.size();
                            }
                        } else if (activeTab == 1) {
                            if (focusCol == 0 && !incomingMods.empty())
                                selectedModIdx = (selectedModIdx - 1 + incomingMods.size()) % incomingMods.size();
                            else if (focusCol == 1 && !games.empty())
                                selectedGameIdx = (selectedGameIdx - 1 + games.size()) % games.size();
                        } else if (!installedMods.empty()) {
                            selectedInstIdx = (selectedInstIdx - 1 + installedMods.size()) % installedMods.size();
                        }
                        break;

                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                        if (activeTab == 0) {
                            if (focusCol == 0 && !presetCategories.empty()) {
                                selectedCatIdx = (selectedCatIdx + 1) % presetCategories.size();
                                currentPresets = engine.GetPresetsForCategory(presetCategories[selectedCatIdx]);
                                selectedPresetIdx = 0;
                            } else if (focusCol == 1 && !currentPresets.empty()) {
                                selectedPresetIdx = (selectedPresetIdx + 1) % currentPresets.size();
                            }
                        } else if (activeTab == 1) {
                            if (focusCol == 0 && !incomingMods.empty())
                                selectedModIdx = (selectedModIdx + 1) % incomingMods.size();
                            else if (focusCol == 1 && !games.empty())
                                selectedGameIdx = (selectedGameIdx + 1) % games.size();
                        } else if (!installedMods.empty()) {
                            selectedInstIdx = (selectedInstIdx + 1) % installedMods.size();
                        }
                        break;

                    case SDL_CONTROLLER_BUTTON_X:
                        if (activeTab == 1) {
                            currentSourceIdx = (currentSourceIdx + 1) % sourcePaths.size();
                            incomingMods = engine.ScanIncomingMods(sourcePaths[currentSourceIdx]);
                            selectedModIdx = 0;
                            statusBanner = "Scanning: " + sourcePaths[currentSourceIdx] +
                                           " (" + std::to_string(incomingMods.size()) + " found)";
                        }
                        break;

                    case SDL_CONTROLLER_BUTTON_A:
                        if (activeTab == 0) {
                            if (focusCol == 0) {
                                focusCol = 1;
                            } else if (!currentPresets.empty()) {
                                engine.InstallPresetMod(currentPresets[selectedPresetIdx], "AUTO", statusBanner);
                                installedMods = engine.LoadInstalledRegistry();
                            }
                        } else if (activeTab == 1) {
                            if (!incomingMods.empty() && !games.empty()) {
                                engine.ConvertAndInstall(incomingMods[selectedModIdx], games[selectedGameIdx], statusBanner);
                                installedMods = engine.LoadInstalledRegistry();
                            } else {
                                statusBanner = "Select both a PC Mod and an installed PS4 Game.";
                            }
                        } else if (!installedMods.empty()) {
                            engine.ToggleModState(installedMods[selectedInstIdx], statusBanner);
                        }
                        break;

                    case SDL_CONTROLLER_BUTTON_Y:
                        if (activeTab == 2 && !installedMods.empty()) {
                            engine.UninstallMod(installedMods[selectedInstIdx], statusBanner);
                            installedMods = engine.LoadInstalledRegistry();
                            if (selectedInstIdx >= (int)installedMods.size()) selectedInstIdx = 0;
                        }
                        break;
                }
            }
        }

        DrawRect(renderer, 0, 0, 1920, 1080, { 14, 18, 28, 255 });

        DrawRect(renderer, 0, 0, 1920, 95, { 22, 30, 48, 255 });
        DrawRect(renderer, 0, 93, 1920, 4, { 0, 185, 255, 255 });
        DrawText(renderer, fontTitle, "F-501 PS4 Mod Hub & PC Converter [F50100205 v2.0.5]", 60, 28, { 255, 255, 255, 255 });

        const char* tabTitles[3] = {
            "1. Ready PS4 Mods (GTA V, RE, ARK & More)",
            "2. PC -> PS4 Mod Converter",
            "3. Installed Mods Manager"
        };
        for (int t = 0; t < 3; ++t) {
            int tx = 60 + t * 605;
            SDL_Color bg = (activeTab == t) ? SDL_Color{ 0, 145, 225, 255 } : SDL_Color{ 30, 38, 58, 255 };
            DrawRect(renderer, tx, 118, 590, 56, bg);
            DrawText(renderer, fontBody, tabTitles[t], tx + 22, 132, { 255, 255, 255, 255 });
        }

        if (activeTab == 0) {
            DrawRect(renderer, 60, 195, 560, 760, { 20, 26, 42, 255 });
            DrawRect(renderer, 60, 195, 560, 760,
                     focusCol == 0 ? SDL_Color{ 0, 190, 255, 255 } : SDL_Color{ 48, 58, 82, 255 }, false);
            DrawText(renderer, fontBody, "Select PS4 Game:", 85, 212, { 0, 200, 255, 255 });

            for (size_t i = 0; i < presetCategories.size() && i < 10; ++i) {
                int ry = 258 + (int)i * 64;
                bool sel = ((int)i == selectedCatIdx);
                DrawRect(renderer, 80, ry, 520, 54, sel ? SDL_Color{ 0, 115, 185, 255 } : SDL_Color{ 28, 36, 54, 255 });
                DrawText(renderer, fontBody, presetCategories[i], 100, ry + 13, { 255, 255, 255, 255 });
            }

            DrawRect(renderer, 650, 195, 1210, 760, { 20, 26, 42, 255 });
            DrawRect(renderer, 650, 195, 1210, 760,
                     focusCol == 1 ? SDL_Color{ 0, 190, 255, 255 } : SDL_Color{ 48, 58, 82, 255 }, false);
            DrawText(renderer, fontBody, "Ready-to-Install PS4 Mods (Press X to Install):", 675, 212, { 0, 230, 150, 255 });

            for (size_t i = 0; i < currentPresets.size() && i < 8; ++i) {
                int ry = 258 + (int)i * 84;
                bool sel = ((int)i == selectedPresetIdx && focusCol == 1);
                DrawRect(renderer, 670, ry, 1170, 74, sel ? SDL_Color{ 0, 130, 100, 255 } : SDL_Color{ 28, 36, 54, 255 });
                DrawText(renderer, fontBody, currentPresets[i].name + "  [" + currentPresets[i].versionTag + "]", 690, ry + 10, { 255, 255, 255, 255 });
                DrawText(renderer, fontSmall, currentPresets[i].description, 690, ry + 42, { 190, 205, 225, 255 });
            }

        } else if (activeTab == 1) {
            DrawRect(renderer, 60, 195, 880, 760, { 20, 26, 42, 255 });
            DrawRect(renderer, 60, 195, 880, 760,
                     focusCol == 0 ? SDL_Color{ 0, 190, 255, 255 } : SDL_Color{ 48, 58, 82, 255 }, false);
            DrawText(renderer, fontBody, "PC Mods Source: " + sourcePaths[currentSourceIdx] + " [Square: Switch]", 85, 212, { 0, 200, 255, 255 });

            for (size_t i = 0; i < incomingMods.size() && i < 10; ++i) {
                int ry = 258 + (int)i * 64;
                bool sel = ((int)i == selectedModIdx);
                DrawRect(renderer, 80, ry, 840, 54, sel ? SDL_Color{ 0, 115, 185, 255 } : SDL_Color{ 28, 36, 54, 255 });
                DrawText(renderer, fontBody, incomingMods[i].name + " (" + engine.EngineTypeToString(incomingMods[i].engine) + ")", 98, ry + 13, { 255, 255, 255, 255 });
            }

            DrawRect(renderer, 980, 195, 880, 760, { 20, 26, 42, 255 });
            DrawRect(renderer, 980, 195, 880, 760,
                     focusCol == 1 ? SDL_Color{ 0, 190, 255, 255 } : SDL_Color{ 48, 58, 82, 255 }, false);
            DrawText(renderer, fontBody, "Target Installed PS4 Game:", 1005, 212, { 0, 230, 150, 255 });

            for (size_t i = 0; i < games.size() && i < 10; ++i) {
                int ry = 258 + (int)i * 64;
                bool sel = ((int)i == selectedGameIdx);
                DrawRect(renderer, 1000, ry, 840, 54, sel ? SDL_Color{ 0, 140, 105, 255 } : SDL_Color{ 28, 36, 54, 255 });
                DrawText(renderer, fontBody, games[i].displayName, 1018, ry + 13, { 255, 255, 255, 255 });
            }

        } else {
            DrawRect(renderer, 60, 195, 1800, 760, { 20, 26, 42, 255 });
            DrawText(renderer, fontBody, "Installed PS4 Mods (X: Enable/Disable | Triangle: Uninstall & Restore Backup):", 85, 212, { 0, 200, 255, 255 });

            for (size_t i = 0; i < installedMods.size() && i < 10; ++i) {
                int ry = 258 + (int)i * 64;
                bool sel = ((int)i == selectedInstIdx);
                DrawRect(renderer, 80, ry, 1760, 54, sel ? SDL_Color{ 0, 115, 185, 255 } : SDL_Color{ 28, 36, 54, 255 });
                DrawText(renderer, fontBody, "[" + installedMods[i].targetTitleId + "]  " + installedMods[i].modName, 100, ry + 13, { 255, 255, 255, 255 });

                SDL_Color badge = installedMods[i].enabled ? SDL_Color{ 30, 175, 95, 255 } : SDL_Color{ 185, 55, 55, 255 };
                DrawRect(renderer, 1680, ry + 9, 140, 36, badge);
                DrawText(renderer, fontSmall, installedMods[i].enabled ? "ACTIVE" : "DISABLED", 1705, ry + 15, { 255, 255, 255, 255 });
            }
        }

        DrawRect(renderer, 0, 985, 1920, 95, { 20, 26, 42, 255 });
        DrawText(renderer, fontBody, statusBanner, 60, 1015, { 255, 230, 120, 255 });

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    if (fontTitle) TTF_CloseFont(fontTitle);
    if (fontBody)  TTF_CloseFont(fontBody);
    if (fontSmall) TTF_CloseFont(fontSmall);
    if (controller) SDL_GameControllerClose(controller);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
    return 0;
}
