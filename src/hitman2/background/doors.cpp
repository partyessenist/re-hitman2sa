#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\background\\doors.cpp"

#include "engine/system/module_debug.h"
#include "hitman2/background/doors.h"
#include "hitman2/background/doorstate.h"
#include "engine/zstdlib/dbread_inline.h"
#include "engine/zstdlib/zstring.h"
#include "hitman2/background/peekkeyholerequest.h"
#include "engine/audio/audio.h"
#include "hitman2/characters/zhitman2.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/geomsextend/zactor.h"
#include "engine/eventsbase/soundrooms_inline.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/eventsbase/action.h"
#include "engine/geomsbase/zgate.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "hitman2/characters/inventorysearch.h"
#include "engine/geomsextend/zplayer.h"
#include "engine/geomsextend/movemodify.h"
#include <string.h>
#include "engine/geomsextend/zctrliklnkobj.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenecom_inline.h"
#include "engine/geomsbase/soundstop_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/zrunmatposanim_inline.h"
#include "engine/geomsextend/zlnkwhands.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/geomsbase/geomcenter.h"

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_SingleDoor_ClassInfo(
    "ZGEOM_SingleDoor", sizeof(CDoor), 0, "SingleDoor", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::Command | 0x80 | 0x400,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CDoor>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZGROUP_MultiDoor_ClassInfo(
    "ZGROUP_MultiDoor", sizeof(CMultiDoor), 0, "MultiDoor", "ZGROUP",
    0, EventType::Init | EventType::Init2 | EventType::Command | 0x80 | 0x400,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CMultiDoor>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_WindowNormal_ClassInfo(
    "ZGEOM_WindowNormal", sizeof(ZWindowNormal), 0, "WindowNormal", "ZGEOM",
    0, EventType::Init | EventType::Init2,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZWindowNormal>::AllocOne);

ZOpeningBase::ZOpeningBase() : m_gates(2) {}
ZOpeningBase::~ZOpeningBase() {}

void ZOpeningBase::Init(DBREAD&)
{
    FindReferenceNormal();
}

void ZOpeningBase::Init2()
{
    FindGates();
}

bool ZOpeningBase::Save(ZSaveGame*)
{
    return true;
}

bool ZOpeningBase::Load(ZLoadGame*, DBREAD& input)
{
    ZOpeningBase::Init(input);
    return true;
}

void ZOpeningBase::AdjustOpenness(float openness)
{
    if (!g_pSysInterface->m_sound)
        return;

    REFTAB* gates = &m_gates;
    if (gates)
    {
        RefRun it;
        gates->RunInitNxtRef(&it);
        for (unsigned int ref = gates->RunNxtRef(&it); it._RunPtr; ref = gates->RunNxtRef(&it))
        {
            ZGATE* gate = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            if (gate)
                g_pSysInterface->m_sound->AdjustExit(gate->m_soundGraphId, fast_fabs(openness));
        }
    }
}

void ZOpeningBase::FindReferenceNormal()
{
    vset(m_normal, 1.0f, 0.0f, 0.0f);
    int axis = 0;
    float size[3];
    ZGEOM* geom = GetBaseGeom();
    geom->m_pBaseGeom->GetSize(size);
    if (size[1] < size[0])
    {
        vset(m_normal, 0.0f, 1.0f, 0.0f);
        axis = 1;
    }
    if (size[2] < size[axis])
        vset(m_normal, 0.0f, 0.0f, 1.0f);
}

void ZOpeningBase::FindGates()
{
    m_gates.Clear();
    if (!m_findGates)
        return;

    g_pSysInterface->m_engine->UnlockMinMax();
    GetBaseGeom()->m_pBaseGeom->CalcMaxMin();
    g_pSysInterface->m_engine->LockMinMax();
    float matrix[9], size[3], center[3];
    mreset(matrix);
    vcpy(size, GetBaseGeom()->m_pBaseGeom->Size());
    vcpy(center, GetBaseGeom()->m_pBaseGeom->Cen());
    if (m_normal[0] != 0.0f)
        size[0] += 10.0f;
    else if (m_normal[1] != 0.0f)
        size[1] += 10.0f;
    else
        size[2] += 10.0f;
    GetBaseGeom()->GetRootMatPos(matrix, center);
    g_pSysInterface->m_engine->m_pRoot->AddZGEOMBoxLst(
        static_cast<eGlobalTreeType>(2), &m_gates, matrix, center, size, -1, ZGATE::TypeID, false);
    REFTAB* gates = &m_gates;
    if (gates)
    {
        RefRun it;
        gates->RunInitNxtRef(&it);
        for (unsigned int ref = gates->RunNxtRef(&it); it._RunPtr; ref = gates->RunNxtRef(&it))
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (stristr(objectName(geom), "DoorIgnore"))
                gates->RunDelRef(&it);
            if (!geom->IsDerivedFrom(ZGATE::TypeID))
            {
                ModuleDebugBreak();
                gates->RunDelRef(&it);
            }
        }
    }
}

void ZWindowNormal::RegisterMessages()
{
    m_adjustSoundGraph = REH2_REGISTER_MESSAGE("MsgAdjustSoundGraph", 160);
}

void ZWindowNormal::Init(ZGEOM*, DBREAD& input)
{
    ZOpeningBase::Init(input);
}

void ZWindowNormal::Init2()
{
    m_findGates = true;
    ZOpeningBase::Init2();
    RegisterMessages();
    AdjustOpenness(0.0f);
    if (!m_gates.Count())
        m_geom->m_pBaseGeom->GetOwner(true);
}

bool ZWindowNormal::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    ZOpeningBase::Save(game);
    return true;
}

bool ZWindowNormal::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    ZOpeningBase::Load(game, *GetInput());
    return true;
}

void ZWindowNormal::Load2()
{
    Init2();
}

int ZWindowNormal::Command(unsigned short message, void* data)
{
    if (message == m_adjustSoundGraph)
        AdjustOpenness(*static_cast<float*>(data));
    return 0;
}

unsigned short CDoorBase::s_msgOpen;
unsigned short CDoorBase::s_msgClose;
unsigned short CDoorBase::s_msgForceClose;
unsigned short CDoorBase::s_msgGetStatus;
unsigned short CDoorBase::s_msgProtect;
unsigned short CDoorBase::s_msgUnProtect;
unsigned short CDoorBase::s_msgGetInventoryList2;
unsigned short CDoorBase::s_msgLockDoor;
unsigned short CDoorBase::s_msgUnlockDoor;
unsigned short CDoorBase::s_msgPickDoor;
unsigned short CDoorBase::s_msgPickLockDoorUnlocked;
unsigned short CDoorBase::s_msgPeekHole;
unsigned short CDoorBase::s_msgOnSoundStopped;
unsigned short CDoorBase::s_msgRequestKeyholePos;
unsigned short CDoorBase::s_msgOpenBoxes;
unsigned short CDoorBase::s_msgSetLockability;
unsigned short CDoorBase::s_msgPicklockProgessReset;
unsigned short CDoorBase::s_msgPicklockStop;
unsigned short CDoorBase::s_msgPicklockStart;

void CDoorBase::ExpandBounds(float* matrix, float* center, float* size, ZBaseGeom*)
{
    DBREAD input = *GetStartInput();
    ReadInputs(input);
    FindReferenceNormal();
    int type = input;
    CreateAnimations(static_cast<EDoorType>(type));
    CalcSizes();
    DeleteAnimations();

    V3 reverseMax, reverseMin, forwardMax, forwardMin;
    vadd(reverseMax, m_reverseCenter, m_reverseSize);
    vsub(reverseMin, m_reverseCenter, m_reverseSize);
    vadd(forwardMax, m_forwardCenter, m_forwardSize);
    vsub(forwardMin, m_forwardCenter, m_forwardSize);
    vmax(reverseMax, forwardMax);
    vmin(reverseMin, forwardMin);
    vadd(center, reverseMax, reverseMin);
    vscalar(center, 0.5f);
    vsub(size, reverseMax, reverseMin);
    vscalar(size, 0.5f);
    vabs(size);
    mcpy(matrix, m_axes);
    GetBaseGeom()->GetRootMatPos(matrix, center);
    mcpy(matrix, m_axes);
    if (!m_openSound && g_pSysInterface->m_sound)
        static_cast<char*>(GetBaseGeom()->CalcTotalName(true));
}

void __fastcall CDoorBase::VerifyCollision(ZBaseGeom* geom)
{
    ZBaseGeom* object = FindColiObject(geom);
    unsigned int prim = object->Prim();
    do
    {
        if (g_pSysInterface->m_renderer->m_frame->GetPrimColiBits(prim) & 0x20)
        {
            int count = g_pSysInterface->m_renderer->m_frame->GetNumEntries(
                prim, ZPrimControlBase::PositionData);
            if (count > 256)
            {
                ZGEOM* extra = geom->m_pExtraGeom;
                object->Name();
                static_cast<char*>(extra->CalcTotalNameShort(true));
                object->SetControl(0, GeomCollision::Hero);
            }
            else if (count > 128)
            {
                ZGEOM* extra = geom->m_pExtraGeom;
                object->Name();
                static_cast<char*>(extra->CalcTotalNameShort(true));
                break;
            }
        }
        prim = g_pSysInterface->m_renderer->m_frame->GetSubPrim(prim, 1);
    } while (prim);
}

CDoorBase::CDoorBase() : m_parts(4, 1)
{
    m_percentOpen = 0.0f;
    m_state = DoorState::Closed;
    m_doorState = 4;
    m_autoClose = true;
    m_protectors = 0;
    m_autoCull = true;
    m_openSound = 0;
    m_closeSound = 0;
    m_endCloseSound = 0;
    m_endOpenSound = 0;
    m_extraOpenSound = 0;
    m_extraCloseSound = 0;
    m_startSoundMode = PlayTogether;
    m_endSoundMode = StopBeforeEnd;
    m_doorAction = 0;
    m_step = 0.1f;
    m_key = 0;
    m_locked = false;
    m_unknown_0264 = false;
    m_mainSound = 0;
    m_extraSound = 0;
    m_thirdSound = 0;
    m_picklockAction = 0;
    m_peekAction = 0;
    m_pickProgress = 0;
    m_picking = false;
    m_ignoreBlockers = false;

    s_msgOpen = REH2_REGISTER_MESSAGE("DoorOpen", 405);
    s_msgClose = REH2_REGISTER_MESSAGE("DoorClose", 406);
    s_msgForceClose = REH2_REGISTER_MESSAGE("DoorForceClose", 407);
    s_msgGetStatus = REH2_REGISTER_MESSAGE("DoorStatus", 408);
    s_msgProtect = REH2_REGISTER_MESSAGE("DoorProtect", 409);
    s_msgUnProtect = REH2_REGISTER_MESSAGE("DoorUnProtect", 410);
    s_msgGetInventoryList2 = REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST2", 411);
    s_msgLockDoor = REH2_REGISTER_MESSAGE("MSG_LOCKDOOR", 412);
    s_msgUnlockDoor = REH2_REGISTER_MESSAGE("MSG_UNLOCKDOOR", 413);
    s_msgPickDoor = REH2_REGISTER_MESSAGE("MSG_PICKLOCKREQUEST", 414);
    s_msgPeekHole = REH2_REGISTER_MESSAGE("MSG_PEEKHOLEREQUEST", 415);
    s_msgPickLockDoorUnlocked = REH2_REGISTER_MESSAGE("MSG_PICKLOCKDOORUNLOCKED", 416);
    s_msgOnSoundStopped = REH2_REGISTER_MESSAGE("MSG_SOUNDNOTIFYSTOPPED", 417);
    s_msgRequestKeyholePos = REH2_REGISTER_MESSAGE("MSG_REQUESTKEYHOLEPOS", 418);
    s_msgOpenBoxes = REH2_REGISTER_MESSAGE("msg_OpenBoxes", 419);
    s_msgSetLockability = REH2_REGISTER_MESSAGE("MSG_SETLOCKABILITY", 420);
    s_msgPicklockProgessReset = REH2_REGISTER_MESSAGE("MSG_PICKLOCKPROGESSRESET", 421);
    s_msgPicklockStop = REH2_REGISTER_MESSAGE("MSG_PICKLOCKSTOP", 422);
    s_msgPicklockStart = REH2_REGISTER_MESSAGE("MSG_PICKLOCKSTART", 423);
}

CDoorBase::~CDoorBase()
{
    delete m_protectors;
}

void CDoorBase::DeleteAnimations()
{
    REFTAB* parts = &m_parts;
    if (parts)
    {
        RefRun it;
        parts->RunInitNxtRef(&it);
        while (DoorPart* part = reinterpret_cast<DoorPart*>(parts->RunNxtRefPtr(&it)))
            delete part->animation;
    }
    m_parts.Clear();
}

void CDoorBase::End()
{
    DeleteAnimations();
}

void CDoorBase::ReadInputs(DBREAD& input)
{
    unsigned int state = input;
    m_autoClose = static_cast<unsigned int>(input) != 0;
    m_findGates = static_cast<unsigned int>(input) != 0;
    m_directionMode = input;
    m_openSound = input;
    m_closeSound = input;
    m_noDefaultActions = static_cast<unsigned int>(input) != 0;
    m_locked = static_cast<unsigned int>(input) != 0;
    if (input.GetType() == DataTag::Long)
        m_ignoreBlockers = static_cast<unsigned int>(input) != 0;
    else
        m_ignoreBlockers = false;
    m_key = input;
    ReadOptionalLong(input, m_lockability, 0u);
    m_endCloseSound = input;
    m_endOpenSound = input;
    int flag = input;
    m_unknown_0264 = flag ? true : false;
    if (input.GetType() == DataTag::SndRef)
    {
        m_extraOpenSound = input;
        m_extraCloseSound = input;
        switch (static_cast<unsigned int>(input))
        {
        case 0: m_startSoundMode = PlayInSequence; break;
        case 1: m_startSoundMode = PlayTogether; break;
        }
        switch (static_cast<unsigned int>(input))
        {
        case 0: m_endSoundMode = StopBeforeEnd; break;
        case 1: m_endSoundMode = StopExtraAfterEnd; break;
        }
    }
    if (input.GetType() == DataTag::Float)
        m_peekHole = static_cast<float>(input) ? true : false;
    else
        m_peekHole = true;
    if (input.GetType() == DataTag::GeomRef)
    {
        unsigned int ref = input;
        if (ref)
            static_cast<char*>(GetBaseGeom()->CalcTotalNameShort(true));
    }
    if (input.GetType() == DataTag::GeomRefTab)
    {
        input.GetRefTab(&m_allowed);
        input.GetRefTab(&m_excluded);
    }
    switch (state)
    {
    case 0:
    case 2:
        m_state = DoorState::Closed;
        m_percentOpen = 0.0f;
        break;
    case 1:
        m_state = DoorState::Open;
        m_percentOpen = 1.0f;
        break;
    }
}

ZBaseGeom* __fastcall CDoorBase::FindColiObject(ZBaseGeom* geom)
{
    if (geom->IsDerivedFrom(ZGROUP::TypeID))
    {
        ZGROUP* group = static_cast<ZGROUP*>(geom->m_pExtraGeom);
        float largest = 0.0f;
        ZBaseGeom* best = 0;
        for (ZBaseGeom* child = group->m_first; child; child = child->Next)
        {
            if (child->Control() & GeomCollision::Hero)
            {
                float size[3];
                child->GetSize(size);
                float volume = size[0] * size[1] * size[2];
                if (volume > largest)
                {
                    largest = volume;
                    best = child;
                }
            }
        }
        if (!best)
        {
            static_cast<char*>(geom->CalcTotalName(true));
            return 0;
        }
        for (ZBaseGeom* other = group->m_first; other; other = other->Next)
        {
            if (other != best && (other->Control() & GeomCollision::Hero))
            {
                other->m_pExtraGeom->CalcTotalNameShort(true);
                other->SetControl(0, GeomCollision::Hero);
            }
        }
        return best;
    }
    return geom;
}

void CDoorBase::Init(DBREAD& input)
{
    ZOpeningBase::Init(input);
    ReadInputs(input);
    int type = input;
    CreateAnimations(static_cast<EDoorType>(type));
}

// The scopes preserve the VC6 stack slots for the three poses and their bounds.
void CDoorBase::CalcSizes()
{
    V3 vForward, closedMax, closedMin, center;
    V3 vReverse, forwardSize, reverseSize;
    GetBaseGeom()->GetRootTM(m_axes, closedMin);
    SetPercentOpen(m_percentOpen);
    {
        V3 size, maximum, minimum;
        CalcBox(0.0f, center, size);
        vadd(closedMax, center, size);
        vsub(closedMin, center, size);

        CalcBox(1.0f, vForward, forwardSize);
        vadd(maximum, vForward, forwardSize);
        vmax(maximum, closedMax);
        vsub(minimum, vForward, forwardSize);
        vmin(minimum, closedMin);
        vadd(m_forwardCenter, maximum, minimum);
        vscalar(m_forwardCenter, 0.5f);
        vsub(m_forwardSize, maximum, minimum);
        vscalar(m_forwardSize, 0.5f);

        CalcBox(-1.0f, vReverse, reverseSize);
        vadd(maximum, vReverse, reverseSize);
        vmax(maximum, closedMax);
        vsub(minimum, vReverse, reverseSize);
        vmin(minimum, closedMin);
        vadd(m_reverseCenter, maximum, minimum);
        vscalar(m_reverseCenter, 0.5f);
        vsub(m_reverseSize, maximum, minimum);
        vscalar(m_reverseSize, 0.5f);
    }
}

ZGEOM* CDoorBase::GetCurrentRoom()
{
    return CurrentSoundRoom();
}

bool CDoorBase::CanPlayInRoom(ZGEOM* room)
{
    return SoundRoomAllowed(this, room, false);
}

inline void CDoorBase::FindDoorAction()
{
    CAction* action = static_cast<CAction*>(GetBaseGeom()->FindEvent("Action"));
    if (action)
    {
        m_doorAction = action->FindAction(0, 0, ACTION_TYPE_OPEN_DOOR, 0);
        if (!m_doorAction)
            m_doorAction = action->FindAction(0, 0, ACTION_TYPE_CLOSE_DOOR, 0);
    }
}

static inline void UpdateDoorActionVisibility(CDoorBase* door)
{
    if (door->m_locked && door->m_lockability)
        door->m_doorAction->Hide();
    else
        door->m_doorAction->Show();
}

static inline void SetDoorAction(CDoorBase* door, const char* name, EActionType type, int priority)
{
    if (door->m_doorAction)
    {
        const char* text = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
            "AllLevels/Actions", name);
        door->m_doorAction->ChangeNames(text);
        door->m_doorAction->SetType(type);
        door->m_doorAction->SetPriority(priority);
        UpdateDoorActionVisibility(door);
    }
}

void CDoorBase::Init2()
{
    ZOpeningBase::Init2();
    CalcSizes();
    AdjustOpenness(m_percentOpen);
    if (!g_pSysInterface->m_engine->IsLoading())
    {
        if (m_state != DoorState::Open)
            CloseGates();
        else
            AdjustOpenness(1.0f);
    }

    FindDoorAction();
    if (!m_noDefaultActions && !m_doorAction)
    {
        const char* text = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
            "AllLevels/Actions", "OpenDoor");
        m_doorAction = CAction::AddAction(GetBaseGeom(), text, text, ACTION_TYPE_OPEN_DOOR,
            s_msgOpen, 0, 400, 0);
        UpdateDoorActionVisibility(this);
    }
    InitializePicklockAction();
    if (m_peekHole)
    {
        CAction* action = static_cast<CAction*>(GetBaseGeom()->FindEvent("Action"));
        if (action)
            m_peekAction = action->FindAction(0, 0, ACTION_TYPE_PEEK_KEYHOLE, 0);
        if (!m_noDefaultActions && !m_peekAction)
        {
            const char* text = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
                "AllLevels/Actions", "PeekHole");
            m_peekAction = CAction::AddAction(GetBaseGeom(), text, text, ACTION_TYPE_PEEK_KEYHOLE,
                s_msgPeekHole, 0, 250, 0);
        }
    }
}

bool CDoorBase::Save(ZSaveGame* game)
{
    *game << m_autoClose;
    *game << m_locked;
    *game << m_findGates;
    *game << m_noDefaultActions;
    *game << m_peekHole;
    *game << m_key;
    *game << m_ignoreBlockers;
    *game << m_percentOpen;
    *game << m_step;
    *game << m_state;
    *game << m_doorState;
    *game << m_startSoundMode;
    *game << m_endSoundMode;
    *game << m_mainSound;
    *game << m_extraSound;
    *game << m_thirdSound;
    *game << m_directionMode;
    *game << m_lockability;
    *game << m_direction;
    *game << m_pickProgress;

    FindDoorAction();
    if (!m_noDefaultActions && !m_doorAction)
        ModuleDebugBreak();

    if (m_protectors)
    {
        *game << m_protectors->Count();
        if (m_protectors)
        {
            RefRun it;
            m_protectors->RunInitNxtRef(&it);
            for (unsigned int ref = m_protectors->RunNxtRef(&it); it._RunPtr; ref = m_protectors->RunNxtRef(&it))
                *game << ref;
        }
    }
    else
        *game << 0;

    *game << m_parts.Count();
    REFTAB* parts = &m_parts;
    if (parts)
    {
        RefRun it;
        parts->RunInitNxtRef(&it);
        while (DoorPart* part = reinterpret_cast<DoorPart*>(parts->RunNxtRefPtr(&it)))
        {
            CDoorAnim* animation = part->animation;
            *game << part->geomRef;
            animation->Save(game);
        }
    }
    return true;
}

bool CDoorBase::Load(ZLoadGame* game, DBREAD& input)
{
    ZOpeningBase::Load(game, input);
    *game >> m_autoClose;
    *game >> m_locked;
    *game >> m_findGates;
    *game >> m_noDefaultActions;
    *game >> m_peekHole;
    *game >> &m_key;
    *game >> m_ignoreBlockers;
    *game >> m_percentOpen;
    *game >> m_step;
    *game >> m_state;
    *game >> m_doorState;
    *game >> m_startSoundMode;
    *game >> m_endSoundMode;
    *game >> m_mainSound;
    *game >> m_extraSound;
    *game >> m_thirdSound;
    *game >> m_directionMode;
    *game >> m_lockability;
    *game >> m_direction;
    *game >> m_pickProgress;

    int count;
    *game >> count;
    for (; count > 0; --count)
    {
        unsigned int ref;
        *game >> ref;
        AddProtector(ref);
    }
    *game >> count;
    for (; count > 0; --count)
    {
        unsigned int ref;
        *game >> ref;
        ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
        *reinterpret_cast<CDoorAnim**>(m_parts.Add(ref)) = CDoorAnim::LoadDoorAnim(game, geom, m_normal);
    }
    return true;
}

void CDoorBase::InitializePicklockAction()
{
    if (!m_lockability)
        return;
    CAction* action = static_cast<CAction*>(GetBaseGeom()->FindEvent("Action"));
    if (action)
        m_picklockAction = action->FindAction(0, 0, ACTION_TYPE_PICK_LOCK, 0);
    if (!m_noDefaultActions && !m_picklockAction)
    {
        const char* text = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
            "AllLevels/Actions", "PickLock");
        m_picklockAction = CAction::AddAction(GetBaseGeom(), text, text, ACTION_TYPE_PICK_LOCK,
            s_msgPickDoor, 0, 225, 0);
    }
}

void CDoorBase::OpenGates()
{
    REFTAB* gates = &m_gates;
    if (gates)
    {
        RefRun it;
        gates->RunInitNxtRef(&it);
        for (unsigned int ref = gates->RunNxtRef(&it); it._RunPtr; ref = gates->RunNxtRef(&it))
        {
            ZGATE* gate = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            if (gate)
                gate->Open();
        }
    }
}

void CDoorBase::CloseGates()
{
    REFTAB* gates = &m_gates;
    if (gates)
    {
        RefRun it;
        gates->RunInitNxtRef(&it);
        for (unsigned int ref = gates->RunNxtRef(&it); it._RunPtr; ref = gates->RunNxtRef(&it))
        {
            ZGATE* gate = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            if (gate)
            {
                if (g_pSysInterface->m_sound)
                    g_pSysInterface->m_sound->AdjustExit(gate->m_soundGraphId, 0.0f);
                gate->Close();
            }
        }
    }
}

void CDoorBase::AddDoorPart(EDoorType type, unsigned int ref)
{
    ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
    CDoorAnim** anim = reinterpret_cast<CDoorAnim**>(m_parts.Add(ref));
    ZBaseGeom* object = FindColiObject(geom);
    switch (type)
    {
    case DoorMatPos:
        if (geom->m_pExtraGeom && geom->m_pExtraGeom->GetChunkData(ZRunMatPosAnim::ChunkName))
        {
            *anim = new CMatPosDoorAnim(geom, object);
            break;
        }
        geom->CalcTotalName(true);
        // Fall through when the animation chunk is missing.
    case DoorSwing:
    {
        float normal[3];
        vcpy(normal, m_normal);
        GetBaseGeom()->GetRootVect(normal);
        geom->GetLocalVect(normal);
        *anim = new CSwingDoorAnim(geom, object, normal);
        break;
    }
    case DoorType2:
        ModuleDebugBreak();
    default:
        *anim = 0;
        break;
    }
    double duration = (*anim)->GetAnimationTime();
    m_step = duration > m_step ? duration : m_step;
    m_quietStep = m_step * 2.0f;
    m_normalStep = m_step;
}

void CDoorBase::SetPercentOpen(float fraction)
{
    if (fraction < -1.0f)
        fraction = -1.0f;
    else if (fraction > 1.0f)
        fraction = 1.0f;
    m_percentOpen = fraction;
    REFTAB* parts = &m_parts;
    if (parts)
    {
        RefRun it;
        parts->RunInitNxtRef(&it);
        while (DoorPart* part = reinterpret_cast<DoorPart*>(parts->RunNxtRefPtr(&it)))
            part->animation->Animate(fraction);
    }
}

void CDoorBase::CalcBox(float time, float* center, float* size)
{
    float previous = m_percentOpen;
    V3 position;
    M33 matrix;
    vcpy(position, GetBaseGeom()->m_pBaseGeom->Pos());
    mcpy(matrix, GetBaseGeom()->m_pBaseGeom->Mat());
    SetPercentOpen(time);

    V3 minimum;
    vset(minimum, 1.0e38f, 1.0e38f, 1.0e38f);
    {
        V3 maximum;
        vset(maximum, -1.0e38f, -1.0e38f, -1.0e38f);
        V3 upper;
        V3 partCenter;
        {
            V3 lower;
            V3 partSize;
            M33 partMatrix;
            RefRun it;
            REFTAB* parts = &m_parts;
            if (parts)
            {
                parts->RunInitNxtRef(&it);
                for (unsigned int ref = parts->RunNxtRef(&it); it._RunPtr; ref = parts->RunNxtRef(&it))
                {
                    ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
                    geom->SetControl(BaseGeomControl::MoveQueued, 0);
                    geom->ForceCalcMaxMin();
                    REH2_READ_GEOM_BOX(geom, partCenter, partSize);
                    mreset(partMatrix);
                    vadd(upper, partCenter, partSize);
                    vsub(lower, partCenter, partSize);
                    geom->GetRootPoint(upper);
                    geom->GetRootPoint(lower);
                    GetBaseGeom()->Parent()->GetLocalPoint(lower);
                    GetBaseGeom()->Parent()->GetLocalPoint(upper);
                    vsub(upper, position);
                    vmtmul(upper, matrix);
                    vsub(lower, position);
                    vmtmul(lower, matrix);
                    vmax(maximum, upper);
                    vmax(maximum, lower);
                    vmin(minimum, upper);
                    vmin(minimum, lower);
                }
            }

            SetPercentOpen(previous);
            vadd(center, maximum, minimum);
            vsub(size, maximum, minimum);
            vscalar(center, 0.5f);
            vscalar(size, 0.5f);
            vabs(size);
        }
    }
}

ZBaseGeom* CDoorBase::BlockingObject(int direction)
{
    if (m_ignoreBlockers)
        return 0;
    if (!direction)
        direction = m_direction;

    REFTAB32 objects;
    float size[3], center[3];
    if (direction < 0)
    {
        vcpy(size, m_reverseSize);
        vcpy(center, m_reverseCenter);
    }
    else
    {
        vcpy(size, m_forwardSize);
        vcpy(center, m_forwardCenter);
    }

    ZBaseGeom* groups[32];
    unsigned int count = g_pSysInterface->m_renderer->m_collision->GetGeomsInBox(
        groups, groups + 32, GT_Groups, m_axes, center, size, GeomCollision::Shot, false, true, true);
    float matrix[9];
    if (count)
    {
        mcpy(matrix, m_axes);
        vscalar(matrix + 6, size[0]);
        vscalar(matrix + 3, size[1]);
        vscalar(matrix, size[2]);
    }
    for (unsigned int i = 0; i < count; ++i)
    {
        ZGROUP* group = static_cast<ZGROUP*>(groups[i]->m_pExtraGeom);
        for (ZBaseGeom* child = group->m_first; child; child = child->Next)
        {
            if (child->IsDerivedFrom(ZLNKWHANDS::TypeID))
            {
                ZActor* actor = static_cast<ZActor*>(child->m_pExtraGeom);
                float actorCenter[3], actorSize[3], actorMatrix[9];
                actor->CalcTightCenSize(actorCenter, actorSize);
                mreset(actorMatrix);
                actor->GetRootMat(actorMatrix);
                actor->GetRootPoint(actorCenter);
                vscalar(actorMatrix + 6, actorSize[0]);
                vscalar(actorMatrix + 3, actorSize[1]);
                vscalar(actorMatrix, actorSize[2]);
                if (rectBoxColi2(actorMatrix, actorCenter, matrix, center))
                    return child;
            }
        }
    }
    return 0;
}

void CDoorBase::Open(int direction)
{
    if (m_state == DoorState::Opening || m_state == DoorState::Open)
        return;
    m_state = DoorState::Opening;
    m_doorState = 2;
    m_direction = direction;
    GetBaseEvent()->Activate(EventType::FrameUpdate);
    OpenGates();
    SetDoorAction(this, "CloseDoor", ACTION_TYPE_CLOSE_DOOR, 40);
}

inline void CDoorBase::PlayMotionSounds(const unsigned int& wave, const unsigned int& extra, bool resume)
{
    if (!resume)
    {
        StopSound(m_mainSound);
        StopSound(m_extraSound);
    }
    switch (m_startSoundMode)
    {
    case PlayInSequence:
        if (!resume || !m_mainSound)
            m_mainSound = PlaySound(wave);
        break;
    case PlayTogether:
        if (!resume || !m_mainSound)
            m_mainSound = PlaySound(wave);
        if (!resume || !m_extraSound)
            m_extraSound = PlaySound(extra);
        break;
    }
}

inline void CDoorBase::PlayEndSound(const unsigned int& wave)
{
    switch (m_endSoundMode)
    {
    case StopBeforeEnd:
        StopSound(m_mainSound);
        StopSound(m_extraSound);
        m_thirdSound = PlaySound(wave);
        break;
    case StopExtraAfterEnd:
        m_thirdSound = PlaySound(wave);
        break;
    }
}

void CDoorBase::OpenSound()
{
    PlayMotionSounds(m_openSound, m_extraOpenSound, false);
}

void CDoorBase::Close()
{
    if (m_state == DoorState::Closing || m_state == DoorState::Closed)
        return;
    m_state = DoorState::Closing;
    m_doorState = 3;
    GetBaseEvent()->Activate(EventType::FrameUpdate);
    SetDoorAction(this, "OpenDoor", ACTION_TYPE_OPEN_DOOR, 400);
}

void CDoorBase::CloseSound()
{
    PlayMotionSounds(m_closeSound, m_extraCloseSound, false);
}

void CDoorBase::OnClosed()
{
    m_state = DoorState::Closed;
    GetBaseEvent()->Deactivate(EventType::FrameUpdate, false);
    PlayEndSound(m_endCloseSound);
    CloseGates();
}

void CDoorBase::OnOpened()
{
    PlayEndSound(m_endOpenSound);
    if (m_autoClose)
    {
        m_state = DoorState::WaitingToClose;
        GetBaseEvent()->SetPause(5.0f);
    }
    else
    {
        m_state = DoorState::Open;
        GetBaseEvent()->Deactivate(EventType::FrameUpdate, false);
    }
}

bool CDoorBase::CanOpen(ZGEOM*)
{
    return true;
}

bool CDoorBase::CanClose(ZGEOM* geom)
{
    ZBaseGeom* blocker = BlockingObject(0);
    if (blocker && (!geom || blocker != geom->m_pBaseGeom))
        return false;
    return true;
}

bool CDoorBase::CanLockUnlock(ZGEOM* geom)
{
    if (!m_key)
        return false;
    if (!geom->IsDerivedFrom(ZHITMAN2::TypeID))
        return true;
    if (!IsItemInInventory(geom, m_key, false))
        return false;
    return true;
}

bool CDoorBase::RequestOpen(ZGEOM* geom)
{
    float position[3];
    vset(position, 0.0f, 0.0f, 0.0f);
    if (geom)
    {
        if (!CanOpen(geom))
            return false;
        geom->GetRootPoint(position);
    }
    if (m_picking)
    {
        unsigned int ref = ReadSceneCom("HitmanGround");
        GetBaseGeom()->SendCommand(ref, s_msgPicklockStop, 0);
    }
    GetBaseGeom()->GetLocalPoint(position);
    ZGEOM* base = GetBaseGeom();
    vsub(position, base->m_pBaseGeom->Cen(), position);
    float side = position[0] * m_normal[0] + (position[1] * m_normal[1] + position[2] * m_normal[2]);

    if (geom && geom->IsDerivedFrom(ZHITMAN2::TypeID) &&
        (static_cast<ZHITMAN2*>(geom)->IsSneaking() || static_cast<ZHITMAN2*>(geom)->QuietDoorFlags()))
    {
        m_step = m_quietStep;
        m_quiet = true;
    }
    else
    {
        m_step = m_normalStep;
        m_quiet = false;
    }

    switch (m_state)
    {
    case DoorState::Closed:
    case DoorState::Closing:
    {
        if (m_protectors && m_protectors->Count())
        {
            unsigned short message = REH2_REGISTER_MESSAGE("DoorProtectOpen", 1448);
            unsigned int door = g_pSysInterface->m_engine->GeomPtrToRef(GetBaseGeom());
            REFTAB32 protectors;
            if (m_protectors)
            {
                RefRun it;
                m_protectors->RunInitNxtRef(&it);
                for (unsigned int ref = m_protectors->RunNxtRef(&it); it._RunPtr; ref = m_protectors->RunNxtRef(&it))
                    protectors.Add(ref);
            }
            bool opened = false;
            RefRun it;
            protectors.RunInitNxtRef(&it);
            for (unsigned int ref = protectors.RunNxtRef(&it); it._RunPtr; ref = protectors.RunNxtRef(&it))
            {
                GetBaseGeom()->SendCommand(ref, message, (void*)door);
                opened = m_state == DoorState::Opening;
            }
            if (opened)
                return false;
        }
        int direction;
        if (m_state == DoorState::Closed)
        {
            switch (m_directionMode)
            {
            case ReverseSide:
                direction = side < 0.0f ? 1 : -1;
                break;
            case AlwaysForward:
                direction = 1;
                break;
            case AlwaysReverse:
                direction = -1;
                break;
            default:
                direction = side < 0.0f ? -1 : 1;
                break;
            }
            if ((m_directionMode == BySide || m_directionMode == ReverseSide) &&
                BlockingObject(direction) && !BlockingObject(-direction))
                direction = -direction;
        }
        else
            direction = m_percentOpen < 0.0f ? -1 : 1;
        if (geom && geom->IsDerivedFrom(ZHITMAN2::TypeID))
            m_autoCull = false;
        else
            m_autoCull = true;
        Open(direction);
        break;
    }
    case DoorState::WaitingToClose:
        GetBaseEvent()->SetPause(5.0f);
        break;
    }
    return true;
}

bool CDoorBase::RequestClose(ZGEOM* geom)
{
    if (!CanClose(geom))
        return false;
    GetBaseEvent()->UnPause();
    switch (m_state)
    {
    case DoorState::Open:
    case DoorState::Opening:
    case DoorState::WaitingToClose:
        Close();
        return true;
    }
    return false;
}

void CDoorBase::StopSound(SREF ref)
{
    if (ref)
        DeleteSoundObject(ref);
}

SREF CDoorBase::PlaySound(unsigned int wave)
{
    if (!CanPlayInRoom(GetCurrentRoom()))
        return 0;
    ZGROUP* parent = static_cast<ZGROUP*>(GetBaseGeom()->Parent());
    if (wave)
    {
        float matrix[9], pos[3];
        ZGEOM* geom = GetBaseGeom();
        geom->m_pBaseGeom->GetMatPos(matrix, pos);
        SREF ref = parent->AddSound3d(matrix, pos, wave, 0, 0, 0);
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
        {
            sound->AddNotifyTarget(g_pSysInterface->m_engine->GeomPtrToRef(GetBaseGeom()));
            if (!m_autoCull)
                sound->SetAutoCull(false);
            if (m_quiet)
                sound->m_level *= 0.125f;
        }
        return ref;
    }
    return 0;
}

void CDoorBase::FrameUpdate()
{
    float delta = m_direction / m_step * g_pSysInterface->m_frameDelta;
    float next = m_percentOpen;
    float previous = m_percentOpen;
    switch (m_state)
    {
    case DoorState::Opening:
        next += delta;
        if (delta < 0.0f && next <= -1.0f)
        {
            next = -1.0f;
            OnOpened();
        }
        else if (delta > 0.0f && next >= 1.0f)
        {
            next = 1.0f;
            OnOpened();
        }
        break;
    case DoorState::Closing:
        next -= delta;
        if (next * m_percentOpen <= 0.0f)
        {
            next = 0.0f;
            OnClosed();
        }
        break;
    case DoorState::WaitingToClose:
        if (BlockingObject(0))
            GetBaseEvent()->SetPause(5.0f);
        else
            Close();
        break;
    default:
        GetBaseEvent()->Deactivate(EventType::FrameUpdate, false);
        break;
    }

    switch (m_doorState)
    {
    case 2:
        if ((next >= 0.05f || next <= -0.05f) && m_percentOpen != 1.0f && m_percentOpen != 0.0f)
        {
            OpenSound();
            m_doorState = 4;
        }
        break;
    case 3:
        if ((next >= 0.05f || next <= -0.05f) && m_percentOpen != 1.0f && m_percentOpen != 0.0f)
        {
            CloseSound();
            m_doorState = 4;
        }
        break;
    }

    REFTAB* parts = &m_parts;
    if (parts)
    {
        RefRun it;
        parts->RunInitNxtRef(&it);
        while (DoorPart* part = reinterpret_cast<DoorPart*>(parts->RunNxtRefPtr(&it)))
        {
            float allowed = part->animation->CheckAnimate(m_percentOpen, next);
            if (next > m_percentOpen)
                next = next < allowed ? next : allowed;
            else
                next = next > allowed ? next : allowed;
        }
    }
    SetPercentOpen(next);
    if (m_percentOpen != 1.0f && m_percentOpen != 0.0f)
    {
        if (previous == m_percentOpen)
        {
            if (m_mainSound)
            {
                DeleteSoundObject(m_mainSound);
                m_mainSound = 0;
            }
            if (m_extraSound)
            {
                DeleteSoundObject(m_extraSound);
                m_extraSound = 0;
            }
        }
        else if (next >= 0.05f || next <= -0.05f)
        {
            switch (m_state)
            {
            case DoorState::Opening:
                PlayMotionSounds(m_openSound, m_extraOpenSound, true);
                // Fall through.
            case DoorState::Closing:
                PlayMotionSounds(m_closeSound, m_extraCloseSound, true);
                break;
            }
        }
    }
    AdjustOpenness(m_percentOpen);
}

void CDoorBase::PeekKeyHole(SPeekKeyHoleRequest* request)
{
    if (m_state != DoorState::Closed)
    {
        request->unavailable = true;
        return;
    }
    request->unavailable = false;
    if (!request->viewerRef)
        return;

    float up[3], position[3], matrix[9], eye[3];
    vset(up, 0.0f, 1.0f, 0.0f);
    GetKeyholePos(position);
    GetBaseGeom()->GetLocalVect(up);
    eye[0] = eye[1] = eye[2] = 0.0f;
    g_pSysInterface->m_engine->GeomRefToPtr(request->viewerRef)->GetRootPoint(eye);
    GetBaseGeom()->GetLocalPoint(eye);
    if (vdot(eye, m_normal) > 0.0f)
    {
        float forward[3];
        vaddscalar(position, m_normal, -10.0f);
        vneg(forward, m_normal);
        createmat(matrix, forward, up);
    }
    else
    {
        vaddscalar(position, m_normal, 10.0f);
        createmat(matrix, m_normal, up);
    }
    GetBaseGeom()->GetRootMatPos(matrix, position);
    mcpy(request->matrix, matrix);
    vcpy(request->position, position);
}

void CDoorBase::GetKeyholePos(float* output)
{
    float up[3], center[3];
    vset(up, 0.0f, 1.0f, 0.0f);
    if (m_parts.Count() == 1)
    {
        float size[3], lower[3], side[3];
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_parts.GetRefNr(0));
        REH2_READ_GEOM_BOX(geom->m_pBaseGeom, center, size);
        vsub(lower, center, size);
        geom->GetRootVect(center);
        GetBaseGeom()->GetLocalVect(center);
        GetBaseGeom()->GetLocalVect(up);
        vcross(side, m_normal, up);
        float offset = vdot(side, center) * 2.0f;
        if (offset < 0.0f)
            offset += 5.0f;
        else
            offset -= 5.0f;
        vscalar(side, offset);
        GetBaseGeom()->GetRootVect(side);
        side[1] = lower[1] + 90.0f;
        vcpy(center, side);
        geom->GetLocalVect(center);
        geom->GetRootPoint(center);
        GetBaseGeom()->GetLocalPoint(center);
    }
    else
    {
        ZGEOM* geom = GetBaseGeom();
        geom->m_pBaseGeom->GetCen(center);
        center[1] -= GetBaseGeom()->m_pBaseGeom->Size()[1];
        center[1] += 90.0f;
    }
    vcpy(output, center);
}

inline void CDoorBase::Lock()
{
    if (m_picklockAction)
        m_picklockAction->Show();
    m_locked = true;
}

inline void CDoorBase::Unlock()
{
    if (m_picklockAction)
        m_picklockAction->Hide();
    m_locked = false;
}

int CDoorBase::Command(unsigned short message, void* data)
{
    if (message == s_msgOpen)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(reinterpret_cast<unsigned int>(data));
        if (geom && m_locked)
        {
            if (CanLockUnlock(geom))
            {
                RequestOpen(geom);
                Unlock();
            }
            else if (geom->IsDerivedFrom(ZCTRLIKLNKOBJ::TypeID) &&
                     static_cast<ZCTRLIKLNKOBJ*>(geom)->GetController() == ZCTRLIKLNKOBJ::Controller0)
            {
                unsigned int ref = ReadSceneCom("rOSD");
                ZGEOM* osd = g_pSysInterface->m_engine->GeomRefToPtr(ref);
                osd->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_DISPLAYINFO", 1886),
                    "AllLevels/Info/DoorLocked");
            }
        }
        else
            RequestOpen(geom);
    }
    else if (message == s_msgClose)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(reinterpret_cast<unsigned int>(data));
        RequestClose(geom);
    }
    else if (message == s_msgForceClose)
        Close();

    if (message == s_msgGetStatus)
        *static_cast<int*>(data) = m_state;
    else if (message == s_msgProtect)
        AddProtector(reinterpret_cast<unsigned int>(data));
    else if (message == s_msgUnProtect)
        RemoveProtector(reinterpret_cast<unsigned int>(data));
    else if (message == s_msgLockDoor)
        Lock();
    else if (message == s_msgUnlockDoor)
    {
        m_doorAction->Show();
        Unlock();
    }
    else if (message == s_msgPickDoor)
    {
        DoorPickRequest* request = static_cast<DoorPickRequest*>(data);
        if (m_lockability && m_locked &&
            !CanLockUnlock(g_pSysInterface->m_engine->GeomRefToPtr(request->actorRef)))
        {
            if (m_locked && (m_state == DoorState::Open || m_state == DoorState::Opening))
            {
                Unlock();
                m_doorAction->Show();
                m_picklockAction->Hide();
                request->complete = true;
            }
            else if (request->advance && m_picking)
            {
                ZGEOM* actor = g_pSysInterface->m_engine->GeomRefToPtr(request->actorRef);
                if (RequestPickLock(actor))
                {
                    GetBaseGeom()->SendCommand(actor, s_msgPickLockDoorUnlocked, 0);
                    m_doorAction->Show();
                    m_picklockAction->Hide();
                    Unlock();
                    m_picking = false;
                }
            }
        }
        else
        {
            request->complete = true;
            if (m_locked && CanLockUnlock(g_pSysInterface->m_engine->GeomRefToPtr(request->actorRef)))
            {
                m_doorAction->Show();
                m_picklockAction->Hide();
            }
        }
    }
    else if (message == s_msgPicklockStart)
        m_picking = true;
    else if (message == s_msgPicklockProgessReset)
    {
        m_pickProgress = 0.0f;
        m_picking = false;
    }
    else if (message == s_msgPeekHole)
        PeekKeyHole(static_cast<SPeekKeyHoleRequest*>(data));
    else if (message == s_msgRequestKeyholePos)
        GetKeyholePos(static_cast<float*>(data));
    else if (message == s_msgOnSoundStopped)
    {
        unsigned int sound = static_cast<unsigned int*>(data)[1];
        if (sound == m_openSound)
        {
            if (m_startSoundMode == PlayInSequence)
                m_extraSound = PlaySound(m_extraOpenSound);
        }
        else if (sound == m_closeSound)
        {
            if (m_startSoundMode == PlayInSequence)
                m_extraSound = PlaySound(m_extraCloseSound);
        }
        else if (sound == m_endOpenSound)
        {
            switch (m_endSoundMode)
            {
            case StopExtraAfterEnd: StopSound(m_extraSound); break;
            }
        }
        else if (sound == m_endCloseSound)
        {
            switch (m_endSoundMode)
            {
            case StopExtraAfterEnd: StopSound(m_extraSound); break;
            }
        }
    }
    else if (message == s_msgSetLockability)
    {
        m_lockability = reinterpret_cast<unsigned int>(data);
        InitializePicklockAction();
    }
    return 0;
}

bool CDoorBase::RequestPickLock(ZGEOM*)
{
    m_pickProgress += g_pSysInterface->FRand(REH2_SOURCE_FILE, 2062);
    // Both targets only assign the threshold for lockability 1 and 2.
    float threshold;
    switch (m_lockability)
    {
    case 1: threshold = 0.7f; break;
    case 2: threshold = 0.3f; break;
    }
    if (m_pickProgress >= threshold)
        return true;
    return false;
}

void CDoorBase::AddProtector(unsigned int ref)
{
    if (!m_protectors)
        m_protectors = new REFTAB(2);
    m_protectors->Add(ref);
    if (m_state == DoorState::Open || m_state == DoorState::Opening)
        Close();
}

void CDoorBase::RemoveProtector(unsigned int ref)
{
    if (m_protectors)
        m_protectors->RemoveIfExists(ref);
}

bool CDoorBase::IsItemInInventory(ZGEOM* geom, char* name, bool checkTemplate)
{
    REFTAB* items;
    GetBaseGeom()->SendCommand(geom, s_msgGetInventoryList2, &items);
    return InventorySearch::Find<bool>(items, name, checkTemplate);
}

void CDoor::Init(ZGEOM*, DBREAD& input)
{
    CDoorBase::Init(input);
}

void CDoor::CreateAnimations(EDoorType type)
{
    AddDoorPart(type, g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
}

void CDoor::Init2()
{
    CDoorBase::Init2();
}

void CDoor::End()
{
    CDoorBase::End();
}

int CDoor::Command(unsigned short message, void* data)
{
    CDoorBase::Command(message, data);
    return 0;
}

bool CDoor::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    CDoorBase::Save(game);
    return true;
}

bool CDoor::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    CDoorBase::Load(game, *GetInput());
    return true;
}

void CDoor::Load2()
{
    Init2();
}

void CDoor::FrameUpdate()
{
    CDoorBase::FrameUpdate();
}

void CDoor::ExpandBounds(float* matrix, float* center, float* size, ZBaseGeom* geom)
{
    CDoorBase::ExpandBounds(matrix, center, size, geom);
    VerifyCollision(m_geom->m_pBaseGeom);
}

void CMultiDoor::Init(ZGROUP*, DBREAD& input)
{
    CDoorBase::Init(input);
}

void CMultiDoor::CreateAnimations(EDoorType type)
{
    for (ZBaseGeom* item = m_geom->m_first; item; item = item->Next)
        AddDoorPart(type, g_pSysInterface->m_engine->GeomPtrToRef(item));
}

void CMultiDoor::Init2()
{
    CDoorBase::Init2();
}

void CMultiDoor::End()
{
    CDoorBase::End();
}

int CMultiDoor::Command(unsigned short message, void* data)
{
    CDoorBase::Command(message, data);
    return 0;
}

void CMultiDoor::FrameUpdate()
{
    CDoorBase::FrameUpdate();
}

bool CMultiDoor::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    CDoorBase::Save(game);
    return true;
}

bool CMultiDoor::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    CDoorBase::Load(game, *GetInput());
    return true;
}

void CMultiDoor::Load2()
{
    Init2();
}

void CMultiDoor::ExpandBounds(float* matrix, float* center, float* size, ZBaseGeom* geom)
{
    CDoorBase::ExpandBounds(matrix, center, size, geom);
    for (ZBaseGeom* item = m_geom->m_first; item; item = item->Next)
        VerifyCollision(item);
}

float CDoorAnim::CheckMovement(const float* fromMatrix, const float* fromPosition,
                               float* toMatrix, float* toPosition)
{
    if (fromPosition[0] == toPosition[0] && fromPosition[1] == toPosition[1] &&
        fromPosition[2] == toPosition[2] && fromMatrix[6] == toMatrix[6] &&
        fromMatrix[7] == toMatrix[7] && fromMatrix[8] == toMatrix[8] &&
        fromMatrix[3] == toMatrix[3] && fromMatrix[4] == toMatrix[4] && fromMatrix[5] == toMatrix[5])
        return 1.0f;

    unsigned int ref = ReadSceneCom("HitmanGround");
    if (!ref)
        return 1.0f;
    ZPlayer* player = static_cast<ZPlayer*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    float playerMatrix[9], playerPos[3], position[3];
    player->GetCenterMatPos(playerMatrix, playerPos);
    vcpy(position, toPosition);
    m_geom->Parent()->GetRootPoint(position);
    float radius = m_object->GetRadius();
    if (vdist(position, playerPos) > radius + 500.0f)
        return 1.0f;

    SPlayerMoveModify move;
    move.result = 1.0f;
    move.modified = false;
    move.amount = 0.0f;
    mcpy(move.fromMatrix, fromMatrix);
    vcpy(move.fromPosition, fromPosition);
    mcpy(move.toMatrix, toMatrix);
    vcpy(move.toPosition, toPosition);
    if (m_geom->IsDerivedFrom(ZGROUP::TypeID))
    {
        float oldMatrix[9], oldPos[3];
        m_geom->GetMatPos(oldMatrix, oldPos);
        m_geom->SetMatPos(move.fromMatrix, move.fromPosition);
        m_object->GetMatPos(move.fromMatrix, move.fromPosition);
        m_geom->SetMatPos(move.toMatrix, move.toPosition);
        m_object->GetMatPos(move.toMatrix, move.toPosition);
        m_geom->SetMatPos(oldMatrix, oldPos);
    }
    vcpy(move.size, m_object->Size());
    move.geom = m_object;
    vdist(move.fromPosition, move.toPosition);
    {
        float center[3];
        vmmul(center, m_object->Cen(), fromMatrix);
        vadd(center, move.fromPosition);
    }
    // The Windows sender argument is the same base pointer carried in the message.
    player->SendCommand(REH2_REGISTER_MESSAGE("MSG_MOVEMODIFY", 2404),
        &move, reinterpret_cast<ZGEOM*>(m_object));
    if (move.modified)
    {
        vpul(toPosition, fromPosition, toPosition, move.result);
        mpul(toMatrix, fromMatrix, toMatrix, move.result);
        return move.result;
    }
    return 1.0f;
}

CDoorAnim* __fastcall CDoorAnim::LoadDoorAnim(ZLoadGame* game, ZBaseGeom* geom, const float* normal)
{
    unsigned int type;
    *game >> type;
    CDoorAnim* anim = 0;
    switch (type)
    {
    case 0:
        anim = new CSwingDoorAnim(geom, 0, normal);
        break;
    case 1:
        anim = new CMatPosDoorAnim(geom, 0);
        break;
    case 2:
        ModuleDebugBreak();
        break;
    default:
        static_cast<char*>(geom->CalcTotalName(true));
        return 0;
    }
    anim->Load(game);
    return anim;
}

CSwingDoorAnim::CSwingDoorAnim(ZBaseGeom* geom, ZBaseGeom* object, const float* normal)
    : CDoorAnim(geom, object)
{
    geom->GetMat(m_start);
    float center[3], cross[3];
    vcpy(center, geom->Cen());
    vcross(cross, center, normal);
    m_geom->GetRootVect(cross);
    m_reverse = cross[1] < 0.0f;
}

float CSwingDoorAnim::CheckAnimate(float from, float to)
{
    float first[9], last[9];
    GetMatForTime(first, from);
    GetMatForTime(last, to);
    float fraction = CheckMovement(first, m_geom->Pos(), last, m_geom->Pos());
    if (fraction < 1.0f)
        return from + (to - from) * fraction;
    return to;
}

void CSwingDoorAnim::GetMatForTime(float* matrix, float time)
{
    if (m_reverse)
        time = -time;
    float angle = (fast_sin(time * 3.14159265f - 1.57079633f) + 1.0f) * 0.78539816f;
    if (time < 0.0f)
        angle = -angle;
    float rotation[3];
    vset(rotation, 0.0f, angle, 0.0f);
    mcpy(matrix, m_start);
    mrot(matrix, rotation);
}

void CSwingDoorAnim::Animate(float time)
{
    float matrix[9];
    GetMatForTime(matrix, time);
    m_geom->SetMat(matrix);
}

bool CSwingDoorAnim::Save(ZSaveGame* game)
{
    *game << 0;
    *game << m_start;
    *game << m_reverse;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_object);
    return true;
}

bool CSwingDoorAnim::Load(ZLoadGame* game)
{
    *game >> m_start;
    *game >> m_reverse;
    unsigned int ref;
    *game >> ref;
    m_object = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
    return true;
}

float CMatPosDoorAnim::GetAnimationTime() const
{
    return m_anim.GetAnimEndTime() * 0.04f;
}

float CMatPosDoorAnim::CheckAnimate(float from, float to)
{
    float first[9], firstPos[3], last[9], lastPos[3];
    GetMatPosForTime(first, firstPos, fast_fabs(from));
    GetMatPosForTime(last, lastPos, fast_fabs(to));
    mmtmul(first, m_matrix);
    vmtmul(firstPos, m_matrix);
    vsub(firstPos, m_position);
    mmtmul(last, m_matrix);
    vmtmul(lastPos, m_matrix);
    vsub(lastPos, m_position);
    float fraction = CheckMovement(first, firstPos, last, lastPos);
    if (fraction < 1.0f)
        return from + (to - from) * fraction;
    return to;
}

void CMatPosDoorAnim::Animate(float time)
{
    M33 matrix;
    V3 position;
    GetMatPosForTime(matrix, position, fast_fabs(time));
    mmtmul(matrix, m_matrix);
    vmtmul(position, m_matrix);
    vsub(position, m_position);
    m_geom->SetMatPos(matrix, position);
}

void CMatPosDoorAnim::GetMatPosForTime(float* matrix, float* position, float time)
{
    float end = m_anim.GetAnimEndTime();
    time *= 0.04f;
    m_anim.Run(TIMETYPE(end * time - REH2_MATH_EPSILON), matrix, position, -1.0f);
}

CMatPosDoorAnim::CMatPosDoorAnim(ZBaseGeom* geom, ZBaseGeom* object)
    : CDoorAnim(geom, object)
{
    CHUNKFILE* chunk = geom->m_pExtraGeom->GetChunkData(ZRunMatPosAnim::ChunkName);
    if (!chunk)
    {
        static_cast<char*>(geom->CalcTotalName(true));
        return;
    }
    m_anim.Create(chunk, TIMETYPE(0), false, 25.0f);
    M33 matrix;
    V3 position;
    GetAnimLocalMatPos(m_geom, matrix, position);
    GetMatPosForTime(m_matrix, m_position, 0.0f);
    CalcAnimOffset(m_matrix, m_position, matrix, position);
    vmtmul(m_position, m_matrix);
}

bool CMatPosDoorAnim::Save(ZSaveGame* game)
{
    *game << 1;
    *game << m_matrix;
    *game << m_position;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_object);
    return true;
}

bool CMatPosDoorAnim::Load(ZLoadGame* game)
{
    *game >> m_matrix;
    *game >> m_position;
    unsigned int ref;
    *game >> ref;
    m_object = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
    return true;
}
