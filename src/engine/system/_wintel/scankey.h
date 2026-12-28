#ifndef REH2_SCAN_KEY_H
#define REH2_SCAN_KEY_H

#include "engine/system/sysinterface.h"

enum
{
    DoubleClickKey = 41,
    DoubleClickScan = 252,
    LeftButtonScan = 253,
    RightButtonScan = 254,
    MiddleButtonScan = 255
};

// The window and DirectInput paths write the same two maps in the same
// order. Middle presses clear the double-click state after setting tap.
static __forceinline void SetMouseButtonDown(int key, int scan)
{
    if (scan == MiddleButtonScan)
    {
        g_pSysInterface->m_keys[key].flags.bKeyDown = true;
        g_pSysInterface->m_keys[key].flags.bKeyDownTap = true;
        g_pSysInterface->m_keys[DoubleClickKey].flags.bKeyDown = false;
        g_pSysInterface->m_scanKeys[scan].flags.bKeyDown = true;
        g_pSysInterface->m_scanKeys[scan].flags.bKeyDownTap = true;
        g_pSysInterface->m_scanKeys[DoubleClickScan].flags.bKeyDown = false;
    }
    else
    {
        g_pSysInterface->m_keys[key].flags.bKeyDown = true;
        g_pSysInterface->m_keys[DoubleClickKey].flags.bKeyDown = false;
        g_pSysInterface->m_keys[key].flags.bKeyDownTap = true;
        g_pSysInterface->m_scanKeys[scan].flags.bKeyDown = true;
        g_pSysInterface->m_scanKeys[DoubleClickScan].flags.bKeyDown = false;
        g_pSysInterface->m_scanKeys[scan].flags.bKeyDownTap = true;
    }
}

// A released right button retains its tap for subsequent tests.
static inline void SetMouseButtonUp(int key, int scan)
{
    g_pSysInterface->m_keys[key].flags.bKeyDown = false;
    if (scan != RightButtonScan)
        g_pSysInterface->m_keys[key].flags.bKeyDownTap = false;
    g_pSysInterface->m_scanKeys[scan].flags.bKeyDown = false;
    if (scan != RightButtonScan)
        g_pSysInterface->m_scanKeys[scan].flags.bKeyDownTap = false;
}

static inline void ClearMouseDoubleClick()
{
    g_pSysInterface->m_keys[DoubleClickKey].flags.bKeyDown = false;
    g_pSysInterface->m_scanKeys[DoubleClickScan].flags.bKeyDown = false;
}

// Both DirectInput and the window path also mark a tap for action processing.
template<class T>
static inline void SetScanKeyTap(const T& scan)
{
    // Keep the index by reference. The second DirectInput store reloads dwOfs.
    g_pSysInterface->m_scanKeys[scan].flags.bKeyDownTap = true;
    g_pSysInterface->m_scanKeys[scan].flags.bKeyDownTapActions = true;
}

#endif
