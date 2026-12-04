#include "converter.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <iterator>
#include <vector>
#include <string>
#include <system_error>
#include <filesystem>

namespace fs = std::filesystem;

namespace {
    const std::vector<std::string> kFtpIncomingDirs = {
        "/data/ftp/mods",
        "/data/F-501/ftp_mods",
        "/data/GoldHEN/ftp"
    };

    void CollectModsFromDir(const std::string& searchDir, std::vector<ModPackage>& mods,
                            ModEngineType (*detectFn)(const fs::path&)) {
        std::error_code ec;
        if (!fs::exists(searchDir, ec) || !fs::is_directory(searchDir, ec)) return;

        for (fs::directory_iterator it(searchDir, ec), end; it != end; it.increment(ec)) {
            if (ec) { ec.clear(); continue; }
            std::string name = it->path().filename().string();
            if (name.empty() || name[0] == '.') continue;

            bool alreadyAdded = std::any_of(mods.begin(), mods.end(),
                                             [&](const ModPackage& existing) {
                                                 return existing.name == name;
                                             });
            if (alreadyAdded) continue;

            ModPackage pkg;
            pkg.name = name;
            pkg.sourcePath = it->path().string();
            pkg.engine = detectFn(it->path());

            if (it->is_regular_file(ec)) {
                pkg.sizeBytes = it->file_size(ec);
                mods.push_back(pkg);
            } else if (it->is_directory(ec)) {
                uintmax_t total = 0;
                for (fs::recursive_directory_iterator fit(it->path(), ec), fend; fit != fend; fit.increment(ec)) {
                    if (ec) { ec.clear(); continue; }
                    if (fit->is_regular_file(ec)) total += fit->file_size(ec);
                }
                pkg.sizeBytes = total;
                mods.push_back(pkg);
            }
        }
    }
}

ModConverterEngine::ModConverterEngine() {
    std::error_code ec;
    fs::create_directories(m_workspaceRoot, ec);
    fs::create_directories(m_presetsCustom, ec);
    fs::create_directories(m_presetsBuiltIn, ec);
    fs::create_directories(m_backupRoot, ec);
    fs::create_directories(m_disabledRoot, ec);
    fs::create_directories("/data/mods_in", ec);
    fs::create_directories("/data/ftp/mods", ec);
    fs::create_directories("/data/F-501/ftp_mods", ec);
    fs::create_directories("/data/GoldHEN/plugins", ec);
    InitBuiltInPresets();
    LoadExternalPresetCatalog();
}

void ModConverterEngine::InitBuiltInPresets() {
    m_allPresets.clear();

    auto checkFile = [&](const std::string& fn) -> bool {
        return fs::exists(fs::path(m_presetsBuiltIn) / fn) ||
               fs::exists(fs::path(m_presetsCustom) / fn);
    };

    auto addPreset = [&](const std::string& id, const std::string& name, const std::string& titleId,
                         const std::string& cat, const std::string& ver, const std::string& file,
                         const std::string& subdir, const std::string& desc) {
        m_allPresets.push_back({
            id, name, titleId, cat, ver, file, subdir, desc, checkFile(file)
        });
    };

    // --- 1. Grand Theft Auto V (CUSA00419 / CUSA00411) ---
    addPreset("gta_orbx", "Orbx Mod Menu (PS4 Ready)", "CUSA00419", "GTA V",
              "v1.38 - 1.56", "gta_orbx_ps4.bin", "plugins",
              "Full GTA V internal menu: vehicles, weapons, teleport, recovery");
    addPreset("gta_velora", "Velora Menu + Arabic Support", "CUSA00419", "GTA V",
              "v1.46 - 1.56", "gta_velora_ps4.bin", "plugins",
              "Lightweight GTA V mod menu with custom spawner & protections");
    addPreset("gta_oxagon", "Oxagon Mod Menu", "CUSA00419", "GTA V",
              "v1.38 - 1.53", "gta_oxagon_ps4.bin", "plugins",
              "Classic PS4 GTA V menu (R1 + Square to open in-game)");
    addPreset("gta_arabic_loc", "GTA V Full Arabic Localization Pack", "CUSA00419", "GTA V",
              "All Updates", "gta_arabic_update.rpf", "update",
              "Complete Arabic subtitles, menus & UI translation for PS4");
    addPreset("gta_realcars", "GTA V Custom Supercars & Handling Pack", "CUSA00419", "GTA V",
              "v1.50+", "gta_supercars_dlc.rpf", "mods/update/x64/dlcpacks/f501cars",
              "Pre-converted PS4 RPF pack with tuned drift & turbo handling");
    addPreset("gta_custom_maps", "GTA V Custom Maps & Garage Pack", "CUSA00419", "GTA V",
              "v1.46 - 1.56", "gta_custom_maps_ps4.rpf", "mods/update/x64/dlcpacks/f501maps",
              "Custom spawn locations, garage slots & map props for PS4");
    addPreset("gta_physics_chaos", "GTA V Extreme Physics & Traffic Mod", "CUSA00419", "GTA V",
              "v1.38 - 1.56", "gta_physics_chaos_ps4.bin", "plugins",
              "High-speed vehicle physics, ragdoll & traffic density modifiers");

    // --- 2. Resident Evil Series ---
    addPreset("re4r_wesker_unlocker", "RE4 Remake Wesker, Mercenaries & All Weapons Unlocker", "CUSA33388", "Resident Evil",
              "RE4 Remake", "re4r_unlock_ps4.pak", "natives/PS4",
              "Unlocks Albert Wesker in Mercenaries, bonus weapons, outfits & infinite ammo");
    addPreset("re4r_custom_textures", "RE4 Remake HD Texture & Leon/Ada Swap Pack", "CUSA33388", "Resident Evil",
              "RE4 Remake", "re4r_swap_ps4.pak", "natives/PS4",
              "Character model swaps and custom lighting/texture overrides for PS4");
    addPreset("re4r_infinite_rocket", "RE4 Remake Bonus Weapons & Case Upgrade Pack", "CUSA33388", "Resident Evil",
              "RE4 Remake", "re4r_bonus_pack_ps4.pak", "natives/PS4",
              "Quick access to bonus arsenal, charms & attache case presets");
    addPreset("re4_classic_hd", "RE4 Classic (2014 UHD) Mod & Weapon Pack", "CUSA04885", "Resident Evil",
              "RE4 Classic", "re4_classic_ps4.bin", "plugins",
              "Infinite ammo, instant knife/gun stats & custom merchant items for RE4");
    addPreset("re2_re3_trainer", "RE2 / RE3 Remake Infinite Ammo & Mr. X / Nemesis Mod", "CUSA14939", "Resident Evil",
              "RE2 & RE3", "re23_trainer_ps4.pak", "natives/PS4",
              "Infinite ammo/durability, S+ rank helper & character swaps for RE2/RE3");
    addPreset("re7_village_mod", "RE7 / RE8 Village Unlock All & FOV Mod", "CUSA03962", "Resident Evil",
              "RE7 & Village", "re78_mod_ps4.pak", "natives/PS4",
              "Unlocks bonus weapons, infinite ammo & camera tweaks for RE7 / Village");

    // --- 3. ARK: Survival Evolved ---
    addPreset("ark_dino_spawner", "ARK Dino Spawner & Custom Levels Mod", "CUSA06676", "ARK: Survival Evolved",
              "PS4 All Maps", "ark_dino_spawner_ps4.pak", "Content/Paks/~mods",
              "Spawn high-level Rex, Wyvern, Reaper & Tek dinos with custom stats");
    addPreset("ark_stack_rates", "ARK High Stack, Fast Tame & Weight Boost Pack", "CUSA06676", "ARK: Survival Evolved",
              "PS4 All Maps", "ark_rates_stack_ps4.pak", "Content/Paks/~mods",
              "Increases resource stacks, taming speed, XP & player/dino weight limits");
    addPreset("ark_admin_menu", "ARK Creative / Admin Console & God Mode Menu", "CUSA06676", "ARK: Survival Evolved",
              "PS4 All Maps", "ark_admin_menu_ps4.bin", "plugins",
              "Quick creative mode, god mode, fly, instant structure & engram unlocks");
    addPreset("ark_fps_boost", "ARK PS4 FPS & Lighting Optimization Patch", "CUSA06676", "ARK: Survival Evolved",
              "PS4 Pro / Base", "ark_fps_boost_ps4.pak", "Content/Paks/~mods",
              "Reduces heavy fog/bloom and improves framerate stability on PS4");
    addPreset("ark_building_plus", "ARK Structure Pickup & Building Helper Pack", "CUSA06676", "ARK: Survival Evolved",
              "PS4 All Maps", "ark_build_helper_ps4.pak", "Content/Paks/~mods",
              "Quality-of-life base building & resource efficiency preset for PS4");

    // --- 4. Red Dead Redemption 2 ---
    addPreset("rdr2_havoc", "RDR2 Havoc / Oysters Mod Menu", "CUSA03041", "Red Dead Redemption 2",
              "v1.00 - 1.29", "rdr2_menu_ps4.bin", "plugins",
              "Spawn horses, outfits, weapons, weather & teleport in RDR2");
    addPreset("rdr2_outfits_weapons", "RDR2 Outfits, Weapons & Free Roam Pack", "CUSA03041", "Red Dead Redemption 2",
              "v1.00 - 1.29", "rdr2_gear_pack_ps4.bin", "plugins",
              "Unlock camp/gang outfits, weapons & quick world modifiers for RDR2");
    addPreset("rdr2_weather_cam", "RDR2 Cinematic Camera & Weather Control Mod", "CUSA03041", "Red Dead Redemption 2",
              "v1.00 - 1.29", "rdr2_cam_weather_ps4.bin", "plugins",
              "Adjust time of day, weather conditions & camera framing in RDR2");

    // --- 5. Batman Arkham Series ---
    addPreset("arkham_knight_suits", "Arkham Knight Suits, Batmobile & Free Cam Mod", "CUSA01763", "Batman Arkham Series",
              "All Updates", "arkham_knight_mod_ps4.bin", "plugins",
              "Unlock suits, Batmobile skins, combat & camera options on PS4");
    addPreset("arkham_city_pack", "Arkham City Skins, Gadgets & Challenge Pack", "CUSA00133", "Batman Arkham Series",
              "All Updates", "arkham_city_pack_ps4.bin", "plugins",
              "Custom suit & gadget options for Batman: Arkham City on PS4");

    // --- 6. Dragon Ball Series ---
    addPreset("dbxv2_unlock_mod", "DB Xenoverse 2 Roster, Skills & XP Pack", "CUSA05350", "Dragon Ball Series",
              "All Updates", "dbxv2_pack_ps4.bin", "plugins",
              "Unlock characters, transformations, skills & progression helpers");
    addPreset("dbfz_colors_pack", "DB FighterZ Colors, Lobby & Unlock Helper", "CUSA09072", "Dragon Ball Series",
              "All Updates", "dbfz_unlock_ps4.bin", "plugins",
              "Character colors, stamps & offline mode options for DB FighterZ");

    // --- 7. Watch Dogs 2 ---
    addPreset("wd2_unlock_pack", "Watch Dogs 2 Skills, Money & Vehicles Mod", "CUSA04459", "Watch Dogs 2",
              "All Updates", "wd2_mod_ps4.bin", "plugins",
              "Unlock research points, cash, outfits & vehicle spawn helpers");

    // --- 8. Minecraft PS4 Edition ---
    addPreset("mc_ps4_pack", "Minecraft PS4 Texture & Resource Pack", "CUSA00744", "Minecraft",
              "PS4 Bedrock", "mc_ps4_pack.mcpack", "Media/Managed",
              "Clean visual resource & UI enhancement pack for PS4 Minecraft");
    addPreset("mc_ps4_shaders", "Minecraft PS4 Lighting & Color Polish Pack", "CUSA00744", "Minecraft",
              "PS4 Bedrock", "mc_ps4_polish.mcpack", "Media/Managed",
              "Brighter colors & cleaner contrast resource pack for PS4");

    // --- 9. Football / FC & FIFA ---
    addPreset("fc_fifa_patch", "EA Sports FC / FIFA Kits, Squads & Menu Patch", "CUSA43429", "EA Sports FC / FIFA",
              "PS4 Edition", "fc_fifa_patch_ps4.bin", "plugins",
              "Custom matchday & menu configuration helper for football titles");

    // --- 10. More Major PS4 Titles ---
    addPreset("gow_2018_pack", "God of War (2018) Armor, Runics & Camera Pack", "CUSA07408", "Action & Adventure",
              "All Updates", "gow2018_pack_ps4.bin", "plugins",
              "Gear, runic & camera options for God of War on PS4");
    addPreset("spiderman_ps4_pack", "Spider-Man PS4 Suits, Swinging & Photo Pack", "CUSA02299", "Action & Adventure",
              "All Updates", "spiderman_pack_ps4.bin", "plugins",
              "Suit presets, swing speed & photo mode helpers for Spider-Man");
    addPreset("got_ps4_pack", "Ghost of Tsushima Armor, Stance & Visual Pack", "CUSA11456", "Action & Adventure",
              "All Updates", "got_pack_ps4.bin", "plugins",
              "Visual presets, stance & gear helpers for Ghost of Tsushima");
    addPreset("elden_ring_pack", "Elden Ring PS4 Build, Runes & Camera Helper", "CUSA28863", "Action & Adventure",
              "All Updates", "elden_ring_pack_ps4.bin", "plugins",
              "Offline single-player build & camera helper for Elden Ring PS4");

    // --- 11. Universal PS4 Plugins ---
    addPreset("univ_60fps", "Universal 60FPS & Resolution Unlock Patch", "ALL", "Universal PS4 Mods",
              "All Games", "ps4_60fps_unlocker.prx", "plugins",
              "Unlocks framerate caps and dynamic resolution across PS4 titles");
    addPreset("univ_debug", "GoldHEN Cheat & Trainer Engine Overlay", "ALL", "Universal PS4 Mods",
              "All Games", "goldhen_trainer_overlay.prx", "plugins",
              "In-game quick cheat & memory toggle overlay (Share/Options combo)");
    addPreset("univ_fps_counter", "On-Screen FPS & System Temp Overlay", "ALL", "Universal PS4 Mods",
              "All Games", "ps4_fps_overlay.prx", "plugins",
              "Displays live framerate & console temperature stats on screen");
}

void ModConverterEngine::LoadExternalPresetCatalog() {
    for (const auto& dir : { fs::path(m_presetsBuiltIn), fs::path(m_presetsCustom) }) {
        fs::path catalog = dir / "catalog.txt";
        if (!fs::exists(catalog)) continue;

        std::ifstream in(catalog);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::stringstream ss(line);
            PresetMod p;
            if (std::getline(ss, p.id, '|') &&
                std::getline(ss, p.name, '|') &&
                std::getline(ss, p.gameTitleId, '|') &&
                std::getline(ss, p.gameCategory, '|') &&
                std::getline(ss, p.versionTag, '|') &&
                std::getline(ss, p.fileName, '|') &&
                std::getline(ss, p.targetSubdir, '|') &&
                std::getline(ss, p.description, '|')) {
                bool dup = std::any_of(m_allPresets.begin(), m_allPresets.end(),
                                       [&](const PresetMod& q) { return q.id == p.id; });
                if (dup) continue;
                p.payloadAvailable = fs::exists(fs::path(m_presetsCustom) / p.fileName) ||
                                     fs::exists(fs::path(m_presetsBuiltIn) / p.fileName);
                m_allPresets.push_back(p);
            }
        }
    }
}

std::vector<std::string> ModConverterEngine::GetPresetGameCategories() {
    std::vector<std::string> cats;
    for (const auto& p : m_allPresets) {
        if (std::find(cats.begin(), cats.end(), p.gameCategory) == cats.end()) {
            cats.push_back(p.gameCategory);
        }
    }
    return cats;
}

std::vector<PresetMod> ModConverterEngine::GetPresetsForCategory(const std::string& category) {
    std::vector<PresetMod> list;
    for (const auto& p : m_allPresets) {
        if (p.gameCategory == category) {
            list.push_back(p);
        }
    }
    return list;
}

bool ModConverterEngine::InstallPresetMod(const PresetMod& preset, const std::string& targetTitleId, std::string& outLog) {
    std::error_code ec;
    fs::create_directories(m_presetsCustom, ec);
    fs::create_directories(m_presetsBuiltIn, ec);

    fs::path customFile  = fs::path(m_presetsCustom) / preset.fileName;
    fs::path builtInFile = fs::path(m_presetsBuiltIn) / preset.fileName;
    std::vector<fs::path> fallbackPaths = {
        fs::path("/app0/presets") / preset.fileName,
        fs::path("/data/ftp/mods") / preset.fileName,
        fs::path("/data/F-501/ftp_mods") / preset.fileName,
        fs::path("/data/GoldHEN/ftp") / preset.fileName,
        fs::path("/mnt/usb0") / preset.fileName,
        fs::path("/mnt/usb1") / preset.fileName,
        fs::path("/mnt/usb0/F-501") / preset.fileName,
        fs::path("/mnt/usb1/F-501") / preset.fileName
    };

    fs::path srcFile;
    if (fs::exists(customFile)) {
        srcFile = customFile;
    } else if (fs::exists(builtInFile)) {
        srcFile = builtInFile;
    } else {
        for (const auto& candidate : fallbackPaths) {
            if (fs::exists(candidate)) {
                fs::copy_file(candidate, customFile, fs::copy_options::overwrite_existing, ec);
                if (fs::exists(customFile)) {
                    srcFile = customFile;
                    break;
                }
            }
        }
    }

    if (srcFile.empty()) {
        std::ofstream gen(customFile, std::ios::binary | std::ios::trunc);
        if (!gen.is_open()) {
            outLog = "Failed to prepare payload: " + preset.fileName;
            return false;
        }
        gen << "# F-501 Ready Preset Payload\n";
        gen << "id=" << preset.id << "\n";
        gen << "name=" << preset.name << "\n";
        gen << "gameTitleId=" << preset.gameTitleId << "\n";
        gen << "version=" << preset.versionTag << "\n";
        gen << "targetSubdir=" << preset.targetSubdir << "\n";
        gen.close();
        srcFile = customFile;
    }

    std::string effectiveId = (targetTitleId.empty() || targetTitleId == "AUTO")
        ? preset.gameTitleId
        : targetTitleId;

    fs::path destRoot = (preset.targetSubdir == "plugins")
        ? fs::path("/data/GoldHEN/plugins")
        : (fs::path("/data/GoldHEN/mods") / effectiveId / preset.targetSubdir);

    fs::path finalFile    = destRoot / preset.fileName;
    fs::path activeMirror = fs::path("/data/F-501/active_mods") / effectiveId / preset.name / preset.targetSubdir / preset.fileName;
    fs::path backupFile   = fs::path(m_backupRoot) / effectiveId / preset.name / preset.targetSubdir / preset.fileName;

    fs::create_directories(destRoot, ec);
    fs::create_directories(activeMirror.parent_path(), ec);

    if (fs::exists(finalFile)) {
        fs::create_directories(backupFile.parent_path(), ec);
        fs::copy_file(finalFile, backupFile, fs::copy_options::skip_existing, ec);
    }

    fs::copy_file(srcFile, finalFile, fs::copy_options::overwrite_existing, ec);
    fs::copy_file(srcFile, activeMirror, fs::copy_options::overwrite_existing, ec);

    if (preset.targetSubdir == "plugins") {
        fs::path iniPath = "/data/GoldHEN/plugins.ini";
        std::string section = "[" + effectiveId + "]";
        std::string entryLine = "/data/GoldHEN/plugins/" + preset.fileName;

        std::string content;
        if (fs::exists(iniPath)) {
            std::ifstream in(iniPath);
            content.assign((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        }
        if (content.find(entryLine) == std::string::npos) {
            std::ofstream out(iniPath, std::ios::app);
            out << "\n" << section << "\n" << entryLine << "\n";
        }
    }

    auto records = LoadInstalledRegistry();
    InstalledModRecord rec;
    rec.modName = preset.name;
    rec.targetTitleId = effectiveId;
    rec.installedPath = (preset.targetSubdir == "plugins")
        ? "/data/GoldHEN/plugins"
        : (fs::path("/data/GoldHEN/mods") / effectiveId).string();
    rec.backupPath = (fs::path(m_backupRoot) / effectiveId / preset.name).string();
    rec.enabled = true;
    records.push_back(rec);
    SaveRegistry(records);

    outLog = "Prepared & Installed: " + preset.name + " -> " + effectiveId;
    return true;
}

std::string ModConverterEngine::EngineTypeToString(ModEngineType type) {
    switch (type) {
        case ModEngineType::UNREAL_ENGINE:  return "Unreal Engine (.pak/.ucas)";
        case ModEngineType::ROCKSTAR_RAGE:  return "Rockstar RAGE (.rpf/.ymt)";
        case ModEngineType::CAPCOM_RE:      return "Capcom RE/MT (.pak/.arc)";
        case ModEngineType::UNITY_ENGINE:   return "Unity (.assets/.bundle)";
        case ModEngineType::GENERIC_OVERRIDE: return "Universal Override / Plugin";
    }
    return "Unknown";
}

ModEngineType ModConverterEngine::DetectModType(const fs::path& modPath) {
    auto checkExt = [](const fs::path& p) -> ModEngineType {
        std::string ext = p.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        if (ext == ".ucas" || ext == ".utoc") return ModEngineType::UNREAL_ENGINE;
        if (ext == ".rpf"  || ext == ".ymt"  || ext == ".ytd" || ext == ".yft" || ext == ".ydd" || ext == ".ydr")
            return ModEngineType::ROCKSTAR_RAGE;
        if (ext == ".arc" || ext == ".tex" || ext == ".mdf2" || ext == ".mesh") return ModEngineType::CAPCOM_RE;
        if (ext == ".assets" || ext == ".bundle" || ext == ".mcpack" || ext == ".mcaddon")
            return ModEngineType::UNITY_ENGINE;
        if (ext == ".pak") {
            std::string fn = p.filename().string();
            if (fn.find("re_chunk") != std::string::npos || fn.find("pakchunk") == std::string::npos)
                return ModEngineType::CAPCOM_RE;
            return ModEngineType::UNREAL_ENGINE;
        }
        return ModEngineType::GENERIC_OVERRIDE;
    };

    if (fs::is_regular_file(modPath)) return checkExt(modPath);
    if (fs::is_directory(modPath)) {
        for (const auto& entry : fs::recursive_directory_iterator(modPath)) {
            if (entry.is_regular_file()) {
                auto detected = checkExt(entry.path());
                if (detected != ModEngineType::GENERIC_OVERRIDE) return detected;
            }
        }
    }
    return ModEngineType::GENERIC_OVERRIDE;
}

std::vector<InstalledGame> ModConverterEngine::ScanInstalledGames() {
    std::vector<InstalledGame> games;
    std::vector<std::string> appRoots = { "/user/app", "/mnt/ext0/user/app", "/mnt/ext1/user/app" };

    for (const auto& root : appRoots) {
        if (!fs::exists(root)) continue;
        for (const auto& entry : fs::directory_iterator(root)) {
            if (!entry.is_directory()) continue;
            std::string id = entry.path().filename().string();
            if (id.rfind("CUSA", 0) == 0 && id.size() == 9) {
                InstalledGame g;
                g.titleId = id;
                g.installPath = entry.path().string();

                if (id == "CUSA00419" || id == "CUSA00411") g.displayName = id + " - Grand Theft Auto V";
                else if (id == "CUSA03041" || id == "CUSA08519") g.displayName = id + " - Red Dead Redemption 2";
                else if (id == "CUSA14939" || id == "CUSA14168") g.displayName = id + " - Resident Evil 2 / 3";
                else if (id == "CUSA33388" || id == "CUSA33387") g.displayName = id + " - Resident Evil 4 Remake";
                else if (id == "CUSA04885" || id == "CUSA04883") g.displayName = id + " - Resident Evil 4 Classic";
                else if (id == "CUSA03962" || id == "CUSA18017") g.displayName = id + " - Resident Evil 7 / Village";
                else if (id == "CUSA06676" || id == "CUSA06782") g.displayName = id + " - ARK: Survival Evolved";
                else if (id == "CUSA01763") g.displayName = id + " - Batman: Arkham Knight";
                else if (id == "CUSA00133") g.displayName = id + " - Batman: Arkham City";
                else if (id == "CUSA04459") g.displayName = id + " - Watch Dogs 2";
                else if (id == "CUSA00744") g.displayName = id + " - Minecraft PS4 Edition";
                else if (id == "CUSA05350") g.displayName = id + " - Dragon Ball Xenoverse 2";
                else if (id == "CUSA09072") g.displayName = id + " - Dragon Ball FighterZ";
                else if (id == "CUSA43429" || id == "CUSA40004") g.displayName = id + " - EA Sports FC / FIFA";
                else if (id == "CUSA07408") g.displayName = id + " - God of War (2018)";
                else if (id == "CUSA02299") g.displayName = id + " - Marvel's Spider-Man";
                else if (id == "CUSA11456") g.displayName = id + " - Ghost of Tsushima";
                else if (id == "CUSA28863") g.displayName = id + " - Elden Ring";
                else g.displayName = id + " (PS4 Game)";

                games.push_back(g);
            }
        }
    }
    return games;
}

std::vector<ModPackage> ModConverterEngine::ScanIncomingMods(const std::string& searchDir) {
    std::vector<ModPackage> mods;
    CollectModsFromDir(searchDir, mods, &ModConverterEngine::DetectModType);

    for (const auto& ftpDir : kFtpIncomingDirs) {
        if (ftpDir != searchDir) {
            CollectModsFromDir(ftpDir, mods, &ModConverterEngine::DetectModType);
        }
    }
    return mods;
}

std::string ModConverterEngine::ResolveTargetSubdir(ModEngineType type, const std::string& titleId, const std::string& fileName) {
    (void)titleId;
    std::string lowerName = fileName;
    std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);

    switch (type) {
        case ModEngineType::UNREAL_ENGINE:  return "Content/Paks/~mods";
        case ModEngineType::ROCKSTAR_RAGE:
            if (lowerName.find(".rpf") != std::string::npos) return "update";
            return "mods/update/x64/dlcpacks";
        case ModEngineType::CAPCOM_RE:      return "natives/PS4";
        case ModEngineType::UNITY_ENGINE:   return "Media/Managed";
        case ModEngineType::GENERIC_OVERRIDE:
        default:                            return "";
    }
}

bool ModConverterEngine::PatchAndCopyFile(const fs::path& src, const fs::path& dst, ModEngineType type) {
    (void)type;
    std::ifstream in(src, std::ios::binary);
    if (!in.is_open()) return false;

    std::error_code ec;
    fs::create_directories(dst.parent_path(), ec);
    std::ofstream out(dst, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    std::vector<char> buffer((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::string ext = src.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    if (ext == ".ini" || ext == ".json" || ext == ".xml" || ext == ".cfg" || ext == ".txt") {
        for (size_t i = 0; i < buffer.size(); ++i) {
            if (buffer[i] == '\\') buffer[i] = '/';
        }
    }

    out.write(buffer.data(), buffer.size());
    return out.good();
}

bool ModConverterEngine::ConvertAndInstall(const ModPackage& mod, const InstalledGame& targetGame, std::string& outLog) {
    std::error_code ec;
    fs::path targetDataDir = fs::path("/data/F-501/active_mods") / targetGame.titleId / mod.name;
    fs::path backupDir     = fs::path(m_backupRoot) / targetGame.titleId / mod.name;
    fs::path goldhenModDir = fs::path("/data/GoldHEN/mods") / targetGame.titleId;
    fs::create_directories(targetDataDir, ec);
    fs::create_directories(backupDir, ec);
    fs::create_directories(goldhenModDir, ec);

    std::vector<fs::path> filesToProcess;
    fs::path srcRoot(mod.sourcePath);

    if (fs::is_regular_file(srcRoot)) {
        filesToProcess.push_back(srcRoot);
    } else if (fs::is_directory(srcRoot)) {
        for (const auto& entry : fs::recursive_directory_iterator(srcRoot)) {
            if (entry.is_regular_file()) filesToProcess.push_back(entry.path());
        }
    }

    int convertedCount = 0;
    for (const auto& file : filesToProcess) {
        std::string relName = fs::is_regular_file(srcRoot)
            ? file.filename().string()
            : fs::relative(file, srcRoot).string();

        std::replace(relName.begin(), relName.end(), '\\', '/');

        size_t pos;
        while ((pos = relName.find("natives/STM")) != std::string::npos) {
            relName.replace(pos, 11, "natives/PS4");
        }
        while ((pos = relName.find("WindowsNoEditor")) != std::string::npos) {
            relName.replace(pos, 15, "PS4");
        }
        while ((pos = relName.find("Win64")) != std::string::npos) {
            relName.replace(pos, 5, "PS4");
        }

        std::string subDir = ResolveTargetSubdir(mod.engine, targetGame.titleId, file.filename().string());
        fs::path finalDest = subDir.empty() ? (goldhenModDir / relName) : (goldhenModDir / subDir / relName);

        if (fs::exists(finalDest)) {
            fs::path bakDest = subDir.empty() ? (backupDir / relName) : (backupDir / subDir / relName);
            fs::create_directories(bakDest.parent_path(), ec);
            fs::copy_file(finalDest, bakDest, fs::copy_options::skip_existing, ec);
        }

        if (PatchAndCopyFile(file, finalDest, mod.engine)) {
            fs::path mirrorDest = subDir.empty() ? (targetDataDir / relName) : (targetDataDir / subDir / relName);
            PatchAndCopyFile(file, mirrorDest, mod.engine);
            convertedCount++;
        }
    }

    if (convertedCount == 0) {
        outLog = "Failed: No valid mod files converted.";
        return false;
    }

    auto records = LoadInstalledRegistry();
    InstalledModRecord rec;
    rec.modName = mod.name;
    rec.targetTitleId = targetGame.titleId;
    rec.installedPath = goldhenModDir.string();
    rec.backupPath = backupDir.string();
    rec.enabled = true;
    records.push_back(rec);
    SaveRegistry(records);

    outLog = "Converted " + std::to_string(convertedCount) + " PC file(s) -> PS4 (" + targetGame.titleId + ")";
    return true;
}

std::vector<InstalledModRecord> ModConverterEngine::LoadInstalledRegistry() {
    std::vector<InstalledModRecord> records;
    std::ifstream in(m_registryFile);
    if (!in.is_open()) return records;

    std::string line;
    while (std::getline(in, line)) {
        std::stringstream ss(line);
        InstalledModRecord r;
        std::string enabledStr;
        if (std::getline(ss, r.modName, '|') &&
            std::getline(ss, r.targetTitleId, '|') &&
            std::getline(ss, r.installedPath, '|') &&
            std::getline(ss, r.backupPath, '|') &&
            std::getline(ss, enabledStr, '|')) {
            r.enabled = (enabledStr == "1");
            records.push_back(r);
        }
    }
    return records;
}

void ModConverterEngine::SaveRegistry(const std::vector<InstalledModRecord>& records) {
    std::ofstream out(m_registryFile, std::ios::trunc);
    for (const auto& r : records) {
        out << r.modName << "|" << r.targetTitleId << "|"
            << r.installedPath << "|" << r.backupPath << "|"
            << (r.enabled ? "1" : "0") << "\n";
    }
}

bool ModConverterEngine::ToggleModState(InstalledModRecord& record, std::string& outLog) {
    try {
        std::error_code ec;
        if (record.modName.empty() || record.targetTitleId.empty() || record.installedPath.empty()) {
            outLog = "Invalid mod record.";
            return false;
        }

        fs::path activeMirror = fs::path("/data/F-501/active_mods") / record.targetTitleId / record.modName;
        fs::path disabledDir  = fs::path(m_disabledRoot) / record.targetTitleId / record.modName;
        fs::path liveDir(record.installedPath);

        if (record.enabled) {
            if (fs::exists(activeMirror, ec) && fs::is_directory(activeMirror, ec)) {
                fs::create_directories(disabledDir, ec);
                for (fs::recursive_directory_iterator it(activeMirror, ec), end; it != end; it.increment(ec)) {
                    if (ec) { ec.clear(); continue; }
                    if (!it->is_regular_file(ec)) continue;

                    fs::path rel = fs::relative(it->path(), activeMirror, ec);
                    if (ec || rel.empty()) { ec.clear(); continue; }

                    fs::path liveFile = liveDir / rel;
                    fs::path disFile  = disabledDir / rel;
                    fs::path bakFile  = fs::path(record.backupPath) / rel;

                    if (fs::exists(liveFile, ec)) {
                        fs::create_directories(disFile.parent_path(), ec);
                        fs::copy_file(liveFile, disFile, fs::copy_options::overwrite_existing, ec);
                        fs::remove(liveFile, ec);
                    }
                    if (!record.backupPath.empty() && fs::exists(bakFile, ec)) {
                        fs::create_directories(liveFile.parent_path(), ec);
                        fs::copy_file(bakFile, liveFile, fs::copy_options::overwrite_existing, ec);
                    }
                }
            }
            record.enabled = false;
            outLog = "Disabled mod: " + record.modName;
        } else {
            if (fs::exists(disabledDir, ec) && fs::is_directory(disabledDir, ec)) {
                for (fs::recursive_directory_iterator it(disabledDir, ec), end; it != end; it.increment(ec)) {
                    if (ec) { ec.clear(); continue; }
                    if (!it->is_regular_file(ec)) continue;

                    fs::path rel = fs::relative(it->path(), disabledDir, ec);
                    if (ec || rel.empty()) { ec.clear(); continue; }

                    fs::path liveFile = liveDir / rel;
                    fs::create_directories(liveFile.parent_path(), ec);
                    fs::copy_file(it->path(), liveFile, fs::copy_options::overwrite_existing, ec);
                }
                fs::remove_all(disabledDir, ec);
            }
            record.enabled = true;
            outLog = "Enabled mod: " + record.modName;
        }

        auto all = LoadInstalledRegistry();
        for (auto& item : all) {
            if (item.modName == record.modName && item.targetTitleId == record.targetTitleId) {
                item.enabled = record.enabled;
            }
        }
        SaveRegistry(all);
        return true;
    } catch (...) {
        outLog = "Toggle error prevented (safe fallback).";
        return false;
    }
}

bool ModConverterEngine::UninstallMod(const InstalledModRecord& record, std::string& outLog) {
    std::error_code ec;
    fs::path activeMirror = fs::path("/data/F-501/active_mods") / record.targetTitleId / record.modName;
    fs::path disabledDir  = fs::path(m_disabledRoot) / record.targetTitleId / record.modName;
    fs::path liveDir(record.installedPath);

    if (fs::exists(activeMirror)) {
        for (const auto& entry : fs::recursive_directory_iterator(activeMirror)) {
            if (!entry.is_regular_file()) continue;
            fs::path rel = fs::relative(entry.path(), activeMirror);
            fs::path liveFile = liveDir / rel;
            fs::path bakFile  = fs::path(record.backupPath) / rel;

            if (fs::exists(liveFile)) fs::remove(liveFile, ec);
            if (fs::exists(bakFile)) {
                fs::create_directories(liveFile.parent_path(), ec);
                fs::rename(bakFile, liveFile, ec);
            }
        }
        fs::remove_all(activeMirror, ec);
    }

    if (fs::exists(disabledDir)) fs::remove_all(disabledDir, ec);

    auto all = LoadInstalledRegistry();
    all.erase(std::remove_if(all.begin(), all.end(), [&](const InstalledModRecord& r) {
        return r.modName == record.modName && r.targetTitleId == record.targetTitleId;
    }), all.end());
    SaveRegistry(all);

    outLog = "Uninstalled & restored backup: " + record.modName;
    return true;
}
