#include "eventSinks.h"
#include "logger.hpp"
#include "utility.hpp"
#include <ClibUtil/EditorID.hpp>
#include "followerData.hpp"
#include "config.hpp"

namespace EventSinks
{
	void LevelIncreaseEventSink::RegisterEventSink() {
		RE::LevelIncrease::GetEventSource()->AddEventSink(LevelIncreaseEventSink::GetSingleton());
		logger::info("LevelIncreaseEventSink registered");
	}
	RE::BSEventNotifyControl LevelIncreaseEventSink::ProcessEvent(
		const RE::LevelIncrease::Event*,
		RE::BSTEventSource<RE::LevelIncrease::Event>*)
	{
		// forms dident initialize properly
		if (!utility::currentFollowerFaction) return RE::BSEventNotifyControl::kContinue;

		auto processLists = RE::ProcessLists::GetSingleton();

		if (!processLists) return RE::BSEventNotifyControl::kContinue;

			for (auto& handle : processLists->highActorHandles) {
				auto actor = handle.get();
				if (!actor || !actor->Is3DLoaded() || actor->IsDead() || actor->IsDisabled() ||
					actor->IsDeleted()) {
					continue;
				}

					if (actor->IsInFaction(utility::currentFollowerFaction)) {

						auto actorBase = actor->GetActorBase(); 

						if (!actorBase) {
							logger::error("actor is in follower faction but no base actor found cant give skill points"); 
							continue;
						}

						const auto edid = clib_util::editorID::get_editorID(actorBase);

						auto* data = Follower::FollowerData::GetFollowerDataByEDID(edid);
						if (!data)
						{
							const auto charID = RE::BGSSaveLoadManager::GetSingleton()->currentCharacterID;

							auto configPath = Follower::GetConfigDir(charID) + "\\" + edid + ".json";

							Follower::FollowerData::followersData.emplace_back(edid, configPath);

							data = &Follower::FollowerData::followersData.back();

							logger::info("Created new follower data for {}", edid);
						}

						data->level++;
						data->skillPoints += 5;

						Follower::saveConfiguration(*data, data->configPath, false);
					
					}
				

			}

		logger::info("event sink called" );

		return RE::BSEventNotifyControl::kContinue;
	}

	void InstallEventSinks()
	{
		LevelIncreaseEventSink::RegisterEventSink();
	}
}