#ifndef REH2_DBDATA_H
#define REH2_DBDATA_H

#include <string.h>

// The tag is one byte and its payload can begin at any alignment.
#pragma pack(push, 1)
template<class T>
struct DataBlockValue
{
    T value;

    // A temporary preserves VC6 scheduling in the DBREAD conversions.
    static T Copy(const void* data)
    {
        T result;
        memcpy(&result, data, sizeof(result));
        return result;
    }

    static DataBlockValue* At(void* data)
    {
        return static_cast<DataBlockValue*>(data);
    }
};

// DBLK control word. Repeated references share one in-place remap.
struct DataBlockHeader
{
    enum { SizeMask = 0xffffff, Remapped = 0x80000000 };
    int control;

    char* Payload()
    {
        return reinterpret_cast<char*>(this + 1);
    }
};
#pragma pack(pop)

typedef DataBlockValue<unsigned int> DataBlockWord;

// Check alignment outside the pack pragma.
struct DataBlockDoubleLayout
{
    unsigned char tag;
    DataBlockValue<double> data;
};

#endif
