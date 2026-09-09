#include "followerData.hpp"

namespace Follower {

    std::vector<FollowerData>  FollowerData::followersData;

    void parseTemplates(uint64_t charID)
    {
        logger::info("parseTemplates received charID: {:016X}", charID);
        FollowerData::followersData.clear();
        globals::importedFollowerEDIDs.clear();

        auto paths = GetConfigPaths(charID);

        for (const auto& pathStr : paths)
        {
            std::ifstream file(pathStr);
            if (!file.is_open())
            {
                logger::error("Failed to open {}", pathStr);
                continue;
            }

            try
            {
                nlohmann::json j;
                file >> j;

                FollowerData data = FollowerData::from_json(j);
                data.configPath = pathStr;

                std::string editorID = data.editorID;

                FollowerData::followersData.push_back(std::move(data));

                globals::importedFollowerEDIDs.push_back(editorID);

                logger::info("Loaded follower template: {}", editorID);
            }
            catch (const std::exception& e)
            {
                logger::error("JSON parse failed {}: {}", pathStr, e.what());
            }
        }

        logger::info("Loaded {} follower templates", FollowerData::followersData.size());

    }

    bool saveConfiguration(const FollowerData& followerData, const std::string& configPath, bool colorOnly)
    {
        try
        {
            nlohmann::json j = FollowerData::to_json(followerData, colorOnly);

            std::filesystem::path path(configPath);
            std::filesystem::create_directories(path.parent_path());

            std::ofstream file(path);
            if (!file.is_open())
            {
                logger::error("Failed to open file for writing: {}", configPath);
                return false;
            }

            file << j.dump(4); 
            file.close();

            logger::info("Saved follower config: {}", configPath);
            return true;
        }
        catch (const std::exception& e)
        {
            logger::error("Save failed for {}: {}", configPath, e.what());
            return false;
        }
    }
}