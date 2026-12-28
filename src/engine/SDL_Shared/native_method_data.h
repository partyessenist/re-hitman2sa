#ifndef REH2_NATIVE_METHOD_DATA_H
#define REH2_NATIVE_METHOD_DATA_H

#include "engine/SDL_Engine/runtime_signature.h"

class NativeMethodData_t
{
public:
    explicit NativeMethodData_t(unsigned int index) : index(index) {}
    unsigned int serialSize();
    void fromSerial(SerialInfo_t& serial);
    void toSerial(SerialInfo_t& serial);

    unsigned int index;
    istring name;
    RunTimeSignature_t returns;
    RunTimeSignature_t arguments;
};

#endif
