#define REH2_ZSTL_LAYERED_DESTROY
#include "engine/system/sysfile.h"
#ifdef _DEBUG
#include "engine/system/syscom.h"
#endif
#include <string.h>
#include "ztga.h"

// Both February DLLs retain the RLE decoder and the release of a
// loaded image. No callers of these functions survive in retail.
struct TgaInput
{
    unsigned char* current;
    unsigned char* start;
    int size;
    char Take() { return static_cast<char>(*current++); }
};

char __fastcall TakeByte(TgaInput* input)
{
    return input->Take();
}

unsigned short __fastcall TakeWord(TgaInput* input)
{
    unsigned short value = *input->current++;
    value += *input->current++ << 8;
    return value;
}

unsigned int __fastcall TakeDword(TgaInput* input)
{
    unsigned int value = *input->current++;
    value += *input->current++ << 8;
    value += *input->current++ << 16;
    value += static_cast<unsigned int>(*input->current++) << 24;
    return value;
}

// The earlier DLLs retain both helpers. ECX carries the value and EDX
// the path. Pass the address of a local copy to the file interface.
void __fastcall AppendByte(unsigned char value, const char* filename)
{
    unsigned char byte = value;
    g_pSysFile->Append(filename, &byte, 1);
}

void __fastcall AppendWord(unsigned short value, const char* filename)
{
    unsigned short word = value;
    g_pSysFile->Append(filename, &word, 2);
}

short __fastcall DecodeLine(unsigned char* bytes, unsigned short width, unsigned short depth, TgaInput* input)
{
    unsigned short pos = 0, total = 0, pixels = 0;
    while (pixels < width)
    {
        unsigned short count = input->Take();
        if (pixels + (count & 0x7f) + 1 > width)
            return -1;
        if (count & 0x80)
        {
            count &= 0x7f;
            pixels += count + 1;
            unsigned short start = pos;
            total += (count + 1) * depth;
            for (unsigned short j = 0; j < depth; ++j)
                bytes[pos++] = input->Take();
            while (count--)
                for (unsigned short k = 0; k < depth; ++k)
                    bytes[pos++] = bytes[start + k];
        }
        else
        {
            pixels += count + 1;
            total += (count + 1) * depth;
            do
            {
                for (unsigned short k = 0; k < depth; ++k)
                    bytes[pos++] = input->Take();
            } while (count--);
        }
    }
    return total;
}

// The three loader paths and the color quantizer agree on the
// picture payload. Only the filename overload copies the two strings.
#pragma pack(push, 1)
struct TgaPicture
{
    char author[41];
    char comments[324];
    int width;
    int height;
    unsigned int flags;
    unsigned int* pixels;
    unsigned int unknown_017d;
};
#pragma pack(pop)

static inline TgaPicture* AllocPicture(int width, int height, int& size)
{
    size = width * height * sizeof(unsigned int) + sizeof(TgaPicture);
    return static_cast<TgaPicture*>(allocateMemory(size));
}

TgaPicture* __fastcall CreatePicture(int width, int height, int mode)
{
    int size;
    TgaPicture* picture;
    // Both earlier DLLs branch on this value and use the same allocator in both arms.
    if (mode == 0)
        picture = AllocPicture(width, height, size);
    else
        picture = AllocPicture(width, height, size);
    memset(picture, 0, size);
    picture->unknown_017d = 1;
    picture->width = width;
    picture->height = height;
    picture->pixels = reinterpret_cast<unsigned int*>(picture + 1);
    picture->flags = 0;
    return picture;
}

// Both February DLLs keep the reader and converter. The directory
// uses the smaller retail zstd vector and the retail allocator slots.
short __fastcall ReadTgaHeader(TgaFile* file, TgaInput* input)
{
    file->idSize = TakeByte(input);
    file->mapType = TakeByte(input);
    file->imageType = TakeByte(input);
    file->mapStart = TakeWord(input);
    file->mapLength = TakeWord(input);
    file->mapDepth = TakeByte(input);
    file->x = TakeWord(input);
    file->y = TakeWord(input);
    file->width = TakeWord(input);
    file->height = TakeWord(input);
    file->depth = TakeByte(input);
    file->descriptor = TakeByte(input);
    input->current += file->idSize;
    file->colorMap = 0;
    if (file->mapType)
    {
        unsigned short size = ((file->mapDepth + 7) >> 3) * file->mapLength;
        file->colorMap = static_cast<unsigned char*>(allocateMemory(size));
        memset(file->colorMap, 0, size);
        memcpy(file->colorMap, input->current, size);
        input->current += size;
    }
    file->pixelOffset = input->current - input->start;
    input->current = input->start + input->size - sizeof(TgaFooter);
    file->footer.extensionOffset = TakeDword(input);
    file->footer.directoryOffset = TakeDword(input);
    if (!memcmp(input->current, "TRUEVISION-XFILE.", 18))
        file->extended = true;
    else
        file->extended = false;

    if (file->extended == true)
    {
        if (file->footer.directoryOffset)
        {
            input->current = input->start + file->footer.directoryOffset;
            unsigned int count = TakeWord(input);
            for (unsigned short i = 0; i < count; ++i)
            {
                unsigned int tag = TakeWord(input);
                unsigned int offset = TakeDword(input);
                unsigned int size = TakeDword(input);
                unsigned char* resume = input->current;
                void* data;
                if (size)
                {
                    data = new unsigned char[size];
                    input->current = input->start + offset;
                    memcpy(data, input->current, size);
                    input->current = resume;
                }
                else
                    data = 0;
                TgaEntry* entry = new TgaEntry;
                entry->tag = tag;
                entry->data = data;
                entry->size = size;
                file->entries.list.entries.push_back(entry);
            }
        }
        if (file->footer.extensionOffset)
        {
            input->current = input->start + file->footer.extensionOffset;
            TgaExtension& ext = file->extension;
            ext.size = TakeWord(input);
            memcpy(ext.author, input->current, sizeof(ext.author));
            input->current += sizeof(ext.author);
            memcpy(ext.comments, input->current, sizeof(ext.comments));
            input->current += sizeof(ext.comments);
            memcpy(ext.dateTime, input->current, sizeof(ext.dateTime));
            input->current += sizeof(ext.dateTime);
            memcpy(ext.jobName, input->current, sizeof(ext.jobName));
            input->current += sizeof(ext.jobName);
            memcpy(ext.jobTime, input->current, sizeof(ext.jobTime));
            input->current += sizeof(ext.jobTime);
            memcpy(ext.software, input->current, sizeof(ext.software));
            input->current += sizeof(ext.software);
            memcpy(ext.version, input->current, sizeof(ext.version));
            input->current += sizeof(ext.version);
            ext.keyColor = TakeDword(input);
            memcpy(ext.pixelAspect, input->current, sizeof(ext.pixelAspect));
            input->current += sizeof(ext.pixelAspect);
            memcpy(ext.gamma, input->current, sizeof(ext.gamma));
            input->current += sizeof(ext.gamma);
            // Both DLLs skip this offset and keep the later table test.
            input->current += 4;
            ext.correctionOffset = 0;
            ext.stampOffset = TakeDword(input);
            ext.scanLineOffset = TakeDword(input);
            ext.attributeType = TakeByte(input);
            if (ext.correctionOffset)
            {
                input->current = input->start + ext.correctionOffset;
                file->colorCorrection = static_cast<unsigned short*>(allocateMemory(2048));
                memset(file->colorCorrection, 0, 2048);
                for (unsigned short j = 0; j < 1024; ++j)
                    file->colorCorrection[j] = TakeWord(input);
            }
        }
    }
    return 0;
}

static inline void ExpandBGR(const unsigned char* p, int& b, int& g, int& r)
{
    r = p[2];
    g = p[1];
    b = p[0];
}

static inline void Expand555(int index, int& b, int& g, int& r)
{
    r = (index >> 7) & 248;
    g = (index >> 2) & 248;
    b = (index & 31) << 3;
}

void __fastcall ConvertLine(unsigned char* input, unsigned int* output, TgaFile* file, int reverse)
{
    unsigned char* map = file->colorMap;
    int bytes = (file->depth + 7) >> 3;
    int depth;
    switch (file->imageType & 7)
    {
    case 1:
        depth = file->mapDepth;
        break;
    default:
        depth = file->depth;
        break;
    }
    int entrySize = (depth + 7) >> 3;
    unsigned char* out = reinterpret_cast<unsigned char*>(output + (file->width - 1) * reverse);
    int index, r, g, b, a;
    for (int i = 0; i < file->width; ++i)
    {
        unsigned char* p = input;
        a = 255;
        switch (file->imageType & 7)
        {
        case 1:
            switch (bytes)
            {
            case 1: index = input[0]; break;
            case 2: index = (input[0] << 8) + input[1]; break;
            }
            p = map + index * entrySize;
            // Decode the selected color as a true-color pixel.
        case 2:
            switch (depth)
            {
            case 32:
                a = p[3];
                ExpandBGR(p, b, g, r);
                break;
            case 24:
                ExpandBGR(p, b, g, r);
                break;
            case 15:
                index = (p[1] << 8) + p[0];
                Expand555(index, b, g, r);
                break;
            case 16:
                index = (p[1] << 8) + p[0];
                Expand555(index, b, g, r);
                break;
            default:
                r = 255;
                g = 0;
                b = 255;
                break;
            }
            break;
        case 3:
            b = g = r = a = input[0];
            break;
        }
        input += bytes;
        out[0] = r;
        out[1] = g;
        out[2] = b;
        out[3] = a;
        if (!reverse)
            out += 4;
        else
            out -= 4;
    }
}

// Both February DLLs leave the temporary buffer allocated on either
// error path. Only the successful path reaches ModuleFree.
int __fastcall ReadTgaImage(TgaFile* file, TgaInput* input)
{
    input->current = input->start + file->pixelOffset;
    unsigned char* buffer = static_cast<unsigned char*>(allocateMemory(file->width * 4));
    memset(buffer, 0, file->width * 4);
    unsigned int* output = file->image + (file->height - 1) * file->width;
    for (int y = 0; y < file->height; ++y)
    {
        switch (file->imageType)
        {
        case 9:
        case 10:
        case 11:
        {
            int n = DecodeLine(buffer, file->width, (file->depth + 7) >> 3, input);
            if (n != ((file->depth + 7) >> 3) * file->width)
            {
#ifdef _DEBUG
                g_pSysCom->SetFileAndLine(__FILE__, __LINE__)
                    ->UPrintF("ERROR: One line read %d bytes wrong\n", n - ((file->depth + 7) >> 3) * file->width);
#endif
                return -1;
            }
            ConvertLine(buffer, output, file, 0);
            break;
        }
        case 1:
        case 2:
        case 3:
            ConvertLine(input->current, output, file, 0);
            input->current += ((file->depth + 7) >> 3) * file->width;
            break;
        default:
#ifdef _DEBUG
            g_pSysCom->SetFileAndLine(__FILE__, __LINE__)
                ->UPrintF("ERROR: Illegal imagetype\n");
#endif
            return -1;
        }
        output -= file->width;
    }
    ModuleFree(buffer);
    return 0;
}

// The earlier Windows DLLs retain these four fastcall helpers in this
// order before the cropper. VC6 also inlines each search into WriteTga.
int __fastcall FindTop(const unsigned int* image, int width, int height)
{
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            if (image[y * width + x])
                return y;
    return -1;
}

int __fastcall FindBottom(const unsigned int* image, int width, int height)
{
    for (int y = height - 1; y >= 0; --y)
        for (int x = 0; x < width; ++x)
            if (image[y * width + x])
                return y;
    return -1;
}

int __fastcall FindLeft(const unsigned int* image, int width, int height)
{
    for (int x = 0; x < width; ++x)
        for (int y = 0; y < height; ++y)
            if (image[y * width + x])
                return x;
    return -1;
}

int __fastcall FindRight(const unsigned int* image, int width, int height)
{
    for (int x = width - 1; x >= 0; --x)
        for (int y = 0; y < height; ++y)
            if (image[y * width + x])
                return x;
    return -1;
}

// The screenshot path passes 3 as the last argument. The cropper ignores it
// and always submits four bytes per pixel to the image writer.
void __fastcall WriteTga(const char* filename, unsigned char* pixels, int width, int height, int mode)
{
    unsigned int* image = reinterpret_cast<unsigned int*>(pixels);
    int top = FindTop(image, width, height);
    int bottom = FindBottom(image, width, height);
    int left = FindLeft(image, width, height);
    int right = FindRight(image, width, height);
    if (top == -1 || bottom == -1 || left == -1 || right == -1)
    {
        left = 0;
        bottom = height - 1;
        top = 0;
        right = width - 1;
    }

    int w = right - left + 1;
    int h = bottom - top + 1;
    unsigned int* clipped = static_cast<unsigned int*>(allocateMemory(w * h * 4));
    for (int y = top; y <= bottom; ++y)
        for (int x = left; x <= right; ++x)
            clipped[(y - top) * w + (x - left)] = image[y * width + x];
    WriteTgaImage(filename, clipped, w, h, 4);
    ModuleFree(clipped);
}

static __forceinline void InitTgaHeader(TgaFile& file, int width, int height, int bytesPerPixel)
{
    file.idSize = 0;
    file.mapType = 0;
    file.imageType = 2;
    file.mapStart = 0;
    file.mapLength = 0;
    file.mapDepth = 0;
    file.x = 0;
    file.y = 0;
    file.width = width;
    file.height = height;
    file.depth = bytesPerPixel * 8;
    file.descriptor = 0;
}

// VC6 inlines the list constructor when all twelve append calls move
// into an inline function. Keep the sequence in the two writers.
#define WRITE_TGA_HEADER(filename, file) \
    do { \
        AppendByte(file.idSize, filename); \
        AppendByte(file.mapType, filename); \
        AppendByte(file.imageType, filename); \
        AppendWord(file.mapStart, filename); \
        AppendWord(file.mapLength, filename); \
        AppendByte(file.mapDepth, filename); \
        AppendWord(file.x, filename); \
        AppendWord(file.y, filename); \
        AppendWord(file.width, filename); \
        AppendWord(file.height, filename); \
        AppendByte(file.depth, filename); \
        AppendByte(file.descriptor, filename); \
    } while (0)

static __forceinline void WriteTgaRows(const char* filename, unsigned int* pixels, int width, int height,
                                       int bytesPerPixel, int size)
{
    unsigned char* buffer = static_cast<unsigned char*>(allocateMemory(size));
    memset(buffer, 0, size);
    unsigned char* out = buffer;
    unsigned int* source = pixels + (height - 1) * width;
    for (int row = 0; row < height; ++row)
    {
        for (int column = 0; column < width; ++column)
        {
            memcpy(out, source, bytesPerPixel);
            out += bytesPerPixel;
            ++source;
        }
        source -= width * 2;
    }
    g_pSysFile->Append(filename, buffer, size);
    ModuleFree(buffer);
}

void __fastcall WriteTgaImage(const char* filename, unsigned int* pixels, int width, int height, int bytesPerPixel)
{
    TgaFile file;
    g_pSysFile->StartTemp(filename);
    InitTgaHeader(file, width, height, bytesPerPixel);
    WRITE_TGA_HEADER(filename, file);

    int size = width * height * bytesPerPixel;
    WriteTgaRows(filename, pixels, width, height, bytesPerPixel, size);
}

// Both February DLLs retain this overload immediately after the basic
// writer's cleanup methods. The retail vector specialization is inferred.
void __fastcall WriteTgaImage(const char* filename, unsigned int* pixels, int width, int height,
                              int bytesPerPixel, TgaExtension* extension, zstd::vector<TgaEntry*>* entries)
{
    TgaFile file;
    extension->size = sizeof(TgaExtension);
    g_pSysFile->StartTemp(filename);
    InitTgaHeader(file, width, height, bytesPerPixel);
    WRITE_TGA_HEADER(filename, file);

    int size = width * height * bytesPerPixel;
    WriteTgaRows(filename, pixels, width, height, bytesPerPixel, size);

    unsigned int directoryOffset = 0;
    unsigned int extensionOffset;
    if (entries)
    {
        unsigned short count = entries->size();
        g_pSysFile->Append(filename, &count, 2);
        directoryOffset = size + 18;
        unsigned int start = directoryOffset + 2 + count * 10;
        unsigned int length = 0;
        unsigned short i;
        for (i = 0; i < count; ++i)
        {
            TgaEntry* e = (*entries)[i];
            unsigned short tag = e->tag;
            g_pSysFile->Append(filename, &tag, 2);
            unsigned int offset = start + length;
            g_pSysFile->Append(filename, &offset, 4);
            unsigned int bytes = e->size;
            g_pSysFile->Append(filename, &bytes, 4);
            length += bytes;
        }
        for (i = 0; i < count; ++i)
        {
            TgaEntry* e = (*entries)[i];
            g_pSysFile->Append(filename, e->data, e->size);
        }
        extensionOffset = start + length;
    }
    else
        extensionOffset = size + 18;
    g_pSysFile->Append(filename, extension, sizeof(TgaExtension));
    TgaFooter* footer = static_cast<TgaFooter*>(allocateMemory(sizeof(TgaFooter)));
    if (entries)
        footer->directoryOffset = directoryOffset;
    else
        footer->directoryOffset = 0;
    footer->extensionOffset = extensionOffset;
    strcpy(footer->signature, "TRUEVISION-XFILE.");
    g_pSysFile->Append(filename, footer, sizeof(TgaFooter));
    ModuleFree(footer);
}

#undef WRITE_TGA_HEADER

void __fastcall FreeTga(TgaFile* file)
{
    ModuleFree(file->image);
    ModuleFree(file->colorMap);
    file->~TgaFile();
    ModuleFree(file);
}
