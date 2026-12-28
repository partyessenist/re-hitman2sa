#ifndef REH2_IOZIP_H
#define REH2_IOZIP_H

#include "filesystem.h"
#include "fastlookup.h"
#include "reftab.h"
#include "zlib_abi.h"
#include <string.h>

#pragma pack(push, 1)
class ZPackedDataChunk
{
public:
    ZPackedDataChunk();
    ~ZPackedDataChunk();
    void cleanup();
    void setCompressionLevel(int lvl);
    int getCompressionLevel() { return m_iCompressionLevel; }
    int unpackedLength() { return m_iRawDataLength; }
    void setunpackedLength(int length) { m_iRawDataLength = length; }
    int packedDataLength() { return m_iPackedDataLength; }
    void setpackedDataLength(int length) { m_iPackedDataLength = length; }

    bool zip(void* pInBuffer, int inLength, void* pOutBuffer, unsigned int outLength);
    bool unzip(void* pOutBuffer, int outLength);
    const char* getPackedData() { return m_pPackedData; }
    void setPackedData(char* data)
    {
        m_bCustomBuffer = true;
        m_pPackedData = data;
        m_iRawDataLength = *reinterpret_cast<int*>(m_pPackedData);
        m_iPackedDataLength = *reinterpret_cast<int*>(m_pPackedData + 4);
        m_eCompressionType = m_pPackedData[8] ? STORED : ZIPPED;
    }

private:
    bool m_bCustomBuffer;
    char* m_pPackedData;
    int m_iPackedDataLength;
    int m_iRawDataLength;
    int m_iCompressionLevel;
    enum { ZIPPED, STORED } m_eCompressionType;
};
#pragma pack(pop)

// PS2 iozip.cpp, descriptor 1773. The Windows cache packs the file
// position immediately after the 26-byte local file header.
#pragma pack(push, 1)
struct IOZip_Body_t
{
    unsigned short versionExtract;
    unsigned short generalPurpose;
    unsigned short compressionMethod;
    unsigned short lastModFileTime;
    unsigned short lastModFileDate;
    unsigned int crc32;
    unsigned int compressedSize;
    unsigned int uncompressedSize;
    unsigned short filenameLength;
    unsigned short extraFieldLength;

    bool olderThan(IOZip_Body_t& zb);
};

struct IOZip_LocalFileHeader_t
{
    IOZip_Body_t zipBody;
};

class FileCache_t
{
public:
    virtual ~FileCache_t() {}
    virtual void add(const char* filename, IOZip_LocalFileHeader_t& lfh, long filepos) = 0;
    virtual bool lookup(const char* filename, IOZip_LocalFileHeader_t& fileHeader, long& filePos) = 0;
    virtual void invalidate(const char* filename) = 0;
    virtual void flush() = 0;

protected:
    struct CacheInfo_t
    {
        IOZip_LocalFileHeader_t fileHeader;
        long filePos;
    };
};

class CFastLookupFileCache_t : public FileCache_t
{
public:
    CFastLookupFileCache_t() : filemap(32) {}
    virtual ~CFastLookupFileCache_t() { flush(); }
    virtual void add(const char* filename, IOZip_LocalFileHeader_t& lfh, long filepos);
    virtual bool lookup(const char* filename, IOZip_LocalFileHeader_t& fileHeader, long& filePos);
    virtual void invalidate(const char* filename);
    virtual void flush();

private:
    CFastLookup2 filemap;
    REFTAB32 m_rtActiveCacheInfo;
};
#pragma pack(pop)

// PS2 iozip.cpp, descriptor 1773, types 703 and 713.
template<class T> class DynamicArray_t
{
public:
    DynamicArray_t() : max(0), cur(0), array(0) {}
    ~DynamicArray_t() { cleanup(); }

    void init(unsigned int initmax)
    {
        cleanup();
        array = new T[initmax];
        cur = 0;
        max = initmax;
    }

    __forceinline void cleanup()
    {
        if (array)
        {
            delete[] array;
            array = 0;
            cur = 0;
            max = 0;
        }
    }

    void expandArray()
    {
        unsigned int newmax = max * 2;
        T* newarray = new T[newmax];
        memcpy(newarray, array, sizeof(T) * max);
        max = newmax;
        delete[] array;
        array = newarray;
    }

    T* getNextElm()
    {
        if (cur >= max)
            expandArray();
        ++cur;
        return &array[cur - 1];
    }

    void insert(T& value)
    {
        *getNextElm() = value;
    }

    unsigned int max;
    unsigned int cur;
    T* array;
};

enum CompressLevel_t
{
    COMPRESSLEVEL_NONE, COMPRESSLEVEL_MAXSPEED, COMPRESSLEVEL_2, COMPRESSLEVEL_3,
    COMPRESSLEVEL_4, COMPRESSLEVEL_5, COMPRESSLEVEL_6, COMPRESSLEVEL_7,
    COMPRESSLEVEL_8, COMPRESSLEVEL_MINSIZE, COMPRESSLEVEL_DEFAULT = -1
};

#pragma pack(push, 1)
struct IOZip_CentralDirStructure_t
{
    unsigned short versionMadeBy;
    IOZip_Body_t zipBody;
    unsigned short fileCommentLength;
    unsigned short diskNumberStart;
    unsigned short internalFileAttrib;
    unsigned int externalFileAttrib;
    unsigned int localHeaderOffset;
};

struct IOZip_EndOfCentralDir_t
{
    unsigned short diskNumber;
    unsigned short diskNumberWithStartOfCDir;
    unsigned short numEntriesInCDir;
    unsigned short numEntriesInCDirThisDisk;
    unsigned int cdirSize;
    unsigned int cdirOffsetOnStartDisk;
    unsigned short commentLength;

    void reset();
};

struct IOFSHandleZip_t : IOFSHandle_t
{
    IOFSHandleZip_t();
    ~IOFSHandleZip_t();

    IOZip_LocalFileHeader_t file;
    unsigned int curOffset;
    unsigned int startOffset;
    z_stream* pZS;
    unsigned int bytes_left;
    char inbuf[1024];
    int errorStatus;
};

class FsZip_t : public IOFilesystem_t
{
private:
    NativeFd_t fp;
    IOFSPhysicalAccess_t* ioAccess;
    long eocdOffset;
    CompressLevel_t curCompressLevel;
    bool invisible;
    IOZip_EndOfCentralDir_t eocd;
    IOZip_EndOfCentralDir_t invisibleEocd;
    DynamicArray_t<IOZip_CentralDirStructure_t> cdirArray;
    DynamicArray_t<IOZip_CentralDirStructure_t> invisibleCdirArray;
    DynamicArray_t<long> invalidOffsets;
    FileCache_t* fileCache;

    long findEOCDOffset();
    char* extractData(IOZip_LocalFileHeader_t& file, char* outbuf, long offset, long outsize);
    char* extractData(IOZip_LocalFileHeader_t& file);
    bool findFile(const char* infilename, IOZip_LocalFileHeader_t& file, long* lhoffset = 0);
    bool isInvalidated(long invcdiroffset);
    // Provisional names for the common inline directory operations.
    void seekDirectory();
    void skipExtraFields(FsZip_t& zipfs, IOZip_CentralDirStructure_t& cdir, char* thrash);
    void getFileNameFromCDirPtr(IOZip_CentralDirStructure_t* cdirptr, char* buffer);
    void initDirectories(IOFSAccess_t access, const char* fsname);
    void createFileCache();
    void initializeFileCache();
    void writeDirectory(DynamicArray_t<IOZip_CentralDirStructure_t>& entries,
                        IOZip_EndOfCentralDir_t& end, unsigned int& magic, char* buffer);
    void getCurrentDosDateTime(unsigned short* curdate, unsigned short* curtime);

public:
    void writeLocalFile(const char* infilename, _FILETIME* filetime, void* data, unsigned int datalen);
    void writeData(IOZip_CentralDirStructure_t* cdir, void* data);
    void writeCDirs();
    void writeEOCD();

    FsZip_t();
    FsZip_t(char* filename);
    virtual ~FsZip_t();
    virtual bool initFS(const char* fsname, IOFSAccess_t access);
    virtual void unloadFS();
    virtual IOFSHandle_t* open(const char* filename, IOFSAccess_t access);
    virtual int read(IOFSHandle_t* fh, void* buffer, unsigned int len);
    virtual int write(IOFSHandle_t* fh, void* buffer, unsigned int len);
    virtual void close(IOFSHandle_t* fh);
    virtual bool eof(IOFSHandle_t* fh);
    virtual bool Compare(const char* filename1, const char* filename2);
    virtual bool InvalidateFile(const char* filename);
    void extractFile(const char* filename);
    virtual void PrintStatus();
    virtual bool Add(const char* Name, char* pszNameInFile);
    virtual void Save(const char* Name);
    virtual bool GetFileTime(const char* filename, _FILETIME* pFileTime);
    virtual long GetSize(const char* filename);
    virtual bool Exists(const char* filename);
    virtual long Load(const char* filename, void* ptr, long size, long offset);
    virtual void Add(const char* name, _FILETIME* filetime, void* data, unsigned int datalen)
    {
        writeLocalFile(name, filetime, data, datalen);
    }
    virtual void GetDirectory(STRREFTAB* prtFiles);
    virtual void setCompressionLevel(CompressLevel_t complevel);
    virtual void SyncClose();
    virtual void SyncOpen();
    virtual void usePrimaryArchive() { invisible = false; }
    virtual void useSecondaryArchive() { invisible = true; }
    virtual void invalidateRedundantFiles(FsZip_t& zipfs);
    virtual bool AddZipFSArchive(const char* archiveName);
};
#pragma pack(pop)

#endif
