#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\checkvisible.cpp"

#include "checkvisible.h"
#include "engine/system/uprintf.h"
#include "engine/system/module_debug.h"
#include "visibilitymessages.h"
#include "engine/geomsextend/zctrliklnkobj.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zmath.h"
#include "engine/timetype_product.inl"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include <string.h>

CCheckVisible::Message CCheckVisible::BaseEventMapGlobalCCheckVisible[] = {
    {"Msg_SeerObjectAdd", 0, &CCheckVisible::OnSeerObjectAdd},
    {"Msg_SeerAdd", 0, &CCheckVisible::OnSeerAdd},
    {"Msg_SeerDel", 0, &CCheckVisible::OnSeerDel},
    {"Msg_ObjectAdd", 0, &CCheckVisible::OnObjectAdd},
    {"Msg_ObjectDel", 0, &CCheckVisible::OnObjectDel},
    {"Msg_SetVisRange", 0, &CCheckVisible::OnSetVisRange},
    {"Msg_SetVisFov", 0, &CCheckVisible::OnSetVisFov},
    {"Msg_SetVisOffset", 0, &CCheckVisible::OnSetVisOffset},
    {"Msg_SetVisLightMultiplier", 0, &CCheckVisible::OnSetVisLightMultiplier},
    {"Msg_ForceVisible", 0, &CCheckVisible::OnForceVisible},
    {"Msg_GetAllVisible", 0, &CCheckVisible::OnGetAllVisible},
    {"Msg_CheckVisibleTo", 0, &CCheckVisible::OnCheckVisibleTo},
    {"Msg_SendVisiblePing", 0, &CCheckVisible::OnSendVisiblePing},
};

__declspec(dllexport) ZROUTCLASSINFO ZLIST_CheckVisible_ClassInfo(
    "ZLIST_CheckVisible", sizeof(CCheckVisible), 0, "CheckVisible", "ZLIST",
    0, EventType::Init | EventType::End | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCheckVisible>::AllocOne);

float CCheckVisible::m_fInvisible = 0.0f;
float CCheckVisible::m_fShowCheck = 0.0f;
float CCheckVisible::m_fShowLight = 0.0f;

CCheckVisible::CCheckVisible() : m_nextObject(0), m_nextSeer(0), m_refs(32, 0)
{
    memset(m_objects, 0, sizeof(m_objects));
    memset(m_seers, 0, sizeof(m_seers));
    m_visible = REH2_REGISTER_MESSAGE("ObjectVisible", 70);
    m_notVisible = REH2_REGISTER_MESSAGE("ObjectNotVisible", 71);
    REH2_REGISTER_EVENT_MESSAGES(BaseEventMapGlobalCCheckVisible, 73);

    m_invisibleCommand = new CConsoleCommandVar(
        "Invisible", "When set, enemies can not see Hero", &m_fInvisible);
    g_pSysInterface->RegisterCommand(m_invisibleCommand);
    m_showCommand = new CConsoleCommandVar(
        "Show_Visible", "When set vision is displayed as lines. Green can see - red can not", &m_fShowCheck);
    g_pSysInterface->RegisterCommand(m_showCommand);
    m_lightCommand = new CConsoleCommandVar(
        "Show_Visible_Light", "When set light intensit perceived is displayed on screen.", &m_fShowLight);
    g_pSysInterface->RegisterCommand(m_lightCommand);
}

CCheckVisible::~CCheckVisible()
{
    delete[] m_messages;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_invisibleCommand);
    delete m_invisibleCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_showCommand);
    delete m_showCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_lightCommand);
    delete m_lightCommand;
}

void CCheckVisible::Init(ZLIST*, DBREAD&)
{
}

bool CCheckVisible::Save(ZSaveGame* save)
{
    ZEventBase::Save(save);
    save->Add(m_objects, sizeof(m_objects));
    save->Add(m_seers, sizeof(m_seers));
    *save << m_nextObject;
    *save << m_nextSeer;
    return true;
}

bool CCheckVisible::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    load->Get(m_objects, sizeof(m_objects));
    load->Get(m_seers, sizeof(m_seers));
    *load >> m_nextObject;
    *load >> m_nextSeer;
    return true;
}

struct VisibilityValue
{
    unsigned int seer;
    float value;
};

// Earlier Windows reports that Msg_SeerObjectAdd replaces Msg_SeerAdd.
// Retail and SLUS keep the name conversion here and on six failed lookups
// below. ForceVisible converts both names before destroying either string.
int CCheckVisible::OnSeerAdd(void* data)
{
    REH2_UPRINTF("Error: Msg_SeerAdd - Use Msg_SeerObjectAdd instead - %s",
        (char*)g_pSysInterface->m_engine->GeomRefToPtr((unsigned int)data)->CalcTotalName(true));
    return 0;
}

int CCheckVisible::OnObjectAdd(void* data)
{
    unsigned int object = AddObject((unsigned int)data);
    for (unsigned int i = 0; i < Capacity; ++i)
    {
        if (m_seers[i].ref)
            AddSeerObject(i, object);
    }
    return 0;
}

int CCheckVisible::OnSeerDel(void* data)
{
    DelSeer((unsigned int)data);
    return 0;
}

int CCheckVisible::OnObjectDel(void* data)
{
    DelObject((unsigned int)data);
    return 0;
}

int CCheckVisible::OnSeerObjectAdd(void* data)
{
    VisibilityPair* pair = (VisibilityPair*)data;
    unsigned int object = pair->object;
    unsigned int seer = pair->seer;
    unsigned int i = AddSeer(seer);
    unsigned int j = AddObject(object);
    AddSeerObject(i, j);
    return 0;
}

int CCheckVisible::OnSetVisRange(void* data)
{
    VisibilityValue* request = (VisibilityValue*)data;
    unsigned int index;
    if (GetSeer(&index, request->seer))
    {
        float range = request->value;
        if (range < 10.0f)
            range = 10.0f;
        else if (range > 10000.0f)
            range = 10000.0f;
        m_seers[index].range = range;
        return 1;
    }
    REH2_UPRINTF("Warning: OnSetVisRange() %s is not a registered seer",
        (char*)g_pSysInterface->m_engine->GeomRefToPtr(request->seer)->CalcTotalName(true));
    return 0;
}

int CCheckVisible::OnSetVisFov(void* data)
{
    VisibilityValue* request = (VisibilityValue*)data;
    unsigned int index;
    if (GetSeer(&index, request->seer))
    {
        float fov = request->value;
        if (fov < 0.0f)
            fov = 0.0f;
        else if (fov > 360.0f)
            fov = 360.0f;
        m_seers[index].fovCos = fast_cos(fov * (3.14159265f / 360.0f));
        return 1;
    }
    REH2_UPRINTF("Warning: OnSetVisFov() %s is not a registered seer",
        (char*)g_pSysInterface->m_engine->GeomRefToPtr(request->seer)->CalcTotalName(true));
    return 0;
}

int CCheckVisible::OnSetVisOffset(void* data)
{
    VisibilityOffset* request = (VisibilityOffset*)data;
    unsigned int index;
    if (GetSeer(&index, request->seer))
    {
        vcpy(m_seers[index].offset, request->offset);
        return 1;
    }
    REH2_UPRINTF("Warning: OnSetVisOffset() %s is not a registered seer",
        (char*)g_pSysInterface->m_engine->GeomRefToPtr(request->seer)->CalcTotalName(true));
    return 0;
}

int CCheckVisible::OnSetVisLightMultiplier(void* data)
{
    VisibilityValue* request = (VisibilityValue*)data;
    unsigned int index;
    if (GetSeer(&index, request->seer))
    {
        m_seers[index].lightMultiplier = request->value;
        return 1;
    }
    REH2_UPRINTF("Warning: OnSetVisLightMultiplier() %s is not a registered seer",
        (char*)g_pSysInterface->m_engine->GeomRefToPtr(request->seer)->CalcTotalName(true));
    return 0;
}

int CCheckVisible::OnForceVisible(void* data)
{
    VisibilityPair* pair = (VisibilityPair*)data;
    for (unsigned int i = 0; i < Capacity; ++i)
    {
        if (m_seers[i].ref == pair->seer)
        {
            for (unsigned int j = 0; j < Capacity; ++j)
            {
                if (m_objects[j].ref == pair->object)
                {
                    UpdateVisible(i, j, true, true);
                    return 1;
                }
            }
        }
    }
    REH2_UPRINTF("Warning: OnForceVisible() Seer %s or Object %s not found",
        (char*)g_pSysInterface->m_engine->GeomRefToPtr(pair->seer)->CalcTotalName(true),
        (char*)g_pSysInterface->m_engine->GeomRefToPtr(pair->object)->CalcTotalName(true));
    return 0;
}

int CCheckVisible::OnGetAllVisible(void* data)
{
    unsigned int index;
    if (GetSeer(&index, (unsigned int)data))
    {
        Seer& seer = m_seers[index];
        for (unsigned int i = 0; i < Capacity; ++i)
        {
            Visibility& state = seer.objects[i];
            if (state.IsActive() && state.IsVisible())
                UpdateVisible(index, i, true, true);
        }
        return 1;
    }
    return 0;
}

int CCheckVisible::OnCheckVisibleTo(void* data)
{
    VisibilityQuery* query = (VisibilityQuery*)data;
    unsigned int index;
    if (GetSeer(&index, query->seer))
    {
        Seer& seer = m_seers[index];
        for (unsigned int i = 0; i < Capacity; ++i)
        {
            if (m_objects[i].ref == query->object)
            {
                Visibility& state = seer.objects[i];
                if (state.IsActive() && state.IsVisible())
                    query->visible = true;
                else
                    query->visible = false;
                break;
            }
        }
        return 1;
    }
    return 0;
}

int CCheckVisible::OnSendVisiblePing(void* data)
{
    unsigned int index;
    if (GetObject(&index, (unsigned int)data))
    {
        for (unsigned int i = 0; i < Capacity; ++i)
        {
            Visibility& state = m_seers[i].objects[index];
            if (state.IsActive() && state.IsVisible())
                UpdateVisible(i, index, true, true);
        }
        return 1;
    }
    return 0;
}

unsigned int CCheckVisible::AddSeer(unsigned int ref)
{
    unsigned int index;
    if (GetSeer(&index, ref))
        return index;
    for (index = 0; index < Capacity; ++index)
    {
        if (!m_seers[index].ref)
        {
            m_seers[index].ref = ref;
            m_seers[index].fovCos = fast_cos(1.04719755f);
            m_seers[index].range = 3000.0f;
            m_seers[index].lightMultiplier = 1.0f;
            m_seers[index].flags = 0;
            float* offset = m_seers[index].offset;
            offset[0] = offset[1] = offset[2] = 0.0f;
            for (unsigned int i = 0; i < Capacity; ++i)
                m_seers[index].objects[i].active = 0;
            if (g_pSysInterface->m_engine->GeomRefToPtr(ref)->IsDerivedFrom(ZCTRLIKLNKOBJ::TypeID))
                m_seers[index].flags |= 1;
            return index;
        }
    }
    // Both targets break on capacity exhaustion without returning an index.
    ModuleDebugBreak();
}

bool CCheckVisible::GetSeer(unsigned int* index, unsigned int ref) const
{
    for (unsigned int i = 0; i < Capacity; ++i)
    {
        if (m_seers[i].ref == ref)
        {
            *index = i;
            return true;
        }
    }
    return false;
}

void CCheckVisible::DelSeer(unsigned int ref)
{
    unsigned int index;
    if (GetSeer(&index, ref))
        m_seers[index].ref = 0;
}

unsigned int CCheckVisible::AddObject(unsigned int ref)
{
    unsigned int index;
    if (GetObject(&index, ref))
        return index;
    for (index = 0; index < Capacity; ++index)
    {
        if (!m_objects[index].ref)
        {
            m_objects[index].ref = ref;
            m_objects[index].flags = 0;
            if (g_pSysInterface->m_engine->GeomRefToPtr(ref)->IsDerivedFrom(ZCTRLIKLNKOBJ::TypeID))
                m_objects[index].flags |= 1;
            return index;
        }
    }
    // Both targets break on capacity exhaustion without returning an index.
    ModuleDebugBreak();
}

bool CCheckVisible::GetObject(unsigned int* index, unsigned int ref) const
{
    for (unsigned int i = 0; i < Capacity; ++i)
    {
        if (m_objects[i].ref == ref)
        {
            *index = i;
            return true;
        }
    }
    return false;
}

void CCheckVisible::DelObject(unsigned int ref)
{
    unsigned int index;
    if (GetObject(&index, ref))
    {
        for (unsigned int i = 0; i < Capacity; ++i)
        {
            Visibility& state = m_seers[i].objects[index];
            if (state.IsActive() && state.IsVisible())
                UpdateVisible(i, index, false, false);
            state.active = 0;
        }
        m_objects[index].ref = 0;
    }
    else
        REH2_UPRINTF("Warning: DelObject() %s is not a registered object",
            (char*)g_pSysInterface->m_engine->GeomRefToPtr(ref)->CalcTotalName(true));
}

void CCheckVisible::AddSeerObject(unsigned int seer, unsigned int object)
{
    Visibility& state = m_seers[seer].objects[object];
    if (!state.IsActive())
    {
        state.active = 1;
        state.visible = 0;
        state.time = MultiplyTime(g_pSysInterface->m_frameTime, TIMETYPE(100)).secs >> 10;
    }
}

void CCheckVisible::GetSeerPosDir(float* pos, float* dir, ZGEOM* geom, const float* offset, bool controlled)
{
    if (controlled)
    {
        ZCTRLIKLNKOBJ* actor = (ZCTRLIKLNKOBJ*)geom;
        float matrix[9];
        if (!actor->GetIKBoneMatPos(actor->HeadBoneIndex(), matrix, pos))
        {
            actor->GetFocusMatPos(matrix, pos);
            pos[1] += 30.0f;
        }
        else
            pos[1] += 10.0f;
        actor->GetRootMatPos(matrix, pos);
        vcpy(dir, matrix + 6);
    }
    else
    {
        vcpy(pos, offset);
        vset(dir, 0.0f, 0.0f, 1.0f);
        geom->GetRootPoint(pos);
        geom->GetRootVect(dir);
    }
}

void CCheckVisible::GetObjectPosSneak(float* pos, bool* sneak, ZGEOM* geom, bool controlled)
{
    if (controlled)
    {
        ZCTRLIKLNKOBJ* actor = (ZCTRLIKLNKOBJ*)geom;
        float matrix[9];
        float offset = 0.0f;
        int bone;
        if (actor->GetController() == ZCTRLIKLNKOBJ::Controller1 && actor->IsDead())
        {
            bone = actor->PelvisBoneIndex();
            offset = 10.0f;
        }
        else
            bone = actor->HeadBoneIndex();
        if (!actor->GetIKBoneMatPos(bone, matrix, pos))
            actor->GetFocusMatPos(matrix, pos);
        actor->GetRootPoint(pos);
        pos[1] += offset;
        *sneak = actor->IsSneaking() && !actor->IsRunning();
        *sneak = *sneak || (actor->IsStanding() && !actor->IsRunning() && !actor->IsWalking());
    }
    else
    {
        OriginInRoot(pos, geom);
        *sneak = false;
    }
}

void CCheckVisible::UpdateVisible(unsigned int seer, unsigned int object, bool visible, bool force)
{
    Seer& viewer = m_seers[seer];
    Visibility& state = viewer.objects[object];
    if (!m_fInvisible && visible)
    {
        if (!state.IsVisible() || force)
        {
            state.visible = 1;
            m_geom->SendCommand(viewer.ref, m_visible, (void*)m_objects[object].ref);
        }
    }
    else if (state.IsVisible())
    {
        state.visible = 0;
        m_geom->SendCommand(viewer.ref, m_notVisible, (void*)m_objects[object].ref);
    }
}

// VC6 calls the fixed-point product in these conversions and expands it
// at the two remaining sites in FrameUpdate.
#pragma inline_depth(0)
static inline int Centiseconds(const TIMETYPE& time, const TIMETYPE& scale)
{
    return (time * scale).secs >> 10;
}
#pragma inline_depth()

void CCheckVisible::FrameUpdate()
{
    RefRun iter;
    REFTAB* lines = &m_refs;
    if (lines)
    {
        lines->RunInitNxtRef(&iter);
        for (unsigned int line = lines->RunNxtRef(&iter); iter._RunPtr; line = lines->RunNxtRef(&iter))
            g_pSysInterface->m_engine->m_pRoot->RemoveLine(line);
    }
    lines->Clear();

    unsigned short now;
    int checks = 5;
    {
        TIMETYPE time = g_pSysInterface->m_frameTime;
        now = Centiseconds(time, TIMETYPE(100.0f)) & 0x3fff;
    }
    int seers = 20;
    bool cached[Capacity];
    bool active[Capacity];
    bool sneaking[Capacity];
    float positions[Capacity][3];
    memset(cached, 0, sizeof(cached));

    for (unsigned int count = 0; ; ++m_nextSeer, ++count)
    {
        if (m_nextSeer == Capacity)
        {
            static TIMETYPE fLastZero;
            fLastZero = g_pSysInterface->m_frameTime;
            m_nextSeer = 0;
        }
        if (count == Capacity)
            return;
        Seer& seer = m_seers[m_nextSeer];
        if (!seer.ref)
            continue;
        if (!seers--)
            return;

        ZGEOM* viewer = g_pSysInterface->m_engine->GeomRefToPtr(seer.ref);
        float pos[3], dir[3];
        GetSeerPosDir(pos, dir, viewer, seer.offset, bool(seer.flags & 1));
        bool enabled = viewer->m_pBaseGeom->Active();

        for (; m_nextObject != Capacity; ++m_nextObject)
        {
            const unsigned int index = m_nextObject;
            Visibility& state = seer.objects[index];
            if (!state.IsActive())
                continue;

            // Compare the 14-bit centisecond clock across wraparound.
            unsigned short next = state.time;
            if (next > now)
            {
                if (next - now < 0x1fff)
                    continue;
            }
            else if (now - next > 0x1fff)
                continue;

            // Each update replaces only the 14-bit time. Referencing the same
            // field through both names keeps VC6's word-sized XOR and mask.
            if (!enabled)
            {
                const TIMETYPE& time = g_pSysInterface->m_frameTime;
                {
                    TIMETYPE retry = time + TIMETYPE(1);
                    state.time ^= seer.objects[index].time ^ Centiseconds(retry, TIMETYPE(100.0f));
                }
                continue;
            }

            float* target = positions[m_nextObject];
            bool* sneak = &sneaking[m_nextObject];
            if (!cached[m_nextObject])
            {
                cached[m_nextObject] = true;
                Object& obj = m_objects[m_nextObject];
                ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(obj.ref);
                GetObjectPosSneak(target, sneak, geom, bool(obj.flags & 1));
                active[m_nextObject] = geom->m_pBaseGeom->Active();
            }
            if (!active[m_nextObject])
            {
                UpdateVisible(m_nextSeer, m_nextObject, false, false);
                const TIMETYPE& time = g_pSysInterface->m_frameTime;
                {
                    TIMETYPE retry = time + TIMETYPE(1);
                    state.time ^= seer.objects[index].time ^ Centiseconds(retry, TIMETYPE(100));
                }
                continue;
            }

            float delta[3], direction[3];
            vsub(delta, target, pos);
            float distance = vnorm(direction, delta);
            if (distance > 10000.0f)
                distance = 10000.0f;
            if (distance > seer.range)
            {
                UpdateVisible(m_nextSeer, m_nextObject, false, false);
                TIMETYPE retry = g_pSysInterface->m_frameTime + TIMETYPE(1)
                    + TIMETYPE::FromSeconds((distance - seer.range) * 0.0005f);
                float seconds = AsSeconds(retry);
                {
                    TIMETYPE delayed = TIMETYPE::FromSeconds(seconds);
                    state.time ^= seer.objects[index].time ^ Centiseconds(delayed, TIMETYPE(100));
                }
                continue;
            }

            if ((!(distance < 200.0f) || *sneak) &&
                (dir[0] * direction[0] + dir[1] * direction[1] + dir[2] * direction[2]) < seer.fovCos)
            {
                if (m_fShowCheck)
                    m_refs.Add(g_pSysInterface->m_engine->m_pRoot->AddLine(target, pos, 0xffff0000));
                UpdateVisible(m_nextSeer, m_nextObject, false, false);
                state.time ^= seer.objects[index].time ^ now;
                continue;
            }

            COLI lineTest;
            vcpy(lineTest.lp, pos);
            vcpy(lineTest.ln, delta);
            if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
                &lineTest, GT_StdObjs, GeomCollision::Sight, -1, true, true))
            {
                if (m_fShowCheck)
                    m_refs.Add(g_pSysInterface->m_engine->m_pRoot->AddLine(target, pos, 0xffff0000));
                UpdateVisible(m_nextSeer, m_nextObject, false, false);
                state.time ^= seer.objects[index].time ^
                    (MultiplyTime(g_pSysInterface->m_frameTime + TIMETYPE(1), TIMETYPE(100)).secs >> 10);
            }
            else
            {
                unsigned int color = 0xff00ff00;
                bool visible = true;

                if (!state.IsVisible())
                {
                    Object& object = m_objects[m_nextObject];
                    ZGEOM* hit = g_pSysInterface->m_engine->GeomRefToPtr(object.ref);
                    if (hit->IsDerivedFrom(ZCTRLIKLNKOBJ::TypeID))
                    {
                        ZCTRLIKLNKOBJ* actor = (ZCTRLIKLNKOBJ*)hit;
                        float light = actor->LightReceived() * seer.lightMultiplier;
                        if (light < 0.75f)
                        {
                            const float range = seer.range;
                            float factor = (range - distance) / (range - seer.range * 0.02f);
                            if (factor < 0.0f)
                                factor = 0.0f;
                            else if (factor > 1.0f)
                                factor = 1.0f;
                            light += factor * 0.6f - 0.2f;
                        }

                        if (light < 0.25f)
                            visible = false;
                        else if (light < 0.75f)
                        {
                            float draw = g_pSysInterface->FRand(
                                REH2_SOURCE_FILE, 731);
                            visible = draw < (light - 0.25f) * 2.0f;
                        }
                        else
                            visible = true;

                        if (m_fShowLight)
                        {
                            viewer->Parent();
                            actor->LightReceived();
                        }
                        if (m_fShowCheck)
                        {
                            float red[3], green[3], rgb[3];
                            vset(red, 255.0f, 0.0f, 0.0f);
                            vset(green, 0.0f, 255.0f, 0.0f);
                            vpul(rgb, red, green, (light - 0.25f) * 2.0f);
                            color = (((0xffffff00u | (int)rgb[0]) << 8 | (int)rgb[1]) << 8) | (int)rgb[2];
                        }
                    }
                }

                if (m_fShowCheck)
                    m_refs.Add(g_pSysInterface->m_engine->m_pRoot->AddLine(target, pos, color));
                UpdateVisible(m_nextSeer, m_nextObject, visible, false);
                state.time ^= seer.objects[index].time ^
                    (MultiplyTime(g_pSysInterface->m_frameTime + TIMETYPE(1), TIMETYPE(100)).secs >> 10);
            }
            if (!--checks)
                return;
        }
        m_nextObject = 0;
        if (!checks)
            return;
    }
}
