#ifndef REH2_ZCAMERA_H
#define REH2_ZCAMERA_H

#include "engine/ref.h"
#include "engine/geomsbase/zgeom.h"

class ZRender;
struct SDrawRoom;
struct SDrawCheckGate;
class ZGATE;
class ZROOM;
class ZGROUP;
class BlkMem;
struct RVert;
struct SScreenSelect
{
    V3 p0;
    REF rGeom;
};

// PS2 descriptor 1761. The first active entry holds the enabled count.
class CCLIPPLANES
{
public:
    CCLIPPLANES();
    ~CCLIPPLANES();
    float* GetClipPlanePointer(unsigned int index) { return m_ClipPlanes + index * 4; }
    unsigned int GetNrActive() { return m_lNrActiveClipPlanes; }
    void Init();
    void Add(float* plane, unsigned int index);
    unsigned int GetClipPlanes(float* output);
    void TempEnable(unsigned int index);
    void TempDisable(unsigned int index);

private:
    friend class ZCAMERA;
    unsigned int m_lNrActiveClipPlanes;
    unsigned int m_ActiveClipPlanes[13];
    float m_ClipPlanes[48];
};

// Field names below are provisional. The offsets and packing follow the Windows image.
#pragma pack(push, 1)
class ZCAMERA : public ZGEOM
{
public:
    enum { TypeID = 0x400003 };
    ZCAMERA(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZCAMERA();
    virtual void CalcCenSize();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual bool DisableParentBoundAdjust() { return true; }
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);

    virtual void SetNear(float value);
    virtual void SetFar(float value);
    virtual void SetBackColor(int color);
    virtual void SetTargetLen(float value);
    virtual void SetFOV(float degrees);
    virtual void ForceLightUpdate();
    virtual ZCAMERA* GetActiveCamera();
    virtual void Init(ZRender*);
    virtual void SetViewport(const float* viewport);
    virtual void GetViewport(float* viewport) const;
    virtual void SetViewAspect(float aspect);
    virtual float GetViewAspect() const;
    virtual ZGEOM* GetCameraRoot();
    virtual void ActivateCam();
    virtual void DeactivateCam();
    virtual bool IsActive() const { return (m_flags & ZCAMERA::Active) == ZCAMERA::Active; }
    virtual void AddAlwaysDrawGeom(ZBaseGeom* geom);
    virtual bool RemoveAlwaysDrawGeom(ZBaseGeom* geom);
    virtual void DrawGeoms(ZRender*);
    virtual void DrawVisibleGeomsRecur(ZRender*, ZGROUP*, const float*, unsigned int, const float*, const float*);
    virtual void SetCamPrio(int) {}
    virtual void SetCamTaget(float*, float);
    virtual void SetCam6ClipPlanes(float, float, float, int, int, float);
    virtual void Update(ZRender*, BlkMem*);
    void Proj2D(float*, RVert*) const;
    void Proj3D(RVert*, const float*) const;
    virtual void Proj2D(float*, const float*) const;
    virtual void Proj3D(float*, const float*) const;
    virtual void Proj2D3D(float*, float*) const;
    virtual void SetCameraRoot(unsigned int ref) { m_root = ref; }
    virtual void SetCameraListPrio(float priority);
    virtual void SetCurrentRoomHint(ZROOM* room);
    virtual ZROOM* GetCurrentRoomHint();
    virtual bool GetScreenSelect(SScreenSelect*, bool, unsigned int, float);

    unsigned int AddAllDynamicLightsInRoom(ZRender*, ZROOM*, const float*, const float*);
    unsigned int AddAllStaticLightsInGroup(ZRender*, ZGROUP*, const float*, const float*);
    unsigned int CheckAndDrawAllDynamicGeomsInRoom(ZRender*, SDrawRoom*);
    unsigned int CheckAndDrawAllStaticPrimDrawGeomsInRoom(ZRender*, SDrawRoom*);
    unsigned int CheckAndDrawAllStaticCustomDrawGeomsInRoom(ZRender*, SDrawRoom*);
    ZBaseGeom* SetActiveEnvironment(ZRender* render, ZBaseGeom* base);
    SDrawRoom* AddLinkedGatesParentRoom(SDrawRoom* from, ZGATE* gate,
        SDrawRoom* last, SDrawRoom* end, const float* matrix, const float* position) const;
    SDrawRoom* GetLinkedRoomsThroughGate(SDrawRoom* from, SDrawCheckGate* clip,
        SDrawRoom* last, SDrawRoom* end, const float* matrix, const float* position) const;
    SDrawRoom* GetLinkedRooms(SDrawRoom* from, SDrawRoom* last, SDrawRoom* end,
        const float* planes, unsigned int count, const float* matrix, const float* position) const;
    void FindCurrentRoom(ZROOM** rooms, unsigned int nr);
    void DrawVisibleGeoms(ZRender* render);
    void DrawVisibleGeomsGates(ZRender* render);
    void DrawGroup(ZRender* render, ZGROUP* group);
    void UpdateAlwaysDrawGeoms(ZRender* render);
    ZROOM* CurrentRoom();

    ZROOM* m_room;
    unsigned int m_root;
    ZBaseGeom* m_alwaysDraw[2];
    unsigned int m_alwaysDrawCount;
    // Shared dispatch values. The names describe the Windows clear operations.
    enum { ClearScene = 0, ClearLetterbox = 4, PreserveColor = 5 };
    int m_clearMode;
    int m_unknown_0030;
    float m_unknown_0034;
    float m_projection[3];

    // Provisional names based on camera and renderer operations.
    enum
    {
        Orthographic = 0x1,
        ClipPlanesDirty = 0x2,
        Active = 0x20,
        DisableTextures = 0x1000,
        DisableLighting = 0x2000,
        SkipClear = 0x8000,
        IgnoreGates = 0x10000,
        DisableFog = 0x80000,
        SkipPlaneCulling = 0x200000
    };
    int m_flags;
    int m_priority;
    float m_viewSize[2];
    float m_scale;
    float m_fieldOfView;
    float m_targetLen;
    float m_nearDistance;
    float m_viewDistance;
    unsigned int m_backColor;
    float m_fog[2];
    CCLIPPLANES m_planes;
    bool m_shadowsEnabled;
    float m_viewport[4];
    float m_aspect;
    float m_lightMultiplier;
    float m_previousLightMultiplier;
    bool m_forceLightUpdate;
    unsigned int m_nightVision;
    ZROOM* m_roomHint;
};
#pragma pack(pop)

#endif
