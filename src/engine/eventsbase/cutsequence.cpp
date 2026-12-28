#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\cutsequence.cpp"

#include "engine/system/module_debug.h"
#include "engine/geomsbase/zenvironment.h"
#include "engine/eventsbase/cutsequence.h"
#include "engine/eventsbase/zmatposanim.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/audio/audio.h"
#include "engine/geomsbase/soundstop_inline.h"
#include "engine/audio/subtitle.h"
#include "engine/audio/soundevent.h"
#include "engine/audio/soundengine/soundgraph.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/timetype_math.inl"
#include "engine/zstdlib/zmath.h"
#include "engine/audio/soundlevels_inline.h"
#include "engine/geomsbase/zgeomfriend.h"
#include "engine/geomsbase/zgroup_inline.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/system/actionmapdefinition.h"
#include "engine/eventsbase/cutsequence_inline.h"
#include "engine/eventsbase/cutrequest_inline.h"
#include "engine/eventsbase/cuicommand_inline.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/zstring.h"
#include "engine/geomsextend/zlnkwhands.h"
#include "engine/geomsextend/zlnkobj.h"
#include "engine/geomsextend/ziklnkobj.h"

#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zbasegeom_command.h"
#include "engine/geomsbase/zgate.h"
#include "engine/geomsextend/zplayer.h"
#include "engine/geomsbase/zcamera_render_inline.h"
#include "engine/zstdlib/zbasegeom_inline.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"

#include <string.h>
#include <stdlib.h>

#pragma pack(push, 1)
class CCutSequence : public CBaseEvent<ZLIST>
{
public:
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    virtual void Init(ZLIST*, DBREAD&);
    virtual void LoadInit(DBREAD&);

    typedef SSequenceData Data;
    Data m_data;
    unsigned short m_requestData;
    unsigned short m_pause;
    unsigned short m_unpause;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_CutSequence_ClassInfo(
    "ZLIST_CutSequence", sizeof(CCutSequence), 0, "CutSequence", "ZLIST",
    1, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequence>::AllocOne);

void CCutSequence::Init(ZLIST*, DBREAD& input)
{
    RefRun run;
    LoadInit(input);
    if (m_geom->m_refs)
    {
        m_geom->m_refs->RunInitNxtRef(&run);
        unsigned int ref = m_geom->m_refs->RunNxtRef(&run);
        while (run._RunPtr)
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
            if (geom && strstr(geom->Name(), "Position"))
                geom->Hide(true);
            ref = m_geom->m_refs->RunNxtRef(&run);
        }
    }
}

bool CCutSequence::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    LoadInit(*GetInput());
    return true;
}

void CCutSequence::LoadInit(DBREAD& input)
{
    m_requestData = REH2_REGISTER_MESSAGE("CutSequenceRequestData", 84);
    m_pause = REH2_REGISTER_MESSAGE("Pause", 85);
    m_unpause = REH2_REGISTER_MESSAGE("UnPause", 86);
    m_data.start = static_cast<float>(input);
    m_data.end = static_cast<float>(input);
    m_data.restore = static_cast<int>(input) != 0;
}

int CCutSequence::Command(unsigned short command, void* data)
{
    if (command == m_requestData)
        *static_cast<Data**>(data) = &m_data;
    return 0;
}

SInputActionDefinition ZActionMapActionsCutSequenceActionMap[] = {
    {"DropCutSequence", ActionActivation::Hold, "K_ESCAPE", "0", 0, 0, 0},
    {"DropCutSequence2", ActionActivation::Hold, "K_ESCAPE", "0", 0, 0, 0},
    {"DropCutSequence3", ActionActivation::Hold, "K_ESCAPE", "0", 0, 0, 0},
    {"DDropCutSequence", ActionActivation::Hold, "K_ESCAPE", "0", 0, 0, ActionOption::DebugKey},
    {"OverrideMap", ActionActivation::Hold, "K_M", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(CutSequenceActionMap, false)

ZActionMapDefinition** GetCutsequenceActionMaps()
{
    static ZActionMapDefinition* aMaps[] = { &ZActionMapCutSequenceActionMapInstance, 0 };
    return aMaps;
}

__declspec(dllexport) ZROUTCLASSINFO ZLIST_CutSequenceList_ClassInfo(
    "ZLIST_CutSequenceList", sizeof(CCutSequenceList), 0, "CutSequenceList", "ZLIST",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequenceList>::AllocOne);

#pragma pack(push, 1)
class CCutSequenceInfo : public CBaseEvent<ZLIST>
{
public:
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    virtual void Init(ZLIST*, DBREAD&);
    virtual void LoadInit(DBREAD&);

    typedef SSequenceInfo Info;
    struct Request
    {
        const char* name;
        Info* info;
    };

    Info m_info;
    unsigned short m_requestInfo;
};
#pragma pack(pop)

CCutSequenceList::CCutSequenceList()
    : m_startRequested(false), m_destGroup(0), m_camera(0), m_requester(0),
      m_useDestGroup(false), m_playerCollisionDisabled(false), m_running(false), m_cleanupPending(false),
      m_ownsDestGroup(false), m_cutSequenceLights(false), m_events(16, 0),
      m_endFrame(0.0f), m_nextEventFrame(0), m_savedEventIndex(-1),
      m_duplicates(16, 4), m_pushed(16, 4)
{
}

LINKREFTAB* CCutSequenceList::m_pQueue = 0;

void CCutSequenceList::RegisterInstance(unsigned int index)
{
    if (!index)
    {
        if (m_pQueue)
            ModuleDebugBreak();
        m_pQueue = new LINKREFTAB(4, sizeof(CutSequenceRequest) / sizeof(REF));
    }
    m_instanceIndex = index;
}

CCutSequenceList::~CCutSequenceList()
{
    if (m_pQueue)
    {
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
        m_pQueue->RemoveIfExists(ref);
        if (!m_pQueue->Count())
            delete m_pQueue;
        m_pQueue = 0;
    }
    if (m_running && m_forceCamera)
    {
        if (g_pSysInterface->m_currentRender->m_cutSequenceCount)
        {
            g_pSysInterface->m_currentRender->SetInCutSequence(false);
            ZRender* render = g_pSysInterface->m_currentRender;
            render->m_cutSequenceLights = false;
        }
    }
}

void CCutSequenceList::Init(ZLIST*, DBREAD& input)
{
    m_reuseInactive = false;
    LoadInit(input);
}

void CCutSequenceList::LoadInit(DBREAD& input)
{
    m_forceCamera = (int)input != 0;
    m_preventDrop = (int)input != 0;
    m_useDestGroup = (int)input != 0;
    m_destPos = input;
    m_autoStart = (int)input != 0;
    m_reuseInactive = (int)input != 0;
    if (input.GetType() == DataTag::Long)
        m_cutSequenceLights = (int)input != 0;
    if (input.GetType() == DataTag::Float)
        m_lightColorScale = input;
    m_autoStarted = false;
    m_startMsg = REH2_REGISTER_MESSAGE("CutSequence_Start", 271);
    m_endMsg = REH2_REGISTER_MESSAGE("CutSequence_End", 272);
    m_beginMsg = REH2_REGISTER_MESSAGE("CutSequence_Begin", 273);
    m_lastFrame = REH2_REGISTER_MESSAGE("CutSequence_LastFrame", 274);
    m_requestData = REH2_REGISTER_MESSAGE("CutSequenceRequestData", 275);
    m_requestInfo = REH2_REGISTER_MESSAGE("CutSequenceRequestInfo", 276);
    m_frameStart = REH2_REGISTER_MESSAGE("FrameStart", 277);
    m_frameEnd = REH2_REGISTER_MESSAGE("FrameEnd", 278);
    m_activate = REH2_REGISTER_MESSAGE("Activate", 279);
    m_pause = REH2_REGISTER_MESSAGE("Pause", 280);
    m_unpause = REH2_REGISTER_MESSAGE("UnPause", 281);
    m_setDestPos = REH2_REGISTER_MESSAGE("CutSequence_SetDestPos", 282);
    m_enableInfoDisplay = REH2_REGISTER_MESSAGE("MSG_ENABLEINFODISPLAY", 283);
    m_deleteObject = REH2_REGISTER_MESSAGE("MSG_DELETEOBJECT", 284);
    m_cameraAdd = REH2_REGISTER_MESSAGE("Camera_Add", 285);
    m_cameraAddWithPrio = REH2_REGISTER_MESSAGE("Camera_AddWithPrio", 286);
    m_cameraRemove = REH2_REGISTER_MESSAGE("Camera_Remove", 287);
    m_addForceCamera = REH2_REGISTER_MESSAGE("MainCameraControl_AddForceCamera", 288);
    m_removeForceCamera = REH2_REGISTER_MESSAGE("MainCameraControl_RemoveForceCamera", 289);

    m_sequenceCount = m_geom->m_refs->Count();
    m_activated = new char[m_sequenceCount];
    m_deactivated = new char[m_sequenceCount];
    for (int i = 0; i < (int)m_sequenceCount; ++i)
    {
        m_activated[i] = 0;
        m_deactivated[i] = 0;
    }
    g_pSysInterface->m_engine->GetSceneCom()->SetVal("16_9_Queue",
        (int)m_pQueue, CCOM_TYPE_INT32);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapCutSequenceActionMapInstance, "CutSequenceActionMap", 0);
}

void CCutSequenceList::LoadInit2()
{
    m_objects = ReadSceneGeom<ZLIST>("rCutSequenceObjects");
}

void CCutSequenceList::Init2()
{
    m_activeCameraList = ReadSceneCom("rActiveCameraList");
    for (int i = 0; i < (int)m_sequenceCount; ++i)
    {
        ZLIST* sequence = GetSequence(i);
        if (sequence)
        {
            SSequenceData* data = GetSequenceData(sequence);
            if (data && data->end > m_endFrame)
                m_endFrame = data->end;
        }
    }
    if (m_autoStart)
    {
        (char*)m_geom->CalcTotalNameShort(true);
        m_flags |= EventFlag::Init2Called;
        m_autoStart = false;
        m_autoStarted = true;
        m_geom->CallEvents(EventType::Init2, 0, 0, 0);
        m_geom->SendCommand(m_geom, m_startMsg, 0);
    }
    LoadInit2();
}

void CCutSequenceList::AddEvent(CCutSequenceEvent* event)
{
    m_events.AddSort((unsigned int)event, (float)event->GetFrameNr(), 0);
}

void CCutSequenceList::End()
{
    g_pSysInterface->m_actions->RemoveActionMap("CutSequenceActionMap");
    if (m_activated)
        delete[] m_activated;
    if (m_deactivated)
        delete[] m_deactivated;
}

// Both tables use four words after the object reference. Gates and
// environments share the duplicate table. Pushed states reuse the two
// outer fields to control restoration of transform and activity.
struct CutObjectData
{
    static CutObjectData* Add(REFTAB* table, REF ref)
    {
        return reinterpret_cast<CutObjectData*>(table->Add(ref));
    }

    union { unsigned int wasOpen; unsigned int keepTransform; };
    unsigned int uses;
    REF source;
    union { unsigned int wasActive; unsigned int deactivate; };
};

struct CutObjectEntry
{
    static CutObjectEntry* FromWords(REF* words)
    {
        return reinterpret_cast<CutObjectEntry*>(words);
    }

    REF object;
    CutObjectData data;
};

static inline unsigned int* FindCutObjectBySource(REFTAB* entries, unsigned int ref)
{
    if (entries)
    {
        RefRun it;
        entries->RunInitNxtRef(&it);
        while (unsigned int* entry = entries->RunNxtRefPtr(&it))
            if (CutObjectEntry::FromWords(entry)->data.source == ref)
                return entry;
    }
    return 0;
}

inline unsigned int* CCutSequenceList::FindPushStateObject(unsigned int ref)
{
    return FindCutObjectBySource(&m_pushed, ref);
}

unsigned int* CCutSequenceList::FindDuplicateObject(unsigned int ref)
{
    return FindCutObjectBySource(&m_duplicates, ref);
}

ZIKLNKOBJ* CCutSequenceList::GetIKLnkObj(ZGEOM* geom)
{
    if (geom && geom->IsDerivedFrom(ZGROUP::TypeID))
    {
        ZGROUP* group = static_cast<ZGROUP*>(geom);
        for (ZBaseGeom* child = group->m_last; ForNotGroupsCheck(child); child = child->GetPrev())
        {
            ZGEOM* object = child->m_pExtraGeom;
            if (object)
            {
                if (object->IsDerivedFrom(ZIKLNKOBJ::TypeID))
                    return static_cast<ZIKLNKOBJ*>(object);
                if (object->IsDerivedFrom(ZLNKOBJ::TypeID))
                {
                    // SLUS 0x27599c reads the input group.
                    ZGeomFriend groupInfo(geom);
                }
            }
        }
    }
    return 0;
}

unsigned int CCutSequenceList::GetRootGeom(unsigned int ref)
{
    ZBaseGeom* original = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
    if (m_objects)
    {
        unsigned int result;
        if (m_objects->m_refs)
        {
            RefRun it;
            m_objects->m_refs->RunInitNxtRef(&it);
            for (result = m_objects->m_refs->RunNxtRef(&it); it._RunPtr;
                 result = m_objects->m_refs->RunNxtRef(&it))
            {
                ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(result);
                if (geom && !stricmp(original->Name(), geom->Name()))
                    return result;
            }
        }
        result = ref;
        m_geom->SendCommand(m_objects, REH2_REGISTER_MESSAGE("CutSequence_RootGeom", 564), &result);
        if (result != ref)
            return result;
    }
    return 0;
}

static inline CutObjectEntry* FindCutObject(REFTAB* entries, const char* name)
{
    if (entries)
    {
        RefRun it;
        entries->RunInitNxtRef(&it);
        while (CutObjectEntry* entry = CutObjectEntry::FromWords(entries->RunNxtRefPtr(&it)))
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(entry->object);
            if (geom && !stricmp(geom->Name(), name))
                return entry;
        }
    }
    return 0;
}

unsigned int CCutSequenceList::GetObjectRef(const char* name, REFTAB* refs, SSequenceInfo* info)
{
    // Lookups return the key and four payload words. Add returns just the payload.
    CutObjectEntry* existing = FindCutObject(&m_duplicates, name);
    if (existing)
    {
        ++existing->data.uses;
        return existing->object;
    }
    CutObjectEntry* pushed = FindCutObject(&m_pushed, name);
    if (pushed)
    {
        ++pushed->data.uses;
        return pushed->object;
    }

    RefRun it;
    if (refs)
    {
        refs->RunInitNxtRef(&it);
        for (unsigned int ref = refs->RunNxtRef(&it); it._RunPtr; ref = refs->RunNxtRef(&it))
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
            if (!geom)
                continue;
            int cmp = stricmp(geom->Name(), name);
            if (cmp != 0)
                continue;
            if (!g_pSysInterface->m_blood && geom->m_pExtraGeom->FindEvent("CutSeqBlood"))
                return 0;

            unsigned int result = 0;
            if (!m_reuseInactive && !geom->Active())
            {
                ZGROUP* parent = g_pSysInterface->m_engine->m_pRoot;
                unsigned int rootRef = GetRootGeom(ref);
                ZEngineDataBase* engine = g_pSysInterface->m_engine;
                ZBaseGeom* root = engine->GeomRefToBasePtr(rootRef);
                if (root)
                {
                    if (root->IsDerivedFrom(ZGATE::TypeID))
                    {
                        ZGATE* gate = static_cast<ZGATE*>(root->m_pExtraGeom);
                        bool open = gate->IsOpen();
                        gate->Open();
                        CutObjectData* entry = CutObjectData::Add(&m_duplicates, rootRef);
                        entry->wasOpen = open;
                        entry->uses = 1;
                        entry->source = ref;
                        return rootRef;
                    }
                    ZGEOM* source = geom->m_pExtraGeom;
                    ZIKLNKOBJ* from = GetIKLnkObj(source);
                    ZGEOM* owner = root->m_pExtraGeom;
                    ZIKLNKOBJ* to = GetIKLnkObj(owner);
                    if (from && to)
                    {
                        if (info && info->instantDeath)
                            to->SendCommand(to, REH2_REGISTER_MESSAGE("Msg_InstantDeath", 659), 0);
                        to->PushState();
                        to->CopyAnimFilePointersFrom(from);
                        if ((m_preventDrop || (info && !info->keepTransform)) && to->IsDerivedFrom(ZPlayer::TypeID))
                        {
                            m_playerCollisionDisabled = true;
                            static_cast<ZPlayer*>(to)->DisableCollision();
                        }
                        if (to->IsDerivedFrom(ZPlayer::TypeID) && static_cast<ZPlayer*>(to)->IsAiming())
                            static_cast<ZPlayer*>(to)->RemoveAimTarget(0.0f, 0);
                        if (!stricmp(objectName(m_geom), "C4_3ExitCutSequenceList") ||
                            !strcmp(objectName(m_geom), "C3_3ExitCutSequenceHitmanList") ||
                            !strcmp(objectName(m_geom), "C23HMExitCSList") ||
                            !strcmp(objectName(m_geom), "C2_2EscapeCutSequenceList"))
                        {
                            m_playerCollisionDisabled = true;
                            static_cast<ZPlayer*>(to)->DisableCollision();
                        }
                        CutObjectData* entry = CutObjectData::Add(&m_pushed, rootRef);
                        entry->keepTransform = 0;
                        entry->deactivate = 0;
                        if (info)
                        {
                            if (info->hideHandItems)
                            {
                                if (to->IsDerivedFrom(ZLNKWHANDS::TypeID))
                                {
                                    ZLNKWHANDS* hands = static_cast<ZLNKWHANDS*>(to);
                                    if (hands->GetRHandItem())
                                        hands->GetRHandItem()->Hide(true);
                                    if (hands->GetLHandItem())
                                        hands->GetLHandItem()->Hide(true);
                                }
                                else
                                    ((char*)m_geom->CalcTotalName(true), (char*)to->CalcTotalName(true));
                            }
                            entry->keepTransform = info->keepTransform;
                        }
                        entry->uses = 1;
                        entry->source = ref;
                        root->Hide(false);
                        return rootRef;
                    }
                    root->Hide(true);
                    ZBaseGeom* actualParent = root->Parent();
                    parent = static_cast<ZGROUP*>(actualParent->m_pExtraGeom);
                }
                if (m_useDestGroup)
                {
                    parent = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(m_destGroup));
                    ZBaseGeom* sourceParent = geom->Parent();
                    ZGROUP* srcParent = static_cast<ZGROUP*>(sourceParent->m_pExtraGeom);
                    parent->CreateParentsRecur(srcParent, &parent, true);
                    parent->MakeActive();
                }
                ZGEOM* copy = geom->m_pExtraGeom->Duplicate(parent, 0, 0, 0, true);
                SetObjectTM(g_pSysInterface->m_engine->GeomPtrToRef(copy),
                    g_pSysInterface->m_engine->GeomPtrToRef(geom));
                if (!copy)
                {
                    geom->Name();
                    return 0;
                }
                ZMatPosAnim* anim = static_cast<ZMatPosAnim*>(copy->FindEvent("MatPosAnim"));
                if (anim)
                {
                    ZBaseGeom* parentGeom = geom->Parent();
                    ZGEOM* owner = parentGeom->m_pExtraGeom;
                    if (owner)
                    {
                        float matrix[9], position[3];
                        owner->GetRootTM(matrix, position);
                        if (m_destPos)
                        {
                            ZBaseGeom* dest = g_pSysInterface->m_engine->GeomRefToBasePtr(m_destPos);
                            if (dest)
                            {
                                float rotation[9];
                                dest->GetRootTM(rotation, position);
                                mmmul(matrix, rotation);
                            }
                        }
                        anim->SetRotMat(matrix);
                        anim->RunOffscreen(true);
                    }
                }
                copy->InitAll();
                if (copy->m_classInfo->Type() & GeomType::Group)
                {
                    ZBaseGeom* obj = copy->m_pBaseGeom;
                    while (obj)
                    {
                        if (!obj->Parent() || !(obj->Parent()->Control() & BaseGeomControl::DynamicMask))
                            obj->MakeDynamic(true);
                        if (obj->GetType() & GeomType::Light)
                            obj->LightNotifyPotentialDetachment(true);
                        obj->SetControl(BaseGeomControl::LightListDirty, 0);
                        copy->RecurGetNext((const ZBaseGeom**)&obj);
                    }
                }
                else
                {
                    ZGEOM* parentGeom;
                    // Parent is virtual. A non-null result leads to a second query on both platforms.
                    if (!copy->Parent() ||
                        !((parentGeom = copy->Parent())->m_pBaseGeom->Control() & BaseGeomControl::DynamicMask))
                        copy->m_pBaseGeom->MakeDynamic(true);
                    if (copy->m_classInfo->Type() & GeomType::Light)
                        copy->m_pBaseGeom->LightNotifyPotentialDetachment(true);
                    copy->m_pBaseGeom->SetControl(BaseGeomControl::LightListDirty, 0);
                }
                result = g_pSysInterface->m_engine->GeomPtrToRef(copy);
                copy->MakeActive();
                if (!g_pSysInterface->m_engine->GeomRefToPtr(result))
                    continue;
                CutObjectData* entry = CutObjectData::Add(&m_duplicates, result);
                entry->wasOpen = 0;
                entry->uses = 1;
                entry->source = g_pSysInterface->m_engine->GeomPtrToRef(geom);
                if (geom->m_pExtraGeom && geom->m_pExtraGeom->m_classInfo->Type() == ZENVIRONMENT::TypeID)
                {
                    entry->wasActive = geom->Active();
                    geom->MakeActive();
                }
                ZIKLNKOBJ* link = GetIKLnkObj(copy);
                if (link)
                    link->SetCutSequence(true);
                copy->Hide(false);
            }
            else
            {
                unsigned int rootRef = GetRootGeom(ref);
                if (rootRef)
                    geom = g_pSysInterface->m_engine->GeomRefToBasePtr(rootRef);
                else
                    rootRef = g_pSysInterface->m_engine->GeomPtrToRef(geom);
                CutObjectData* entry = CutObjectData::Add(&m_pushed, rootRef);
                if (!geom->Active())
                {
                    geom->MakeActive();
                    geom->CallEvents(EventType::Init, 0, 0, 0);
                    entry->deactivate = 1;
                }
                else
                    entry->deactivate = 0;
                if (info)
                    entry->keepTransform = info->keepTransform;
                else
                    entry->keepTransform = 0;
                entry->uses = 1;
                entry->source = ref;
                ZGEOM* owner = geom->m_pExtraGeom;
                ZIKLNKOBJ* link = GetIKLnkObj(owner);
                if (link)
                    link->PushState();
                else
                    geom->m_pExtraGeom->PushState();
                result = rootRef;
            }
            ZBaseGeom* finalGeom = g_pSysInterface->m_engine->GeomRefToBasePtr(result);
            unsigned short message = REH2_REGISTER_MESSAGE("RunOffScreen", 880);
            finalGeom->SendCommandRecursive(message, (void*)1, 0);
            return result;
        }
    }
    (char*)m_geom->CalcTotalName(true);
    return 0;
}

void CCutSequenceList::SetObjectTM(unsigned int ref, unsigned int source)
{
    float matrix[9], pos[3];
    ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(source);
    if (!m_destPos)
    {
        geom->GetRootTM(matrix, pos);
        SetObjectTM(ref, matrix, pos);
    }
    else
    {
        geom->GetMat(matrix);
        geom->GetPos(pos);
        ZBaseGeom* dest = g_pSysInterface->m_engine->GeomRefToBasePtr(m_destPos);
        dest->GetRootMatPos(matrix, pos);
        SetObjectTM(ref, matrix, pos);
    }
}

void CCutSequenceList::SetObjectTM(unsigned int ref, float* matrix, float* pos)
{
    ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
    if (geom)
    {
        ZGEOM* owner = geom->m_pExtraGeom;
        ZIKLNKOBJ* link = GetIKLnkObj(owner);
        if (link)
            link->MoveToMatPos(matrix, pos);
        else
            geom->SetRootTM(matrix, pos);
    }
}

void CCutSequenceList::SetCamera(unsigned int ref)
{
    unsigned int mainCamera = ReadSceneCom("MainCamera");
    if (m_forceCamera && mainCamera)
    {
        if (m_camera)
            m_geom->SendCommand(mainCamera, m_removeForceCamera, (void*)m_camera);
        else
        {
            g_pSysInterface->m_currentRender->SetInCutSequence(true);
            ZRender* render = g_pSysInterface->m_currentRender;
            render->m_cutSequenceLights = m_cutSequenceLights;
        }
        ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        ZCAMERA* main = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(mainCamera));
        float nearDistance;
        if (g_pSysInterface->m_engine->GetSceneCom()->GetVal("CameraNear", &nearDistance))
            camera->SetNear(nearDistance);
        float farDistance;
        if (g_pSysInterface->m_engine->GetSceneCom()->GetVal("CameraFar", &farDistance))
        {
            char* option;
            if (g_pSysInterface->GetOption("DrawDistance", &option))
                farDistance /= atof(option);
            camera->SetFar(farDistance);
        }
        if (striwcmp(objectName(camera), "*_overridebackcol"))
        {
            camera->m_backColor = main->m_backColor;
            camera->m_fog[0] = main->m_fog[0];
            camera->m_fog[1] = main->m_fog[1];
            if (main->m_flags & ZCAMERA::DisableFog)
                camera->m_flags |= ZCAMERA::DisableFog;
            else
                camera->m_flags &= ~ZCAMERA::DisableFog;
        }
        g_pSysInterface->m_engine->m_pRoot->SetFogColor(camera->m_backColor);
        m_geom->SendCommand(mainCamera, m_addForceCamera, (void*)ref);
        unsigned int briefer = ReadSceneCom("rIngameBriefer");
        m_geom->SendCommand(briefer, m_enableInfoDisplay, 0);
        if (!m_camera)
        {
            SetCutSequenceActionOwnership(true);
            SendCUICommand(m_geom, "DisableCUI", REH2_SOURCE_FILE, 1009);
            ZPlayer* player = ReadSceneGeom<ZPlayer>("HitmanGround");
            if (player)
            {
                player->DisableControls();
                m_savedLeftItem = g_pSysInterface->m_engine->GeomPtrToRef(player->GetLHandItem());
                m_savedRightItem = g_pSysInterface->m_engine->GeomPtrToRef(player->GetRHandItem());
            }
            AdjustHitmanDisabled(1);
        }
    }
    else
    {
        if (m_forceCamera)
        {
            if (!m_camera)
            {
                g_pSysInterface->m_currentRender->SetInCutSequence(true);
                ZRender* render = g_pSysInterface->m_currentRender;
                render->m_cutSequenceLights = m_cutSequenceLights;
            }
            LINKSORTREFTAB* cameras = g_pSysInterface->m_currentRender->GetCameraList();
            if (cameras)
            {
                RefRun it;
                cameras->RunInitNxtRef(&it);
                for (unsigned int id = cameras->RunNxtRef(&it); it._RunPtr;
                     id = cameras->RunNxtRef(&it))
                {
                    ZCAMERA* other = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(id));
                    if (other)
                    {
                        bool intro = stristr(g_pSysInterface->m_engine->GetSceneName(), "Eidos_IntroController") != 0;
                        bool windows = !stricmp(objectName(other), "ZWindowsCamera");
                        if (!intro || !windows)
                            other->DeactivateCam();
                    }
                }
            }
        }
        ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        g_pSysInterface->m_engine->m_pRoot->SetFogColor(camera->m_backColor);
        if (camera->m_classInfo->Type() & GeomType::Camera)
        {
            AddRenderCamera(g_pSysInterface->m_currentRender, camera);
            g_pSysInterface->m_currentRender->InitCamera(camera);
            if (g_pSysInterface->m_sound)
                g_pSysInterface->m_sound->SetListener(g_pSysInterface->m_engine->GeomPtrToRef(camera));
        }
    }
    m_camera = ref;
}

ZLIST* CCutSequenceList::GetSequence(int index)
{
    int i = 0;
    REFTAB* refs = m_geom->m_refs;
    if (refs)
    {
        RefRun it;
        refs->RunInitNxtRef(&it);
        unsigned int ref = m_geom->m_refs->RunNxtRef(&it);
        while (it._RunPtr)
        {
            if (i++ == index)
                return static_cast<ZLIST*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            ref = m_geom->m_refs->RunNxtRef(&it);
        }
    }
    return 0;
}

SSequenceData* CCutSequenceList::GetSequenceData(ZLIST* sequence)
{
    SSequenceData* data = 0;
    m_geom->SendCommand(sequence, m_requestData, &data);
    return data;
}

SSequenceInfo* CCutSequenceList::GetSequenceInfo(ZLIST* sequence, char* name)
{
    CCutSequenceInfo::Request request;
    request.name = name;
    request.info = 0;
    m_geom->SendCommand(sequence, m_requestInfo, &request);
    return request.info;
}

// SLUS 0x277030. Only the PS2 activation path calls this method.
inline void CCutSequenceList::CorrectLight(ZBaseGeom* geom)
{
    if (!geom)
        return;

    if (geom->GetType() & GeomType::Light)
    {
        if (!g_pSysInterface->m_renderer->m_frame->IsPrimUnique(geom->Prim()))
            geom->SetPrim(g_pSysInterface->m_renderer->m_frame->CopyPrim(geom->Prim(), 0));
        g_pSysInterface->m_renderer->m_frame->ModifyLightColor(geom->Prim(), m_lightColorScale);
    }
    if (geom->IsDerivedFrom(ZGROUP::TypeID))
    {
        ZGROUP* group = static_cast<ZGROUP*>(geom->m_pExtraGeom);
        for (ZBaseGeom* child = group->m_first; child; child = child->Next)
            CorrectLight(child);
    }
}

void CCutSequenceList::ActivateSequenceObjects(ZLIST* sequence)
{
    REFTAB* refs = sequence->m_refs;
    if (!refs)
        return;

    RefRun it;
    refs->RunInitNxtRef(&it);
    for (unsigned int id = refs->RunNxtRef(&it); it._RunPtr;
         id = refs->RunNxtRef(&it))
    {
        ZBaseGeom* source = g_pSysInterface->m_engine->GeomRefToBasePtr(id);
        if (!source || strstr(source->Name(), "Position"))
            continue;
        SSequenceInfo* info = GetSequenceInfo(sequence, (char*)source->Name());
        unsigned int ref = GetObjectRef(source->Name(), refs, info);
        if (!ref)
            continue;
        ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
        if (info)
        {
            ZGEOM* owner = geom->m_pExtraGeom;
            ZIKLNKOBJ* link = GetIKLnkObj(owner);
            if (info->hasPosition)
                SetObjectTM(ref, info->positionRef);
            if (info->itemTemplateRef)
            {
                if (link && link->IsDerivedFrom(ZLNKWHANDS::TypeID))
                {
                    ZItemTemplate* item = static_cast<ZItemTemplate*>(
                        g_pSysInterface->m_engine->GeomRefToPtr(info->itemTemplateRef));
                    ZGROUP* parent = static_cast<ZGROUP*>(geom->Parent()->m_pExtraGeom);
                    ZItem* created = item->CreateItem(parent);
                    static_cast<ZLNKWHANDS*>(link)->ForceRHandItem(created, false);
                }
                else
                {
                    // Both diagnostic name temporaries survive to the end of one expression.
                    (char*)m_geom->CalcTotalName(true), link ? (char*)link->CalcTotalName(true) : 0;
                }
            }
            if (info->hasAnimation && link)
            {
                if (info->hasRange)
                    link->ActivateAnimSegment(info->animation, ZBoneAnim::StartNow | ZBoneAnim::UseHeaderLoop,
                        info->start, info->end);
                else
                    link->ActivateAnim(info->animation, ZBoneAnim::StartNow | ZBoneAnim::UseHeaderLoop);
                link->UpdateGeometry(true);
            }
            if (info->hasRange)
            {
                geom->SendCommand(m_frameStart, (void*)(int)info->start, 0);
                geom->SendCommand(m_frameEnd, (void*)(int)info->end, 0);
                geom->SendCommand(m_activate, 0, 0);
            }
        }
        if (geom->IsDerivedFrom(ZGROUP::TypeID) && stristr(geom->Name(), "CameraContainer"))
        {
            ZGROUP* group = static_cast<ZGROUP*>(geom->m_pExtraGeom);
            for (ZBaseGeom* child = group->m_first; child; child = child->Next)
            {
                if (child->IsDerivedFrom(ZCAMERA::TypeID))
                {
                    geom = child;
                    ref = g_pSysInterface->m_engine->GeomPtrToRef(child);
                    break;
                }
            }
        }
        if (geom->IsDerivedFrom(ZCAMERA::TypeID))
            SetCamera(ref);
    }
}

void CCutSequenceList::DeactivateSequenceObjects(ZLIST* sequence, bool restore)
{
    REFTAB* refs = sequence->m_refs;
    if (!refs)
        return;
    RefRun it;
    refs->RunInitNxtRef(&it);
    for (unsigned int ref = refs->RunNxtRef(&it); it._RunPtr;
         ref = refs->RunNxtRef(&it))
    {
        CutObjectEntry* entry = CutObjectEntry::FromWords(m_pushed.Find(ref));
        if (entry && !--entry->data.uses)
        {
            if (restore)
                PopObject(&entry->object);
            m_pushed.Remove(entry->object);
        }
        else
        {
            entry = CutObjectEntry::FromWords(FindDuplicateObject(ref));
            if (entry && !--entry->data.uses)
            {
                ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(entry->object);
                if (geom)
                    RemoveDuplicatedObject(geom, restore);
                m_duplicates.Remove(entry->object);
            }
        }
    }
}

void CCutSequenceList::DeactivateCamera()
{
    if (!m_camera)
        return;

    if (!m_cleanupPending)
        SetCutSequenceActionOwnership(false);
    if (g_pSysInterface->m_sound)
        g_pSysInterface->m_sound->SetListener(0);
    unsigned int mainCamera = ReadSceneCom("MainCamera");
    if (m_forceCamera && mainCamera)
    {
        ZRender* stateBefore = g_pSysInterface->m_currentRender;
        if (stateBefore->m_cutSequenceCount)
        {
            g_pSysInterface->m_currentRender->SetInCutSequence(false);
            ZRender* render = g_pSysInterface->m_currentRender;
            render->m_cutSequenceLights = false;
        }
        unsigned int briefer = ReadSceneCom("rIngameBriefer");
        m_geom->SendCommand(briefer, m_enableInfoDisplay, (void*)1);
        m_geom->SendCommand(mainCamera, m_removeForceCamera, (void*)m_camera);
        SendCUICommand(m_geom, "EnableCUI", REH2_SOURCE_FILE, 1315);
        ZPlayer* player = ReadSceneGeom<ZPlayer>("HitmanGround");
        if (player)
        {
            player->EnableControls();
            ZGEOM* first = g_pSysInterface->m_engine->GeomRefToPtr(m_savedLeftItem);
            if (first)
                first->Hide(false);
            ZGEOM* second = g_pSysInterface->m_engine->GeomRefToPtr(m_savedRightItem);
            if (second)
                second->Hide(false);
        }
        AdjustHitmanDisabled(-1);
    }
    else
    {
        ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(m_camera));
        if (camera && (camera->m_classInfo->Type() & GeomType::Camera))
            g_pSysInterface->m_currentRender->RemoveCamera(camera);
        if (m_forceCamera)
        {
            g_pSysInterface->m_currentRender->SetInCutSequence(false);
            ZRender* render = g_pSysInterface->m_currentRender;
            render->m_cutSequenceLights = false;
            LINKSORTREFTAB* cameras = g_pSysInterface->m_currentRender->GetCameraList();
            if (cameras)
            {
                RefRun it;
                cameras->RunInitNxtRef(&it);
                for (unsigned int ref = cameras->RunNxtRef(&it); it._RunPtr;
                     ref = cameras->RunNxtRef(&it))
                {
                    ZCAMERA* active = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
                    if (active)
                        active->ActivateCam();
                }
            }
        }
    }

    CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
    int count = scene->GetDataLen("rRunningCutScenes") / sizeof(int);
    if (count)
    {
        int* running = static_cast<int*>(_alloca(count * sizeof(int)));
        scene->GetVal("rRunningCutScenes", running);
        int kept = 0;
        unsigned int owner = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
        for (int i = 0; i < count; ++i)
            if (running[i] != owner)
                running[kept++] = running[i];
        if (kept)
            scene->SetVal("rRunningCutScenes", running, kept);
        else
            scene->RemoveVal("rRunningCutScenes", 0);
    }

    LINKREFTAB* queue = CutSequenceRequest::Queue();
    if (queue->Count())
    {
        REF ref, caller;
        unsigned short message;
        CutSequenceRequest::Pop(queue, ref, caller, message);
        ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
        if (geom)
        {
            (char*)geom->CalcTotalName(false);
            geom->SendCommand(message, (void*)caller, 0);
        }
    }
    m_camera = 0;
}

void CCutSequenceList::PopObject(unsigned int* words)
{
    CutObjectEntry* entry = CutObjectEntry::FromWords(words);
    ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(entry->object);
    if (!geom)
        return;

    ZGEOM* owner = geom->m_pExtraGeom;
    ZIKLNKOBJ* link = GetIKLnkObj(owner);
    if (link)
    {
        if (link->IsDerivedFrom(ZPlayer::TypeID) && m_playerCollisionDisabled)
        {
            m_playerCollisionDisabled = false;
            static_cast<ZPlayer*>(link)->EnableCollision();
        }
        if (entry->data.keepTransform)
        {
            float matrix[9], pos[3];
            link->GetRootTM(matrix, pos);
            link->PopState();
            link->SetCutSequence(false);
            link->MoveToMatPos(matrix, pos);
        }
        else
            link->PopState();
        if (link->IsDerivedFrom(ZLNKWHANDS::TypeID))
        {
            ZLNKWHANDS* hands = static_cast<ZLNKWHANDS*>(link);
            if (hands->GetRHandItem())
                hands->GetRHandItem()->Hide(false);
            if (hands->GetLHandItem())
                hands->GetLHandItem()->Hide(false);
        }
        link->SendCommand(m_endMsg, (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_geom), 0);
    }
    else
    {
        if (geom->IsDerivedFrom(ZCAMERA::TypeID) &&
            m_camera == g_pSysInterface->m_engine->GeomPtrToRef(geom))
            DeactivateCamera();
        geom->m_pExtraGeom->PopState();
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
        geom->SendCommand(m_endMsg, (void*)ref, 0);
    }
    if (entry->data.deactivate)
        geom->MakeInactive();
}

static inline CutObjectEntry* CutSequenceDuplicate(REFTAB* entries, unsigned int ref)
{
    if (entries)
    {
        RefRun it;
        entries->RunInitNxtRef(&it);
        while (CutObjectEntry* entry = CutObjectEntry::FromWords(entries->RunNxtRefPtr(&it)))
            if (entry->object == ref)
                return entry;
    }
    return 0;
}

void CCutSequenceList::RemoveDuplicatedObject(ZBaseGeom* geom, bool remove)
{
    if (geom->m_pExtraGeom && geom->m_pExtraGeom->m_classInfo->Type() == ZENVIRONMENT::TypeID)
    {
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(geom);
        CutObjectEntry* entry = CutSequenceDuplicate(&m_duplicates, ref);
        if (entry && !entry->data.wasActive)
        {
            ZBaseGeom* original = g_pSysInterface->m_engine->GeomRefToBasePtr(entry->data.source);
            if (original)
                original->MakeInactive();
        }
    }
    if (!remove)
        return;
    if (geom->IsDerivedFrom(ZGATE::TypeID))
    {
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(geom);
        CutObjectEntry* entry = CutSequenceDuplicate(&m_duplicates, ref);
        if (entry)
        {
            ZGATE* gate = static_cast<ZGATE*>(geom->m_pExtraGeom);
            if (entry->data.wasOpen)
                gate->Open();
            else
                gate->Close();
        }
        return;
    }

    if (m_objects && m_objects->m_refs)
    {
        RefRun it;
        m_objects->m_refs->RunInitNxtRef(&it);
        for (unsigned int id = m_objects->m_refs->RunNxtRef(&it); it._RunPtr;
             id = m_objects->m_refs->RunNxtRef(&it))
        {
            ZBaseGeom* original = g_pSysInterface->m_engine->GeomRefToBasePtr(id);
            if (original && !stricmp(geom->Name(), original->Name()))
            {
                original->Hide(false);
                ZGEOM* first = original->m_pExtraGeom;
                ZIKLNKOBJ* dst = GetIKLnkObj(first);
                ZGEOM* second = geom->m_pExtraGeom;
                ZIKLNKOBJ* src = GetIKLnkObj(second);
                if (dst && src)
                {
                    float matrix[9], pos[3];
                    src->Parent()->GetRootTM(matrix, pos);
                    dst->MoveToMatPos(matrix, pos);
                    dst->CopyPoseFrom(src);
                    dst->Hide(false);
                }
            }
        }
    }
    if (geom->IsDerivedFrom(ZCAMERA::TypeID) &&
        g_pSysInterface->m_engine->GeomPtrToRef(geom) == m_camera)
        DeactivateCamera();
    remove = true;
    geom->SendCommand(m_deleteObject, &remove, 0);
    if (remove)
        delete geom;
}

void CCutSequenceList::CleanUp()
{
    m_startRequested = false;
    DeactivateCamera();
    RefRun it;
    REFTAB* pushed = &m_pushed;
    if (pushed)
    {
        pushed->RunInitNxtRef(&it);
        while (unsigned int* entry = pushed->RunNxtRefPtr(&it))
            PopObject(entry);
        pushed->Clear();
    }
    REFTAB* duplicates = &m_duplicates;
    if (duplicates)
    {
        RefRun it;
        duplicates->RunInitNxtRef(&it);
        for (unsigned int ref = duplicates->RunNxtRef(&it); it._RunPtr;
             ref = duplicates->RunNxtRef(&it))
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
            if (geom)
                RemoveDuplicatedObject(geom, true);
        }
    }
    m_duplicates.Clear();
    m_pushed.Clear();
    for (int i = 0; i < (int)m_sequenceCount; ++i)
    {
        m_activated[i] = 0;
        m_deactivated[i] = 0;
    }
    m_running = false;
    if (m_requester)
    {
        m_geom->SendCommand(m_requester, m_endMsg,
            (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
        m_requester = 0;
    }
    if (m_useDestGroup && m_ownsDestGroup)
    {
        ZGROUP* dest = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(m_destGroup));
        if (!dest->m_count)
        {
            delete dest;
            m_destGroup = 0;
            m_ownsDestGroup = false;
        }
    }
    m_geom->SendCommand(m_geom, m_endMsg, 0);
}

static inline float CutSequenceFramesSince(const TIMETYPE& start)
{
    TIMETYPE elapsed = g_pSysInterface->m_frameTime - start;
    return MultiplyTime(elapsed, TIMETYPE::FromSeconds(25.0f)).secs / 1024.0f;
}

namespace CutSequenceDrop
{
    enum { WaitForRelease, WaitForPress, WaitForCancelRelease };
}

void CCutSequenceList::FrameUpdate()
{
    if (!m_running)
        return;

    float frame = CutSequenceFramesSince(m_start);
    for (int i = 0; i < (int)m_sequenceCount; ++i)
    {
        ZLIST* sequence = GetSequence(i);
        if (!sequence)
            continue;
        SSequenceData* data = GetSequenceData(sequence);
        if (data && !m_activated[i] && data->start < frame)
        {
            ActivateSequenceObjects(sequence);
            m_activated[i] = 1;
        }
    }

    for (i = 0; i < (int)m_sequenceCount; ++i)
    {
        ZLIST* sequence = GetSequence(i);
        if (!sequence)
            continue;
        SSequenceData* data = GetSequenceData(sequence);
        if (data && !m_deactivated[i] && data->end < frame)
        {
            DeactivateSequenceObjects(sequence, data->restore);
            m_deactivated[i] = 1;
        }
    }

    while (m_nextEventFrame < frame)
    {
        if (m_currentEvent)
        {
            CCutSequenceEvent* event = reinterpret_cast<CCutSequenceEvent*>(*m_currentEvent);
            event->Run(&m_duplicates, &m_pushed);
            m_nextEventFrame = (int)(m_endFrame + 1000000.0f);
            m_currentEvent = m_events.GetNextRefPtr(m_currentEvent);
            if (m_currentEvent)
            {
                event = reinterpret_cast<CCutSequenceEvent*>(*m_currentEvent);
                if (event)
                    m_nextEventFrame = event->GetFrameNr();
            }
        }
        else
        {
            RefRun it;
            m_events.RunInitNxtRef(&it);
            m_currentEvent = m_events.RunNxtRefPtr(&it);
            m_nextEventFrame = (int)(m_endFrame + 100000.0f);
            if (m_currentEvent)
            {
                CCutSequenceEvent* event = reinterpret_cast<CCutSequenceEvent*>(*m_currentEvent);
                if (event)
                    m_nextEventFrame = event->GetFrameNr();
                else
                    m_nextEventFrame = (int)(m_endFrame + 1000.0f);
            }
        }
    }

    if (m_cleanupPending)
        CleanUp();
    bool finished = false;
    if (frame + 1.0f >= m_endFrame)
        finished = true;
    if (!m_preventDrop)
    {
        bool drop = g_pSysInterface->m_actions->CheckAction("DropCutSequence", 0) ||
                    g_pSysInterface->m_actions->CheckAction("DropCutSequence2", 0) ||
                    g_pSysInterface->m_actions->CheckAction("DropCutSequence3", 0) ||
                    g_pSysInterface->m_actions->CheckAction("DDropCutSequence", 0);
        switch (m_dropState)
        {
        case CutSequenceDrop::WaitForRelease:
            if (!drop)
                m_dropState = CutSequenceDrop::WaitForPress;
            break;
        case CutSequenceDrop::WaitForPress:
            if (drop)
                m_dropState = CutSequenceDrop::WaitForCancelRelease;
            break;
        case CutSequenceDrop::WaitForCancelRelease:
            if (!drop)
            {
                m_geom->SendCommand(m_requester, REH2_REGISTER_MESSAGE("CutSequence_Cancel", 1828),
                    (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
                finished = true;
            }
            break;
        }
    }
    if (finished)
    {
        SetCutSequenceActionOwnership(false);
        m_geom->SendCommand(m_requester, m_lastFrame,
            (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
        m_geom->SendCommand(m_lastFrame,
            (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_geom), 0);
        m_cleanupPending = true;
    }
}

int CCutSequenceList::Command(unsigned short command, void* data)
{
    if (command == m_startMsg)
    {
        {
            CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
            int value = 0;
            scene->GetVal("LevelControl", &value);
            unsigned int level = value;
            m_geom->SendCommand(level, REH2_REGISTER_MESSAGE("ToggleMap", 1869), (void*)-1);
        }
        ZGEOM* player = ReadSceneGeom<ZGEOM>("HitmanGround");
        if (player && player->IsDerivedFrom(ZPlayer::TypeID))
            static_cast<ZPlayer*>(player)->DragBody(0);

        m_requester = (unsigned int)data;
        if (m_running)
            return 0;
        m_startRequested = true;
        CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
        if (global)
            global->SetVal("strCutsequenceAutostarted", "1");
        unsigned int disabled = ReadSceneCom("HitmanDisabled");
        if (disabled || (m_forceCamera && g_pSysInterface->m_currentRender->m_cutSequenceCount))
        {
            unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
            if (!m_pQueue->Find(ref))
            {
                (char*)m_geom->CalcTotalName(false);
                CutSequenceRequest* entry = CutSequenceRequest::FromWords(m_pQueue->Add(ref));
                entry->caller = m_requester;
                entry->message = m_startMsg;
            }
            else
                (char*)m_geom->CalcTotalName(false);
        }
        else
        {
            m_start = TIMETYPE(g_pSysInterface->m_frameTime);
            m_currentEvent = 0;
            m_nextEventFrame = 0;
            m_running = true;
            m_cleanupPending = false;
            m_dropState = CutSequenceDrop::WaitForRelease;
            if (m_forceCamera)
                (char*)m_geom->CalcTotalName(true);
            if (m_useDestGroup || m_destPos)
            {
                ZGEOM* dest = g_pSysInterface->m_engine->GeomRefToPtr(m_destGroup);
                if (!dest)
                {
                    dest = g_pSysInterface->m_engine->m_pRoot->FindGeom("CutSeqDestGroup", 0);
                    if (!dest)
                    {
                        dest = g_pSysInterface->m_engine->m_pRoot->CreateGeom("CutSeqDestGroup", "ZGROUP", false, true);
                        if (m_destPos)
                        {
                            m_useDestGroup = true;
                            float matrix[9], pos[3];
                            ZBaseGeom* source = g_pSysInterface->m_engine->GeomRefToBasePtr(m_destPos);
                            source->GetRootTM(matrix, pos);
                            dest->SetRootTM(matrix, pos);
                        }
                        dest->m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, 0);
                        m_ownsDestGroup = true;
                    }
                }
                m_destGroup = g_pSysInterface->m_engine->GeomPtrToRef(dest);
            }
            CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
            unsigned int count = scene->GetDataLen("rRunningCutScenes") / sizeof(int);
            int* running = static_cast<int*>(_alloca((count + 1) * sizeof(int)));
            if (count)
                scene->GetVal("rRunningCutScenes", running);
            running[count] = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
            scene->SetVal("rRunningCutScenes", running, count + 1);
        }
    }
    else if (command == m_setDestPos)
        m_destPos = (unsigned int)data;
    else if (command == m_pause || command == m_unpause)
        return 0;
    else if (command == m_endMsg && m_running)
        CleanUp();
    return 0;
}

bool CCutSequenceList::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    *game << m_destGroup;
    *game << m_savedLeftItem;
    *game << m_savedRightItem;
    *game << m_destPos;
    *game << m_camera;
    *game << m_requester;
    *game << m_activeCameraList;
    *game << m_playerCollisionDisabled;
    *game << m_running;
    *game << m_cleanupPending;
    *game << m_ownsDestGroup;
    *game << m_forceCamera;
    *game << m_preventDrop;
    *game << m_useDestGroup;
    *game << m_autoStart;
    *game << m_start;
    *game << m_endFrame;
    *game << m_unknown_010c;

    *game << m_sequenceCount;
    game->Add(m_activated, m_sequenceCount);
    game->Add(m_deactivated, m_sequenceCount);
    unsigned int index = 0;
    REFTAB* events = &m_events;
    if (events)
    {
        RefRun it;
        events->RunInitNxtRef(&it);
        while (REF* entry = events->RunNxtRefPtr(&it))
        {
            if (entry == m_currentEvent)
                break;
            ++index;
        }
    }
    *game << index;
    *game << m_nextEventFrame;
    *game << m_duplicates;
    *game << m_pushed;
    *game << *m_pQueue;
    return true;
}

bool CCutSequenceList::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    LoadInit(*GetInput());
    *game >> m_destGroup;
    *game >> m_savedLeftItem;
    *game >> m_savedRightItem;
    *game >> m_destPos;
    *game >> m_camera;
    *game >> m_requester;
    *game >> m_activeCameraList;
    *game >> m_playerCollisionDisabled;
    *game >> m_running;
    *game >> m_cleanupPending;
    *game >> m_ownsDestGroup;
    *game >> m_forceCamera;
    *game >> m_preventDrop;
    *game >> m_useDestGroup;
    *game >> m_autoStart;
    *game >> m_start;
    *game >> m_endFrame;
    *game >> m_unknown_010c;

    unsigned int size;
    void* data;
    *game >> size;
    game->GetPtrAndSkip(&data, size);
    m_activated = new char[size];
    memcpy(m_activated, data, size);
    game->GetPtrAndSkip(&data, size);
    m_deactivated = new char[size];
    memcpy(m_deactivated, data, size);
    *game >> m_savedEventIndex;
    *game >> m_nextEventFrame;
    *game >> m_duplicates;
    *game >> m_pushed;
    m_pQueue->Clear();
    *game >> *m_pQueue;
    return true;
}

void CCutSequenceList::Load2()
{
    LoadInit2();
    m_currentEvent = m_events.GetRefPtrNr(m_savedEventIndex);
    m_savedEventIndex = -1;
}

__declspec(dllexport) ZROUTCLASSINFO ZLIST_CutSequenceInfo_ClassInfo(
    "ZLIST_CutSequenceInfo", sizeof(CCutSequenceInfo), 0, "CutSequenceInfo", "ZLIST",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequenceInfo>::AllocOne);

void CCutSequenceInfo::Init(ZLIST*, DBREAD& input)
{
    LoadInit(input);
    if (!*m_info.name)
    {
        (char*)m_geom->CalcTotalName(true);
        delete m_geom;
    }
}

bool CCutSequenceInfo::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    LoadInit(*GetInput());
    return true;
}

void CCutSequenceInfo::LoadInit(DBREAD& input)
{
    m_info.name = static_cast<char*>(input);
    m_info.positionRef = static_cast<unsigned int>(input);
    m_info.animation = static_cast<char*>(input);
    m_info.start = static_cast<float>(input);
    m_info.end = static_cast<float>(input);
    m_info.itemTemplateRef = static_cast<unsigned int>(input);
    m_info.instantDeath = static_cast<int>(input) != 0;
    m_info.keepTransform = static_cast<int>(input) != 0;
    m_info.hideHandItems = static_cast<int>(input) != 0;
    if (!g_pSysInterface->m_engine->GeomRefToPtr(m_info.positionRef))
        m_info.hasPosition = false;
    else
        m_info.hasPosition = true;
    if (!*m_info.animation)
        m_info.hasAnimation = false;
    else
        m_info.hasAnimation = true;
    if (m_info.end - m_info.start != 0.0f)
        m_info.hasRange = true;
    else
        m_info.hasRange = false;
    m_requestInfo = REH2_REGISTER_MESSAGE("CutSequenceRequestInfo", 2179);
}

int CCutSequenceInfo::Command(unsigned short command, void* data)
{
    if (command == m_requestInfo)
    {
        Request* request = static_cast<Request*>(data);
        if (!stricmp(request->name, m_info.name))
            request->info = &m_info;
    }
    return 0;
}

#pragma pack(push, 1)
class CCutSequenceObject : public CBaseEvent<ZLIST>
{
public:
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    virtual void Init(ZLIST*, DBREAD&);
    virtual void LoadInit(DBREAD&);

    unsigned int m_object;
    unsigned int m_root;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_CutSequenceObject_ClassInfo(
    "ZLIST_CutSequenceObject", sizeof(CCutSequenceObject), 0, "CutSequenceObject", "ZLIST",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequenceObject>::AllocOne);

void CCutSequenceObject::Init(ZLIST*, DBREAD& input)
{
    LoadInit(input);
}

bool CCutSequenceObject::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    LoadInit(*GetInput());
    return true;
}

void CCutSequenceObject::LoadInit(DBREAD& input)
{
    m_object = static_cast<unsigned int>(input);
    m_root = static_cast<unsigned int>(input);
}

int CCutSequenceObject::Command(unsigned short command, void* data)
{
    if (command == REH2_REGISTER_MESSAGE("CutSequence_RootGeom", 2234))
    {
        unsigned int* ref = static_cast<unsigned int*>(data);
        if (*ref == m_object)
            *ref = m_root;
    }
    return 0;
}

void CCutSequenceEvent::Load2()
{
    Init2();
}

void CCutSequenceEvent::Init2()
{
    CCutSequenceList* list = static_cast<CCutSequenceList*>(m_geom->FindEvent("CutSequenceList"));
    if (!list)
    {
        (char*)m_geom->CalcTotalName(true);
        Remove();
        return;
    }
    if (m_frame >= 0)
        list->AddEvent(this);
    CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
    int ref = 0;
    scene->GetVal("rCutSequenceObjects", &ref);
    m_objects = static_cast<ZLIST*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
}

void CCutSequenceEvent::Init(ZLIST*, DBREAD& input)
{
    LoadInit(input);
}

void CCutSequenceEvent::LoadInit(DBREAD& input)
{
    m_frame = input;
}

static inline ZBaseGeom* CutSequenceRoot(ZBaseGeom* root)
{
    if (root && root->IsDerivedFrom(ZGROUP::TypeID))
    {
        ZGROUP* group = static_cast<ZGROUP*>(root->m_pExtraGeom);
        for (ZBaseGeom* child = group->m_last; ForNotGroupsCheck(child); child = child->GetPrev())
            if (child->IsDerivedFrom(ZIKLNKOBJ::TypeID))
                return child;
    }
    return root;
}

bool CCutSequenceEvent::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    LoadInit(*GetInput());
    *game >> m_frame;
    return true;
}

bool CCutSequenceEvent::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    *game << m_frame;
    return true;
}

ZBaseGeom* CCutSequenceEvent::GetRootObject(REFTAB* mapping, unsigned int ref)
{
    ZBaseGeom* root = 0;
    if (mapping)
    {
        RefRun it;
        mapping->RunInitNxtRef(&it);
        CutObjectEntry* entry = CutObjectEntry::FromWords(mapping->RunNxtRefPtr(&it));
        while (entry)
        {
            if (ref == entry->data.source)
            {
                root = g_pSysInterface->m_engine->GeomRefToBasePtr(entry->object);
                if (root)
                    break;
            }
            entry = CutObjectEntry::FromWords(mapping->RunNxtRefPtr(&it));
        }
    }

    ZBaseGeom* original = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
    if (!root && original)
    {
        ZBaseGeom* parent = original->Parent();
        if (mapping)
        {
            RefRun it;
            mapping->RunInitNxtRef(&it);
            CutObjectEntry* entry = CutObjectEntry::FromWords(mapping->RunNxtRefPtr(&it));
            while (entry)
            {
                if (g_pSysInterface->m_engine->GeomPtrToRef(parent) == entry->data.source)
                {
                    ZGEOM* group = g_pSysInterface->m_engine->GeomRefToPtr(entry->object);
                    root = static_cast<ZGROUP*>(group)->m_first;
                    if (root)
                        break;
                }
                entry = CutObjectEntry::FromWords(mapping->RunNxtRefPtr(&it));
            }
        }
    }
    if (!root)
        root = original;
    if (m_objects && root && !root->Active() && m_objects->m_refs)
    {
        RefRun it;
        m_objects->m_refs->RunInitNxtRef(&it);
        for (unsigned int id = m_objects->m_refs->RunNxtRef(&it); it._RunPtr;
             id = m_objects->m_refs->RunNxtRef(&it))
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(id);
            if ((geom && !stricmp(objectName(root->m_pExtraGeom), objectName(geom->m_pExtraGeom))) ||
                (root->IsDerivedFrom(ZLNKOBJ::TypeID) &&
                 !stricmp(objectName(root->ParentGroup()), objectName(geom->m_pExtraGeom))))
            {
                root = geom;
                break;
            }
        }
    }
    return CutSequenceRoot(root);
}

ZBaseGeom* CCutSequenceEvent::GetRootObject(REFTAB* first, REFTAB* second, const char* name)
{
    ZBaseGeom* root = 0;
    if (first)
    {
        RefRun it;
        first->RunInitNxtRef(&it);
        for (unsigned int ref = first->RunNxtRef(&it); it._RunPtr; ref = first->RunNxtRef(&it))
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
            if (geom && !stricmp(name, objectName(geom->m_pExtraGeom)))
                root = geom;
        }
    }
    if (!root && second)
    {
        RefRun it;
        second->RunInitNxtRef(&it);
        for (unsigned int ref = second->RunNxtRef(&it); it._RunPtr; ref = second->RunNxtRef(&it))
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
            if (geom && !stricmp(name, objectName(geom->m_pExtraGeom)) && geom->Active())
                root = geom;
        }
    }
    if (!root && m_objects && m_objects->m_refs)
    {
        RefRun it;
        m_objects->m_refs->RunInitNxtRef(&it);
        for (unsigned int ref = m_objects->m_refs->RunNxtRef(&it); it._RunPtr; ref = m_objects->m_refs->RunNxtRef(&it))
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
            if (geom && !stricmp(name, objectName(geom->m_pExtraGeom)) && geom->Active())
                root = geom;
        }
    }

    return CutSequenceRoot(root);
}

#pragma pack(push, 1)
class CCutSequenceSound : public CCutSequenceEvent
{
public:
    virtual void Init(ZLIST*, DBREAD&);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void LoadInit(DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual void Run(REFTAB*, REFTAB*);

    unsigned int m_wave;
    unsigned int m_fallback;
    unsigned int m_ref;
    MYSTR m_name;
    unsigned short m_end;
    SREF m_sound;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_CutSequenceSound_ClassInfo(
    "ZLIST_CutSequenceSound", sizeof(CCutSequenceSound), 0, "CutSequenceSound", "ZLIST",
    1, EventType::Init | EventType::Init2 | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequenceSound>::AllocOne);

void CCutSequenceSound::Init(ZLIST* list, DBREAD& input)
{
    CCutSequenceEvent::Init(list, input);
}

bool CCutSequenceSound::Save(ZSaveGame* game)
{
    if (!CCutSequenceEvent::Save(game))
        return false;
    *game << m_sound;
    return true;
}

bool CCutSequenceSound::Load(ZLoadGame* game)
{
    if (!CCutSequenceEvent::Load(game))
        return false;
    *game >> m_sound;
    return true;
}

void CCutSequenceSound::LoadInit(DBREAD& input)
{
    CCutSequenceEvent::LoadInit(input);
    m_wave = input;
    m_fallback = input;
    m_ref = input;
    m_end = REH2_REGISTER_MESSAGE("CutSequence_End", 2447);
    m_sound = 0;
    char* name = input;
    if (name)
    {
        MYSTR value(name);
        m_name = value;
    }
}

int CCutSequenceSound::Command(unsigned short command, void*)
{
    if (command == m_end)
        DeleteSoundObject(m_sound);
    return 0;
}

void CCutSequenceSound::Run(REFTAB* first, REFTAB* second)
{
    ZBaseGeom* root = 0;
    if (m_ref)
    {
        root = GetRootObject(first, m_ref);
        if (!root)
            root = g_pSysInterface->m_engine->GeomRefToBasePtr(m_ref);
    }
    else if (m_name.Length())
        root = GetRootObject(first, second, m_name);

    if (root)
    {
        DeleteSoundObject(m_sound);
        if (m_wave)
            m_sound = root->ParentGroup()->AddSound3d(root->Mat(), root->Pos(), m_wave, 0, 0, 0);
        else if (m_fallback)
            m_sound = root->ParentGroup()->AddSound3d(root->Mat(), root->Pos(), m_fallback, 0, 0, 0);
        return;
    }
    ZBaseGeom* original = g_pSysInterface->m_engine->GeomRefToBasePtr(m_ref);
    if (original)
        original->Name();
    else if (m_name.Length())
        (char*)m_name;
}

#pragma pack(push, 1)
class CCutSequenceSoundInRoot : public CCutSequenceEvent
{
public:
    virtual void Init(ZLIST*, DBREAD&);
    virtual void LoadInit(DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual void Run(REFTAB*, REFTAB*);

    bool m_value;
    unsigned short m_end;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_CutSequenceSoundInRoot_ClassInfo(
    "ZLIST_CutSequenceSoundInRoot", sizeof(CCutSequenceSoundInRoot), 0, "CutSequenceSoundInRoot", "ZLIST",
    1, EventType::Init | EventType::Init2 | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequenceSoundInRoot>::AllocOne);

void CCutSequenceSoundInRoot::Init(ZLIST* list, DBREAD& input)
{
    CCutSequenceEvent::Init(list, input);
}

void CCutSequenceSoundInRoot::LoadInit(DBREAD& input)
{
    CCutSequenceEvent::LoadInit(input);
    m_value = (int)input != 0;
    m_end = REH2_REGISTER_MESSAGE("CutSequence_End", 2518);
    m_frame = 0;
}

static inline void SetSoundInRoot(bool active)
{
    if (g_pSysInterface->m_sound)
    {
        ZSoundGraph* graph = g_pSysInterface->m_sound->GetGraph();
        if (graph)
            graph->m_soundInRoot = active;
    }
}

int CCutSequenceSoundInRoot::Command(unsigned short command, void*)
{
    if (command == m_end)
        SetSoundInRoot(false);
    return 0;
}

void CCutSequenceSoundInRoot::Run(REFTAB*, REFTAB*)
{
    SetSoundInRoot(true);
}

#pragma pack(push, 1)
class CCutSequenceSoundStartStop : public CCutSequenceEvent
{
public:
    CCutSequenceSoundStartStop();
    virtual void Init(ZLIST*, DBREAD&);
    virtual void LoadInit(DBREAD&);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    virtual void Run(REFTAB*, REFTAB*);
    virtual void FrameUpdate();
    virtual void ShowText();
    virtual void RemoveText();
    void Finish();
    void StopSound();
    void Play2d(unsigned int wave);
    void PlayAtRoot(ZBaseGeom* root, bool inRoot, unsigned int wave);
    void PlayAtFoot(ZGEOM* geom, unsigned int wave);

    TIMETYPE m_start;
    float m_volume;
    float m_inStep;
    float m_outStep;
    float m_pitchStart;
    int m_endFrame;
    int m_fadeIn;
    int m_fadeOut;
    int m_pitchFrames;
    int m_pitchStep;
    int m_pitch;
    unsigned int m_mode;
    unsigned int m_group;
    bool m_active;
    unsigned int m_wave;
    unsigned int m_fallback;
    SREF m_sound;
    unsigned int m_ref;
    MYSTR m_name;
    unsigned short m_end;
    unsigned short m_write;
    unsigned short m_clear;
    ZGEOM* m_display;
    ZGEOM* m_camera;
    char m_key[256];
    bool m_visible;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_CutSequenceSoundStartStop_ClassInfo(
    "ZLIST_CutSequenceSoundStartStop", sizeof(CCutSequenceSoundStartStop), 0, "CutSequenceSoundStartStop", "ZLIST",
    1, EventType::Init | EventType::Init2 | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequenceSoundStartStop>::AllocOne);

CCutSequenceSoundStartStop::CCutSequenceSoundStartStop()
{
    m_start = TIMETYPE();
    m_volume = 0.0f;
    m_inStep = 0.0f;
    m_outStep = 0.0f;
    m_pitchStart = 0.0f;
    m_pitch = 0;
    m_mode = 1;
    m_group = SoundGroup::Effects;
    m_sound = 0;
    m_active = true;
    m_display = 0;
    m_camera = 0;
    m_write = REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", 2576);
    m_clear = REH2_REGISTER_MESSAGE("SubTitlesClear", 2577);
    memset(m_key, 0, sizeof(m_key));
    m_visible = false;
}

void CCutSequenceSoundStartStop::Init(ZLIST* list, DBREAD& input)
{
    CCutSequenceEvent::Init(list, input);
    Deactivate(EventType::FrameUpdate, false);
}

static __forceinline void ReadCutTime(DBREAD& input, int* parts)
{
    parts[0] = input;
    parts[1] = input;
    parts[2] = input;
    parts[3] = input;
}

static inline float CutTimeSeconds(const int* parts)
{
    return ((parts[0] * 60 + parts[1]) * 60 + parts[2]) + parts[3] * 0.04f;
}

static inline void ReadPitchRange(DBREAD& input, int* start, int* end, float& volume, int& pitch)
{
    ReadCutTime(input, start);
    ReadCutTime(input, end);
    volume = input;
    pitch = input;
}

void CCutSequenceSoundStartStop::LoadInit(DBREAD& input)
{
    int start[4], end[4], fadeIn[4], fadeOut[4];
    int pitchStart[4] = {0, 0, 0, 0};
    int pitchEnd[4] = {0, 0, 0, 0};
    float volume = 0.0f;
    ReadCutTime(input, start);
    ReadCutTime(input, end);
    ReadCutTime(input, fadeIn);
    ReadCutTime(input, fadeOut);
    if (input.GetType() == DataTag::Float)
        ReadPitchRange(input, pitchStart, pitchEnd, volume, m_pitch);
    else if (input.GetType() == DataTag::Long)
        ReadPitchRange(input, pitchStart, pitchEnd, volume, m_pitch);
    if (input.GetType() == DataTag::Long)
    {
        switch ((unsigned int)input)
        {
        case 0: m_mode = 1; break;
        case 1: m_mode = 4; break;
        }
    }
    m_wave = input;
    m_fallback = input;
    m_ref = input;
    char* name = input;
    if (name)
    {
        MYSTR value(name);
        m_name = value;
    }
    if (input.GetType() == DataTag::Long)
    {
        switch ((unsigned int)input)
        {
        case 0: m_group = SoundGroup::Effects; break;
        case 1: m_group = SoundGroup::Music; break;
        case 2: m_group = SoundGroup::Speech; break;
        }
    }
    if (input.GetType() == DataTag::Long)
        m_active = (unsigned int)input != 0;

    float startTime = CutTimeSeconds(start);
    float endTime = CutTimeSeconds(end);
    float fadeInTime = CutTimeSeconds(fadeIn);
    float fadeOutTime = CutTimeSeconds(fadeOut);
    float pitchStartTime = CutTimeSeconds(pitchStart);
    float pitchEndTime = CutTimeSeconds(pitchEnd);
    m_frame = (int)(startTime * 25.0f);
    if (endTime < startTime)
        m_endFrame = 0;
    else
        m_endFrame = (int)((endTime - startTime) * 25.0f);
    m_fadeIn = (int)(fadeInTime * 25.0f);
    m_fadeOut = (int)(fadeOutTime * 25.0f);
    if (pitchEndTime <= pitchStartTime)
        m_pitchFrames = 0;
    else
    {
        m_pitchStart = pitchStartTime - startTime;
        m_pitchFrames = (int)((pitchEndTime - pitchStartTime) * 25.0f);
        m_pitchStep = m_pitch / m_pitchFrames;
    }
    if (volume <= 0.0f)
        m_volume = VolumeFromGain(volume);
    m_end = REH2_REGISTER_MESSAGE("CutSequence_End", 2693);
    if (g_pSysInterface->m_sound)
    {
        unsigned int wave = m_fallback;
        if (!wave)
            wave = m_wave;
        if (wave)
        {
            const char* sound = g_pSysInterface->m_sound->GetName(wave);
            if (sound)
            {
                char key[256];
                GetSubtitleKey(sound, key);
                strcpy(m_key, key);
            }
        }
    }
}

bool CCutSequenceSoundStartStop::Load(ZLoadGame* game)
{
    if (!CCutSequenceEvent::Load(game))
        return false;
    *game >> m_start;
    *game >> m_inStep;
    *game >> m_outStep;
    *game >> m_fadeIn;
    *game >> m_fadeOut;
    *game >> m_sound;
    *game >> m_pitchStart;
    *game >> m_endFrame;
    *game >> m_pitchFrames;
    *game >> m_pitchStep;
    *game >> m_mode;
    return true;
}

bool CCutSequenceSoundStartStop::Save(ZSaveGame* game)
{
    if (!CCutSequenceEvent::Save(game))
        return false;
    *game << m_start;
    *game << m_inStep;
    *game << m_outStep;
    *game << m_fadeIn;
    *game << m_fadeOut;
    *game << m_sound;
    *game << m_pitchStart;
    *game << m_endFrame;
    *game << m_pitchFrames;
    *game << m_pitchStep;
    *game << m_mode;
    return true;
}

inline void CCutSequenceSoundStartStop::Finish()
{
    RemoveText();
    Deactivate(EventType::FrameUpdate, false);
}

inline void CCutSequenceSoundStartStop::StopSound()
{
    DeleteSoundObject(m_sound);
    m_sound = 0;
    Finish();
}

int CCutSequenceSoundStartStop::Command(unsigned short command, void*)
{
    if (command == m_end && m_active)
        StopSound();
    return 0;
}

inline void CCutSequenceSoundStartStop::PlayAtFoot(ZGEOM* geom, unsigned int wave)
{
    switch (m_mode)
    {
    case 1:
        m_sound = static_cast<ZIKLNKOBJ*>(geom)->PlaySoundAtFoot(wave);
        break;
    case 4:
        m_sound = g_pSysInterface->m_engine->m_pRoot->AddSound2d(wave);
        break;
    }
}

inline void CCutSequenceSoundStartStop::PlayAtRoot(ZBaseGeom* root, bool inRoot, unsigned int wave)
{
    switch (m_mode)
    {
    case 1:
        if (inRoot)
            m_sound = g_pSysInterface->m_engine->m_pRoot->AddSound3d(root->Mat(), root->Pos(), wave, 0, 0, 0);
        else
            m_sound = root->ParentGroup()->AddSound3d(root->Mat(), root->Pos(), wave, 0, 0, 0);
        break;
    case 4:
        m_sound = g_pSysInterface->m_engine->m_pRoot->AddSound2d(wave);
        break;
    }
}

inline void CCutSequenceSoundStartStop::Play2d(unsigned int wave)
{
    if (m_mode == 4)
        m_sound = g_pSysInterface->m_engine->m_pRoot->AddSound2d(wave);
}

void CCutSequenceSoundStartStop::Run(REFTAB* first, REFTAB* second)
{
    if (!g_pSysInterface->m_sound)
        return;
    ZGEOM* listener = g_pSysInterface->m_sound->GetListener();
    if (!listener)
        return;
    ZROOM* room = static_cast<ZCAMERA*>(listener)->CurrentRoom();
    bool inRoot = false;
    if (room == g_pSysInterface->m_engine->m_pRoot)
        inRoot = true;
    m_start = g_pSysInterface->m_frameTime;
    ZGEOM* geom = 0;
    if (m_ref)
        geom = GetRootObject(first, m_ref)->m_pExtraGeom;
    if (geom)
    {
        if (geom->IsDerivedFrom(ZIKLNKOBJ::TypeID))
        {
            if (m_wave)
                PlayAtFoot(geom, m_wave);
            else if (m_fallback)
                PlayAtFoot(geom, m_fallback);
        }
        else
        {
            ZBaseGeom* root = 0;
            if (m_ref)
                root = GetRootObject(first, m_ref);
            else if (m_name.Length())
                root = GetRootObject(first, second, m_name);
            if (root)
            {
                if (m_wave)
                    PlayAtRoot(root, inRoot, m_wave);
                else if (m_fallback)
                    PlayAtRoot(root, inRoot, m_fallback);
            }
            else
            {
                if (m_wave)
                    Play2d(m_wave);
                else if (m_fallback)
                    Play2d(m_fallback);
            }
        }
    }
    else
    {
        if (m_wave)
            Play2d(m_wave);
        else if (m_fallback)
            Play2d(m_fallback);
    }
    if (m_sound)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(m_sound);
        if (sound)
        {
            sound->m_group = m_group;
            sound->SetAutoCull(false);
            if (m_group == SoundGroup::Speech)
            {
                ShowText();
                sound->SetLooping(false);
            }
            if (inRoot)
                sound->SetActiveInRoot(true);
            if (g_pSysInterface->m_sound->IsWave(m_fallback) && m_mode == 3)
                m_volume *= 0.5f;
            if (m_pitch && !m_pitchFrames)
                sound->SetPitch(m_pitch);
            if (m_volume != 0.0f)
            {
                float volume = m_volume;
                sound->m_volume = volume;
            }
            if (m_fadeIn)
            {
                m_inStep = 1.0f / m_fadeIn;
                sound->m_level = 0.0f;
            }
            if (m_fadeOut)
                m_outStep = 1.0f / m_fadeOut;
        }
        Activate(EventType::FrameUpdate);
    }
}

void CCutSequenceSoundStartStop::FrameUpdate()
{
    float frame = CutSequenceFramesSince(m_start);
    if (m_fadeIn >= frame)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(m_sound);
        if (sound)
            sound->m_level = frame * m_inStep;
    }
    if (m_endFrame && m_endFrame <= frame)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(m_sound);
        if (sound)
        {
            float fade = (frame - m_endFrame) * m_outStep;
            if (fade > 1.0f)
                fade = 1.0f;
            sound->m_level = 1.0f - fade;
            if (m_endFrame + m_fadeOut <= frame)
                StopSound();
        }
    }
    if (m_pitchFrames && frame >= m_pitchStart * 25.0f && frame < m_pitchStart * 25.0f + m_pitchFrames)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(m_sound);
        if (sound)
            sound->SetPitch((int)((frame - m_pitchStart * 25.0f) * m_pitchStep));
    }
    if (m_sound)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(m_sound);
        if (!sound)
            Finish();
        else if (sound->m_duration <= 0.0f)
            Finish();
    }
}

template <class Event>
static inline void CutSequenceShowText(Event& event, int line)
{
    event.m_display = ReadSceneGeom<ZGEOM>("rOSD");
    event.m_camera = ReadSceneGeom<ZGEOM>("DialogCamera");
    event.m_write = REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", line);
    if (g_pSysInterface->m_engine->m_pLocaleResources && event.m_display)
    {
        Resource result;
        Resource* resource = g_pSysInterface->m_engine->m_pLocaleResources->GetResource(event.m_key, &result);
        if (resource)
        {
            const char* text = resource->GetText();
            resource->GetMetaInfo();
            event.m_visible = true;
            event.m_display->SendCommand(event.m_display, event.m_write, const_cast<char*>(text));
        }
    }
}

void CCutSequenceSoundStartStop::ShowText()
{
    CutSequenceShowText(*this, 3010);
}

template <class Event>
static inline void CutSequenceRemoveText(Event& event, int line)
{
    if (!event.m_visible)
        return;
    event.m_display = ReadSceneGeom<ZGEOM>("rOSD");
    event.m_clear = REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", line);
    if (event.m_display)
        event.m_display->SendCommand(event.m_display, event.m_clear, 0);
    event.m_visible = false;
}

void CCutSequenceSoundStartStop::RemoveText()
{
    CutSequenceRemoveText(*this, 3031);
}

#pragma pack(push, 1)
class CCutSequenceSoundEnvironment : public CCutSequenceEvent
{
public:
    virtual void Init(ZLIST*, DBREAD&);
    virtual void LoadInit(DBREAD&);
    virtual bool Load(ZLoadGame*);
    virtual bool Save(ZSaveGame*);
    virtual void Run(REFTAB*, REFTAB*);
    virtual void FrameUpdate();

    TIMETYPE m_start;
    int m_fadeIn;
    int m_frames;
    int m_fadeOut;
    int m_unknown_008a;
    unsigned int m_environment;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_CutSequenceSoundEnvironment_ClassInfo(
    "ZLIST_CutSequenceSoundEnvironment", sizeof(CCutSequenceSoundEnvironment), 0,
    "CutSequenceSoundEnvironment", "ZLIST",
    1, EventType::Init | EventType::Init2 | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequenceSoundEnvironment>::AllocOne);

void CCutSequenceSoundEnvironment::Init(ZLIST* list, DBREAD& input)
{
    CCutSequenceEvent::Init(list, input);
}

void CCutSequenceSoundEnvironment::LoadInit(DBREAD& input)
{
    CCutSequenceEvent::LoadInit(input);
    // The release still reads both fades but only tests FramesToPlay.
    m_fadeIn = input;
    m_frames = input;
    m_fadeOut = input;
    m_environment = input;
    m_start = TIMETYPE();
}

bool CCutSequenceSoundEnvironment::Load(ZLoadGame* game)
{
    if (!CCutSequenceEvent::Load(game))
        return false;
    *game >> m_start;
    return true;
}

bool CCutSequenceSoundEnvironment::Save(ZSaveGame* game)
{
    if (!CCutSequenceEvent::Save(game))
        return false;
    *game << m_start;
    return true;
}

void CCutSequenceSoundEnvironment::Run(REFTAB*, REFTAB*)
{
    m_start = g_pSysInterface->m_frameTime;
    if (g_pSysInterface->m_sound)
        g_pSysInterface->m_sound->SetTemporaryEnv(m_environment);
}

void CCutSequenceSoundEnvironment::FrameUpdate()
{
    if (CutSequenceFramesSince(m_start) >= m_frames)
        g_pSysInterface->m_sound->SetTemporaryEnv(0);
}

#pragma pack(push, 1)
class CCutSequenceSoundFXAttenuation : public CCutSequenceEvent
{
public:
    virtual void Init(ZLIST*, DBREAD&);
    virtual void LoadInit(DBREAD&);
    virtual bool Load(ZLoadGame*);
    virtual bool Save(ZSaveGame*);
    virtual void Run(REFTAB*, REFTAB*);
    virtual void FrameUpdate();

    TIMETYPE m_start;
    float m_fadeOut;
    float m_duration;
    float m_fadeIn;
    float m_initial;
    float m_gain;
    float m_level;
    bool m_finished;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_CutSequenceSoundFXAttenuation_ClassInfo(
    "ZLIST_CutSequenceSoundFXAttenuation", sizeof(CCutSequenceSoundFXAttenuation), 0,
    "CutSequenceSoundFXAttenuation", "ZLIST",
    1, EventType::Init | EventType::Init2 | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequenceSoundFXAttenuation>::AllocOne);

void CCutSequenceSoundFXAttenuation::Init(ZLIST* list, DBREAD& input)
{
    CCutSequenceEvent::Init(list, input);
    m_start = TIMETYPE();
    m_finished = true;
}

void CCutSequenceSoundFXAttenuation::LoadInit(DBREAD& input)
{
    m_fadeIn = input;
    m_duration = input;
    m_fadeOut = input;
    m_gain = input;
    m_gain = LevelFromAttenuation(m_gain);
}

bool CCutSequenceSoundFXAttenuation::Load(ZLoadGame* game)
{
    if (!CCutSequenceEvent::Load(game))
        return false;
    *game >> m_start;
    *game >> m_finished;
    return true;
}

bool CCutSequenceSoundFXAttenuation::Save(ZSaveGame* game)
{
    if (!CCutSequenceEvent::Save(game))
        return false;
    *game << m_start;
    *game << m_finished;
    return true;
}

void CCutSequenceSoundFXAttenuation::Run(REFTAB*, REFTAB*)
{
    m_start = g_pSysInterface->m_frameTime;
    if (g_pSysInterface->m_sound)
    {
        m_initial = 0.0f;
        m_level = m_initial * m_gain;
        m_finished = false;
    }
}

void CCutSequenceSoundFXAttenuation::FrameUpdate()
{
    if (m_finished || !g_pSysInterface->m_sound)
        return;
    float frame = CutSequenceFramesSince(m_start);
    // Windows retains the phase tests without issuing a gain update.
    if (frame <= m_fadeIn)
        return;
    if (frame > m_duration - m_fadeOut && frame <= m_duration)
        return;
    if (frame > m_duration)
        m_finished = true;
}

#pragma pack(push, 1)
class CCutSequenceCharacterSound : public CCutSequenceEvent
{
public:
    CCutSequenceCharacterSound();
    virtual void Init(ZLIST*, DBREAD&);
    virtual void LoadInit(DBREAD&);
    virtual void Run(REFTAB*, REFTAB*);
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();
    virtual void ShowText();
    virtual void RemoveText();

    unsigned int m_ref;
    int m_kind;
    int m_wave;
    float m_distance;
    float m_volume;
    TIMETYPE m_start;
    unsigned int m_unknown_0092;
    SREF m_sound;
    unsigned short m_end;
    unsigned short m_lastFrame;
    unsigned short m_write;
    unsigned short m_clear;
    ZGEOM* m_display;
    ZGEOM* m_camera;
    char m_key[256];
    bool m_subtitles;
    bool m_timed;
    bool m_running;
    bool m_visible;
    bool m_stopAtEnd;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_CutSequenceCharacterSound_ClassInfo(
    "ZLIST_CutSequenceCharacterSound", sizeof(CCutSequenceCharacterSound), 0, "CutSequenceCharacterSound", "ZLIST",
    1, EventType::Init | EventType::Init2,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequenceCharacterSound>::AllocOne);

CCutSequenceCharacterSound::CCutSequenceCharacterSound()
{
    m_ref = 0;
    m_kind = 0;
    m_wave = 0;
    m_distance = 0.0f;
    m_volume = 0.0f;
    m_sound = 0;
    m_end = 0;
    m_start = TIMETYPE();
    m_unknown_0092 = 0;
    m_subtitles = false;
    m_visible = false;
    m_timed = true;
    m_running = true;
    m_stopAtEnd = true;
    m_display = 0;
    m_camera = 0;
    m_write = REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", 3198);
    m_clear = REH2_REGISTER_MESSAGE("SubTitlesClear", 3199);
    m_end = REH2_REGISTER_MESSAGE("CutSequence_End", 3200);
    m_lastFrame = REH2_REGISTER_MESSAGE("CutSequence_LastFrame", 3201);
    memset(m_key, 0, sizeof(m_key));
}

void CCutSequenceCharacterSound::Init(ZLIST* list, DBREAD& input)
{
    CCutSequenceEvent::Init(list, input);
}

void CCutSequenceCharacterSound::LoadInit(DBREAD& input)
{
    m_ref = static_cast<unsigned int>(input);
    m_wave = input;
    if (g_pSysInterface->m_sound)
    {
        const char* sound = g_pSysInterface->m_sound->GetName(m_wave);
        if (sound)
        {
            char key[256];
            GetSubtitleKey(sound, key);
            strcpy(m_key, key);
        }
    }
    // The Windows code tests the array address before reading the explicit flag.
    if (m_key)
        m_subtitles = true;
    int start[4];
    ReadCutTime(input, start);
    m_kind = input;
    m_distance = input;
    m_volume = input;
    m_subtitles = static_cast<int>(input) != 0;
    m_timed = static_cast<int>(input) != 0;
    if (input.GetType() == DataTag::Long)
        m_stopAtEnd = static_cast<int>(input) != 0;
    if (m_volume <= 0.0f)
        m_volume = VolumeFromGain(m_volume);
    float startTime = CutTimeSeconds(start);
    m_frame = static_cast<int>(startTime * 25.0f);
}

static inline void SetCharacterSound(ZSoundObject* sound, const float& volume, const float& distance)
{
    sound->m_volume = volume;
    sound->SetMinDistance(distance);
    sound->SetAutoCull(false);
    sound->SetActiveInRoot(true);
}

void CCutSequenceCharacterSound::Run(REFTAB* first, REFTAB*)
{
    if (m_subtitles)
    {
        m_start = g_pSysInterface->m_frameTime;
        if (m_timed)
            Activate(EventType::FrameUpdate);
        ShowText();
    }
    if (!g_pSysInterface->m_sound ||
        !g_pSysInterface->m_engine->GeomRefToPtr(m_ref))
        return;
    ZBaseGeom* root = 0;
    if (m_ref)
        root = GetRootObject(first, m_ref);
    ZGEOM* owner = root->m_pExtraGeom;
    if (owner && owner->IsDerivedFrom(ZIKLNKOBJ::TypeID))
    {
        ZIKLNKOBJ* actor = static_cast<ZIKLNKOBJ*>(owner);
        switch (m_kind)
        {
        case 0:
            {
                m_sound = actor->PlaySoundSpeech(m_wave, SoundEvent::Suppress, 0);
                ZSoundObject* sound = REH2_RESOLVE_SOUND(m_sound);
                if (sound && g_pSysInterface->m_sound->IsWave(m_wave))
                    SetCharacterSound(sound, m_volume, m_distance);
            }
            break;
        case 1:
            actor->PlaySoundFootStep(m_wave != 0);
            break;
        }
    }
    else if (m_ref)
    {
        root = GetRootObject(first, m_ref);
        if (root)
        {
            m_sound = root->ParentGroup()->AddSound3d(root->Mat(), root->Pos(), m_wave, 0, 0, 0);
            ZSoundObject* sound = REH2_RESOLVE_SOUND(m_sound);
            if (sound)
            {
                sound->m_group = SoundGroup::Speech;
                SetCharacterSound(sound, m_volume, m_distance);
            }
        }
    }
}

int CCutSequenceCharacterSound::Command(unsigned short command, void*)
{
    if (command == m_lastFrame)
        m_running = false;
    if (command == m_end && (m_stopAtEnd || m_running))
    {
        RemoveText();
        DeleteSoundObject(m_sound);
        m_sound = 0;
    }
    return 0;
}

void CCutSequenceCharacterSound::ShowText()
{
    CutSequenceShowText(*this, 3342);
}

void CCutSequenceCharacterSound::RemoveText()
{
    CutSequenceRemoveText(*this, 3363);
}

void CCutSequenceCharacterSound::FrameUpdate()
{
    if (!m_timed)
    {
        Deactivate(EventType::FrameUpdate, false);
        return;
    }
    if (m_start.secs && m_sound)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(m_sound);
        if (!sound || sound->m_duration <= 0.0f)
        {
            RemoveText();
            Deactivate(EventType::FrameUpdate, false);
        }
    }
}

#pragma pack(push, 1)
class CCutSequenceCommand : public CCutSequenceEvent
{
public:
    virtual void Init(ZLIST*, DBREAD&);
    virtual void LoadInit(DBREAD&);
    virtual void Run(REFTAB*, REFTAB*);

    unsigned short m_message;
    unsigned int m_ref;
    MYSTR m_name;
    int m_data;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_CutSequenceCommand_ClassInfo(
    "ZLIST_CutSequenceCommand", sizeof(CCutSequenceCommand), 0, "CutSequenceCommand", "ZLIST",
    1, EventType::Init | EventType::Init2,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequenceCommand>::AllocOne);

void CCutSequenceCommand::Init(ZLIST* list, DBREAD& input)
{
    CCutSequenceEvent::Init(list, input);
}

void CCutSequenceCommand::LoadInit(DBREAD& input)
{
    CCutSequenceEvent::LoadInit(input);
    m_message = static_cast<unsigned short>(input);
    m_ref = static_cast<unsigned int>(input);
    m_data = static_cast<int>(input);
    char* value = static_cast<char*>(input);
    if (value)
        m_name = value;
}

template <class Event>
static inline ZBaseGeom* CutSequenceTarget(Event& event, REFTAB* first, REFTAB* second)
{
    ZBaseGeom* root = 0;
    if (event.m_ref)
        root = event.GetRootObject(first, event.m_ref);
    else if (event.m_name.Length())
        root = event.GetRootObject(first, second, event.m_name);
    return root;
}

void CCutSequenceCommand::Run(REFTAB* first, REFTAB* second)
{
    ZBaseGeom* root = CutSequenceTarget(*this, first, second);
    if (root)
        m_geom->SendCommand(root->m_pExtraGeom, m_message, (void*)m_data);
}

class CCutSequenceObjects : public CBaseEvent<ZLIST>
{
public:
    virtual bool Load(ZLoadGame*);
    virtual void Init(ZLIST*, DBREAD&);
    virtual void LoadInit();
};

__declspec(dllexport) ZROUTCLASSINFO ZLIST_CutSequenceObjects_ClassInfo(
    "ZLIST_CutSequenceObjects", sizeof(CCutSequenceObjects), 0, "CutSequenceObjects", "ZLIST",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequenceObjects>::AllocOne);

void CCutSequenceObjects::Init(ZLIST*, DBREAD&)
{
    LoadInit();
}

bool CCutSequenceObjects::Load(ZLoadGame*)
{
    m_flags &= ~0x40;
    LoadInit();
    return true;
}

void CCutSequenceObjects::LoadInit()
{
    g_pSysInterface->m_engine->GetSceneCom()->SetVal("rCutSequenceObjects",
        static_cast<int>(g_pSysInterface->m_engine->GeomPtrToRef(m_geom)));
}

#pragma pack(push, 1)
class CCutSequenceShowHide : public CCutSequenceEvent
{
public:
    virtual void Init(ZLIST*, DBREAD&);
    virtual void LoadInit(DBREAD&);
    virtual void Run(REFTAB*, REFTAB*);

    unsigned int m_ref;
    bool m_hide;
    MYSTR m_name;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_CutSequenceShowHide_ClassInfo(
    "ZLIST_CutSequenceShowHide", sizeof(CCutSequenceShowHide), 0, "CutSequenceShowHide", "ZLIST",
    1, EventType::Init | EventType::Init2,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequenceShowHide>::AllocOne);

void CCutSequenceShowHide::Init(ZLIST* list, DBREAD& input)
{
    CCutSequenceEvent::Init(list, input);
}

void CCutSequenceShowHide::LoadInit(DBREAD& input)
{
    CCutSequenceEvent::LoadInit(input);
    m_ref = static_cast<unsigned int>(input);
    m_hide = static_cast<int>(input) != 0;
    char* value = static_cast<char*>(input);
    if (value && *value)
        m_name = value;
}

void CCutSequenceShowHide::Run(REFTAB* first, REFTAB* second)
{
    ZBaseGeom* root = CutSequenceTarget(*this, first, second);
    if (root)
        root->Hide(m_hide);
}

#pragma pack(push, 1)
class CCutSequenceProxy : public CBaseEvent<ZGROUP>
{
public:
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    virtual void Init(ZGROUP*, DBREAD&);
    virtual void LoadInit(DBREAD&);

    unsigned short m_start;
    unsigned short m_setDestPos;
    unsigned int m_target;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGROUP_CutSequenceProxy_ClassInfo(
    "ZGROUP_CutSequenceProxy", sizeof(CCutSequenceProxy), 0, "CutSequenceProxy", "ZGROUP",
    1, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequenceProxy>::AllocOne);

void CCutSequenceProxy::Init(ZGROUP*, DBREAD& input)
{
    LoadInit(input);
}

bool CCutSequenceProxy::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    LoadInit(*GetInput());
    return true;
}

void CCutSequenceProxy::LoadInit(DBREAD& input)
{
    m_start = REH2_REGISTER_MESSAGE("CutSequence_Start", 3540);
    m_setDestPos = REH2_REGISTER_MESSAGE("CutSequence_SetDestPos", 3541);
    m_target = static_cast<unsigned int>(input);
}

int CCutSequenceProxy::Command(unsigned short command, void* data)
{
    if (command == m_start)
    {
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
        m_geom->SendCommand(m_target, m_setDestPos, reinterpret_cast<void*>(ref));
        m_geom->SendCommand(m_target, m_start, data);
    }
    return 0;
}

#pragma pack(push, 1)
class CCutSequenceMove : public CBaseEvent<ZGEOM>
{
public:
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void LoadInit(DBREAD&);

    unsigned short m_message;
    REFTAB32 m_objects;
    unsigned int m_ref;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_CutSequenceMove_ClassInfo(
    "ZGEOM_CutSequenceMove", sizeof(CCutSequenceMove), 0, "CutSequenceMove", "ZGEOM",
    1, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCutSequenceMove>::AllocOne);

void CCutSequenceMove::Init(ZGEOM*, DBREAD& input)
{
    LoadInit(input);
}

bool CCutSequenceMove::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    LoadInit(*GetInput());
    return true;
}

void CCutSequenceMove::LoadInit(DBREAD& input)
{
    input.GetRefTab(&m_objects);
    m_ref = static_cast<unsigned int>(input);
    m_message = static_cast<unsigned short>(input);
}

int CCutSequenceMove::Command(unsigned short command, void*)
{
    if (command == m_message)
    {
        ZBaseGeom* source = g_pSysInterface->m_engine->GeomRefToBasePtr(m_ref);
        if (source)
        {
            float matrix[9], pos[3];
            source->GetRootTM(matrix, pos);
            REFTAB* objects = &m_objects;
            if (objects)
            {
                RefRun it;
                objects->RunInitNxtRef(&it);
                for (unsigned int ref = objects->RunNxtRef(&it); it._RunPtr; ref = objects->RunNxtRef(&it))
                {
                    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
                    if (geom)
                        geom->SetRootTM(matrix, pos);
                }
            }
        }
    }
    return 0;
}

#pragma pack(push, 1)
class ZCutSeqDeleteObj : public CBaseEvent<ZGEOM>
{
public:
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void LoadInit(DBREAD&);

    unsigned short m_deleteObject;
    bool m_delete;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_CutSeqDeleteObject_ClassInfo(
    "ZGEOM_CutSeqDeleteObject", sizeof(ZCutSeqDeleteObj), 0, "CutSeqDeleteObject", "ZGEOM",
    0, EventType::Init | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZCutSeqDeleteObj>::AllocOne);

void ZCutSeqDeleteObj::Init(ZGEOM*, DBREAD& input)
{
    LoadInit(input);
}

void ZCutSeqDeleteObj::LoadInit(DBREAD& input)
{
    m_delete = static_cast<int>(input) != 0;
    m_deleteObject = REH2_REGISTER_MESSAGE("MSG_DELETEOBJECT", 3634);
}

bool ZCutSeqDeleteObj::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    LoadInit(*GetInput());
    return true;
}

int ZCutSeqDeleteObj::Command(unsigned short command, void* data)
{
    if (command == m_deleteObject)
        *static_cast<bool*>(data) = m_delete;
    return 0;
}

class ZCutSeqBlood : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
};

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_CutSeqBlood_ClassInfo(
    "ZGEOM_CutSeqBlood", sizeof(ZCutSeqBlood), 0, "CutSeqBlood", "ZGEOM",
    0, EventType::Init | EventType::Command | RoutCase::InitWhenInactive,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZCutSeqBlood>::AllocOne);

void ZCutSeqBlood::Init(ZGEOM*, DBREAD&)
{
    if (m_geom->m_pBaseGeom->Active())
        m_geom->Hide(true);
}

#pragma pack(push, 1)
class ZCutPushSceneOnKeyStart : public CBaseEvent<ZGEOM>
{
public:
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void LoadInit(DBREAD&);

    char* m_scene;
    unsigned int m_keyStart;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_PushSceneOnKeyStart_ClassInfo(
    "ZGEOM_PushSceneOnKeyStart", sizeof(ZCutPushSceneOnKeyStart), 0, "PushSceneOnKeyStart", "ZGEOM",
    0, EventType::Init | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZCutPushSceneOnKeyStart>::AllocOne);

SInputActionDefinition ZActionMapActionsPushSceneOnKeyStart[] = {
    {"KeyStart", ActionActivation::Tap, "GC_START", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(PushSceneOnKeyStart, false)

void ZCutPushSceneOnKeyStart::Init(ZGEOM*, DBREAD& input)
{
    LoadInit(input);
}

bool ZCutPushSceneOnKeyStart::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    LoadInit(*GetInput());
    return true;
}

void ZCutPushSceneOnKeyStart::LoadInit(DBREAD& input)
{
    m_scene = static_cast<char*>(input);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapPushSceneOnKeyStartInstance, "PushSceneOnKeyStart", 0);
    m_keyStart = g_pSysInterface->m_actions->GetActionID("KeyStart");
}

void ZCutPushSceneOnKeyStart::FrameUpdate()
{
    if (g_pSysInterface->m_actions->CheckAction(m_keyStart, 0))
    {
        g_pSysInterface->m_engine->PopAllScenes();
        g_pSysInterface->m_engine->PushScene(m_scene);
    }
}
