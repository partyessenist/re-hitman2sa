// VC6 expands the timer conversion in both forwarding factories and
// calls the same constructor out of line in CActionController.
#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\action.cpp"

#include "engine/eventsbase/cuiaction.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/geomsextend/zctrliklnkobj.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/eventsbase/action_inline.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/sceneobject_inline.h"
#include "engine/enginedata/resourcecollection.h"
#include <string.h>
#include "engine/geomsextend/zitem.h"
#include "engine/geomsextend/ziklnkobj.h"

#pragma pack(push, 1)
class CMsgForward : public CBaseEvent<ZGEOM>
{
public:
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    virtual void Init(ZGEOM*, DBREAD&);

    unsigned int m_target;
    unsigned short m_message;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_MsgForward_ClassInfo(
    "ZGEOM_MsgForward", sizeof(CMsgForward), 0, "MsgForward", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::Command | RoutCase::InitWhenInactive,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CMsgForward>::AllocOne);

void CMsgForward::Init(ZGEOM*, DBREAD& input)
{
    if (!(m_flags & EventFlag::AddedAtRunTime))
    {
        m_target = static_cast<unsigned int>(input);
        g_pSysInterface->m_engine->GeomRefToPtr(m_target);
        m_message = static_cast<unsigned short>(input);
    }
    else
    {
        m_target = g_pSysInterface->m_engine->GeomPtrToRef(m_geom->Parent());
        m_message = 0;
    }
}

bool CMsgForward::Save(ZSaveGame* save)
{
    ZEventBase::Save(save);
    *save << m_target;
    *save << m_message;
    return true;
}

bool CMsgForward::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    *load >> m_target;
    *load >> m_message;
    return true;
}

int CMsgForward::Command(unsigned short command, void* data)
{
    if (!(m_flags & EventFlag::RemoveRequested))
    {
        ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(m_target);
        if (target && m_geom != target && (!m_message || m_message == command))
            m_geom->SendCommand(target, command, data);
    }
    return 0;
}

ZDistCheck::ZDistCheck()
{
    memset(m_last, -1, sizeof(m_last));
    for (int i = 0; i < 8; ++i)
        m_weight[i] = 1.0f;
    m_ground = ReadSceneCom("HitmanGround");
}

int ZDistCheck::GetSectionNr(int index)
{
    for (int i = 0; i < 8; ++i)
        if (index >= (i ? m_last[i - 1] + 1 : 0) && index <= m_last[i])
            return i;
    ModuleDebugBreak();
}

int ZDistCheck::Promote(int index)
{
    int section = GetSectionNr(index);
    int next = m_last[section - 1] + 1;
    if (next != index)
    {
        unsigned int ref = m_refs[index];
        m_refs[index] = m_refs[next];
        m_refs[next] = ref;
    }
    for (int i = section + 1; i < 8 && m_last[i] == m_last[section - 1]; ++i)
        ++m_last[i];
    ++m_last[section - 1];
    m_weight[section - 1] = 1.0f;
    return next;
}

int ZDistCheck::Demote(int index)
{
    int section = GetSectionNr(index);
    int next = m_last[section];
    if (next != index)
    {
        unsigned int ref = m_refs[index];
        m_refs[index] = m_refs[next];
        m_refs[next] = ref;
    }
    for (int i = section - 1; i > 0 && m_last[i] == m_last[section]; --i)
        --m_last[i];
    --m_last[section];
    return next;
}

static inline int sectionDistance(int section)
{
    return section < 0 ? 0 : (1 << section) * 500;
}

int lupdy;

void ZDistCheck::Update()
{
    float maximum = 0.0f;
    int section = 0;
    for (int i = 0; i < 8; ++i)
    {
        m_weight[i] += 1.0f / (sectionDistance(i) + 1);
        if (maximum < m_weight[i])
        {
            section = i;
            maximum = m_weight[i];
        }
    }
    m_weight[section] = 0.0f;
    ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(m_ground);
    if (geom)
    {
        float position[3];
        position[0] = position[1] = position[2] = 0.0f;
        lupdy = 20;
        geom->GetRootPoint(position);
        UpdateSection(section, position);
    }
}

void ZDistCheck::UpdateSection(int section, float* position)
{
    int index = section > 0 ? m_last[section - 1] + 1 : 0;
    float low = (float)sectionDistance(section - 1);
    float high = section < 7 ? (float)sectionDistance(section) : 1e38f;
    while (index <= m_last[section])
    {
        float point[3];
        point[0] = point[1] = point[2] = 0.0f;
        unsigned int ref = m_refs[index];
        CAction* action = static_cast<CAction*>(ResolveReference(ref));
        if (!action)
        {
            Remove(index);
            continue;
        }
        action->m_geom->GetRootPoint(point);
        float distance = vdist(point, position);
        if (distance < low && index != Promote(index))
            continue;
        if (distance > high && index != Demote(index))
            continue;
        ++index;
    }
}

void ZDistCheck::Add(unsigned int ref)
{
    m_refs[++m_last[7]] = ref;
    m_weight[7] = 1.0f;
}

void ZDistCheck::Remove(int index)
{
    int section = 0;
    while (index > m_last[section])
        ++section;
    if (section == 7)
        m_refs[index] = m_refs[m_last[7]];
    else
        while (section < 7 && index < m_last[7])
        {
            index = Demote(index);
            ++section;
        }
    int tail = m_last[7];
    if (index < tail)
    {
        unsigned int ref = m_refs[index];
        m_refs[index] = m_refs[tail];
        m_refs[tail] = ref;
    }
    // Windows stops at the first different endpoint, without an index test.
    int last = m_last[7];
    for (int i = 7; m_last[i] == last; --i)
        --m_last[i];
}

int ZDistCheck::Find(unsigned int ref) const
{
    for (int i = 0; i < m_last[7] + 1; ++i)
        if (m_refs[i] == ref)
            return i;
    return -1;
}

void ZDistCheck::Save(ZSaveGame* save)
{
    *save << m_ground;
}

void ZDistCheck::Load(ZLoadGame* load)
{
    *load >> m_ground;
}

#pragma pack(push, 1)
class CMsgForwardToActors : public CBaseEvent<ZGEOM>
{
public:
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    virtual void Init(ZGEOM*, DBREAD&);

    unsigned short m_input;
    unsigned short m_output;
    float m_radius;
    ZLIST* m_objects;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_MsgForwardToActors_ClassInfo(
    "ZGEOM_MsgForwardToActors", sizeof(CMsgForwardToActors), 0, "MsgForwardToActors", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CMsgForwardToActors>::AllocOne);

void CMsgForwardToActors::Init(ZGEOM*, DBREAD& input)
{
    if (!(m_flags & EventFlag::AddedAtRunTime))
    {
        m_input = static_cast<unsigned short>(input);
        m_output = static_cast<unsigned short>(input);
        m_radius = static_cast<float>(input);
        m_objects = FindNamedList("TrackLinkObjects");
    }
    else
    {
        m_input = 0;
        m_output = 0;
        m_radius = 0.0f;
        m_objects = 0;
    }
}

int CMsgForwardToActors::Command(unsigned short command, void* data)
{
    if (!m_objects || (m_input && m_input != command) || !m_objects->m_refs)
        return 0;

    RefRun run;
    m_objects->m_refs->RunInitNxtRef(&run);
    for (unsigned int ref = m_objects->m_refs->RunNxtRef(&run); run._RunPtr;
         ref = m_objects->m_refs->RunNxtRef(&run))
    {
        ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (target && target != m_geom)
        {
            if (m_radius > 0.0f)
            {
                float origin[3] = {0, 0, 0};
                float point[3] = {0, 0, 0};
                m_geom->GetRootPoint(origin);
                target->GetRootPoint(point);
                float radius = m_radius;
                if (vdist2(origin, point) > radius * radius * 100.0f * 100.0f)
                    continue;
            }
            if (m_output)
                m_geom->SendCommand(target, m_output, data);
            else
                m_geom->SendCommand(target, command, data);
        }
    }
    return 0;
}

bool CMsgForwardToActors::Save(ZSaveGame* save)
{
    ZEventBase::Save(save);
    *save << m_input;
    *save << m_output;
    *save << m_radius;
    // The saved pointer is only a presence flag. Load repeats the name lookup.
    *save << reinterpret_cast<unsigned int>(m_objects);
    return true;
}

bool CMsgForwardToActors::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    unsigned int objects;
    *load >> m_input;
    *load >> m_output;
    *load >> m_radius;
    *load >> objects;
    if (objects)
        m_objects = FindNamedList("TrackLinkObjects");
    return true;
}

__declspec(dllexport) ZROUTCLASSINFO ZLIST_ActionController_ClassInfo(
    "ZLIST_ActionController", sizeof(CActionController), 0, "ActionController", "ZLIST",
    0, EventType::Init | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CActionController>::AllocOne);

REFTAB32* CActionController::m_pDeleteActions = 0;

CActionController::CActionController()
{
    SetSceneObjectRef("rActionController", this);
}

CActionController* __fastcall CActionController::GetCurrentController(bool create)
{
    unsigned int ref = ReadSceneCom("rActionController");
    CActionController* current = 0;
    if (ref)
        current = static_cast<CActionController*>(ResolveReference(ref));
    if (!current && create)
    {
        ZGEOM* list = g_pSysInterface->m_engine->m_pRoot->CreateGeom(
            "ActionController", "ZLIST", false, true);
        CActionController* controller = static_cast<CActionController*>(list->AddEventRunTime("ZLIST_ActionController", -1));
        if (!controller)
            return 0;
        list->ClassInit();
        list->CallEvents(EventType::Init, 0, 0, 0);
        list->m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, 0);
        return controller;
    }
    return current;
}

void CActionController::End()
{
    g_pSysInterface->m_engine->GetSceneCom()->RemoveVal("rActionController", 0);
}

void CActionController::Init(ZLIST*, DBREAD&)
{
    m_dist.m_ground = ReadSceneCom("HitmanGround");
    m_next = 0;
}

bool CActionController::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    m_dist.Save(save);
    return true;
}

bool CActionController::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    m_dist.Load(load);
    m_next = 0;
    CActionController::m_pDeleteActions = 0;
    return true;
}

void CActionController::Add(CAction* action)
{
    unsigned int ref = ConvPtr(action);
    if (m_dist.Find(ref) == -1)
        m_dist.Add(ref);
}

void CActionController::Remove(CAction* action)
{
    int index = m_dist.Find(ConvPtr(action));
    if (index != -1)
        m_dist.Remove(index);
}

static inline void UpdateActionRange(CActionController* owner, int first, int& stop)
{
    for (int i = first; i < stop; ++i)
    {
        CAction* action = static_cast<CAction*>(ResolveReference(owner->m_dist.m_refs[i]));
        if (!action)
        {
            owner->m_dist.Remove(i);
            --i;
            --stop;
        }
        else
            action->FrameUpdate();
    }
}

void CActionController::FrameUpdate()
{
    m_dist.Update();
    if (CActionController::m_pDeleteActions)
    {
        RemoveActions(CActionController::m_pDeleteActions, CAction::s_msgRemove);
        delete CActionController::m_pDeleteActions;
        CActionController::m_pDeleteActions = 0;
    }
    int count = m_dist.m_last[0] + 1;
    if (count > 0)
    {
        int step = (int)float_ceil(count * 0.2f);
        if (step > count)
            step = count;
        m_next %= count;
        int stop = m_next + step < count ? m_next + step : count;
        int wrapped = m_next + step - count > 0 ? m_next + step - count : 0;
        UpdateActionRange(this, 0, wrapped);
        UpdateActionRange(this, m_next, stop);
        m_next += step;
    }
}

unsigned short CAction::s_msgRemove;

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_Action_ClassInfo(
    "ZGEOM_Action", sizeof(CAction), 0, "Action", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CAction>::AllocOne);

unsigned short CAction::s_msgGetActionList;
unsigned short CAction::s_msgCharacterEnterRange;
unsigned short CAction::s_msgCharacterLeaveRange;
unsigned short CAction::s_msgEnterItemRange;
unsigned short CAction::s_msgLeaveItemRange;
unsigned short CAction::s_msgOptionsChanged;
unsigned short CAction::s_msgRequestGreying;
unsigned short CAction::s_msgCanOperateObject;
unsigned short CAction::s_msgEnableAction;
unsigned short CAction::s_msgDisableAction;
unsigned short CAction::s_msgGetNearObjects;
unsigned short CAction::s_msgRemoveNamedAction;

CAction::CAction()
    : m_text(0), m_actionName(0), m_id(0)
{
    m_array = 0;
    s_msgGetActionList = REH2_REGISTER_MESSAGE("Action_GetActionList", 617);
    s_msgCharacterLeaveRange = REH2_REGISTER_MESSAGE("CharacterLeaveRange", 618);
    s_msgCharacterEnterRange = REH2_REGISTER_MESSAGE("CharacterEnterRange", 619);
    s_msgEnterItemRange = REH2_REGISTER_MESSAGE("MSG_ENTERITEMRANGE", 620);
    s_msgLeaveItemRange = REH2_REGISTER_MESSAGE("MSG_LEAVEITEMRANGE", 621);
    s_msgOptionsChanged = REH2_REGISTER_MESSAGE("ACTIONCHANGE", 622);
    s_msgRequestGreying = REH2_REGISTER_MESSAGE("MSG_REQUESTGRAYING", 623);
    s_msgCanOperateObject = REH2_REGISTER_MESSAGE("CanOperateObject", 624);
    CAction::s_msgRemove = REH2_REGISTER_MESSAGE("ActionRemove", 625);
    s_msgEnableAction = REH2_REGISTER_MESSAGE("EnableAction", 626);
    s_msgDisableAction = REH2_REGISTER_MESSAGE("DisableAction", 627);
    s_msgGetNearObjects = REH2_REGISTER_MESSAGE("GetNearObjects", 628);
    s_msgRemoveNamedAction = REH2_REGISTER_MESSAGE("RemoveNamedAction", 629);
    m_message = 0;
    m_messageTarget = 0;
    m_priority = 0;
    m_type = ACTION_TYPE_PUSH_BUTTON;
    m_messageRange = 5;
}

void CAction::LoadInit()
{
    m_ownsArray = false;
    m_unknown_0090 = 3;
    m_notify = false;
    m_actionFlags = OutOfRange;
}

inline void CAction::ReadOwnerFlags()
{
    m_checkActive = m_geom->IsDerivedFrom(ZItem::TypeID);
    m_hadShotCollision = (m_geom->m_pBaseGeom->Control() & GeomCollision::Shot) != 0;
}

void CAction::Init(ZGEOM*, DBREAD& input)
{
    LoadInit();
    ReadOwnerFlags();
    if (!(m_flags & EventFlag::AddedAtRunTime))
    {
        const char* name = (char*)input;
        const char* text = name;
        if (*name)
        {
            name = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("", name);
            if (name == text)
                static_cast<char*>(m_geom->CalcTotalName(true));
        }
        (char*)input;
        SetNames(name, text);
        m_type = (EActionType)(int)input;
        m_message = (unsigned short)input;
        m_messageTarget = (unsigned int)input;
        m_priority = (int)input;
        m_messageRange = (int)input;
        m_disableMessage = (unsigned short)input;
        m_enableMessage = (unsigned short)input;
        if (input.GetType() == DataTag::Long && (int)input)
            m_messageTarget = ReadSceneCom("HitmanGround");
        if (!(int)input)
            m_actionFlags |= Hidden;
        m_id = (unsigned int)input;
        if (input.GetType() == DataTag::Long)
            (unsigned int)input;
    }
    CActionController::GetCurrentController(true);
}

void CAction::InitLists()
{
    GetActionArray()->Add(this);
    if (m_ownsArray)
        CActionController::GetCurrentController(true)->Add(this);
    Changed(true);
}

void CAction::Init2()
{
    if (!m_notify)
    {
        m_notify = true;
        InitLists();
    }
}

int CAction::Command(unsigned short command, void* data)
{
    if (command == s_msgGetActionList)
    {
        if (m_array && data)
            *static_cast<ZStackArray<32, CAction*>**>(data) = m_array;
        return 0;
    }
    if (command == CAction::s_msgRemove)
    {
        Remove();
    }
    else
    {
        if (command == m_disableMessage)
            m_actionFlags |= Hidden;
        else if (command == m_enableMessage)
            m_actionFlags &= ~Hidden;
        if (!m_notify)
            Init2();
        if (!m_ownsArray)
            return 0;
        if (command == s_msgCharacterEnterRange)
            EnableActions(static_cast<ZGEOM*>(data));
        else if (command == s_msgCharacterLeaveRange)
            DisableActions(static_cast<ZGEOM*>(data));
        else if (command == s_msgEnableAction)
            EnableActions(static_cast<char*>(data), true);
        else if (command == s_msgDisableAction)
            EnableActions(static_cast<char*>(data), false);
        else if (command == s_msgGetNearObjects)
        {
            ModuleDebugBreak();
        }
        else if (command == s_msgRemoveNamedAction && data)
        {
            ZStackArray<32, CAction*>* array = GetActionArray();
            for (unsigned int i = 0; i != array->count; ++i)
            {
                CAction* action = array->entries[i];
                if (!stricmp(static_cast<char*>(data), action->m_actionName))
                    action->SafeDelete();
            }
        }
    }
    return 0;
}

void CAction::End()
{
    CActionController* controller = CActionController::GetCurrentController(false);
    if (controller)
        controller->Remove(this);
    // The PS2 loop tests the array both before entry and on its back edge.
    if (m_array)
    {
        for (unsigned int index = 0; m_array && index != m_array->count; ++index)
        {
            if (m_array->entries[index] == this)
            {
                m_array->RemoveAt(index);
                break;
            }
        }
    }

    if (m_ownsArray)
    {
        if (m_actions.count)
        {
            CAction* owner = m_actions.entries[0];
            owner->m_ownsArray = true;
            if (m_objects.count && controller)
                controller->Add(owner);
            owner->m_objects = m_objects;
            owner->m_unknown_0090 = 3;
            owner->m_actions = m_actions;
            REFTAB* events = m_geom->m_events->m_events;
            if (events)
            {
                RefRun it;
                events->RunInitNxtRef(&it);
                unsigned int ref;
                while ((ref = m_geom->m_events->m_events->RunNxtRef(&it)), it._RunPtr)
                {
                    CAction* action = static_cast<CAction*>(ResolveReference(ref));
                    if (action && action->m_name && !strcmp(action->m_name, "Action"))
                        action->m_array = &owner->m_actions;
                }
            }
        }
        else
        {
            m_ownsArray = false;
            m_array = 0;
            for (unsigned int i = 0; i != m_objects.count; ++i)
            {
                unsigned int target = m_objects.entries[i];
                m_geom->SendCommand(target, s_msgLeaveItemRange,
                                    (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
            }
            if (!g_pSysInterface->m_engine->m_pRoot)
                return;
            ZLIST* list = static_cast<ZLIST*>(g_pSysInterface->m_engine->m_pRoot->FindGeom("ActionObjects", 0));
            if (list)
            {
                unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
                if (list->m_refs->Exists(ref))
                    list->RemoveGeom(ref);
            }
            if (!m_hadShotCollision)
                m_geom->m_pBaseGeom->SetControl(0, GeomCollision::Shot);
        }
    }
    else
    {
        for (unsigned int i = 0; m_array && i != m_array->count; ++i)
        {
            CAction* action = m_array->entries[i];
            if (action->m_ownsArray)
            {
                action->m_unknown_0090 = 3;
                break;
            }
        }
    }

    if (m_actionName)
        g_pSysInterface->FreeString(m_actionName);
    if (m_text)
        g_pSysInterface->FreeString(m_text);
    m_actionName = 0;
    m_text = 0;
}

bool CAction::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *save << m_actionName;
    *save << m_text;
    *save << m_disableMessage;
    *save << m_enableMessage;
    *save << m_id;
    save->Add(&m_type, 0x17);
    return true;
}

bool CAction::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    LoadInit();
    char* name;
    char* text;
    *load >> &name;
    *load >> &text;
    *load >> m_disableMessage;
    *load >> m_enableMessage;
    *load >> m_id;
    load->Get(&m_type, 0x17);
    Initialize(name, text, m_type, m_message, m_messageTarget,
               m_priority, m_messageRange, m_id);
    delete name;
    delete text;
    if (m_ownsArray)
        m_array = &m_actions;
    return true;
}

void CAction::Load2()
{
    ReadOwnerFlags();
    InitLists();
    m_notify = true;
}

bool CAction::InRange(ZGEOM* geom)
{
    if (m_actionFlags & (Hidden | DisabledByName))
        return false;
    if (m_type == ACTION_TYPE_ALWAYS_IN_RANGE)
        return true;
    if (m_type == ACTION_TYPE_MESSAGE)
    {
        float first[3], second[3];
        vcpy(first, m_geom->m_pBaseGeom->Cen());
        m_geom->GetRootPoint(first);
        geom->GetLocalPoint(first);
        NearestPointInBox(geom, first);
        geom->GetRootPoint(first);
        vcpy(second, first);
        m_geom->GetLocalPoint(second);
        NearestPointInBox(m_geom, second);
        m_geom->GetRootPoint(second);
        return vdist(first, second) - 1.0f <= m_messageRange;
    }
    unsigned int result = (unsigned int)this;
    geom->SendCommand(s_msgCanOperateObject, &result, 0);
    return result == 1 ? true : false;
}

void CAction::NearestPointInBox(ZGEOM* geom, float (&point)[3])
{
    vsub(point, geom->m_pBaseGeom->Cen());
    float size[3];
    vcpy(size, geom->m_pBaseGeom->Size());
    ClampActionPoint(point, size);
    vadd(point, geom->m_pBaseGeom->Cen());
}

ZStackArray<32, CAction*>* CAction::GetActionArray()
{
    ZStackArray<32, CAction*>* array = m_array;
    if (!array)
    {
        m_geom->SendCommand(s_msgGetActionList, &m_array, m_geom);
        array = m_array;
        if (!array)
        {
            array = &m_actions;
            m_array = array;
            m_ownsArray = true;
        }
    }
    return array;
}

void CAction::EnableActions(ZGEOM* geom)
{
    if (m_ownsArray && geom->IsDerivedFrom(ZIKLNKOBJ::TypeID) &&
        m_objects.Find(g_pSysInterface->m_engine->GeomPtrToRef(geom)) == -1)
    {
        m_objects.Add(g_pSysInterface->m_engine->GeomPtrToRef(geom));
        m_geom->SendCommand(geom, s_msgEnterItemRange, (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
    }
}

void CAction::DisableActions(ZGEOM* geom)
{
    if (m_ownsArray && m_objects.Exists(g_pSysInterface->m_engine->GeomPtrToRef(geom)))
    {
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(geom);
        int index = m_objects.Find(ref);
        if (index != -1)
            m_objects.RemoveAt(index);
        if (ref == (unsigned int)ReadSceneCom("HitmanGround"))
            for (unsigned int i = 0; i != m_actions.count; ++i)
                m_actions.entries[i]->m_actionFlags |= OutOfRange;
        m_geom->SendCommand(geom, s_msgLeaveItemRange, (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
    }
}

void CAction::FrameUpdate()
{
    if (!m_checkActive || m_geom->m_pBaseGeom->Active())
        UpdateObjectsInRange();
}

void CAction::UpdateObjectsInRange()
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(
        ReadSceneCom("HitmanGround"));
    if (!geom)
        return;

    bool any = false;
    for (unsigned int i = 0; i != m_actions.count; ++i)
    {
        CAction* action = m_actions.entries[i];
        if (action->InRange(geom))
        {
            any = true;
            if (action->m_actionFlags & OutOfRange)
                action->Changed(false);
            action->m_actionFlags &= ~OutOfRange;
        }
        else
        {
            if (!(action->m_actionFlags & OutOfRange))
                action->Changed(false);
            action->m_actionFlags |= OutOfRange;
        }
    }
    if (any)
        EnableActions(geom);
    else
        DisableActions(geom);
}

inline bool CAction::SendActionMessage(unsigned int ref)
{
    if (!m_messageTarget || !m_message)
        return false;
    m_geom->SendCommand(m_messageTarget, m_message, (void*)ref);
    return true;
}

void CAction::Run(unsigned int ref)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!InRange(geom))
        return;

    if (m_type == ACTION_TYPE_PLACE_ITEM)
    {
        m_geom->SendCommand(geom, REH2_REGISTER_MESSAGE("PlaceItem2", 1438), this);
        SendActionMessage(ref);
        return;
    }
    if (m_type == ACTION_TYPE_MESSAGE && SendActionMessage(ref))
        return;
    if (geom->IsDerivedFrom(ZCTRLIKLNKOBJ::TypeID))
        static_cast<ZCTRLIKLNKOBJ*>(geom)->OperateObject(this);
}

void CAction::RunMultiple(unsigned int ref)
{
    ZStackArray<32, CAction*>* actions = GetActionArray();
    ZStackArray<32, CAction*> selected;
    for (unsigned int i = 0; i != actions->count; ++i)
    {
        CAction* action = actions->entries[i];
        if (!m_actionName || !stricmp(m_actionName, action->m_actionName))
            selected.Add(action);
    }
    for (unsigned int j = 0, remaining = selected.count; remaining; ++j, --remaining)
        selected.entries[j]->Run(ref);
}

void CAction::Initialize(const char* name, const char* text, EActionType type,
                         unsigned short message, unsigned int target, int priority, int range, unsigned int id)
{
    SetNames(name, text);
    m_type = type;
    m_message = message;
    m_messageTarget = target;
    SetPriority(priority);
    m_messageRange = range;
    m_id = id;
}

// SLUS and earlier Windows remove peers before the owner. The separate
// RemoveNamedAction command compares the other string and queues deletion.
inline void CAction::RemoveAction(const char* name)
{
    ZStackArray<32, CAction*>* actions = GetActionArray();
    for (unsigned int i = 0; i != actions->count; ++i)
    {
        CAction* action = actions->entries[i];
        if (action != this && !stricmp(name, action->m_text))
        {
            action->Call(EventType::Command, 0, s_msgRemove);
            Changed(true);
        }
    }
    if (!stricmp(name, m_text))
        Call(EventType::Command, 0, s_msgRemove);
}

CAction* __fastcall CAction::AddAction(ZGEOM* geom, const char* name, const char* text, EActionType type,
                                       unsigned short message, unsigned int target, int priority, unsigned int id)
{
    CAction* action = static_cast<CAction*>(geom->FindEvent("ZGEOM_Action"));
    if (!action)
    {
        action = static_cast<CAction*>(geom->AddEventRunTime("ZGEOM_Action", 0));
        if (!action)
            return 0;
    }
    action->Call(EventType::Init, geom, 0);
    unsigned int handle = ConvPtr(action);
    action->Initialize(name, text, type, message, target, priority, 0, id);
    action->Call(EventType::Init2, 0, 0);
    return static_cast<CAction*>(ResolveReference(handle));
}

void CAction::SetNames(const char* name, const char* text)
{
    if (m_actionName)
        g_pSysInterface->FreeString(m_actionName);
    if (name)
    {
        m_actionName = g_pSysInterface->AllocString(strlen(name) + 1);
        strcpy(m_actionName, name);
    }
    else
    {
        m_actionName = 0;
        // The original both-null path still attempts to copy the second name.
        if (!text)
        {
            m_text = g_pSysInterface->AllocString(strlen(text) + 1);
            strcpy(m_text, text);
        }
    }
    if (text)
    {
        if (m_text)
            g_pSysInterface->FreeString(m_text);
        m_text = g_pSysInterface->AllocString(strlen(text) + 1);
        strcpy(m_text, text);
    }
}

void CAction::ChangeNames(const char* name)
{
    SetNames(name, 0);
    Changed(true);
}

void CAction::SetType(EActionType type)
{
    m_type = type;
    Changed(true);
}

void CAction::SetPriority(int priority)
{
    m_priority = priority;
    Changed(true);
}

void CAction::SetMessage(unsigned short message)
{
    m_message = message;
}

void CAction::Changed(bool changed)
{
    if (m_notify)
        m_geom->SendCommand(s_msgOptionsChanged, (void*)(changed ? 1 : 2), m_geom);
}

CAction* CAction::FindAction(const char* name, const char* text, EActionType type, unsigned int id)
{
    if (m_notify)
    {
        ZStackArray<32, CAction*>* actions = GetActionArray();
        for (unsigned int i = 0; i != actions->count; ++i)
        {
            CAction* action = actions->entries[i];
            if ((!name || !stricmp(name, action->m_text)) &&
                (type == ACTION_TYPE_ANY || action->m_type == type) &&
                (!id || action->m_id == id))
                return action;
        }
    }
    else
    {
        REFTAB* events = m_geom->m_events->m_events;
        if (!events)
            return 0;
        RefRun it;
        events->RunInitNxtRef(&it);
        unsigned int ref;
        while ((ref = m_geom->m_events->m_events->RunNxtRef(&it)), it._RunPtr)
        {
            CAction* action = static_cast<CAction*>(ResolveReference(ref));
            if (action->m_name && !striwcmp(action->m_name, "Action") &&
                (!name || !stricmp(name, action->m_text)) &&
                (type == ACTION_TYPE_ANY || action->m_type == type) &&
                (!id || action->m_id == id))
                return action;
        }
    }
    return 0;
}

void CAction::EnableActions(const char* name, bool enable)
{
    ZStackArray<32, CAction*>* actions = GetActionArray();
    for (unsigned int i = 0; i != actions->count; ++i)
    {
        CAction* action = actions->entries[i];
        if (!name || !*name || !stricmp(name, action->m_text))
        {
            if (enable)
                action->m_actionFlags &= ~DisabledByName;
            else
                action->m_actionFlags |= DisabledByName;
        }
    }
}

void CAction::SafeDelete()
{
    if (CActionController::GetCurrentController(false))
    {
        if (!CActionController::m_pDeleteActions)
            CActionController::m_pDeleteActions = new REFTAB32;
        CActionController::m_pDeleteActions->Add(ConvPtr(this));
    }
}

void CAction::Show()
{
    m_actionFlags &= ~Hidden;
}

void CAction::Hide()
{
    m_actionFlags |= Hidden;
}
