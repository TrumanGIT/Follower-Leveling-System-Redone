
#include "plugin.hpp"
#include "logger.hpp"
#include "eventSinks.h"
#include "followerData.hpp"
#include "config.hpp"
#include "utility.hpp"
#include "Serialization.hpp"
#include "menu.h"


static void MessageHandler(SKSE::MessagingInterface::Message* msg) {
    switch (msg->type) {
    case SKSE::MessagingInterface::kPostLoad:
    {
        break;
    }
    case SKSE::MessagingInterface::kSaveGame: 
    {
		break;
    }
    case SKSE::MessagingInterface::kPreLoadGame:
    {
        break;
    }
    case SKSE::MessagingInterface::kPostLoadGame:
    {
        // for loading the right data based on the characters current save
        auto mgr = RE::BGSSaveLoadManager::GetSingleton();
        auto id = mgr->currentCharacterID;

        Follower::parseTemplates(id);
        logger::info("postLoadGame called"); 
        break;
    }
    case SKSE::MessagingInterface::kNewGame:
    {
        break;
    }
    case SKSE::MessagingInterface::kDataLoaded:
    {
        settings::parseTemplate();
        EventSinks::InstallEventSinks(); 
        utility::Initialize(); 
        break;
    }
    default:
        break;
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* skse) {
    SKSE::Init(skse);
    setupLog(spdlog::level::info);
    logger::info("Relight Plugin is Loaded");
    SKSE::GetMessagingInterface()->RegisterListener(MessageHandler);

    auto* serialization = SKSE::GetSerializationInterface();

    UI::Register(); 

    serialization->SetUniqueID('FLSR'); // MUST be unique for your mod
    serialization->SetSaveCallback(Serialization::SaveCallback);
    serialization->SetLoadCallback(Serialization::LoadCallback);
    serialization->SetRevertCallback(Serialization::RevertCallback);

    return true;
}
