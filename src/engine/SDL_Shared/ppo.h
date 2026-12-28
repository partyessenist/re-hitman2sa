#ifndef REH2_PPO_H
#define REH2_PPO_H

#include "dynamicarray.h"
#include "serialize.h"

// The string roles and the names of the optional payload fields remain provisional.
struct PPO_t
{
    // Inferred from the serial payload cases and host exchange slots.
    enum PatchType
    {
        IntegerValue = 6, FloatValue = 7, StringValue = 8,
        ImportNumber = 20, ImportObject = 21, ImportOpaqueNif = 22,
        ImportInteger = 36
    };

    struct PPOPatch_t
    {
        PPOPatch_t() : offset(-1), hasValue(0), unknown_44(0) {}

        unsigned int serialSize();

        unsigned int type;
        // Numeric defaults have tags 6 or 7. The word is also serialized
        // for imports with no value, including the inactive word in object imports.
        unsigned int valueType;
        int offset;
        int hasValue;
        union
        {
            int integer;
            float real;
            const char* text;
        };
        istring name;
        istring typeName;
        istring unknown_2c;
        istring objectType;
        unsigned int unknown_44;
    };

    PPO_t() : patches(10), iterator(patches), serial(0) {}

    // The image destructor also unwinds individual patch strings.
    __forceinline ~PPO_t()
    {
        clearPatches();
        delete serial;
    }

    __forceinline void clearPatches()
    {
        while (patches.getNumStacked())
            delete patches.pop();
    }

    void toSerial(SerialInfo_t&);
    void fromSerial(SerialInfo_t&);
    unsigned int serialSize();

    PPOPatch_t* firstPatch()
    {
        iterator.reset();
        if (iterator.atEnd())
            return 0;
        return iterator.value();
    }

    PPOPatch_t* nextPatch()
    {
        iterator++;
        if (iterator.atEnd())
            return 0;
        return iterator.value();
    }

    // VC6 inlining control only. SLUS shows three istring members. The
    // extra implicit destructor leaves the last allocator call out of
    // line in the image destructor while keeping normal C++ unwinding.
    struct VC6StringMember { istring value; } importDeclarations;
    istring inheritedPath; // Also stored at VMImageInfo_t::inheritedNameOffset.
    istring scriptPath; // Can differ from ppoImageName() in the same file.
    DynamicStack_t<PPOPatch_t*> patches;
    DynamicStackIterator_t<PPOPatch_t*> iterator;
    SerialInfo_t* serial;
};

#endif
