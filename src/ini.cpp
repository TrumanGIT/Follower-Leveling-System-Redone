#include "ini.hpp"

#include "logger.hpp"
#include <SimpleIni.h>

namespace IniConfig
{
    std::filesystem::path GetIniPath()
    {
        return std::filesystem::path("Data/SKSE/Plugins/FollowerLvlSysRedone.ini");
    }

    void LoadAllowedModOrigins(std::unordered_set<std::string>& out)
    {
        out.clear();

        CSimpleIniA ini;
        ini.SetUnicode();

        auto path = GetIniPath();
        SI_Error rc = ini.LoadFile(path.string().c_str());

        if (rc < 0)
        {
            logger::warn("No ini found at {}, creating one with defaults", path.string());

            static const std::vector<std::string> defaults = {
                "Skyrim.esm", "Update.esm", "Dawnguard.esm", "Dragonborn.esm"
            };
            for (const auto& mod : defaults) out.insert(mod);

            SaveAllowedModOrigins(out);
            return;
        }

        CSimpleIniA::TNamesDepend keys;
        ini.GetAllKeys("AllowedModOrigins", keys);

        for (const auto& key : keys)
        {
            if (const char* val = ini.GetValue("AllowedModOrigins", key.pItem))
            {
                out.insert(val);
                logger::info("{} added to allowed perk / spell mod origin file names", val);
            }
        }
    }

    void SaveAllowedModOrigins(const std::unordered_set<std::string>& origins)
    {
        CSimpleIniA ini;
        ini.SetUnicode();

        int idx = 0;
        for (const auto& mod : origins)
            ini.SetValue("AllowedModOrigins", ("Mod" + std::to_string(idx++)).c_str(), mod.c_str());

        auto path = GetIniPath();
        std::filesystem::create_directories(path.parent_path());

        if (ini.SaveFile(path.string().c_str()) < 0)
            logger::error("Failed to save ini to {}", path.string());
    }
}