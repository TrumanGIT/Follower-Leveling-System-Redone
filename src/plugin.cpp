
#include "plugin.hpp"
#include "logger.hpp"
#include "eventSinks.h"
#include "followerData.hpp"
#include "config.hpp"
#include "utility.hpp"
#include "serialization.hpp"
#include "menu.h"
#include "ini.hpp"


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
        break;
    }
    case SKSE::MessagingInterface::kNewGame:
    {
        Serialization::g_charUUID = Serialization::GenerateUUID();

        logger::info(
            "New game: generated character UUID {:016X}",
            *Serialization::g_charUUID
        );

        break;
    }
    case SKSE::MessagingInterface::kDataLoaded:
    {
        IniConfig::LoadAllowedModOrigins(globals::allowedOriginFiles);
        settings::parseAllTemplates();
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
    logger::info("Fun way to level followers Plugin is Loaded");
    SKSE::GetMessagingInterface()->RegisterListener(MessageHandler);

    auto* serialization = SKSE::GetSerializationInterface();

    UI::Register(); 

    serialization->SetUniqueID('FLSR'); 
    serialization->SetSaveCallback(Serialization::SaveCallback);
    serialization->SetLoadCallback(Serialization::LoadCallback);
    serialization->SetRevertCallback(Serialization::RevertCallback);

    return true;
}
