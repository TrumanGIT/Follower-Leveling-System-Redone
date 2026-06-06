#pragma once

#include "logger.hpp"
#include <filesystem>
#include "nlohmann/json.hpp"
#include <string>
#include <ClibUtil/EditorID.hpp>
#include "globals.hpp"


namespace fs = std::filesystem;

namespace settings
{

struct progressionTree {

    static std::array<progressionTree, 12> progressionTrees; 
    
    std::string name = ""; 

    RE::BGSPerk* perk20 = nullptr;
    RE::SpellItem* spell20 = nullptr;

    RE::BGSPerk* perk40 = nullptr;
    RE::SpellItem* spell40 = nullptr;

    RE::BGSPerk* perk60 = nullptr;
    RE::SpellItem* spell60 = nullptr;

    RE::BGSPerk* perk80 = nullptr;
    RE::SpellItem* spell80 = nullptr;

    RE::BGSPerk* perk100 = nullptr;
    RE::SpellItem* spell100 = nullptr;

    static int GetSkillIndex(const std::string& name)
    {
        if (name == "OneHanded") return 0;
        if (name == "TwoHanded") return 1;
        if (name == "Blocking") return 2;
        if (name == "HeavyArmor") return 3;
        if (name == "Archery") return 4;
        if (name == "LightArmor") return 5;
        if (name == "Sneak") return 6;
        if (name == "Destruction") return 7;
        if (name == "Restoration") return 8;
        if (name == "Conjuration") return 9;
        if (name == "Illusion") return 10;
        if (name == "Alteration") return 11;

        return -1;
    }

        static progressionTree* GetTree(RE::ActorValue av)
    {
        switch (av)
        {
        case RE::ActorValue::kOneHanded:   return &progressionTree::progressionTrees[0];
        case RE::ActorValue::kTwoHanded:   return &progressionTree::progressionTrees[1];
        case RE::ActorValue::kBlock:       return &progressionTree::progressionTrees[2];
        case RE::ActorValue::kHeavyArmor:  return &progressionTree::progressionTrees[3];
        case RE::ActorValue::kArchery:     return &progressionTree::progressionTrees[4];
        case RE::ActorValue::kLightArmor:  return &progressionTree::progressionTrees[5];
        case RE::ActorValue::kSneak:       return &progressionTree::progressionTrees[6];
        case RE::ActorValue::kDestruction: return &progressionTree::progressionTrees[7];
        case RE::ActorValue::kRestoration: return &progressionTree::progressionTrees[8];
        case RE::ActorValue::kConjuration: return &progressionTree::progressionTrees[9];
        case RE::ActorValue::kIllusion:     return &progressionTree::progressionTrees[10];
        case RE::ActorValue::kAlteration:   return &progressionTree::progressionTrees[11];
        default: return nullptr;
        }
    }

    void print()
    {
        logger::info("Skill tree: {}", name);

        auto printEntry = [](int level, auto* form, const char* type)
            {
                if (!form) return;

                const auto edid = clib_util::editorID::get_editorID(form);
                logger::info("{} -> {} ({})", level, edid, type);
            };

        printEntry(20, perk20, "perk");
        printEntry(20, spell20, "spell");

        printEntry(40, perk40, "perk");
        printEntry(40, spell40, "spell");

        printEntry(60, perk60, "perk");
        printEntry(60, spell60, "spell");

        printEntry(80, perk80, "perk");
        printEntry(80, spell80, "spell");

        printEntry(100, perk100, "perk");
        printEntry(100, spell100, "spell");
    }

};

inline std::string ToUTF8(const fs::path& p) {
    auto u8 = p.u8string();
    return std::string(reinterpret_cast<const char*>(u8.c_str()));
}

inline std::string GetConfigDir() {
    const auto root = std::filesystem::path(REL::Module::get().filename()).parent_path();
    return (root / "Data" / "SKSE" / "Plugins" / "FollowerLevelingSystemRedone" / "PerksAndSpells.json").string();
}

inline std::vector<std::string> GetConfigPaths() {
    const fs::path dir = GetConfigDir();

    std::vector<std::string> paths;

    std::error_code ec;
    if (!fs::exists(dir, ec) || !fs::is_directory(dir, ec)) {
        logger::critical("Config directory {} does not exist.", ToUTF8(dir));
        return paths;
    }

    auto it = fs::recursive_directory_iterator(dir, fs::directory_options::skip_permission_denied, ec);
    fs::recursive_directory_iterator end;

    if (ec) {
        logger::critical("Cannot iterate over {}: {}", ToUTF8(dir), ec.message());
    }

    while (it != end) {
        const auto& p = it->path();

        if (fs::is_regular_file(p, ec) && p.extension() == ".json") {
            logger::info("Found config file: {}", ToUTF8(p));
            paths.push_back(ToUTF8(p));
        }

        ec.clear();

        it.increment(ec);

        if (ec) {
            logger::critical("Skipping path under {}: {}", ToUTF8(dir), ec.message());
            ec.clear();
        }
    }

    return paths;
}


void parseTemplate();

inline void LoadAllowedModOrigins(nlohmann::json j)
{

    if (!j.contains("allowed_mod_origins") || !j["allowed_mod_origins"].is_array())
    {
        logger::warn("Missing allowed_mod_origins array in config");
        return;
    }

    for (const auto& entry : j["allowed_mod_origins"])
    {
        if (entry.is_string())
        {
            globals::allowedOriginFiles.emplace(entry.get<std::string>());
            logger::info("{} added to allowed perk / spell mod origin file names", entry.get<std::string>()); 
        }
    }
}

}