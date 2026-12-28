#ifndef REH2_VISIBILITYMESSAGES_H
#define REH2_VISIBILITYMESSAGES_H

// Shared request payloads used by RegisterWithVisionSystem and CCheckVisible.
struct VisibilityOffset
{
    unsigned int seer;
    float offset[3];
};

struct VisibilityPair
{
    unsigned int seer;
    unsigned int object;
};

struct VisibilityQuery : VisibilityPair
{
    bool visible;
};

#endif
