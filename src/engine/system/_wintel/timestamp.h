#ifndef REH2_TIMESTAMP_H
#define REH2_TIMESTAMP_H

static inline __int64 ReadTimeStamp()
{
    __int64 cycles;
    __asm
    {
        pushad
        rdtsc
        lea ebx, cycles
        mov [ebx], eax
        mov [ebx+4], edx
        popad
    }
    return cycles;
}

#endif
