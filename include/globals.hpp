#pragma once

#include <unordered_set>

namespace globals {

	inline std::unordered_set<std::string> allowedOriginFiles =
	{
		"Skyrim.esm",
		"Update.esm",
		"Dawnguard.esm",
		"Dragonborn.esm",

		// popular perk  overhauls
		"Vokrii - Minimalistic Perks of Skyrim.esp",
		"Adamant.esp",
		"Ordinator - Perks of Skyrim.esp",

		//popular spell overhauls
		"Odin - Skyrim Magic Overhaul.esp"
		"MysticismMagic.esp"
	};

}