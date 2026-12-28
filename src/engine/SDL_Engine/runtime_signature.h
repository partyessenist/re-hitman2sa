#ifndef REH2_RUNTIME_SIGNATURE_H
#define REH2_RUNTIME_SIGNATURE_H

#include "engine/SDL_Shared/dynamicarray.h"
#include "engine/SDL_Shared/runtime_typelib.h"
#include "engine/SDL_Shared/serialize.h"
#include "engine/system/module_debug.h"

class RunTimeSignature_t
{
public:
    struct RTSignatureElm_t
    {
        RunTimeTypeLibrary_t::RunTimeTypeEntry_t* type;
    };

    RunTimeSignature_t() : elements(10), argumentBytes(0) {}

    unsigned int serialSize();
    void toSerial(SerialInfo_t& serial, unsigned int mask);

    void fromSerial(SerialInfo_t& serial)
    {
        serial.loadistring(text);
        serial.loaduint32(argumentBytes);
        int count;
        serial.loadint32(count);
        for (int i = 0; i < count; ++i)
        {
            int index;
            serial.loadint32(index);
            RTSignatureElm_t element;
            element.type = RunTimeTypeLibrary_t::getInstance()->lookupTypeByIndex(index);
            if (element.type)
                elements.push(element);
            else
                ModuleDebugBreak();
        }
    }

    void setSignature(const char* signature);
    int memUsage(bool includeSelf);

    DynamicStack_t<RTSignatureElm_t> elements;
    istring text;
    unsigned int argumentBytes;
};

#endif
