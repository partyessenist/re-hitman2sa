#include "filesystem.h"
#include "chunk.h"
#include "engine/system/module_new.h"
#include "engine/system/module_debug.h"
#include <stdio.h>
#include <string.h>

// FDR 1774 uses an integer descriptor. Windows stores a CRT stream here.
struct StdNativeFd_t : ImpNativeFd_t
{
    FILE* fd;
};

NativeFd_t IOFSPhysicalAccess_t::nativeOpen(const char* file, const char* mode)
{
    StdNativeFd_t* pNewFd = new StdNativeFd_t;
    pNewFd->fd = fopen(file, mode);
    if (pNewFd->fd)
        return pNewFd;
    delete pNewFd;
    return 0;
}

int IOFSPhysicalAccess_t::nativeClose(NativeFd_t fd)
{
    int result = fclose(static_cast<StdNativeFd_t*>(fd)->fd);
    delete static_cast<StdNativeFd_t*>(fd);
    return result;
}

int IOFSPhysicalAccess_t::nativeFdValid(NativeFd_t fd)
{
    return reinterpret_cast<int>(static_cast<StdNativeFd_t*>(fd)->fd);
}

int IOFSPhysicalAccess_t::nativeTell(NativeFd_t fd)
{
    return ftell(static_cast<StdNativeFd_t*>(fd)->fd);
}

int IOFSPhysicalAccess_t::nativeSeek(NativeFd_t fd, int offset, int whence)
{
    return fseek(static_cast<StdNativeFd_t*>(fd)->fd, offset, whence);
}

int IOFSPhysicalAccess_t::nativeRead(void* buffer, unsigned int size, NativeFd_t fd)
{
    return fread(buffer, 1, size, static_cast<StdNativeFd_t*>(fd)->fd);
}

int IOFSPhysicalAccess_t::nativeWrite(void* buffer, unsigned int size, NativeFd_t fd)
{
    return fwrite(buffer, 1, size, static_cast<StdNativeFd_t*>(fd)->fd);
}

int IOFSPhysicalAccess_t::nativeEof(NativeFd_t fd)
{
    return feof(static_cast<StdNativeFd_t*>(fd)->fd);
}

inline void IOFSMemoryAccess_t::MemoryFd_t::init(int size)
{
    g_pSysMem->SetAllocDirection(-1);
    buffer = new char[size];
    g_pSysMem->SetAllocDirection(0);
    curOffset = 0;
    maxOffset = size;
}

inline void IOFSMemoryAccess_t::MemoryFd_t::cleanup()
{
    if (buffer)
    {
        delete[] buffer;
        curOffset = 0;
        maxOffset = 0;
    }
}

inline int IOFSMemoryAccess_t::MemoryFd_t::seekFd(int offset, int whence)
{
    switch (whence)
    {
    case SEEK_SET: curOffset = offset; break;
    case SEEK_CUR: curOffset += offset; break;
    case SEEK_END: curOffset = maxOffset + offset; break;
    }
    if (curOffset > maxOffset)
        curOffset = maxOffset;
    if (curOffset < 0)
        curOffset = 0;
    return curOffset;
}

inline int IOFSMemoryAccess_t::MemoryFd_t::readFd(void* destbuffer, unsigned int size)
{
    unsigned int numBytes = maxOffset - curOffset;
    if (size < numBytes)
        numBytes = size;
    if (numBytes)
    {
        memcpy(destbuffer, buffer + curOffset, numBytes);
        curOffset += numBytes;
    }
    return numBytes;
}

NativeFd_t IOFSMemoryAccess_t::nativeOpen(const char* file, const char* mode)
{
    NativeFd_t fd = IOFSPhysicalAccess_t::nativeOpen(file, mode);
    // Windows tests the stream stored in the descriptor without a null guard.
    if (IOFSPhysicalAccess_t::nativeFdValid(fd))
    {
        IOFSPhysicalAccess_t::nativeSeek(fd, 0, SEEK_END);
        int lSize = IOFSPhysicalAccess_t::nativeTell(fd);
        IOFSPhysicalAccess_t::nativeSeek(fd, 0, SEEK_SET);
        memFd.init(lSize);
        int count = IOFSPhysicalAccess_t::nativeRead(memFd.getBuffer(), memFd.getBufferLength(), fd);
        if (count != memFd.getBufferLength())
            ModuleDebugBreak();
        IOFSPhysicalAccess_t::nativeClose(fd);
    }
    else
        ModuleDebugBreak();
    return &memFd;
}

int IOFSMemoryAccess_t::nativeClose(NativeFd_t fd)
{
    if (fd == &memFd)
    {
        memFd.cleanup();
        return 0;
    }
    ModuleDebugBreak();
    return -1;
}

int IOFSMemoryAccess_t::nativeFdValid(NativeFd_t fd)
{
    return fd == &memFd;
}

// As on PS2, Tell, Seek and Read leave the result unspecified after an
// invalid descriptor break. VC6 reports C4715 for these three paths.
int IOFSMemoryAccess_t::nativeTell(NativeFd_t fd)
{
    if (fd == &memFd)
        return memFd.tellFd();
    ModuleDebugBreak();
}

int IOFSMemoryAccess_t::nativeSeek(NativeFd_t fd, int offset, int whence)
{
    if (fd == &memFd)
        return memFd.seekFd(offset, whence);
    ModuleDebugBreak();
}

int IOFSMemoryAccess_t::nativeRead(void* buffer, unsigned int size, NativeFd_t fd)
{
    if (fd == &memFd)
        return memFd.readFd(buffer, size);
    ModuleDebugBreak();
}

int IOFSMemoryAccess_t::nativeWrite(void* buffer, unsigned int size, NativeFd_t fd)
{
    return 0;
}

int IOFSMemoryAccess_t::nativeEof(NativeFd_t)
{
    return memFd.eofFd();
}

ZBigFile::ZBigFile(CHUNKFILE* pFiles, const char* pName)
    : m_pFiles(pFiles)
{
    fsName = new char[strlen(pName) + 1];
    strcpy(fsName, pName);
}

ZBigFile::~ZBigFile()
{
    delete m_pFiles;
    delete[] fsName;
}

void ZBigFile::PrintStatus()
{
    int lCount = m_pFiles->ChildCount();
    if (lCount)
    {
        CHUNKFILE* pChunkFile = m_pFiles->FirstChild();
        while (lCount--)
        {
            // PS2 still evaluates Data here. The condition is inferred
            // from VC6 loop retention. No status output survives.
            if (pChunkFile->Data())
            {
            }
            pChunkFile = pChunkFile->Next();
        }
    }
}

void ZBigFile::Add(const char* name, _FILETIME* filetime, void* data, unsigned int datalen)
{
    ModuleDebugBreak();
}

void ZBigFile::Save(const char*)
{
    ModuleDebugBreak();
}

long ZBigFile::GetSize(const char* filename)
{
    CHUNKFILE* pChunkFile = Find(filename);
    if (pChunkFile)
        return pChunkFile->FirstChild()->GetName();
    return -1;
}

bool ZBigFile::Exists(const char* filename)
{
    CHUNKFILE* pChunkFile = Find(filename);
    if (pChunkFile)
        return true;
    return false;
}

// Windows folds these two methods immediately before Load.
// SLUS puts bool Add before the four-argument overload.
bool ZBigFile::Add(const char* filename, char* pszNameInFile)
{
    ModuleDebugBreak();
    return false;
}

bool ZBigFile::GetFileTime(const char* Name, _FILETIME* pFileTime)
{
    ModuleDebugBreak();
    return false;
}

long ZBigFile::Load(const char* filename, void* ptr, long size, long offset)
{
    CHUNKFILE* pChunkFile = Find(filename);
    if (!pChunkFile)
        return -1;
    pChunkFile = pChunkFile->FirstChild();
    memcpy(ptr, static_cast<char*>(pChunkFile->Data()) + offset, size);
    return size;
}

void ZBigFile::GetDirectory(STRREFTAB* prtFiles)
{
    ModuleDebugBreak();
}

void ZBigFile::SyncClose()
{
    ModuleDebugBreak();
}

void ZBigFile::SyncOpen()
{
    ModuleDebugBreak();
}

void ZBigFile::invalidateRedundantFiles(FsZip_t& pZipfs)
{
    ModuleDebugBreak();
}

CHUNKFILE* ZBigFile::Find(const char* pFileName)
{
    char NormalizedFileName[512];
    unsigned int lFileNameLength = strlen(pFileName);
    for (unsigned int a = 0; a != lFileNameLength + 1; ++a)
    {
        if (pFileName[a] == '/')
            NormalizedFileName[a] = '\\';
        else
            NormalizedFileName[a] = pFileName[a];
    }

    int lCount = m_pFiles->ChildCount();
    if (lCount)
    {
        CHUNKFILE* pChunkFile = m_pFiles->FirstChild();
        do
        {
            if (!stricmp(NormalizedFileName, static_cast<char*>(pChunkFile->Data())))
                return pChunkFile;
            pChunkFile = pChunkFile->Next();
        } while (--lCount);
    }
    return 0;
}

IOFSPhysicalAccess_t DefaultIOFSPhysicalAccess;
