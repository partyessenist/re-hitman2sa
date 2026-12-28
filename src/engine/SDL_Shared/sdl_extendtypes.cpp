#include "sdl_extendtypes.h"
#include "serialize.h"
#include "engine/SDL_Engine/scriptvm.h"
#include "engine/system/module_debug.h"

void StackData_t::toSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer, Process_t* process)
{
    serial.saveuint32(type);
    switch (type)
    {
    case Integer:
        serial.saveint32(value);
        break;
    case Real:
        serial.savefloat(number);
        break;
    case CodeAddress:
        if (process)
            serial.saveuint32(process->getCodeAddrOffset(address));
        else
            ModuleDebugBreak();
        break;
    case Opaque:
        serial.saveuint32(buffer.getOpaqueObjectIndex(object));
        break;
    }
}

void StackData_t::fromSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer, Process_t* process)
{
    unsigned int tag;
    serial.loaduint32(tag);
    type = (unsigned char)tag;
    switch (type)
    {
    case Empty:
        value = 0;
        break;
    case Integer:
        serial.loadint32(value);
        break;
    case Real:
        serial.loadfloat(number);
        break;
    case CodeAddress:
        serial.loaduint32(tag);
        if (process)
            address = process->resolveVirtualCodeAddr(tag);
        else
            ModuleDebugBreak();
        break;
    case Opaque:
        serial.loaduint32(tag);
        object = buffer.getOpaqueObject(tag);
        break;
    }
}
