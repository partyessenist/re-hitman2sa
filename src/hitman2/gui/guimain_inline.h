#ifndef REH2_GUI_MAIN_INLINE_H
#define REH2_GUI_MAIN_INLINE_H

#include "hitman2/gui/guimain.h"
#include "engine/enginedata/scenegeom_inline.h"

static inline ZGEOM* GetActionOSD()
{
    return ReadSceneGeom<ZGEOM>("rOSD");
}

static inline CGuiMain* FindGuiMain(ZGEOM* osd)
{
    return static_cast<CGuiMain*>(osd->FindEvent("CUI"));
}

static inline CGuiMain* GetGuiMain()
{
    ZGEOM* osd = GetActionOSD();
    if (osd)
        return FindGuiMain(osd);
    return 0;
}

#endif
