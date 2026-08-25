#pragma once
#include <unordered_set>

namespace IniConfig
{
    std::filesystem::path GetIniPath();

// Reads allowed mod origins into `out` (clears it first).
// If the ini doesn't exist yet, creates one with sensible defaults.
void LoadAllowedModOrigins(std::unordered_set<std::string>& out);

// Overwrites the ini with the given set of mod origins.
void SaveAllowedModOrigins(const std::unordered_set<std::string>& origins);
}