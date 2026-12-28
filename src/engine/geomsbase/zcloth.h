#ifndef REH2_ZCLOTH_H
#define REH2_ZCLOTH_H

#include "zstdobj.h"
#include "engine/zstdlib/zmath_types.h"

class ZGROUP;
struct ClothTensionConstraint;

// ZCloth field names and helper layouts are provisional. The stride
// and accesses follow Windows. PS2 preserves the ClothConstraint name.
struct ClothConstraint
{
    unsigned short first, second;
    float weight;
    float lengthSquared;
    float twiceLengthSquared;
};

class ZCloth;

struct ClothState
{
    union
    {
        float* points;
        unsigned int offset;
    };
    unsigned int prim;
    ZCloth* owner;
    float lastFrame;
};

struct ClothRegion
{
    unsigned int offset;
    unsigned int count;
};

struct ClothPlane
{
    M33 matrix;
    V3 position;
    V3 size;
};

class ZCloth : public ZSTDOBJ
{
public:
    enum { TypeID = 0x2000f6 };

    ZCloth(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZCloth();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void ClassInit();
    virtual void CopyDataBlock(DBLK*);
    virtual bool HasOwnerDraw() { return true; }
    virtual void OwnerDraw(ZBaseGeom*, unsigned int, ZRender*, ZCAMERA*, const float*, const float*, const void*);
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);

private:
    void Initialize(bool);
    void ResetPoints(float*);
    void ApplyConstraints(float*);
    void CopyPointPairs(float*);
    void PrepareCloth(unsigned int, float*);
    void HandleConstraint(ClothConstraint*, float*);
    void HandleTension(ClothTensionConstraint*);
    void ApplyWind(float*);
    void ApplyGravity(float*, float*, float*, float);
    void SetClothList(const void*);
    void DrawClothIndices(ZRender*, float*, const float*, const float*);
    void DrawIt(ZRender*, ZCAMERA*, const float*, const float*, const void*);
    void CollidePlanes();
    void HandleObstacle(ZGEOM*, float);
    void CollideWithTris(float*, float*, float);
    float PerlinNoise(float*);

    // Value order follows the UseWind and ActorCollision parameters.
    enum { NoWind, StaticWind, PerlinWind, MovementBasedWind };
    enum { NoCollision, HitmanCollision, AllCollision };

    unsigned int m_iterations;
    unsigned int m_stateCount;
    int m_collisionMode;
    int m_windMode;
    V3 m_wind;
    float m_elasticity;
    float m_gravity;
    unsigned int m_subPrimCount;
    unsigned int m_pointCount;
    unsigned int m_constraintCount;
    ClothConstraint* m_constraints;
    unsigned short* m_pairs;
    unsigned int m_pairCount;
    float* m_vertices;
    ClothState* m_states;
    float* m_mass;
    float* m_inverseMass;
    ClothRegion* m_subPrims;
    unsigned int m_triangleCount;
    unsigned short* m_triangles;
    unsigned int m_anchorCount;
    ZGEOM** m_anchorBoxes;
    ClothState* m_active;
    unsigned int m_attachCount;
    ZGEOM** m_attachBoxes;
    unsigned int m_indexCount;
    unsigned short* m_indices;
    ZGEOM* m_attachGeom;
    unsigned int m_groundRef;
    ZGEOM* m_groundParent;
    float* m_lastCleanup;
    unsigned int m_originalPrim;
    unsigned int m_obstacleCount;
    unsigned int m_planeCount;
    ZBaseGeom** m_obstacleList;
    ClothPlane* m_planes;
    V3 m_previousCenter;
    float m_lastStep;
    unsigned char* m_data;
    ZGROUP* m_obstacles;
};

#endif
