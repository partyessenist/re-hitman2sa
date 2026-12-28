#ifndef REH2_ZCOLLISIONBOX_H
#define REH2_ZCOLLISIONBOX_H

#include "engine/timetype.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/tempstripsuniqueid.h"

class ZBaseGeom;
class ZRawStrip;
struct SExtendedImpactInfo;

// Windows stores the two named flags at the end of each record as bytes.
// The two _pad entries follow the SLUS declarations.
struct ZActiveImpactPrim
{
    unsigned int m_lType;
    unsigned int m_lImpactTriangleNr;
    V3 m_vCorner1;
    V3 m_vCorner2;
    V3 m_vCorner3;
    V3 m_vNormal;
    ZBaseGeom* m_pBaseGeom;
    STempStripsUniqueId m_StripId;
    bool m_bInvalid;
    bool m_bNoEnter;
    bool _pad[2];
};

struct ZSphereImpact
{
    unsigned int m_lNrActiveImpacts;
    unsigned int m_lNrFramesOffGround;
    STempStripsUniqueId m_StripId;
    ZActiveImpactPrim m_ActiveImpacts[4];
    bool m_bLocal;
    bool m_bGroundContact;
    bool _pad[2];
};

#pragma pack(push, 1)
class ZCollisionBox
{
public:
    ZCollisionBox();
    void SetPushBox(const float* matrix, const float* position, const float* size);
    unsigned int StripCount() const { return m_lNrStrips; }
    bool IsLocked() const { return m_bLocked; }
    void SetGravity(const float* gravity);
    void OverrideFrameTime(TIMETYPE time, float delta);
    void SetBox(const float* matrix, const float* position, const float* size);
    void GetBox(float* matrix, float* position, float* size);
    void GetStrips(unsigned int mask);
    void AddTriangle(const float* a, const float* b, const float* c);
    void GetRootPoint(float* point) const;
    void GetLocalPoint(float* point) const;
    void GetRootPoint(float* dest, const float* point) const;
    void GetLocalPoint(float* dest, const float* point) const;
    void GetRootVect(float* vector) const;
    void GetLocalVect(float* vector) const;
    void GetRootVect(float* dest, const float* vector) const;
    void GetLocalVect(float* dest, const float* vector) const;
    bool PushSphereOut(float* position, float* size) const;
    bool CheckSphereCollision(const float* matrix, const float* position, const float* size) const;
    bool CheckBoxCollision(const float* matrix, const float* position, const float* size) const;
    bool CalcLineCollision(SExtendedImpactInfo* impact, const float* start, const float* direction, bool bothSides) const;
    bool CalcLineCollisionLocal(SExtendedImpactInfo* impact, const float* start, const float* direction, bool bothSides) const;
    ZBaseGeom* GetDynamicContactGeom(ZSphereImpact* impact, const ZBaseGeom* current) const;
    ZBaseGeom* GetStairsBaseGeom(ZSphereImpact* impact, const float* position, float distance) const;
    void SphereCollisionSpeedCutOff(ZSphereImpact*, float*, float*, const float*, const float*) const;
    void HitmanSphereCollisionSpeedCutOff(ZSphereImpact*, float*, float*, const float*, const float*) const;
    float CalcSphereCollisionImpactTime(const float* start, float* end, const float* size) const;
    bool MovingSphereCollision(ZSphereImpact*, const float*, float*, const float*, float*) const;

protected:
    friend class ZCollisionBase;
    unsigned int m_lNrStrips;
    char* m_pMemBuffer;
    unsigned int m_lMemBufferSize;
    M33 m_mBoxMatrix;
    V3 m_vBoxPosition;
    V3 m_vBoxDimensions;
    V3 m_vGravity;
    TIMETYPE m_fFrameTime;
    float m_fDeltaFrameTime;
    M33 m_mPushBoxMatrix;
    V3 m_vPushBoxPosition;
    V3 m_vPushBoxDimensions;
    bool m_bPushBoxEnabled;
    bool m_bLocked;

    void SetMemBuffer(char* buffer, unsigned int size);
    void Lock();
    void Unlock();
    TIMETYPE FrameTime() const;
    float DeltaTime() const;
    bool PushLocalSphereOut(float* position, float* size) const;
    int CalcLineSegmentMovingSphereImpactTime(float* time, const float* start, const float* edge,
                                              const float* point, const float* motion) const;
    void CalcSpeedAndActiveImpacts(float* speed, const float* point, const float* size, ZSphereImpact* impact) const;
    bool PushSphereOutOfStrips(float* point, const float* size) const;
    void CleanupActiveImpacts(const float* point, const float* size, ZSphereImpact* impact) const;
    void SynchronizeActiveImpacts(ZSphereImpact* impact) const;
    void CalcImpactNormal(ZActiveImpactPrim* active, const float* point, const float* size) const;
    void AddActiveImpact(ZSphereImpact* impact, ZRawStrip* strip, unsigned int type, unsigned int triangle) const;
    int CalcTriangleMovingSphereImpactTime(float* time, float* triangle, const float* point, const float* motion) const;
    int CalcSphereCollisionImpactTimeLocal(float* time, ZSphereImpact* impact, const float* start,
                                          float* end, const float* size) const;
    int CalcLineSegmentSphereImpactTime(float* time, const float* start, const float* direction, const float* center) const;
    bool CheckTransformedSphere(const float* matrix, const float* position, const float* size) const;
    bool CheckBoxCollisionLocal(const float* matrix, const float* position, const float* size) const;
    bool CheckSphereCollisionLocal(const float* matrix, const float* position, const float* size) const;
    bool Solve3x3System(float* matrix, float* value, float* result) const;
    void RandomUnitVector(float* vector) const;
    unsigned int DistPointLineVar2(const float* point, const float* start, const float* end, float& fraction,
                                   float& radius, float& distance, float* normal, unsigned int startFlag,
                                   unsigned int endFlag, unsigned int edgeFlag) const;
    unsigned int CollideSphereAndTriangle(V3* triangle, float* point, float radius, float* normal, float& depth) const;
    void testo();
    unsigned int PushSphereOutOfTriangle(V3* triangle, float* point, float radius) const;
    void CalcOutFromImpact(float* v, const ZSphereImpact* impact, unsigned int index) const;
    void CalcOutFromImpact(float* v, const ZSphereImpact* impact, unsigned int i, unsigned int j) const;
    bool CheckSpeedAllowed(const float* v, const ZSphereImpact* impact, unsigned int index) const;
    void CalcAllowedOutSpeed(float* v, ZSphereImpact* impact, unsigned int i, unsigned int j) const;
};

#pragma pack(pop)

#endif
