#pragma once

namespace EventSinks
{
	struct LevelIncreaseEventSink : RE::BSTEventSink<RE::LevelIncrease::Event>
	{
		static void RegisterEventSink();

		static LevelIncreaseEventSink* GetSingleton()
		{
			static LevelIncreaseEventSink singleton;
			return &singleton;
		}

	private:
		LevelIncreaseEventSink() = default;
		LevelIncreaseEventSink(const LevelIncreaseEventSink&) = delete;
		LevelIncreaseEventSink(LevelIncreaseEventSink&&) = delete;
		LevelIncreaseEventSink& operator=(const LevelIncreaseEventSink&) = delete;
		LevelIncreaseEventSink& operator=(LevelIncreaseEventSink&&) = delete;

		RE::BSEventNotifyControl ProcessEvent(
			const RE::LevelIncrease::Event* a_event,
			RE::BSTEventSource<RE::LevelIncrease::Event>* a_eventSource) override;
	};

	void InstallEventSinks();
}