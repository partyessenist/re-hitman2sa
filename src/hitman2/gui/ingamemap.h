#ifndef REH2_INGAMEMAP_H
#define REH2_INGAMEMAP_H

#include "engine/zwindows/zwindow.h"
#include "engine/zwindows/winevents.h"

#include "engine/geomsbase/zstdobj.h"
#include "engine/zstdlib/ztreftab.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"

class CMapIconDraw : public ZSTDOBJ
{
public:
    CMapIconDraw(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* geom)
        : ZSTDOBJ(info, name, geom)
    {
        SetSceneGeomRef("rmapicondraw", this);
    }
    virtual void ClassInit();
    virtual void CopyDataBlock(DBLK*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void CalcCenSize();
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    void AddIcon(REF iconRef, REF targetRef);

    struct SIcon
    {
        REF iconRef;
        REF targetRef;
    };
    ZStackArray<256, SIcon> m_icons;
    float m_scale;
};

#pragma pack(push, 1)
// The first word is the REFTAB key and may be zero. Field names are inferred.
struct SMapGroup
{
    REF worldGroup;
    REF displayGroup;
    const char* name;
    int index;
};

class CIngameMap : public CWinEvent<ZWINDOW>
{
public:
    CIngameMap();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void Load3();
    virtual void FrameUpdate();
    virtual void Init2();
    virtual void End();
    virtual void Init(ZWINDOW*, DBREAD&);
    virtual bool OnCommand(unsigned int);
    virtual bool OnKeyUp(unsigned int);
    virtual bool OnKeyDown(unsigned int);
    virtual bool OnWindowOpen(unsigned int, bool);
    virtual bool OnWindowClose(unsigned int, bool);
    virtual void AddMapGroup(REF displayRef, const char* name, REF worldRef);
    virtual void OpenMap();
    virtual void CloseMap();

    SMapGroup* GetDefaultMap();
    void ActivateIcons(bool active);
    void InitSoundIdx();
    void ReadInput(DBREAD&);
    void InitZoomPanLimits();
    static bool __fastcall IsOutsideFrame(float x, float y, bool legend);
    void HideAll();
    void InitMapButtons();
    void ScaleSubs();
    void PlaySound(int wave);
    void SetButtonTextId(unsigned int ref, const char* text);
    void ReassignCurrentMapAfterLoad();
    void UpdateMapPosition(float x, float z, float distance, bool centerMouse);
    SMapGroup* FindMapGroup(ZGEOM* geom);
    void SetCurrentMap(SMapGroup*, bool);
    void UpdateIconPositions(float scale);
    void AddIcon(REF objectRef);
    void RemoveIcon(REF objectRef);

    SREF m_sound;
    TIMETYPE m_time;
    // Provisional member names follow the packed controls in both versions.
    // The overlay root is Scope_10_Map. Legend is a button on Windows
    // and a window group on PS2.
    // The input block has its own destructor at 0x53f0e0.
    struct SStaticInput
    {
        REF backgroundCamera;
        REF mapCamera;
        REF overlayCamera;
        REF iconRoot;
        REF referenceCamera;
        REF zoomCursor;
        REF panCursor;
        REF backgroundRoot;
        REF overlayRoot;
        REF zoomBox;
        REF mapFrame1;
        REF mapFrame2;
        REF legendFrame1;
        REF legendFrame2;
        REF mapNameButton;
        REF legendControl;
        REFTAB32 buttons;
        SMapGroup legend;
    } m_input;
    int m_soundSet;
    int m_cursor;
    int m_enter;
    int m_exit;
    int m_zoom;
    unsigned int m_reference;
    REFTAB m_groups;
    int m_displayCount;
    CMapIconDraw* m_iconDraw;
    REFTAB32 m_mapObjectRefs;
    struct
    {
        float x, z;
        float offsetX;
        float offsetY;
        float savedMouseDelta[2];
        float cameraPoint[3];
        float rootPosition[3];
        float minimum[3];
        float maximum[3];
        float matrix[9];
        float scaleFrom;
        float scaleTo;
        float zoomDistance;
        float zoomProgress;
        float scaleX;
        float scaleY;
        float dragX;
        float dragY;
        float unknown_02ea;
    } m_view;
    struct
    {
        unsigned char selecting : 1;
        unsigned char overview : 1;
        unsigned char restoreScope : 1;
        unsigned char playZoomSound : 1;
        unsigned char open : 1;
        unsigned char moved : 1;
        unsigned char dragging : 1;
        unsigned char savedOverlayView : 1;
    } m_mapFlags;
    unsigned int m_savedMaxFrameInterval;
    SMapGroup* m_current;
    SMapGroup* m_previous;
    REF m_savedDisplay;
    REF m_savedWorld;
};
#pragma pack(pop)

// Pass the scene reference by const reference to preserve Init2's 0x84-byte
// stack frame. VC6 adds a word if the CComRead temporary lives in the helper.
static inline CIngameMap* GetIngameMap(
    const REF& ref = ReadSceneCom("rIngameMap"))
{
    return static_cast<CIngameMap*>(ResolveReference(ref));
}

#endif
