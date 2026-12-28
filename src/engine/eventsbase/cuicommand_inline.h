#ifndef REH2_CUICOMMAND_INLINE_H
#define REH2_CUICOMMAND_INLINE_H

#include "engine/enginedata/scenecom_inline.h"

// Resolve CUI before registering a message or loading the sender.
template<class T>
inline void SendCUICommand(T* const& sender, const char* message, char* file, int line)
{
    REF cui = ReadSceneCom("CUI");
    if (cui)
        sender->SendCommand(cui, g_pSysInterface->m_engine->RegisterZMsg(message, 0, file, line), 0);
}

#endif
