#ifndef REH2_PACKEDCOLOR_H
#define REH2_PACKEDCOLOR_H

// The wider temporaries keep the channel on the x87 stack. The comparisons
// and both bounds use single precision in each Windows caller.
static inline float ClampColorChannel(double value)
{
    double limited = static_cast<float>(value) < 0.0f ? 0.0f
                   : static_cast<float>(value) > 255.0f ? 255.0f
                   : static_cast<float>(value);
    return static_cast<float>(limited);
}

struct PackedChannels
{
    float rgb[3];
    float alpha;
};

static inline unsigned int PackColor(PackedChannels& color)
{
    color.rgb[0] = ClampColorChannel(color.rgb[0]);
    color.rgb[1] = ClampColorChannel(color.rgb[1]);
    color.rgb[2] = ClampColorChannel(color.rgb[2]);
    float alpha = ClampColorChannel(color.alpha);
    return (static_cast<int>(alpha * 16777216.0f) & 0xff000000)
         | (static_cast<int>(color.rgb[1] * 256.0f) & 0xff00)
         | (static_cast<int>(color.rgb[0] * 65536.0f) & 0xff0000)
         | (static_cast<int>(color.rgb[2]) & 0xff);
}

template<class T, class Color>
static __forceinline void LightRGB(T& r, T& g, T& b, const Color& packed, float multiplier)
{
    r = static_cast<T>((int(packed >> 16) & 255) * multiplier);
    g = static_cast<T>((int(packed >> 8) & 255) * multiplier);
    b = static_cast<T>((packed & 255) * multiplier);
}

static inline void LightRGB(float* out, const unsigned int& packed, float multiplier)
{
    LightRGB(out[0], out[1], out[2], packed, multiplier);
}

// LightVertices uses the expression directly. Calling UnpackRGB there
// changes x87 scheduling in the lighting passes under VC6 /Ob1.
#define REH2_UNPACK_VERTEX_RGB(out, packed) \
    do { \
        (out)[0] = (((packed) >> 16) & 255) * (1.0f / 255.0f); \
        (out)[1] = (((packed) >> 8) & 255) * (1.0f / 255.0f); \
        (out)[2] = ((packed) & 255) * (1.0f / 255.0f); \
    } while (0)

static inline void UnpackRGB(float* out, unsigned int packed)
{
    REH2_UNPACK_VERTEX_RGB(out, packed);
}

#endif
