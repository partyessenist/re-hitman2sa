#ifndef REH2_TEXTURE_PACK_H
#define REH2_TEXTURE_PACK_H

// Offsets are relative to the start of the buffer. Only the prefix
// is shared. PS2 uses counted tables and D3D indexes by texture ID.
struct STexturePackPrefix
{
    unsigned int textureTableOffset;
    unsigned int animationTableOffset; // Windows meaning only
    // InstallTextureBuffer adds this to the pack base on both platforms.
    // The scene packs store the byte count on PS2 and a constant 3 on PC.
    int dataEndOffset;
};

// The D3D animation table points to a word count followed by that
// many texture IDs. The manager copies the entire list including the
// count. Frame zero names the texture that owns the list.
struct TextureFrames
{
    static const unsigned int& Count(const unsigned int* frames) { return frames[0]; }
    static const unsigned int& TextureId(const unsigned int* frames, unsigned int frame)
    {
        return frames[frame + 1];
    }
};

#endif
