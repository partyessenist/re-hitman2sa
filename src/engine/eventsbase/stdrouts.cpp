#define REH2_OUT_OF_LINE_TIME_SUBTRACTION
#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\stdrouts.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/geomsbase/zgeomfriend.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/zstdlib/zstring.h"
#include "engine/geomsbase/zpicobj.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include "engine/geomsbase/geomcenter.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/timetype_math.inl"
#include "engine/geomsbase/zstdobj.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/texbase.h"
#include "engine/drawing/zprimcontrolbase.h"

#pragma pack(push, 1)
class ZScrollTexture : public CBaseEvent<ZSTDOBJ>
{
public:
    virtual void Init(ZSTDOBJ*, DBREAD&);
    bool GetValues(DBREAD&);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();
    virtual void End();

    struct Axis
    {
        float start;
        float range;
    };

    V2 m_offset;
    V2 m_speed;
    Axis m_u, m_v;
    unsigned int m_texture;
    ZTextureBase* m_scrolling;
    unsigned short m_start, m_stop;

    bool FullRange() const
    {
        return m_u.start == 0.0f && m_v.start == 0.0f && m_u.range == 1.0f && m_v.range == 1.0f;
    }

    void SetScrollSpeed(ZTextureBase* texture) const
    {
        texture->SetMoveSpeedX(m_speed[0]);
        texture->SetMoveSpeedY(m_speed[1]);
    }
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZSTDOBJ_ScrollTexture_ClassInfo(
    "ZSTDOBJ_ScrollTexture", sizeof(ZScrollTexture), 0, "ScrollTexture", "ZSTDOBJ",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZScrollTexture>::AllocOne);

void ZScrollTexture::Init(ZSTDOBJ*, DBREAD& input)
{
    m_scrolling = 0;
    ZTextureBase* texture = 0;
    if (GetValues(input))
        texture = g_pSysInterface->m_renderer->GetTexture(m_texture);
    if (!texture)
    {
        static_cast<char*>(*GetInput());
        static_cast<char*>(m_geom->CalcTotalName(true));
        Remove();
        return;
    }
    if (FullRange())
    {
        SetScrollSpeed(texture);
        m_scrolling = texture;
        Deactivate(EventType::FrameUpdate, false);
    }
}

bool ZScrollTexture::GetValues(DBREAD& input)
{
    char* name = input;
    unsigned int prim = m_geom->m_pBaseGeom->Prim();
    m_texture = g_pSysInterface->m_renderer->m_frame->GetPrimTextureId(
        prim, name);
    if (!m_texture)
        return false;
    m_speed[0] = input;
    m_speed[1] = input;
    m_u.start = input;
    m_v.start = input;
    m_u.range = input;
    m_v.range = input;
    m_u.range -= m_u.start;
    m_v.range -= m_v.start;
    m_offset[0] = 0.0f;
    m_offset[1] = 0.0f;
    m_start = REH2_REGISTER_MESSAGE("MSG_StartAnimation", 132);
    m_stop = REH2_REGISTER_MESSAGE("MSG_StopAnimation", 133);
    return true;
}

bool ZScrollTexture::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    return true;
}

bool ZScrollTexture::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    m_scrolling = 0;
    GetValues(*GetInput());
    return true;
}

void ZScrollTexture::Load2()
{
    ZTextureBase* texture =
        g_pSysInterface->m_renderer->GetTexture(m_texture);
    if (texture && FullRange())
    {
        m_scrolling = texture;
        SetScrollSpeed(texture);
        Deactivate(EventType::FrameUpdate, false);
    }
}

int ZScrollTexture::Command(unsigned short command, void*)
{
    if (command == m_start)
    {
        if (m_scrolling)
        {
            // Command reloads m_scrolling between the two stores.
            m_scrolling->SetMoveSpeedX(m_speed[0]);
            m_scrolling->SetMoveSpeedY(m_speed[1]);
        }
        else
            Activate(EventType::FrameUpdate);
    }
    if (command == m_stop)
    {
        if (m_scrolling)
        {
            m_scrolling->SetMoveSpeedX(0.0f);
            m_scrolling->SetMoveSpeedY(0.0f);
        }
        else
            Deactivate(EventType::FrameUpdate, false);
    }
    return 0;
}

void ZScrollTexture::FrameUpdate()
{
    ZTextureBase* texture =
        g_pSysInterface->m_renderer->GetTexture(m_texture);
    if (texture)
    {
        float u = m_u.start + m_offset[0];
        float v = m_v.start + m_offset[1];
        if (u < 0.0f)
            u += 1.0f;
        if (v < 0.0f)
            v += 1.0f;
        if (u > 1.0f)
            u -= 1.0f;
        if (v > 1.0f)
            v -= 1.0f;
        texture->SetOffsetX(u);
        texture->SetOffsetY(v);
        float frameTime = g_pSysInterface->m_frameDelta;
        m_offset[0] += frameTime * m_speed[0];
        m_offset[1] += frameTime * m_speed[1];
        if (m_u.range != 0.0f)
            m_offset[0] = FloatRemainder(m_offset[0], m_u.range);
        if (m_v.range != 0.0f)
            m_offset[1] = FloatRemainder(m_offset[1], m_v.range);
    }
}

void ZScrollTexture::End()
{
}

#pragma pack(push, 1)
class ZSpin : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();
    virtual void CorrectMatrix(float*);
    virtual void End();
    virtual int Command(unsigned short, void*);

    unsigned short m_start;
    unsigned short m_stop;
    float m_speed[3];
    bool m_stopping;
    bool m_starting;
    bool m_started;
    TIMETYPE m_changeTime;
    float m_cos[3];
    float m_sin[3];
    float m_axis[3];
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_Spin_ClassInfo(
    "ZGEOM_Spin", sizeof(ZSpin), 0, "Spin", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSpin>::AllocOne);

void ZSpin::Init(ZGEOM*, DBREAD& input)
{
    m_speed[0] = input;
    m_speed[1] = input;
    m_speed[2] = input;
    vscalar(m_speed, 0.017453292f);
    if (input.GetType() == DataTag::Long && !static_cast<int>(input))
        Deactivate(EventType::FrameUpdate, false);
    m_stopping = false;
    m_starting = false;
    m_started = false;
    m_start = REH2_REGISTER_MESSAGE("MSG_StartAnimation", 227);
    m_stop = REH2_REGISTER_MESSAGE("MSG_StopAnimation", 228);
    vcpy(m_axis, m_speed);
    vsetlen(m_axis, 1.0f);
    float matrix[9];
    m_geom->m_pBaseGeom->GetMat(matrix);
    vset(m_cos, vdot(m_axis, matrix + 6), vdot(m_axis, matrix + 3),
        vdot(m_axis, matrix));
    for (int i = 0; i < 3; ++i)
    {
        if (fast_fabs(m_cos[i]) < 1.0f)
            m_sin[i] = fast_sqr(1.0f - m_cos[i] * m_cos[i]);
        else
            m_sin[i] = 0.0f;
    }
}

bool ZSpin::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    *game << m_speed;
    *game << m_stopping;
    *game << m_starting;
    *game << m_started;
    *game << m_start;
    *game << m_stop;
    *game << m_changeTime;
    *game << m_cos;
    *game << m_sin;
    *game << m_axis;
    return true;
}

bool ZSpin::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    *game >> m_speed;
    *game >> m_stopping;
    *game >> m_starting;
    *game >> m_started;
    *game >> m_start;
    *game >> m_stop;
    *game >> m_changeTime;
    *game >> m_cos;
    *game >> m_sin;
    *game >> m_axis;
    return true;
}

static inline TIMETYPE ElapsedTime(const TIMETYPE& time)
{
    TIMETYPE result;
    result.secs = g_pSysInterface->m_frameTime.secs - time.secs;
    return result;
}

void ZSpin::FrameUpdate()
{
    float scale = g_pSysInterface->m_frameDelta;
    scale *= 60.0f;
    if (m_stopping)
    {
        TIMETYPE remaining = TIMETYPE(2) - ElapsedTime(m_changeTime);
        if (ElapsedTime(m_changeTime) > TIMETYPE(2))
        {
            m_stopping = false;
            Deactivate(EventType::FrameUpdate, false);
        }
    }
    else if (m_starting)
    {
        if (ElapsedTime(m_changeTime) > TIMETYPE(1))
            m_starting = false;
    }

    float angles[3], matrix[9];
    vscalar(angles, m_speed, scale);
    m_geom->m_pBaseGeom->GetMat(matrix);
    mrot(matrix, angles);
    CorrectMatrix(matrix);
    m_geom->SetMat(matrix);
}

void ZSpin::CorrectMatrix(float* matrix)
{
    int order[3] = {6, 3, 0};
    for (int i = 0; i < 3; ++i)
    {
        float axial[3], perp[3], error[3];
        vscalar(axial, m_axis, m_cos[i]);
        vsub(perp, matrix + order[i], axial);
        float length = vlen(perp);
        if (length > 0.0f)
        {
            vscalar(error, m_axis, vdot(perp, m_axis) / length);
            vsub(perp, error);
        }
        vsetlen(perp, m_sin[i]);
        vadd(matrix + order[i], perp, axial);
    }
    createmat(matrix, matrix, matrix + 3);
}

void ZSpin::End()
{
}

int ZSpin::Command(unsigned short command, void*)
{
    if (command == m_start)
    {
        if (!m_starting && !m_started)
        {
            m_changeTime = g_pSysInterface->m_frameTime;
            m_starting = true;
            m_started = true;
        }
        Activate(EventType::FrameUpdate);
    }
    if (command == m_stop)
    {
        m_stopping = true;
        m_starting = false;
        m_started = false;
        m_changeTime = g_pSysInterface->m_frameTime;
    }
    return 0;
}

// Windows-only registration. The speed names remain provisional.
class CKeyConTimed : public CBaseEvent<ZGEOM>
{
public:
    virtual void FrameUpdate();
};

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_KeyConTimed_ClassInfo(
    "ZGEOM_KeyConTimed", sizeof(CKeyConTimed), 0, "KeyConTimed", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CKeyConTimed>::AllocOne);

static float s_moveSpeed = 3.0f;
static float s_turnSpeed = 1.5f;

void CKeyConTimed::FrameUpdate()
{
    float position[3], matrix[9];
    m_geom->m_pBaseGeom->GetPos(position);
    m_geom->m_pBaseGeom->GetMat(matrix);
    if (s_moveSpeed < 0.01f)
        s_moveSpeed = 0.0f;
    if (s_turnSpeed < 0.01f)
        s_turnSpeed = 0.0f;
    SignedPower(0.4f, 1.0f / (g_pSysInterface->m_frameDelta * 30.0f));
}

#pragma pack(push, 1)
class ZDiscoMove : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void FrameUpdate();
    virtual void End();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    float m_phaseX[3], m_phaseY[3], m_phaseZ[3];
    float m_rateX[3], m_rateY[3], m_rateZ[3];
    float m_amplitude[3];
    bool m_faceMotion;
    unsigned int m_target;
    float m_previous[3];
    float m_origin[3];
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_DiscoMove_ClassInfo(
    "ZGEOM_DiscoMove", sizeof(ZDiscoMove), 0, "DiscoMove", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZDiscoMove>::AllocOne);

void ZDiscoMove::Init(ZGEOM*, DBREAD& input)
{
    m_rateX[0] = static_cast<float>(input) * 0.017453292f;
    m_rateX[1] = static_cast<float>(input) * 0.017453292f;
    m_rateX[2] = 0.0f;
    m_rateY[0] = static_cast<float>(input) * 0.017453292f;
    m_rateY[1] = static_cast<float>(input) * 0.017453292f;
    m_rateY[2] = 0.0f;
    m_rateZ[0] = static_cast<float>(input) * 0.017453292f;
    m_rateZ[1] = static_cast<float>(input) * 0.017453292f;
    m_rateZ[2] = 0.0f;
    m_amplitude[0] = input;
    m_amplitude[1] = input;
    m_amplitude[2] = input;
    int faceMotion = input;
    m_target = input;
    m_faceMotion = faceMotion != 0;
    vset(m_phaseX, 0.0f, 0.0f, 0.0f);
    vset(m_phaseY, 0.0f, 0.0f, 0.0f);
    vset(m_phaseZ, 0.0f, 0.0f, 0.0f);
    vcpy(m_origin, m_geom->m_pBaseGeom->Pos());
    m_previous[0] = m_previous[1] = m_previous[2] = 0.0f;
}

void ZDiscoMove::FrameUpdate()
{
    float scale = g_pSysInterface->m_frameDelta;
    scale *= 10.0f;
    float delta[3][3];
    vscalar(delta[0], m_rateX, scale);
    vscalar(delta[1], m_rateY, scale);
    vscalar(delta[2], m_rateZ, scale);
    v2add(m_phaseX, delta[0]);
    v2add(m_phaseY, delta[1]);
    v2add(m_phaseZ, delta[2]);

    float wave[3], position[3];
    wave[0] = fast_sin(m_phaseX[0]);
    wave[0] += fast_sin(m_phaseX[1]);
    wave[1] = fast_sin(m_phaseY[0]);
    wave[1] += fast_sin(m_phaseY[1]);
    wave[2] = fast_sin(m_phaseZ[0]);
    wave[2] += fast_sin(m_phaseZ[1]);
    vscalar(wave, 0.5f);
    vmul(position, m_amplitude, wave);
    vadd(position, m_origin);
    m_geom->SetPos(position);

    float direction[3];
    float matrix[9];
    float origin[3];
    float center[3];
    if (m_target)
    {
        vset(origin, 0.0f, 0.0f, 0.0f);
        ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(m_target);
        if (target)
        {
            CenterInRoot(center, target);
            m_geom->GetRootPoint(origin);
            vsub(direction, center, position);
            createmat(matrix, direction, 0);
            m_geom->SetRootTM(matrix, position);
        }
    }
    else if (m_faceMotion)
    {
        vsub(direction, position, m_previous);
        vcpy(m_previous, position);
        createmat(matrix, direction, 0);
        m_geom->SetMat(matrix);
    }
}

void ZDiscoMove::End()
{
}

bool ZDiscoMove::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    *game << m_phaseX;
    *game << m_phaseY;
    *game << m_phaseZ;
    *game << m_rateX;
    *game << m_rateY;
    *game << m_rateZ;
    *game << m_amplitude;
    *game << m_faceMotion;
    *game << m_target;
    *game << m_previous;
    *game << m_origin;
    return true;
}

bool ZDiscoMove::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    *game >> m_phaseX;
    *game >> m_phaseY;
    *game >> m_phaseZ;
    *game >> m_rateX;
    *game >> m_rateY;
    *game >> m_rateZ;
    *game >> m_amplitude;
    *game >> m_faceMotion;
    *game >> m_target;
    *game >> m_previous;
    *game >> m_origin;
    return true;
}

class CRegisterSceneVal : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
};

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_RegisterSceneVal_ClassInfo(
    "ZGEOM_RegisterSceneVal", sizeof(CRegisterSceneVal), 0, "RegisterSceneVal", "ZGEOM",
    0, EventType::Init | EventType::End,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CRegisterSceneVal>::AllocOne);

void CRegisterSceneVal::Init(ZGEOM*, DBREAD& input)
{
    ZGEOM* geom = m_geom;
    if (input.GetType() == DataTag::Long && static_cast<int>(input))
        geom = m_geom->Parent();
    const char* name = ZGeomFriend(m_geom).m_pName;
    SetSceneGeomRefAs(name, geom, CCOM_TYPE_INT32);
    Remove();
}

class CRegisterSceneValName : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
};

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_RegisterSceneValName_ClassInfo(
    "ZGEOM_RegisterSceneValName", sizeof(CRegisterSceneValName), 0, "RegisterSceneValName", "ZGEOM",
    0, EventType::Init | EventType::End,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CRegisterSceneValName>::AllocOne);

void CRegisterSceneValName::Init(ZGEOM*, DBREAD& input)
{
    ZGeomFriend owner(m_geom);
    const char* key = owner.m_pName;
    MYSTR name(key);
    if (input.GetType() == DataTag::String)
        name = static_cast<char*>(input);
    SetSceneGeomRefAs(name, m_geom, CCOM_TYPE_INT32);
    Remove();
}

#pragma pack(push, 1)
class CCameraFog : public CBaseEvent<ZPICOBJ>
{
public:
    virtual void Init(ZPICOBJ*, DBREAD&);
    virtual void FrameUpdate();

    unsigned int m_camera;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZPICOBJ_CameraFog_ClassInfo(
    "ZPICOBJ_CameraFog", sizeof(CCameraFog), 0, "CameraFog", "ZPICOBJ",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCameraFog>::AllocOne);

void CCameraFog::Init(ZPICOBJ*, DBREAD& input)
{
    m_camera = static_cast<unsigned int>(input);
}

void CCameraFog::FrameUpdate()
{
    float point[3];
    ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(m_camera);
    if (camera)
    {
        OriginInRoot(point, camera);
        unsigned int color = m_geom->ReadGlobalPixel(point, 0);
        g_pSysInterface->m_engine->GetSceneCom()->SetVal("CameraFogBegin",
            ((color >> 16) & 255) * (1.0f / 255.0f), CCOM_TYPE_FLOAT);
        g_pSysInterface->m_engine->GetSceneCom()->SetVal("CameraFogFull",
            (color & 255) * (1.0f / 255.0f), CCOM_TYPE_FLOAT);
    }
}

#pragma pack(push, 1)
class ZActivateBinoculars : public CBaseEvent<ZGEOM>
{
public:
    virtual int Command(unsigned short, void*);
    virtual void End();
    virtual void Init(ZGEOM*, DBREAD&);

    unsigned short m_setState;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ActivateBinoculars_ClassInfo(
    "ZGEOM_ActivateBinoculars", sizeof(ZActivateBinoculars), 0, "ActivateBinoculars", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZActivateBinoculars>::AllocOne);

void ZActivateBinoculars::Init(ZGEOM*, DBREAD&)
{
    m_setState = REH2_REGISTER_MESSAGE("MSG_ITEMSETSTATE", 719);
}

void ZActivateBinoculars::End()
{
}

int ZActivateBinoculars::Command(unsigned short command, void* data)
{
    if (command == m_setState && data)
    {
        int state;
        static_cast<CCom*>(data)->GetVal("lState", &state);
    }
    return 0;
}
