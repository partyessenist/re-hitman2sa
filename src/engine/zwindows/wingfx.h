#ifndef REH2_WINGFX_H
#define REH2_WINGFX_H

#include "engine/ref.h"
#include "engine/zwindows/interface.h"
#include "engine/zwindows/controlstate.h"

class ZCONTROL;
class ZBUTTON;
class ZPANEL;
class ZFRAME;
class ZLINEOBJ;

class ZWinGfxHandler : public ZWINGROUP
{
public:
    enum { FrameBackLight = 0, FrameBorder = 1 };

    ZWinGfxHandler(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZWinGfxHandler();
    virtual void ClassInit();
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);

    virtual ZCHAROBJ* CreateText(ZWINGROUP*, const char*);
    virtual ZLINEOBJ* CreateMultiLineText(ZWINGROUP*, const char*, unsigned int);
    virtual ZBUTTON* CreateTextButton(ZWINGROUP*, const char*, unsigned int, unsigned int);
    virtual ZFRAME* CreateFrame(ZWINGROUP*, unsigned int, unsigned int, unsigned int);
    virtual ZPANEL* CreateSimpleDialog(ZWINGROUP*, ZCONTROL*, const char*, unsigned int, unsigned int, unsigned int);

    // Packed names follow PARAMSTR_ZWINGFXHANDLER. Member spelling is inferred.
    REF m_horiScrollbar;
    REF m_vertScrollbar;
    REF m_checkButton;
    REF m_frame[2];
    SREF m_clickSnd;
    SREF m_hoverSnd;
    REF m_defaultFont;
    ControlColors m_colors; // +0x80
    char* m_yes;
    char* m_no;
};

#endif
