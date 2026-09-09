#pragma once

#include "logger.hpp"
#include <filesystem>
#include "nlohmann/json.hpp"
#include "config.hpp"
#include "Utility.hpp"
#include "serialization.hpp"
#include "SKSEMenuFramework.h"


namespace fs = std::filesystem;

namespace Follower{

struct FollowerData {

    static std::vector<FollowerData> followersData;

    int level = 1;

    int skillPoints = 5;

    std::string editorID = "";

    std::string className = "Default";   

    ImGuiMCP::ImVec4 color = { 0.5f, 0.7f, 1.f, 1.f };

    std::string configPath{};

    FollowerData() = default;

    FollowerData(std::string a_editorID, std::string a_configPath)
        : editorID(std::move(a_editorID)),
        configPath(std::move(a_configPath)),
        className("Default")
    {
    }

    static FollowerData from_json(const nlohmann::json& j)
    {
        FollowerData data;

        data.level = j.value("level", 0);
        data.skillPoints = j.value("skillPoints", 0);
        data.editorID = j.value("editorID", "");
        data.configPath = j.value("configPath", "");
        data.className = j.value("className", "Default");   // <-- add this

        if (j.contains("color")) {
            const auto& c = j["color"];

            data.color.x = c.value("r", 0.5f);
            data.color.y = c.value("g", 0.7f);
            data.color.z = c.value("b", 1.0f);
            data.color.w = 1.0f;
        }

        return data;
    }

    static nlohmann::json to_json(const FollowerData& data, bool colorOnly)
    {
        nlohmann::json j;

        j["color"] = {
            {"r", data.color.x},
            {"g", data.color.y},
            {"b", data.color.z}
        };

        if (!colorOnly)
        {
            j["level"] = data.level;
            j["skillPoints"] = data.skillPoints;
            j["editorID"] = data.editorID;
            j["configPath"] = data.configPath;
            j["className"] = data.className;   // <-- add this
        }

        return j;
    }

    void print() {
        logger::info("follower Lvl: {} skill points: {}", level, skillPoints);
    }

    static FollowerData* GetFollowerDataByEDID(const std::string& edid)
    {
        for (auto& f : FollowerData::followersData)
        {
            if (f.editorID == edid)
                return &f;
        }

        return nullptr;
    }

    static void ApplyProgression(RE::Actor* actor, RE::ActorValue av, settings::ClassTemplate* tmpl)
    {
        if (!actor || !tmpl) return;

        RE::ActorValueOwner* avOwner = actor->AsActorValueOwner();
        if (!avOwner) {
            logger::error("couldent cast actor to av owner cant level up contact mod author");
            return;
        }

        auto tree = settings::progressionTree::GetTreeFrom(tmpl->trees, av);
        if (!tree) return;

        float value = avOwner->GetActorValue(av);

        auto addPerk = [&](RE::BGSPerk* perk) { if (perk) Serialization::AddPerkToActor(actor, perk); };
        auto addSpell = [&](RE::SpellItem* spell) { if (spell) utility::AddBaseSpell(actor, spell); };

        if (value >= 20)  addPerk(tree->perk20);
        if (value >= 40)  addPerk(tree->perk40);
        if (value >= 60)  addPerk(tree->perk60);
        if (value >= 80)  addPerk(tree->perk80);
        if (value >= 100) addPerk(tree->perk100);

        if (value >= 20)  addSpell(tree->spell20);
        if (value >= 40)  addSpell(tree->spell40);
        if (value >= 60)  addSpell(tree->spell60);
        if (value >= 80)  addSpell(tree->spell80);
        if (value >= 100) addSpell(tree->spell100);
    }

    static void ApplyAllProgressions(RE::Actor* actor)
    {
        if (!actor) return;

        auto actorBase = actor->GetActorBase();
        if (!actorBase) return;

        const auto edid = clib_util::editorID::get_editorID(actorBase);
        FollowerData* fData = GetFollowerDataByEDID(edid);
        if (!fData) return;

        if (fData->className.empty())
            fData->className = "Default";

        auto* tmpl = settings::ClassTemplate::GetByName(fData->className);
        if (!tmpl)
        {
            logger::warn("Template '{}' not found for {}, falling back to Default", fData->className, edid);
            tmpl = settings::ClassTemplate::GetDefault();
        }
        if (!tmpl) return; // no Default.json even exists — nothing we can do

        static constexpr RE::ActorValue skills[] = {
            RE::ActorValue::kOneHanded, RE::ActorValue::kTwoHanded, RE::ActorValue::kBlock,
            RE::ActorValue::kHeavyArmor, RE::ActorValue::kArchery, RE::ActorValue::kLightArmor,
            RE::ActorValue::kSneak, RE::ActorValue::kDestruction, RE::ActorValue::kRestoration,
            RE::ActorValue::kConjuration, RE::ActorValue::kIllusion, RE::ActorValue::kAlteration
        };

        for (auto av : skills)
            ApplyProgression(actor, av, tmpl);
    }

    static void increaseActorHealthStaminaMGK(RE::Actor* actor, float delta)
    {
        if (!actor)
            return;

        static constexpr std::array<RE::ActorValue, 3> kCoreAVs = {
            RE::ActorValue::kHealth,
            RE::ActorValue::kMagicka,
            RE::ActorValue::kStamina
        };

        for (auto av : kCoreAVs)
        {
            RE::BSFixedString avName = Follower::FollowerData::ActorValueToString(av);
            if (avName.empty())
                continue;

            auto avOwner = actor->AsActorValueOwner(); 

            if (!avOwner) {
                logger::error("couldent get actor as av owener cant increase health magicka stamina ect"); 
                continue; 
            }

            float current = avOwner->GetActorValue(av);
            float newValue = current + delta;

            utility::PapyrusSetActorValue(actor, avName, newValue);
        }
    }

    static RE::BSFixedString ActorValueToString(RE::ActorValue av)
    {
        switch (av)
        {
        case RE::ActorValue::kOneHanded:   return "OneHanded";
        case RE::ActorValue::kTwoHanded:   return "TwoHanded";
        case RE::ActorValue::kBlock:       return "Block";
        case RE::ActorValue::kHeavyArmor:  return "HeavyArmor";
        case RE::ActorValue::kArchery:     return "Marksman";
        case RE::ActorValue::kLightArmor:  return "LightArmor";
        case RE::ActorValue::kSneak:       return "Sneak";
        case RE::ActorValue::kDestruction: return "Destruction";
        case RE::ActorValue::kRestoration:  return "Restoration";
        case RE::ActorValue::kConjuration:  return "Conjuration";
        case RE::ActorValue::kIllusion:     return "Illusion";
        case RE::ActorValue::kAlteration:   return "Alteration";
        case RE::ActorValue::kHealth:      return "Health";
        case RE::ActorValue::kMagicka:     return "Magicka";
        case RE::ActorValue::kStamina:     return "Stamina";

        default:
            return "";
        }
    }

};

inline std::string ToUTF8(const fs::path& p) {
    auto u8 = p.u8string();
    return std::string(reinterpret_cast<const char*>(u8.c_str()));
}

inline std::string GetConfigDir(uint64_t charID) {
    logger::info("parseTemplates received charID: {:016X}", charID);

    const auto root = std::filesystem::path(REL::Module::get().filename()).parent_path();
    return (root / "Data" / "SKSE" / "Plugins" / "Follower Leveling System Redone" / std::to_string(charID)).string();
}

inline std::vector<std::string> GetConfigPaths(uint64_t charID) {
    logger::info("parseTemplates received charID: {:016X}", charID);

    const fs::path dir = GetConfigDir(charID);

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

bool saveConfiguration(const FollowerData& followerData, const std::string& configPath, bool colorOnly);

void parseTemplates(uint64_t charID);

}