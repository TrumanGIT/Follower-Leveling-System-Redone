#include "serialization.hpp"
#include "logger.hpp"
#include "followerData.hpp"

namespace Serialization
{
    constexpr std::uint32_t kAddPerks = 'APRK';

    constexpr std::uint64_t kCharUUID = 'CUID';


    constexpr std::uint32_t kVersion = 1;

    PerkData g_perkData;


    void SaveCallback(SKSE::SerializationInterface* a_intfc)
    {
        logger::info("=== SaveCallback called ===");

        // UUID
        if (g_charUUID) {
            logger::info(
                "Saving character UUID: {:016X}",
                *g_charUUID
            );

            if (!a_intfc->OpenRecord(kCharUUID, kVersion)) {
                logger::error("Failed to open char UUID record for saving");
                return;
            }

            if (!a_intfc->WriteRecordData(*g_charUUID)) {
                logger::error("Failed to write char UUID");
            }
        }

        // Perks
        if (!a_intfc->OpenRecord(kAddPerks, kVersion)) {
            logger::error("Failed to open perk record for saving");
            return;
        }

        if (!g_perkData.Save(a_intfc)) {
            logger::error("Failed to save perk data");
        }
    }

    void LoadCallback(SKSE::SerializationInterface* a_intfc)
    {
        g_charUUID.reset();

        std::uint32_t type, version, length;
        bool foundUUID = false;

        while (a_intfc->GetNextRecordInfo(type, version, length))
        {
            if (version != kVersion) {
                logger::warn("Data version mismatch, skipping record");
                continue;
            }

            switch (type)
            {
            case kAddPerks:
                g_perkData.Load(a_intfc);
                break;

            case kCharUUID:
            {
                std::uint64_t id;

                if (a_intfc->ReadRecordData(id)) {
                    g_charUUID = id;
                    foundUUID = true;

                    logger::info(
                        "Loaded char UUID: {:016X}",
                        id
                    );
                }
                else {
                    logger::error("Failed to read char UUID");
                }

                break;
            }

            default:
                break;
            }
        }

        if (!foundUUID) {
            g_charUUID = GenerateUUID();
            logger::info("No character UUID in save, generated {:016X}", *g_charUUID);
        }

        g_perkData.ApplyAll();

        Follower::parseTemplates(*g_charUUID);
    }

    void RevertCallback(SKSE::SerializationInterface* a_intfc)
    {
        g_perkData.Clear();
        g_charUUID.reset();

        logger::info("Revert: cleared serialization state");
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