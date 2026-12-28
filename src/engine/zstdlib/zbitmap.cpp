#include "engine/system/module_delete.h"
#include "engine/system/module_arrays.h"
#include "zbitmap_opacity.h"
#include "zbitmap_compressed.h"
#include "zbitmap_swizzle.h"
#include "engine/zstdlib/zcolormask.h"
#include "engine/system/module_debug.h"
#include <limits.h>
#include <stddef.h>
#include <string.h>

static __forceinline unsigned int* AllocatePixels(unsigned int count)
{
    return new unsigned int[count];
}

// Both earlier Windows renderers identify zstdlib/zbitmap.cpp in
// Deserialize and the palette ReadPixels method. Derived names and the
// grouping of the DXT helpers remain provisional.

// DXT endpoint search and block encoding. Helper names are provisional.
void __fastcall BuildDxtPalette(unsigned int transparent,int palette[4][4],const int first[3],const int second[3])
{
    if (!transparent) {
        for(int i=0;i<4;++i) {
            for(int channel=0;channel<3;++channel)
                palette[i][channel] = ((3-i)*first[channel]+1+i*second[channel])/3;
            palette[i][3]=255;
        }
    } else {
        for(int i=0;i<3;++i) {
            for(int channel=0;channel<3;++channel)
                palette[i][channel] = ((2-i)*first[channel]+i*second[channel])/2;
            palette[i][3]=255;
        }
        for(int channel=0;channel<4;++channel)
            palette[3][channel]=0;
    }
}

// Both earlier PC renderers also retain 8x4 paths. Their internal names
// are provisional. One palette has seven opaque entries and a transparent one.
void __fastcall BuildDxtPalette(int palette[8][4], const int first[3], const int second[3])
{
    for (int i = 0; i < 7; ++i)
    {
        for (int c = 0; c < 3; ++c)
            palette[i][c] = ((6 - i) * first[c] + 2 + i * second[c]) / 6;
        palette[i][3] = 255;
    }
    for (int c = 0; c < 4; ++c)
        palette[7][c] = 0;
}

void __fastcall FindDxtBounds(int count,const int samples[][4],int minimum[4],int maximum[4])
{
    for(int c=0;c<4;++c) {
        minimum[c]=255;
        maximum[c]=0;
    }
    for(int i=0;i<count;++i) {
        for(int c=0;c<4;++c) {
            if(samples[i][c]<minimum[c])minimum[c]=samples[i][c];
            if(samples[i][c]>maximum[c])maximum[c]=samples[i][c];
        }
    }
}

static inline int DxtColorError(const int sample[4], const int color[4], int channel)
{
    int delta = sample[channel] - color[channel];
    return delta * delta;
}

float __fastcall DxtChannelError(int count, int channel, const int samples[][4], const int colors[][4])
{
    int error = 0;
    for (int i = 0; i < count; ++i)
        error += DxtColorError(samples[i], colors[i], channel);
    return (float)error;
}

float __fastcall DxtSampleError(int count, const int samples[][4], const int colors[][4])
{
    float error = 0;
    for (int c = 0; c < 4; ++c)
        error += DxtChannelError(count, c, samples, colors);
    return error;
}

static inline float DxtPixelError(int first, int second)
{
    float error = 0;
    for (int shift = 0; shift < 32; shift += 8)
    {
        float delta = (float)((first >> shift) & 255) - ((second >> shift) & 255);
        error += delta * delta;
    }
    return error;
}

float __fastcall DxtBlockError(int stride, int x, int y, const int* samples, const int* colors)
{
    float error = 0;
    for (int block = 0; block < 2; ++block)
        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 4; ++col)
            {
                int i = (y + row) * stride + x + block * 4 + col;
                error += DxtPixelError(samples[i], colors[i]);
            }
    return error;
}

static inline void DxtChannelVariance(int count, const int samples[][4], int* order,
    float* variance, int channels)
{
    float reciprocal = 1.0f / count;
    for (int c = 0; c < channels; ++c)
    {
        order[c] = c;
        int sum = 0, squared = 0;
        for (int i = 0; i < count; ++i)
        {
            sum += samples[i][c];
            squared += samples[i][c] * samples[i][c];
        }
        variance[c] = squared * reciprocal - (sum * sum) * reciprocal * reciprocal;
    }
}

#define DXT_COMPARE_CHANNELS(left, right) \
do { \
    if (variance[left] < variance[right]) { \
        float tempVariance = variance[left]; \
        variance[left] = variance[right]; \
        variance[right] = tempVariance; \
        int tempChannel = order[left]; \
        order[left] = order[right]; \
        order[right] = tempChannel; \
    } \
} while (0)

void __fastcall OrderDxtChannels(int count,const int samples[][4],int order[3])
{
    float variance[3];
    DxtChannelVariance(count, samples, order, variance, 3);
    DXT_COMPARE_CHANNELS(0, 1);
    DXT_COMPARE_CHANNELS(0, 2);
    DXT_COMPARE_CHANNELS(1, 2);
}

void __fastcall OrderDxtChannels4(int count,const int samples[][4],int order[4])
{
    float variance[4];
    DxtChannelVariance(count, samples, order, variance, 4);
    DXT_COMPARE_CHANNELS(0, 1);
    DXT_COMPARE_CHANNELS(0, 2);
    DXT_COMPARE_CHANNELS(0, 3);
    DXT_COMPARE_CHANNELS(1, 2);
    DXT_COMPARE_CHANNELS(1, 3);
    DXT_COMPARE_CHANNELS(2, 3);
}

#undef DXT_COMPARE_CHANNELS

// Green expansion intentionally differs between endpoints in transparent mode.
void __fastcall ExpandDxtEndpoints(unsigned int transparent,const int first[3],const int second[3],int expandedFirst[3],int expandedSecond[3])
{
    for(int c=0;c<3;++c) {
        if(c!=1) {
            expandedFirst[c]=first[c] | (first[c]>>5);
            expandedSecond[c]=second[c] | (second[c]>>5);
        } else {
            if(!transparent)
                expandedFirst[c]=(first[c]>>6)|first[c];
            else
                expandedFirst[c]=(first[c]>>5)|first[c];
            expandedSecond[c]=second[c] | (second[c]>>6);
        }
    }
}

static inline void PrepareDxtPalette(unsigned int transparent, const int first[3],
    const int second[3], int palette[4][4])
{
    int expandedFirst[3], expandedSecond[3];
    ExpandDxtEndpoints(transparent, first, second, expandedFirst, expandedSecond);
    BuildDxtPalette(transparent, palette, expandedFirst, expandedSecond);
}

static inline bool UpdateDxtError(const int sample[4], const int color[4],
    int channel, int& best)
{
    int error = DxtColorError(sample, color, channel);
    if (error >= best)
        return false;
    best = error;
    return true;
}

void __fastcall AssignDxtIndices(unsigned int transparent, int channel, const int first[3],
    const int second[3], const int samples[16][4], int indices[16])
{
    int palette[4][4];
    PrepareDxtPalette(transparent, first, second, palette);
    for (int i = 0; i < 16; ++i)
    {
        if (!samples[i][3])
            indices[i] = 3;
        else
        {
            // A tie keeps the first palette entry.
            int best = INT_MAX;
            indices[i] = -1;
            for (int j = 0; j < 4; ++j)
            {
                if (UpdateDxtError(samples[i], palette[j], channel, best))
                    indices[i] = j;
            }
        }
    }
}

void __fastcall RebuildDxtColors(unsigned int transparent, const int first[3],
    const int second[3], int samples[16][4], const int indices[16])
{
    int palette[4][4];
    PrepareDxtPalette(transparent, first, second, palette);
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 4; ++c)
            samples[i][c] = palette[indices[i]][c];
}

void __fastcall AssignDxtIndices7(int channel, const int first[3], const int second[3],
    const int samples[32][4], int indices[32])
{
    int palette[8][4];
    int expandedFirst[3], expandedSecond[3];
    for (int c = 0; c < 3; ++c)
        expandedFirst[c] = 0;
    for (int k = 0; k < 3; ++k)
        expandedSecond[k] = 0;
    expandedFirst[channel] = first[channel] | (first[channel] >> 5);
    expandedSecond[channel] = second[channel] | (second[channel] >> 5);
    BuildDxtPalette(palette, expandedFirst, expandedSecond);
    for (int i = 0; i < 32; ++i)
    {
        if (!samples[i][3])
            indices[i] = 7;
        else
        {
            int best = 0x40000000;
            indices[i] = -1;
            for (int j = 0; j < 7; ++j)
                if (UpdateDxtError(samples[i], palette[j], channel, best))
                    indices[i] = j;
        }
    }
}

void __fastcall RebuildDxtColors7(const int first[3], const int second[3],
    int samples[32][4], const int indices[32])
{
    int palette[8][4];
    int expandedFirst[3], expandedSecond[3];
    for (int c = 0; c < 3; ++c)
    {
        expandedFirst[c] = first[c] | (first[c] >> 5);
        expandedSecond[c] = second[c] | (second[c] >> 5);
    }
    BuildDxtPalette(palette, expandedFirst, expandedSecond);
    for (int i = 0; i < 32; ++i)
        for (int k = 0; k < 4; ++k)
            samples[i][k] = palette[indices[i]][k];
}

static inline int BlendDxtPair(int endpoint, int common, int index)
{
    return ((3 - index) * endpoint + 1 + index * common) / 3;
}

void __fastcall AssignDxtIndicesPair(int channel, const int first[4], const int second[4],
    const int third[4], const int samples[32][4], int left[16], int right[16])
{
    int leftPalette[4][4], rightPalette[4][4];
    int expandedFirst[4], expandedSecond[4], expandedCommon[4];
    memset(expandedCommon, 0, sizeof(expandedCommon));
    expandedFirst[channel] = first[channel] | (first[channel] >> 5);
    expandedSecond[channel] = second[channel] | (second[channel] >> 5);
    // Both earlier DLLs shift the zeroed local when expanding the third input.
    expandedCommon[channel] = third[channel] | (expandedCommon[channel] >> 5);
    for (int j = 0; j < 4; ++j)
    {
        leftPalette[j][channel] = BlendDxtPair(expandedFirst[channel], expandedCommon[channel], j);
        rightPalette[j][channel] = BlendDxtPair(expandedSecond[channel], expandedCommon[channel], j);
    }
    int leftIndex = 0, rightIndex = 0;
    for (int i = 0; i < 32; ++i)
    {
        if (i % 8 < 4)
        {
            int best = 0x40000000;
            left[leftIndex] = -1;
            for (int c = 0; c < 4; ++c)
                if (UpdateDxtError(samples[i], leftPalette[c], channel, best))
                    left[leftIndex] = c;
            ++leftIndex;
        }
        else
        {
            int best = 0x40000000;
            // The right selectors also use the first palette in both DLLs.
            right[rightIndex] = -1;
            for (int c = 0; c < 4; ++c)
                if (UpdateDxtError(samples[i], leftPalette[c], channel, best))
                    right[rightIndex] = c;
            ++rightIndex;
        }
    }
}

void __fastcall RebuildDxtColorsPair(const int first[4], const int second[4], const int third[4],
    int samples[32][4], const int left[16], const int right[16])
{
    int leftPalette[4][4], rightPalette[4][4];
    int expandedFirst[4], expandedSecond[4], expandedCommon[4];
    int leftIndex = 0, rightIndex = 0;
    for (int c = 0; c < 4; ++c)
    {
        expandedFirst[c] = first[c] | (first[c] >> 5);
        expandedSecond[c] = second[c] | (second[c] >> 5);
        expandedCommon[c] = third[c] | (third[c] >> 5);
    }
    for (int j = 0; j < 4; ++j)
    {
        for (c = 0; c < 4; ++c)
        {
            leftPalette[j][c] = BlendDxtPair(expandedFirst[c], expandedCommon[c], j);
            rightPalette[j][c] = BlendDxtPair(expandedSecond[c], expandedCommon[c], j);
        }
    }
    for (int i = 0; i < 32; ++i)
    {
        for (c = 0; c < 4; ++c)
        {
            if (i % 8 < 4)
            {
                samples[i][c] = leftPalette[left[leftIndex]][c];
                if (c == 3)
                    ++leftIndex;
            }
            else
            {
                samples[i][c] = rightPalette[right[rightIndex]][c];
                if (c == 3)
                    ++rightIndex;
            }
        }
    }
}

int __fastcall EvaluateDxtEndpoints(unsigned int transparent, int channel, const int first[3],
    const int second[3], const int samples[16][4], int limit)
{
    int palette[4][4];
    PrepareDxtPalette(transparent, first, second, palette);
    int total = 0;
    for (int i = 0; i < 16; ++i)
    {
        if (!samples[i][3])
            total += DxtColorError(samples[i], palette[3], channel);
        else
        {
            int best = INT_MAX;
            for (int j = 0; j < 4; ++j)
            {
                UpdateDxtError(samples[i], palette[j], channel, best);
            }
            total += best;
        }
        if (total > limit)
            break;
    }
    return total;
}

int __fastcall EvaluateDxtEndpoints(unsigned int transparent, int channel, const int first[3],
    const int second[3], const int samples[16][4], const int indices[16], int limit)
{
    int palette[4][4];
    PrepareDxtPalette(transparent, first, second, palette);
    int total = 0;
    for (int i = 0; i < 16; ++i)
    {
        total += DxtColorError(samples[i], palette[indices[i]], channel);
        if (total > limit)
            break;
    }
    return total;
}

// Bit positions in DXT1 and DXT3 blocks. The names of these two tables
// are provisional. The three following tables correspond to the 3dfx
// FXT1 encoder. None of the five has an observed reader in the retail DLL.
int colorBitsDXT[2] = {
    offsetof(ZRenderD3DDxt1Block, color0) * CHAR_BIT,
    offsetof(ZRenderD3DDxt3Block, color0) * CHAR_BIT
};
int texelBitsDXT[2] = {
    offsetof(ZRenderD3DDxt1Block, selectors) * CHAR_BIT,
    offsetof(ZRenderD3DDxt3Block, selectors) * CHAR_BIT
};

// FXT1 MIXED stores four 15-bit colors after the two 32-bit selector
// fields. Each half uses a pair of colors and its own selector field.
enum { FxtSelectorBits = 16 * 2, FxtColorBits = 3 * 5 };
int colorBitsMIXED[2] = {2 * FxtSelectorBits, 2 * FxtSelectorBits + 2 * FxtColorBits};
int texelBitsMIXED[2] = {0, FxtSelectorBits};
int texelBitsALPHA[2] = {0, FxtSelectorBits};

// The destination format uses two RGB565 endpoints and sixteen two-bit selectors.
// The Windows searches use writable channel shifts and a common search radius.
int g_dxtChannelShifts[4] = {0, 8, 16, 24};
int g_dxtSearchRadius = 32;

static inline int DxtLower(int value, int mask)
{
    return (value - g_dxtSearchRadius < 0 ? 0 : value - g_dxtSearchRadius) & mask;
}

static inline int DxtUpper(int value, int mask)
{
    return (value + g_dxtSearchRadius > 255 ? 255 : value + g_dxtSearchRadius) & mask;
}

static inline unsigned int PackDxtEndpoint(const int color[3])
{
    return (color[2] >> 3) + ((color[0] & ~7) * 32 + (color[1] & ~3)) * 8;
}

// Write matching RGB565 fields in the low and high halves of the endpoint word.
static inline void WriteDxtChannel(unsigned int* output, int first, int second, int offset, int shift)
{
    for (int i = 0; i < 8 - shift; ++i)
    {
        output[(i + offset) >> 5] = (output[(i + offset) >> 5] & ~(1u << ((i + offset) & 31))) |
            (((first >> (i + shift)) & 1u) << ((i + offset) & 31));
        output[(i + offset + 16) >> 5] = (output[(i + offset + 16) >> 5] & ~(1u << ((i + offset + 16) & 31))) |
            (((second >> (i + shift)) & 1u) << ((i + offset + 16) & 31));
    }
}

// ZRenderD3DDxt1Block stores selectors as a signed word.
#define DXT_WRITE_BIT(words, bit, value) \
do { \
    reinterpret_cast<int*>(words)[(bit) >> 5] &= ~(1u << ((bit) & 31)); \
    reinterpret_cast<int*>(words)[(bit) >> 5] |= ((value) & 1u) << ((bit) & 31); \
} while (0)

int __fastcall CompressDxt1Block(unsigned int transparent, int stride, int x, int y,
    unsigned int* pixels, unsigned int* work, unsigned int* output)
{
    int components[4];
    int remap[4];
    int samples[16][4];
    int minimum[4], maximum[4];
    int trialUpper[3], trialLower[3];
    int lower[3], upper[3];
    int first[3], second[3], trialFirst[3], trialSecond[3];
    int order[3], indices[16];
    output[1] = 0;
    output[0] = 0;

    int strideBytes = stride * sizeof(unsigned int);
    int base = (y * stride + x) * sizeof(unsigned int);
    unsigned char* rowPixels = reinterpret_cast<unsigned char*>(pixels) + base;
    int row = 0;
    do
    {
        unsigned int* pixelPointer = reinterpret_cast<unsigned int*>(rowPixels);
        for (int column = 0; column < 4; ++column)
        {
            int pixel = *pixelPointer;
            int position = row * 4 + column;
            for (int c = 0; c < 4; ++c)
            {
                components[c] = (pixel >> g_dxtChannelShifts[c]) & 255;
                if (c != 3)
                    samples[position][c] = components[c];
                else if (components[c] < 128)
                    samples[position][c] = 0;
                else
                    samples[position][c] = 255;
            }
            ++pixelPointer;
        }
        rowPixels += strideBytes;
        ++row;
    } while (row < 4);

    FindDxtBounds(16, samples, minimum, maximum);
    int c;
    for (c = 0; c < 4; ++c)
        if (minimum[c] != maximum[c])
            break;
    if (c != 4)
    {
        for (c = 0; c < 3; ++c)
        {
            if (c != 1)
            {
                lower[c] = DxtLower(minimum[c], 0xf8);
                trialUpper[c] = DxtUpper(minimum[c], 0xf8);
                trialLower[c] = DxtLower(maximum[c], 0xf8);
                upper[c] = DxtUpper(maximum[c], 0xf8);
            }
            else
            {
                if (!transparent)
                {
                    lower[c] = DxtLower(minimum[c], 0xfc);
                    upper[c] = DxtUpper(maximum[c], 0xfc);
                }
                else
                {
                    lower[c] = DxtLower(minimum[c], 0xf8);
                    upper[c] = DxtUpper(maximum[c], 0xf8);
                }
            }
        }
    }
    else
    {
        for (c = 0; c < 3; ++c)
        {
            if (c != 1)
            {
                upper[c] = minimum[c] & 0xf8;
                trialLower[c] = upper[c];
                trialUpper[c] = upper[c];
                lower[c] = upper[c];
            }
            else
            {
                if (!transparent)
                    upper[c] = minimum[c] & 0xfc;
                else
                    upper[c] = minimum[c] & 0xf8;
                lower[c] = upper[c];
            }
        }
    }

    // Choose the highest-variance channel first. Its selectors and
    // step sizes also drive the two remaining channel searches.
    OrderDxtChannels(16, samples, order);
    for (c = 0; c < 3; ++c)
    {
        trialSecond[c] = 0;
        second[c] = 0;
        trialFirst[c] = 0;
        first[c] = 0;
    }
    int best = INT_MAX;
    int error;
    int step0 = (order[0] == 1 && !transparent) ? 4 : 8;
    int step1 = order[0] == 1 ? 4 : 8;
    int axis = order[0];
    for (trialFirst[axis] = lower[axis]; trialFirst[axis] <= upper[axis]; trialFirst[axis] += step0)
    {
        for (trialSecond[axis] = lower[axis]; trialSecond[axis] <= upper[axis]; trialSecond[axis] += step1)
        {
            error = EvaluateDxtEndpoints(transparent, axis, trialFirst, trialSecond,
                samples, best);
            if (error < best)
            {
                best = error;
                first[axis] = trialFirst[axis];
                second[axis] = trialSecond[axis];
            }
        }
    }
    AssignDxtIndices(transparent, axis, first, second, samples, indices);
    trialFirst[axis] = first[axis];
    trialSecond[axis] = second[axis];
    step0 = (order[0] == 1 && !transparent) ? 4 : 8;
    for (int pass = 1; pass < 3; ++pass)
    {
        axis = order[pass];
        best = INT_MAX;
        for (trialFirst[axis] = lower[axis]; trialFirst[axis] <= upper[axis]; trialFirst[axis] += step0)
        {
            for (trialSecond[axis] = lower[axis]; trialSecond[axis] <= upper[axis]; trialSecond[axis] += step1)
            {
                error = EvaluateDxtEndpoints(transparent, axis, trialFirst, trialSecond,
                    samples, indices, best);
                if (error < best)
                {
                    best = error;
                    first[axis] = trialFirst[axis];
                    second[axis] = trialSecond[axis];
                }
            }
        }
    }

    RebuildDxtColors(transparent, first, second, samples, indices);

    int i;
    unsigned int packedFirst = PackDxtEndpoint(first), packedSecond = PackDxtEndpoint(second);
    if (!transparent ? packedFirst < packedSecond : packedFirst > packedSecond)
    {
        for (c = 0; c < 3; ++c)
        {
            int value = second[c];
            second[c] = first[c];
            first[c] = value;
        }
        if (!transparent)
        {
            for (i = 0; i < 16; ++i)
                indices[i] = 3 - indices[i];
        }
        else
        {
            remap[0] = 2;
            remap[1] = 1;
            remap[2] = 0;
            remap[3] = 3;
            for (i = 0; i < 16; ++i)
                indices[i] = remap[indices[i]];
        }
    }
    if (!transparent)
    {
        remap[0] = 0;
        remap[1] = 2;
        remap[2] = 3;
        remap[3] = 1;
        for (i = 0; i < 16; ++i)
            indices[i] = remap[indices[i]];
    }
    else
    {
        remap[0] = 0;
        remap[1] = 2;
        remap[2] = 1;
        remap[3] = 3;
        for (i = 0; i < 16; ++i)
            indices[i] = remap[indices[i]];
    }

    WriteDxtChannel(output, first[2], second[2], 0, 3);
    WriteDxtChannel(output, first[1], second[1], 5, 2);
    WriteDxtChannel(output, first[0], second[0], 11, 3);

    RebuildDxtColors(transparent, first, second, samples, indices);
    for (row = 0; row < 4; ++row)
    {
        for (int column = 0; column < 4; ++column)
        {
            int k = row * 4 + column;
            const int* color = samples[k];
            work[(y + row) * stride + x + column] =
                (static_cast<unsigned int>(color[0]) << g_dxtChannelShifts[0]) |
                (static_cast<unsigned int>(color[1]) << g_dxtChannelShifts[1]) |
                (static_cast<unsigned int>(color[2]) << g_dxtChannelShifts[2]) |
                (static_cast<unsigned int>(color[3]) << g_dxtChannelShifts[3]);
            int index = indices[row * 4 + column];
            DXT_WRITE_BIT(output, row * 8 + column * 2 + 32, index);
            DXT_WRITE_BIT(output, row * 8 + column * 2 + 33, index >> 1);
        }
    }
    return 0;
}

#undef DXT_WRITE_BIT

// A second set of packed-pixel channel shifts follows the DXT1 search
// radius. Only the alpha entry has an observed read in the DXT3 path.
int g_dxt3ChannelShifts[4] = {0, 8, 16, 24};

int __fastcall CompressDxt3Block(unsigned int flags, int stride, int x, int y,
    unsigned int* pixels, unsigned int* work, unsigned int* output)
{
    int result = CompressDxt1Block(flags, stride, x, y, pixels, work, output + 2);
    int alpha[16];
    for (int row = 0; row < 4; ++row)
    {
        for (int column = 0; column < 4; ++column)
        {
            int pixel = pixels[(y + row) * stride + x + column];
            alpha[row * 4 + column] = ((pixel >> g_dxt3ChannelShifts[3]) >> 4) & 15;
        }
    }

    for (int i = 0; i < 16; ++i)
    {
        int value = alpha[i];
        for (int j = 0; j < 4; ++j)
        {
            int bit = i * 4 + j;
            output[bit >> 5] = (output[bit >> 5] & ~(1u << (bit & 31))) |
                (((value >> j) & 1u) << (bit & 31));
        }
    }
    return result;
}

char* __fastcall BitmapFormatName(int format)
{
    static char name[5];
    char* current = name;
    while (format)
    {
        char character = static_cast<char>(format >> 24);
        if ((character >= 'a' && character <= 'z') ||
            (character >= 'A' && character <= 'Z') ||
            (character >= '0' && character <= '9'))
            *current = character;
        else
            *current = '.';
        format <<= 8;
        ++current;
    }
    *current = 0;
    return name;
}

// Both callers pass the half dimensions. CopyFrom shifts the signed
// results of the virtual getters. ConfigureMips shifts unsigned inputs.
static inline void CountRemainingMips(unsigned int& count, int h, int w)
{
    while (w || h) {
        ++count;
        w >>= 1;
        h >>= 1;
    }
}

unsigned int __fastcall CalculateMipCount(unsigned int width, unsigned int height, bool generateMips)
{
    unsigned int count = 1;
    if (generateMips)
        CountRemainingMips(count, height >> 1, width >> 1);
    return count;
}

ZBitmap::ZBitmap(unsigned int format)
{
    m_textureId = 0; m_format = format;
    m_width = 0; m_height = 0;
    m_mipCount = 0; m_mips = 0; m_name = 0;
    m_ownsName = false; m_textureTypeId = 0;
}

// SetMipData reuses its record. Destruction and SetMipCount discard
// the whole array and preserve different direct and virtual count reads.
static inline void ReleaseMip(ZBitmap* bitmap, unsigned int level, bool reuse)
{
    if (bitmap->m_mips[level].ownsPixels)
    {
        delete[] static_cast<unsigned char*>(bitmap->m_mips[level].pixels);
        if (reuse)
            bitmap->m_mips[level].ownsPixels = false;
    }
}

ZBitmap::~ZBitmap()
{
    for (unsigned int i = 0; i < m_mipCount; ++i)
        ReleaseMip(this, i, false);
    if (m_mips) delete[] m_mips;
    if (m_ownsName) delete[] m_name;
}

void ZBitmap::AssignName(char* name)
{
    if (m_ownsName) {
        delete[] m_name;
        m_name = 0;
        m_ownsName = false;
    }
    if (name) {
        m_name = new char[strlen(name) + 1];
        strcpy(m_name, name);
        m_ownsName = true;
    } else m_name = "";
}

void ZBitmap::SetMipCount(unsigned int count)
{
    for (unsigned int i = 0; i < GetMipCount(); ++i)
        ReleaseMip(this, i, false);
    if (m_mips) delete[] m_mips;
    m_mipCount = count;
    m_mips = new ZRenderD3DBitmapMip[count];
    for (int j = 0; j < (int)m_mipCount; ++j) {
        m_mips[j].ownsPixels = false;
        m_mips[j].pixels = 0;
        m_mips[j].bytes = 0;
    }
}

void ZBitmap::ConfigureMips(unsigned int width, unsigned int height, bool generateMips)
{
    SetWidth(width);
    SetHeight(height);
    SetMipCount(CalculateMipCount(width, height, generateMips));
}

void ZBitmap::SetMipData(void* pixels, unsigned int bytes, unsigned int width, unsigned int height, unsigned int level, bool copy)
{
    ReleaseMip(this, level, true);
    if (copy) {
        m_mips[level].ownsPixels = true;
        m_mips[level].pixels = new unsigned char[bytes];
        memcpy(m_mips[level].pixels, pixels, bytes);
    } else m_mips[level].pixels = pixels;
    m_mips[level].bytes = bytes;
    m_mips[level].width = width;
    m_mips[level].height = height;
}

void ZBitmap::CopyFrom(ZBitmap* source, bool generateMips)
{
    SetWidth(source->GetWidth());
    SetHeight(source->GetHeight());
    unsigned int count = 1;
    if (generateMips) {
        int w = (int)GetWidth() >> 1;
        int h = (int)GetHeight() >> 1;
        CountRemainingMips(count, h, w);
    }
    SetMipCount(count);
    if (count > 1 && source->GetMipCount() > 1 && source->GetMipCount() == count) {
        unsigned int width = GetWidth();
        unsigned int height = GetHeight();
        unsigned int* pixels = AllocatePixels(width * height);
        for (unsigned int i = 0; i < count; ++i) {
            source->ReadPixels(pixels, 0, 0, width, height, width * 4, i);
            StorePixels(i, width, height, pixels);
            width = (width + 1) >> 1;
            height = (height + 1) >> 1;
        }
        delete[] pixels;
    } else {
        unsigned int* pixels = AllocatePixels(GetWidth() * GetHeight());
        source->ReadPixels(pixels, 0, 0, GetWidth(), GetHeight(), GetWidth() * 4, 0);
        GenerateMipData(0, GetWidth(), GetHeight(), pixels);
        delete[] pixels;
    }
}

static inline void NextMipDimensions(int& width, int& height)
{
    if (width > 1)
        width >>= 1;
    if (height > 1)
        height >>= 1;
}

#define MIP_PAIR(p, i, shift) ((((p)[i] >> (shift)) & 0xff) + (((p)[(i) + 1] >> (shift)) & 0xff))

void ZBitmap::GenerateMipData(unsigned int level, unsigned int width, unsigned int height, void* pixels)
{
    StorePixels(level, width, height, pixels);
    unsigned int nextLevel = level + 1;
    if (nextLevel == m_mipCount)
        return;

    int newWidth = width;
    int newHeight = height;
    NextMipDimensions(newWidth, newHeight);

    const int halfWidth = (int)width >> 1;
    const int halfHeight = (int)height >> 1;
    unsigned int* buffer = AllocatePixels(newWidth * newHeight);
    unsigned int* destination = buffer;
    const unsigned int* input = static_cast<const unsigned int*>(pixels);
    // The Windows traversal rounds an odd source width down to an even pitch.
    const int pitch = halfWidth * 2;
    for (int y = 0; y < newHeight; ++y)
    {
        for (int x = 0; x < newWidth; ++x)
        {
            if (halfWidth && halfHeight)
            {
                int r = MIP_PAIR(input, 0, 0) + MIP_PAIR(input, pitch, 0);
                int g = MIP_PAIR(input, 0, 8) + MIP_PAIR(input, pitch, 8);
                int b = MIP_PAIR(input, 0, 16) + MIP_PAIR(input, pitch, 16);
                unsigned int a = MIP_PAIR(input, 0, 24) + MIP_PAIR(input, pitch, 24);
                *destination++ = (r >> 2) + ((g >> 2) << 8) + ((b >> 2) << 16) + ((a >> 2) << 24);
            }
            else
            {
                // For width one, the same pair supplies every row.
                int r = MIP_PAIR(input, 0, 0);
                int g = MIP_PAIR(input, 0, 8);
                int b = MIP_PAIR(input, 0, 16);
                unsigned int a = MIP_PAIR(input, 0, 24);
                *destination++ = (r >> 1) + ((g >> 1) << 8) + ((b >> 1) << 16) + ((a >> 1) << 24);
            }
            if (halfWidth)
                input += 2;
        }
        if (halfHeight)
            input += pitch;
    }
    GenerateMipData(nextLevel, newWidth, newHeight, buffer);
    delete[] buffer;
}

#undef MIP_PAIR

static inline void WriteBitmapWord(char*& output, unsigned int value)
{
    *reinterpret_cast<unsigned int*>(output) = value;
    output += sizeof(value);
}

unsigned int ZBitmap::GetSerializedSize()
{
    // Seven words, then the name and its terminating zero.
    unsigned int bytes = 7 * sizeof(unsigned int) + 1;
    if (m_name) bytes += strlen(m_name);
    for (unsigned int i = 0; i < GetMipCount(); ++i) bytes += 4 + GetMip(i)->bytes;
    return bytes;
}

char* ZBitmap::Serialize(char* output)
{
    WriteBitmapWord(output, m_format);
    WriteBitmapWord(output, m_textureId);
    WriteBitmapWord(output, (GetWidth() << 16) | GetHeight());
    WriteBitmapWord(output, GetMipCount());
    WriteBitmapWord(output, GetBitmapFlags());
    WriteBitmapWord(output, GetTextureTypeId());
    WriteBitmapWord(output, GetTileChecksum());
    if (m_name) {
        memcpy(output, m_name, strlen(m_name));
        output += strlen(m_name);
    }
    *output++ = 0;
    for (unsigned int i = 0; i < GetMipCount(); ++i) {
        ZRenderD3DBitmapMip* mip = GetMip(i);
        WriteBitmapWord(output, mip->bytes);
        memcpy(output, mip->pixels, mip->bytes);
        output += mip->bytes;
    }
    return output;
}

static inline unsigned int NextBitmapWord(char*& input)
{
    input += sizeof(unsigned int);
    return *reinterpret_cast<unsigned int*>(input);
}

char* ZBitmap::Deserialize(char* input)
{
    unsigned int format = *reinterpret_cast<unsigned int*>(input); input += 4;
    if (format != m_format) {
        ModuleDebugBreak();
    }
    m_textureId = *reinterpret_cast<unsigned int*>(input);
    int dimensions = NextBitmapWord(input);
    SetWidth(dimensions >> 16);
    SetHeight(dimensions & 0xffff);
    SetMipCount(NextBitmapWord(input));
    SetBitmapFlags(NextBitmapWord(input));
    SetTextureTypeId(NextBitmapWord(input));
    SetTileChecksum(NextBitmapWord(input));
    input += 4;
    m_name = input;
    input += strlen(input) + 1;
    int width = GetWidth();
    int height = GetHeight();
    for (unsigned int i = 0; i < GetMipCount(); ++i) {
        unsigned int bytes = *reinterpret_cast<unsigned int*>(input); input += 4;
        SetMipData(input, bytes, width, height, i, false);
        input += bytes;
        NextMipDimensions(width, height);
    }
    return input;
}

ZRenderD3DPaletteBitmap::ZRenderD3DPaletteBitmap() : ZBitmap('PALN')
{
    m_palette = 0;
    m_ownsPalette = false;
}

ZRenderD3DPaletteBitmap::ZRenderD3DPaletteBitmap(unsigned int format) : ZBitmap(format)
{
    m_palette = 0;
    m_ownsPalette = false;
}

ZRenderD3DPaletteBitmap::ZRenderD3DPaletteBitmap(unsigned char* pixels, int width, int height, unsigned int* palette, int count,
    unsigned int red, unsigned int green, unsigned int blue, unsigned int alpha, bool invert)
    : ZBitmap('PALN')
{
    m_width = width;
    m_height = height;
    SetMipCount(1);
    SetMipData(pixels, width * height, width, height, 0, true);
    m_palette = AllocatePixels(count);
    m_ownsPalette = true;
    m_paletteCount = count;
    unsigned int masks[4] = {red, green, blue, alpha};
    unsigned int sizes[4], shifts[4];
    for (int j = 0; j < 4; ++j)
    {
        unsigned int mask = masks[j];
        shifts[j] = 0;
        sizes[j] = 8;
        // This constructor assumes a nonzero mask for each channel.
        while (!(mask & 1))
        {
            ++shifts[j];
            mask >>= 1;
        }
        while (mask)
        {
            --sizes[j];
            mask >>= 1;
        }
    }
    for (int i = 0; i < static_cast<int>(m_paletteCount); ++i)
    {
        unsigned int color = palette[i];
        unsigned int r = ((color & red) >> shifts[0]) << sizes[0];
        unsigned int g = ((color & green) >> shifts[1]) << sizes[1];
        unsigned int b = ((color & blue) >> shifts[2]) << sizes[2];
        unsigned int a = ((color & alpha) >> shifts[3]) << sizes[3];
        if (invert)
            m_palette[i] = r + (g << 8) + (b << 16) + ((255 - a) << 24);
        else
            m_palette[i] = r + (g << 8) + (b << 16) + (a << 24);
    }
}

ZRenderD3DPaletteBitmap::~ZRenderD3DPaletteBitmap()
{
    if (m_ownsPalette) delete[] m_palette;
}

void ZRenderD3DPaletteBitmap::CopyFrom(ZBitmap*, bool)
{
    ModuleDebugBreak();
}

void ZRenderD3DPaletteBitmap::SetPalette(unsigned int* palette, unsigned int count, bool copy)
{
    if(m_ownsPalette) {
        delete[] m_palette;
        m_palette=0;
        m_ownsPalette=false;
    }
    m_paletteCount=count;
    if(copy) {
        m_palette = AllocatePixels(count);
        memcpy(m_palette,palette,m_paletteCount*4);
        m_ownsPalette=true;
    } else m_palette=palette;
}

unsigned int ZRenderD3DPaletteBitmap::GetSerializedSize()
{
    unsigned int bytes = ZBitmap::GetSerializedSize();
    bytes += 4 + m_paletteCount * 4;
    return bytes;
}

char* ZRenderD3DPaletteBitmap::Serialize(char* output)
{
    output = ZBitmap::Serialize(output);
    WriteBitmapWord(output, m_paletteCount);
    memcpy(output, m_palette, m_paletteCount * 4);
    return output + m_paletteCount * 4;
}

char* ZRenderD3DPaletteBitmap::Deserialize(char* input)
{
    input = ZBitmap::Deserialize(input);
    m_paletteCount = *reinterpret_cast<unsigned int*>(input);
    input += 4;
    m_palette = reinterpret_cast<unsigned int*>(input);
    return input + m_paletteCount * 4;
}

void ZRenderD3DPaletteBitmap::ReadPixels(void* output,int x,int y,unsigned int width,unsigned int height,int pitch,unsigned int level)
{
    ZRenderD3DBitmapMip* mip=GetMip(level);
    if (mip->width != width)
        ModuleDebugBreak();
    if (mip->height != height)
        ModuleDebugBreak();
    unsigned int offset=mip->width*y+x;
    unsigned char* pixels=(unsigned char*)mip->pixels;
    for(int row=0;row<(int)height;++row) {
        for(int column=0;column<(int)width;++column)
            ((unsigned int*)output)[column]=m_palette[pixels[offset+column]];
        offset+=mip->width;
        output=(char*)output+pitch;
    }
}

static inline const unsigned int& ColorAt(const ZRenderD3DPaletteBitmap* bitmap, unsigned char index)
{
    return bitmap->m_palette[index];
}

static inline const unsigned int& ColorAt(const ZBitmap*, const unsigned int& pixel)
{
    return pixel;
}

// Uncompressed copies read the mip width again at the end of each row.
template<class Bitmap, class Pixel>
static __forceinline void CopyRows(Bitmap* bitmap, ZRenderD3DBitmapRegion* output, const ZColorMask& conversion,
    const Pixel* source, const unsigned int& stride)
{
    char* destination = static_cast<char*>(output->pixels);
    for (int sy = 0; sy < static_cast<int>(output->height); ++sy)
    {
        for (int sx = 0; sx < static_cast<int>(output->width); ++sx)
        {
            if (output->bits == 16)
                reinterpret_cast<unsigned short*>(destination)[sx] =
                    static_cast<unsigned short>(conversion.SrcToDst(ColorAt(bitmap, source[sx]), output->flipped));
            else
                reinterpret_cast<unsigned int*>(destination)[sx] =
                    conversion.SrcToDst(ColorAt(bitmap, source[sx]), output->flipped);
        }
        source += stride;
        destination += output->pitch;
    }
}

template<class Pixel, class Bitmap>
static inline void CopyUncompressed(Bitmap* bitmap, ZRenderD3DBitmapRegion* output, unsigned int level)
{
    ZRenderD3DBitmapMip* mip = bitmap->GetMip(level);
    ZColorMask conversion;
    conversion.InitSrc(0xff, 0xff00, 0xff0000, 0xff000000);
    conversion.InitDst(output->red, output->green, output->blue, output->alpha);
    const Pixel* source = static_cast<const Pixel*>(mip->pixels) + output->y * mip->width + output->x;
    CopyRows(bitmap, output, conversion, source, mip->width);
}

void ZRenderD3DPaletteBitmap::CopyTo(ZRenderD3DBitmapRegion* output, unsigned int level) const
{
    CopyUncompressed<unsigned char>(this, output, level);
}

ZRenderD3DOpacityPaletteBitmap::ZRenderD3DOpacityPaletteBitmap() : ZRenderD3DPaletteBitmap('PALO')
{
    m_opacity=0;
    m_ownsOpacity=false;
}

ZRenderD3DOpacityPaletteBitmap::ZRenderD3DOpacityPaletteBitmap(unsigned int format) : ZRenderD3DPaletteBitmap(format)
{
    m_opacity=0;
    m_ownsOpacity=false;
}

ZRenderD3DOpacityPaletteBitmap::ZRenderD3DOpacityPaletteBitmap(unsigned char* pixels, int width, int height, unsigned int* palette, int count, const char* opacity,
    unsigned int red, unsigned int green, unsigned int blue, unsigned int alpha, bool invert)
    : ZRenderD3DPaletteBitmap(pixels, width, height, palette, count, red, green, blue, alpha, invert)
{
    // Both earlier PC builds tag the texture ID and leave the PALN format in place.
    m_textureId = 'PALO';
    int size = width * height;
    m_opacity = new char[size];
    for (int i = 0; i < size; ++i)
        m_opacity[i] = static_cast<char>(255 - opacity[i]);
    m_ownsOpacity = true;
}

ZRenderD3DOpacityPaletteBitmap::~ZRenderD3DOpacityPaletteBitmap()
{
    if (m_ownsOpacity) delete[] m_opacity;
}

unsigned int ZRenderD3DOpacityPaletteBitmap::GetSerializedSize()
{
    unsigned int bytes = ZRenderD3DPaletteBitmap::GetSerializedSize();
    return bytes + GetWidth() * GetHeight();
}

char* ZRenderD3DOpacityPaletteBitmap::Serialize(char* output)
{
    output = ZRenderD3DPaletteBitmap::Serialize(output);
    memcpy(output, m_opacity, GetWidth() * GetHeight());
    return output + GetWidth() * GetHeight();
}

char* ZRenderD3DOpacityPaletteBitmap::Deserialize(char* input)
{
    input = ZRenderD3DPaletteBitmap::Deserialize(input);
    m_opacity = input;
    return input + GetWidth() * GetHeight();
}

void ZRenderD3DOpacityPaletteBitmap::ReadPixels(void* output, int x, int y, unsigned int width, unsigned int height, int pitch, unsigned int level)
{
    ZRenderD3DBitmapMip* mip=GetMip(level);
    int index=mip->width*y+x;
    unsigned char* pixels=(unsigned char*)mip->pixels;
    for(int row=0;row<(int)height;++row) {
        for(int column=0;column<(int)width;++column) {
            ((unsigned int*)output)[column]=m_palette[pixels[index+column]] & 0xffffff;
            ((unsigned int*)output)[column]|=m_opacity[index+column]<<24;
        }
        index+=mip->width;
        output=(char*)output+pitch;
    }
}

ZRenderD3DRgbaBitmap::ZRenderD3DRgbaBitmap() : ZBitmap('RGBA') {}

ZRenderD3DRgbaBitmap::ZRenderD3DRgbaBitmap(unsigned int format) : ZBitmap(format) {}

ZRenderD3DRgbaBitmap::ZRenderD3DRgbaBitmap(unsigned int* pixels, int width, int height,
    unsigned int red, unsigned int green, unsigned int blue, unsigned int alpha, bool invert)
    : ZBitmap('RGBA')
{
    m_width = width;
    m_height = height;
    SetMipCount(1);
    ZColorMask conversion;
    conversion.InitSrc(red, green, blue, alpha);
    conversion.InitDst(0xff, 0xff00, 0xff0000, 0xff000000);
    int count = width * height;
    unsigned int* out = AllocatePixels(count);
    const unsigned int* source = pixels;
    for (int i = 0; i < count; ++i)
        out[i] = conversion.SrcToDst(source[i], invert);
    SetMipData(out, count * 4, width, height, 0, true);
    delete[] out;
}

void ZRenderD3DRgbaBitmap::ReadPixels(void* output, int x, int y, unsigned int width, unsigned int height, int pitch, unsigned int level)
{
    ZRenderD3DBitmapMip* mip = GetMip(level);
    unsigned int offset = mip->width * y + x;
    unsigned int* source = static_cast<unsigned int*>(mip->pixels);
    for (int row = 0; row < static_cast<int>(height); ++row)
    {
        for (int column = 0; column < static_cast<int>(width); ++column)
            static_cast<unsigned int*>(output)[column] = source[offset + column];
        offset += mip->width;
        output = static_cast<char*>(output) + pitch;
    }
}

void ZRenderD3DRgbaBitmap::CopyTo(ZRenderD3DBitmapRegion* output, unsigned int level) const
{
    CopyUncompressed<unsigned int>(this, output, level);
}

void ZRenderD3DRgbaBitmap::StorePixels(unsigned int level, unsigned int width, unsigned int height, void* pixels)
{
    SetMipData(pixels, width * height * 4, width, height, level, true);
}

static inline void StoreBlock(unsigned int* dest, int position, unsigned int (&encoded)[2])
{
    dest[position] = encoded[0];
    dest[position + 1] = encoded[1];
}

static inline void StoreBlock(unsigned int* dest, int position, unsigned int (&encoded)[4])
{
    dest[position] = encoded[0];
    dest[position + 1] = encoded[1];
    dest[position + 2] = encoded[2];
    dest[position + 3] = encoded[3];
}

ZRenderD3DDxt1Bitmap::ZRenderD3DDxt1Bitmap() : ZBitmap('DXT1') {}

ZRenderD3DDxt1Bitmap::ZRenderD3DDxt1Bitmap(unsigned int format) : ZBitmap(format) {}

// Clamp partial blocks to the last row and column of the mip.
template<class Block, class Bitmap>
static inline void StoreDxt(Bitmap* bitmap, unsigned int level, unsigned int rawWidth,
    unsigned int rawHeight, void* pixels)
{
    enum { blockWords = sizeof(Block) / sizeof(unsigned int) };
    int width = (int)rawWidth, height = (int)rawHeight;
    int alignedWidth = (width + 3) & ~3;
    int alignedHeight = (height + 3) & ~3;
    int words = (alignedWidth * alignedHeight) >> (blockWords == 2 ? 3 : 2);
    unsigned int* compressed = new unsigned int[words];
    int position = 0;
    for (int y = 0; y < alignedHeight - 3; y += 4)
    {
        for (int x = 0; x < alignedWidth - 3; x += 4)
        {
            unsigned int block[16], work[16], encoded[blockWords];
            bool transparent = false;
            for (int yy = 0; yy < 4; ++yy)
            {
                for (int xx = 0; xx < 4; ++xx)
                {
                    int sourceY = yy < height - y ? yy + y : height - 1;
                    int sourceX = xx < width - x ? xx + x : width - 1;
                    block[yy * 4 + xx] = static_cast<unsigned int*>(pixels)[sourceY * width + sourceX];
                    if (blockWords == 2 && (block[yy * 4 + xx] >> 24) < 128)
                        transparent = true;
                }
            }
            if (blockWords == 2)
                CompressDxt1Block(transparent, 4, 0, 0, block, work, encoded);
            else
                CompressDxt3Block(0, 4, 0, 0, block, work, encoded);
            StoreBlock(compressed, position, encoded);
            position += blockWords;
        }
    }
    bitmap->SetMipData(compressed, words << 2, width, height, level, true);
    delete[] compressed;
}

void ZRenderD3DDxt1Bitmap::StorePixels(unsigned int level, unsigned int width, unsigned int height, void* pixels)
{
    StoreDxt<ZRenderD3DDxt1Block>(this, level, width, height, pixels);
}

// Both decoders expand the same RGB565 palette. VC6 changes the DXT3 loop
// register allocation when endpoint extraction is a separate inline call.
#define UNPACK_565(c, value) \
    c.red = (value >> 8) & 0xf8; \
    c.green = (value >> 3) & 0xfc; \
    c.blue = (value & 31) << 3

#define DECODE_ENDPOINTS(pack, colors) \
    UNPACK_565(c0, first); \
    UNPACK_565(c1, second); \
    colors[0] = pack(c0.red, c0.green, c0.blue); \
    colors[1] = pack(c1.red, c1.green, c1.blue)

#define DECODE_COLORS(block, colors, pack) \
    struct Components { int red, green, blue; }; \
    Components c0, c1; \
    unsigned short first = block->color0, second = block->color1; \
    if (first > second) \
    { \
        DECODE_ENDPOINTS(pack, colors); \
        colors[2] = pack((2*c0.red+c1.red)/3, (2*c0.green+c1.green)/3, (2*c0.blue+c1.blue)/3); \
        colors[3] = pack((c0.red+2*c1.red)/3, (c0.green+2*c1.green)/3, (c0.blue+2*c1.blue)/3); \
    } \
    else \
    { \
        DECODE_ENDPOINTS(pack, colors); \
        colors[2] = pack((c0.red+c1.red)>>1, (c0.green+c1.green)>>1, (c0.blue+c1.blue)>>1); \
        colors[3] = 0; \
    }

inline int PackDxt1Color(int red, int green, int blue)
{
    return 0xff000000 + (red << 16) + (green << 8) + blue;
}

void ZRenderD3DDxt1Bitmap::DecodeBlock(unsigned int* output, const ZRenderD3DDxt1Block* block, int stride) const
{
    int colors[4];
    DECODE_COLORS(block, colors, PackDxt1Color)
    int x = 0;
    for (int i = 0; i < 16; ++i)
    {
        output[x] = colors[(block->selectors >> (i << 1)) & 3];
        ++x;
        if (x == 4) { output += stride; x = 0; }
    }
}

// Reconstructed common traversal. VC6 reproduces both callers in this order.
template<class Bitmap, class Block>
struct DxtCopy
{
    // Decoding advances the local destination across rows of 4x4 blocks.
    static __forceinline void DecodeMip(const Bitmap* self, unsigned int*& row, unsigned int level);
    static __forceinline void CopyTo(const Bitmap* self, ZRenderD3DBitmapRegion* output, unsigned int level);
};

template<class Bitmap, class Block>
__forceinline void DxtCopy<Bitmap, Block>::DecodeMip(const Bitmap* self, unsigned int*& row, unsigned int level)
{
    ZRenderD3DBitmapMip* mip = self->GetMip(level);
    int width = (mip->width + 3) & ~3;
    int height = (mip->height + 3) & ~3;
    const int* encoded = static_cast<const int*>(mip->pixels);
    int position = 0;
    for (int y = 0; y < height - 3; y += 4)
    {
        for (int x = 0; x < width - 3; x += 4)
        {
            self->DecodeBlock(row + x, reinterpret_cast<const Block*>(encoded + position), width);
            position += sizeof(Block) / sizeof(*encoded);
        }
        row += width * 4;
    }
}

template<class Bitmap, class Block>
__forceinline void DxtCopy<Bitmap, Block>::CopyTo(const Bitmap* self, ZRenderD3DBitmapRegion* output, unsigned int level)
{
    ZRenderD3DBitmapMip* mip = self->GetMip(level);
    int stride = (mip->width + 3) & ~3;
    int height = (mip->height + 3) & ~3;
    unsigned int* pixels = AllocatePixels(stride * height);
    self->DecodeMip(pixels, level);
    ZColorMask conversion;
    conversion.InitARGB(output);
    CopyRows(self, output, conversion, pixels + output->y * stride + output->x, stride);
    delete[] pixels;
}

void ZRenderD3DDxt1Bitmap::DecodeMip(unsigned int* output, unsigned int level) const
{
    DxtCopy<ZRenderD3DDxt1Bitmap, ZRenderD3DDxt1Block>::DecodeMip(this, output, level);
}

void ZRenderD3DDxt1Bitmap::CopyTo(ZRenderD3DBitmapRegion* output, unsigned int level) const
{
    DxtCopy<ZRenderD3DDxt1Bitmap, ZRenderD3DDxt1Block>::CopyTo(this, output, level);
}

ZRenderD3DDxt3Bitmap::ZRenderD3DDxt3Bitmap() : ZBitmap('DXT3') {}

ZRenderD3DDxt3Bitmap::ZRenderD3DDxt3Bitmap(unsigned int format) : ZBitmap(format) {}

void ZRenderD3DDxt3Bitmap::StorePixels(unsigned int level, unsigned int width, unsigned int height, void* pixels)
{
    StoreDxt<ZRenderD3DDxt3Block>(this, level, width, height, pixels);
}

#pragma optimize("a", on)
// The compressed block and output buffer are disjoint.
inline int PackDxt3Color(int red, int green, int blue)
{
    return (((red << 8) + green) << 8) + blue;
}

void ZRenderD3DDxt3Bitmap::DecodeBlock(unsigned int* output, const ZRenderD3DDxt3Block* block, int stride) const
{
    int colors[4];
    DECODE_COLORS(block, colors, PackDxt3Color)
    int x = 0;
    for (int i = 0; i < 16; ++i)
    {
        int index = (block->selectors >> (i << 1)) & 3;
        int alphaBit = i << 2;
        int alpha = alphaBit < 32 ? block->alpha0 : block->alpha1;
        // Preserve the original VC6/x86 variable-shift semantics: the selected
        // word uses the low five count bits, including for alphaBit >= 32.
        output[x] = colors[index] + (((alpha >> alphaBit) & 15) * 16 << 24);
        ++x;
        if (x == 4) { output += stride; x = 0; }
    }
}
#pragma optimize("", on)
#undef DECODE_COLORS
#undef DECODE_ENDPOINTS
#undef UNPACK_565

void ZRenderD3DDxt3Bitmap::DecodeMip(unsigned int* output, unsigned int level) const
{
    DxtCopy<ZRenderD3DDxt3Bitmap, ZRenderD3DDxt3Block>::DecodeMip(this, output, level);
}

void ZRenderD3DDxt3Bitmap::CopyTo(ZRenderD3DBitmapRegion* output, unsigned int level) const
{
    DxtCopy<ZRenderD3DDxt3Bitmap, ZRenderD3DDxt3Block>::CopyTo(this, output, level);
}

// Interleave the x and y coordinate bits for each mip.
template<class Pixel, class Bitmap>
static inline void SwizzlePixels(Bitmap* bitmap)
{
    for (int level = 0; level < (int)bitmap->m_mipCount; ++level)
    {
        BitmapSwizzle swizzle;
        swizzle.Initialize(bitmap->m_mips[level].width, bitmap->m_mips[level].height, 0);
        swizzle.currentY = 0;
        Pixel* temp = new Pixel[bitmap->m_mips[level].width * bitmap->m_mips[level].height];
        Pixel* pixels = static_cast<Pixel*>(bitmap->m_mips[level].pixels);
        int index = 0;
        for (int y = 0; y < (int)bitmap->m_mips[level].height; ++y)
        {
            swizzle.currentX = 0;
            for (int x = 0; x < (int)bitmap->m_mips[level].width; ++x)
            {
                temp[swizzle.currentX | swizzle.currentY] = pixels[index++];
                swizzle.currentX = (swizzle.currentX - swizzle.maskX) & swizzle.maskX;
            }
            swizzle.currentY = (swizzle.currentY - swizzle.maskY) & swizzle.maskY;
        }
        memcpy(pixels, temp, bitmap->m_mips[level].width * bitmap->m_mips[level].height * sizeof(Pixel));
        delete[] temp;
    }
}

void ZBitmap::Swizzle()
{
    SwizzlePixels<unsigned int>(this);
}

// Keep this definition between the callers. VC6 reuses dimensions only in the second.
void BitmapSwizzle::Initialize(unsigned int w, unsigned int h, unsigned int d)
{
    width=w; height=h; depth=d;
    maskX=0; maskY=0; maskZ=0; currentX=0; currentY=0; currentZ=0;
    unsigned int coordinateBit=1, bit=1, changed;
    do {
        changed=0;
        if(coordinateBit<w) { maskX |= bit; bit <<= 1; changed=bit; }
        if(coordinateBit<h) { maskY |= bit; bit <<= 1; changed=bit; }
        if(coordinateBit<d) { maskZ |= bit; bit <<= 1; changed=bit; }
        coordinateBit <<= 1;
    } while(changed);
}

void ZRenderD3DPaletteBitmap::Swizzle()
{
    SwizzlePixels<unsigned char>(this);
}
