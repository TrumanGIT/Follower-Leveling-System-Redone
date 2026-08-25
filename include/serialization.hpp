#pragma once

namespace Serialization
{

    inline std::optional<std::uint64_t> g_charUUID;

    class PerkData
    {
   

    public:
        std::map<RE::FormID, std::vector<RE::FormID>> data;

        void Add(RE::FormID actor, RE::FormID perk)
        {
            data[actor].push_back(perk);
        }

        void Clear() { data.clear(); }

        bool Save(SKSE::SerializationInterface* intfc) const
        {
            const std::size_t actorCount = data.size();
            if (!intfc->WriteRecordData(actorCount))
                return false;

            for (auto& [actorID, perks] : data)
            {
                if (!intfc->WriteRecordData(actorID))
                    return false;
                std::size_t perkCount = perks.size();
                if (!intfc->WriteRecordData(perkCount))
                    return false;
                for (auto perkID : perks)
                    if (!intfc->WriteRecordData(perkID))
                        return false;
            }
            return true;
        }

        bool Load(SKSE::SerializationInterface* intfc)
        {
            data.clear();
            std::size_t actorCount = 0;
            if (!intfc->ReadRecordData(actorCount))
                return false;

            for (std::size_t i = 0; i < actorCount; i++)
            {
                RE::FormID rawActorID = 0;
                if (!intfc->ReadRecordData(rawActorID))
                    return false;

                RE::FormID actorID = 0;
                if (!intfc->ResolveFormID(rawActorID, actorID))
                    continue;  

                std::size_t perkCount = 0;
                if (!intfc->ReadRecordData(perkCount))
                    return false;

                auto& vec = data[actorID];
                for (std::size_t j = 0; j < perkCount; j++)
                {
                    RE::FormID rawPerkID = 0, perkID = 0;
                    if (!intfc->ReadRecordData(rawPerkID))
                        return false;
                    if (!intfc->ResolveFormID(rawPerkID, perkID))
                        continue;
                    vec.push_back(perkID);
                }
            }
            return true;
        }

        // Matches reference repo's Process() — applies entries too
        void ApplyAll()
        {
            for (auto& [actorID, perks] : data)
            {
                auto actor = RE::TESForm::LookupByID<RE::Actor>(actorID);
                if (!actor) continue;

                auto base = actor->GetActorBase();
                if (!base) continue;

                for (auto perkID : perks)
                {
                    auto perk = RE::TESForm::LookupByID<RE::BGSPerk>(perkID);
                    if (!perk) continue;

                    if (base->AddPerk(perk, 1))
                    {
                        // Apply each perk entry — reference repo does this
                        for (const auto& perkEntry : perk->perkEntries)
                            if (perkEntry)
                                perkEntry->ApplyPerkEntry(actor);

                        actor->OnArmorActorValueChanged();
                    }
                }
            }
        }
    };

    extern PerkData g_perkData;

  
        
    inline std::uint64_t GenerateUUID()
    {
        std::random_device rd;
        std::mt19937_64 gen(rd());
        std::uniform_int_distribution<std::uint64_t> dist;
        return dist(gen);
    }


    void SaveCallback(SKSE::SerializationInterface*);
    void LoadCallback(SKSE::SerializationInterface*);
    void RevertCallback(SKSE::SerializationInterface*);
    void AddPerkToActor(RE::Actor*, RE::BGSPerk*);
}