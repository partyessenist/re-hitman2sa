#ifndef REH2_GFXHANDLER_HITMAN2_H
#define REH2_GFXHANDLER_HITMAN2_H

#include "engine/zwindows/wingfx.h"
#include "engine/zwindows/zbutton.h"
#include "engine/zwindows/zslider.h"

class CHM2Button;

class CGfxHandlerHitman2 : public ZWinGfxHandler
{
public:
    enum { TypeID = 0x10041a };

    CGfxHandlerHitman2(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~CGfxHandlerHitman2();
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual CHM2Button* CreateTextButton(ZWINGROUP*, const char*, unsigned int, unsigned int,
        unsigned int, unsigned int, int);

    REF m_selectionFrame;
    REF m_selectButton;
};

#pragma pack(push, 1)
class CHM2Control
{
public:
    virtual ZCONTROL* GetBaseControl() const = 0;
    virtual ZFRAME* GetSelectionFrame() const;
    virtual unsigned int GetStateColor(unsigned int state) const;
    void HM2CopyDataBlock(DBLK*);
    void HM2CopyData(const CHM2Control*);
    bool HM2Save(ZSaveGame*);
    bool HM2Load(ZLoadGame*);
    void HM2UpdateStateGraphics(unsigned int);
    ZWINOBJ* GetSubObject();
    void CalcPosScale(ZCAMERA*, const float*, const float*, float (&)[3], float (&)[3], float (&)[9]);
    void GetHM2MouseColi(SMouseColi*, float*, float*);
    void SetDimensions(unsigned int, unsigned int, int);

    unsigned int m_width;
    unsigned int m_height;
    int m_offset;
};

class CHM2Button : public ZBUTTON, public CHM2Control
{
public:
    enum { TypeID = 0x10042b };

    CHM2Button(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ZCONTROL* GetBaseControl() const { return const_cast<CHM2Button*>(this); }
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void UpdateStateGraphics(unsigned int);
    virtual void GetMouseColi(SMouseColi*, float*, float*);
};

class CHM2Slider : public ZSlider, public CHM2Control
{
public:
    enum { TypeID = 0x10042c };

    CHM2Slider(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ZCONTROL* GetBaseControl() const { return const_cast<CHM2Slider*>(this); }
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void UpdateStateGraphics(unsigned int);
    virtual void GetMouseColi(SMouseColi*, float*, float*);
    virtual int GetXOffset() const { return m_xOffset; }

    int m_xOffset;
};

class CHM2ButtonCustom : public CHM2Button
{
public:
    enum { TypeID = 0x10042d };

    CHM2ButtonCustom(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ZFRAME* GetSelectionFrame() const;
    virtual unsigned int GetStateColor(unsigned int) const;
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    struct Style
    {
        unsigned int normal;
        unsigned int pushed;
        unsigned int focused;
        unsigned int disabled;
        REF frame;
    };
    Style m_style;
};
#pragma pack(pop)

#endif
