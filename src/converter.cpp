#include "converter.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <iterator>

ModConverterEngine::ModConverterEngine() {
    fs::create_directories(m_workspaceRoot);
    fs::create_directories(m_presetsCustom);
    fs::create_directories(m_backupRoot);
    fs::create_directories(m_disabledRoot);
    fs::create_directories("/data/mods_in");
    fs::create_directories("/data/GoldHEN/plugins");
    InitBuiltInPresets();
    LoadExternalPresetCatalog();
}

void ModConverterEngine::InitBuiltInPresets() {
    m_allPresets.clear();

    auto checkFile = [&](const std::string& fn) -> bool {
        return fs::exists(fs::path(m_presetsBuiltIn) / fn) ||
               fs::exists(fs::path(m_presetsCustom) / fn);
    };

    // --- 1. Grand Theft Auto V (CUSA00419 / CUSA00411) ---
    m_allPresets.push_back({
        "gta_orbx", "Orbx Mod Menu (PS4 Ready)", "CUSA00419", "GTA V",
        "v1.38 - 1.56", "gta_orbx_ps4.bin", "plugins",
        "Full GTA V internal menu: vehicles, weapons, teleport, recovery",
        checkFile("gta_orbx_ps4.bin")
    });
    m_allPresets.push_back({
        "gta_velora", "Velora Menu + Arabic Support", "CUSA00419", "GTA V",
        "v1.46 - 1.56", "gta_velora_ps4.bin", "plugins",
        "Lightweight GTA V mod menu with custom spawner & protections",
        checkFile("gta_velora_ps4.bin")
    });
    m_allPresets.push_back({
        "gta_oxagon", "Oxagon Mod Menu", "CUSA00419", "GTA V",
        "v1.38 - 1.53", "gta_oxagon_ps4.bin", "plugins",
        "Classic PS4 GTA V menu (R1 + Square to open in-game)",
        checkFile("gta_oxagon_ps4.bin")
    });
    m_allPresets.push_back({
        "gta_arabic_loc", "GTA V Full Arabic Localization Pack", "CUSA00419", "GTA V",
        "All Updates", "gta_arabic_update.rpf", "update",
        "Complete Arabic subtitles, menus & UI translation for PS4",
        checkFile("gta_arabic_update.rpf")
    });
    m_allPresets.push_back({
        "gta_realcars", "GTA V Custom Supercars & Handling Pack", "CUSA00419", "GTA V",
        "v1.50+", "gta_supercars_dlc.rpf", "mods/update/x64/dlcpacks/f501cars",
        "Pre-converted PS4 RPF pack with tuned drift & turbo handling",
        checkFile("gta_supercars_dlc.rpf")
    });

    // --- 2. Resident Evil Series (RE4 Remake, RE4 Classic, RE2/RE3/RE7/Village) ---
    m_allPresets.push_back({
        "re4r_wesker_unlocker", "RE4 Remake Wesker, Mercenaries & All Weapons Unlocker", "CUSA33388", "Resident Evil",
        "RE4 Remake", "re4r_unlock_ps4.pak", "natives/PS4",
        "Unlocks Albert Wesker in Mercenaries, bonus weapons, outfits & infinite ammo",
        checkFile("re4r_unlock_ps4.pak")
    });
    m_allPresets.push_back({
        "re4r_custom_textures", "RE4 Remake HD Texture & Leon/Ada Swap Pack", "CUSA33388", "Resident Evil",
        "RE4 Remake", "re4r_swap_ps4.pak", "natives/PS4",
        "Character model swaps and custom lighting/texture overrides for PS4",
        checkFile("re4r_swap_ps4.pak")
    });
    m_allPresets.push_back({
        "re4_classic_hd", "RE4 Classic (2014 UHD) Mod & Weapon Pack", "CUSA04885", "Resident Evil",
        "RE4 Classic", "re4_classic_ps4.bin", "plugins",
        "Infinite ammo, instant knife/gun stats & custom merchant items for RE4",
        checkFile("re4_classic_ps4.bin")
    });
    m_allPresets.push_back({
        "re2_re3_trainer", "RE2 / RE3 Remake Infinite Ammo & Mr. X / Nemesis Mod", "CUSA14939", "Resident Evil",
        "RE2 & RE3", "re23_trainer_ps4.pak", "natives/PS4",
        "Infinite ammo/durability, S+ rank helper & character swaps for RE2/RE3",
        checkFile("re23_trainer_ps4.pak")
    });
    m_allPresets.push_back({
        "re7_village_mod", "RE7 / RE8 Village Unlock All & FOV Mod", "CUSA03962", "Resident Evil",
        "RE7 & Village", "re78_mod_ps4.pak", "natives/PS4",
        "Unlocks bonus weapons, infinite ammo & camera tweaks for RE7 / Village",
        checkFile("re78_mod_ps4.pak")
    });

    // --- 3. ARK: Survival Evolved (CUSA06676 / CUSA06782) ---
    m_allPresets.push_back({
        "ark_dino_spawner", "ARK Dino Spawner & Custom Levels Mod", "CUSA06676", "ARK: Survival Evolved",
        "PS4 All Maps", "ark_dino_spawner_ps4.pak", "Content/Paks/~mods",
        "Spawn high-level Rex, Wyvern, Reaper & Tek dinos with custom stats",
        checkFile("ark_dino_spawner_ps4.pak")
    });
    m_allPresets.push_back({
        "ark_stack_rates", "ARK High Stack, Fast Tame & Weight Boost Pack", "CUSA06676", "ARK: Survival Evolved",
        "PS4 All Maps", "ark_rates_stack_ps4.pak", "Content/Paks/~mods",
        "Increases resource stacks, taming speed, XP & player/dino weight limits",
        checkFile("ark_rates_stack_ps4.pak")
    });
    m_allPresets.push_back({
        "ark_admin_menu", "ARK Creative / Admin Console & God Mode Menu", "CUSA06676", "ARK: Survival Evolved",
        "PS4 All Maps", "ark_admin_menu_ps4.bin", "plugins",
        "Quick creative mode, god mode, fly, instant structure & engram unlocks",
        checkFile("ark_admin_menu_ps4.bin")
    });
    m_allPresets.push_back({
        "ark_fps_boost", "ARK PS4 FPS & Lighting Optimization Patch", "CUSA06676", "ARK: Survival Evolved",
        "PS4 Pro / Base", "ark_fps_boost_ps4.pak", "Content/Paks/~mods",
        "Reduces heavy fog/bloom and improves framerate stability on PS4",
        checkFile("ark_fps_boost_ps4.pak")
    });

    // --- 4. Red Dead Redemption 2 (CUSA03041 / CUSA08519) ---
    m_allPresets.push_back({
        "rdr2_havoc", "RDR2 Havoc / Oysters Mod Menu", "CUSA03041", "Red Dead Redemption 2",
        "v1.00 - 1.29", "rdr2_menu_ps4.bin", "plugins",
        "Spawn horses, outfits, weapons, weather & teleport in RDR2",
        checkFile("rdr2_menu_ps4.bin")
    });

    // --- 5. Universal PS4 Plugins (All Games) ---
    m_allPresets.push_back({
        "univ_60fps", "Universal 60FPS & Resolution Unlock Patch", "ALL", "Universal PS4 Mods",
        "All Games", "ps4_60fps_unlocker.prx", "plugins",
        "Unlocks framerate caps and dynamic resolution across PS4 titles",
        checkFile("ps4_60fps_unlocker.prx")
    });
    m_allPresets.push_back({
        "univ_debug", "GoldHEN Cheat & Trainer Engine Overlay", "ALL", "Universal PS4 Mods",
        "All Games", "goldhen_trainer_overlay.prx", "plugins",
        "In-game quick cheat & memory toggle overlay (Share/Options combo)",
        checkFile("goldhen_trainer_overlay.prx")
    });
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
    fs::path srcFile = fs::path(m_presetsCustom) / preset.fileName;
    if (!fs::exists(srcFile)) {
        srcFile = fs::path(m_presetsBuiltIn) / preset.fileName;
    }

    if (!fs::exists(srcFile)) {
        outLog = "Missing payload: place '" + preset.fileName + "' in /data/F-501/presets/";
        return false;
    }

    std::string effectiveId = (targetTitleId.empty() || targetTitleId == "AUTO")
        ? preset.gameTitleId
        : targetTitleId;

    fs::path destRoot = (preset.targetSubdir == "plugins")
        ? fs::path("/data/GoldHEN/plugins")
        : fs::path("/data/GoldHEN/mods") / effectiveId / preset.targetSubdir;

    fs::path finalFile   = destRoot / preset.fileName;
    fs::path activeMirror= fs::path("/data/F-501/active_mods") / effectiveId / preset.name / preset.targetSubdir / preset.fileName;
    fs::path backupFile  = fs::path(m_backupRoot) / effectiveId / preset.name / preset.targetSubdir / preset.fileName;

    fs::create_directories(destRoot);
    fs::create_directories(activeMirror.parent_path());

    if (fs::exists(finalFile)) {
        fs::create_directories(backupFile.parent_path());
        fs::copy_file(finalFile, backupFile, fs::copy_options::skip_existing);
    }

    fs::copy_file(srcFile, finalFile, fs::copy_options::overwrite_existing);
    fs::copy_file(srcFile, activeMirror, fs::copy_options::overwrite_existing);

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
        ? "/data/GoldHEN"
        : (fs::path("/data/GoldHEN/mods") / effectiveId).string();
    rec.backupPath = (fs::path(m_backupRoot) / effectiveId / preset.name).string();
    rec.enabled = true;
    records.push_back(rec);
    SaveRegistry(records);

    outLog = "Installed Ready PS4 Mod: " + preset.name + " -> " + effectiveId;
    return true;
}

std::string ModConverterEngine::EngineTypeToString(ModEngineType type) {
    switch (type) {
        case ModEngineType::UNREAL_ENGINE:    return "Unreal Engine (.pak/.ucas)";
        case ModEngineType::ROCKSTAR_RAGE:    return "Rockstar RAGE (.rpf/.ymt)";
        case ModEngineType::CAPCOM_RE:        return "Capcom RE/MT (.pak/.arc)";
        case ModEngineType::UNITY_ENGINE:     return "Unity (.assets/.bundle)";
        case ModEngineType::GENERIC_OVERRIDE: return "Universal Override / Plugin";
    }
    return "Unknown";
}

ModEngineType ModConverterEngine::DetectModType(const fs::path& modPath) {
    auto checkExt = [](const fs::path& p) -> ModEngineType {
        std::string ext = p.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        if (ext == ".ucas" || ext == ".utoc") return ModEngineType::UNREAL_ENGINE;
        if (ext == ".rpf" || ext == ".ymt" || ext == ".ytd" || ext == ".yft") return ModEngineType::ROCKSTAR_RAGE;
        if (ext == ".arc") return ModEngineType::CAPCOM_RE;
        if (ext == ".assets" || ext == ".bundle") return ModEngineType::UNITY_ENGINE;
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
                else if (id == "CUSA14939" || id == "CUSA14168") g.displayName = id + " - Resident Evil 2/3";
                else if (id == "CUSA33388" || id == "CUSA33387") g.displayName = id + " - Resident Evil 4 Remake";
                else if (id == "CUSA06676" || id == "CUSA06782") g.displayName = id + " - ARK: Survival Evolved";
                else g.displayName = id + " (PS4 Game)";

                games.push_back(g);
            }
        }
    }
    return games;
}

std::vector<ModPackage> ModConverterEngine::ScanIncomingMods(const std::string& searchDir) {
    std::vector<ModPackage> mods;
    if (!fs::exists(searchDir)) return mods;

    for (const auto& entry : fs::directory_iterator(searchDir)) {
        std::string name = entry.path().filename().string();
        if (name[0] == '.') continue;

        ModPackage pkg;
        pkg.name = name;
        pkg.sourcePath = entry.path().string();
        pkg.engine = DetectModType(entry.path());

        if (entry.is_regular_file()) {
            pkg.sizeBytes = entry.file_size();
            mods.push_back(pkg);
        } else if (entry.is_directory()) {
            uintmax_t total = 0;
            for (const auto& f : fs::recursive_directory_iterator(entry.path())) {
                if (f.is_regular_file()) total += f.file_size();
            }
            pkg.sizeBytes = total;
            mods.push_back(pkg);
        }
    }
    return mods;
}

std::string ModConverterEngine::ResolveTargetSubdir(ModEngineType type, const std::string& titleId, const std::string& fileName) {
    std::string lowerName = fileName;
    std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);

    switch (type) {
        case ModEngineType::UNREAL_ENGINE:    return "Content/Paks/~mods";
        case ModEngineType::ROCKSTAR_RAGE:
            if (lowerName.find(".rpf") != std::string::npos) return "update";
            return "mods/update/x64/dlcpacks";
        case ModEngineType::CAPCOM_RE:        return "natives/PS4";
        case ModEngineType::UNITY_ENGINE:     return "Media/Managed";
        case ModEngineType::GENERIC_OVERRIDE:
        default:                              return "";
    }
}

bool ModConverterEngine::PatchAndCopyFile(const fs::path& src, const fs::path& dst, ModEngineType type) {
    std::ifstream in(src, std::ios::binary);
    if (!in.is_open()) return false;

    fs::create_directories(dst.parent_path());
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
    fs::path targetDataDir = fs::path("/data/F-501/active_mods") / targetGame.titleId / mod.name;
    fs::path backupDir     = fs::path(m_backupRoot) / targetGame.titleId / mod.name;
    fs::path goldhenModDir = fs::path("/data/GoldHEN/mods") / targetGame.titleId;
    fs::create_directories(targetDataDir);
    fs::create_directories(backupDir);
    fs::create_directories(goldhenModDir);

    std::vector<fs::path> filesToProcess;
    fs::path srcRoot(mod.sourcePath);

    if (fs::is_regular_file(srcRoot)) {
        filesToProcess.push_back(srcRoot);
    } else {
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
        while ((pos = relName.find("natives/STM")) != std::string::npos)
            relName.replace(pos, 11, "natives/PS4");
        while ((pos = relName.find("WindowsNoEditor")) != std::string::npos)
            relName.replace(pos, 15, "PS4");
        while ((pos = relName.find("Win64")) != std::string::npos)
            relName.replace(pos, 5, "PS4");

        std::string subDir = ResolveTargetSubdir(mod.engine, targetGame.titleId, file.filename().string());
        fs::path finalDest = goldhenModDir / subDir / relName;

        if (fs::exists(finalDest)) {
            fs::path bakDest = backupDir / subDir / relName;
            fs::create_directories(bakDest.parent_path());
            fs::copy_file(finalDest, bakDest, fs::copy_options::skip_existing);
        }

        if (PatchAndCopyFile(file, finalDest, mod.engine)) {
            fs::path mirrorDest = targetDataDir / subDir / relName;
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
    fs::path activeMirror = fs::path("/data/F-501/active_mods") / record.targetTitleId / record.modName;
    fs::path disabledDir  = fs::path(m_disabledRoot) / record.targetTitleId / record.modName;
    fs::path liveDir(record.installedPath);

    if (record.enabled) {
        if (fs::exists(activeMirror)) {
            fs::create_directories(disabledDir);
            for (const auto& entry : fs::recursive_directory_iterator(activeMirror)) {
                if (!entry.is_regular_file()) continue;
                fs::path rel = fs::relative(entry.path(), activeMirror);
                fs::path liveFile = liveDir / rel;
                fs::path disFile  = disabledDir / rel;
                fs::path bakFile  = fs::path(record.backupPath) / rel;

                if (fs::exists(liveFile)) {
                    fs::create_directories(disFile.parent_path());
                    fs::rename(liveFile, disFile);
                }
                if (fs::exists(bakFile)) {
                    fs::create_directories(liveFile.parent_path());
                    fs::copy_file(bakFile, liveFile, fs::copy_options::overwrite_existing);
                }
            }
        }
        record.enabled = false;
        outLog = "Disabled mod: " + record.modName;
    } else {
        if (fs::exists(disabledDir)) {
            for (const auto& entry : fs::recursive_directory_iterator(disabledDir)) {
                if (!entry.is_regular_file()) continue;
                fs::path rel = fs::relative(entry.path(), disabledDir);
                fs::path liveFile = liveDir / rel;
                fs::create_directories(liveFile.parent_path());
                fs::rename(entry.path(), liveFile);
            }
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
}

bool ModConverterEngine::UninstallMod(const InstalledModRecord& record, std::string& outLog) {
    fs::path activeMirror = fs::path("/data/F-501/active_mods") / record.targetTitleId / record.modName;
    fs::path disabledDir  = fs::path(m_disabledRoot) / record.targetTitleId / record.modName;
    fs::path liveDir(record.installedPath);

    if (fs::exists(activeMirror)) {
        for (const auto& entry : fs::recursive_directory_iterator(activeMirror)) {
            if (!entry.is_regular_file()) continue;
            fs::path rel = fs::relative(entry.path(), activeMirror);
            fs::path liveFile = liveDir / rel;
            fs::path bakFile  = fs::path(record.backupPath) / rel;

            if (fs::exists(liveFile)) fs::remove(liveFile);
            if (fs::exists(bakFile)) {
                fs::create_directories(liveFile.parent_path());
                fs::rename(bakFile, liveFile);
            }
        }
        fs::remove_all(activeMirror);
    }
    if (fs::exists(disabledDir)) fs::remove_all(disabledDir);

    auto all = LoadInstalledRegistry();
    all.erase(std::remove_if(all.begin(), all.end(), [&](const InstalledModRecord& r) {
        return r.modName == record.modName && r.targetTitleId == record.targetTitleId;
    }), all.end());
    SaveRegistry(all);

    outLog = "Uninstalled & restored backup: " + record.modName;
    return true;
}
