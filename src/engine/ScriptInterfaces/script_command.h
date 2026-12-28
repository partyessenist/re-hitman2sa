#ifndef REH2_SCRIPT_COMMAND_H
#define REH2_SCRIPT_COMMAND_H

// Provisional payload. SLUS uses float loads and stores for the four-float event.
template<int N, class T = int>
struct ScriptCommand
{
    const char* name;
    T values[N];
};

#endif
