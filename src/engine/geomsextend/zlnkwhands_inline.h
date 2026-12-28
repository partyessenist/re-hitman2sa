#ifndef REH2_ZLNKWHANDS_INLINE_H
#define REH2_ZLNKWHANDS_INLINE_H

#include "zlnkwhands.h"
#include "engine/zstdlib/zbonecontrol.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"

// Both the immediate and queued reloads clamp the resulting load to
// capacity. Only their callers decide whether to debit the reserve.
static inline int ReloadTransfer(int capacity, int reserve, int loaded)
{
    return (capacity < loaded + reserve ? capacity : loaded + reserve) - loaded;
}

// Shared tail of the force paths in ZLNKWHANDS and ZPlayer.
// Both attachment calls must dispatch through the owner's virtual table.
inline void ZLNKWHANDS::AttachForcedItem(ZItem* item, HandSide side)
{
    if (!item)
    {
        if (side == RightHand)
            AttachRHandItem(0);
        else
            AttachLHandItem(0);
    }
    else
    {
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(item);
        if (side == RightHand)
            AttachRHandItem(ref);
        else
            AttachLHandItem(ref);
        item->SetState(IS_NORMAL, 0);
    }
}

// The multiplier fields use a different order from SBoneDefinition::BodyPart.
namespace DamageSlot
{
    enum
    {
        Unassigned, LeftArm, RightArm, LeftLeg, RightLeg,
        Torso, Head, Face, LeftHand, RightHand
    };
}

// Sharing this selection is provisional. The two tables retain distinct
// spelling and capitalization for some animation names.
static inline const char* HitAnimation(ZLNKWHANDS* owner,
    ZIKLNKOBJ::SIKBoneCollision* collision, bool big, bool hm2)
{
    const char* name = 0;
    switch (collision->bodyPart)
    {
    case BodyPart::Unassigned:
        if (big)
        {
            if (hm2)
                name = collision->positive ? "*HitShoulderLeftFrontBig" : "*HitSoulderLeftBackBig";
            else
                name = collision->positive ? "*HitShoulderLeftFrontBig" : "*HitShoulderLeftBackBig";
        }
        else
        {
            if (hm2)
                name = collision->positive ? "UB_HitShoulderLeftFront" : "UB_HitShoulderLeftBack";
            else
                name = collision->positive ? "*HitShoulderLeftFrontSmall" : "*HitShoulderLeftBackSmall";
        }
        break;
    case BodyPart::LeftHand: case BodyPart::LeftArm:
        if (big)
        {
            if (hm2)
                name = collision->positive ? "*HitShoulderLeftFrontBig" : "*HitSoulderLeftBackBig";
            else
                name = collision->positive ? "*HitShoulderLeftFrontBig" : "*HitShoulderLeftBackBig";
        }
        else
            name = collision->positive ? "*HitShoulderLeftFront" : "*HitShoulderLeftBack";
        break;
    case BodyPart::RightHand: case BodyPart::RightArm:
        if (big)
            name = collision->positive ? "*HitShoulderRightFrontBig" : "*HitShoulderRightBackBig";
        else
        {
            if (hm2)
                name = collision->positive ? "UB_HitShoullderRightBack" : "UB_HitShoulderRightFront";
            else
                name = collision->positive ? "*HitShoulderRightBack" : "*HitShoulderRightfRONT";
        }
        break;
    case BodyPart::LeftLeg:
        if (big)
            name = collision->positive ? "*HitLegLeftFrontBig" : "*HitLegLeftBackBig";
        else
            name = collision->positive ? "*HitLegLeftFrontSmall" : "*HitLegLeftBackSmall";
        break;
    case BodyPart::RightLeg:
        if (big)
            name = collision->positive ? "*HitLegRightFrontBig" : "*HitLegRightBackBig";
        else
            name = collision->positive ? "*HitLegRightFrontSmall" : "*HitLegRightBackSmall";
        break;
    case BodyPart::Torso:
        if (big)
            name = collision->positive ? "*HitTorsoFrontBig" : "*HitTorsoBackBig";
        else
        {
            if (hm2)
                name = collision->positive ? "UB_HitTorsoFront" : "UB_HitTorsoBack";
            else
                name = collision->positive ? "*HitTorsoFrontSmall" : "*HitTorsoBackSmall";
        }
        break;
    case BodyPart::Head: case BodyPart::Face:
        name = "*HitHeadFrontSmall";
        break;
    }
    if (!owner->GetAnim(name))
        name = collision->positive ? "*Hit*Front*" : "*Hit*Back*";
    return name;
}

#endif
