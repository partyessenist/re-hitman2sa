#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\zshotactivate.cpp"

#include "engine/eventsbase/zshotactivate.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zstdobj.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zbasegeom_command.h"
#include "engine/geomsextend/hitinfo.h"
#include "engine/zstdlib/extpolymath.h"

#pragma pack(push, 1)
class ZShotActivate : public CBaseEvent<ZSTDOBJ>
{
public:
    virtual void RegisterInstance(unsigned int instance);
    virtual void Init(ZSTDOBJ*, DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void End();
    void ReadInput(DBREAD&);
    void RegisterMessages();

    static unsigned short s_msgAdjustSoundGraph;
    static unsigned short s_msgCanPenetrate;
    static unsigned short s_msgProjectileHit;

    unsigned int* m_create;
    unsigned int* m_delete;
    int m_createCount;
    int m_deleteCount;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZSTDOBJ_ShotActivate_ClassInfo(
    "ZSTDOBJ_ShotActivate", sizeof(ZShotActivate), 0, "ShotActivate", "ZSTDOBJ",
    0, EventType::Init,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZShotActivate>::AllocOne);

unsigned short ZShotActivate::s_msgProjectileHit;
unsigned short ZShotActivate::s_msgCanPenetrate;
unsigned short ZShotActivate::s_msgAdjustSoundGraph;

void ZShotActivate::RegisterInstance(unsigned int instance)
{
    if (!instance)
    {
        g_lNrNewTopBaseGeoms = 0;
        g_lNewTopBaseGeomsCount = 0;
    }
}

void ZShotActivate::Init(ZSTDOBJ*, DBREAD& input)
{
    ReadInput(input);
}

void ZShotActivate::ReadInput(DBREAD& input)
{
    REFTAB32 create, remove;
    input.GetRefTab(&create);
    input.GetRefTab(&remove);
    m_createCount = create.Count();
    m_deleteCount = remove.Count();
    m_create = new unsigned int[m_createCount + m_deleteCount];
    m_delete = m_create + m_createCount;
    unsigned int* output = m_create;
    RefRun it;
    create.RunInitNxtRef(&it);
    unsigned int ref;
    for (ref = create.RunNxtRef(&it); it._RunPtr; ref = create.RunNxtRef(&it))
        *output++ = ref;
    remove.RunInitNxtRef(&it);
    for (ref = remove.RunNxtRef(&it); it._RunPtr; ref = remove.RunNxtRef(&it))
        *output++ = ref;
    RegisterMessages();
}

void ZShotActivate::End()
{
    delete[] m_create;
    m_create = 0;
}

void ZShotActivate::RegisterMessages()
{
    s_msgProjectileHit = REH2_REGISTER_MESSAGE("ProjectileHit", 68);
    s_msgCanPenetrate = REH2_REGISTER_MESSAGE("CanPenetrate", 69);
    s_msgAdjustSoundGraph = REH2_REGISTER_MESSAGE("MsgAdjustSoundGraph", 70);
}

bool ZShotActivate::Save(ZSaveGame*)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    return true;
}

bool ZShotActivate::Load(ZLoadGame*)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    ReadInput(*GetInput());
    return true;
}

int ZShotActivate::Command(unsigned short command, void* data)
{
    if (command == s_msgCanPenetrate)
    {
        int i = m_createCount;
        unsigned int self = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
        for (; i < m_createCount + m_deleteCount; ++i)
        {
            if (m_create[i] == self)
            {
                static_cast<SPenetrationQuery*>(data)->allowed = true;
                return 0;
            }
        }
    }

    if (command == s_msgProjectileHit)
    {
        float amount = 1.0f;
        m_geom->SendCommand(s_msgAdjustSoundGraph, &amount, 0);
        SHitInfo* hit = static_cast<SHitInfo*>(data);
        if (hit->collision)
        {
            ZBaseGeom* target = g_pSysInterface->m_engine->GeomRefToBasePtr(hit->collision->ColiRef);
            target->Name();
            ZBaseGeom* parentBase = target->Parent();
            ZGROUP* parent = static_cast<ZGROUP*>(parentBase->m_pExtraGeom);
            float matrix[9], position[3];
            target->GetMatPos(matrix, position);
            for (int i = 0; i < m_createCount; ++i)
            {
                ZGEOM* source = g_pSysInterface->m_engine->GeomRefToPtr(m_create[i]);
                if (!source)
                    continue;
                if (g_lNrNewTopBaseGeoms == 8)
                {
                    unsigned int old = g_pNewTopBaseGeoms[g_lNewTopBaseGeomsCount & 7];
                    delete g_pSysInterface->m_engine->GeomRefToBasePtr(old);
                    --g_lNrNewTopBaseGeoms;
                }
                ZGEOM* copy = source->DuplicateInit(parent, matrix, position, 0, 0, 0, true);
                if (!copy)
                    continue;
                unsigned int copyRef = g_pSysInterface->m_engine->GeomPtrToRef(copy);
                unsigned int slot = g_lNewTopBaseGeomsCount;
                g_pNewTopBaseGeoms[slot & 7] = copyRef;
                ++g_lNrNewTopBaseGeoms;
                ++g_lNewTopBaseGeomsCount;
                REFTAB32 children;
                if (copy->m_classInfo->Type() & GeomType::Group)
                {
                    const ZBaseGeom* child = copy->m_pBaseGeom;
                    while (child)
                    {
                        unsigned int control = child->Control();
                        if ((control & 0x44000) == 0x44000)
                            children.Add((unsigned int)child);
                        copy->RecurGetNext(&child);
                    }
                }
                else
                {
                    ZBaseGeom* base = copy->m_pBaseGeom;
                    unsigned int control = base->Control();
                    if ((control & 0x44000) == 0x44000)
                        children.Add((unsigned int)base);
                }

                RefRun it;
                children.RunInitNxtRef(&it);
                for (unsigned int ref = children.RunNxtRef(&it); it._RunPtr; ref = children.RunNxtRef(&it))
                {
                    ZBaseGeom* child = (ZBaseGeom*)ref;
                    float rootMatrix[9], rootPosition[3];
                    child->GetRootTM(rootMatrix, rootPosition);
                    g_pSysInterface->m_engine->m_pRoot->AttachGeom(child, false, true);
                    child->SetRootTM(rootMatrix, rootPosition);
                    child->MakeActive();
                    unsigned short activate = REH2_REGISTER_MESSAGE("Activate", 203);
                    child->SendCommandRecursive(activate, 0, (ZGEOM*)0);
                }
                copy->MakeActive();
                copy->SendCommandRecursive(REH2_REGISTER_MESSAGE("Activate", 207), 0, (ZGEOM*)0);
            }
            bool removeSelf = false;
            for (int j = 0; j < m_deleteCount; ++j)
            {
                ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_delete[j]);
                if (geom)
                {
                    if (geom == m_geom)
                        removeSelf = true;
                    else
                        delete geom;
                }
            }
            if (removeSelf)
                delete m_geom;
        }
        Remove();
    }
    return 0;
}
