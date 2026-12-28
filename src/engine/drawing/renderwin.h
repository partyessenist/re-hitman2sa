#ifndef REH2_RENDER_WIN_H
#define REH2_RENDER_WIN_H

#include "engine/drawing/renderbase.h"

// Provisional Windows display settings at slots +0x26c through +0x278.
struct SDisplayMode
{
    int width;
    int height;
    int colorBits;
    int fullscreen;
};

// Provisional Windows names shared by the device, configuration
// writer and graphics menu. Option IDs and capability bits differ.
namespace RenderOption
{
    enum
    {
        Anisotropy = 1,
        Multisample = 2,
        DXT = 3,
        Gamma = 6,  // SetRenderOption receives the address of a float.
        EMBM = 7,
        Trilinear = 8,
        LevelOfDetail = 9
    };
}

struct SRenderCapabilities
{
    enum
    {
        Anisotropy = 1,
        Multisample = 2,
        EMBM = 4,
        DXT = 8,
        Trilinear = 16
    };

    unsigned int flags;
    unsigned int sampleMask;  // Bit n-1 means n samples.
};

class REFTAB;
struct ZRenderD3DMeshRecord;
struct ZRenderD3DScaledSprite;
struct ZRenderD3DMeshVertex;
struct IDirect3DDevice8;
struct SDrawOrderEntry;
struct ZRenderD3DSubmissionLights;
struct ZRenderD3DObjectLight;
struct SPrimLight;
class ZRenderD3DLegacyVertexBuffer;
class ZRenderD3DLegacyIndexBuffer;
class ZRenderD3DVertexBufferObject;
class ZRenderD3DIndexBufferObject;
class ZRenderD3DTextureObject;

#pragma pack(push, 1)

// Constructor-chain boundaries follow the observed field ranges. Unknown
// fields stay opaque until their owning methods are reconstructed.
class ZRenderD3DWindowState : public ZRender
{
public:
    ZRenderD3DWindowState(HINSTANCE__* context, HWND__* parent);
    virtual ~ZRenderD3DWindowState();
    virtual void AllocateDrawBuffers();
    virtual void FreeDrawBuffers();
    virtual void BeginCamera(const ZCAMERA* camera, unsigned int mode);
    virtual void EndCamera();
    virtual bool BeginScene();
    virtual void Update();
    virtual void UpdateCamera(ZCAMERA*);
    virtual void HandleShadows();
    virtual void PlotStatCounters(int);
    virtual bool AttachPrim(ZBaseGeom* geometry, unsigned int handle);
    virtual bool DetachPrim(ZBaseGeom* geometry, unsigned int handle);
    virtual void FlushPrimsWithTypeStrip(SDrawOrderList* group);
    virtual void UpdateBoneModifiers(SDrawOrderList* group);
    virtual void SortByTexture(SDrawOrderList* group);
    void PrepareIndexedGroup(SDrawOrderList* group);
    virtual void SetRendererName(const char* name) {}
    // Only the Windows stack argument size is known.
    virtual void Reserved270(unsigned int) {}
    virtual void SetDisplayMode(const SDisplayMode* mode) {}
    virtual const SDisplayMode* GetDisplayModes();
    virtual void QueryCapabilities(SRenderCapabilities* result) {}
    virtual void SetRenderOption(unsigned int, unsigned int);
    virtual void GetRenderOption(int, int*);
    virtual bool SetFogEnabled(bool);
    virtual unsigned int GetTextureStageCount();
    virtual void SetTextureStageCount(unsigned int count);
    virtual ZRenderD3DWindowState* GetWindowState();
    // Provisional Windows names from option 6 and the r_gamma command.
    virtual void SetGamma(float gamma);
    virtual float GetGamma();
    virtual void UpdateLightForBones(SDrawOrderList* group);
    virtual void BuildSubmissionLights(SDrawOrderEntryData* submission, ZRenderD3DSubmissionLights* output);
    const unsigned int* FilterLightNodes(ZBaseGeom* geometry, unsigned int* count,
        SDrawOrderEntryData* submission);
    unsigned int PrepareObjectLights(ZRenderD3DObjectLight* output, SDrawOrderEntryData* submission);
    void CollectLightRecords(SDrawOrderEntryData* submission, SPrimLight** records,
        ZBaseGeom** nodes, unsigned int* count);
protected:
    unsigned char m_shadowBuffer[0x1000];
    int m_sceneMode;
    // Earlier OpenGL inserts the low 24 bits of each mode when r_show_draw_modes is set.
    REFTAB* m_drawModes;
    unsigned int m_value;
    unsigned int m_triangleAdjustment;
    unsigned int m_boneTriangleAdjustment;
    unsigned int m_renderFlags;
    unsigned int m_disabledFeatures;
    unsigned int m_cameraDisabledFeatures;
    unsigned int m_enabledFeatures;
    bool m_markClipEdges;
    unsigned char m_unknown_1159[0x4];
    // The earlier renderers index these colors by timer graph group.
    unsigned int m_timerColors[6];
    // Earlier child windows save a query result after Update on
    // mouse-down. Retail retains only the clears. Name provisional.
    bool m_buttonQuery;
    bool m_mouseCaptured;
    ZRenderD3DSubmissionLights* m_submissionLights;
    unsigned int m_textureStages;
    unsigned int m_previousMouseScreenX;
    unsigned int m_previousMouseScreenY;
    // Provisional backup storage. All four constructors zero the
    // pair. Both OpenGL devices allocate four bytes per pixel for each.
    unsigned char* m_backupPixels;
    unsigned char* m_backupScratch;
    int m_backupWidth;
    int m_backupHeight;
    bool m_inputBlocked;
    ZRenderD3DWindowState* m_self;
    unsigned char m_unknown_119c[0x30];
    CConsoleCommand* m_gammaCommand;
    CConsoleCommand* m_fogCommand;
    CConsoleCommand* m_showDrawModesCommand;
};

#pragma pack(pop)

// Provisional Windows renderer interface used by the options menu.
typedef ZRenderD3DWindowState ZRenderWin;

// The defining unit emits these inline defaults at its end.
#ifndef REH2_RENDER_D3D_WINDOW_STATE_CPP
#include "renderwin_default.inl"
#endif

#endif
