#ifndef REH2_SCRIPT_METHODS_H
#define REH2_SCRIPT_METHODS_H

// Match the inlining of the shared vector and string cleanup in buildCMM.
#define REH2_STRING_ITERATOR_RANGE
#pragma inline_depth(6)
#include "engine/SDL_Shared/opaque_methoddata.h"
#include "engine/SDL_Shared/dynamicarray.h"

// Each interface has its own file-local table, including derived interfaces.
// Preserve the owning class in both the member pointer and the diagnostic.
#define DEFINE_SCRIPT_REGISTRATION(Owner)                                   \
    void Owner::registerCallMethod(CallMethod method)                       \
    {                                                                       \
        if (numCallMethods < sizeof(pCMArray) / sizeof(pCMArray[0]))        \
            pCMArray[numCallMethods++] = method;                            \
        else                                                                \
        {                                                                   \
            reportRoofError(#Owner);                                        \
            ModuleDebugBreak();                                             \
        }                                                                   \
    }

#define DEFINE_INSTANCE_COUNT(Owner)                                        \
    void Owner::incMapCount()                                               \
    {                                                                       \
        if (!numCallMethods)                                                \
            buildCMM();                                                     \
    }

#define DEFINE_INSTANCE_METHODS(Owner)                                      \
    typedef Owner Interface;                                                \
    DEFINE_BUILD_CMM(Owner)                                                 \
    inline DEFINE_CLEAN_CMM(Owner)                                          \
    DEFINE_SCRIPT_REGISTRATION(Owner)

#define DEFINE_SINGLETON_METHODS(Owner)                                     \
    typedef Owner Interface;                                                \
    DEFINE_BUILD_CMM(Owner)                                                 \
    DEFINE_CLEAN_CMM(Owner)                                                 \
    DEFINE_SCRIPT_REGISTRATION(Owner)

// A derived interface appends the inherited entries after its own.
#define DEFINE_SCRIPT_DISPATCH(Owner)                                       \
    void Owner::opaqueCall(OpaqueCallParameters_t& args)                    \
    {                                                                       \
        if (args.method < numCallMethods)                                   \
            (this->*pCMArray[args.method])(args);                           \
        else                                                                \
            ModuleDebugBreak();                                             \
    }                                                                       \
    void Owner::convertTo(const char*, AppendStack_t&) { ModuleDebugBreak(); }

#define DEFINE_DERIVED_DISPATCH(Owner, Base)                                \
    void Owner::opaqueCall(OpaqueCallParameters_t& args)                    \
    {                                                                       \
        if (args.method < numCallMethods)                                   \
            (this->*pCMArray[args.method])(args);                           \
        else                                                                \
        {                                                                   \
            args.method -= numCallMethods;                                  \
            Base::opaqueCall(args);                                         \
        }                                                                   \
    }                                                                       \
    void Owner::convertTo(const char*, AppendStack_t&) { ModuleDebugBreak(); }

// Repeated callbacks intentionally consume separate method indices.
// A registration can change the flag before the next entry.
// Only the opt-in NIF build retains the reconstructed declarations.
// Each derived list continues through its bases in dispatch order.
#ifdef REH2_FULL_NIF
#define REGISTER_SCRIPT_CALL(method, name, returns, arguments) \
    do {                                                       \
        if (methods.exportSignatures)                          \
            methods.addMethod(name, returns, arguments);        \
        else if (methods.registerCalls)                        \
            registerCallMethod(&Interface::method);             \
    } while (0)
#else
#define REGISTER_SCRIPT_CALL(method, name, returns, arguments) \
    if (methods.registerCalls) registerCallMethod(&Interface::method)
#endif

#endif
