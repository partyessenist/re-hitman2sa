#ifndef REH2_STATEQUEUE_H
#define REH2_STATEQUEUE_H

#include "engine/SDL_Shared/sdl_vector.h"
#include "engine/zstl/zstl_stl_queue.h"

class ZSaveGame;
class ZLoadGame;

struct PState
{
    PState() : priority(0), goal(0), ref(0) {}
    PState(const PState& s) : priority(s.priority), goal(s.goal), ref(s.ref) {}
    __forceinline bool operator==(const PState& other) const { return goal == other.goal && ref == other.ref; }

    int priority;
    int goal;
    int ref;
};

struct compare_pri
{
    bool operator()(PState* const& a, PState* const& b) const
    {
        return a->priority < b->priority;
    }
};

namespace SDL
{
    template<class T, class Compare>
    class PrioQueue : public zstd::priority_queue<T, Vector<T>, Compare> {};
}

// Partial queue. EraseGoal removes the first matching pointer without
// destroying the state or restoring heap order.
class PStateQueue : public SDL::PrioQueue<PState*, compare_pri>
{
public:
    ~PStateQueue()
    {
        for (PState** it = c.begin(); it != c.end(); ++it)
            delete *it;
    }

    void Save(ZSaveGame& game);
    void Load(ZLoadGame& game);
    void Print();

    bool Push(PState* state)
    {
        if (empty())
        {
            // VC6 expands priority_queue::push only on the empty path.
            c.push_back(state);
            zstd::push_heap(c.begin(), c.end(), comp);
            return true;
        }

        SDL::Vector<PState*> copy = c;
        for (PState** it = copy.begin(); it != copy.end(); ++it)
        {
            if (**it == *state)
            {
                delete state;
                return false;
            }
        }

        PState before = *top();
        push(state);
        PState after = *top();
        return !(before == after);
    }

    void EraseGoal(int goal)
    {
        for (PState** it = c.begin(); it != c.end(); ++it)
        {
            if ((*it)->goal == goal)
            {
                c.erase(it);
                break;
            }
        }
    }
};

#endif
