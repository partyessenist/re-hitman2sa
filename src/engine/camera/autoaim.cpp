#define REH2_SOURCE_FILE "Z:\\code\\engine\\camera\\autoaim.cpp"

#include "autoaim.h"
#include "engine/eventsbase/sigtemode.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/geomsextend/zactor.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/enginedata/scenecom_inline.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"

char g_szTargetListOther[] = "TargetListOther";
char g_szTargetListEnemy[] = "TargetListEnemy";

// The earlier Windows executable names autoaim.cpp. The class and
// method names here are provisional. ZHitman2AutoAim has a different layout.
#pragma pack(push, 1)
class ZAutoAim
{
public:
    ZAutoAim();
    ~ZAutoAim();
    void Init();
    void SetCamera(ZCAMERA* camera);
    void SetOrigin(const float* origin);
    void SetTarget(REF target);
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual bool FindTarget();
    virtual void AcceptPosition();
    virtual float ScoreOther(ZGEOM*);
    virtual float ScoreEnemy(ZGEOM*);
    virtual bool AcceptTarget(REF);
    // The historical checks use different actor slots and counter APIs.
    virtual bool AcceptOther(ZGEOM*);
    virtual bool AcceptEnemy(ZGEOM*);

private:
    void Prepare();
    float AngleToPoint(const float* point);
    float DistanceToPoint(const float* point);
    float DistanceToPointSquared(const float* point);
    void AimCrossHair(const float* point);
    void ResetCrossHair();
    void SetCrossHair(const float* position);
    void ScreenPoint(float* result, const float* point);

    // Keep the list by reference. The virtual calls may replace it.
    void SearchList(ZLIST* const& list, bool enemy, bool& found)
    {
        float best = 1.0e38f;
        if (list && list->m_refs)
        {
            RefRun run;
            list->m_refs->RunInitNxtRef(&run);
            for (REF ref = list->m_refs->RunNxtRef(&run); run._RunPtr;
                 ref = list->m_refs->RunNxtRef(&run))
            {
                ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
                if (geom && (enemy ? AcceptEnemy(geom) : AcceptOther(geom)))
                {
                    float score = enemy ? ScoreEnemy(geom) : ScoreOther(geom);
                    if (score < best)
                    {
                        best = score;
                        m_candidate = ref;
                        found = true;
                    }
                }
            }
        }
    }

    void FindLists()
    {
        m_enemies = FindNamedList(g_szTargetListEnemy);
        m_others = FindNamedList(g_szTargetListOther);
    }

    bool m_active;
    unsigned int m_unknown_0005;
    REF m_crossHair;
    ZLIST* m_enemies;
    ZLIST* m_others;
    REF m_mainCamera;
    ZCAMERA* m_camera;
    float m_cameraDirection[3];
    float m_origin[3];
    REF m_candidate;
    REF m_target;
    float m_firstPoint[3];
    float m_vAimPoint[3];
    float m_targetPos[3];
};
#pragma pack(pop)

inline ZAutoAim::ZAutoAim()
{
    m_active = false;
    m_candidate = 0;
    m_target = 0;
    m_unknown_0005 = 0;
    m_enemies = 0;
    m_others = 0;
    m_camera = 0;
}

inline ZAutoAim::~ZAutoAim()
{
}

inline void ZAutoAim::Init()
{
    m_mainCamera = ReadSceneCom("MainCamera");
    m_crossHair = ReadSceneCom("CrossHair");
    FindLists();
}

inline void ZAutoAim::SetCamera(ZCAMERA* camera)
{
    m_camera = camera;
}

// The camera supplies a position here, but the three components are
// immediately overwritten with the negated first row.
inline void ZAutoAim::SetOrigin(const float* origin)
{
    Prepare();
    vcpy(m_origin, origin);
    ZGEOM* camera = m_camera;
    if (!camera)
        camera = g_pSysInterface->m_engine->GeomRefToPtr(m_mainCamera);
    if (camera)
    {
        float matrix[9];
        float* direction = m_cameraDirection;
        camera->GetRootTM(matrix, direction);
        vscalar(direction, matrix, -1.0f);
    }
}

inline void ZAutoAim::SetTarget(REF target)
{
    m_target = target;
    if (g_pSysInterface->m_engine->GeomRefToPtr(target))
        AcceptPosition();
}

inline bool ZAutoAim::FindTarget()
{
    bool found = false;
    SearchList(m_enemies, true, found);
    if (!found)
        SearchList(m_others, false, found);
    return found;
}

inline void ZAutoAim::AcceptPosition()
{
    vcpy(m_targetPos, m_vAimPoint);
}

inline float ZAutoAim::ScoreEnemy(ZGEOM*)
{
    float angle = AngleToPoint(m_vAimPoint);
    return angle;
}

inline float ZAutoAim::ScoreOther(ZGEOM*)
{
    float distance = DistanceToPoint(m_vAimPoint);
    return AngleToPoint(m_vAimPoint) + distance * 0.001f;
}

inline bool ZAutoAim::AcceptTarget(REF ref)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!geom)
        return false;
    if (geom->IsDerivedFrom(ZActor::TypeID))
        return AcceptEnemy(geom);
    return AcceptOther(geom);
}

inline float ZAutoAim::AngleToPoint(const float* point)
{
    float offset[3];
    vsub(offset, m_origin, point);
    vnorm(offset);
    return ACOS(vdot(offset, m_cameraDirection)) * (180.0f / 3.14159265f);
}

inline float ZAutoAim::DistanceToPoint(const float* point)
{
    float offset[3];
    vsub(offset, m_origin, point);
    return vlen(offset);
}

inline float ZAutoAim::DistanceToPointSquared(const float* point)
{
    float offset[3];
    vsub(offset, m_origin, point);
    return vlen2(offset);
}

inline void ZAutoAim::AimCrossHair(const float* point)
{
    float position[2];
    ScreenPoint(position, point);
    SetCrossHair(position);
}

inline void ZAutoAim::ResetCrossHair()
{
    float position[2] = {0, 0};
    SetCrossHair(position);
}

inline void ZAutoAim::SetCrossHair(const float* position)
{
    ZGEOM* crossHair = g_pSysInterface->m_engine->GeomRefToPtr(m_crossHair);
    if (crossHair)
    {
        int message = REH2_REGISTER_MESSAGE("SigteCon_CrossHairMode", 297);
        SigteMode data;
        data.mode = SigteMode::Mouse;
        crossHair->SendCommand(message, &data, 0);
        data.mode = SigteMode::FixedPosition;
        data.position[0] = position[0];
        data.position[1] = position[1];
        crossHair->SendCommand(message, &data, 0);
    }
}

inline void ZAutoAim::ScreenPoint(float* result, const float* point)
{
    ZCAMERA* main = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(m_mainCamera));
    ZCAMERA* camera = m_camera;
    if (!camera)
        camera = main;
    // A camera override changes the transform only. Projection still needs main.
    if (main)
    {
        float local[3];
        vcpy(local, point);
        camera->GetLocalPoint(local);
        main->Proj2D(result, local);
    }
}

inline void ZAutoAim::Prepare()
{
}

inline bool ZAutoAim::Save(ZSaveGame* game)
{
    *game << m_mainCamera;
    *game << m_crossHair;
    *game << m_target;
    return true;
}

inline bool ZAutoAim::Load(ZLoadGame* game)
{
    *game >> m_mainCamera;
    *game >> m_crossHair;
    *game >> m_target;
    FindLists();
    return true;
}
