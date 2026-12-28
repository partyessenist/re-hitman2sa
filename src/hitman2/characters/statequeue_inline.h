#ifndef REH2_STATEQUEUE_INLINE_H
#define REH2_STATEQUEUE_INLINE_H

#include "statequeue.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include <new.h>

inline void PStateQueue::Save(ZSaveGame& game)
{
    game << static_cast<int>(c.size());
    for (PState** it = c.begin(); it != c.end(); ++it)
        game << (*it)->priority << (*it)->goal << (*it)->ref;
}

inline void PStateQueue::Load(ZLoadGame& game)
{
    int oldSize = c.size();
    int count;
    game >> count;
    if (count < oldSize)
    {
        for (int i = count; i < oldSize; ++i)
            delete c[i];
        c.resize(count);
    }
    for (int i = 0; i < count; ++i)
    {
        PState state;
        game >> state.priority >> state.goal >> state.ref;
        if (i < oldSize)
            *c[i] = state;
        else
            c.push_back(new PState(state));
    }
}

#endif
