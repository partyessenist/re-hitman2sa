#ifndef REH2_SCRIPT_STRING_RESULT_H
#define REH2_SCRIPT_STRING_RESULT_H

#include "engine/SDL_Shared/opaque_factory.h"
#include "engine/SDL_Shared/sdl_extendtypes.h"

static inline OpaqueType_t* NewStringResult(OpaqueCallParameters_t& args)
{
    return args.factory->produceOpaqueObject("String", 0);
}

static inline void ReturnStringResult(OpaqueCallParameters_t& args, OpaqueType_t* result)
{
    (*args.output)[0].copyOpaque(result);
    result->dispose();
}

#endif
