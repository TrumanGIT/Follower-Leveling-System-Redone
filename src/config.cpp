#include "config.hpp"
#include "Utility.hpp"

namespace settings {

    std::array<settings::progressionTree, 12> settings::progressionTree::progressionTrees;

     void parseTemplate()
    {
        std::ifstream file(GetConfigDir());
        if (!file.is_open())
        {
            logger::critical("Failed to open PerksAndSpells.json");
            return;
        }

        nlohmann::json j;
        file >> j;

        LoadAllowedModOrigins(j);

        for (auto& [skillName, skillData] : j.items())
        {
            int index = progressionTree::GetSkillIndex(skillName);
            if (index == -1)
            {
                logger::warn("Unknown skill: {}", skillName);
                continue;
            }

            auto& tree = progressionTree::progressionTrees[index];
            tree.name = skillName;

            for (auto& [levelStr, value] : skillData.items())
            {
                int level = std::stoi(levelStr);

                if (value.contains("perk"))
                {
                    std::string perkName = value["perk"];

                    if (level == 20) tree.perk20 = utility::LookupPerk(perkName);
                    if (level == 40) tree.perk40 = utility::LookupPerk(perkName);
                    if (level == 60) tree.perk60 = utility::LookupPerk(perkName);
                    if (level == 80) tree.perk80 = utility::LookupPerk(perkName);
                    if (level == 100) tree.perk100 = utility::LookupPerk(perkName);
                }

                if (value.contains("spell"))
                {
                    std::string spellName = value["spell"];

                    if (level == 20) tree.spell20 = utility::LookupSpell(spellName);
                    if (level == 40) tree.spell40 = utility::LookupSpell(spellName);
                    if (level == 60) tree.spell60 = utility::LookupSpell(spellName);
                    if (level == 80) tree.spell80 = utility::LookupSpell(spellName);
                  if (level == 100) tree.spell100 = utility::LookupSpell(spellName);
                }
            }

         

            logger::info("Loaded skill tree: {}", skillName);
            tree.print();
        }
    }

}