#ifndef REH2_ZWINDOW_H
#define REH2_ZWINDOW_H

#include "engine/zwindows/interface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"

class ZWINDOW : public ZWINGROUP
{
public:
    enum { TypeID = 0x100031 };
    ZWINDOW(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZWINDOW();
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual ZGEOM* Duplicate(ZGROUP*, DBLK*, char*, char*, bool);
    virtual void ClassInit2();
    virtual void Hide(bool);
    virtual bool WndMessage(ZWMEVENT*);
    virtual ZWINDOWS* GetSystem();

    virtual bool OnWindowOpen(unsigned int, bool);
    virtual bool OnWindowClose(unsigned int, bool);
    virtual ZWINGROUP* GetDefaultFocus() const
    {
        return static_cast<ZWINGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(m_defaultFocus));
    }
    virtual void SetDefaultFocus(ZWINGROUP* focus)
    {
        m_defaultFocus = g_pSysInterface->m_engine->GeomPtrToRef(focus);
    }

    REF m_defaultFocus;
    REF m_systemRef;
};

#endif
