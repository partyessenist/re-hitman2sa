#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\Boid.cpp"

#include "engine/geomsbase/eventtype.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "Boid.h"

#include "engine/geomsbase/zlist.h"
#include "engine/zstdlib/reftab.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"

#include "engine/audio/soundset_inline.h"
#include "engine/audio/soundevent.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/geomsextend/hitinfo.h"
#include "engine/geomsextend/zactor_hit.h"
#include "engine/geomsextend/zactor_sound.h"
#include "engine/geomsextend/zplayer_inline.h"

__declspec(dllexport) ZGEOMCLASSINFO ZBoid_ClassInfo("ZBoid", sizeof(ZBoid), "ZLNKOBJ", 0x200fa0,
    0, 0, ZGEOMAllocator<ZBoid>::AllocOne);

ZBoid::ZBoid(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZLNKOBJ(info, name, base)
{
    m_radius = 30.0f;
    SetVisionRangeAndAngle(400.0f, 270.0f);
    m_usePriorities = false;
    m_minForce = 0.0f;
    m_wanderAngle = 0.0f;
    m_wanderSide = 0.0f;
    m_banking = false;
    m_bank = 0.0f;
    m_previousBank = 0.0f;
    m_flee = 0;
    m_wander = 0;
    m_separation = 0;
    m_cohesion = 0;
    m_allignment = 0;
    m_fall = 0;
    m_stayInBox = 0;
    m_follow = 0;
    m_seekWeight = 0;
    m_allignUp = 0;
    m_avoidActor = 0;
    m_collisionAvoidance = 0;
    m_unknown_0285 = 0;
    m_unknown_0299 = 0;
    m_activeCount = 0;
    m_totalWeight = 0;
    m_updateLocalSpace = true;
    m_wanderForward = 100.0f;
    m_minSpeed = 50.0f;
    m_wanderRadius = 50.0f;
    SetForceConstraint(1.0f, 1.0f, 1.0f);
    vset(m_force, 0.0f, 0.0f, 0.0f);
    vset(m_fallVector, 0.0f, 0.0f, 0.0f);
    vset(m_smoothedForce, 0.0f, 0.0f, 0.0f);
    m_blood = &m_entity;
    m_constantForce = false;
}

void ZBoid::CopyDataBlock(DBLK* block)
{
    ZLNKOBJ::CopyDataBlock(block);
    block->Get(&m_speed, 1);
    block->Get(&m_maxSpeed, 1);
    block->Get(&m_maxForce, 1);
    block->Get(&m_mass, 1);
    block->Get(&m_flockRef, 1);
    if (block->GetType() == DataTag::SndRef)
        block->Get(&m_soundSet, 1);
    else
        m_soundSet = 0;
    block->NextBlock();
}

void ZBoid::ClassInit()
{
    CallEvents(EventType::Init, 0, 0, 0);
    ZLNKOBJ::ClassInit();
}

void ZBoid::ClassInit2()
{
    ZLNKOBJ::ClassInit2();
    EnableClassCall(EventType::FrameUpdate, 0);
    if (g_pSysInterface->m_sound)
        g_pSysInterface->m_sound->ActorRegister(this);
    m_flock = static_cast<ZLIST*>(g_pSysInterface->m_engine->GeomRefToPtr(m_flockRef));
    int count = m_flock->m_refs->Count();
    for (int i = 0; i < count; ++i)
    {
        if (g_pSysInterface->m_engine->GeomRefToPtr(m_flock->m_refs->GetRefNr(i)) == this)
        {
            m_flockIndex = i;
            i = count;
        }
    }
    m_geometry = Parent();
    m_geometry->GetRootTM(m_matrix, m_position);
    vcpy(m_previousPosition, m_position);
    m_flockEnabled = 1;
    vset(m_boxForce, 0.0f, 0.0f, 0.0f);
    vcpy(m_velocity, m_matrix);
    vneg(m_velocity);
    vcpy(m_direction, m_velocity);
    vsetlen(m_velocity, m_speed);
}

bool ZBoid::Save(ZSaveGame* game)
{
    if (!ZLNKOBJ::Save(game))
        return false;

    *game << m_speed;
    *game << m_minSpeed;
    *game << m_maxSpeed;
    *game << m_minForce;
    *game << m_maxForce;
    *game << m_mass;
    *game << m_flockRef;
    *game << m_soundSet;
    *game << m_updateLocalSpace;
    *game << m_usePriorities;

    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_flock);
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_geometry);
    *game << m_flockEnabled;
    *game << m_flockIndex;
    *game << m_position;
    *game << m_previousPosition;
    *game << m_matrix;

    *game << m_radius;
    *game << m_velocity;
    *game << m_direction;
    *game << m_steering;
    *game << m_smoothedForce;
    *game << m_constraint;
    *game << m_force;

    *game << m_constantForce;
    *game << m_banking;
    *game << m_bank;
    *game << m_previousBank;
    *game << m_activeCount;
    *game << m_totalWeight;

    *game << m_visionRange;
    *game << m_visionAngle;
    *game << m_visionCos;

    *game << m_seekWeight;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_seekTarget);

    *game << m_flee;
    *game << m_fleeRange;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_fleeTarget);
    *game << m_wander;
    *game << m_wanderAngle;
    *game << m_wanderJitter;
    *game << m_wanderRadius;
    *game << m_wanderForward;
    *game << m_wanderSide;
    *game << m_separation;
    *game << m_separationRange;
    *game << m_cohesion;
    *game << m_allignment;

    *game << m_allignUp;
    *game << m_allignUpVector;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_avoidActorTarget);
    *game << m_avoidActor;
    *game << m_collisionAvoidance;

    *game << m_fall;
    *game << m_fallVector;

    *game << m_unknown_0285;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_unknown_0289);
    *game << m_unknown_028d;
    *game << m_unknown_0299;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_unknown_029d);
    *game << m_unknown_02a1;
    *game << m_unknown_02a5;

    *game << m_stayInBox;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_box);
    *game << m_boxSize;
    *game << m_boxForce;

    *game << m_follow;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_waypoints);
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_waypoint);
    *game << m_waypointRange;
    *game << m_waypointMode;
    *game << m_waypointIndex;
    *game << m_waypointStep;
    *game << m_waypointCount;
    return true;
}

bool ZBoid::Load(ZLoadGame* game)
{
    if (!ZLNKOBJ::Load(game))
        return false;
    unsigned int ref;

    *game >> m_speed;
    *game >> m_minSpeed;
    *game >> m_maxSpeed;
    *game >> m_minForce;
    *game >> m_maxForce;
    *game >> m_mass;
    *game >> m_flockRef;
    *game >> m_soundSet;
    *game >> m_updateLocalSpace;
    *game >> m_usePriorities;

    *game >> ref;
    m_flock = static_cast<ZLIST*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *game >> ref;
    m_geometry = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    unsigned int flockEnabled;
    *game >> flockEnabled;
    m_flockEnabled = flockEnabled;
    *game >> m_flockIndex;
    *game >> m_position;
    *game >> m_previousPosition;
    *game >> m_matrix;

    *game >> m_radius;
    *game >> m_velocity;
    *game >> m_direction;
    *game >> m_steering;
    *game >> m_smoothedForce;
    *game >> m_constraint;
    *game >> m_force;

    *game >> m_constantForce;
    *game >> m_banking;
    *game >> m_bank;
    *game >> m_previousBank;
    *game >> m_activeCount;
    *game >> m_totalWeight;

    *game >> m_visionRange;
    *game >> m_visionAngle;
    *game >> m_visionCos;

    *game >> m_seekWeight;
    *game >> ref;
    m_seekTarget = g_pSysInterface->m_engine->GeomRefToPtr(ref);

    *game >> m_flee;
    *game >> m_fleeRange;
    *game >> ref;
    m_fleeTarget = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *game >> m_wander;
    *game >> m_wanderAngle;
    *game >> m_wanderJitter;
    *game >> m_wanderRadius;
    *game >> m_wanderForward;
    *game >> m_wanderSide;
    *game >> m_separation;
    *game >> m_separationRange;
    *game >> m_cohesion;
    *game >> m_allignment;

    *game >> m_allignUp;
    *game >> m_allignUpVector;
    *game >> ref;
    m_avoidActorTarget = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *game >> m_avoidActor;
    *game >> m_collisionAvoidance;

    *game >> m_fall;
    *game >> m_fallVector;

    *game >> m_unknown_0285;
    *game >> ref;
    m_unknown_0289 = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *game >> m_unknown_028d;
    *game >> m_unknown_0299;
    *game >> ref;
    m_unknown_029d = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *game >> m_unknown_02a1;
    *game >> m_unknown_02a5;

    *game >> m_stayInBox;
    *game >> ref;
    m_box = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *game >> m_boxSize;
    *game >> m_boxForce;

    *game >> m_follow;
    *game >> ref;
    m_waypoints = static_cast<ZLIST*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *game >> ref;
    m_waypoint = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *game >> m_waypointRange;
    *game >> m_waypointMode;
    *game >> m_waypointIndex;
    *game >> m_waypointStep;
    *game >> m_waypointCount;
    return true;
}

void ZBoid::DisableBoid()
{
    DisableAllBehaviors();
    DisableClassCall(EventType::FrameUpdate);
    m_flockEnabled = 0;
}

void ZBoid::DisableAllBehaviors()
{
    m_seekWeight = 0;
    m_flee = 0;
    m_wander = 0;
    m_separation = 0;
    m_cohesion = 0;
    m_allignment = 0;
    m_allignUp = 0;
    m_avoidActor = 0;
    m_collisionAvoidance = 0;
    m_stayInBox = 0;
    m_fall = 0;
    m_follow = 0;
    m_activeCount = 0;
    m_totalWeight = 0;
    SetForceConstraint(1.0f, 1.0f, 1.0f);
    ApplyConstantForce(0.0f, 0.0f, 0.0f, false);
}

void ZBoid::EnableFlee(unsigned int ref, float range, int weight)
{
    if (weight)
    {
        BeginBehavior(m_flee);
        m_totalWeight += weight;
        m_flee = weight;
        m_fleeRange = range;
        m_fleeTarget = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    }
    else
    {
        DisableBehavior(m_flee);
        m_flee = 0;
        m_fleeTarget = 0;
    }
}

void ZBoid::EnableWander2D(float jitter, float radius, float side, float forward, int weight)
{
    if (weight)
    {
        BeginBehavior(m_wander);
        m_totalWeight += weight;
        m_wander = weight;
        m_wanderRadius = radius;
        m_wanderJitter = jitter;
        m_wanderSide = side;
        m_wanderForward = forward;
    }
    else
    {
        DisableBehavior(m_wander);
        m_wander = 0;
    }
}

void ZBoid::EnableSeparation(float range, int weight)
{
    if (weight)
    {
        BeginBehavior(m_separation);
        m_totalWeight += weight;
        m_separation = weight;
        m_separationRange = range;
    }
    else
    {
        DisableBehavior(m_separation);
        m_separation = 0;
    }
}

void ZBoid::EnableCohesion(int weight)
{
    if (weight)
    {
        BeginBehavior(m_cohesion);
        m_totalWeight += weight;
        m_cohesion = weight;
    }
    else
    {
        DisableBehavior(m_cohesion);
        m_cohesion = 0;
    }
}

void ZBoid::EnableAllignment(int weight)
{
    if (weight)
    {
        BeginBehavior(m_allignment);
        m_totalWeight += weight;
        m_allignment = weight;
    }
    else
    {
        DisableBehavior(m_allignment);
        m_allignment = 0;
    }
}

void ZBoid::EnableFall(float x, float y, float z, int weight)
{
    if (weight)
    {
        BeginBehavior(m_fall);
        vset(m_fallVector, x, y, z);
        m_totalWeight += weight;
        m_fall = weight;
    }
    else
    {
        DisableBehavior(m_fall);
        m_fall = 0;
    }
}

void ZBoid::EnableStayInBox(unsigned int ref, int weight)
{
    if (weight)
    {
        BeginBehavior(m_stayInBox);
        m_totalWeight += weight;
        m_stayInBox = weight;
        m_box = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        vcpy(m_boxSize, m_box->m_pBaseGeom->Size());
    }
    else
    {
        DisableBehavior(m_stayInBox);
        m_stayInBox = 0;
        m_box = 0;
        vset(m_boxSize, 0.0f, 0.0f, 0.0f);
    }
}

inline void ZBoid::ResolveWaypoint()
{
    m_waypoint = g_pSysInterface->m_engine->GeomRefToPtr(
        m_waypoints->m_refs->GetRefNr(m_waypointIndex));
}

void ZBoid::EnableFollowWaypoints(unsigned int ref, float range, int mode, int weight)
{
    if (weight)
    {
        BeginBehavior(m_follow);
        m_totalWeight += weight;
        m_follow = weight;
        m_waypoints = static_cast<ZLIST*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        m_waypointIndex = 0;
        m_waypointRange = range;
        m_waypointMode = mode;
        m_waypointStep = 1;
        m_waypointCount = m_waypoints->m_refs->Count();
        if (m_waypointCount > 0)
            ResolveWaypoint();
        else
        {
            // Roll back the new weight but retain the empty waypoint list.
            --m_activeCount;
            m_totalWeight -= m_follow;
            m_follow = 0;
        }
    }
    else
    {
        DisableBehavior(m_follow);
        m_waypoints = 0;
        m_follow = 0;
    }
}

void ZBoid::ProcessProjectileHit(SHitInfo* info)
{
    ActorHit hit;
    hit.source = info->source;
    GetLocalPoint(info->collision->cp);
    int bone = GetBoneFromPoint(info->collision->cp);
    vcpy(hit.point, info->collision->cp);
    vcpy(hit.direction, info->collision->ln);
    hit.damage = 10;
    hit.type = 0x2fa;
    hit.SetPart(bone);
    hit.animation = "";

    struct
    {
        const char* name;
        ActorHit hit;
    } event;
    event.hit = hit;
    event.name = "HM2_ProjectileHit";
    SendCommand(REH2_REGISTER_MESSAGE("ScriptEvent", 934), &event, 0);
}

void ZBoid::OnSound(REFTAB* sounds)
{
    ActorSoundMessage message;

    if (!sounds)
        return;
    RefRun it;
    sounds->RunInitNxtRef(&it);
    CEVENTCONTROLLER::Notification* sound;
    while ((sound = reinterpret_cast<CEVENTCONTROLLER::Notification*>(sounds->RunNxtRefPtr(&it))) != 0)
    {
        MYSTR name;
        ZGEOM* source = g_pSysInterface->m_engine->GeomRefToPtr(sound->source);
        if (source == this)
            continue;
        switch (sound->type)
        {
        case SoundEvent::Shot:
            name = "Msg_Sound_Shot";
            break;
        case SoundEvent::Empty:
            name = "Msg_Sound_Empty";
            break;
        case SoundEvent::Die:
            name = "Msg_Sound_Die";
            break;
        case SoundEvent::Pain:
            name = "Msg_Sound_Pain";
            break;
        case SoundEvent::FootStep:
            name = "Msg_Sound_FootStep";
            if (sound->distance > 700.0f)
                continue;
            if (SuppressesFootsteps(source))
                continue;
            break;
        case SoundEvent::Door:
            name = "Msg_Sound_Door";
            if (sound->distance > 1000.0f)
                continue;
            break;
        case SoundEvent::Impact:
            name = "Msg_Sound_Impact";
            if (sound->distance > 1500.0f)
                continue;
            break;
        case SoundEvent::Strangulated:
            name = "Msg_Sound_Strangulated";
            if (sound->distance > 700.0f)
                continue;
            break;
        case SoundEvent::SilentShot:
            name = "Msg_Sound_SilentShot";
            if (sound->distance > 700.0f)
                continue;
            break;
        case SoundEvent::SilentShot10:
            name = "Msg_Sound_SilentShot";
            if (sound->distance > 700.0f)
                continue;
            // Type 10 falls through to the same early return as an unknown type.
        default:
            return;
        }
        message.Set(sound);
        ScriptCommand(REH2_REGISTER_MESSAGE(name, 1029), &message);
    }
}

int ZBoid::ClassCommand(unsigned short command, void* data)
{
    if (command == REH2_REGISTER_MESSAGE("ProjectileHit", 1037))
        ProcessProjectileHit(static_cast<SHitInfo*>(data));
    else if (command == REH2_REGISTER_MESSAGE("Msg_SoundEvent", 1041))
        OnSound(static_cast<REFTAB*>(data));
    return ZLNKOBJ::ClassCommand(command, data);
}

void ZBoid::ClassFrameUpdate()
{
    ZLNKOBJ::ClassFrameUpdate();
    if (!m_activeCount && !m_constantForce)
        return;

    m_geometry->m_pBaseGeom->GetMat(m_matrix);
    m_geometry->m_pBaseGeom->GetPos(m_position);
    vcpy(m_steering, m_force);
    if (m_stayInBox)
    {
        vadd(m_steering, m_boxForce);
        StayInBox(m_steering);
    }
    if (m_flee)
        Flee(m_steering);
    if (m_wander)
        Wander2D(m_steering);
    if (m_separation)
        Separation(m_steering);
    if (m_cohesion)
        Cohesion(m_steering);
    if (m_allignment)
        Allignment(m_steering);
    if (m_fall)
        Fall(m_steering);
    if (m_follow)
        FollowWaypoints(m_steering);

    vmul(m_steering, m_constraint);
    if (!m_usePriorities)
        Truncate(m_steering, m_minForce, m_maxForce);
    float time = g_pSysInterface->m_frameDelta;
    vcpy(m_previousPosition, m_position);
    UpdatePosVel(m_position, m_velocity, m_steering, time);
    m_geometry->SetPos(m_position);
    if (m_updateLocalSpace && (m_activeCount || m_constantForce))
    {
        vneg(m_direction);
        UpdateLocalSpace(m_matrix, m_direction, m_steering);
        vneg(m_direction);
        m_geometry->SetMat(m_matrix);
    }
    vscalar(m_smoothedForce, 0.5f);
    vscalar(m_steering, 0.5f);
    vadd(m_smoothedForce, m_steering);
}

void ZBoid::SetPos(float x, float y, float z)
{
    float matrix[9], position[3];
    m_geometry->GetRootTM(matrix, position);
    vset(position, x, y, z);
    m_geometry->SetRootTM(matrix, position);
    vcpy(m_position, position);
}

void ZBoid::Truncate(float* v, float low, float high)
{
    float len = vlen(v);
    if (len > high)
        vsetlen(v, high);
    if (len < low)
        vsetlen(v, low);
}

void ZBoid::TruncatePrioForce(float* v, int priority)
{
    float len = vlen(v);
    // Both targets divide the integer priority before converting to float.
    float ratio = priority / m_totalWeight;
    float high = m_maxForce * ratio;
    float low = m_minForce * ratio;
    if (len > high)
        vsetlen(v, high);
    else if (len < low)
        vsetlen(v, low);
}

void ZBoid::UpdatePosVel(float* position, float* velocity, float* force, float time)
{
    float step[3], change[3];
    vcpy(step, velocity);
    vscalar(step, time);
    vadd(position, step);
    if (vdot(force, m_smoothedForce) < 0.0f)
    {
        float total[3];
        vadd(total, force, m_smoothedForce);
        vcpy(change, total);
    }
    else
        vcpy(change, force);
    vscalar(change, time / m_mass);
    vadd(velocity, change);
    Truncate(velocity, m_minSpeed, m_maxSpeed);
    vcpy(m_direction, velocity);
    m_speed = vnorm(m_direction);
}

void ZBoid::UpdateLocalSpace(float* matrix, float* direction, float* force)
{
    createmat(matrix, direction, 0);
    if (m_banking)
    {
        vnorm(force);
        float bank = vdot(matrix + 6, force);
        float amount = (m_bank + m_previousBank + bank) / 3.0f;
        m_previousBank = m_bank;
        m_bank = bank;
        float offset[3];
        vcpy(offset, matrix + 6);
        vscalar(offset, amount);
        vadd(matrix + 3, offset);
        vnorm(matrix + 3);
        vcross(matrix + 6, matrix + 3, matrix);
    }
}

void ZBoid::SetUpVector(float x, float y, float z)
{
    vset(m_matrix + 3, x, y, z);
    vnorm(m_matrix + 3);
    vcross(m_matrix + 6, m_matrix + 3, m_matrix);
    vnorm(m_matrix + 6);
    vcross(m_matrix, m_matrix + 6, m_matrix + 3);
    m_geometry->SetMat(m_matrix);
}

bool ZBoid::IsVisible(float* position)
{
    float delta[3];
    vsub(delta, position, m_position);
    float distance = vnorm(delta);
    if (distance < m_visionRange && vdot(delta, m_direction) > m_visionCos)
        return true;
    return false;
}

float ZBoid::IsVisibleV(float* delta)
{
    float distance = vnorm(delta);
    if (distance < m_visionRange && vdot(delta, m_direction) > m_visionCos)
        return distance;
    return 0.0f;
}

void ZBoid::ShootIntoGround()
{
    COLI hit;
    hit.m_bBothSides = false;
    vcpy(hit.lp, m_geometry->m_pBaseGeom->Pos());
    hit.lp[1] += 100.0;
    vset(hit.ln, 0.0f, -1.0f, 0.0f);
    vscalar(hit.ln, 200.0f);
    if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &hit, GT_StdObjs, GeomCollision::Background, -1, true, false))
    {
        vcpy(m_position, hit.cp);
        m_geometry->SetPos(m_position);
        SetUpVector(0, 1, 0);
    }
}

int ZBoid::PlayBoidSound(const char* name, int pitch)
{
    if (g_pSysInterface->m_sound)
    {
        int wave = FindSoundSetMember(m_soundSet, name);
        if (wave)
        {
            unsigned int ref = static_cast<ZGROUP*>(Parent())->AddSound3d(
                m_pBaseGeom->Mat(), m_pBaseGeom->Pos(), wave, 0, 0, 0);
            if (ref)
            {
                ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
                if (sound)
                    sound->SetPitch(pitch);
            }
            return ref;
        }
    }
    return 0;
}

int ZBoid::GetBoidSoundSet()
{
    if (g_pSysInterface->m_sound)
        return m_soundSet;
    return 0;
}

inline ZBoid* ZBoid::FlockNeighbor(int index)
{
    ZBoid* boid = static_cast<ZBoid*>(g_pSysInterface->m_engine->GeomRefToPtr(
        m_flock->m_refs->GetRefNr(index)));
    return boid == this || !boid->m_flockEnabled ? 0 : boid;
}

bool ZBoid::Separation(float* force)
{
    bool found = false;
    int count = m_flock->m_refs->Count();
    float separation[3] = { 0, 0, 0 };
    float position[3], delta[3];
    for (int i = 0; i < count; ++i)
    {
        ZBoid* boid = FlockNeighbor(i);
        if (!boid)
            continue;
        ZGEOM* parent = boid->Parent();
        parent->m_pBaseGeom->GetPos(position);
        vsub(delta, position, m_position);
        float distance = IsVisibleV(delta);
        float range = m_separationRange;
        range += boid->m_radius;
        range += m_radius;
        if (distance && distance < range)
        {
            vscalar(delta, (range / distance - 1.0) * 100.0);
            vadd(separation, delta);
            found = true;
        }
    }
    // The Windows loop also computes the displaced position before limiting the force.
    vsub(position, m_position, separation);
    if (m_usePriorities)
        TruncatePrioForce(separation, m_separation);
    vsub(force, separation);
    return found;
}

bool ZBoid::Allignment(float* force)
{
    bool found = false;
    int count = m_flock->m_refs->Count();
    float average[3] = { 0, 0, 0 };
    int visible = 0;
    for (int i = 0; i < count; ++i)
    {
        ZBoid* boid = FlockNeighbor(i);
        if (!boid)
            continue;
        float position[3], delta[3];
        ZGEOM* parent = boid->Parent();
        parent->m_pBaseGeom->GetPos(position);
        vsub(delta, position, m_position);
        if (IsVisibleV(delta))
        {
            vadd(average, boid->m_direction);
            ++visible;
            found = true;
        }
    }
    if (visible)
    {
        vscalar(average, 1.0f / visible);
        vsub(average, m_direction);
        vscalar(average, 10.0f);
        if (m_usePriorities)
            TruncatePrioForce(average, m_allignment);
        vadd(force, average);
    }
    return found;
}

bool ZBoid::Cohesion(float* force)
{
    bool found = false;
    int count = m_flock->m_refs->Count();
    float average[3] = { 0, 0, 0 };
    float delta[3];
    float position[3];
    float other[3];
    int visible = 0;
    for (int i = 0; i < count; ++i)
    {
        ZBoid* boid = FlockNeighbor(i);
        if (!boid)
            continue;
        ZGEOM* parent = boid->Parent();
        parent->m_pBaseGeom->GetPos(position);
        if (IsVisible(position))
        {
            parent = boid->Parent();
            parent->m_pBaseGeom->GetPos(other);
            vadd(average, other);
            ++visible;
            found = true;
        }
    }
    if (visible)
    {
        vscalar(average, 1.0 / visible);
        vsub(delta, average, m_position);
        if (m_usePriorities)
            TruncatePrioForce(delta, m_cohesion);
        vadd(force, delta);
    }
    return found;
}

void ZBoid::Wander2D(float* force)
{
    m_wanderAngle += (g_pSysInterface->FRand(REH2_SOURCE_FILE, 1544)
        - 0.5) * m_wanderJitter;
    float forward[3], side[3], delta[3];
    vcpy(forward, m_direction);
    vcpy(side, m_matrix + 6);
    vscalar(forward, fast_cos(m_wanderAngle) * m_wanderRadius + m_wanderForward);
    vscalar(side, fast_sin(m_wanderAngle) * m_wanderRadius + m_wanderSide);
    vadd(delta, side, forward);
    // Preserve the second vector addition to form the wander target.
    vadd(side, m_position, delta);
    if (m_usePriorities)
        TruncatePrioForce(delta, m_wander);
    vadd(force, delta);
}

void ZBoid::Flee(float* force)
{
    if (m_fleeTarget)
    {
        float matrix[9], position[3], direction[3];
        m_fleeTarget->GetRootTM(matrix, position);
        vsub(direction, m_position, position);
        float distance = vlen(direction);
        if (distance < m_fleeRange)
        {
            vsetlen(direction, m_maxSpeed / distance * m_fleeRange);
            float delta[3];
            vsub(delta, direction, m_velocity);
            if (m_usePriorities)
                TruncatePrioForce(delta, m_flee);
            vadd(force, delta);
        }
    }
}

bool ZBoid::Fall(float* force)
{
    COLI hit;
    hit.m_bBothSides = false;
    vcpy(hit.lp, m_position);
    vsub(hit.ln, m_position, m_previousPosition);
    vscalar(hit.ln, 1.1f);
    if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &hit, GT_StdObjs, GeomCollision::Background, -1, true, false))
    {
        vcpy(m_position, hit.cp);
        m_geometry->SetPos(m_position);
        SetUpVector(0, 1, 0);
        vset(m_velocity, 0, 0, 0);
        m_speed = 0;
        vset(m_steering, 0, 0, 0);
        DisableAllBehaviors();
        SendCommand(this, REH2_REGISTER_MESSAGE("groundHit", 1625), 0);
        return true;
    }
    vscalar(m_velocity, 0.99f);
    m_speed *= 0.99;
    vadd(force, m_fallVector);
    return false;
}

bool ZBoid::StayInBox(float* force)
{
    float matrix[9], center[3], position[3], ahead[3], axis[3];
    float correction[3] = { 0, 0, 0 };
    bool reflect = false;
    m_box->GetRootTM(matrix, center);
    vcpy(position, m_position);
    m_box->GetLocalPoint(position);
    vcpy(ahead, m_direction);
    vsetlen(ahead, m_visionRange * 0.25f);
    vadd(ahead, ahead, m_position);
    m_box->GetLocalPoint(ahead);

    for (int i = 0; i < 3; ++i)
    {
        switch (i)
        {
        case 0: vcpy(axis, matrix + 6); break;
        case 1: vcpy(axis, matrix + 3); break;
        case 2: vcpy(axis, matrix); break;
        }
        if (ahead[i] > 0.0f)
        {
            vneg(axis);
            float magnitude;
            if (fast_fabs(position[i]) < m_boxSize[i])
                magnitude = 100.0f / fast_fabs(position[i] - m_boxSize[i]);
            else
                magnitude = fast_fabs(position[i]) - m_boxSize[i];
            vscalar(axis, magnitude * m_maxForce);
            vadd(correction, axis);
        }
        else
        {
            float magnitude;
            if (fast_fabs(position[i]) < m_boxSize[i])
                magnitude = 100.0f / fast_fabs(position[i] + m_boxSize[i]);
            else
                magnitude = fast_fabs(position[i]) - m_boxSize[i];
            vscalar(axis, magnitude * m_maxForce);
            vadd(correction, axis);
        }
        if (fast_fabs(ahead[i]) - m_boxSize[i] > 0.0f)
        {
            if (ahead[i] > 0.0f)
                ahead[i] = m_boxSize[i] - (ahead[i] - m_boxSize[i]);
            else
                ahead[i] = -m_boxSize[i] - (ahead[i] + m_boxSize[i]);
            reflect = true;
        }
    }
    if (reflect)
    {
        m_box->GetRootPoint(ahead);
        float forward[3], delta[3];
        vcpy(forward, m_direction);
        vsetlen(forward, m_visionRange * 0.25f);
        vadd(forward, m_position, forward);
        vsub(ahead, ahead, forward);
        vsetlen(ahead, m_maxForce);
        m_box->GetRootVect(correction);
        vadd(delta, ahead, correction);
        if (m_usePriorities)
            TruncatePrioForce(delta, m_stayInBox);
        vcpy(m_boxForce, delta);
        vadd(force, delta);
    }
    vscalar(m_boxForce, 0.6f);
    return reflect;
}

namespace BoidPath
{
    enum { ApproachEnd, Restart, Reverse };
}

void ZBoid::FollowWaypoints(float* force)
{
    float matrix[9], position[3], delta[3];
    m_waypoint->GetRootTM(matrix, position);
    vsub(delta, position, m_position);
    if (vlen(delta) > m_waypointRange)
    {
        SeekPoint(force, position);
        return;
    }
    m_waypointIndex += m_waypointStep;
    if (m_waypointIndex < m_waypointCount && m_waypointIndex >= 0)
    {
        SendCommand(this, REH2_REGISTER_MESSAGE("SwitchingWaypoint", 1764), 0);
        ResolveWaypoint();
    }
    else
    {
        switch (m_waypointMode)
        {
        case BoidPath::ApproachEnd:
            SendCommand(this, REH2_REGISTER_MESSAGE("ApproachingPathEnd", 1774), 0);
            break;
        case BoidPath::Restart:
            m_waypointIndex = 0;
            SendCommand(this, REH2_REGISTER_MESSAGE("RestartingPath", 1780), 0);
            ResolveWaypoint();
            break;
        case BoidPath::Reverse:
            m_waypointStep = -m_waypointStep;
            m_waypointIndex += m_waypointStep;
            SendCommand(this, REH2_REGISTER_MESSAGE("ReversingPath", 1789), 0);
            ResolveWaypoint();
            break;
        }
    }
}

void ZBoid::SeekPoint(float* force, float* target)
{
    float direction[3], delta[3];
    vsub(direction, target, m_position);
    vsetlen(direction, m_maxSpeed);
    vsub(delta, direction, m_velocity);
    if (m_usePriorities)
    {
        if (m_seekWeight)
            TruncatePrioForce(delta, m_seekWeight);
        if (m_follow)
            TruncatePrioForce(delta, m_follow);
    }
    vadd(force, delta);
}
