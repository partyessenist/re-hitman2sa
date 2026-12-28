#include "serialize.h"
#include "engine/system/module_new.h"

// Preserve the two module operator calls while allowing the allocator
// helpers to inline inside the definitions above.
#pragma inline_depth(0)

void SerialInfo_t::allocBulk(int size)
{
    current = bulk = new char[size];
    end = bulk + size - 1;
    bulkSize = size;
    external = false;
}

SerialInfo_t::~SerialInfo_t()
{
    if (!external && bulk)
        delete[] bulk;
}
