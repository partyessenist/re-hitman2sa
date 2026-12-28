#ifndef REH2_INVENTORYAMMO_INLINE_H
#define REH2_INVENTORYAMMO_INLINE_H

#include "engine/zstdlib/zstring.h"

namespace InventoryAmmo
{
enum Source { EquipmentMenu, LevelControl };

inline bool IsSubmachineGun(const char* name)
{
    return !striwcmp(name, "SMG*");
}

// Only Hardballer uses a prefix in both methods. Level control searches
// the entire instance name, including the "gun" inside "Dragunov".
inline int Count(const char* name, int capacity, Source source)
{
    if (!striwcmp(name, "GunHardballer*"))
        return capacity * 12;
    if (source == EquipmentMenu ? !striwcmp(name, "Gun*") : stristr(name, "Gun") != 0)
        return capacity * 6;
    if (source == EquipmentMenu ? !striwcmp(name, "RifleSniper*") : stristr(name, "RifleSniper") != 0)
        return capacity * 2;
    if (source == EquipmentMenu ? !striwcmp(name, "Rifle*") : stristr(name, "Rifle") != 0)
        return capacity * 4;
    if (source == EquipmentMenu ? IsSubmachineGun(name) : stristr(name, "SMG") != 0)
        return capacity * 4;
    return capacity;
}

}

#endif
