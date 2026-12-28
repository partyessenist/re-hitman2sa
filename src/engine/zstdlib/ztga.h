#ifndef REH2_TGA_H
#define REH2_TGA_H

#include "engine/system/sysmem_import.h"
#include "engine/zstl/vector"

#pragma pack(push, 1)
// Provisional Windows owner and entry types. The two cleanup paths read
// the data pointer at +4 and the three vector pointers at +1a.
// The February header reader expands a 16-bit directory tag to a
// full word before storing it alongside the payload and byte count.
struct TgaEntry
{
    unsigned int tag;
    void* data;
    unsigned int size;
};

// The file cleanup frees each entry, clears the range and then releases
// the vector storage. Keep the list and the owning cleanup separate.
// Both the list type and the ownership boundary are provisional.
struct TgaEntryList
{
    TgaEntryList() : entries() {}

    void FreeEntries()
    {
        for (TgaEntry** p = entries.begin(); p != entries.end(); ++p)
        {
            if ((*p)->data)
                ModuleFree((*p)->data);
            ModuleFree(*p);
        }
    }

    zstd::vector<TgaEntry*> entries;
};

struct TgaEntries
{
    ~TgaEntries()
    {
        list.FreeEntries();
        list.entries.clear();
    }

    TgaEntryList list;
};

struct TgaExtension
{
    unsigned short size;
    char author[41];
    char comments[324];
    // These are the byte counts consumed by the earlier readers.
    // The date and job time each consume one byte per component.
    unsigned char dateTime[6];
    char jobName[41];
    unsigned char jobTime[3];
    char software[41];
    unsigned char version[3];
    unsigned int keyColor;
    unsigned short pixelAspect[2];
    unsigned short gamma[2];
    unsigned int correctionOffset;
    unsigned int stampOffset;
    unsigned int scanLineOffset;
    unsigned char attributeType;
    unsigned char unknown[9];
};

struct TgaFooter
{
    unsigned int extensionOffset;
    unsigned int directoryOffset;
    char signature[18];
};

struct TgaFile
{
    char idSize;
    unsigned char mapType;
    char imageType;
    unsigned short mapStart;
    unsigned short mapLength;
    char mapDepth;
    unsigned short x;
    unsigned short y;
    unsigned short width;
    unsigned short height;
    char depth;
    unsigned char descriptor;
    unsigned int unknown_12;
    unsigned char* colorMap;
    TgaEntries entries;
    // February DLLs use a four-byte larger directory. The fields after
    // it are projected from that layout. Only the stack extent and
    // vector cleanup are visible in the retail writer.
    TgaExtension extension;
    unsigned char unknown_215;
    unsigned short* colorCorrection;
    TgaFooter footer;
    bool extended;
    unsigned int pixelOffset;
    unsigned int* image;
    unsigned int imageSize;
};
#pragma pack(pop)

void __fastcall WriteTgaImage(const char* filename, unsigned int* pixels,
                              int width, int height, int bytesPerPixel);

#endif
