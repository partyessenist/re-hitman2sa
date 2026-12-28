#include "engine/zstdlib/reftab_run.h"

// Shared by CheckSide and CheckItem. Both use the owner as the message
// payload. The two event layouts place the list flag at different offsets.
void CheckEvent::SendMessage(unsigned short message)
{
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(m_target);
    if (!target)
        return;
    if (m_listBroadcast && target->IsDerivedFrom(ZLIST::TypeID))
    {
        ZLIST* list = static_cast<ZLIST*>(target);
        if (list->m_refs)
        {
            RefRun iter;
            REH2_FOR_EACH_REF(list->m_refs, iter, ref)
            {
                ZGEOM* recipient = g_pSysInterface->m_engine->GeomRefToPtr(ref);
                if (recipient)
                    m_geom->SendCommand(recipient, message, m_geom);
            }
        }
    }
    else
        m_geom->SendCommand(m_target, message, m_geom);
}
