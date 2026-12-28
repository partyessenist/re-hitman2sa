#ifndef REH2_ALIGN16_H
#define REH2_ALIGN16_H

// Reconstruction helpers for the 16-byte boundaries in geometry storage.
inline unsigned int Align16(unsigned int size)
{
    return (size + 15) & ~15u;
}

inline unsigned int Padding16(unsigned int size)
{
    return (0u - size) & 15;
}

#endif
