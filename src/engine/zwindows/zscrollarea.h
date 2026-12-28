#ifndef REH2_ZSCROLLAREA_H
#define REH2_ZSCROLLAREA_H

#include "engine/zwindows/zcontrol.h"
#include "engine/zstdlib/zmath.h"

#pragma pack(push, 1)
class ZScrollArea : public ZCONTROL
{
public:
    enum { TypeID = 0x10003b };

    ZScrollArea(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZScrollArea();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void ClassFrameUpdate();
    virtual void CopyDataBlock(DBLK*);
    virtual void Hide(bool);
    virtual bool OnScrollbarChange(unsigned int, float);
    virtual void AttachGeom(ZBaseGeom*, bool, bool);
    virtual void CalcRealCenSize(float*, float*) const;

    virtual void PositionUpdate(bool);
    virtual void CreateCamera();
    virtual void EnableCamera();
    virtual void DisableCamera();
    virtual void DestroyCamera();
    virtual void SetupCamera(ZCAMERA*);
    virtual void ShowHideScrollbar();
    virtual void ScrollToAbs(float, bool);
    virtual void SetHeight(int);
    virtual void SetWidth(int);
    virtual void SetDimensions(float*);
    virtual void SetScrollbar(ZScrollbar*);
    virtual int GetContentHeight()
    {
        RecalcMaxMin();
        return (int)float_floor(m_pBaseGeom->Size()[1] * 2);
    }
    virtual void SetCameraPri(unsigned int);

    // Provisional inline accessors. Their call boundaries affect VC6 evaluation order.
    int GetWidth() const { return (int)m_dimensions[0]; }
    int GetHeight() const { return (int)m_dimensions[1]; }

    ZScrollbar* m_scrollbar;
    ZCAMERA* m_camera;
    unsigned int m_priority;
    float m_dimensions[2];
    float m_scroll;
    bool m_active;
};
#pragma pack(pop)

#endif
