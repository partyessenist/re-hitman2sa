#include "ziklnkobj.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zstring.h"

unsigned int ZLnkAction::GetActionId() const
{
    return m_actionId;
}

bool ZLnkAction::Execute()
{
    return false;
}

bool ZLnkAction::CallBack()
{
    return true;
}

bool ZLnkAction::Update()
{
    return true;
}

ZActionDispatcher::ZActionDispatcher(ZIKLNKOBJ* owner)
    : m_current(0), m_owner(owner)
{
}

bool ZActionDispatcher::Execute(ZLnkAction* action)
{
    m_current = action;
    if (!action->Execute())
    {
        RemoveCurrentAction();
        return false;
    }
    return true;
}

void ZActionDispatcher::Update()
{
    if (m_current && !m_current->Update())
        RemoveCurrentAction();
}

void ZActionDispatcher::CallBack()
{
    if (!m_current)
    {
        static_cast<char*>(m_owner->CalcTotalName(true));
        return;
    }
    // Only Windows defers nested callbacks. Snapshot the pending
    // dispatchers before replay so a callback can queue more work.
    static REFTAB32 pending;
    static bool busy;
    if (busy)
    {
        pending.Add(reinterpret_cast<unsigned int>(this));
        return;
    }
    busy = true;
    if (!m_current->CallBack())
        RemoveCurrentAction();
    busy = false;

    REFTAB32 ready;
    RefRun run;
    pending.RunInitNxtRef(&run);
    for (unsigned int ref = pending.RunNxtRef(&run); run._RunPtr; ref = pending.RunNxtRef(&run))
    {
        ready.Add(ref);
        pending.RunDelRef(&run);
    }
    RefRun next;
    ready.RunInitNxtRef(&next);
    for (unsigned int value = ready.RunNxtRef(&next); next._RunPtr; value = ready.RunNxtRef(&next))
        reinterpret_cast<ZActionDispatcher*>(value)->CallBack();
}

void ZActionDispatcher::SetCurrent(ZLnkAction* action)
{
    m_current = action;
}

void ZActionDispatcher::DropAction()
{
    if (m_current)
        RemoveCurrentAction();
}

void ZActionDispatcher::RemoveCurrentAction()
{
    ZLnkAction* action = m_current;
    m_current = 0;
    m_owner->RemoveAction(action);
}
