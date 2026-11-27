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

				auto actorBase = actor->GetActorBase();
				if (!actorBase)
				{
					logger::warn("Follower actor missing base");
					continue;
				}

				const auto edid = clib_util::editorID::get_editorID(actorBase);

					if (actor->IsInFaction(utility::currentFollowerFaction) || std::find(globals::importedFollowerEDIDs.begin(),
						globals::importedFollowerEDIDs.end(),
						edid) != globals::importedFollowerEDIDs.end()) {

						auto* data = Follower::FollowerData::GetFollowerDataByEDID(edid);
						if (!data)
						{
							if (!Serialization::g_charUUID) {
								logger::error("Cannot import {}: character UUID is not set", edid);
								continue;
							}

							const auto charID = *Serialization::g_charUUID;

							auto configPath = Follower::GetConfigDir(charID) + "\\" + edid + ".json";

							Follower::FollowerData::followersData.emplace_back(edid, configPath);

							data = &Follower::FollowerData::followersData.back();

							logger::info("Created new follower data for {}", edid);
						}

						data->skillPoints += 5;

						Follower::saveConfiguration(*data, data->configPath, false);

						logger::info("added 5 skill points to follower {}", edid);
					
					}
				

			}

		logger::info("event sink called" );

		globals::menuNeedsRefresh = true;

		return RE::BSEventNotifyControl::kContinue;
	}

	void InstallEventSinks()
	{
		LevelIncreaseEventSink::RegisterEventSink();
	}
}