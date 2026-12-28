#ifndef REH2_IOFILESYSTEM_H
#define REH2_IOFILESYSTEM_H

class STRREFTAB;
class FsZip_t;
struct _FILETIME;

enum IOFSAccess_t
{
    IOFS_NOACCESS, IOFS_CREATE, IOFS_READONLY, IOFS_READ, IOFS_WRITE, IOFS_PRECACHE
};

struct IOFSHandle_t
{
    IOFSAccess_t fileAccess;
};

// PS2 iozip.cpp, descriptor 1773, types 902 and 868. Windows packs
// the status flag into one byte and reverses the two Add slots.
#pragma pack(push, 1)
class IOLegacyFilesystem_t
{
public:
    virtual void PrintStatus() = 0;
    virtual bool Add(const char* name, char* path) = 0;
    virtual void Add(const char* name, _FILETIME* time, void* data, unsigned int size) = 0;
    virtual void Save(const char* path) = 0;
    virtual long GetSize(const char* path) = 0;
    virtual bool Exists(const char* path) = 0;
    virtual bool GetFileTime(const char* path, _FILETIME* time) = 0;
    virtual long Load(const char* path, void* buffer, long size, long offset) = 0;
    virtual void GetDirectory(STRREFTAB* files) = 0;
    virtual void SyncClose() = 0;
    virtual void SyncOpen() = 0;
    virtual void invalidateRedundantFiles(FsZip_t& other) = 0;
    virtual ~IOLegacyFilesystem_t() {}

protected:
    int errorStatus;

public:
    bool statusOK;
};

class IOFilesystem_t : public IOLegacyFilesystem_t
{
public:
    virtual ~IOFilesystem_t() {}
    virtual bool initFS(const char* name, IOFSAccess_t access) = 0;
    virtual void unloadFS() = 0;
    virtual IOFSHandle_t* open(const char* name, IOFSAccess_t access) = 0;
    virtual int read(IOFSHandle_t* file, void* data, unsigned int size) = 0;
    virtual int write(IOFSHandle_t* file, void* data, unsigned int size) = 0;
    virtual void close(IOFSHandle_t* file) = 0;
    virtual bool eof(IOFSHandle_t* file) = 0;
    virtual bool Compare(const char* first, const char* second) = 0;
    virtual bool InvalidateFile(const char* path) = 0;

protected:
    IOFSAccess_t fsAccess;

public:
    char* fsName;
};
#pragma pack(pop)

#endif
