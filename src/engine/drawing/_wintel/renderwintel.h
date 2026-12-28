#ifndef REH2_RENDER_WINTEL_H
#define REH2_RENDER_WINTEL_H

#include "engine/drawing/renderwin.h"
#include <windows.h>

#pragma pack(push, 1)
class ZRenderD3DResourceParent : public ZRenderD3DWindowState
{
public:
    // Three rows of four floats each, including translation.
    typedef float BoneTransform[12];
    // Provisional extent of the Windows skinning and clipping workspaces.
    typedef BoneTransform BoneTransformBuffer[12288];

    ZRenderD3DResourceParent(HINSTANCE context, HWND parent);
    virtual ~ZRenderD3DResourceParent();
    virtual void BeginCamera(const ZCAMERA* camera, unsigned int mode);
    virtual void EndCamera();
    virtual void FlushPrims();
    virtual void GetClippedPrimTriangles(REFTAB* output, unsigned int count, float* planes,
        unsigned int handle, const float* axes, const float* position, ZCAMERA* camera, ZBoneModifyBase* factory);
    virtual void DrawTextLayer(char*, int, int);
    virtual void SetKeepInside(bool enabled);
    virtual bool GetKeepInside() const;
    virtual void DrawCursor(int) {}
    virtual void NotifyEditor(float*, float*, float*);
    virtual void InitSelectUpdate(REFTAB* output, unsigned int count, float* planes, ZCAMERA* camera);
    virtual void CloseSelectUpdate();
    // VC6 emits these overloads in reverse order. The three-argument slot is +0x16c.
    virtual void DrawPrim(unsigned int handle, const float* axes, const float* position,
        const float* center, float radius);
    virtual void DrawPrim(unsigned int handle, const float* axes, const float* position);
    virtual void DrawBaseGeom(ZBaseGeom* descriptor, const float* axes, const float* position);
    virtual void DrawBaseGeomBones(ZBaseGeom* descriptor, const float* axes, const float* position, ZBoneModifyBase* factory);
    virtual void UpdateShortCuts();
    virtual void SetRendererName(const char* name);
    virtual void SetDisplayMode(const SDisplayMode* mode);
    virtual const SDisplayMode* GetDisplayModes();
    virtual void Reserved2A8() {}
    virtual bool CreateRenderWindow(const char* className, const char* title, DWORD style,
        DWORD extended, const RECT* area, HWND parent, unsigned int unused);
    virtual void ShowRenderWindow(int);
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
    virtual LRESULT Dispatch(UINT message, WPARAM wparam, LPARAM lparam);
    virtual void OnCreate(int);
    virtual void OnClose();
    // Provisional names from the Win32 message dispatcher and both vtables.
    virtual void KeyDown(int key, int flags);
    virtual void KeyUp(int key, int flags);
    virtual void LeftButtonDown(int buttons, int x, int y);
    virtual void LeftButtonUp(int buttons, int x, int y);
    virtual void LeftButtonDoubleClick(int buttons, int x, int y);
    virtual void RightButtonDown(int buttons, int x, int y);
    virtual void RightButtonUp(int buttons, int x, int y);
    virtual void MiddleButtonDown(int buttons, int x, int y);
    virtual void MiddleButtonUp(int buttons, int x, int y);
    virtual void MouseMove(int buttons, int x, int y);
    virtual void MouseWheel(int delta);
    virtual int OnSetCursor();
    virtual void RestoreFocus();
    virtual void RestoreCursor();
    virtual void OnPaint(HDC dc) = 0;
    virtual void OnSize(int, int) = 0;
    virtual void Character(int key, int flags);
    bool AcceptMouseButton() const;
    void ConfigureWindow(const char* title);
    void CaptureInput();
    void ReleaseCaptureState();
    // Provisional from the earlier OpenGL override. Bits 16..18 suppress edges.
    virtual void DrawTriangleEdges(const float (*triangle)[3], unsigned int flags);
    // Provisional names for the Windows strip and triangle clipping slots.
    virtual void ClipTriangleStrip(REFTAB* output, const float* planes, int planeCount,
        const float (*vertices)[4], int count, bool markEdges);
    virtual void ClipTriangle(REFTAB* output, const float* planes, int planeCount,
        const float (*triangle)[3], const float (*original)[3], bool markEdges);
    virtual void InitializeDevice() = 0;
    virtual void ShutdownDevice() = 0;
    virtual void CheckPixelFormat(HDC dc);
    virtual void GetRenderRect(RECT* result);
    virtual void Reserved320() {}
    virtual void ApplyMeshRenderState(unsigned int flags, unsigned int color, unsigned int alphaRef);
    // Provisional names and argument types from the earlier D3D and GL
    // calls. Retail retains the empty defaults in both Windows tables.
    virtual void SetTexture(unsigned int textureId) {}
    virtual void SetLighting(bool enabled, SDrawOrderEntryData* data) {}
    // Provisional Windows name and vertex type from the +0x330 callers.
    virtual void DrawIndexedMesh(int primitive, ZRenderD3DMeshVertex* vertices,
        unsigned int vertexCount, unsigned short* indices, unsigned int indexCount);
    virtual void DrawSpriteBoxes(const float* matrix, const float* position,
        const SSpriteArrayBox** boxes, unsigned int count);
    // Provisional Windows slot. Null corners select the expanded quad records.
    virtual void DrawSpriteQuads(const ZRenderD3DScaledSprite* input, unsigned int count,
        const float (*corners)[3], unsigned int color);
    // Provisional names from the earlier Windows screenshot hooks.
    virtual void DumpCubeMap(const char* filename);
    virtual void UpdateAndDump(const char* filename);
protected:
    void DrawPolyLimitWarning();
    void SetTextViewport(float& width, float& height);
    void DrawTextRows(char* text, int columns, int rows, const float& width, const float& height, bool direct);

    bool m_keepInside;
    bool m_flag;
    struct DrawPlanes
    {
        REFTAB* output;
        unsigned int count;
        float* planes;
        ZCAMERA* camera;
    };
    DrawPlanes* m_drawPlanes;
    inline void SelectPrim(unsigned int handle, const float* axes,
        const float* position, ZBoneModifyBase* factory);
    // Both OpenGL devices store GetWindowDC here for both paint calls.
    HDC m_windowDC;
    HCURSOR m_cursor;
    // The OpenGL backup pass uses these bounds to restore the changed region.
    float m_backupLeft;
    float m_backupRight;
    float m_backupBottom;
    float m_backupTop;
    unsigned char m_frameRates[128];
    unsigned int m_nextFrameRate;
    unsigned int m_polyLimit;
    CConsoleCommand* m_fogOverrideCommand;
    CConsoleCommand* m_fogNearCommand;
    CConsoleCommand* m_fogFarCommand;
};
#pragma pack(pop)

// The defining unit emits these inline defaults at its end.
#ifndef REH2_RENDER_WINTEL_CPP
#include "renderwintel_defaults.inl"
#endif

#endif
