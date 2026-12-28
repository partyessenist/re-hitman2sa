#ifndef REH2_ZBONEPARTICLE_H
#define REH2_ZBONEPARTICLE_H

#include "engine/geomsbase/zstdobj.h"
#include "engine/timetype.h"
#include "engine/drawing/spritearray.h"

class ZLNKOBJ;

// Names and layouts of the private records are provisional.
#pragma pack(push, 1)
class ZBoneParticle : public ZSTDOBJ
{
public:
    ZBoneParticle(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZBoneParticle();
    virtual bool Load(ZLoadGame*);
    virtual void SaveCleanup(bool);
    virtual void ClassInit();
    virtual bool HasOwnerDraw() { return true; }
    virtual void CopyDataBlock(DBLK*);
    virtual void OwnerDraw(ZBaseGeom*, unsigned int, ZRender*, ZCAMERA*, const float*, const float*, const void*);
    virtual void RenderParticleGroup(unsigned int, ZBaseGeom*, ZRender*, ZCAMERA*, const float*, const float*) = 0;
    unsigned int FindParticles(ZBaseGeom*, unsigned int);
    void RemoveParticles(unsigned int);

protected:
    struct Particle
    {
        int age;
        float lifetime;
        float growth;
        float velocity[3];
        float position[3];
        float origin[3];
    };
    struct Group
    {
        TIMETYPE start;
        TIMETYPE last;
        unsigned int count;
        unsigned int bone;
        unsigned int link;
        Particle* particles;
        SSpriteArray sprites;
    };

    inline void SetupGroups(Group** order, Group* storage, SSpriteArrayElement* sprites, Particle* particles,
        unsigned int groupCount, unsigned int spriteCount)
    {
        m_groups = order;
        for (unsigned int i = 0; i < groupCount; ++i)
        {
            Group* group = &storage[i];
            m_groups[i] = group;
            group->sprites.lNumSprites = 0;
            group->sprites.pSprites = sprites + i * spriteCount;
            group->particles = particles + i * spriteCount;
        }
    }

    unsigned int m_primitive;
    unsigned int m_groupCount;
    Group** m_groups;
};

class ZBreath : public ZBoneParticle
{
public:
    ZBreath(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZBreath();
    virtual void ClassInit();
    virtual void RenderParticleGroup(unsigned int, ZBaseGeom*, ZRender*, ZCAMERA*, const float*, const float*);
    void AddBreath(ZLNKOBJ*);

private:
    TIMETYPE m_time;
    Group* m_order[8];
    Group m_storage[8];
    SSpriteArrayElement m_sprites[8 * 8];
    Particle m_particles[8 * 8];
};

class ZBloodSpray : public ZBoneParticle
{
public:
    ZBloodSpray(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZBloodSpray();
    virtual void ClassInit();
    virtual void RenderParticleGroup(unsigned int, ZBaseGeom*, ZRender*, ZCAMERA*, const float*, const float*);
    void AddBloodSpray(ZLNKOBJ*, const float*, const float*, bool);
    void AddBloodSpray(ZLNKOBJ*, unsigned int, float*, bool);

private:
    void RemoveOldSprays();
    void StartSprayGroup(Group* group, ZLNKOBJ* link, unsigned int bone);
    struct Ray
    {
        float directions[2][3];
    };
    TIMETYPE m_time;
    Group* m_order[4];
    Group m_storage[4];
    Ray m_ray[4];
    SSpriteArrayElement m_sprites[4 * 12];
    Particle m_particles[4 * 12];
    float m_scale[4];
    bool m_flag[4];
};

class ZMotionBlur : public ZSTDOBJ
{
public:
    ZMotionBlur(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZMotionBlur();
    virtual bool Load(ZLoadGame*);
    virtual void ClassInit();
    virtual void SaveCleanup(bool);
    virtual void CopyDataBlock(DBLK*);
    virtual bool HasOwnerDraw() { return true; }
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void OwnerDraw(ZBaseGeom*, unsigned int, ZRender*, ZCAMERA*, const float*, const float*, const void*);

private:
    struct Object
    {
        ZBaseGeom* geometry;
        unsigned int id;
        unsigned int unknown;
        float position[3];
        float matrix[9];
        TIMETYPE time;
        bool first;
    };
    void DrawObject(Object*, ZRender*, const float*, const float*, bool);
    Object* GetObject(ZBaseGeom*, unsigned int);
    TIMETYPE m_time;
    enum { Capacity = 16 };
    Object* m_order[Capacity];
    Object m_storage[Capacity];
    unsigned int m_count;
    unsigned int m_prim[Capacity];
};
#pragma pack(pop)

#endif
