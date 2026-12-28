#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\checkitem.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/system/uprintf.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsextend/zitem.h"
#include "engine/geomsextend/zlnkwhands.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/zstring.h"
#include "engine/eventsbase/checktrack_inline.h"
#include "engine/zstdlib/reftab_run.h"

// The earlier CheckItem registration names ZCheckItem.
#pragma pack(push, 1)
class ZCheckItem : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void TimeUpdate();
    virtual void SendMessage(unsigned short);

    REF m_track;
    REF m_target;
    REF m_item;
    enum ItemCriteria { SpecificItem, AnyItem };
    enum HoldCriteria { NoMatter, RightHand, LeftHand, EitherHand };
    ItemCriteria m_itemCriteria;
    HoldCriteria m_holdCriteria;
    unsigned short m_found;
    unsigned short m_missing;
    bool m_hide;
    bool m_followCamera;
    bool m_listBroadcast;
    REF m_camera;
    unsigned short m_getFollowGeom;
    unsigned short m_getInventory;
    bool m_hasItem;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_CheckItem_ClassInfo(
    "ZGEOM_CheckItem", sizeof(ZCheckItem), 0, "CheckItem", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::TimeUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZCheckItem>::AllocOne);

void ZCheckItem::Init(ZGEOM*, DBREAD& input)
{
    m_track = static_cast<REF>(input);
    m_target = static_cast<REF>(input);
    m_item = static_cast<REF>(input);
    m_itemCriteria = static_cast<ItemCriteria>(static_cast<int>(input));
    m_holdCriteria = static_cast<HoldCriteria>(static_cast<int>(input));
    m_found = static_cast<unsigned short>(input);
    m_missing = static_cast<unsigned short>(input);
    ReadCheckFlags(input, m_hide, m_followCamera, m_listBroadcast);
    m_getInventory = REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 28);
    if (!m_target)
        m_target = ConvPtr(FindNamedList("TrackLinkObjects"));
    m_hasItem = true;
    m_camera = ReadSceneCom("MainCamera");
    m_getFollowGeom = REH2_REGISTER_MESSAGE("MainCameraControl_GetFollowGeom", 36);
    if (m_hide)
        m_geom->Hide(true);
    if (!ResolveReference(m_track) && !m_followCamera)
    {
        REH2_UPRINTF("WARNING: Track object is NULL for CheckItem rout on %s", m_geom->CalcTotalName(true));
        Remove();
        return;
    }
    if (m_followCamera && !ResolveReference(m_camera))
        Remove();
}

void ZCheckItem::TimeUpdate()
{
    ZLNKWHANDS* track = 0;
    if (!m_followCamera)
        track = (ZLNKWHANDS*)ResolveReference(m_track);
    else
    {
        REF follow;
        if (GetCheckFollowRef(m_camera, m_getFollowGeom, follow) && follow)
            track = (ZLNKWHANDS*)ResolveReference(follow);
        if (!track)
        {
            unsigned int player = ReadSceneCom("HitmanGround");
            track = (ZLNKWHANDS*)ResolveReference(player);
        }
    }

    bool found = false;
    if (track && track->IsDerivedFrom(ZLNKWHANDS::TypeID))
    {
        REFTAB32 items;
        m_geom->SendCommand(track, m_getInventory, &items);
        if (items.Count())
        {
            if (m_itemCriteria == AnyItem)
                found = true;
            else
            {
                RefRun iter;
                REH2_FOR_EACH_REF(&items, iter, ref)
                {
                    if (ref == m_item)
                    {
                        found = true;
                        break;
                    }
                }
            }
        }

        if (found && m_holdCriteria != NoMatter)
        {
            switch (m_holdCriteria)
            {
            case RightHand:
            {
                REF right = g_pSysInterface->m_engine->GeomPtrToRef(track->GetRHandItem());
                if (m_itemCriteria == SpecificItem)
                {
                    if (m_item != right)
                        found = false;
                }
                else if (m_itemCriteria == AnyItem)
                {
                    if (!right)
                        found = false;
                }
                break;
            }
            case LeftHand:
            {
                REF left = g_pSysInterface->m_engine->GeomPtrToRef(track->GetLHandItem());
                if (m_itemCriteria == SpecificItem)
                {
                    if (m_item != left)
                        found = false;
                }
                else if (m_itemCriteria == AnyItem)
                {
                    if (!left)
                        found = false;
                }
                break;
            }
            case EitherHand:
            {
                REF right = g_pSysInterface->m_engine->GeomPtrToRef(track->GetRHandItem());
                REF left = g_pSysInterface->m_engine->GeomPtrToRef(track->GetLHandItem());
                if (m_itemCriteria == SpecificItem)
                {
                    if (m_item != right && m_item != left)
                        found = false;
                }
                else if (m_itemCriteria == AnyItem)
                {
                    if (!right && !left)
                        found = false;
                }
                break;
            }
            }
        }
    }
    if (found)
    {
        if (!m_hasItem)
        {
            m_hasItem = true;
            SendMessage(m_found);
        }
    }
    else if (m_hasItem)
    {
        m_hasItem = false;
        SendMessage(m_missing);
    }
}

typedef ZCheckItem CheckEvent;
#include "engine/eventsbase/checkevent.inl"
