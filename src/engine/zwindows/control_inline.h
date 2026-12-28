#ifndef REH2_CONTROL_INLINE_H
#define REH2_CONTROL_INLINE_H

#include "engine/zwindows/zcontrol.h"
#include "engine/zwindows/winsys.h"
#include "engine/enginedata/enginedatabase.h"

inline ZWINGROUP* ControlOwner(const ZCONTROL* control)
{
    return static_cast<ZWINGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(control->m_owner));
}

inline void SubscribeButtonState(ZCONTROL* control, const REF& button)
{
    control->GetSystem()->AddSubscriber(ZWM_STATE_CHANGED, button, control, 10.0f, true);
}

#endif
