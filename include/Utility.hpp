#pragma once

#include "logger.hpp"
#include "serialization.hpp"

namespace utility {

	inline bool AddBasePerk(RE::Actor* a_actor, RE::BGSPerk* a_perk)
	{
		if (!a_actor) {
		//	a_vm->TraceStack("Actor is None", a_stackID);
			return false;
		}

		if (!a_perk) {
		//	a_vm->TraceStack("Perk is None", a_stackID);
			return false;
		}

	
	
	}

	/*bool AddBaseSpell(STATIC_ARGS, RE::Actor* a_actor, RE::SpellItem* a_spell)
	{
		if (!a_actor) {
			a_vm->TraceStack("Actor is None", a_stackID);
			return false;
		}
		if (!a_spell) {
			a_vm->TraceStack("Spell is None", a_stackID);
			return false;
		}

		const auto actorbase = a_actor->GetActorBase();
		const auto actorEffects = actorbase ? actorbase->GetSpellList() : nullptr;

		if (actorEffects && actorEffects->AddSpell(a_spell)) {
			if (const auto combatController = a_actor->combatController; combatController && combatController->inventory) {
				combatController->inventory->dirty = true;
			}
			if (actorbase->IsPlayer() || a_spell->GetSpellType() == RE::MagicSystem::SpellType::kLeveledSpell) {
				RE::SpellsLearned::SendEvent(a_spell);
			}
			return true;
		}

		return false;
	}*/

	
	inline RE::SpellItem* LookupSpell(const std::string& edid)
	{
		auto* form = RE::TESForm::LookupByEditorID(edid);

		auto* spell = form ? form->As<RE::SpellItem>() : nullptr;

		if (!spell)
		{
			logger::warn("Spell not found or invalid EDID: {}", edid);
		}
		else
		{
			logger::info("Found spell: {}", edid);
		}

		return spell;
	};

	inline RE::BGSPerk* LookupPerk(const std::string& edid)
	{
		auto* form = RE::TESForm::LookupByEditorID(edid);

		auto* perk = form ? form->As<RE::BGSPerk>() : nullptr;

		if (!perk)
		{
			logger::warn("Perk not found or invalid EDID: {}", edid);
		}
		else
		{
			logger::info("Found perk: {}", edid);
		}

		return perk;
	};

	inline void PapyrusSetActorValue(RE::TESObjectREFR* a_ref, RE::BSFixedString valueName, float value)
	{
		auto actor = a_ref ? a_ref->As<RE::Actor>() : nullptr;
		if (!actor || valueName.empty()) {
			return;
		}

		using func_t = std::int64_t(*)(
			std::int64_t,
			std::uint32_t,
			RE::Actor*,
			const char**,
			float
			);

		static REL::Relocation<func_t> func{
			REL::VariantID(53921, 54743, 0x9865D0)
		};

		const char* avName = valueName.c_str();

		func(0, 0, actor, &avName, value);
	}

	//0005C84E
	inline RE::TESFaction* currentFollowerFaction = nullptr;
	inline constexpr RE::FormID currentFollowerFactionID = 0x0005C84E;

	inline void Initialize()
	{
		auto* dataHandler = RE::TESDataHandler::GetSingleton();
		if (!dataHandler) {
			logger::warn("TESDataHandler not found.");
			return;
		}

		auto* form = dataHandler->LookupForm(currentFollowerFactionID, "Skyrim.esm");
		currentFollowerFaction = form ? form->As<RE::TESFaction>() : nullptr;

		if (!currentFollowerFaction) {
			logger::warn("Failed to find follower faction");
		}
		else {
			logger::info("Follower faction loaded");
		}
	}

}