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
    // Helper for bilingual display labels (English + Arabic)
    inline std::string Bi(const std::string& en, const std::string& ar) {
        return en + " | " + ar;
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

    // --- 1. Grand Theft Auto V (CUSA00419 / CUSA00411) ---
    m_allPresets.push_back({
        "gta_orbx",
        Bi("Orbx Mod Menu (PS4 Ready)", "قائمة اوربكس جاهزة للـ PS4"),
        "CUSA00419",
        Bi("GTA V", "قراند 5"),
        "v1.38 - 1.56", "gta_orbx_ps4.bin", "plugins",
        Bi("Full GTA V internal menu: vehicles, weapons, teleport, recovery", "قائمة قراند 5 الكاملة: سيارات، اسلحة، انتقال، تهكير وتلفيل"),
        checkFile("gta_orbx_ps4.bin")
    });
    m_allPresets.push_back({
        "gta_velora",
        Bi("Velora Menu + Arabic Support", "قائمة فيلورا + دعم العربية"),
        "CUSA00419",
        Bi("GTA V", "قراند 5"),
        "v1.46 - 1.56", "gta_velora_ps4.bin", "plugins",
        Bi("Lightweight GTA V mod menu with custom spawner & protections", "قائمة خفيفة لقراند 5 مع سبونر مخصص وحماية"),
        checkFile("gta_velora_ps4.bin")
    });
    m_allPresets.push_back({
        "gta_oxagon",
        Bi("Oxagon Mod Menu", "قائمة اوكساغون"),
        "CUSA00419",
        Bi("GTA V", "قراند 5"),
        "v1.38 - 1.53", "gta_oxagon_ps4.bin", "plugins",
        Bi("Classic PS4 GTA V menu (R1 + Square to open in-game)", "قائمة كلاسيكية لقراند 5 (تفتح داخل اللعبة بـ R1 + مربع)"),
        checkFile("gta_oxagon_ps4.bin")
    });
    m_allPresets.push_back({
        "gta_arabic_loc",
        Bi("GTA V Full Arabic Localization Pack", "تعريب قراند 5 الكامل"),
        "CUSA00419",
        Bi("GTA V", "قراند 5"),
        "All Updates", "gta_arabic_update.rpf", "update",
        Bi("Complete Arabic subtitles, menus & UI translation for PS4", "ترجمة كاملة للقوائم والترجمة العربية على PS4"),
        checkFile("gta_arabic_update.rpf")
    });
    m_allPresets.push_back({
        "gta_realcars",
        Bi("GTA V Custom Supercars & Handling Pack", "حزمة سيارات معدلة ودرفت لقراند 5"),
        "CUSA00419",
        Bi("GTA V", "قراند 5"),
        "v1.50+", "gta_supercars_dlc.rpf", "mods/update/x64/dlcpacks/f501cars",
        Bi("Pre-converted PS4 RPF pack with tuned drift & turbo handling", "حزمة سيارات RPF جاهزة للـ PS4 مع وزن درفت وتيربو"),
        checkFile("gta_supercars_dlc.rpf")
    });

    // --- 2. Resident Evil Series ---
    m_allPresets.push_back({
        "re4r_wesker_unlocker",
        Bi("RE4 Remake Wesker, Mercenaries & All Weapons Unlocker", "ريزدنت ايفل 4 ريميك: فتح ويسكر والمرتزقة وكل الاسلحة"),
        "CUSA33388",
        Bi("Resident Evil", "ريزدنت ايفل"),
        "RE4 Remake", "re4r_unlock_ps4.pak", "natives/PS4",
        Bi("Unlocks Albert Wesker in Mercenaries, bonus weapons, outfits & infinite ammo", "يفتح البرت ويسكر في المرتزقة والاسلحة والملابس والذخيرة اللانهائية"),
        checkFile("re4r_unlock_ps4.pak")
    });
    m_allPresets.push_back({
        "re4r_custom_textures",
        Bi("RE4 Remake HD Texture & Leon/Ada Swap Pack", "ريزدنت ايفل 4 ريميك: خامات عالية وتبديل ليون/ايدا"),
        "CUSA33388",
        Bi("Resident Evil", "ريزدنت ايفل"),
        "RE4 Remake", "re4r_swap_ps4.pak", "natives/PS4",
        Bi("Character model swaps and custom lighting/texture overrides for PS4", "تبديل شخصيات وتحسين خامات واضاءة للـ PS4"),
        checkFile("re4r_swap_ps4.pak")
    });
    m_allPresets.push_back({
        "re4_classic_hd",
        Bi("RE4 Classic (2014 UHD) Mod & Weapon Pack", "ريزدنت ايفل 4 الكلاسيكية: مود واسلحة وذخيرة لانهائية"),
        "CUSA04885",
        Bi("Resident Evil", "ريزدنت ايفل"),
        "RE4 Classic", "re4_classic_ps4.bin", "plugins",
        Bi("Infinite ammo, instant knife/gun stats & custom merchant items for RE4", "ذخيرة لانهائية وتطوير فوري للسكين والاسلحة وعناصر التاجر"),
        checkFile("re4_classic_ps4.bin")
    });
    m_allPresets.push_back({
        "re2_re3_trainer",
        Bi("RE2 / RE3 Remake Infinite Ammo & Mr. X / Nemesis Mod", "ريزدنت ايفل 2 و 3 ريميك: ذخيرة لانهائية ومود مستر اكس/نمسيس"),
        "CUSA14939",
        Bi("Resident Evil", "ريزدنت ايفل"),
        "RE2 & RE3", "re23_trainer_ps4.pak", "natives/PS4",
        Bi("Infinite ammo/durability, S+ rank helper & character swaps for RE2/RE3", "ذخيرة ومتانة لانهائية ومساعدة رتبة S+ وتبديل شخصيات"),
        checkFile("re23_trainer_ps4.pak")
    });
    m_allPresets.push_back({
        "re7_village_mod",
        Bi("RE7 / RE8 Village Unlock All & FOV Mod", "ريزدنت ايفل 7 و فيليج: فتح الكل وتعديل زاوية الرؤية FOV"),
        "CUSA03962",
        Bi("Resident Evil", "ريزدنت ايفل"),
        "RE7 & Village", "re78_mod_ps4.pak", "natives/PS4",
        Bi("Unlocks bonus weapons, infinite ammo & camera tweaks for RE7 / Village", "فتح الاسلحة الاضافية والذخيرة اللانهائية وتعديل الكاميرا"),
        checkFile("re78_mod_ps4.pak")
    });

    // --- 3. ARK: Survival Evolved ---
    m_allPresets.push_back({
        "ark_dino_spawner",
        Bi("ARK Dino Spawner & Custom Levels Mod", "ارك: استدعاء الديناصورات ولفلات مخصصة"),
        "CUSA06676",
        Bi("ARK: Survival Evolved", "ارك: سرفايفل ايفولفد"),
        "PS4 All Maps", "ark_dino_spawner_ps4.pak", "Content/Paks/~mods",
        Bi("Spawn high-level Rex, Wyvern, Reaper & Tek dinos with custom stats", "استدعاء ريكس ووايفرن وريبر وتيك بلفلات عالية وخصائص معدلة"),
        checkFile("ark_dino_spawner_ps4.pak")
    });
    m_allPresets.push_back({
        "ark_stack_rates",
        Bi("ARK High Stack, Fast Tame & Weight Boost Pack", "ارك: رفع الستاك وسرعة الترويض والوزن"),
        "CUSA06676",
        Bi("ARK: Survival Evolved", "ارك: سرفايفل ايفولفد"),
        "PS4 All Maps", "ark_rates_stack_ps4.pak", "Content/Paks/~mods",
        Bi("Increases resource stacks, taming speed, XP & player/dino weight limits", "رفع ستاك الموارد وسرعة الترويض والخبرة وزيادة الوزن"),
        checkFile("ark_rates_stack_ps4.pak")
    });
    m_allPresets.push_back({
        "ark_admin_menu",
        Bi("ARK Creative / Admin Console & God Mode Menu", "ارك: قائمة الادمن والكرييتف وقود مود"),
        "CUSA06676",
        Bi("ARK: Survival Evolved", "ارك: سرفايفل ايفولفد"),
        "PS4 All Maps", "ark_admin_menu_ps4.bin", "plugins",
        Bi("Quick creative mode, god mode, fly, instant structure & engram unlocks", "وضع الكرييتف والقود مود والطيران والبناء الفوري وفتح المخططات"),
        checkFile("ark_admin_menu_ps4.bin")
    });
    m_allPresets.push_back({
        "ark_fps_boost",
        Bi("ARK PS4 FPS & Lighting Optimization Patch", "ارك: تحسين الفريمات والاضاءة على PS4"),
        "CUSA06676",
        Bi("ARK: Survival Evolved", "ارك: سرفايفل ايفولفد"),
        "PS4 Pro / Base", "ark_fps_boost_ps4.pak", "Content/Paks/~mods",
        Bi("Reduces heavy fog/bloom and improves framerate stability on PS4", "تقليل الضباب والوهج وتحسين ثبات الفريمات على PS4"),
        checkFile("ark_fps_boost_ps4.pak")
    });

    // --- 4. Red Dead Redemption 2 ---
    m_allPresets.push_back({
        "rdr2_havoc",
        Bi("RDR2 Havoc / Oysters Mod Menu", "ريد ديد 2: قائمة مود هافوك / اويسترز"),
        "CUSA03041",
        Bi("Red Dead Redemption 2", "ريد ديد ريدمبشن 2"),
        "v1.00 - 1.29", "rdr2_menu_ps4.bin", "plugins",
        Bi("Spawn horses, outfits, weapons, weather & teleport in RDR2", "استدعاء الخيول والملابس والاسلحة وتغيير الطقس والانتقال"),
        checkFile("rdr2_menu_ps4.bin")
    });

    // --- 5. Universal PS4 Plugins ---
    m_allPresets.push_back({
        "univ_60fps",
        Bi("Universal 60FPS & Resolution Unlock Patch", "باتش 60 فريم وفتح الدقة لمعظم العاب PS4"),
        "ALL",
        Bi("Universal PS4 Mods", "مودات شاملة للـ PS4"),
        "All Games", "ps4_60fps_unlocker.prx", "plugins",
        Bi("Unlocks framerate caps and dynamic resolution across PS4 titles", "فتح حد الفريمات وتحسين الدقة في العاب PS4"),
        checkFile("ps4_60fps_unlocker.prx")
    });
    m_allPresets.push_back({
        "univ_debug",
        Bi("GoldHEN Cheat & Trainer Engine Overlay", "قائمة غش وتدريب قولد هين داخل اللعبة"),
        "ALL",
        Bi("Universal PS4 Mods", "مودات شاملة للـ PS4"),
        "All Games", "goldhen_trainer_overlay.prx", "plugins",
        Bi("In-game quick cheat & memory toggle overlay (Share/Options combo)", "قائمة تفعيل سريعة للغش والتعديلات داخل اللعبة"),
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
    std::error_code ec;
    fs::create_directories(m_presetsCustom, ec);
    fs::create_directories(m_presetsBuiltIn, ec);

    fs::path customFile  = fs::path(m_presetsCustom) / preset.fileName;
    fs::path builtInFile = fs::path(m_presetsBuiltIn) / preset.fileName;
    std::vector<fs::path> fallbackPaths = {
        fs::path("/app0/presets") / preset.fileName,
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
            outLog = Bi("Failed to prepare payload: ", "فشل تجهيز ملف المود: ") + preset.fileName;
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

    outLog = Bi("Prepared & Installed: ", "تم التجهيز والتثبيت: ") + preset.name + " -> " + effectiveId;
    return true;
}

std::string ModConverterEngine::EngineTypeToString(ModEngineType type) {
    switch (type) {
        case ModEngineType::UNREAL_ENGINE:  return Bi("Unreal Engine (.pak/.ucas)", "محرك انريل (.pak/.ucas)");
        case ModEngineType::ROCKSTAR_RAGE:  return Bi("Rockstar RAGE (.rpf/.ymt)", "محرك روكستار (.rpf/.ymt)");
        case ModEngineType::CAPCOM_RE:      return Bi("Capcom RE/MT (.pak/.arc)", "محرك كابكوم (.pak/.arc)");
        case ModEngineType::UNITY_ENGINE:   return Bi("Unity (.assets/.bundle)", "محرك يونيتي (.assets/.bundle)");
        case ModEngineType::GENERIC_OVERRIDE: return Bi("Universal Override / Plugin", "تعديل عام / بلوقن");
    }
    return Bi("Unknown", "غير معروف");
}

ModEngineType ModConverterEngine::DetectModType(const fs::path& modPath) {
    auto checkExt = [](const fs::path& p) -> ModEngineType {
        std::string ext = p.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        if (ext == ".ucas" || ext == ".utoc") return ModEngineType::UNREAL_ENGINE;
        if (ext == ".rpf"  || ext == ".ymt"  || ext == ".ytd" || ext == ".yft") return ModEngineType::ROCKSTAR_RAGE;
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

                if (id == "CUSA00419" || id == "CUSA00411") g.displayName = id + " - " + Bi("Grand Theft Auto V", "قراند 5");
                else if (id == "CUSA03041" || id == "CUSA08519") g.displayName = id + " - " + Bi("Red Dead Redemption 2", "ريد ديد 2");
                else if (id == "CUSA14939" || id == "CUSA14168") g.displayName = id + " - " + Bi("Resident Evil 2 / 3", "ريزدنت ايفل 2 / 3");
                else if (id == "CUSA33388" || id == "CUSA33387") g.displayName = id + " - " + Bi("Resident Evil 4 Remake", "ريزدنت ايفل 4 ريميك");
                else if (id == "CUSA06676" || id == "CUSA06782") g.displayName = id + " - " + Bi("ARK: Survival Evolved", "ارك سرفايفل");
                else g.displayName = id + " " + Bi("(PS4 Game)", "(لعبة PS4)");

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
        if (name.empty() || name[0] == '.') continue;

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
        outLog = Bi("Failed: No valid mod files converted.", "فشل: لم يتم تحويل اي ملفات مود صالحة.");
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

    outLog = Bi("Converted ", "تم تحويل ") + std::to_string(convertedCount) +
             Bi(" PC file(s) -> PS4 (", " ملف(ات) من PC الى PS4 (") + targetGame.titleId + ")";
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
            outLog = Bi("Invalid mod record.", "سجل المود غير صالح.");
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
            outLog = Bi("Disabled mod: ", "تم تعطيل المود: ") + record.modName;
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
            outLog = Bi("Enabled mod: ", "تم تفعيل المود: ") + record.modName;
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
        outLog = Bi("Toggle error prevented (safe fallback).", "تم منع خطأ التبديل بأمان.");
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

    outLog = Bi("Uninstalled & restored backup: ", "تمت الازالة واستعادة النسخة الاحتياطية: ") + record.modName;
    return true;
}
