#ifndef ZBITMAP_SWIZZLE_H
#define ZBITMAP_SWIZZLE_H

// Morton address masks and counters; recovered type name is provisional.
struct BitmapSwizzle
{
    unsigned int width, height, depth;
    unsigned int maskX, maskY, maskZ;
    unsigned int currentX, currentY, currentZ;
    void Initialize(unsigned int width, unsigned int height, unsigned int depth);
};

#endif
