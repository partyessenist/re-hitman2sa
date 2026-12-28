#ifndef REH2_INVDETAILS_INLINE_H
#define REH2_INVDETAILS_INLINE_H

#include "engine/ref.h"
#include "hitman2/gui/invdetails.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/zwindows/winsys.h"
#include "engine/zwindows/zwinpic.h"

static inline ZROOM* FindItemViewer(ZWINGROUP* group)
{
    return static_cast<ZROOM*>(group->FindGeom("ItemViewer", 0));
}

static inline ZCAMERA* FindItemCamera(ZROOM* viewer)
{
    return static_cast<ZCAMERA*>(viewer->FindGeom("*Camera*", 0));
}

static inline void InitInventoryDetails(CInvDetails& details, CWinEvent<ZWINGROUP>* window,
                                        const REF& titleRef, const REF& textRef, bool equipment)
{
    ZFONT* title = static_cast<ZFONT*>(g_pSysInterface->m_engine->GeomRefToPtr(titleRef));
    ZFONT* text = static_cast<ZFONT*>(g_pSysInterface->m_engine->GeomRefToPtr(textRef));
    ZWinGfxHandler* handler = window->GetSystem()->GetGfxHandler();
    details.InitTexts(title, text, window->m_geom, handler, equipment);
}

#endif
