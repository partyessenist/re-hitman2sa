#ifndef REH2_BOID_H
#define REH2_BOID_H

#include "engine/geomsextend/zlnkobj.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath_inline.h"

class ZLIST;
struct SHitInfo;

#pragma pack(push, 1)
// Windows registration size 0x2d1. Field names are provisional.
class ZBoid : public ZLNKOBJ
{
public:
    ZBoid(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void CopyDataBlock(DBLK* block);
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual int ClassCommand(unsigned short command, void* data);
    virtual void ClassFrameUpdate();
    virtual void OnSound(REFTAB*);
    virtual void ProcessProjectileHit(SHitInfo*);
    virtual void DisableBoid();
    virtual int GetBoidSoundSet();
    virtual void SetPos(float x, float y, float z);
    virtual void SetUpVector(float x, float y, float z);
    virtual void ShootIntoGround();
    virtual int PlayBoidSound(const char*, int);
    virtual void DisableAllBehaviors();
    virtual void EnableSeparation(float, int);
    virtual void EnableCohesion(int);
    virtual void EnableAllignment(int);
    virtual void EnableWander2D(float, float, float, float, int);
    virtual void EnableFlee(unsigned int, float, int);
    virtual void EnableFall(float, float, float, int);
    virtual void EnableStayInBox(unsigned int, int);
    virtual void EnableFollowWaypoints(unsigned int, float, int, int);

    void SetMinMaxForce(float low, float high)
    {
        m_maxForce = high;
        m_minForce = low;
    }

    void SetMinMaxSpeed(float low, float high)
    {
        m_maxSpeed = high;
        m_minSpeed = low;
    }

    void SetForceConstraint(float x, float y, float z)
    {
        vset(m_constraint, x, y, z);
    }

    void ApplyConstantForce(float x, float y, float z, bool on)
    {
        vset(m_force, x, y, z);
        m_constantForce = on;
    }

    void SetVisionRangeAndAngle(float range, float angle)
    {
        m_visionRange = range;
        m_visionAngle = angle;
        m_visionCos = fast_cos(angle * 0.5f * 3.14159265f / 180.0f);
    }

private:
    friend class ZBoidIf;

    ZBoid* FlockNeighbor(int index);
    void ResolveWaypoint();
    bool IsVisible(float* position);
    float IsVisibleV(float* delta);
    void UpdatePosVel(float* position, float* velocity, float* force, float time);
    void UpdateLocalSpace(float* matrix, float* direction, float* force);
    bool StayInBox(float* force);
    void Flee(float* force);
    void Wander2D(float* force);
    bool Separation(float* force);
    bool Cohesion(float* force);
    bool Allignment(float* force);
    bool Fall(float* force);
    void FollowWaypoints(float* force);
    void SeekPoint(float* force, float* target);
    void Truncate(float* v, float low, float high);
    void TruncatePrioForce(float* v, int priority);

    void BeginBehavior(int current)
    {
        if (!current)
            ++m_activeCount;
        else
            m_totalWeight -= current;
    }

    void DisableBehavior(int current)
    {
        if (current)
        {
            --m_activeCount;
            m_totalWeight -= current;
        }
    }

    float m_speed;
    float m_minSpeed;
    float m_maxSpeed;
    float m_minForce;
    float m_maxForce;
    float m_mass;
    REF m_flockRef;
    unsigned int m_soundSet;
    bool m_updateLocalSpace;
    bool m_usePriorities;
    ZLIST* m_flock;
    ZGEOM* m_geometry;
    unsigned int m_flockEnabled;
    int m_flockIndex;
    float m_position[3];
    float m_previousPosition[3];
    float m_matrix[9];
    float m_radius;
    float m_velocity[3];
    float m_direction[3];
    float m_steering[3];
    float m_smoothedForce[3];
    float m_constraint[3];
    float m_force[3];
    bool m_constantForce;
    bool m_banking;
    float m_bank;
    float m_previousBank;
    int m_activeCount;
    int m_totalWeight;
    float m_visionRange;
    float m_visionAngle;
    float m_visionCos;
    int m_flee;
    float m_fleeRange;
    ZGEOM* m_fleeTarget;
    int m_wander;
    float m_wanderAngle;
    float m_wanderJitter;
    float m_wanderRadius;
    float m_wanderForward;
    float m_wanderSide;
    int m_separation;
    float m_separationRange;
    int m_cohesion;
    int m_allignment;
    int m_fall;
    float m_fallVector[3];
    int m_stayInBox;
    ZGEOM* m_box;
    float m_boxSize[3];
    float m_boxForce[3];
    int m_follow;
    ZLIST* m_waypoints;
    ZGEOM* m_waypoint;
    float m_waypointRange;
    int m_waypointMode;
    int m_waypointIndex;
    int m_waypointStep;
    int m_waypointCount;
    // The earlier script interface names these behaviors. Release still
    // serializes the targets, vector and weights and resets the weights
    // in the same order, but drops the four Enable methods.
    int m_seekWeight;
    ZGEOM* m_seekTarget;
    int m_allignUp;
    float m_allignUpVector[3];
    ZGEOM* m_avoidActorTarget;
    int m_avoidActor;
    int m_collisionAvoidance;
    int m_unknown_0285;
    ZGEOM* m_unknown_0289;
    float m_unknown_028d[3];
    int m_unknown_0299;
    ZGEOM* m_unknown_029d;
    float m_unknown_02a1;
    float m_unknown_02a5[3];
    unsigned char m_unknown_02b1[0x2c9 - 0x2b1];
    GameEntity m_entity;
};
#pragma pack(pop)

#endif
