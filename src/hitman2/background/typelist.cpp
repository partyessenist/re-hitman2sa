#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\background\\typelist.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/system/syscom.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/reftab_run.h"
#include <string.h>
#include "engine/geomsbase/zgroup.h"
#include "engine/geomsextend/zactor.h"

#pragma pack(push, 1)
class ZHM2ActorListGlobal : public CBaseEvent<ZLIST>
{
public:
    ZHM2ActorListGlobal();
    virtual void Init(ZLIST*, DBREAD&);
    virtual void Init2();
    void AddMaskedActorsToList(ZLIST*);
    bool FitsMasks(ZGEOM*);
    void AddUniqueRefToList(unsigned int);
    void DebugList();

    ZLIST* m_source;
    char* m_parentMask;
    char* m_excludedParent;
    char* m_scriptMask;
    char* m_excludedScript;
};

class ZHM2ActorListGroupRecursive : public CBaseEvent<ZLIST>
{
public:
    ZHM2ActorListGroupRecursive();
    virtual void Init(ZLIST*, DBREAD&);
    virtual void Init2();
    void AddActorsFromGroupRecursive(ZGROUP*);
    void AddUniqueRefToList(unsigned int);
    void DebugList();

    REF m_rActorGroup;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_AddActorsFromGlobalActorList_ClassInfo(
    "ZLIST_AddActorsFromGlobalActorList", sizeof(ZHM2ActorListGlobal), 0, "AddActorsFromGlobalActorList", "ZLIST",
    20000, EventType::Init | EventType::Init2 | EventType::End,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZHM2ActorListGlobal>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZLIST_AddActorsFromGroupRecursive_ClassInfo(
    "ZLIST_AddActorsFromGroupRecursive", sizeof(ZHM2ActorListGroupRecursive), 0, "AddActorsFromGroupRecursive", "ZLIST",
    20000, EventType::Init | EventType::Init2 | EventType::End,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZHM2ActorListGroupRecursive>::AllocOne);

ZHM2ActorListGlobal::ZHM2ActorListGlobal()
{
    m_source = 0;
    m_parentMask = 0;
    m_excludedParent = 0;
    m_scriptMask = 0;
    m_excludedScript = 0;
}

void ZHM2ActorListGlobal::Init(ZLIST*, DBREAD& input)
{
    m_parentMask = input;
    m_excludedParent = input;
    m_scriptMask = input;
    m_excludedScript = input;
}

void ZHM2ActorListGlobal::Init2()
{
    m_source = FindNamedList("TrackLinkObjects");
    if (m_source)
        AddMaskedActorsToList(m_source);
}

void ZHM2ActorListGlobal::AddMaskedActorsToList(ZLIST* list)
{
    if (list->m_refs)
    {
        RefRun it;
        REH2_FOR_EACH_REF(list->m_refs, it, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (geom->IsDerivedFrom(ZActor::TypeID) && FitsMasks(geom))
                AddUniqueRefToList(ref);
        }
    }
}

bool ZHM2ActorListGlobal::FitsMasks(ZGEOM* geom)
{
    if (m_parentMask && strlen(m_parentMask) && striwcmp(objectName(geom->Parent()), m_parentMask))
        return false;
    if (m_excludedParent && strlen(m_excludedParent) && !striwcmp(objectName(geom->Parent()), m_excludedParent))
        return false;
    if (m_scriptMask && strlen(m_scriptMask) && striwcmp(geom->m_events->script->pSP->m_pName, m_scriptMask))
        return false;
    return true;
}

static inline void addUnique(CBaseEvent<ZLIST>* event, unsigned int ref)
{
    REFTAB* refs = event->m_geom->m_refs;
    if (refs)
    {
        RefRun it;
        refs->RunInitNxtRef(&it);
        for (unsigned int item = event->m_geom->m_refs->RunNxtRef(&it); it._RunPtr;
             item = event->m_geom->m_refs->RunNxtRef(&it))
            if (item == ref)
                return;
    }
    event->m_geom->AddGeom(ref);
}

void ZHM2ActorListGlobal::AddUniqueRefToList(unsigned int ref)
{
    addUnique(this, ref);
}

static inline void debugList(ZLIST* const& list, int headerLine, int actorLine)
{
    g_pSysCom->SetFileAndLine(REH2_SOURCE_FILE, headerLine)->UPrintF(
        "ActorList %s contains following members:", objectName(list));
    REFTAB* refs = list->m_refs;
    if (refs)
    {
        RefRun it;
        refs->RunInitNxtRef(&it);
        for (REF ref = list->m_refs->RunNxtRef(&it); it._RunPtr;
             ref = list->m_refs->RunNxtRef(&it))
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (geom)
                g_pSysCom->SetFileAndLine(REH2_SOURCE_FILE, actorLine)->UPrintF("- %s", objectName(geom->Parent()));
        }
    }
}

inline void ZHM2ActorListGlobal::DebugList()
{
    debugList(m_geom, 133, 141);
}

ZHM2ActorListGroupRecursive::ZHM2ActorListGroupRecursive()
{
}

void ZHM2ActorListGroupRecursive::Init(ZLIST*, DBREAD& input)
{
    m_rActorGroup = static_cast<unsigned int>(input);
}

void ZHM2ActorListGroupRecursive::Init2()
{
    ZBaseGeom* group = g_pSysInterface->m_engine->GeomRefToBasePtr(m_rActorGroup);
    if (group && group->IsDerivedFrom(ZGROUP::TypeID))
        AddActorsFromGroupRecursive(static_cast<ZGROUP*>(group->m_pExtraGeom));
}

void ZHM2ActorListGroupRecursive::AddActorsFromGroupRecursive(ZGROUP* group)
{
    for (const ZBaseGeom* geom = group->m_pBaseGeom; geom; group->RecurGetNext(&geom))
        if (geom->IsDerivedFrom(ZActor::TypeID))
            AddUniqueRefToList(g_pSysInterface->m_engine->GeomPtrToRef(const_cast<ZBaseGeom*>(geom)));
}

void ZHM2ActorListGroupRecursive::AddUniqueRefToList(unsigned int ref)
{
    addUnique(this, ref);
}

inline void ZHM2ActorListGroupRecursive::DebugList()
{
    debugList(m_geom, 201, 209);
}
