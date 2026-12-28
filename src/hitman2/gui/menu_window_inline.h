#ifndef REH2_MENU_WINDOW_INLINE_H
#define REH2_MENU_WINDOW_INLINE_H

#include "hitman2/gui/MainMenu.h"
#include "engine/zwindows/winsys.h"
#include "engine/zwindows/zcontrol.h"

static inline ZCONTROL* LookupMenuControl(ZWINDOW* const& window, unsigned int id)
{
    for (const ZBaseGeom* geom = window->m_pBaseGeom; geom; window->RecurGetNext(&geom))
    {
        if (geom->IsDerivedFrom(ZCONTROL::TypeID))
        {
            ZCONTROL* control = static_cast<ZCONTROL*>(geom->m_pExtraGeom);
            if (control->GetControlId() == id)
                return control;
        }
    }
    return 0;
}

static inline int WindowCount(ZWINDOWS* system)
{
    return system->m_windows.Count();
}

static inline void ShowMenuConfirmation(CMenuWindow* menu, const unsigned int& dialog,
    unsigned int command, unsigned int& pending)
{
    menu->GetSystem()->AddSubscriber(ZWM_COMMAND, _evdata(0u), menu->m_geom, 10.0f, false);
    menu->GetSystem()->PushWindow(dialog);
    pending = command;
}

static inline void HideMenuConfirmation(CMenuWindow* menu, unsigned int& pending)
{
    menu->GetSystem()->RemoveSubscriber(ZWM_COMMAND, _evdata(0u), menu->m_geom);
    menu->GetSystem()->PopWindow();
    pending = -1;
}

#endif
