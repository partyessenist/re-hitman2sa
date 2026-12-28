#ifndef REH2_HITINFO_H
#define REH2_HITINFO_H

struct COLI;
class ZGEOM;

// CanPenetrate payload. The name is provisional. The Windows result store is one byte.
struct SPenetrationQuery
{
    ZGEOM* weapon;
    bool allowed;
};

// Sent by ZSHOTOBJ to the actor and vehicle projectile handlers. Field names are provisional.
struct SHitInfo
{
    COLI* collision;
    unsigned int shot;
    unsigned int item;
    unsigned int source;
    unsigned int weapon;
};

#endif
