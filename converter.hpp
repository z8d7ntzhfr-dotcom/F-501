#pragma once
#include <string>
#include <vector>
#include <filesystem>

namespace fs = std::filesystem;

enum class ModEngineType {
    UNREAL_ENGINE,
    ROCKSTAR_RAGE,
    CAPCOM_RE,
    UNITY_ENGINE,
    GENERIC_OVERRIDE
};

struct InstalledGame {
    std::string titleId;
    std::string displayName;
    std::string installPath;
};

struct PresetMod {
    std::string id;
    std::string name;
    std::string gameTitleId;
    std::string gameCategory;
    std::string versionTag;
    std::string fileName;
    std::string targetSubdir;
    std::string description;
    bool payloadAvailable;
};

struct ModPackage {
    std::string name;
    std::string sourcePath;
    ModEngineType engine;
    uintmax_t sizeBytes;
};

struct InstalledModRecord {
    std::string modName;
    std::string targetTitleId;
    std::string installedPath;
    std::string backupPath;
    bool enabled;
};

class ModConverterEngine {
public:
    ModConverterEngine();

    std::vector<std::string> GetPresetGameCategories();
    std::vector<PresetMod> GetPresetsForCategory(const std::string& category);
    bool InstallPresetMod(const PresetMod& preset, const std::string& targetTitleId, std::string& outLog);

    std::vector<InstalledGame> ScanInstalledGames();
    std::vector<ModPackage> ScanIncomingMods(const std::string& searchDir);
    ModEngineType DetectModType(const fs::path& modPath);
    std::string EngineTypeToString(ModEngineType type);
    bool ConvertAndInstall(const ModPackage& mod, const InstalledGame& targetGame, std::string& outLog);

    std::vector<InstalledModRecord> LoadInstalledRegistry();
    bool ToggleModState(InstalledModRecord& record, std::string& outLog);
    bool UninstallMod(const InstalledModRecord& record, std::string& outLog);

private:
    const std::string m_workspaceRoot = "/data/F-501";
    const std::string m_presetsCustom = "/data/F-501/presets";
    const std::string m_presetsBuiltIn= "/app0/presets";
    const std::string m_backupRoot    = "/data/F-501/backups";
    const std::string m_disabledRoot  = "/data/F-501/disabled";
    const std::string m_registryFile  = "/data/F-501/registry.db";

    std::vector<PresetMod> m_allPresets;
    void InitBuiltInPresets();
    void LoadExternalPresetCatalog();
    void SaveRegistry(const std::vector<InstalledModRecord>& records);
    std::string ResolveTargetSubdir(ModEngineType type, const std::string& titleId, const std::string& fileName);
    bool PatchAndCopyFile(const fs::path& src, const fs::path& dst, ModEngineType type);
};
