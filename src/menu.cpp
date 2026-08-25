#include "Menu.h"
#include <unordered_map>
#include "followerData.hpp"
#include "utility.hpp"

namespace logger = SKSE::log;

namespace UI {

    static int tempSkillPoints = 0;

    void Register() {
        if (!SKSEMenuFramework::IsInstalled()) return;

        SKSEMenuFramework::SetSection("Follower Leveling System Redone");

        SKSEMenuFramework::AddSectionItem("Settings", UI::renderMenu);
    }

    inline std::vector<FollowerUIEntry> g_followers;

    void __stdcall renderMenu() {

        static bool initialized = false;
        static bool skillPointsSelected = false;
        static bool followersInitialized = false;
        static RE::Actor* lastActor = nullptr;
        static std::unordered_map<std::string, std::string> perks;
        static std::unordered_map<std::string, std::string> spells;

        if (!followersInitialized) {
            g_followers = GetAllFollowerActors();
            followersInitialized = true;
        }

        if (ImGuiMCP::Button("Refresh"))
            g_followers = GetAllFollowerActors();

        if (globals::menuNeedsRefresh) {
            globals::menuNeedsRefresh = false;
            initialized = false; 
        }

        ImGuiMCP::SameLine();

        if (ImGuiMCP::Button("Import")) {
            auto selected = RE::Console::GetSelectedRef().get();
            RE::Actor* selectedActor = selected ? selected->As<RE::Actor>() : nullptr;

            if (!selectedActor) {
                logger::warn("Selected reference is not an actor");
            }
            else {
                auto actorBase = selectedActor->GetActorBase();
                if (!actorBase) {
                    logger::warn("Selected actor missing base");
                }
                else {
                    const auto edid = clib_util::editorID::get_editorID(actorBase);

                    Follower::FollowerData* data = Follower::FollowerData::GetFollowerDataByEDID(edid);

                    if (data) {
                        logger::warn("Follower with EDID {} already exists, skipping import", edid);
                    }
                    else {
                        const auto charID = RE::BGSSaveLoadManager::GetSingleton()->currentCharacterID;

                        auto configPath = Follower::GetConfigDir(charID) + "\\" + edid + ".json";

                        Follower::FollowerData::followersData.emplace_back(edid, configPath);

                        data = &Follower::FollowerData::followersData.back();

                        globals::importedFollowerEDIDs.push_back(edid);

                        Follower::saveConfiguration(*data, data->configPath, false);

                        logger::info("Created follower data for {}", edid);

                        // refresh the menu's list so the new follower shows up immediately
                        g_followers = GetAllFollowerActors();
                    }
                }
            }
        }

        if (ImGuiMCP::IsItemHovered()) {
            ImGuiMCP::SetTooltip("Import The NPC currently selected in console");
        }

        ImGuiMCP::SameLine();

        static int selectedFollower = -1;

        ImGuiMCP::ImVec2 avail;
        ImGuiMCP::GetContentRegionAvail(&avail);

        ImGuiMCP::SetNextItemWidth(avail.x * 0.5f);

        if (ImGuiMCP::BeginCombo("Followers", "Select Follower")) {
            for (int i = 0; i < (int)g_followers.size(); i++) {
                const auto& entry = g_followers[i];
                auto actorCheck = entry.actor.get().get();
                if (!actorCheck) continue;

                bool isSelected = (selectedFollower == i);
                if (ImGuiMCP::Selectable(entry.edid.c_str(), isSelected))
                    selectedFollower = i;
                if (isSelected)
                    ImGuiMCP::SetItemDefaultFocus();
            }
            ImGuiMCP::EndCombo();
        };

        if (selectedFollower < 0 || selectedFollower >= (int)g_followers.size())
            return;

        auto& entry = g_followers[selectedFollower];
        RE::Actor* actor = entry.actor.get().get();

        RE::ActorValueOwner* avOwner = actor->AsActorValueOwner(); 

        if (!actor || !actor->Is3DLoaded())
            return;

        if (lastActor != actor) {
            lastActor = actor;
            initialized = false;
            skillPointsSelected = false;
            perks.clear();
            spells.clear();
        }

        Follower::FollowerData* fData = Follower::FollowerData::GetFollowerDataByEDID(entry.edid);
        if (!fData)
            return;


        if (!initialized) {
            getPerksForNPC(actor, perks);
            getSpellsForNPC(actor, spells);
            tempSkillPoints = fData->skillPoints;
            if (tempSkillPoints > 5)
                tempSkillPoints = 5;
            initialized = true;

            int actorLvl = fData->level;  

            int actorPotentialLvl = actorLvl + fData->skillPoints * 5; 

            auto player = RE::PlayerCharacter::GetSingleton(); 

            auto playerLvl = player->GetLevel(); 

            int halfPlayerLvl = playerLvl / 2;

            if (halfPlayerLvl > actorPotentialLvl ) {
                applyLevelBoost(actorPotentialLvl, halfPlayerLvl, fData); 
            }

        }

        ImGuiMCP::SameLine();

        ImGuiMCP::ImGuiColorEditFlags flags =
            ImGuiMCP::ImGuiColorEditFlags_NoAlpha |
            ImGuiMCP::ImGuiColorEditFlags_NoTooltip;

        if (ImGuiMCP::ColorButton(
            "##FollowerColorBtn",
            fData->color,
            flags,
            ImGuiMCP::ImVec2(40.0f, 40.0f)))
        {
            ImGuiMCP::OpenPopup("ColorPicker");
        }

        if (ImGuiMCP::BeginPopup("ColorPicker"))
        {
            if (ImGuiMCP::ColorPicker4(
                "##Picker",
                (float*)&fData->color,
                ImGuiMCP::ImGuiColorEditFlags_NoAlpha)) {
                Follower::saveConfiguration(*fData, fData->configPath, true);
            }

            ImGuiMCP::EndPopup();
        }

     

        if (ImGuiMCP::IsItemHovered())
            ImGuiMCP::SetTooltip("Spend Skill Points");

        ImGuiMCP::PushStyleColor(ImGuiMCP::ImGuiCol_Text, fData->color);
        FontAwesome::PushSolid();


        ImGuiMCP::Text("%s (Level %d)", entry.edid.c_str(), fData->level);
        ImGuiMCP::PopStyleColor();

        ImGuiMCP::SameLine();

        if (fData->className.empty())
            fData->className = "Default";

        ImGuiMCP::GetContentRegionAvail(&avail);

        ImGuiMCP::SetNextItemWidth(avail.x * 0.5f);

        if (ImGuiMCP::BeginCombo("Class", fData->className.c_str()))
        {
            for (auto& tmpl : settings::ClassTemplate::allTemplates)
            {
                bool isSelected = (fData->className == tmpl.className);

                if (ImGuiMCP::Selectable(tmpl.className.c_str(), isSelected))
                {
                    if (fData->className != tmpl.className)
                    {
                        fData->className = tmpl.className;
                        Follower::saveConfiguration(*fData, fData->configPath, false);
                        Follower::FollowerData::ApplyAllProgressions(actor);
                        initialized = false; // forces perks/spells list to refresh for the new class
                    }
                }

                if (isSelected)
                    ImGuiMCP::SetItemDefaultFocus();
            }
            ImGuiMCP::EndCombo();
        }

        if (ImGuiMCP::IsItemHovered())
            ImGuiMCP::SetTooltip(
                "Create custom classes by copying the Default.json file, renaming it "
                "(e.g. Ice Mage), and editing its perks/spells.\n"
                "skse\\plugins\\FollowerLevelingSystemRedone\\"
            );

        if (tempSkillPoints == 0 && skillPointsSelected) {
            ImGuiMCP::SameLine();
            if (ImGuiMCP::Button("Level Up")) {
                fData->skillPoints -= 5;
                fData->level++; 
                Follower::saveConfiguration(*fData, fData->configPath, false);
                Follower::FollowerData::increaseActorHealthStaminaMGK(actor, 5); 

                skillPointsSelected = false;
                initialized = false;
                Follower::FollowerData::ApplyAllProgressions(actor);
            }
            if (ImGuiMCP::IsItemHovered())
                ImGuiMCP::SetTooltip("Spend Skill Points");
        }

        ImGuiMCP::Separator();
        FontAwesome::PushSolid();

        displayVital(actor, RE::ActorValue::kHealth, healthIcon, { 1.0f, 0.0f, 0.0f, 1.0f });
        ImGuiMCP::SameLine();
        displayVital(actor, RE::ActorValue::kMagicka, magickaIcon, { 0.0f, 0.5f, 1.0f, 1.0f });
        ImGuiMCP::SameLine();
        displayVital(actor, RE::ActorValue::kStamina, staminaIcon, { 0.4f, 1.0f, 0.4f, 1.0f });

        ImGuiMCP::Separator();
        ImGuiMCP::Spacing();

        ImGuiMCP::TextColored(fData->color, "Skills");
        ImGuiMCP::SameLine();
        float right = ImGuiMCP::GetWindowContentRegionMax().x;
        ImGuiMCP::SetCursorPosX(right - 545.0f);
        ImGuiMCP::TextColored(fData->color, "   SkillPoints: %d", tempSkillPoints);

        auto SkillRow = [&](const char* name, RE::ActorValue av)
            {
                const auto avAsInt = static_cast<int>(av);

                ImGuiMCP::PushID(avAsInt);

                ImGuiMCP::Text("%s", name);

                ImGuiMCP::SameLine(170.0f);

                ImGuiMCP::Text("%.0f", avOwner->GetActorValue(av));

                ImGuiMCP::SameLine();

                bool canIncrement = tempSkillPoints > 0;
                ImGuiMCP::BeginDisabled(!canIncrement);

                ImGuiMCP::PushStyleColor(
                    ImGuiMCP::ImGuiCol_Button,
                    canIncrement ? fData->color :
                    ImGuiMCP::ImVec4{ 0, 0, 0, 0 });

                ImGuiMCP::PushStyleColor(
                    ImGuiMCP::ImGuiCol_ButtonHovered,
                    Brighten(fData->color, 1.25f));

                ImGuiMCP::PushStyleColor(
                    ImGuiMCP::ImGuiCol_ButtonActive,
                    Darken(fData->color, 0.8f));

                if (ImGuiMCP::SmallButton("+") && canIncrement) {
                    RE::BSFixedString avName = Follower::FollowerData::ActorValueToString(av);

                    float newValue = avOwner->GetActorValue(av) + 1.0f;

                    utility::PapyrusSetActorValue(actor, avName, newValue);

                    tempSkillPoints--;
                    skillPointsSelected = true;
                }

                ImGuiMCP::PopStyleColor(3);
                ImGuiMCP::EndDisabled();

                ImGuiMCP::SameLine();

                bool canDecrement =
                    skillPointsSelected &&
                    avOwner->GetActorValue(av) > 0 &&
                    tempSkillPoints < fData->skillPoints;

                ImGuiMCP::BeginDisabled(!canDecrement);

                ImGuiMCP::PushStyleColor(
                    ImGuiMCP::ImGuiCol_Button,
                    canDecrement ? ImGuiMCP::ImVec4{ 0.85f, 0.2f, 0.2f, 1.0f } :
                    ImGuiMCP::ImVec4{ 0, 0, 0, 0 });

                ImGuiMCP::PushStyleColor(
                    ImGuiMCP::ImGuiCol_ButtonHovered,
                    ImGuiMCP::ImVec4{ 0.95f, 0.3f, 0.3f, 1.f });

                ImGuiMCP::PushStyleColor(
                    ImGuiMCP::ImGuiCol_ButtonActive,
                    ImGuiMCP::ImVec4{ 0.75f, 0.15f, 0.15f, 1.f });

                if (ImGuiMCP::SmallButton("-") && canDecrement) {
                    RE::BSFixedString avName = Follower::FollowerData::ActorValueToString(av);

                    float newValue = avOwner->GetActorValue(av) - 1.0f;

                    utility::PapyrusSetActorValue(actor, avName, newValue);

                    tempSkillPoints++;

                    if (tempSkillPoints >= 5)
                        skillPointsSelected = false;
                }

                ImGuiMCP::PopStyleColor(3);
                ImGuiMCP::EndDisabled();

                ImGuiMCP::PopID();
         };


        ImGuiMCP::Columns(2, nullptr, false);

        SkillRow("One-Handed", RE::ActorValue::kOneHanded);
        SkillRow("Two-Handed", RE::ActorValue::kTwoHanded);
        SkillRow("Block", RE::ActorValue::kBlock);
        SkillRow("Heavy Armor", RE::ActorValue::kHeavyArmor);
        SkillRow("Archery", RE::ActorValue::kArchery);
        SkillRow("Light Armor", RE::ActorValue::kLightArmor);

        ImGuiMCP::NextColumn();

        SkillRow("Sneak", RE::ActorValue::kSneak);
        SkillRow("Destruction", RE::ActorValue::kDestruction);
        SkillRow("Restoration", RE::ActorValue::kRestoration);
        SkillRow("Conjuration", RE::ActorValue::kConjuration);
        SkillRow("Illusion", RE::ActorValue::kIllusion);
        SkillRow("Alteration", RE::ActorValue::kAlteration);

        ImGuiMCP::Columns(1);

        ImGuiMCP::Separator();
        ImGuiMCP::Spacing();

        ImGuiMCP::TextColored(fData->color, "Perks");
        ImGuiMCP::SameLine();
        float rightSpells = ImGuiMCP::GetWindowContentRegionMax().x;
        ImGuiMCP::SetCursorPosX(rightSpells - 535.0f);
        ImGuiMCP::TextColored(fData->color, "Spells");

        float childWidth = 500.0f;
        float childHeight = 260.0f;

        ImGuiMCP::PushStyleVar(ImGuiMCP::ImGuiStyleVar_ItemSpacing, ImGuiMCP::ImVec2(10.f, 2.f));

        const int cols = 3;
        int i = 0;

        ImGuiMCP::BeginChild("PerkList", ImGuiMCP::ImVec2(childWidth, childHeight), true);

        for (const auto& [perk, descrip] : perks)
        {
            ImGuiMCP::BeginGroup();

            ImGuiMCP::Text("%s", perk.c_str());

            if (ImGuiMCP::IsItemHovered())
                ImGuiMCP::SetTooltip("%s", descrip.c_str());

            ImGuiMCP::EndGroup();

            if (++i % cols != 0)
                ImGuiMCP::SameLine();
            else
                ImGuiMCP::NewLine();
        }

        ImGuiMCP::EndChild();

        ImGuiMCP::SameLine();

        ImGuiMCP::BeginChild("SpellList", ImGuiMCP::ImVec2(childWidth, childHeight), true);

        int j = 0;

        for (const auto& [spell, desc] : spells)
        {
            ImGuiMCP::BeginGroup();

            ImGuiMCP::Text("%s", spell.c_str());

            ImGuiMCP::EndGroup();

            if (++j % cols != 0)
                ImGuiMCP::SameLine();
            else
                ImGuiMCP::NewLine();
        }

        ImGuiMCP::EndChild();

        ImGuiMCP::PopStyleVar();
    }


    void displayVital(RE::Actor* actor, RE::ActorValue actorValue, const std::string& icon, ImGuiMCP::ImVec4 color) {

        if (!actor) return;
        ImGuiMCP::PushStyleColor(ImGuiMCP::ImGuiCol_Text, color);
        ImGuiMCP::Text("%s", icon.c_str());
        ImGuiMCP::PopStyleColor();
        ImGuiMCP::SameLine();
        ImGuiMCP::PushStyleColor(ImGuiMCP::ImGuiCol_Text, ImGuiMCP::ImVec4{ 1.0f, 1.0f, 1.0f, 1.0f });
        ImGuiMCP::Text("%.0f", actor->GetActorValueMax(actorValue));
        ImGuiMCP::PopStyleColor();
    }

    void getPerksForNPC(RE::Actor* actor, std::unordered_map<std::string, std::string>& perks) {

        if (!actor) return;

        auto actorBase = actor->GetActorBase();
        if (!actorBase) return;

   
        int numPerks = actorBase->perkCount;

        for (int i = 0; i < numPerks; i++) {
            RE::BGSPerk* perk = actorBase->perks[i].perk;

            if (!perk) continue;

           auto perkOrigin = perk->GetDescriptionOwnerFile(); 

           std::string modName = perkOrigin ? perkOrigin->fileName : "";

           bool isVanillaPerk = utility::isVanilla(modName); 

           if (!isVanillaPerk)
               continue;
    
            std::string name(perk->fullName.c_str());

            RE::BSString desc;
            perk->GetDescription(desc, perk);

            if (desc.c_str() && desc.c_str()[0] != '\0')
            {
                perks[name] = std::string(desc.c_str());
                logger::info("perk {} and its descrip {} ", name, desc.c_str());
            }
        }
    }

    void getSpellsForNPC(RE::Actor* actor, std::unordered_map<std::string, std::string>& spells) {

        if (!actor) return;

        auto actorBase = actor->GetActorBase();

        if (!actorBase) return;

        int numberOfAddedSpells = actor->GetActorRuntimeData().addedSpells.size();

        // added spells
        for (int i = 0; i < numberOfAddedSpells; i++) {
            RE::SpellItem* spell = actor->GetActorRuntimeData().addedSpells[i];

            if (!spell) continue;

            auto spellOrigin = spell->GetDescriptionOwnerFile();

            std::string modName = spellOrigin ? spellOrigin->fileName : "";

            bool isVanillaSpell = utility::isVanilla(modName);

            if (!isVanillaSpell)
                continue;

            std::string spellName = spell->fullName.c_str();

            RE::BSString desc;
            spell->GetDescription(desc, spell);

            spells[spellName] = std::string(desc.c_str());
            logger::info("spell {} and its descrip {} ", spellName, desc.c_str());
        }

        if (actorBase->actorEffects)
        {
            //base spells
            int numberOfBaseSpells = actorBase->actorEffects->numSpells;

            for (int i = 0; i < numberOfBaseSpells; i++) {

                RE::SpellItem* spell = actorBase->actorEffects->spells[i];

                if (spell)
                {
                    auto spellOrigin = spell->GetDescriptionOwnerFile();

                    std::string modName = spellOrigin ? spellOrigin->fileName : "";

                    bool isVanillaSpell = utility::isVanilla(modName);

                    if (!isVanillaSpell)
                        continue;

                    std::string spellName = spell->fullName.c_str();

                    RE::BSString desc;

                    spell->GetDescription(desc, spell);

                    spells[spellName] = std::string(desc.c_str());
                    logger::info("spell {} and its descrip {} ", spellName, desc.c_str());

                }
            }
        }
    }
}



// from my other mmod kept incase I want to make a ini file

/*void saveSettingsToIni() {
      logger::info("Saving ReLight.ini...");

      const std::string path = "Data\\SKSE\\Plugins\\ReLight.ini";
      std::ofstream outFile(path, std::ios::trunc);

      if (!outFile.is_open()) {
          logger::error("Failed to open {} for writing!", path);
          return;
      }

      outFile << "; ReLight INI\n";
      outFile << "; Logging Level (0: critical, 1: warnings/errors, 2: info)\n";
      outFile << "loggingLevel=" << loggingLevel << "\n\n";

      outFile << "; disable light references for carryable torches(default = true)\n";
      outFile << "disableTorchLights=" << (disableTorchLights ? "true" : "false") << "\n\n";

      outFile << "; remove fake glow orbs (default = true)\n";
      outFile << "removeFakeGlowOrbs=" << (removeFakeGlowOrbs ? "true" : "false") << "\n\n";

      outFile << "; add esps by name to undisable their lights (usually not needed)\n";
      outFile << "whitelist=";
      for (size_t i = 0; i < whitelist.size(); i++) {
          outFile << whitelist[i];
          if (i + 1 < whitelist.size()) outFile << ",";
      }
      outFile << "\n\n";

      outFile << "; exclude specific nodes\n";
      for (auto& node : exclusionList)
          outFile << node << "\n";

      outFile << "\n; exclude partial nodes\n";
      for (auto& node : exclusionListPartialMatch)
          outFile << node << "\n";

      outFile << "\n; priority list (higher = first match. Usefull for candlechandelier ect to get correct lighting)\n";
      for (auto& node : priorityList)
          outFile << node << "\n";

      outFile.close();
      logger::info("ReLight.ini saved successfully!");

  }*/