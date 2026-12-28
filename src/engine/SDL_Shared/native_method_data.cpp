#include "opaque_methoddata.h"
#include "serialize.h"

unsigned int NativeMethodData_t::serialSize()
{
    unsigned int size = name.size() + 5;
    size += returns.serialSize();
    size += arguments.serialSize();
    return size;
}

inline void NativeMethodData_t::fromSerial(SerialInfo_t& serial)
{
    serial.loaduint32(index);
    serial.loadistring(name);
    returns.fromSerial(serial);
    arguments.fromSerial(serial);
}

void NativeMethodData_t::toSerial(SerialInfo_t& serial)
{
    serial.saveuint32(index);
    serial.saveistring(name);
    returns.toSerial(serial, 0);
    arguments.toSerial(serial, 0);
}
