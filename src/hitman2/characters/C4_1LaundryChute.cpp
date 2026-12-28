#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\C4_1LaundryChute.cpp"

#include "engine/enginedata/resourcecollection.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/eventsbase/cuiaction.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsextend/zitem.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/zbasegeom.h"
#include "hitman2/gui/guimain_inline.h"
#include "zhitman2.h"
#include "engine/dynamics/rigidbody_inline.h"

// SLUS gives this unit a local int helper distinct from inventory.cpp.
// The namespace keeps the two names separate in the comparison link.
namespace LaundryChute
{
static unsigned int __fastcall AddCUIAction(ZGEOM* geom, const char* name, const char* text, int type,
                                   unsigned short message, unsigned int ref, int priority, int value)
{
    return CreateCUIAction(geom, name, text, type, message, ref, priority, value);
}
}

#pragma pack(push, 1)
class C4_1LaundryChute : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual void FrameUpdate();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    bool DropItem(ZItem* item);
    ZHITMAN2* GetPlayer();
    void LoadActionText();

    REF m_player;
    REF m_playerRef2; // Same packed Ground reference. No active use identified.
    REF m_exit;
    unsigned short m_drop;
    unsigned short m_enter;
    unsigned short m_leave;
    bool m_pending;
    const char* m_action;
    char* m_key;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_LaundryChute_ClassInfo(
    "ZGEOM_LaundryChute", sizeof(C4_1LaundryChute), 0, "LaundryChute", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<C4_1LaundryChute>::AllocOne);

static inline bool MatchSmokeBomb(REF ref, ZItem*& item)
{
    item = REH2_RESOLVE_ITEM(ref);
    if (item)
    {
        if (stristr(objectName(item->GetItemTemplate()), "SmokeBomb"))
        {
            item = REH2_RESOLVE_ITEM(ref);
            return true;
        }
        item = 0;
    }
    return false;
}

inline ZHITMAN2* C4_1LaundryChute::GetPlayer()
{
    return static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_player));
}

inline void C4_1LaundryChute::LoadActionText()
{
    m_action = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
        "AllLevels/Actions", m_key);
}

void C4_1LaundryChute::Init(ZGEOM* geom, DBREAD& input)
{
    m_player = static_cast<REF>(input);
    m_playerRef2 = static_cast<REF>(input);
    m_exit = static_cast<REF>(input);
    m_key = static_cast<char*>(input);
    m_drop = static_cast<unsigned short>(input);
    m_enter = REH2_REGISTER_MESSAGE("CheckInsideEnter", 65);
    m_leave = REH2_REGISTER_MESSAGE("CheckInsideLeave", 66);
    m_pending = false;
    LoadActionText();
}

static inline void SetChuteAction(CAction* action, const char* text)
{
    const char* name = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
        "/AllLevels/Actions", text);
    action->ChangeNames(name);
}

void C4_1LaundryChute::FrameUpdate()
{
    ZHITMAN2* player = GetPlayer();
    ZItem* item = player->GetRHandItem();
    ZEventBase* event = m_geom->FindEvent("Action");
    CAction* action = 0;
    if (m_pending)
    {
        if (item)
            DropItem(item);
        return;
    }
    if (event)
        action = static_cast<CAction*>(event);
    if (item)
    {
        if (action)
        {
            if (stristr(objectName(item), "LockPick") || stristr(objectName(item), "Binoculars")
                || stristr(objectName(item), "FiberWire"))
                action->Hide();
            else
            {
                if (stristr(objectName(item), "SmokeBomb"))
                    SetChuteAction(action, "PlaceBomb");
                else
                    SetChuteAction(action, "DropItemDownChute");
                action->Show();
            }
        }
    }
    else
    {
        REF ground = ReadSceneCom("HitmanGround");
        REFTAB32 items;
        m_geom->SendCommand(ground, REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 123), &items);
        RefRun it;
        REH2_FOR_EACH_REF(&items, it, ref)
        {
            if (MatchSmokeBomb(ref, item))
                break;
        }
        if (item)
        {
            if (action)
            {
                SetChuteAction(action, "PlaceBomb");
                action->Show();
            }
        }
        else if (action)
        {
            SetChuteAction(action, "DropItemDownChute");
            action->Hide();
        }
    }
}

bool C4_1LaundryChute::Save(ZSaveGame* save)
{
    if (!CBaseEvent<ZGEOM>::Save(save))
        return false;
    *save << m_player;
    *save << m_playerRef2;
    *save << m_exit;
    *save << m_key;
    *save << m_drop;
    *save << m_enter;
    *save << m_leave;
    *save << m_pending;
    return true;
}

bool C4_1LaundryChute::Load(ZLoadGame* load)
{
    if (!CBaseEvent<ZGEOM>::Load(load))
        return false;
    *load >> m_player;
    *load >> m_playerRef2;
    *load >> m_exit;
    *load >> &m_key;
    *load >> m_drop;
    *load >> m_enter;
    *load >> m_leave;
    *load >> m_pending;
    LoadActionText();
    return true;
}

void C4_1LaundryChute::Init2()
{
    LaundryChute::AddCUIAction(m_geom, m_action, m_action, ACTION_TYPE_MESSAGE, m_drop,
        g_pSysInterface->m_engine->GeomPtrToRef(m_geom), 100, 10);
}

int C4_1LaundryChute::Command(unsigned short command, void* data)
{
    if (command == m_enter)
        Activate(EventType::FrameUpdate);
    else if (command == m_leave)
    {
        Deactivate(EventType::FrameUpdate, false);
        CAction* action = static_cast<CAction*>(m_geom->FindEvent("Action"));
        if (action)
            action->Hide();
    }
    else if (command == m_drop)
    {
        ZHITMAN2* player = GetPlayer();
        if (player)
        {
            ZItem* item = player->GetRHandItem();
            if (!item)
            {
                REF ground = ReadSceneCom("HitmanGround");
                REFTAB32 items;
                CCom params;
                params.SetVal("lItemType", 1);
                REFTAB32 selected;
                m_geom->SendCommand(ground, REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 252), &items);
                RefRun it;
                REH2_FOR_EACH_REF(&items, it, ref)
                {
                    if (MatchSmokeBomb(ref, item))
                    {
                        selected.Add(ref);
                        params.SetVal("lItems", reinterpret_cast<int>(&selected));
                        m_pending = true;
                        m_geom->SendCommand(ground, REH2_REGISTER_MESSAGE("MSG_USEITEM", 267), &params);
                        break;
                    }
                }
            }
            else
                return DropItem(item);
        }
    }
    return 0;
}

bool C4_1LaundryChute::DropItem(ZItem* item)
{
    ZHITMAN2* player = GetPlayer();
    if (!player)
        return false;
    if (!player->IsDerivedFrom(ZHITMAN2::TypeID))
        return false;
    ZItem* weapon = player->DualWeaponsUnEquipFast();
    if (weapon)
    {
        item = weapon;
        player->ForceRHandItem(weapon, true);
    }
    ZGEOM* exit = g_pSysInterface->m_engine->GeomRefToPtr(m_exit);
    if (!exit)
        return false;
    M33 matrix;
    V3 position;
    exit->GetRootTM(matrix, position);
    item->m_pBaseGeom->GetMat(matrix);
    player->AttachRHandItem(0);
    ZGEOM* osd = GetActionOSD();
    if (osd)
    {
        CGuiMain* gui = FindGuiMain(osd);
        if (gui)
            gui->ActionDroppedItem(item);
    }
    item->GetItemOwner();
    ZBaseGeom* base = exit->m_pBaseGeom;
    ZGROUP* owner = base->GetOwner(true);
    item->SetItemOwner(0, owner, true);
    item->SetRootTM(matrix, position);
    unsigned int material = item->GetItemTemplate()->GetMaterial();
    ZEventBase* body = item->AddEventRunTime("ZGEOM_QRigidBody", 1);
    REH2_ACTIVATE_ITEM_BODY(body, material, 342);
    if (stristr(objectName(item), "SmokeBomb"))
    {
        m_geom->SendCommandRecursive(g_pSysInterface->m_engine->GeomPtrToRef(item),
            REH2_REGISTER_MESSAGE("MSG_ACTIVATEEXPLOSIVE", 348), 0);
        osd->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_DISPLAYINFO", 350),
            "AllLevels/Info/BombHasBeenArmed");
    }
    CAction* action = static_cast<CAction*>(m_geom->FindEvent("Action"));
    if (action)
        action->Hide();
    m_pending = false;
    return true;
}
