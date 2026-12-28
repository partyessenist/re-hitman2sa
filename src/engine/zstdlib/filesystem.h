#ifndef REH2_FILESYSTEM_H
#define REH2_FILESYSTEM_H

#include "iofilesystem.h"

struct ImpNativeFd_t {};
typedef ImpNativeFd_t* NativeFd_t;

class IOFSPhysicalAccess_t
{
public:
    virtual NativeFd_t nativeOpen(const char* file, const char* mode);
    virtual int nativeClose(NativeFd_t fd);
    virtual int nativeFdValid(NativeFd_t fd);
    virtual int nativeTell(NativeFd_t fd);
    virtual int nativeSeek(NativeFd_t fd, int offset, int whence);
    virtual int nativeRead(void* buffer, unsigned int size, NativeFd_t fd);
    virtual int nativeWrite(void* buffer, unsigned int size, NativeFd_t fd);
    virtual int nativeEof(NativeFd_t fd);
};

extern IOFSPhysicalAccess_t DefaultIOFSPhysicalAccess;

class IOFSMemoryAccess_t : public IOFSPhysicalAccess_t
{
private:
    virtual NativeFd_t nativeOpen(const char* file, const char* mode);
    virtual int nativeClose(NativeFd_t fd);
    virtual int nativeFdValid(NativeFd_t fd);
    virtual int nativeTell(NativeFd_t fd);
    virtual int nativeSeek(NativeFd_t fd, int offset, int whence);
    virtual int nativeRead(void* buffer, unsigned int size, NativeFd_t fd);
    virtual int nativeWrite(void* buffer, unsigned int size, NativeFd_t fd);
    virtual int nativeEof(NativeFd_t fd);

    struct MemoryFd_t : ImpNativeFd_t
    {
        MemoryFd_t() : buffer(0), curOffset(0), maxOffset(0) {}
        void init(int size);
        void cleanup();
        char* getBuffer() { return buffer; }
        int getBufferLength() { return maxOffset; }
        int tellFd() { return curOffset; }
        int seekFd(int offset, int whence);
        int readFd(void* destbuffer, unsigned int size);
        int eofFd() { return curOffset >= maxOffset; }

    private:
        char* buffer;
        int curOffset;
        int maxOffset;
    };
    MemoryFd_t memFd;
};

class CHUNKFILE;

#pragma pack(push, 1)
class ZBigFile : public IOFilesystem_t
{
public:
    ZBigFile(CHUNKFILE* pFiles, const char* pName);
    virtual ~ZBigFile();
    virtual void PrintStatus();
    virtual bool Add(const char* filename, char* pszNameInFile);
    virtual void Add(const char* name, _FILETIME* filetime, void* data, unsigned int datalen);
    virtual void Save(const char* filename);
    virtual long GetSize(const char* filename);
    virtual bool Exists(const char* filename);
    virtual bool GetFileTime(const char* Name, _FILETIME* pFileTime);
    virtual long Load(const char* filename, void* ptr, long size, long offset);
    virtual void GetDirectory(STRREFTAB* prtFiles);
    virtual void SyncClose();
    virtual void SyncOpen();
    virtual void invalidateRedundantFiles(FsZip_t& pZipfs);

protected:
    CHUNKFILE* Find(const char* pFileName);

    virtual bool initFS(const char* fsname, IOFSAccess_t access) { return false; }
    virtual void unloadFS() {}
    virtual IOFSHandle_t* open(const char* filename, IOFSAccess_t access) { return 0; }
    virtual int read(IOFSHandle_t*, void* buffer, unsigned int len) { return 0; }
    virtual int write(IOFSHandle_t*, void* buffer, unsigned int len) { return 0; }
    virtual void close(IOFSHandle_t*) {}
    virtual bool eof(IOFSHandle_t*) { return false; }
    virtual bool Compare(const char* filename1, const char* filename2) { return false; }
    virtual bool InvalidateFile(const char* filename) { return false; }

    CHUNKFILE* m_pFiles;
};
#pragma pack(pop)

#endif
