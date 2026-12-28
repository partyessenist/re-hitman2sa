#ifndef REH2_DEBUGBREAK_H
#define REH2_DEBUGBREAK_H

__forceinline void ZDebugBreak()
{
    __asm int 3
}

#endif
