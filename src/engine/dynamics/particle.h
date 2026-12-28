#ifndef REH2_CONSTRAINED_PARTICLE_SYSTEM_H
#define REH2_CONSTRAINED_PARTICLE_SYSTEM_H

#include "engine/target.h"
#include "engine/zstdlib/zmath_inline.h"

class CConsoleCommandVar;
class ZSaveGame;
class ZFastBoxColi1;
class REFTAB;
class ZLoadGame;

#pragma pack(push, 1)
class Particle
{
public:
    enum { FixedMass = 10000 };
    Particle();
    void SetVel(float* velocity);
    void Init(float* position, float* velocity, float mass);
    void SetPos(float* position, bool calculateDelta);
    void GetPos(float* output);
    float pos2[3];
    float pos[3];
    float oldPos[3];
    float velocity[3];
    float mass;
};

class ParticleConstraint
{
public:
    ParticleConstraint();
    void Init(int a, int b, float length, Particle* particles);
    void Init(int a, int b, Particle* particles);
    void ComputeDistance(Particle* particles);
    int first, second;
    float distance;
};

class SpecialConstraint
{
public:
    SpecialConstraint();
    void Init(int a, int b, float length);
    void Init(int a, int b, Particle* particles);
    void ComputeDistance(Particle* particles);
    int first, second;
    float distance;
};
#pragma pack(pop)

#pragma pack(push, 1)
#ifdef REH2_PARTICLE_EXPORTS
#define REH2_PARTICLE_API __declspec(dllexport)
#else
#define REH2_PARTICLE_API REH2_GAME_IMPORT
#endif

class REH2_PARTICLE_API ParticleSystem
{
public:
    virtual void Init() = 0;
    virtual ~ParticleSystem() {}
};

class REH2_PARTICLE_API ConstrainedParticleSystem : public ParticleSystem
{
public:
    enum { QBody = 3 };
    static float s_fGravity;
    static float s_fBonesOn;
    static int s_CmdRefCnt;
    static CConsoleCommandVar* s_pBonesOnCmd;
    static CConsoleCommandVar* s_pGravityCmd;
    static void __fastcall CreateConsoleCommand();
    static void __fastcall DeleteConsoleCommand();
    ConstrainedParticleSystem();
    ConstrainedParticleSystem(int type, int count);
    ConstrainedParticleSystem(int type, int count, bool flag);
    void CopyFrom(ConstrainedParticleSystem* other);
    virtual void Init() {}
    Particle* GetParticlePtr() { return m_particlePtr; }
    void SetTriInfo(int numTris, int* tris)
    {
        m_numTris = numTris;
        m_trisPtr = tris;
    }
    int GetNumParticles() { return m_numParticles; }
    void SetParticleValues(int index, float* position, float* velocity)
    {
        vcpy(m_particlePtr[index].pos, position);
        vcpy(m_particlePtr[index].velocity, velocity);
    }
    void SetParticleMass(int index, float mass) { m_particlePtr[index].mass = mass; }
    bool isInWater() { return m_inWater; }
    int GetNumTris() { return m_numTris; }
    void SetNumTris(int numTris) { m_numTris = numTris; }
    int* GetTrisPtr() { return m_trisPtr; }
    void SetTrisPtr(int* tris) { m_trisPtr = tris; }
    virtual ~ConstrainedParticleSystem();
    bool Save(ZSaveGame* save);
    bool Load(ZLoadGame* load);
    bool SavePositions(ZSaveGame* save);
    bool LoadPositions(ZLoadGame* load);
    void GetParticleValues(int index, float* position, float* velocity, float& mass, float* oldPos);
    void SetParticleValues(int index, float* position, float* velocity, float mass);
    void SetParticleValues(int index, float* position, float* velocity, float mass, float* oldPos);
    void SetParticleValues(int index, float* position, float* velocity, float mass,
        float* oldPos, float* pos2);
    void SetParticleVel(int index, float* velocity);
    void InitParticle(int index, float* position, float* velocity, float mass);
    void InitConstraint(int index, int a, int b);
    void InitSpecialConstraint(int index, int a, int b);
    void InitSpecialConstraintLower(int index, int a, int b);
    void SetNumConstraints(int count);
    void SetNumSpecConstraints(int count);
    void SetNumTensionConstraints(int count);
    void SetNumParticles(int count, bool check);
    void ComputeDistances();
    void BlowBomb(const float* origin, float power);
    void BlowDirBomb(const float* origin, float power, const float* direction);
    void FindFaces();
    void __fastcall ZeroOut(int iterations);
    void MoveQBody2(float delta);
    void ProjectConstraints2();
    void CleanUp();
    void SetParticleOldPos(int index, float* pos);
    void SetParticlePos2(int index, float* pos);
    float Move(float delta);
    void SetParticlePos(int index, float* position);
    void GetParticlePos(int index, float* position);
    void GetParticleValues(int index, float* position, float* velocity, float& mass);
    void GetParticlePos2(int index, float* pos);
    virtual void InitOkX();
    void TranslateParticlePosAndOld(int index, float* delta);
    void TranslateAllPosAndOld(float* delta);

private:
#if defined(REH2_PARTICLE_EXPORTS)
    void FindWaterBox();
#endif
    bool CheckCollision3();
    void CollideLineBetweenParticles3();
    bool IntersectTriangleAndSphere(float* position, float* center, float* velocity, float* inputVelocity,
        float* vertex, float* b, float* c, float* normal, float* matrix, float& time, float radius, bool twoSided);
    void ProjectSphereOutFromPlane(float* position, const float* start, float* velocity, float* inputVelocity,
        float* normal, float distance);
    friend void InitSpecialDistance(ConstrainedParticleSystem& system, int index, int a, int b);
    float GetDistance(int index1, int index2);
    int m_unknown_0004;
    bool m_inWater;
    bool m_wasInWater;
    REFTAB* m_overlapRefs;
    bool m_overlapsBox;
    Particle* m_particlePtr;
    ParticleConstraint* m_constraints;
    SpecialConstraint* m_special;
    bool m_disableMove;
    void* m_arrayA;
    void* m_arrayB;
    void* m_arrayC;
    int m_numParticles;
    int m_numConstraints;
    int m_numSpecial;
    int m_numTension;
    float m_vectorA[3];
    float m_vectorB[3];
    bool m_ragdoll;
    int m_numTris;
    int* m_trisPtr;
    int m_zeroOutIterations;
    ZFastBoxColi1* m_box;
    float m_previousDelta;
};
#undef REH2_PARTICLE_API
#pragma pack(pop)

#endif
