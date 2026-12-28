#define REH2_OUT_OF_LINE_TIME_SUBTRACTION
#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\zgeomparticle.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zmath_inline.h"
#include "randomtransform_inline.h"
#include "engine/zstdlib/paramparticle.h"
#include "engine/zstdlib/extpolymath_inline.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/geomsextend/ziklnkobj_ground.h"
#include "engine/audio/impactsound_inline.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/timetype_math.inl"

#pragma pack(push, 1)
struct SMatPosSpeed
{
    enum { Request = 0x4004 };

    bool valid;
    V3 velocity;
    V3 angular;
    V3 angularScale;
    V3 position;
    M33 matrix;
};

class ZRequireMatPosSpeed : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual int Command(unsigned short, void*);

    V3 m_rotation;
    V3 m_position;
    V3 m_angular;
    V3 m_angularScale;
    V3 m_velocity;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_RequireMatPosSpeed_ClassInfo(
    "ZGEOM_RequireMatPosSpeed", sizeof(ZRequireMatPosSpeed), 0, "RequireMatPosSpeed", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZRequireMatPosSpeed>::AllocOne);

void ZRequireMatPosSpeed::Init(ZGEOM*, DBREAD& input)
{
    input.GetArray(m_rotation);
    input.GetArray(m_position);
    input.GetArray(m_angular);
    input.GetArray(m_angularScale);
    input.GetArray(m_velocity);
    vscalar(m_angular, 0.01745329252f);
    vscalar(m_rotation, 0.01745329252f);
}

int ZRequireMatPosSpeed::Command(unsigned short command, void* data)
{
    if (command == SMatPosSpeed::Request)
    {
        SMatPosSpeed* result = (SMatPosSpeed*)data;
        result->valid = true;
        m_geom->m_pBaseGeom->GetMatPos(result->matrix, result->position);
        float angles[3], offset[3];
        RandomizeRotation(result->matrix, m_rotation, angles);
        RandomSpread(offset, m_position);
        vmmul(offset, result->matrix);
        vadd(result->position, offset);
        vcpy(result->velocity, m_velocity);
        vcpy(result->angular, m_angular);
        vcpy(result->angularScale, m_angularScale);
    }
    return 0;
}

#pragma pack(push, 1)
class ZGeomParticle : public CBaseEvent<ZGEOM>
{
public:
    ZGeomParticle();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual void FrameUpdate();
    virtual void End();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    ZParamParticle m_particle;
    int m_value;
    V3 m_vector;
    V3 m_position;
    M33 m_matrix;
    float m_lifetime;
    bool m_collide;
    bool m_align;
    V3 m_angular;
    V3 m_angularScale;
    V3 m_velocity;
    V3 m_gravity;
    float m_drag;
    float m_tangentScale;
    float m_bounce;
    TIMETYPE m_started;
    int m_count;
    REF m_contact;
    V3 m_normal;
    bool m_stopped;
    bool m_deleteParent;
    bool m_inactive;
    unsigned int m_wave;
    unsigned short m_activate;
    unsigned int m_soundSet;
    V3 m_initialVelocity;
    V3 m_initialGravity;
    bool m_random;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_GeomParticle_ClassInfo(
    "ZGEOM_GeomParticle", sizeof(ZGeomParticle), 0, "GeomParticle", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZGeomParticle>::AllocOne);

ZGeomParticle::ZGeomParticle()
{
    m_activate = REH2_REGISTER_MESSAGE("Activate", 82);
}

void ZGeomParticle::Init(ZGEOM*, DBREAD& input)
{
    m_wave = 0;
    m_soundSet = 0;
    m_deleteParent = false;
    m_random = false;
    if (!input.IsValid())
    {
        m_lifetime = 0.0f;
        m_collide = false;
        m_align = false;
        vset(m_initialVelocity, 0.0f, 500.0f, 0.0f);
        vset(m_initialGravity, 0.0f, -500.0f, 0.0f);
        m_drag = 1.0f;
        m_tangentScale = 1.0f;
        m_bounce = 1.0f;
        m_count = 1;
    }
    else
    {
        m_lifetime = input;
        m_collide = (int)input != 0;
        m_align = (int)input != 0;
        input.GetArray(m_initialVelocity);
        input.GetArray(m_initialGravity);
        m_drag = input;
        m_tangentScale = input;
        m_bounce = input;
        m_count = input;
        if (m_tangentScale > 1.0f)
            m_tangentScale = 1.0f;
        m_wave = input;
        m_deleteParent = (int)input != 0;
        m_random = (int)input != 0;
        if (input.GetType() == DataTag::Long)
            m_inactive = (int)input != 0;
        if (input.GetType() == DataTag::SndRef)
            m_soundSet = input;
    }
    vcpy(m_velocity, m_initialVelocity);
    if (m_random)
    {
        float angles[3];
        vrand(angles);
        vscalar(angles, 3.14159265f);
        vrot(m_velocity, angles);
    }
    m_geom->m_pBaseGeom->GetMatPos(m_matrix, m_position);
    vset(m_angular, 0.0f, 0.0f, 0.0f);
    vset(m_angularScale, 0.0f, 0.0f, 0.0f);
    m_started = g_pSysInterface->m_frameTime;
    m_stopped = false;
    m_contact = 0;
}

void ZGeomParticle::Init2()
{
    vcpy(m_velocity, m_initialVelocity);
    vcpy(m_gravity, m_initialGravity);
    SMatPosSpeed request;
    request.valid = false;
    m_geom->SendCommand(SMatPosSpeed::Request, &request, 0);
    float matrix[9], position[3];
    m_geom->GetRootTM(matrix, position);
    if (request.valid)
    {
        vcpy(m_velocity, request.velocity);
        vcpy(m_angular, request.angular);
        vcpy(m_angularScale, request.angularScale);
        vcpy(position, request.position);
        mcpy(matrix, request.matrix);
        m_geom->Parent()->GetRootMatPos(matrix, position);
        m_geom->SetRootTM(matrix, position);
    }
    vmmul(m_velocity, matrix);
    m_particle.Init(position, m_velocity, m_gravity, m_drag, m_started.secs / 1024.0f);
}

bool ZGeomParticle::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_value;
    *game << m_vector;
    *game << m_lifetime;
    *game << m_collide;
    *game << m_align;
    *game << m_angular;
    *game << m_angularScale;
    *game << m_velocity;
    *game << m_gravity;
    *game << m_drag;
    *game << m_tangentScale;
    *game << m_bounce;
    *game << m_started;
    *game << m_count;
    *game << m_contact;
    *game << m_normal;
    *game << m_stopped;
    *game << m_deleteParent;
    *game << m_inactive;
    *game << m_wave;
    *game << m_random;
    *game << m_initialVelocity;
    *game << m_initialGravity;
    *game << m_soundSet;
    *game << m_matrix;
    *game << m_position;
    m_particle.Save(game);
    return true;
}

bool ZGeomParticle::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> m_value;
    *game >> m_vector;
    *game >> m_lifetime;
    *game >> m_collide;
    *game >> m_align;
    *game >> m_angular;
    *game >> m_angularScale;
    *game >> m_velocity;
    *game >> m_gravity;
    *game >> m_drag;
    *game >> m_tangentScale;
    *game >> m_bounce;
    *game >> m_started;
    *game >> m_count;
    *game >> m_contact;
    *game >> m_normal;
    *game >> m_stopped;
    *game >> m_deleteParent;
    *game >> m_inactive;
    *game >> m_wave;
    *game >> m_random;
    *game >> m_initialVelocity;
    *game >> m_initialGravity;
    *game >> m_soundSet;
    *game >> m_matrix;
    *game >> m_position;
    m_particle.Load(game);
    return true;
}

int ZGeomParticle::Command(unsigned short command, void* data)
{
    if (command == m_activate)
    {
        m_stopped = false;
        vcpy(m_velocity, m_initialVelocity);
        vcpy(m_gravity, m_initialGravity);
        m_started = g_pSysInterface->m_frameTime;
        float position[3], velocity[3];
        vset(position, 0.0f, 0.0f, 0.0f);
        if (!data)
            m_geom->SetMatPos(m_matrix, m_position);
        m_geom->GetRootPoint(position);
        vcpy(velocity, m_velocity);
        m_geom->GetRootVect(velocity);
        m_particle.Init(position, velocity, m_gravity, m_drag, m_started.secs / 1024.0f);
    }
    return 0;
}

// Passing the contact stamp by value preserves the x87 ordering of both sliding-contact dots.
static inline float RestartSeconds(TIMETYPE stamp)
{
    return AsSeconds(stamp);
}

void ZGeomParticle::FrameUpdate()
{
    float time = AsSeconds(g_pSysInterface->m_frameTime);
    if (m_started.secs == TIMETYPE(time).secs)
        return;
    if (m_lifetime != 0.0f && (m_started + m_lifetime).secs < TIMETYPE(time).secs)
    {
        if (m_deleteParent && ((ZGROUP*)m_geom->Parent())->m_count == 1)
            delete m_geom->Parent();
        else if (m_inactive)
            m_geom->MakeInactive();
        else
            delete m_geom;
        return;
    }
    if (m_stopped)
        return;
    float matrix[9], position[3], next[3];
    m_geom->GetRootTM(matrix, position);
    TIMETYPE last = g_pSysInterface->m_preFrameTime;
    if (!VectorIsZero(m_angular))
    {
        vmul(m_angular, m_angularScale);
        mrot(matrix, m_angular);
    }

    if (!m_collide)
    {
        if (!m_align)
            m_particle.GetPos(next, time);
        else
        {
            float velocity[3];
            m_particle.GetPosVel(next, velocity, time);
            float amount = vnorm(velocity) * 0.05f;
            TIMETYPE(time) - last;
            if (amount > 1.0f)
                amount = 1.0f;
            vneg(velocity);
            vpul(velocity, matrix, velocity, amount);
            createmat(matrix, velocity, matrix + 3);
        }
    }
    else
    {
        unsigned int wave = m_wave;
        unsigned int soundSet = m_soundSet;
        int count = m_count;
        unsigned int control = m_geom->m_pBaseGeom->Control();
        m_geom->m_pBaseGeom->SetControl(0, GeomCollision::Background);
        for (;;)
        {
            if (!m_align)
                m_particle.GetPos(next, time);
            else
            {
                float velocity[3];
                m_particle.GetPosVel(next, velocity, time);
                float amount = vnorm(velocity) * 0.05f;
                TIMETYPE(time) - last;
                if (amount > 1.0f)
                    amount = 1.0f;
                vneg(velocity);
                vpul(velocity, matrix, velocity, amount);
                createmat(matrix, velocity, matrix + 3);
            }
            COLI collision;
            collision.m_bBothSides = false;
            bool sliding = false;

            float normal[3], projected[3];
            if (m_contact && g_pSysInterface->m_engine->GeomRefToBasePtr(m_contact))
            {
                float delta[3];
                vcpy(normal, m_normal);
                vsub(delta, next, position);
                float dot = vdot(delta, normal);
                if (dot < 0.0f)
                {
                    vscalar(projected, normal, dot);
                    vsub(delta, projected);
                    if (vlen2(delta) < 0.001f)
                    {
                        m_stopped = true;
                        vcpy(next, position);
                        break;
                    }
                    vaddscalar(delta, normal, 0.001f);
                    vadd(next, position, delta);
                    sliding = true;
                }
                else
                    m_contact = 0;
            }

            vcpy(collision.lp, position);
            vsub(collision.ln, next, position);
            if (!g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
                    &collision, GT_StdObjs, GeomCollision::Background, GeomType::StdObj, true, false))
            {
                if (sliding)
                    m_particle.Init(next, m_velocity, m_gravity, m_drag, time);
                break;
            }
            ZBaseGeom* hit = g_pSysInterface->m_engine->GeomRefToBasePtr(collision.ColiRef);
            m_contact = collision.ColiRef;

            collision.Normal(normal);
            hit->GetRootVect(normal);
            vcpy(m_normal, normal);
            TIMETYPE elapsed(time);
            elapsed.secs -= last.secs;
            last = last + MultiplyTime(elapsed, TIMETYPE(collision.t));
            m_particle.GetVel(m_velocity, RestartSeconds(last));
            float dot = vdot(normal, m_velocity);
            vcpy(position, collision.cp);
            vaddscalar(position, normal, 0.001f);
            vscalar(projected, normal, dot);
            vsub(m_velocity, projected);
            vscalar(m_velocity, m_tangentScale);
            vscalar(projected, m_bounce);
            vneg(projected);
            vadd(m_velocity, projected);
            float level = (vlen(m_velocity) - 5.0f) * 0.05f;
            if (level < 0.0f)
                level = 0.0f;
            else if (level > 1.0f)
                level = 1.0f;
            if (wave && level != 0.0f)
            {
                SREF ref = hit->GetOwnerRoom()->AddSound3d(matrix, collision.cp, wave, 0, 0, 0);
                ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
                if (sound)
                {
                    sound->m_level = level * 0.7;
                    REH2_SET_IMPACT_PITCH(sound, 40.0f, 374);
                }
                wave = 0;
            }
            else if (soundSet && level != 0.0f)
            {
                unsigned int prim = g_pSysInterface->m_renderer->m_collision->GetPrimFromStripUniqueId(&collision.m_HitCache);
                ZTextureBase* texture = g_pSysInterface->m_renderer->m_frame->GetTextureFromPrim(prim);
                ZMaterialDesc* material = 0;
                if (texture)
                    material = g_pSysInterface->m_engine->GetMaterialDesc(texture->GetTextureTypeId());
                ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(collision.ColiRef);
                if (geom)
                {
                    if (geom->Parent() && g_pSysInterface->m_sound)
                    {
                        int key = material ? material->m_groundMaterial :
                            g_pSysInterface->m_sound->FindMaterial("default");
                        int mapped = g_pSysInterface->m_sound->GetMapping(soundSet, key);
                        SREF ref = hit->GetOwnerRoom()->AddSound3d(matrix, collision.cp, mapped, 0, 0, 0);
                        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
                        if (sound)
                        {
                            sound->m_level = level * 0.7;
                            REH2_SET_IMPACT_PITCH(sound, 40.0f, 404);
                        }
                    }
                    soundSet = 0;
                }
            }

            vaddscalar(m_velocity, normal, 0.001f);
            if (collision.t > 0.99f || !--count)
            {
                vcpy(next, position);
                m_particle.Init(position, m_velocity, m_gravity, m_drag, time);
                break;
            }
            m_particle.Init(position, m_velocity, m_gravity, m_drag, RestartSeconds(last));
        }
        m_geom->m_pBaseGeom->SetControl(control, ~control);
    }
    m_geom->SetRootTM(matrix, next);
}

void ZGeomParticle::End()
{
}
