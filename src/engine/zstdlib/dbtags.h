#ifndef REH2_DBTAGS_H
#define REH2_DBTAGS_H

// aszDblkNames in dblk.cpp labels the shared data types. The namespace
// and enum are inferred. END is the raw byte 0xff, outside the type mask.
namespace DataTag
{
    enum
    {
        Double = 1,
        Float = 2,
        Long = 3,
        String = 4,
        File = 5,
        None = 6,
        Data = 7,
        GeomRef = 8,
        GeomRefTab = 9,
        ZMsg = 10,
        SndRef = 11,
        Script = 12,
        End = 0xff,

        TypeMask = 0x3f,
        ArrayBit = 6,
        SameArray = 1 << ArrayBit
    };
}

#endif
