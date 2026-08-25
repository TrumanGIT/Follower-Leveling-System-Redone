#include "config.hpp"
#include "Utility.hpp"
#include "Ini.hpp"

namespace settings {

    std::array<settings::progressionTree, 12> settings::progressionTree::progressionTrees;
    std::vector<ClassTemplate> ClassTemplate::allTemplates;   // storage for the static member

    ClassTemplate ParseTemplateFile(const std::string& pathStr)
    {
        ClassTemplate tmpl;

        std::filesystem::path path(pathStr);
        tmpl.className = path.stem().string(); // "Warrior.json" -> "Warrior"

        std::ifstream file(pathStr);
        if (!file.is_open())
        {
            logger::critical("Failed to open {}", pathStr);
            return tmpl;
        }

        nlohmann::json j;
        file >> j;

        for (auto& [skillName, skillData] : j.items())
        {
            int index = progressionTree::GetSkillIndex(skillName);
            if (index == -1)
            {
                logger::warn("Unknown skill: {} in {}", skillName, pathStr);
                continue;
            }

            auto& tree = tmpl.trees[index];
            tree.name = skillName;

            for (auto& [levelStr, value] : skillData.items())
            {
                int level = std::stoi(levelStr);

                if (value.contains("perk"))
                {
                    std::string perkName = value["perk"];
                    if (level == 20)  tree.perk20 = utility::LookupPerk(perkName);
                    if (level == 40)  tree.perk40 = utility::LookupPerk(perkName);
                    if (level == 60)  tree.perk60 = utility::LookupPerk(perkName);
                    if (level == 80)  tree.perk80 = utility::LookupPerk(perkName);
                    if (level == 100) tree.perk100 = utility::LookupPerk(perkName);
                }

                if (value.contains("spell"))
                {
                    std::string spellName = value["spell"];
                    if (level == 20)  tree.spell20 = utility::LookupSpell(spellName);
                    if (level == 40)  tree.spell40 = utility::LookupSpell(spellName);
                    if (level == 60)  tree.spell60 = utility::LookupSpell(spellName);
                    if (level == 80)  tree.spell80 = utility::LookupSpell(spellName);
                    if (level == 100) tree.spell100 = utility::LookupSpell(spellName);
                }
            }

            logger::info("[{}] Loaded skill tree: {}", tmpl.className, skillName);
        }

        return tmpl;
    }

    void parseAllTemplates()
    {
        ClassTemplate::allTemplates.clear();

        IniConfig::LoadAllowedModOrigins(globals::allowedOriginFiles);

        auto paths = GetConfigPaths();

        if (paths.empty())
        {
            logger::critical("No template json files found in config directory.");
            return;
        }

        for (const auto& pathStr : paths)
        {
            try
            {
                ClassTemplate tmpl = ParseTemplateFile(pathStr);
                logger::info("Loaded class template: {}", tmpl.className);
                ClassTemplate::allTemplates.push_back(std::move(tmpl));
            }
            catch (const std::exception& e)
            {
                logger::error("Failed to parse template {}: {}", pathStr, e.what());
            }
        }

        logger::info("Loaded {} class templates total", ClassTemplate::allTemplates.size());
    }

}