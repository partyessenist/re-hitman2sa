#include "hitman2/gui/saveinv.h"
#include "engine/system/sysfile.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/ccom.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include <string.h>

#include "hitman2/gui/saveinv_records.inl"

bool CSaveInv::Save(int slot, int difficulty, bool completed, bool skipStatistics)
{
    // Both Windows and SLUS discard the first result.
    g_pSysInterface->m_engine->GetGlobalCom();
    m_global = g_pSysInterface->m_engine->GetGlobalCom();
    CSaveInventory inventory;
    MYSTR path = GetFileName(slot);
    CHeader entry("Header", g_pSysFile->GetCurrentFileTime(), difficulty, completed);
    CHeader::HeaderData& header = entry.m_header;

    MYSTR current, highest, last;
    CGlobalCom* const& global = m_global;
    if (!global->GetVal("strCurrentScene", current))
        ModuleDebugBreak();
    (char*)current;
    strcpy(header.scene, Crypt(current));
    global->GetVal("strLastCompletedScene", last);
    global->GetVal("strHighestCompletedScene", highest);
    (char*)last;
    strcpy(header.lastCompletedScene, Crypt(last));
    if (stricmp(last, highest) > 0)
    {
        strcpy(header.highestCompletedScene, Crypt(last));
        global->SetVal("strHighestCompletedScene", (char*)last);
    }
    else
        strcpy(header.highestCompletedScene, Crypt(highest));

    inventory.AddHeader(entry);
    // Both weapon loops convert and discard one result before the second lookup.
    for (int i = 0; i < m_chooseable; ++i)
    {
        (char*)GetChooseable(i);
        inventory.AddChooseableWeapon(CChooseableWeapon(Crypt(GetChooseable(i))));
    }
    for (int j = 0; j < m_selected; ++j)
    {
        (char*)GetSelectedWeapon(j);
        inventory.AddSelectedWeapon(CSelectedWeapon(Crypt(GetSelectedWeapon(j))));
    }
    for (int k = 0; k < m_ammo; ++k)
    {
        int count;
        // Windows and SLUS destroy the temporary before passing its pointer.
        const char* name = GetAmmo(k, count);
        inventory.AddAmmo(CAmmo(Crypt(name), count));
    }
    if (completed && !skipStatistics)
    {
        sStatStruct stats;
        for (int level = 0; level < m_statistics; ++level)
        {
            stats = GetStatistics(level);
            inventory.AddStatistics(CStatistics(stats.scene, sStatStruct(stats)));
        }
    }

    if (!inventory.SaveInv(path))
        return false;
    return true;
}

bool CSaveInv::Load(int slot)
{
    MYSTR path = GetFileName(slot);
    m_global = g_pSysInterface->m_engine->GetGlobalCom();
    m_global->SetVal("strCurrentSaveInv", (char*)path, CCOM_TYPE_STRING);
    CSaveInventory inventory;
    if (!inventory.LoadInv(path))
        return false;
    if (inventory.GetPtrHeader(0)->m_header.version < 0xa4)
        return false;
    // Each list destroys one temporary immediately, then uses a second
    // result for the update. Both call sequences also occur on PS2.
    for (int i = 0; i < inventory.GetNrOfChooseableWeapons(); ++i)
    {
        CChooseableWeapon* weapon = inventory.GetPtrChooseableWeapon(i);
        Crypt(weapon->m_name);
        AddChooseableWeapon(Crypt(weapon->m_name));
    }
    for (int j = 0; j < inventory.GetNrOfSelectedWeapons(); ++j)
    {
        CSelectedWeapon* selected = inventory.GetPtrSelectedWeapon(j);
        Crypt(selected->m_name);
        SelectWeapon(Crypt(selected->m_name), false);
    }
    for (int k = 0; k < inventory.GetNrOfAmmo(); ++k)
    {
        CAmmo* ammo = inventory.GetPtrAmmo(k);
        int count = ammo->m_count;
        Crypt(ammo->m_name);
        AddAmmo(Crypt(ammo->m_name), count, true);
    }
    for (int n = 0; n < inventory.GetNrOfStatistics(); ++n)
    {
        const CStatistics* stats = inventory.GetPtrStatistics(n);
        SetStatistics(stats->m_stats);
    }
    return true;
}

CHeader::HeaderData CSaveInv::GetHeader(int slot)
{
    MYSTR path = GetFileName(slot);
    CSaveInventory inventory;
    CHeader::HeaderData result;
    if (!inventory.LoadInv(path))
    {
        result.timestamp = 0;
        result.slot = 0;
        return result;
    }
    CHeader* record = inventory.GetPtrHeader(0);
    if (record)
    {
        const CHeader::HeaderData& header = record->m_header;
        result.flag = header.flag;
        result.timestamp = header.timestamp;
        result.difficulty = header.difficulty;
        result.version = header.version;
        result.slot = slot;
        strcpy(result.scene, Crypt(header.scene));
        strcpy(result.lastCompletedScene, Crypt(header.lastCompletedScene));
        strcpy(result.highestCompletedScene, Crypt(header.highestCompletedScene));
    }
    return result;
}

#include "hitman2/gui/saveinv_storage.inl"
