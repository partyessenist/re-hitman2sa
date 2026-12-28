#ifndef REH2_SELECTION_ENTRY_H
#define REH2_SELECTION_ENTRY_H

// Field names provisional. The PS2 insertion template supplies the element and key types.
struct SEntry
{
    unsigned int ref;
    char text[64];
    float priority;
};

#endif
