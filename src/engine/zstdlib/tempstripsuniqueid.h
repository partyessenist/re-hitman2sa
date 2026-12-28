#ifndef REH2_TEMP_STRIPS_UNIQUE_ID_H
#define REH2_TEMP_STRIPS_UNIQUE_ID_H

// Windows packs the cache on four-byte boundaries in COLI.
#pragma pack(push, 4)
struct STempStripsUniqueId
{
    union
    {
        struct { unsigned int lIdLo, lIdHi; };
        unsigned __int64 lId;
    };
};
#pragma pack(pop)

#endif
