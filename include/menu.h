#pragma once

#include "SKSEMenuFramework.h"
#include <unordered_map>
#include <ClibUtil/EditorID.hpp>
#include "Utility.hpp"
#include "followerData.hpp"

namespace UI {

    static  const auto healthIcon = FontAwesome::UnicodeToUtf8(0xf004);   // heart for Health
    static  const auto magickaIcon = FontAwesome::UnicodeToUtf8(0xf72b);  // wand for Magicka
    static  const auto staminaIcon = FontAwesome::UnicodeToUtf8(0xf70c);  // running for Stamina

    static  const auto upArrowIcon = FontAwesome::UnicodeToUtf8(0xf004);   //up arrow for increasing skills


    void Register();
    void __stdcall renderMenu();

    void getPerksForNPC(RE::Actor* actor, std::unordered_map<std::string, std::string>& perks); 
    void getSpellsForNPC(RE::Actor* actor, std::unordered_map<std::string, std::string>& spells);

    struct FollowerUIEntry
    {
        RE::ActorHandle actor;
        std::string edid;
    };

    inline std::vector<FollowerUIEntry> GetAllFollowerActors()
    {
        std::vector<FollowerUIEntry> result;

        auto processLists = RE::ProcessLists::GetSingleton();
        if (!processLists)
            return result;

        for (auto& handle : processLists->highActorHandles)
        {
            auto actor = handle.get();

            if (!actor || !actor->Is3DLoaded() || actor->IsDead() ||
                actor->IsDisabled() || actor->IsDeleted())
            {
                continue;
            }

            auto actorBase = actor->GetActorBase();
            if (!actorBase)
            {
                logger::warn("Follower actor missing base");
                continue;
            }

            const auto edid = clib_util::editorID::get_editorID(actorBase);

            if (!actor->IsInFaction(utility::currentFollowerFaction) &&
                std::find(
                    globals::importedFollowerEDIDs.begin(),
                    globals::importedFollowerEDIDs.end(),
                    edid
                ) == globals::importedFollowerEDIDs.end())
            {
                continue;
            }

            // Ensure follower data exists
            auto* data = Follower::FollowerData::GetFollowerDataByEDID(edid);

            if (!data)
            {
                if (!Serialization::g_charUUID)
                {
                    logger::error(
                        "Cannot create follower config for {}: character UUID is not set",
                        edid
                    );
                    continue;
                }

                const auto charID = *Serialization::g_charUUID;

                auto configPath =
                    Follower::GetConfigDir(charID) + "\\" + edid + ".json";

                Follower::FollowerData::followersData.emplace_back(
                    edid,
                    configPath
                );

                data = &Follower::FollowerData::followersData.back();

                Follower::saveConfiguration(
                    *data,
                    data->configPath,
                    false
                );

                logger::info(
                    "Created follower data for {} using character UUID {:016X}",
                    edid,
                    charID
                );
            }

            result.push_back({
                actor->GetHandle(),
                edid
                });
        }

        return result;
    }

    inline void applyLevelBoost(int actorPotentialLevel, int halfPlayerLvl, Follower::FollowerData* fData) {

        for (int i = actorPotentialLevel; i < halfPlayerLvl; i++) {
            fData->skillPoints += 5; 
        }
    }

    void displayVital(RE::Actor* actor, RE::ActorValue actorValue, const std::string& icon, ImGuiMCP::ImVec4 color);


    inline void PapyrusSay(RE::TESObjectREFR* target, RE::TESTopic* toSay, RE::Character* toSpeakAs, bool playerHead) {
        if (target && toSay) {
            using func_t = void (*)(std::int64_t, std::int64_t, RE::TESObjectREFR*, RE::TESTopic*, RE::Character*, bool);
            static REL::Relocation<func_t> func{ REL::VariantID(
                55689, 56220, 0x9D1470) };  // takes SE, AE, then VR offset b/c VR might no exist they are filled manually
            return func(NULL, NULL, target, toSay, toSpeakAs, playerHead);
        }
    }

    inline ImGuiMCP::ImVec4 Brighten(const ImGuiMCP::ImVec4& c, float factor)
    {
        return {
            std::min(c.x * factor, 1.0f),
            std::min(c.y * factor, 1.0f),
            std::min(c.z * factor, 1.0f),
            c.w
        };
    }

    inline ImGuiMCP::ImVec4 Darken(const ImGuiMCP::ImVec4& c, float f)
    {
        return {
            c.x * f,
            c.y * f,
            c.z * f,
            c.w
        };
    }

    inline MENU_WINDOW MenuWindow;

};