#include <SDL2/SDL.h>
#include <vector>
#include <string>
#include "converter.hpp"

struct TTF_Font {};

static void DrawRect(SDL_Renderer* r, int x, int y, int w, int h, SDL_Color c, bool fill = true) {
    if (!r) return;
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_Rect rect{ x, y, w, h };
    if (fill) {
        SDL_RenderFillRect(r, &rect);
    } else {
        SDL_RenderDrawRect(r, &rect);
    }
}

static void DrawText(SDL_Renderer* r, TTF_Font* font, const std::string& text, int x, int y, SDL_Color color) {
    (void)r;
    (void)font;
    (void)text;
    (void)x;
    (void)y;
    (void)color;
}

template <typename Engine, typename ModT>
static bool TryInstallMod(Engine& eng, const ModT& mod, const std::string& targetGame) {
    if constexpr (requires { eng.InstallMod(mod, targetGame); }) {
        return eng.InstallMod(mod, targetGame);
    } else if constexpr (requires { eng.InstallMod(mod); }) {
        return eng.InstallMod(mod);
    } else if constexpr (requires { eng.ConvertAndInstall(mod, targetGame); }) {
        return eng.ConvertAndInstall(mod, targetGame);
    } else {
        (void)eng;
        (void)mod;
        (void)targetGame;
        return false;
    }
}

template <typename Rec>
static std::string GetInstalledModLabel(const Rec& rec) {
    if constexpr (requires { rec.name; }) {
        return rec.name;
    } else if constexpr (requires { rec.modName; }) {
        return rec.modName;
    } else if constexpr (requires { rec.title; }) {
        return rec.title;
    } else if constexpr (requires { rec.id; }) {
        return rec.id;
    } else {
        (void)rec;
        return "Installed Mod";
    }
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0) {
        return -1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "F-501 Mod Hub & Converter",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        1920,
        1080,
        SDL_WINDOW_SHOWN
    );
    if (!window) {
        SDL_Quit();
        return -1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    TTF_Font* fontTitle = nullptr;
    TTF_Font* fontBody = nullptr;
    TTF_Font* fontSmall = nullptr;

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
    int focusCol = 0;
    int selectedModIdx = 0;
    int selectedGameIdx = 0;
    int statusMessageTimer = 0;
    std::string statusMessage = "F-501 Mod Hub Ready";

    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_CONTROLLERDEVICEADDED && !controller) {
                if (SDL_IsGameController(event.cdevice.which)) {
                    controller = SDL_GameControllerOpen(event.cdevice.which);
                }
            } else if (event.type == SDL_CONTROLLERDEVICEREMOVED && controller) {
                SDL_GameController* removed = SDL_GameControllerFromInstanceID(event.cdevice.which);
                if (removed == controller) {
                    SDL_GameControllerClose(controller);
                    controller = nullptr;
                }
            } else if (event.type == SDL_CONTROLLERBUTTONDOWN) {
                switch (event.cbutton.button) {
                    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                        activeTab = (activeTab + 2) % 3;
                        break;
                    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                        activeTab = (activeTab + 1) % 3;
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                        if (focusCol > 0) --focusCol;
                        if (!presetCategories.empty() && selectedCatIdx > 0) {
                            --selectedCatIdx;
                            currentPresets = engine.GetPresetsForCategory(presetCategories[selectedCatIdx]);
                            selectedPresetIdx = 0;
                        }
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                        ++focusCol;
                        if (!presetCategories.empty() && selectedCatIdx + 1 < static_cast<int>(presetCategories.size())) {
                            ++selectedCatIdx;
                            currentPresets = engine.GetPresetsForCategory(presetCategories[selectedCatIdx]);
                            selectedPresetIdx = 0;
                        }
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_UP:
                        if (selectedModIdx > 0) --selectedModIdx;
                        if (selectedGameIdx > 0) --selectedGameIdx;
                        if (selectedPresetIdx > 0) --selectedPresetIdx;
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                        if (!incomingMods.empty() && selectedModIdx + 1 < static_cast<int>(incomingMods.size())) {
                            ++selectedModIdx;
                        }
                        if (!games.empty() && selectedGameIdx + 1 < static_cast<int>(games.size())) {
                            ++selectedGameIdx;
                        }
                        if (!currentPresets.empty() && selectedPresetIdx + 1 < static_cast<int>(currentPresets.size())) {
                            ++selectedPresetIdx;
                        }
                        break;
                    case SDL_CONTROLLER_BUTTON_Y:
                        if (!sourcePaths.empty()) {
                            currentSourceIdx = (currentSourceIdx + 1) % static_cast<int>(sourcePaths.size());
                            incomingMods = engine.ScanIncomingMods(sourcePaths[currentSourceIdx]);
                            selectedModIdx = 0;
                            statusMessage = "Source: " + sourcePaths[currentSourceIdx];
                            statusMessageTimer = 180;
                        }
                        break;
                    case SDL_CONTROLLER_BUTTON_A:
                        if (!incomingMods.empty() && selectedModIdx < static_cast<int>(incomingMods.size())) {
                            std::string targetGame = games.empty() ? "" : games[selectedGameIdx].titleId;
                            if (TryInstallMod(engine, incomingMods[selectedModIdx], targetGame)) {
                                installedMods = engine.LoadInstalledRegistry();
                                statusMessage = "Installed mod successfully";
                            } else {
                                statusMessage = "Mod install failed";
                            }
                            statusMessageTimer = 180;
                        }
                        break;
                    case SDL_CONTROLLER_BUTTON_B:
                        running = false;
                        break;
                    default:
                        break;
                }
            }
        }

        if (statusMessageTimer > 0) {
            --statusMessageTimer;
            if (statusMessageTimer == 0) {
                statusMessage.clear();
            }
        }

        SDL_Color bgColor{ 16, 22, 38, 255 };
        SDL_Color headerColor{ 24, 34, 58, 255 };
        SDL_Color accentColor{ 0, 190, 255, 255 };
        SDL_Color cardColor{ 30, 42, 70, 255 };
        SDL_Color textColor{ 235, 242, 255, 255 };

        SDL_SetRenderDrawColor(renderer, bgColor.r, bgColor.g, bgColor.b, bgColor.a);
        SDL_RenderClear(renderer);

        DrawRect(renderer, 0, 0, 1920, 96, headerColor, true);
        DrawRect(renderer, 40 + (activeTab * 260), 22, 220, 52, accentColor, true);
        DrawText(renderer, fontTitle, "F-501 MOD HUB", 60, 34, textColor);

        DrawRect(renderer, 40, 130, 880, 860, cardColor, true);
        DrawRect(renderer, 960, 130, 920, 860, cardColor, true);

        for (size_t i = 0; i < incomingMods.size() && i < 12; ++i) {
            int rowY = 170 + static_cast<int>(i) * 60;
            bool isSelected = (static_cast<int>(i) == selectedModIdx);
            DrawRect(renderer, 60, rowY, 840, 48, isSelected ? accentColor : headerColor, isSelected);
            DrawText(renderer, fontBody, incomingMods[i].name, 76, rowY + 12, textColor);
        }

        for (size_t i = 0; i < installedMods.size() && i < 12; ++i) {
            int rowY = 170 + static_cast<int>(i) * 60;
            DrawRect(renderer, 980, rowY, 880, 48, headerColor, true);
            DrawText(renderer, fontSmall, GetInstalledModLabel(installedMods[i]), 996, rowY + 14, textColor);
        }

        if (!statusMessage.empty()) {
            DrawRect(renderer, 40, 1005, 1840, 46, headerColor, true);
            DrawText(renderer, fontBody, statusMessage, 60, 1015, textColor);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    (void)fontTitle;
    (void)fontBody;
    (void)fontSmall;

    if (controller) {
        SDL_GameControllerClose(controller);
    }
    if (renderer) {
        SDL_DestroyRenderer(renderer);
    }
    if (window) {
        SDL_DestroyWindow(window);
    }
    SDL_Quit();
    return 0;
}
