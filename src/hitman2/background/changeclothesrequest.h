#ifndef REH2_CHANGECLOTHESREQUEST_H
#define REH2_CHANGECLOTHESREQUEST_H

class ZGEOM;

// Provisional MSG_CHANGECLOTHES views. The actor path supplies only
// the source. A bundle also supplies the replacement outfit group.
struct ChangeClothesRequest
{
    ZGEOM* source;
};

struct BundleClothesRequest : ChangeClothesRequest
{
    ZGEOM* outfit;
};

#endif
