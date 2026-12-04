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
