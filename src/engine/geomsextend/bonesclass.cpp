#include "engine/geomsbase/baseevent.h"
#include "engine/geomsextend/zlnkobj.h"
#include "engine/geomsextend/zplayer.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

class ZStartAnim : public CBaseEvent<ZLNKOBJ>
{
public:
    virtual void Init(ZLNKOBJ*, DBREAD&);
};

// SLUS global. Windows type and placement are inferred from storage order.
int Link_BonesClass = 0;

__declspec(dllexport) ZROUTCLASSINFO ZLNKOBJ_StartAnim_ClassInfo(
    "ZLNKOBJ_StartAnim", sizeof(ZStartAnim), 0, "StartAnim", "ZLNKOBJ",
    0, EventType::Init,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZStartAnim>::AllocOne);

void ZStartAnim::Init(ZLNKOBJ*, DBREAD& input)
{
    const char* anim = input;
    unsigned int ref = input;
    if (ref)
    {
        ZGEOM* source = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (source)
        {
            M33 matrix;
            V3 pos;
            source->GetRootTM(matrix, pos);
            m_geom->Parent()->SetRootTM(matrix, pos);
        }
    }
    m_geom->ActivateAnim(anim, ZBoneAnim::StartNow | ZBoneAnim::Loop);
    Remove();
}

#pragma pack(push, 1)
class ZToggleStart : public CBaseEvent<ZPlayer>
{
public:
    virtual void Init(ZPlayer*, DBREAD& input);
    virtual void End();
    virtual void FrameUpdate();

private:
    struct StartTransform
    {
        M33 matrix;
        V3 position;
    };

    void SetAtDummy(int index);

    REFTAB* m_starts;
    int m_index;
    int m_key;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZPlayer_ToggleStart_ClassInfo(
    "ZPlayer_ToggleStart", sizeof(ZToggleStart), 0, "ToggleStart", "ZPlayer",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZToggleStart>::AllocOne);

void ZToggleStart::Init(ZPlayer*, DBREAD& input)
{
    REFTAB refs(32, 0);
    input.GetRefTab(&refs);
    m_key = input;
    m_index = 0;
    m_starts = new REFTAB(32, sizeof(StartTransform) / sizeof(REF));
    RefRun run;
    refs.RunInitNxtRef(&run);
    for (unsigned int ref = refs.RunNxtRef(&run); run.link; ref = refs.RunNxtRef(&run))
    {
        ZGEOM* dummy = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (dummy)
        {
            M33 matrix;
            V3 position;
            dummy->GetRootTM(matrix, position);
            StartTransform* output = reinterpret_cast<StartTransform*>(m_starts->Add(1));
            mcpy(output->matrix, matrix);
            vcpy(output->position, position);
            delete dummy;
        }
    }
}

void ZToggleStart::End()
{
    delete m_starts;
}

void ZToggleStart::FrameUpdate()
{
}

inline void ZToggleStart::SetAtDummy(int index)
{
    REF* ref = m_starts->GetRefPtrNr(index);
    if (ref)
    {
        StartTransform* start = reinterpret_cast<StartTransform*>(ref + 1);
        m_geom->MoveToMatPos(start->matrix, start->position);
    }
}
