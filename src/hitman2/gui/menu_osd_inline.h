#ifndef REH2_MENU_OSD_INLINE_H
#define REH2_MENU_OSD_INLINE_H

#include "engine/zwindows/zwindow.h"

static inline void ShowMenuBlack(ZWINDOW* const& window, REF osd, bool show, int line)
{
    window->SendCommand(osd, REH2_REGISTER_MESSAGE("ShowBlack", line), show ? (void*)1 : 0);
}

static inline void SetMenuCUIDisabled(ZWINDOW* const& window, REF osd, bool disable, int line)
{
    window->SendCommand(osd, REH2_REGISTER_MESSAGE(disable ? "DisableCUI" : "EnableCUI", line), 0);
}

static inline void SetMenuOSDHidden(ZWINDOW* const& window, REF osd, bool& hide, int line)
{
    window->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_HIDEOSD", line), &hide);
}

static inline void SetMenuBackground(ZWINDOW* const& window, REF osd, bool show, int line)
{
    SetMenuCUIDisabled(window, osd, show, line);
    ShowMenuBlack(window, osd, show, line + 1);
}

static inline void NotifyMapMenuOpened(ZWINDOW* const& window, REF osd, bool open, int line)
{
    window->SendCommand(osd, REH2_REGISTER_MESSAGE("MapMenuIsOpened", line), open ? (void*)1 : 0);
}

#endif
