#include <SDL2/SDL.h>
#include <vector>
#include <string>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <exception>
#include <filesystem>
#include "converter.hpp"
#include "font_atlas.h"

static void DrawRect(SDL_Renderer* r, int x, int y, int w, int h, SDL_Color c, bool fill = true) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_Rect rect{ x, y, w, h };
    if (fill) SDL_RenderFillRect(r, &rect);
    else SDL_RenderDrawRect(r, &rect);
}

// Built-in bitmap font (no SDL2_ttf needed). Non-ASCII characters are drawn as '?'.
struct BitmapFont {
    SDL_Texture* tex = nullptr;
    int px = 22;
};

static SDL_Texture* CreateFontAtlas(SDL_Renderer* r) {
    static unsigned int pixels[FA_W * FA_H];
    for (int i = 0; i < FA_W * FA_H; ++i) pixels[i] = ((unsigned int)FA_DATA[i] << 24) | 0x00FFFFFFu;
    SDL_Surface* surf = SDL_CreateRGBSurfaceFrom(pixels, FA_W, FA_H, 32, FA_W * 4,
                                                 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
    if (!surf) return nullptr;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(r, surf);
    SDL_FreeSurface(surf);
    if (tex) SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    return tex;
}

static void DrawText(SDL_Renderer* r, const BitmapFont& font, const std::string& text, int x, int y, SDL_Color color) {
    if (!font.tex || text.empty()) return;
    SDL_SetTextureColorMod(font.tex, color.r, color.g, color.b);
    SDL_SetTextureAlphaMod(font.tex, color.a);
    const float sc = (float)font.px / (float)FA_SIZE;
    float pen = (float)x;
    for (size_t i = 0; i < text.size(); ++i) {
        unsigned char c = (unsigned char)text[i];
        if (c >= 0x80) {                       // UTF-8: draw one '?' per character
            if (c >= 0xC0) c = '?'; else continue;
        }
        if (c < FA_FIRST || c >= FA_FIRST + FA_COUNT) c = '?';
        int idx = c - FA_FIRST;
        SDL_Rect src{ (idx % FA_COLS) * FA_CELL_W, (idx / FA_COLS) * FA_CELL_H, FA_CELL_W, FA_CELL_H };
        SDL_Rect dst{ (int)pen - (int)(2 * sc), y, (int)(FA_CELL_W * sc + 0.5f), (int)(FA_CELL_H * sc + 0.5f) };
        SDL_RenderCopy(r, font.tex, &src, &dst);
        pen += FA_ADV[idx] * sc;
    }
}

// ---- Direct PS4 pad input ----
extern "C" {
struct OrbisUserServiceInitializeParams {
    int32_t priority;
};
int sceUserServiceInitialize(const OrbisUserServiceInitializeParams* params);
int sceUserServiceGetInitialUser(int32_t* userId);
int scePadInit(void);
int scePadOpen(int32_t userId, int32_t type, int32_t index, const void* param);
int scePadReadState(int32_t handle, void* data);
}

struct PadState {
    int32_t handle = -1;
    int32_t userId = -1;
    int lastReadRc = 0;
    uint32_t prev = 0;
    uint32_t cur = 0;
    uint32_t raw0 = 0;
    uint32_t raw8 = 0;
    Uint32 nextRepeat[4] = { 0, 0, 0, 0 };
};

static const Uint32 PAD_SYNTHETIC = 9999;   // marks events we generate ourselves

static void PushPadButton(Uint8 button) {
    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_CONTROLLERBUTTONDOWN;
    ev.cbutton.which = (int)PAD_SYNTHETIC;
    ev.cbutton.button = button;
    ev.cbutton.state = SDL_PRESSED;
    SDL_PushEvent(&ev);
}

static void PollScePad(PadState& ps) {
    if (ps.handle < 0 && ps.userId >= 0) {
        ps.handle = scePadOpen(ps.userId, 0, 0, nullptr);
    }
    if (ps.handle < 0) return;

    alignas(16) uint8_t buf[512];
    memset(buf, 0, sizeof(buf));
    ps.lastReadRc = scePadReadState(ps.handle, buf);
    if (ps.lastReadRc < 0) return;

    uint32_t v0 = 0, v8 = 0;
    memcpy(&v0, buf + 0, sizeof(uint32_t));
    memcpy(&v8, buf + 8, sizeof(uint32_t));
    ps.raw0 = v0;
    ps.raw8 = v8;

    uint32_t cur = (v0 & 0xFFFFu) ? v0 : v8;
    uint32_t pressed = cur & ~ps.prev;
    const Uint32 now = SDL_GetTicks();

    // D-Pad with auto-repeat: UP 0x10, RIGHT 0x20, DOWN 0x40, LEFT 0x80
    const uint32_t dbit[4] = { 0x10u, 0x20u, 0x40u, 0x80u };
    const Uint8 dbtn[4] = { SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
                            SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT };
    for (int i = 0; i < 4; ++i) {
        if (pressed & dbit[i]) { PushPadButton(dbtn[i]); ps.nextRepeat[i] = now + 400; }
        else if ((cur & dbit[i]) && ps.nextRepeat[i] > 0 && now >= ps.nextRepeat[i]) { PushPadButton(dbtn[i]); ps.nextRepeat[i] = now + 120; }
    }
    // L1 0x400, R1 0x800, TRIANGLE 0x1000, CIRCLE 0x2000, CROSS 0x4000, SQUARE 0x8000
    if (pressed & 0x0400u) PushPadButton(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
    if (pressed & 0x0800u) PushPadButton(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
    if (pressed & 0x1000u) PushPadButton(SDL_CONTROLLER_BUTTON_Y);
    if (pressed & 0x2000u) PushPadButton(SDL_CONTROLLER_BUTTON_B);
    if (pressed & 0x4000u) PushPadButton(SDL_CONTROLLER_BUTTON_A);
    if (pressed & 0x8000u) PushPadButton(SDL_CONTROLLER_BUTTON_X);

    ps.prev = cur;
    ps.cur = cur;
}

// Boot log: written to internal storage and (if mounted) to the USB root, so a black screen can be diagnosed.
static void Log(const char* fmt, ...) {
    const char* paths[] = { "/data/F-501/boot.log", "/mnt/usb0/F-501-boot.log" };
    for (const char* path : paths) {
        FILE* f = fopen(path, "a");
        if (!f) continue;
        va_list ap;
        va_start(ap, fmt);
        vfprintf(f, fmt, ap);
        va_end(ap);
        fputc('\n', f);
        fclose(f);
    }
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::error_code ec;
    std::filesystem::create_directories("/data/F-501", ec);
    Log("=== F-501 boot v2.0.5 ===");
    std::set_terminate([]() { Log("FATAL: uncaught C++ exception (std::terminate)"); std::abort(); });

    PadState pad;
    int rcU = -1, rcG = -1, rcI = -1;
    {
        OrbisUserServiceInitializeParams uparams{ 700 };
        rcU = sceUserServiceInitialize(&uparams);
        rcG = sceUserServiceGetInitialUser(&pad.userId);
        rcI = scePadInit();
        if (rcG >= 0) {
            pad.handle = scePadOpen(pad.userId, 0, 0, nullptr);
        }
        if (pad.handle < 0) pad.handle = scePadOpen(1, 0, 0, nullptr);
        if (pad.handle < 0) pad.handle = scePadOpen(0x10000000, 0, 0, nullptr);
        Log("pad: uInit=0x%X getU=0x%X uid=0x%X pInit=0x%X padHandle=%d",
            rcU, rcG, pad.userId, rcI, pad.handle);
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0) {
        Log("SDL_Init failed: %s", SDL_GetError());
        return -1;
    }
    Log("SDL_Init ok");

    SDL_Window* window = SDL_CreateWindow("F-501 Mod Hub & Converter",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1920, 1080, SDL_WINDOW_SHOWN);
    Log("window=%p err=%s", (void*)window, SDL_GetError());
    if (!window) return -1;

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        Log("accelerated renderer failed: %s", SDL_GetError());
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer) {
        Log("software renderer failed: %s", SDL_GetError());
        renderer = SDL_CreateRenderer(window, -1, 0);
    }
    Log("renderer=%p err=%s", (void*)renderer, SDL_GetError());
    if (!renderer) return -1;

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    SDL_Texture* fontAtlas = CreateFontAtlas(renderer);
    BitmapFont fontTitle{ fontAtlas, 30 };
    BitmapFont fontBody { fontAtlas, 22 };
    BitmapFont fontSmall{ fontAtlas, 18 };
    Log("font atlas=%p", (void*)fontAtlas);

    SDL_GameController* controller = nullptr;
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            controller = SDL_GameControllerOpen(i);
            break;
        }
    }

    Log("creating engine");
    ModConverterEngine engine;
    Log("engine ok");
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
    Log("scan done: categories=%d games=%d incoming=%d installed=%d", (int)presetCategories.size(), (int)games.size(), (int)incomingMods.size(), (int)installedMods.size());

    int activeTab = 0;
    int focusCol  = 0;
    int selectedModIdx  = 0;
    int selectedGameIdx = 0;
    int selectedInstIdx = 0;

    std::string statusBanner = "F-501 Ready | L1/R1: Tabs | D-Pad: Navigate | X: Install/Convert/Toggle | Square: Switch USB";

    bool running = true;
    SDL_Event e;

    while (running) {
        PollScePad(pad);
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
                                selectedCatIdx = (selectedCatIdx - 1 + (int)presetCategories.size()) % (int)presetCategories.size();
                                currentPresets = engine.GetPresetsForCategory(presetCategories[selectedCatIdx]);
                                selectedPresetIdx = 0;
                            } else if (focusCol == 1 && !currentPresets.empty()) {
                                selectedPresetIdx = (selectedPresetIdx - 1 + (int)currentPresets.size()) % (int)currentPresets.size();
                            }
                        } else if (activeTab == 1) {
                            if (focusCol == 0 && !incomingMods.empty())
                                selectedModIdx = (selectedModIdx - 1 + (int)incomingMods.size()) % (int)incomingMods.size();
                            else if (focusCol == 1 && !games.empty())
                                selectedGameIdx = (selectedGameIdx - 1 + (int)games.size()) % (int)games.size();
                        } else if (!installedMods.empty()) {
                            selectedInstIdx = (selectedInstIdx - 1 + (int)installedMods.size()) % (int)installedMods.size();
                        }
                        break;

                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                        if (activeTab == 0) {
                            if (focusCol == 0 && !presetCategories.empty()) {
                                selectedCatIdx = (selectedCatIdx + 1) % (int)presetCategories.size();
                                currentPresets = engine.GetPresetsForCategory(presetCategories[selectedCatIdx]);
                                selectedPresetIdx = 0;
                            } else if (focusCol == 1 && !currentPresets.empty()) {
                                selectedPresetIdx = (selectedPresetIdx + 1) % (int)currentPresets.size();
                            }
                        } else if (activeTab == 1) {
                            if (focusCol == 0 && !incomingMods.empty())
                                selectedModIdx = (selectedModIdx + 1) % (int)incomingMods.size();
                            else if (focusCol == 1 && !games.empty())
                                selectedGameIdx = (selectedGameIdx + 1) % (int)games.size();
                        } else if (!installedMods.empty()) {
                            selectedInstIdx = (selectedInstIdx + 1) % (int)installedMods.size();
                        }
                        break;

                    case SDL_CONTROLLER_BUTTON_X:
                        if (activeTab == 1) {
                            currentSourceIdx = (currentSourceIdx + 1) % (int)sourcePaths.size();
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
        {
            char dbg[160];
            snprintf(dbg, sizeof(dbg), "h=%d rc=%d cur=0x%04X r0=0x%04X r8=0x%04X",
                     pad.handle, pad.lastReadRc, pad.cur, pad.raw0 & 0xFFFFu, pad.raw8 & 0xFFFFu);
            DrawText(renderer, fontSmall, dbg, 1340, 34, { 160, 255, 160, 255 });
        }

        SDL_RenderPresent(renderer);
        static bool firstFrameLogged = false;
        if (!firstFrameLogged) { Log("first frame presented"); firstFrameLogged = true; }
        SDL_Delay(16);
    }

    if (fontAtlas) SDL_DestroyTexture(fontAtlas);
    if (controller) SDL_GameControllerClose(controller);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
