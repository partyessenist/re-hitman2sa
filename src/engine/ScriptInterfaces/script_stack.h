#ifndef REH2_SCRIPT_STACK_H
#define REH2_SCRIPT_STACK_H

#include "engine/SDL_Shared/sdl_extendtypes.h"

// These accesses retain the out-of-line type check in the Windows build.
#pragma inline_depth(1)
static inline int ReadInt(StackData_t& arg)
{
    arg.checkType(StackData_t::Integer);
    return arg.value;
}

static inline float ReadFloat(StackData_t& arg)
{
    arg.checkType(StackData_t::Real);
    return arg.number;
}

static inline void WriteInt(StackData_t& arg, int value)
{
    arg.checkType(StackData_t::Integer);
    arg.type = StackData_t::Integer;
    arg.value = value;
}

static inline StackData_t& StackEntry(FixedStack_t* stack, unsigned int index)
{
    return (*stack)[index];
}

static inline void WriteFloat(StackData_t& arg, float value)
{
    arg.checkType(StackData_t::Real);
    arg.type = StackData_t::Real;
    arg.number = value;
}
#pragma inline_depth(6)

// Raw coordinates. Preserve each bounds check and the vset argument order.
// Pass a simple argument object and a side-effect-free starting index.
#define REH2_READ_INPUT_VECTOR(v, args, index) \
    vset((v), (*(args).input)[index].number, (*(args).input)[(index) + 1].number, \
        (*(args).input)[(index) + 2].number)

#endif
