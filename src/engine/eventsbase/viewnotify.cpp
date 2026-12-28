#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\viewnotify.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/system/module_debug.h"
#include "engine/geomsbase/zroom.h"
#include "engine/enginedata/sceneobject_inline.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/geomsbase/zstdobj.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/bounds_inline.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/geomsextend/zplayer.h"

#pragma pack(push, 1)
struct SViewNotifyBox
{
    V3 min;
    V3 max;
};

struct SViewNotifyCheckBoxList
{
    unsigned int count;
    int ref;
    SViewNotifyBox bounds;
};

struct SViewNotifyObject
{
    unsigned int ref;
    bool inside;
    unsigned int unknown;
};

class ZViewNotify : public CBaseEvent<ZCAMERA>
{
public:
    virtual void Init(ZCAMERA*, DBREAD&);
    virtual void Init2();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void End();
    virtual void FrameUpdate();
    void GetObjsFromList(unsigned int);
    void AddCheckBoxList(SViewNotifyCheckBoxList*);
    void CalcCameraInside();

    REFTAB* m_checkBoxes;
    unsigned int m_unknown_0076;
    unsigned short m_enter;
    unsigned short m_leave;
    REFTAB* m_objects;
    unsigned int m_unknown_0082;
    unsigned int m_unknown_0086;
    unsigned int m_unknown_008a;
    unsigned int m_boxListCount;
    SViewNotifyCheckBoxList** m_boxLists;
    unsigned int* m_cameraInsideIndices;
    unsigned int m_cameraInsideCount;

private:
    inline void Setup();
};

class ZViewNotifyCheckBox : public CBaseEvent<ZSTDOBJ>
{
public:
    virtual void Init(ZSTDOBJ*, DBREAD&);
    virtual void Init(REFTAB*);
    virtual void Init2();
    virtual void End();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();

    SViewNotifyCheckBoxList* m_list;
    int m_ref;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZCAMERA_ViewNotify_ClassInfo(
    "ZCAMERA_ViewNotify", sizeof(ZViewNotify), 0, "ViewNotify", "ZCAMERA",
    100, EventType::Init | EventType::Init2 | EventType::End,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZViewNotify>::AllocOne);

inline void ZViewNotify::Setup()
{
    m_unknown_0082 = 0;
    m_unknown_0086 = 0;
    m_unknown_008a = 0;
    m_checkBoxes = 0;
    m_boxLists = 0;
    m_cameraInsideIndices = 0;
    m_cameraInsideCount = 0;
    m_boxListCount = 0;
    SetSceneObjectRef("rViewNotifyClass", this);
}

void ZViewNotify::Init(ZCAMERA*, DBREAD& input)
{
    unsigned short enter, leave;
    if (!(m_flags & EventFlag::AddedAtRunTime))
    {
        enter = input;
        leave = input;
    }
    else
    {
        enter = REH2_REGISTER_MESSAGE("EnterView", 23);
        leave = REH2_REGISTER_MESSAGE("LeaveView", 24);
    }
    m_enter = enter;
    m_leave = leave;
    m_objects = new REFTAB(16, (sizeof(SViewNotifyObject) - 1) / sizeof(REF));
    Setup();
}

void ZViewNotify::Init2()
{
    ZLIST* list = FindNamedList("TrackLinkObjects");
    if (list)
        GetObjsFromList(g_pSysInterface->m_engine->GeomPtrToRef(list));
}

bool ZViewNotify::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_enter;
    *game << m_leave;
    return true;
}

bool ZViewNotify::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> m_enter;
    *game >> m_leave;
    m_objects = new REFTAB(16, (sizeof(SViewNotifyObject) - 1) / sizeof(REF));
    Setup();
    return true;
}

void ZViewNotify::Load2()
{
    Init2();
}

void ZViewNotify::End()
{
    RefRun iter;
    if (m_objects)
    {
        m_objects->RunInitNxtRef(&iter);
        SViewNotifyObject* obj;
        while ((obj = (SViewNotifyObject*)m_objects->RunNxtRefPtr(&iter)) != 0)
        {
            if (obj->inside)
            {
                ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(obj->ref);
                if (geom)
                    geom->SendCommand(geom, m_leave, m_geom);
            }
        }
    }
    delete m_objects;
    if (m_boxLists)
    {
        for (unsigned int i = 0; i != m_boxListCount; ++i)
            delete[] (char*)m_boxLists[i];
        delete[] m_boxLists;
    }
    if (m_cameraInsideIndices)
        delete[] m_cameraInsideIndices;
}

void ZViewNotify::FrameUpdate()
{
}

void ZViewNotify::GetObjsFromList(unsigned int ref)
{
    RefRun iter;
    ZLIST* list = (ZLIST*)g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (list && list->m_refs)
    {
        list->m_refs->RunInitNxtRef(&iter);
        for (unsigned int id = list->m_refs->RunNxtRef(&iter); iter._RunPtr;
             id = list->m_refs->RunNxtRef(&iter))
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(id);
            if (geom && !geom->IsDerivedFrom(ZPlayer::TypeID))
            {
                if (geom->m_classInfo->Type() == ZLIST::TypeID)
                    GetObjsFromList(id);
                else
                {
                    SViewNotifyObject* obj = (SViewNotifyObject*)(m_objects->Add(id) - 1);
                    obj->ref = id;
                    obj->inside = false;
                    obj->unknown = 0;
                }
            }
        }
    }
    if (m_checkBoxes)
    {
        m_boxListCount = m_checkBoxes->Count();
        if (m_boxListCount)
        {
            m_boxLists = new SViewNotifyCheckBoxList*[m_boxListCount];
            m_cameraInsideIndices = new unsigned int[m_boxListCount];
        }
        unsigned int i = 0;
        if (m_checkBoxes)
        {
            m_checkBoxes->RunInitNxtRef(&iter);
            for (unsigned int entry = m_checkBoxes->RunNxtRef(&iter); iter._RunPtr;
                 entry = m_checkBoxes->RunNxtRef(&iter))
                m_boxLists[i++] = (SViewNotifyCheckBoxList*)entry;
        }
        if (i != m_boxListCount)
            ModuleDebugBreak();
        delete m_checkBoxes;
        m_checkBoxes = 0;
    }
}

void ZViewNotify::AddCheckBoxList(SViewNotifyCheckBoxList* list)
{
    if (!m_checkBoxes)
        m_checkBoxes = new REFTAB(16, 0);
    m_checkBoxes->Add((unsigned int)list);
}

inline void ZViewNotify::CalcCameraInside()
{
    m_cameraInsideCount = 0;
    V3 point = {0, 0, 0};
    m_geom->GetRootPoint(point);
    for (unsigned int i = 0; i != m_boxListCount; ++i)
    {
        const SViewNotifyCheckBoxList* list = m_boxLists[i];
        if (list->bounds.min[0] <= point[0] && list->bounds.min[1] <= point[1] && list->bounds.min[2] <= point[2] &&
            point[0] <= list->bounds.max[0] && point[1] <= list->bounds.max[1] && point[2] <= list->bounds.max[2])
        {
            m_cameraInsideIndices[m_cameraInsideCount] = i;
            ++m_cameraInsideCount;
        }
    }
}

__declspec(dllexport) ZROUTCLASSINFO ZSTDOBJ_ViewNotifyCheckBox_ClassInfo(
    "ZSTDOBJ_ViewNotifyCheckBox", sizeof(ZViewNotifyCheckBox), 0, "ViewNotifyCheckBox", "ZSTDOBJ",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        RoutCase::InitWhenInactive,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZViewNotifyCheckBox>::AllocOne);

void ZViewNotifyCheckBox::Init(ZSTDOBJ*, DBREAD& input)
{
    ModuleDebugBreak();
    m_ref = input;
    REFTAB32 objects;
    input.GetRefTab(&objects);
    Init(&objects);
}

// The owner and list members have different static types. Preserve both
// pointer references and the separate caller temporaries under VC6.
template<class T>
static inline void GetViewBox(T* const& geom, M33 matrix, V3 position, V3 center, V3 size)
{
    geom->GetRootTM(matrix, position);
    vmmul(center, geom->m_pBaseGeom->Cen(), matrix);
    vadd(position, center);
    vcpy(size, geom->m_pBaseGeom->Size());
    TransformBox(matrix, size);
    mreset(matrix);
}

void ZViewNotifyCheckBox::Init(REFTAB* objects)
{
    m_list = (SViewNotifyCheckBoxList*)new char[sizeof(SViewNotifyCheckBoxList) +
        sizeof(SViewNotifyBox) * objects->Count()];
    m_list->count = objects->Count();
    m_list->ref = m_ref;

    M33 matrix;
    V3 position, center, size;
    GetViewBox(m_geom, matrix, position, center, size);
    REH2_BOUNDS_FROM_CENTER(m_list->bounds.min, m_list->bounds.max, position, size);

    SViewNotifyBox* box = (SViewNotifyBox*)(m_list + 1);
    unsigned int i = 0;
    RefRun iter;
    objects->RunInitNxtRef(&iter);
    for (unsigned int ref = objects->RunNxtRef(&iter); iter._RunPtr; ref = objects->RunNxtRef(&iter))
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (!geom)
            ModuleDebugBreak();
        M33 mat;
        V3 pos, cen, extent;
        GetViewBox(geom, mat, pos, cen, extent);
        REH2_BOUNDS_FROM_CENTER(box[i].min, box[i].max, pos, extent);
        ++i;
    }
}

void ZViewNotifyCheckBox::Init2()
{
    CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
    int ref = 0;
    scene->GetVal("rViewNotifyClass", &ref);
    ZViewNotify* notify = (ZViewNotify*)ResolveReference(ref);
    notify->AddCheckBoxList(m_list);
}

void ZViewNotifyCheckBox::End()
{
}

bool ZViewNotifyCheckBox::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_ref;
    return true;
}

bool ZViewNotifyCheckBox::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> m_ref;
    return true;
}

void ZViewNotifyCheckBox::Load2()
{
    Init2();
}
