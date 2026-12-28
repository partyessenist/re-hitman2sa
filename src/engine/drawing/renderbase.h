#ifndef REH2_RENDERBASE_H
#define REH2_RENDERBASE_H

#include "engine/system/module_debug.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zmath_types.h"

class ZRenderD3DResource;
struct SPrimHeaderStrip;
struct SPrims;
struct ZRenderD3DSubmissionLights;
class ZRenderD3DTextureManager;
class LINKSORTREFTAB;
class CConsoleCommand;
class ZSaveGame;
class ZLoadGame;
class ZCAMERA;

class ZLNKOBJ;
struct ZBone;
struct ZRenderD3DSharedRanges;
struct ZRenderD3DMeshRanges;
class ZBaseGeom;
class ZGEOM;
struct WorkPolyDat;
struct ZDrawEntry;
struct ZLightEntry;
class ZBoneModifyBase;
struct SSpriteArray;
struct SSpriteArrayBox;
class REFTAB;

struct SDrawOrderEntryData
{
    M33 m;
    V3 p, c;
    V1 r;
    unsigned int lMainPrim;
    // SLUS gives both views of the word at +0x44. The Windows sort
    // and light passes use the ID and call GetDrawEntry.
    union
    {
        unsigned int lDrawId;
        ZDrawEntry* pDrawEntry;
    };
    unsigned int lEnvironmentLightDrawId;
    union
    {
        struct
        {
            ZBoneModifyBase* pBoneModify;
            float* pBoneDest;
        };
        struct
        {
            unsigned int lSpriteType;
            const SSpriteArray* pSpriteArray;
        };
    };
    // Windows inserts the light pointer before the list ID.
    ZRenderD3DSubmissionLights* lights;
    unsigned int uListID;

    void SetDrawIds(const ZBaseGeom* geom);
};

struct SDrawOrderEntry
{
    SDrawOrderEntry* pNext;
    SDrawOrderEntryData* pData;
    // Windows keeps the primitive pointer at +0xc. PS2 uses +8.
    unsigned int unknown08;
    SPrims* m_pPrims;
    unsigned int shadowMask;
};

struct SDrawOrderList
{
    enum { BucketCount = 4096, MaxSubmissions = 2048 };

    unsigned int lLowDrawOrders;
    unsigned int lNumDrawOrders;
    SDrawOrderEntry** pDrawOrderEntry;
    unsigned int lNumData;
    SDrawOrderEntryData* pDataBuffer[MaxSubmissions];
};

struct SDrawTypeList
{
    enum { GroupCount = 6, MaxDataBlocks = 32, EntriesPerBlock = 1024 };

    SDrawOrderList PrimType[GroupCount];
    unsigned int lNumPrims;
    SDrawOrderEntry EntryBuffer[2048];
    unsigned int lMaxNumDataBlocks;
    unsigned int lNumDataBlock;
    unsigned int lNumData;
    SDrawOrderEntryData* pDataBuffer[MaxDataBlocks];
};

#pragma pack(push, 1)
struct ZDrawEntry
{
    // Provisional names. Notify marks the requested LOD, and allocation
    // failures mark m_lSize for EnterRetry on an active entry.
    enum { PendingLOD = 0x80, LODMask = 0x7f, RetryAllocation = 0x80000000 };

    ZBaseGeom* m_pBaseGeom;
    ZBaseGeom** m_pDrawBaseGeoms;
    union
    {
        // The PS2 cache pairs m_pMemory with a ZSubDrawEntry pointer.
        // Windows also uses this word for a light or a vertex offset.
        void* m_pMemory;
        ZRenderD3DSharedRanges* shared;
        ZLightEntry* light;
        unsigned int vertexStart;
    };
    unsigned int m_lSize;
    int m_lLastUpdate;
    SDrawOrderEntryData* m_pData;
    union
    {
        ZBone* m_pBones;
        float m_fFrameNr;
    };
    // The names at +1c and +23 follow the SLUS prefix and remain provisional.
    unsigned char m_lNrSubPrims;
    unsigned char m_lShadowCasterId;
    unsigned char m_lBoneObjectId;
    unsigned char m_lPrimType;
    unsigned char m_lLODLevel;
    unsigned char m_lWantedLODLevel;
    unsigned char m_lControl;
    unsigned char m_Pad[1];

    // Windows tail. SLUS uses +0x24 for the light color pointer.
    float textureFrameNr;
    unsigned int rangeBytes;
    unsigned int* starts;
    unsigned int meshCount;
    ZRenderD3DMeshRanges* meshes;
    unsigned int shadowMask;
};

struct ZLightEntry
{
    ZDrawEntry* m_pDrawEntry;
    M33 m_mMatrix;
    V3 m_vPosition;
};

#pragma pack(pop)

// REFTAB stores a separate key before each line, triangle or box.
struct SRenderDebugGeomLine
{
    V3 p1;
    V3 p2;
    unsigned int lColor;
};

struct SRenderDebugGeomTriangle
{
    V3 p1;
    V3 p2;
    V3 p3;
    unsigned int lColor;
};

struct SRenderDebugGeomBox
{
    M33 m;
    V3 p;
    V3 s;
    unsigned int lColor;
    bool bSolid;
};

struct SRenderDebugGeoms
{
    M33 m;
    V3 p;
    REFTAB* prtLines;
    REFTAB* prtTriangles;
    REFTAB* prtBoxes;
};

#pragma pack(push, 1)
// Partial Windows layout.
class ZDrawBaseGeoms
{
public:
    // A draw ID contains a one-based record number and a light flag.
    // The free-ID and pending-entry queues wrap independently.
    enum
    {
        DrawIdMask = 0x7fff, LightIdFlag = 0x8000,
        MaxDrawEntries = 2048, QueueMask = MaxDrawEntries - 1,
        MaxShadowCasters = 64, MaxBoneObjects = 128
    };

    ZDrawBaseGeoms();
    unsigned short GetDrawId();
    void LightEnter(ZBaseGeom* geom);
    void LightNotify(ZBaseGeom* descriptor, const float* transform, const float* position);
    void AddShadowCaster(ZDrawEntry* entry);
    void RemoveShadowCaster(const ZDrawEntry* entry);
    void AddBoneObject(ZDrawEntry* entry);
    void RemoveBoneObject(const ZDrawEntry* entry, bool restore);
    virtual void Enter(ZBaseGeom*);
    virtual void EnterRetry(ZBaseGeom*);
    virtual void EnterLOD(ZBaseGeom*);
    virtual void Leave(ZDrawEntry*);
    virtual void ChangePrim(ZBaseGeom*, unsigned int);
    virtual void SetSubPrimModified(unsigned short, unsigned int) {}
    virtual unsigned int GetVisibleBoneObjects(ZBaseGeom** result);
    virtual void Reset();
    virtual void Save(ZSaveGame* save);
    virtual void Load(ZLoadGame* load);
    virtual void Load2(ZLoadGame* load);
    virtual void FrameUpdate();
    virtual void BeginScene() {}
    virtual void EndScene() {}
    virtual bool Update();
    virtual ~ZDrawBaseGeoms();
    virtual void RemoveBaseGeom(ZBaseGeom*);
    ZLightEntry* GetLightBaseGeomsRunData(unsigned int* count);
    ZDrawEntry* GetDrawEntry(const ZBaseGeom* geom) const;
    ZDrawEntry* GetDrawEntry(unsigned short id) const;
    void LightLeave(const ZLightEntry* light);
    void AddFreeDrawId(unsigned short id);
    ZLightEntry* AddLightEntry();
    void AddFreeLight(ZLightEntry* light);
    float CalcLightInterpolationPercent(ZDrawEntry* entry);
    unsigned int GetShadowCasters(ZBaseGeom** result) const;
    float CasterShadowInsensitivity(const ZBaseGeom* geom) const;
    bool ValidateCaster(const ZBaseGeom* geom) const;
    bool ValidateReceiver(const ZBaseGeom* geom) const;
    void UpdateEnters();
    void CleanAllDrawPointers();
    void ForceAllLeave();
    void Notify(ZBaseGeom*, unsigned char lod, SDrawOrderEntryData* data);
    void CreateDefaultBones(ZBone* bones, ZLNKOBJ* geometry);

    unsigned int m_frame;
    int m_queueEnd;
    int m_queueStart;
    int m_enterCursor;
    int m_lastIndex;
    int m_freeHead;
    int m_freeTail;
    int m_removedCount;
    unsigned int m_removedLifetimeFrames;
    unsigned int m_queueLifetimeFrames;
    unsigned int m_shadowCount;
    unsigned int m_boneCount;
    unsigned short m_removed[MaxDrawEntries];
    unsigned short m_freeIndices[MaxDrawEntries];
    ZDrawEntry m_records[MaxDrawEntries];
    ZBaseGeom* m_queue[MaxDrawEntries];
    ZDrawEntry* m_shadows[MaxShadowCasters];
    ZDrawEntry* m_bones[MaxBoneObjects];
    unsigned int m_lightCount;
    ZLightEntry m_lights[256];

private:
    void ReleaseDrawEntry(ZBaseGeom* geom, ZDrawEntry* entry);
};

class ZRender
{
public:
    ZRender(void* context, void* value);
    virtual ~ZRender();
    virtual bool IsWideScreen();
    virtual ZDrawEntry* GetDrawEntry(const ZBaseGeom*) const;
    virtual void AllocateDrawBuffers();
    virtual void FreeDrawBuffers();
    virtual void InvalidateDraw() {}
    virtual void FadeScreen(float value, unsigned int color) {}
    virtual int LockDrawBaseGeomsBuffer(void**)
    {
        ModuleDebugBreak();
        return 0;
    }
    virtual void UnlockDrawBaseGeomsBuffer() {}
    virtual void PresentFrame() = 0;
    virtual void BeginCamera(const ZCAMERA* camera, unsigned int mode);
    virtual void EndCamera();
    virtual void FlushPrims();
    virtual void GetClippedPrimTriangles(REFTAB* output, unsigned int count, float* planes,
        unsigned int handle, const float* axes, const float* position, ZCAMERA* camera, ZBoneModifyBase* factory);
    virtual bool BackupBufferExists();
    virtual void MakeBackupBuffer() {}
    virtual void FreeBackupBuffer() {}
    virtual void RestoreBackupBuffer() {}
    virtual void DrawTextLayer(char*, int, int) {}
    virtual void DrawMemory(const unsigned int* pointer, unsigned int size) {}
    virtual void DrawMemory();
    virtual void DrawTimeBar();
    virtual void TogglePALvsNTSC() {}
    virtual void ResetFadeingLights(ZLNKOBJ* owner) {}
    virtual void ConsoleDraw() {}
    virtual void SetKeepInside(bool enabled) {}
    virtual bool GetKeepInside() const { return false; }
    virtual void Dump(const char* filename) {}
    virtual void RemoveCameraList();
    virtual LINKSORTREFTAB* GetCameraList() const;
    virtual void SetCameraList(LINKSORTREFTAB*);
    virtual void AddCamera(ZCAMERA*, float);
    virtual void InitCamera(ZCAMERA*);
    virtual unsigned int GetCamera(int) const;
    virtual void RemoveCamera(ZCAMERA*);
    virtual void RemoveCameras();
    virtual bool ChkCamera(ZCAMERA*) const;
    virtual void SetCameraPrio(ZCAMERA*, float);
    virtual bool BeginScene();
    virtual bool EndScene();
    bool ConsoleDrawEnabled() const;
    bool TextDisplayEnabled() const;
    bool TimeCountersEnabled() const;
    bool MemoryDisplayEnabled() const;
    virtual void Update();
    virtual void UpdateCamera(ZCAMERA*);
    virtual void UpdateCameras();
    virtual void HandleShadows() {}
    virtual int GetSizeX() const;
    virtual int GetSizeY() const;
    virtual void SetSize(int, int);
    virtual float ScreenAspectXY() const
    {
        return static_cast<float>(m_renderDimensions[0]) / m_renderDimensions[1];
    }
    virtual float PixelAspectXY() const;
    virtual int GetTextSizeX() const;
    virtual int GetTextSizeY() const;
    virtual float GetLetterSizeX() const;
    virtual float GetLetterSizeY() const;
    virtual void SetFontSize(const float*);
    virtual void GetFontSize(float*) const;
    virtual void SetEnvironment(float, int) {}
    virtual void PlotStatCounters(int) {}
    virtual void GetMouse(float*) const;
    virtual void GetMouse3D(float*) const;
    virtual void DrawCursor(int) = 0;
    virtual void __cdecl UPlotF(int, int, const char*, ...);
    virtual void __cdecl UPlotFNxt(const char*, ...);
    virtual void NotifyEditor(float*, float*, float*);
    virtual void SetLOD(unsigned int selection);
    virtual unsigned int LOD() const { return g_pSysInterface->m_lod; }
    virtual void SetViewport(float x, float y, float width, float height) {}
    virtual void ClearViewport(unsigned int buffers, unsigned int color) {}
    virtual void SetState() {}
    virtual void ResetState() {}
    virtual void PushState() {}
    virtual void PopState() {}
    virtual void SetProjection(float left, float right, float bottom, float top,
        float nearZ, float farZ, bool orthographic) {}
    virtual void SetModelView(const float* axes, const float* position, float offset, float scale) {}
    virtual void SetFog(float, float, unsigned int) {}
    virtual void SetDepthWrite(bool) {}
    virtual void SetDepthTest(bool) {}
    virtual void SetCulling(bool) {}
    virtual void CreateLetter(WorkPolyDat*, unsigned char) const {}
    virtual void RoundToPixel(float* position) const;
    virtual void InitDrawGeom(ZCAMERA*) {}
    virtual void CloseDrawGeom() {}
    virtual void DrawGeom(ZGEOM*) {}
    virtual const char* GetRenderName();
    virtual void InitSelectUpdate(REFTAB* output, unsigned int count, float* planes, ZCAMERA* camera) {}
    virtual void CloseSelectUpdate() {}
    virtual void AddLightPrim(ZBaseGeom*, const float*, const float*);
    virtual ZBaseGeom* AddEnvironmentLightPrim(ZBaseGeom*, const float*, const float*);
    virtual void DrawUniformPrim(unsigned int index, const float* axes, const float* position, float factor, ZCAMERA* view);
    virtual void DrawScaledPrim(unsigned int index, const float* axes, const float* position, const float* scale);
    virtual bool AttachPrim(ZBaseGeom* geometry, unsigned int handle) = 0;
    virtual bool DetachPrim(ZBaseGeom* geometry, unsigned int handle) = 0;
    // VC6 emits these overloads in reverse order. The three-argument slot is +0x16c.
    virtual void DrawPrim(unsigned int handle, const float* axes, const float* position,
        const float* center, float radius);
    virtual void DrawPrim(unsigned int handle, const float* axes, const float* position);
    virtual void DrawBaseGeom(ZBaseGeom* descriptor, const float* axes, const float* position);
    virtual void DrawBaseGeomBones(ZBaseGeom* descriptor, const float* axes, const float* position, ZBoneModifyBase* factory);
    SDrawOrderEntryData* AddDrawOrderPrim(unsigned int handle, const float* axes, const float* position,
        const float* center, float radius);
    virtual void DrawSpriteArrayUV(unsigned int handle, const float* axes, const float* position,
        const float* center, float radius, const SSpriteArray* sprites);
    virtual void DrawSpriteArrayRaw(unsigned int handle, const float* axes, const float* position,
        const float* center, float radius, const SSpriteArray* sprites);
    virtual void DrawSpriteArray(unsigned int handle, const float* axes, const float* position,
        const float* center, float radius, const SSpriteArray* sprites);
    virtual void DrawSpriteArrayBox(unsigned int handle, const float* axes, const float* position,
        const float* center, float radius, const SSpriteArrayBox* sprites);
    virtual void DrawBasePrim(unsigned int index, const float* axes, const float* position);
    virtual void DrawBoxPrim(const float* axes, const float* position, const float* scale);
    virtual void DrawPyramidPrim(const float* axes, const float* position, const float* scale);
    virtual void DrawSquarePrim(const float* axes, const float* position, const float* scale);
    virtual void DrawConePrim(const float* axes, const float* position, const float* scale);
    virtual void DrawArcPrim(const float* axes, const float* position, const float* scale);
    virtual void DrawMatPrim(const float* axes, const float* position, ZCAMERA* view);
    virtual void DrawGridPrim(const float* axes, const float* position, const float* scale);
    virtual void DrawSpherePrim(const float* axes, const float* position, const float* scale);
    virtual void DrawTrianglePrim(const float* a, const float* b, const float* c, unsigned int index);
    virtual void DrawLinePrim(const float* start, const float* end, unsigned int index);
    virtual void DrawSpotPrim(const float* axes, const float* position, ZCAMERA* view, bool selected);
    virtual void DrawSpotHotSpotPrim(const float* axes, const float* position, float angle, float radius);
    virtual void DrawSpotFallOffPrim(const float* axes, const float* position, float angle, float radius);
    virtual void DrawSquareSpotHotSpotPrim(const float* axes, const float* position, float angle, float radius, float aspect);
    virtual void DrawSquareSpotFallOffPrim(const float* axes, const float* position, float angle, float radius, float aspect);
    virtual void DrawOmniPrim(const float* axes, const float* position, ZCAMERA* view, bool selected);
    virtual void DrawOmniHotSpotPrim(const float* axes, const float* position, const float* scale);
    virtual void DrawOmniFallOffPrim(const float* axes, const float* position, const float* scale);
    virtual void DrawDirectFallOffPrim(const float* axes, const float* position, const float* scale);
    virtual void DrawDirectHotSpotPrim(const float* axes, const float* position, const float* scale);
    virtual void DrawCameraPrim(const float* axes, const float* position, ZCAMERA* view, bool selected);
    virtual void DrawCameraFovPrim(const float* axes, const float* position, const float* scale);
    virtual void DrawSoundHotSpotPrim(const float* axes, const float* position, float angle, float radius);
    virtual void DrawSoundFallOffPrim(const float* axes, const float* position, float angle, float radius);
    virtual void DrawSoundPrim(const float* axes, const float* position, ZCAMERA* view, bool selected);
    virtual void DrawSphereConePrims(unsigned int first, unsigned int second, const float* axes, const float* position, float angle, float radius);
    virtual void DrawSquareConePrims(unsigned int first, unsigned int second, const float* axes, const float* position, float angle, float radius, float aspect);
    virtual void DrawSelectGroupPrim(const float* axes, const float* position, const float* scale);
    virtual void DrawSelectGeomPrim(const float* axes, const float* position, const float* scale);
    virtual void DrawDebugGeoms(const float* transform, const float* position,
        REFTAB* lines, REFTAB* triangles, REFTAB* boxes);
    virtual void ProgressBar(float percent, unsigned int firstColor, unsigned int secondColor) {}
    virtual void RemoveBaseGeom(ZBaseGeom*);
    virtual void ChangePrim(ZBaseGeom*, unsigned int);
    void SetInCutSequence(bool enable)
    {
        if (enable)
            ++m_cutSequenceCount;
        else
            --m_cutSequenceCount;
    }
    virtual void BeginShadows();
    virtual void AddShadow(ZBaseGeom*, ZBaseGeom*, ZBaseGeom*, ZBaseGeom**, unsigned int);
    virtual void EndShadows();
    bool GetBaseGeomEnvironment(float* direction, float* front, float* back,
        ZBaseGeom* geometry, const SDrawOrderEntryData* submission);
    virtual ZBaseGeom* GetBaseGeomEnvironment(ZBaseGeom*, const SDrawOrderEntryData*);
    virtual void SetEditCursor(int);
    virtual int GetEditCursor();
    virtual bool Save(ZSaveGame* serializer);
    virtual bool Load(ZLoadGame* serializer);
    virtual void Load2(ZLoadGame* serializer);
    virtual unsigned int SetMaxFrameInterval(unsigned int value);
    virtual void UpdateShortCuts() {}
    virtual void UpdateLight(SDrawOrderList* group) {}
    virtual void FlushPrimsWithTypeStrip(SDrawOrderList* group) {}
    virtual void FlushPrimsStrip(SDrawOrderList* group) {}
    virtual void FlushPrimsSprite(SDrawOrderList* group) {}
    virtual void FlushPrimsLineStrip(SDrawOrderList* group) {}
    virtual void FlushPrimsSplines(SDrawOrderList* group) {}
    virtual void FlushPrimsBones(SDrawOrderList* group) {}
    virtual void UpdateBoneModifiers(SDrawOrderList* group) {}
    virtual void FlushDebugGeoms() {}
    virtual void SortByTexture(SDrawOrderList* group) {}
    virtual bool ShadowMode() const;
    typedef void (ZRender::*FLUSHFUNC)(SDrawOrderList*);
    void* m_value;
    ZRender* m_previous;
    ZRender* m_next;
    // Night vision, scope and map views set this. Its rendering effect is unknown.
    bool m_overlayView;
    bool m_forceLightUpdate;
    float m_lightMultiplier;
    bool m_shadowMode;
    FLUSHFUNC m_groupCallbacks[SDrawTypeList::GroupCount];
    ZCAMERA* m_sceneCamera;
    float m_depthScale;
    unsigned int m_environmentLightDrawId;
    bool m_initialized;
    unsigned int m_triangles;
    unsigned int m_boneTriangles;
    unsigned int m_stripCount;
    unsigned int m_submissionCount;
    unsigned int m_primitiveCount;
    unsigned int m_textureBinds;
    unsigned int m_boneSubmissions;
    unsigned int m_boneCount;
    unsigned int m_maxFrameInterval;
    float m_cursorX;
    float m_cursorY;
    unsigned int m_mouseScreenX;
    unsigned int m_mouseScreenY;
    float m_showCursor;
    char* m_textBuffer;
    int m_textLine;
    int m_previousTextLine;
    unsigned int m_refreshRate;
    bool m_toggleConsole;
    int m_renderDimensions[2];
    LINKSORTREFTAB* m_cameraList;
    // OpenGL saves and restores a 209-byte state for nonzero indices.
    unsigned int m_stateIndex;
    float m_fontScaleX;
    float m_fontScaleY;
    SDrawTypeList* m_drawLists;
    SDrawTypeList* m_activeDrawLists;
    SDrawOrderEntry** m_stripBuckets;
    SDrawOrderEntry** m_spriteBuckets;
    SDrawOrderEntry** m_sharedBuckets;
    ZDrawBaseGeoms* m_cache;
    unsigned char* m_lodTable;
    SRenderDebugGeoms m_debugGeoms;
    unsigned int m_cutSequenceCount;
    bool m_cutSequenceLights;
    bool m_cameraChanged;
    bool m_cameraActive;
    CConsoleCommand* m_debugCommand;
    CConsoleCommand* m_timersCommand;
    CConsoleCommand* m_timeMultiplierCommand;
    CConsoleCommand* m_showCursorCommand;
    CConsoleCommand* m_displayMemoryCommand;
    CConsoleCommand* m_showFrameRateCommand;
    CConsoleCommand* m_fontSizeCommand;

    // Windows camera Update writes through +0x130. Ownership of the
    // intervening window fields within the renderer hierarchy is provisional.
protected:
    unsigned char m_unknown_0118[12];
    HINSTANCE__* m_context;
    HWND__* m_window;
    HWND__* m_parent;
public:
    HWND__* GetWindowHandle() const { return m_window; }

    unsigned int m_nightVision;

private:
    SDrawOrderEntryData* SubmitBaseGeom(ZBaseGeom* descriptor, const float* axes, const float* position);
    static SPrimHeaderStrip* PrimitiveBounds(unsigned int handle);
};
#pragma pack(pop)

inline bool ZRender::ShadowMode() const { return m_shadowMode; }

inline const char* ZRender::GetRenderName()
{
    return 0;
}

inline void ZRender::BeginShadows() {}
inline void ZRender::AddShadow(ZBaseGeom*, ZBaseGeom*, ZBaseGeom*, ZBaseGeom**, unsigned int) {}
inline void ZRender::EndShadows() {}

#endif
