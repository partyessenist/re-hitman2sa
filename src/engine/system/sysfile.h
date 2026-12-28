#ifndef REH2_Z_SYS_FILE_H
#define REH2_Z_SYS_FILE_H

#include "engine/target.h"

class MYSTR;
class LINKREFTAB;
class STRREFTAB;
class REFTAB;
class IOFilesystem_t;
struct HINSTANCE__;
class CHUNK;
class CHUNKFILE;

// SLUS names the same eight calendar words SSystemTime. Keep the
// native Windows type so the caller can pass it directly to the SDK.
typedef struct _SYSTEMTIME SSystemTime;

class ZSysFile
{
public:
    ZSysFile();
    virtual void Restart() = 0;
    virtual void PrintStatus() = 0;
    virtual void* Open(const char* path) = 0;
    virtual void* OpenForAppend(const char* path) = 0;
    virtual void* OpenForRandomAccess(const char* path) = 0;
    virtual void* Create(const char* path) = 0;
    virtual bool StartTemp(const char* path) = 0;
    virtual int Close(void* handle) = 0;
    virtual bool GetFileTime(const char* path, struct _FILETIME* fileTime, bool flags) = 0;
    virtual __int64 GetFileTime64(const char* path, bool flags) = 0;
    virtual __int64 GetCurrentFileTime() = 0;
    virtual bool FileTimeToSysTime(struct _FILETIME fileTime, SSystemTime* systemTime) = 0;
    virtual int GetSize(const char* path, bool flags) = 0;
    virtual bool Exists(const char* path, bool flags) = 0;
    virtual bool WriteTo(void* handle, void* buffer, int size) = 0;
    virtual int ReadFrom(void* handle, void* buffer, int size) = 0;
    virtual int ReadFrom(void* handle, void* buffer, int size, int offset) = 0;
    virtual int CD(const char* path) = 0;
    virtual void MakeDir(const char* path) = 0;
    virtual int Rename(const char* source, const char* destination) = 0;
    virtual int Copy(const char* source, const char* destination) = 0;
    virtual bool Delete(const char* path) = 0;
    virtual int Load(const char* path, void* buffer, int size, int offset, bool flags) = 0;
    virtual void Save(const char* path, void* buffer, int size, int chunk) = 0;
    virtual void Append(const char* path, void* buffer, int size) = 0;
    virtual IOFilesystem_t* GetZipFile(const char* path);
    virtual void PrintBigFiles();
    virtual void SetLoadFilter(const char* extensions);
    virtual void RemoveLoadFilter(const char* extension);
    virtual void CreateListOfBigFileSizes(REFTAB* sizes);
    virtual void InvalidateZipFile(const char* path);
    virtual void LoadWholeSceneZip(const char* path);
    virtual bool UseBig(const char* path, bool flags);
    virtual bool UseBig(CHUNKFILE* files, const char* name);
    virtual bool RemoveBig(const char* path);
    virtual void SyncOpenBig(const char* path);
    virtual void SyncCloseBig(const char* path);
    virtual bool BigLoaded(const char* path);
    virtual void RemoveAllBigs();
    virtual IOFilesystem_t* CreateZipFile(const char* path);
    virtual void CloseZipFile(IOFilesystem_t* stream);
    virtual void AddToZipFile(IOFilesystem_t* stream, const char* name, const void* data, unsigned int size);
    virtual bool CheckOtherZipExt(const char* path, const char* extensions);
    virtual void AddExclusiveAllFiles(CHUNK* files, const char* extensions);
    virtual bool ExistsInZip(const char* path);
    virtual HINSTANCE__* LoadLib(const char* path) = 0;
    virtual bool FreeLib(HINSTANCE__* module) = 0;
    virtual void GetDllExports(const char* path, CHUNK* first, CHUNK* second) = 0;
    virtual ~ZSysFile();
    virtual MYSTR ConvertFilename(const char* path);
    virtual bool PrepareSaveGame(const char*, const char*, char*, int, bool);
    virtual int McSaveData(void*, unsigned int, unsigned int, int);
    virtual bool McLoadData(void*, unsigned int, unsigned int, int);
    virtual int McGetDataSize(unsigned int, int);
    virtual int MaxNumPorts() const = 0;
    virtual void EnumSaveGames(unsigned int, unsigned int, STRREFTAB* names) = 0;
    virtual int CreateSaveGame(unsigned int, unsigned int, const char* name, const void* data, unsigned int size) = 0;
    virtual int LoadSaveGame(unsigned int, unsigned int, const char* name, void*, unsigned int) = 0;
    virtual int SaveGameSize(unsigned int, unsigned int, const char* name, unsigned int* size) = 0;
    virtual int DeleteSaveGame(unsigned int, unsigned int, const char* name) = 0;
    virtual int GetStatus(int, int, int*) = 0;
    virtual int GetNumSlots(int) const = 0;
    virtual bool Format(int, int) = 0;
    // VC6 puts this overload before MakeDir(path) at +48, leaving
    // McFileExists at +100. The two Windows stubs fold together.
    virtual bool MakeDir(int, int, const char*) = 0;
    virtual bool McFileExists(unsigned int, unsigned int, const char*) const = 0;
    virtual int MaxNumSlots() const = 0;
    virtual int IsValid(unsigned int port, unsigned int slot) = 0;
    // PS2 unsigned long is 64 bits. Windows pops eight bytes here.
    virtual int GetDisplayBlocks(unsigned __int64);
    virtual void* AddBig(const char* path, bool flags);
    virtual MYSTR ConvertFileNameFromZipToHD(const char* path) = 0;
    virtual const char* RemoveSysPath(const char* path);

protected:
    friend class ZEngineDataBase;
    LINKREFTAB* m_archives;
    STRREFTAB* m_loadFilter;
};

// The PE export identifies the base. The Windows subclass name is provisional.
class ZSysFileWin : public ZSysFile
{
public:
    ZSysFileWin();
    virtual ~ZSysFileWin();
    virtual void Restart();
    virtual void PrintStatus();
    virtual void* Open(const char* path);
    virtual void* OpenForAppend(const char* path);
    virtual void* OpenForRandomAccess(const char* path);
    virtual void* Create(const char* path);
    virtual bool StartTemp(const char* path);
    virtual int Close(void* handle);
    virtual bool GetFileTime(const char* path, struct _FILETIME* fileTime, bool flags);
    virtual __int64 GetFileTime64(const char* path, bool flags);
    virtual __int64 GetCurrentFileTime();
    virtual bool FileTimeToSysTime(struct _FILETIME fileTime, SSystemTime* systemTime);
    virtual int GetSize(const char* path, bool flags);
    virtual bool Exists(const char* path, bool flags);
    virtual bool WriteTo(void* handle, void* buffer, int size);
    virtual int ReadFrom(void* handle, void* buffer, int size);
    virtual int ReadFrom(void* handle, void* buffer, int size, int offset);
    virtual int CD(const char* path);
    virtual void MakeDir(const char* path);
    virtual int Rename(const char* source, const char* destination);
    virtual int Copy(const char* source, const char* destination);
    virtual bool Delete(const char* path);
    virtual int Load(const char* path, void* buffer, int size, int offset, bool flags);
    virtual void Save(const char* path, void* buffer, int size, int chunk);
    virtual void Append(const char* path, void* buffer, int size);
    virtual HINSTANCE__* LoadLib(const char* path);
    virtual bool FreeLib(HINSTANCE__* module);
    virtual void GetDllExports(const char* path, CHUNK* first, CHUNK* second);
    virtual int MaxNumPorts() const { return 1; }
    virtual void EnumSaveGames(unsigned int, unsigned int, STRREFTAB* names);
    virtual int CreateSaveGame(unsigned int, unsigned int, const char* name, const void* data, unsigned int size);
    virtual int LoadSaveGame(unsigned int, unsigned int, const char* name, void*, unsigned int);
    virtual int SaveGameSize(unsigned int, unsigned int, const char* name, unsigned int* size);
    virtual int DeleteSaveGame(unsigned int, unsigned int, const char* name);
    virtual int GetStatus(int, int, int*);
    virtual int GetNumSlots(int) const;
    virtual bool Format(int, int);
    virtual bool MakeDir(int, int, const char*);
    virtual bool McFileExists(unsigned int, unsigned int, const char*) const;
    virtual int MaxNumSlots() const { return 1; }
    virtual int IsValid(unsigned int port, unsigned int slot);
    virtual MYSTR ConvertFileNameFromZipToHD(const char* path);

    virtual unsigned int GetFilePos(void* file, int table, unsigned long address);
    virtual void LoadDllExports(const char* path, CHUNK* first, CHUNK* second);
    // Provisional Windows-only slot +124 at the end of the derived table.
    virtual unsigned __int64 GetFreeDiskSpace(const char* directory);

private:
    LINKREFTAB* m_libraries;
};

extern REH2_GAME_IMPORT ZSysFile* g_pSysFile;

#endif
