#include "serialization.hpp"
#include "logger.hpp"

namespace Serialization
{
    constexpr std::uint32_t kAddPerks = 'APRK';
    constexpr std::uint32_t kVersion = 1;

    PerkData g_perkData;

    void SaveCallback(SKSE::SerializationInterface* a_intfc)
    {
        if (!a_intfc->OpenRecord(kAddPerks, kVersion)) {
            logger::error("Failed to open perk record for saving");
            return;
        }
        if (!g_perkData.Save(a_intfc))
            logger::error("Failed to save perk data");
    }

    void LoadCallback(SKSE::SerializationInterface* a_intfc)
    {
        std::uint32_t type, version, length;
        while (a_intfc->GetNextRecordInfo(type, version, length))
        {
            if (version != kVersion) {
                logger::warn("Perk data version mismatch, skipping");
                continue;
            }
            switch (type)
            {
            case kAddPerks:
                g_perkData.Load(a_intfc);
                break;
            default:
                break;
            }
        }
        g_perkData.ApplyAll();
    }

    void RevertCallback(SKSE::SerializationInterface* a_intfc)
    {
        g_perkData.Clear();
    }

    void AddPerkToActor(RE::Actor* actor, RE::BGSPerk* perk)
    {
        if (!actor || !perk) return;

        g_perkData.Add(actor->GetFormID(), perk->GetFormID());

        if (auto base = actor->GetActorBase(); base) {
            if (base->AddPerk(perk, 1)) {
                for (const auto& perkEntry : perk->perkEntries)
                {
                    logger::info("perkEntry ptr {:p}", (void*)perkEntry);

                    if (perkEntry)
                    {
                        logger::info("Applying perk entry");
                        perkEntry->ApplyPerkEntry(actor);
                        logger::info("Applied perk entry");
                    }
                }
            }
        }
    }
}