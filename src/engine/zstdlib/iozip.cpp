#include "iozip.h"
#include "engine/system/syscom.h"
#include "zlib_abi.h"
#include "engine/system/sysmemnew.h"
#include "engine/system/module_debug.h"
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>

#include "engine/system/module_new.h"

#include "zstring.h"
#include "strreftab.h"

#include <windows.h>

// SLUS iozip.cpp stream lifetime at 0x3D92D0 and 0x3D9320.
// Both bodies occur in the earlier EXE and inline into retail open.
inline IOFSHandleZip_t::IOFSHandleZip_t() : pZS(new z_stream)
{
}

inline IOFSHandleZip_t::~IOFSHandleZip_t()
{
    delete pZS;
}

void CFastLookupFileCache_t::add(const char* filename, IOZip_LocalFileHeader_t& lfh, long filepos)
{
    CacheInfo_t* pCI = new CacheInfo_t;
    pCI->fileHeader = lfh;
    pCI->filePos = filepos;
    filemap.SetLowerCase(filename, reinterpret_cast<unsigned int>(pCI));
    m_rtActiveCacheInfo.Add(reinterpret_cast<unsigned int>(pCI));
}

bool CFastLookupFileCache_t::lookup(const char* filename, IOZip_LocalFileHeader_t& fileHeader, long& filePos)
{
    CacheInfo_t* pCI = reinterpret_cast<CacheInfo_t*>(filemap.GetLowerCase(filename));
    if (pCI)
    {
        filePos = pCI->filePos;
        fileHeader = pCI->fileHeader;
        return true;
    }
    return false;
}

void CFastLookupFileCache_t::invalidate(const char* filename)
{
    filemap.RemoveLowerCase(filename);
}

void CFastLookupFileCache_t::flush()
{
    filemap.Reset();
    REFTAB* active = &m_rtActiveCacheInfo;
    if (active)
    {
        RefRun RRun;
        active->RunInitNxtRef(&RRun);
        unsigned int rCI = active->RunNxtRef(&RRun);
        while (RRun._RunPtr)
        {
            delete reinterpret_cast<CacheInfo_t*>(rCI);
            rCI = active->RunNxtRef(&RRun);
        }
    }
}

static const unsigned int EndOfCentralDir = 0x06054b50;
static const unsigned int InvisibleEndOfCentralDir = 0x52756e65;

static const unsigned int CentralDir = 0x02014b50;
static const unsigned int NameBufferSize = 65536 + 1;

inline void normalizePath(const char* path, char* npath)
{
    unsigned int a;
    for (a = 0; path[a]; ++a)
    {
        if (path[a] != '\\')
            npath[a] = path[a];
        else
            npath[a] = '/';
    }
    npath[a] = 0;
}

inline void FsZip_t::getCurrentDosDateTime(unsigned short* curdate, unsigned short* curtime)
{
    time_t now;
    time(&now);
    tm* local = localtime(&now);
    if (curdate)
    {
        *curdate = local->tm_mday;
        *curdate |= (local->tm_mon + 1) << 5;
        *curdate |= (local->tm_year - 80) << 9;
    }
    // Both Windows expansions test the existing word, even on a new entry.
    if (*curtime)
    {
        *curtime = local->tm_sec / 2;
        *curtime |= local->tm_min << 5;
        *curtime |= local->tm_hour << 11;
    }
}

inline void FsZip_t::writeEOCD()
{
    unsigned int magic = EndOfCentralDir;
    ioAccess->nativeWrite(&magic, sizeof(magic), fp);
    ioAccess->nativeWrite(&eocd, sizeof(eocd), fp);
    magic = InvisibleEndOfCentralDir;
    ioAccess->nativeWrite(&magic, sizeof(magic), fp);
    ioAccess->nativeWrite(&invisibleEocd, sizeof(invisibleEocd), fp);
}

inline void FsZip_t::writeDirectory(DynamicArray_t<IOZip_CentralDirStructure_t>& entries,
                                    IOZip_EndOfCentralDir_t& end, unsigned int& magic, char* buffer)
{
    for (unsigned int i = 0; i < entries.cur; ++i)
    {
        IOZip_CentralDirStructure_t* cdir = &entries.array[i];
        ioAccess->nativeWrite(&magic, sizeof(magic), fp);
        ioAccess->nativeWrite(cdir, sizeof(*cdir), fp);
        int pos = ioAccess->nativeTell(fp);
        ioAccess->nativeSeek(fp, cdir->localHeaderOffset + 4 + sizeof(IOZip_LocalFileHeader_t), SEEK_SET);
        ioAccess->nativeRead(buffer, cdir->zipBody.filenameLength, fp);
        ioAccess->nativeSeek(fp, pos, SEEK_SET);
        ioAccess->nativeWrite(buffer, cdir->zipBody.filenameLength, fp);
        ++end.numEntriesInCDir;
    }
}

void FsZip_t::writeCDirs()
{
    char buffer[NameBufferSize];
    unsigned int magic = CentralDir;
    invisibleEocd.cdirOffsetOnStartDisk = ioAccess->nativeTell(fp);
    // The EXE stores the signature both before and after the first nativeTell.
    magic = CentralDir;
    writeDirectory(invisibleCdirArray, invisibleEocd, magic, buffer);
    invisibleEocd.numEntriesInCDirThisDisk = invisibleEocd.numEntriesInCDir;
    invisibleEocd.cdirSize = ioAccess->nativeTell(fp) - invisibleEocd.cdirOffsetOnStartDisk;
    eocd.cdirOffsetOnStartDisk = ioAccess->nativeTell(fp);
    writeDirectory(cdirArray, eocd, magic, buffer);
    eocd.numEntriesInCDirThisDisk = eocd.numEntriesInCDir;
    eocd.cdirSize = ioAccess->nativeTell(fp) - eocd.cdirOffsetOnStartDisk;
}

void FsZip_t::writeData(IOZip_CentralDirStructure_t* cdir, void* data)
{
    char workbuf[16384];
    // As in ZPackedDataChunk::zip, skip the wrapper on the first pass only.
    int bufferOffset = 2;
    z_stream zs;
    IOZip_Body_t& body = cdir->zipBody;
    switch (body.compressionMethod)
    {
    case 8:
    {
        zs.zalloc = 0;
        zs.zfree = 0;
        zs.next_in = static_cast<unsigned char*>(data);
        zs.avail_in = body.uncompressedSize;
        if (deflateInit_(&zs, curCompressLevel, ZLIB_VERSION, sizeof(zs)) != Z_OK)
            return;
        int rc = Z_STREAM_ERROR;
        while (rc != Z_STREAM_END)
        {
            zs.next_out = reinterpret_cast<unsigned char*>(workbuf);
            zs.avail_out = sizeof(workbuf);
            rc = deflate(&zs, Z_FINISH);
            size_t size = sizeof(workbuf) - zs.avail_out - bufferOffset;
            body.compressedSize += size;
            if (ioAccess->nativeWrite(workbuf + bufferOffset, size, fp) != size)
            {
                deflateEnd(&zs);
                g_pSysCom->UPrintFAlways("ZIPFS: Write error: Cannot write to archive\n");
            }
            bufferOffset = 0;
        }
        deflateEnd(&zs);
        break;
    }
    case 0:
        if (ioAccess->nativeWrite(data, body.uncompressedSize, fp) < static_cast<int>(body.uncompressedSize))
            g_pSysCom->UPrintFAlways("ZIPFS: Write error while trying to store file data\n");
        body.compressedSize = body.uncompressedSize;
        break;
    }
}

void FsZip_t::writeLocalFile(const char* infilename, _FILETIME* filetime, void* data, unsigned int datalen)
{
    switch (fsAccess)
    {
    case IOFS_CREATE:
    case IOFS_WRITE:
        ioAccess->nativeFdValid(fp);
        break;
    default:
        return;
    }
    char filename[NameBufferSize];
    normalizePath(infilename, filename);
    IOZip_CentralDirStructure_t* cdir = invisible ? invisibleCdirArray.getNextElm() : cdirArray.getNextElm();
    cdir->zipBody.generalPurpose = 0;
    cdir->zipBody.compressedSize = 0;
    cdir->zipBody.crc32 = 0;
    cdir->zipBody.versionExtract = 20;
    cdir->zipBody.compressionMethod = 8;
    cdir->zipBody.uncompressedSize = datalen;
    cdir->zipBody.filenameLength = strlen(filename);
    cdir->zipBody.extraFieldLength = 0;
    if (filetime)
    {
        if (!FileTimeToDosDateTime(filetime, &cdir->zipBody.lastModFileDate, &cdir->zipBody.lastModFileTime))
            getCurrentDosDateTime(&cdir->zipBody.lastModFileDate, &cdir->zipBody.lastModFileTime);
    }
    else
        getCurrentDosDateTime(&cdir->zipBody.lastModFileDate, &cdir->zipBody.lastModFileTime);

    cdir->zipBody.crc32 = crc32(0, 0, 0);
    cdir->zipBody.crc32 = crc32(cdir->zipBody.crc32, static_cast<unsigned char*>(data), datalen);
    int offset = ioAccess->nativeTell(fp);
    unsigned int magic = 0x04034b50;
    ioAccess->nativeWrite(&magic, sizeof(magic), fp);
    ioAccess->nativeWrite(&cdir->zipBody, sizeof(cdir->zipBody), fp);
    ioAccess->nativeWrite(filename, cdir->zipBody.filenameLength, fp);
    writeData(cdir, data);

    // Rewrite as stored data if deflation did not save space.
    if (cdir->zipBody.compressedSize >= cdir->zipBody.uncompressedSize)
    {
        cdir->zipBody.compressedSize = 0;
        cdir->zipBody.compressionMethod = 0;
        ioAccess->nativeSeek(fp, offset + sizeof(magic), SEEK_SET);
        ioAccess->nativeWrite(&cdir->zipBody, sizeof(cdir->zipBody), fp);
        ioAccess->nativeWrite(filename, cdir->zipBody.filenameLength, fp);
        writeData(cdir, data);
    }
    int end = ioAccess->nativeTell(fp);
    ioAccess->nativeSeek(fp, offset + sizeof(magic), SEEK_SET);
    ioAccess->nativeWrite(&cdir->zipBody, sizeof(cdir->zipBody), fp);
    ioAccess->nativeSeek(fp, end, SEEK_SET);

    cdir->localHeaderOffset = offset;
    cdir->versionMadeBy = 0x616;
    cdir->fileCommentLength = 0;
    cdir->diskNumberStart = 0;
    cdir->internalFileAttrib = 0;
    cdir->externalFileAttrib = 0;
}

char* FsZip_t::extractData(IOZip_LocalFileHeader_t& file, char* outbuf, long offset, long outsize)
{
    unsigned int inbufsize = 128 * 1024;
    char* inbuf = static_cast<char*>(_alloca(inbufsize));
    z_stream zs;
    switch (file.zipBody.compressionMethod)
    {
    case 0:
        ioAccess->nativeRead(outbuf, outsize, fp);
        break;
    case 8:
    {
        unsigned int bytes_left = file.zipBody.compressedSize;
        zs.next_out = reinterpret_cast<unsigned char*>(outbuf);
        zs.avail_out = outsize;
        zs.zalloc = 0;
        zs.zfree = 0;
        errorStatus = inflateInit2_(&zs, -MAX_WBITS, ZLIB_VERSION, sizeof(zs));
        if (errorStatus != Z_OK)
            return 0;
        while (bytes_left)
        {
            zs.next_in = reinterpret_cast<unsigned char*>(inbuf);
            unsigned int size = bytes_left > inbufsize ? inbufsize : bytes_left;
            zs.avail_in = ioAccess->nativeRead(inbuf, size, fp);
            errorStatus = inflate(&zs, size < bytes_left ? Z_PARTIAL_FLUSH : Z_FINISH);
            bytes_left -= size;
        }
        inflateEnd(&zs);
        if (errorStatus != Z_STREAM_END && !(errorStatus == Z_BUF_ERROR && !bytes_left && !zs.avail_out))
            return 0;
        break;
    }
    default:
        outbuf = 0;
    }
    return outbuf;
}

inline char* FsZip_t::extractData(IOZip_LocalFileHeader_t& file)
{
    char* data = new char[file.zipBody.uncompressedSize + 1];
    data[file.zipBody.uncompressedSize] = 0;
    if (!extractData(file, data, 0, file.zipBody.uncompressedSize))
    {
        delete[] data;
        return 0;
    }
    return data;
}

inline bool FsZip_t::isInvalidated(long invcdiroffset)
{
    for (unsigned int i = 0; i < invalidOffsets.cur; ++i)
        if (invcdiroffset == invalidOffsets.array[i])
            return true;
    return false;
}

inline void FsZip_t::seekDirectory()
{
    if (invisibleEocd.cdirSize)
        ioAccess->nativeSeek(fp, invisibleEocd.cdirOffsetOnStartDisk, SEEK_SET);
    else
        ioAccess->nativeSeek(fp, eocd.cdirOffsetOnStartDisk, SEEK_SET);
}

inline void FsZip_t::getFileNameFromCDirPtr(IOZip_CentralDirStructure_t* cdirptr, char* buffer)
{
    ioAccess->nativeRead(buffer, cdirptr->zipBody.filenameLength, fp);
    buffer[cdirptr->zipBody.filenameLength] = 0;
}

inline void FsZip_t::skipExtraFields(FsZip_t& zipfs, IOZip_CentralDirStructure_t& cdir, char* thrash)
{
    if (cdir.zipBody.extraFieldLength)
        ioAccess->nativeRead(thrash, cdir.zipBody.extraFieldLength, zipfs.fp);
    if (cdir.fileCommentLength)
        ioAccess->nativeRead(thrash, cdir.fileCommentLength, zipfs.fp);
}

void FsZip_t::initializeFileCache()
{
    unsigned int magic;
    char* buffer = static_cast<char*>(_alloca(NameBufferSize));
    char* thrash = static_cast<char*>(_alloca(NameBufferSize));
    IOZip_CentralDirStructure_t cdir;
    IOZip_LocalFileHeader_t file;

    seekDirectory();
    while (!ioAccess->nativeEof(fp))
    {
        bool addfile = false;
        ioAccess->nativeRead(&magic, sizeof(magic), fp);
        switch (magic)
        {
        case CentralDir:
        {
            long curCDirOffset = ioAccess->nativeTell(fp);
            ioAccess->nativeRead(&cdir, sizeof(cdir), fp);
            if (cdir.zipBody.filenameLength)
            {
                getFileNameFromCDirPtr(&cdir, buffer);
                if (!isInvalidated(curCDirOffset))
                {
                    file.zipBody = cdir.zipBody;
                    addfile = true;
                }
            }
            skipExtraFields(*this, cdir, thrash);
            if (addfile)
                fileCache->add(buffer, file, cdir.localHeaderOffset + 4 + sizeof(file) + cdir.zipBody.filenameLength);
            break;
        }
        case EndOfCentralDir:
        case InvisibleEndOfCentralDir:
            return;
        default:
            ModuleDebugBreak();
        }
    }
}

bool FsZip_t::findFile(const char* infilename, IOZip_LocalFileHeader_t& file, long* lhoffset)
{
    unsigned int magic;
    bool foundFile = false;
    long curCDirOffset;
    IOZip_CentralDirStructure_t cdir;
    char* findfilename = static_cast<char*>(_alloca(NameBufferSize));
    char* buffer = static_cast<char*>(_alloca(NameBufferSize));
    char* thrash = static_cast<char*>(_alloca(NameBufferSize));
    normalizePath(infilename, findfilename);
    const char* wildcard = strchr(infilename, '*');
    if (!wildcard && fileCache && !lhoffset)
    {
        long offset = -1;
        if (fileCache->lookup(findfilename, file, offset))
        {
            ioAccess->nativeSeek(fp, offset, SEEK_SET);
            return true;
        }
        return false;
    }
    seekDirectory();
    while (!ioAccess->nativeEof(fp))
    {
        ioAccess->nativeRead(&magic, sizeof(magic), fp);
        switch (magic)
        {
        case CentralDir:
            curCDirOffset = ioAccess->nativeTell(fp);
            ioAccess->nativeRead(&cdir, sizeof(cdir), fp);
            if (cdir.zipBody.filenameLength)
            {
                getFileNameFromCDirPtr(&cdir, buffer);
                if (!isInvalidated(curCDirOffset))
                {
                    if (wildcard)
                    {
                        if (!striwcmp(buffer, findfilename))
                        {
                            file.zipBody = cdir.zipBody;
                            foundFile = true;
                        }
                    }
                    else if (strlen(findfilename) == cdir.zipBody.filenameLength && !stricmp(buffer, findfilename))
                    {
                        file.zipBody = cdir.zipBody;
                        foundFile = true;
                    }
                }
            }
            skipExtraFields(*this, cdir, thrash);
            if (foundFile)
            {
                if (lhoffset)
                    *lhoffset = curCDirOffset;
                ioAccess->nativeSeek(fp, cdir.localHeaderOffset + 4 + sizeof(file) + cdir.zipBody.filenameLength, SEEK_SET);
                if (fileCache)
                    fileCache->add(findfilename, file, ioAccess->nativeTell(fp));
                return true;
            }
            break;
        case EndOfCentralDir:
        case InvisibleEndOfCentralDir:
            return false;
        default:
            ModuleDebugBreak();
        }
    }
    return false;
}

long FsZip_t::findEOCDOffset()
{
    unsigned int magic;
    ioAccess->nativeSeek(fp, 0, SEEK_END);
    long curPos = ioAccess->nativeTell(fp) - sizeof(eocd) - sizeof(magic);
    ioAccess->nativeSeek(fp, curPos, SEEK_SET);
    while (curPos >= 0)
    {
        ioAccess->nativeRead(&magic, sizeof(magic), fp);
        if (magic == InvisibleEndOfCentralDir)
        {
            ioAccess->nativeRead(&invisibleEocd, sizeof(invisibleEocd), fp);
            ioAccess->nativeSeek(fp, -int(sizeof(invisibleEocd)), SEEK_CUR);
        }
        else if (magic == EndOfCentralDir)
        {
            eocdOffset = ioAccess->nativeTell(fp);
            ioAccess->nativeRead(&eocd, sizeof(eocd), fp);
            return eocdOffset;
        }
        --curPos;
        ioAccess->nativeSeek(fp, -5, SEEK_CUR);
    }
    return -1;
}

// Dormant diagnostic in SLUS and the earlier EXE. The latter opens
// output.txt with "rb" before writing. Neither version releases data.
inline void FsZip_t::extractFile(const char* filename)
{
    IOZip_LocalFileHeader_t file;
    if (findFile(filename, file))
    {
        if ((file.zipBody.generalPurpose & 4) || !file.zipBody.compressedSize)
        {
            ioAccess->nativeClose(fp);
            return;
        }

        char* data = extractData(file);
        unsigned long crc = crc32(0, 0, 0);
        crc = crc32(crc, reinterpret_cast<unsigned char*>(data), file.zipBody.uncompressedSize);
        NativeFd_t out = ioAccess->nativeOpen("output.txt", "rb");
        ioAccess->nativeWrite(data, file.zipBody.uncompressedSize, out);
        ioAccess->nativeClose(out);
    }
}

void FsZip_t::PrintStatus()
{
    if (statusOK)
        ioAccess->nativeTell(fp);
}

bool FsZip_t::Add(const char* Name, char* pszNameInFile)
{
    switch (fsAccess)
    {
    case IOFS_CREATE:
    case IOFS_WRITE:
        break;
    default:
        return false;
    }
    NativeFd_t fd = ioAccess->nativeOpen(Name, "rb");
    if (!fd)
        return false;
    ioAccess->nativeSeek(fd, 0, SEEK_END);
    long size = ioAccess->nativeTell(fd);
    if (size)
    {
        char* buffer = new char[size];
        if (!buffer)
            return false;
        ioAccess->nativeSeek(fd, 0, SEEK_SET);
        ioAccess->nativeRead(buffer, size, fd);
        writeLocalFile(pszNameInFile, 0, buffer, size);
        delete[] buffer;
    }
    ioAccess->nativeClose(fd);
    return true;
}

void FsZip_t::Save(const char*)
{
}

long FsZip_t::GetSize(const char* filename)
{
    IOZip_LocalFileHeader_t file;
    if (findFile(filename, file))
        return file.zipBody.uncompressedSize;
    return -1;
}

bool FsZip_t::GetFileTime(const char* filename, _FILETIME* pFileTime)
{
    IOZip_LocalFileHeader_t file;
    if (findFile(filename, file))
    {
        DosDateTimeToFileTime(file.zipBody.lastModFileDate, file.zipBody.lastModFileTime, pFileTime);
        return true;
    }
    return false;
}

void FsZip_t::GetDirectory(STRREFTAB* prtFiles)
{
    unsigned int magic;
    char* buffer = static_cast<char*>(_alloca(NameBufferSize));
    IOZip_CentralDirStructure_t cdir;

    seekDirectory();
    while (!ioAccess->nativeEof(fp))
    {
        ioAccess->nativeRead(&magic, sizeof(magic), fp);
        switch (magic)
        {
        case CentralDir:
        {
            long curCDirOffset = ioAccess->nativeTell(fp);
            ioAccess->nativeRead(&cdir, sizeof(cdir), fp);
            if (cdir.zipBody.filenameLength)
            {
                getFileNameFromCDirPtr(&cdir, buffer);
                if (!isInvalidated(curCDirOffset))
                    prtFiles->AddAlways(buffer);
            }
            break;
        }
        case EndOfCentralDir:
        case InvisibleEndOfCentralDir:
            return;
        default:
            ModuleDebugBreak();
        }
    }
}

bool FsZip_t::Exists(const char* filename)
{
    IOZip_LocalFileHeader_t file;
    return findFile(filename, file);
}

long FsZip_t::Load(const char* filename, void* ptr, long size, long offset)
{
    IOZip_LocalFileHeader_t file;
    if (findFile(filename, file))
    {
        if (!size)
            size = file.zipBody.uncompressedSize;
        // Both platforms pass zero here regardless of the supplied offset.
        if (extractData(file, static_cast<char*>(ptr), 0, size))
            return size;
    }
    return -1;
}

IOFSHandle_t* FsZip_t::open(const char* filename, IOFSAccess_t access)
{
    IOFSHandleZip_t* fh = new IOFSHandleZip_t;
    fh->curOffset = 0;
    fh->fileAccess = access;
    if (access != IOFS_READ)
    {
        delete fh;
        return 0;
    }
    // VC6 shares the three deletion paths differently for an if statement.
    bool missing = !findFile(filename, fh->file);
    switch (missing)
    {
    case false:
        fh->startOffset = fh->curOffset = ioAccess->nativeTell(fp);
        fh->bytes_left = fh->file.zipBody.compressedSize;
        fh->pZS->zalloc = 0;
        fh->pZS->zfree = 0;
        fh->pZS->next_in = reinterpret_cast<unsigned char*>(fh->inbuf);
        fh->pZS->avail_in = 0;
        fh->errorStatus = inflateInit2_(fh->pZS, -MAX_WBITS, ZLIB_VERSION, sizeof(z_stream));
        if (fh->errorStatus != Z_OK)
        {
            delete fh;
            return 0;
        }
        return fh;
    default:
        delete fh;
        return 0;
    }
}

int FsZip_t::read(IOFSHandle_t* fh, void* buffer, unsigned int len)
{
    IOFSHandleZip_t* file = static_cast<IOFSHandleZip_t*>(fh);
    ioAccess->nativeSeek(fp, file->curOffset, SEEK_SET);
    switch (file->file.zipBody.compressionMethod)
    {
    case 0:
        ioAccess->nativeSeek(fp, file->curOffset, SEEK_SET);
        return ioAccess->nativeRead(buffer, len, fp);
    case 8:
        switch (file->errorStatus)
        {
        case Z_OK:
            file->pZS->next_out = static_cast<unsigned char*>(buffer);
            file->pZS->avail_out = len;
            while (file->pZS->avail_out && file->errorStatus == Z_OK)
            {
                int inbufRemain = file->pZS->avail_in;
                unsigned int loadBytes = sizeof(file->inbuf) - inbufRemain;
                memcpy(file->inbuf, file->inbuf + loadBytes, sizeof(file->inbuf) - loadBytes);
                if (file->file.zipBody.compressedSize - file->curOffset < loadBytes)
                    loadBytes = file->file.zipBody.compressedSize - file->curOffset;
                if (loadBytes)
                    file->pZS->avail_in = ioAccess->nativeRead(file->inbuf, loadBytes, fp);
                file->pZS->next_in = reinterpret_cast<unsigned char*>(file->inbuf);
                file->errorStatus = inflate(file->pZS, Z_FULL_FLUSH);
            }
            file->curOffset = ioAccess->nativeTell(fp);
            break;
        case Z_STREAM_END:
            return 0;
        default:
            return -1;
        }
        break;
    }
    return len - file->pZS->avail_out;
}

int FsZip_t::write(IOFSHandle_t*, void*, unsigned int)
{
    return -1;
}

void FsZip_t::close(IOFSHandle_t* fh)
{
    inflateEnd(static_cast<IOFSHandleZip_t*>(fh)->pZS);
    // The Windows close path deletes through the base handle.
    delete fh;
}

bool FsZip_t::eof(IOFSHandle_t* fh)
{
    return static_cast<IOFSHandleZip_t*>(fh)->errorStatus == Z_STREAM_END;
}

inline void IOZip_EndOfCentralDir_t::reset()
{
    memset(this, 0, sizeof(*this));
}

// Provisional boundaries. Splitting directory and cache initialization
// here retains the same allocation calls in both Windows builds.
inline void FsZip_t::initDirectories(IOFSAccess_t access, const char* fsname)
{
    fsName = new char[strlen(fsname) + 1];
    strcpy(fsName, fsname);
    statusOK = true;
    fsAccess = access;
    cdirArray.init(256);
    invisibleCdirArray.init(8);
    eocd.reset();
    invisibleEocd.reset();
}

inline void FsZip_t::createFileCache()
{
    fileCache = new CFastLookupFileCache_t;
}

bool FsZip_t::initFS(const char* fsname, IOFSAccess_t access)
{
    if (fsName)
        unloadFS();
    if (access == IOFS_PRECACHE)
        ioAccess = new IOFSMemoryAccess_t;
    fp = ioAccess->nativeOpen(fsname, access == IOFS_CREATE ? "wb+" : "rb");
    if (fp)
    {
        initDirectories(access, fsname);
        findEOCDOffset();
        createFileCache();
        if (access != IOFS_CREATE)
            initializeFileCache();
        return true;
    }
    fsAccess = IOFS_NOACCESS;
    return false;
}

void FsZip_t::unloadFS()
{
    if (fsName)
    {
        switch (fsAccess)
        {
        case IOFS_CREATE:
        case IOFS_WRITE:
            writeCDirs();
            writeEOCD();
            break;
        }
        cdirArray.cleanup();
        invisibleCdirArray.cleanup();
        delete[] fsName;
        fsName = 0;
        ioAccess->nativeClose(fp);
        statusOK = false;
        fsAccess = IOFS_NOACCESS;
        if (fileCache)
        {
            delete fileCache;
            fileCache = 0;
        }
        if (ioAccess != &DefaultIOFSPhysicalAccess)
        {
            delete ioAccess;
            ioAccess = &DefaultIOFSPhysicalAccess;
        }
    }
}

bool FsZip_t::Compare(const char* filename1, const char* filename2)
{
    IOZip_LocalFileHeader_t file1, file2;
    if (findFile(filename1, file1) && findFile(filename2, file2) &&
        file1.zipBody.compressedSize == file2.zipBody.compressedSize)
    {
        if (file1.zipBody.crc32 == file2.zipBody.crc32)
            return true;
        return false;
    }
    return false;
}

bool FsZip_t::InvalidateFile(const char* filename)
{
    IOZip_LocalFileHeader_t file;
    long offset;
    bool res = findFile(filename, file, &offset);
    if (res)
    {
        invalidOffsets.insert(offset);
        if (fileCache)
        {
            char* findfilename = static_cast<char*>(_alloca(NameBufferSize));
            normalizePath(filename, findfilename);
            fileCache->invalidate(findfilename);
        }
    }
    return res;
}

FsZip_t::FsZip_t()
    : fileCache(0)
{
    fsName = 0;
    statusOK = false;
    fsAccess = IOFS_NOACCESS;
    setCompressionLevel(COMPRESSLEVEL_DEFAULT);
    invisible = false;
    invalidOffsets.init(256);
    ioAccess = &DefaultIOFSPhysicalAccess;
}

// SLUS and the earlier EXE call initFS before setting ioAccess.
// This unused constructor also leaves fsName uninitialized on entry.
inline FsZip_t::FsZip_t(char* filename)
    : fileCache(0)
{
    initFS(filename, IOFS_READONLY);
    setCompressionLevel(COMPRESSLEVEL_DEFAULT);
    invalidOffsets.cleanup();
    ioAccess = &DefaultIOFSPhysicalAccess;
}

FsZip_t::~FsZip_t()
{
    unloadFS();
}

void FsZip_t::setCompressionLevel(CompressLevel_t complevel)
{
    curCompressLevel = complevel;
}

void FsZip_t::SyncClose()
{
    cdirArray.cleanup();
    invisibleCdirArray.cleanup();
    invalidOffsets.cleanup();
    ioAccess->nativeClose(fp);
    statusOK = false;
    if (fileCache)
    {
        delete fileCache;
        fileCache = 0;
    }
}

void FsZip_t::SyncOpen()
{
    char buffer[261];
    strncpy(buffer, fsName, 260);
    buffer[260] = 0;
    delete[] fsName;
    fsName = 0;
    initFS(buffer, fsAccess);
}

// Both walks query the position before and after each signature. They use
// this object's physical access interface with the other archive's descriptor.
bool FsZip_t::AddZipFSArchive(const char* archiveName)
{
    switch (fsAccess)
    {
    case IOFS_CREATE:
    case IOFS_WRITE:
        break;
    default:
        return false;
    }
    unsigned int magic;
    bool thelastfile = false;
    IOZip_CentralDirStructure_t cdir;
    char* buffer = static_cast<char*>(_alloca(NameBufferSize));
    char* thrash = static_cast<char*>(_alloca(NameBufferSize));

    FsZip_t zipfs;
    if (zipfs.initFS(archiveName, IOFS_READ))
    {
        ioAccess->nativeSeek(zipfs.fp, zipfs.eocd.cdirOffsetOnStartDisk, SEEK_SET);
        while (!ioAccess->nativeEof(zipfs.fp) && !thelastfile)
        {
            ioAccess->nativeTell(zipfs.fp);
            ioAccess->nativeRead(&magic, sizeof(magic), zipfs.fp);
            ioAccess->nativeTell(zipfs.fp);
            switch (magic)
            {
            case CentralDir:
                ioAccess->nativeRead(&cdir, sizeof(cdir), zipfs.fp);
                if (cdir.zipBody.filenameLength)
                {
                    ioAccess->nativeRead(buffer, cdir.zipBody.filenameLength, zipfs.fp);
                    long fpos = ioAccess->nativeTell(zipfs.fp);
                    buffer[cdir.zipBody.filenameLength] = 0;
                    char* data = new char[cdir.zipBody.uncompressedSize + 1];
                    zipfs.Load(buffer, data, cdir.zipBody.uncompressedSize, 0);
                    ioAccess->nativeSeek(zipfs.fp, fpos, SEEK_SET);
                    FILETIME filetime;
                    DosDateTimeToFileTime(cdir.zipBody.lastModFileDate, cdir.zipBody.lastModFileTime, &filetime);
                    writeLocalFile(buffer, &filetime, data, cdir.zipBody.uncompressedSize);
                    delete[] data;
                }
                skipExtraFields(zipfs, cdir, thrash);
                break;
            case EndOfCentralDir:
            case InvisibleEndOfCentralDir:
                thelastfile = true;
                break;
            default:
                ModuleDebugBreak();
            }
        }
        zipfs.unloadFS();
        return true;
    }
    return false;
}

// DOS date and time fields in descending significance. Ties keep this archive.
inline bool IOZip_Body_t::olderThan(IOZip_Body_t& zb)
{
    if ((lastModFileDate >> 9) < (zb.lastModFileDate >> 9))
        return true;
    if ((lastModFileDate >> 9) > (zb.lastModFileDate >> 9))
        return false;
    if ((lastModFileDate >> 5 & 15) < (zb.lastModFileDate >> 5 & 15))
        return true;
    if ((lastModFileDate >> 5 & 15) > (zb.lastModFileDate >> 5 & 15))
        return false;
    if ((lastModFileDate & 31) < (zb.lastModFileDate & 31))
        return true;
    if ((lastModFileDate & 31) > (zb.lastModFileDate & 31))
        return false;
    if ((lastModFileTime >> 11) < (zb.lastModFileTime >> 11))
        return true;
    if ((lastModFileTime >> 11) > (zb.lastModFileTime >> 11))
        return false;
    if ((lastModFileTime >> 5 & 63) < (zb.lastModFileTime >> 5 & 63))
        return true;
    if ((lastModFileTime >> 5 & 63) > (zb.lastModFileTime >> 5 & 63))
        return false;
    if ((lastModFileTime & 31) < (zb.lastModFileTime & 31))
        return true;
    return false;
}

void FsZip_t::invalidateRedundantFiles(FsZip_t& zipfs)
{
    unsigned int magic;
    bool thelastfile = false;
    IOZip_CentralDirStructure_t cdir;
    long fpos;
    IOZip_LocalFileHeader_t file;
    char* buffer = static_cast<char*>(_alloca(NameBufferSize));
    char* thrash = static_cast<char*>(_alloca(NameBufferSize));

    ioAccess->nativeSeek(zipfs.fp, zipfs.eocd.cdirOffsetOnStartDisk, SEEK_SET);
    while (!ioAccess->nativeEof(zipfs.fp) && !thelastfile)
    {
        ioAccess->nativeTell(zipfs.fp);
        ioAccess->nativeRead(&magic, sizeof(magic), zipfs.fp);
        ioAccess->nativeTell(zipfs.fp);
        switch (magic)
        {
        case CentralDir:
            ioAccess->nativeRead(&cdir, sizeof(cdir), zipfs.fp);
            if (cdir.zipBody.filenameLength)
            {
                ioAccess->nativeRead(buffer, cdir.zipBody.filenameLength, zipfs.fp);
                buffer[cdir.zipBody.filenameLength] = 0;
                fpos = ioAccess->nativeTell(zipfs.fp);
                if (findFile(buffer, file))
                {
                    if (file.zipBody.olderThan(cdir.zipBody))
                        InvalidateFile(buffer);
                    else
                        zipfs.InvalidateFile(buffer);
                }
                ioAccess->nativeSeek(zipfs.fp, fpos, SEEK_SET);
            }
            skipExtraFields(zipfs, cdir, thrash);
            break;
        case EndOfCentralDir:
        case InvisibleEndOfCentralDir:
            thelastfile = true;
            break;
        default:
            ModuleDebugBreak();
        }
    }
}

static const unsigned int HeaderSize = 9;

ZPackedDataChunk::ZPackedDataChunk()
{
    m_bCustomBuffer = false;
    m_pPackedData = 0;
    m_iPackedDataLength = 0;
    m_iRawDataLength = 0;
    m_iCompressionLevel = 6;
    m_eCompressionType = ZIPPED;
}

ZPackedDataChunk::~ZPackedDataChunk()
{
    cleanup();
}

void ZPackedDataChunk::cleanup()
{
    if (m_pPackedData)
    {
        if (!m_bCustomBuffer)
        {
            if (g_pSysMem)
                g_pSysMem->Delete(m_pPackedData);
            else
                free(m_pPackedData);
        }
        m_pPackedData = 0;
        m_iPackedDataLength = 0;
        m_iRawDataLength = 0;
        m_eCompressionType = ZIPPED;
    }
}

void ZPackedDataChunk::setCompressionLevel(int lvl)
{
    m_iCompressionLevel = lvl;
}

bool ZPackedDataChunk::zip(void* pInBuffer, int inLength, void* pOutBuffer, unsigned int outLength)
{
    char workbuf[16384];
    int bufferOffset;
    int rc;
    size_t size;
    z_stream zs;
    int OBOffset;

    if (m_pPackedData)
        cleanup();
    m_eCompressionType = ZIPPED;
    // The reader uses raw inflate. Skip the two-byte wrapper on the first pass.
    bufferOffset = 2;
    m_iRawDataLength = inLength;
    m_iPackedDataLength = 0;
    if (pOutBuffer)
    {
        m_pPackedData = static_cast<char*>(pOutBuffer);
        m_bCustomBuffer = true;
    }
    else
    {
        unsigned int capacity = inLength + HeaderSize;
        m_pPackedData = static_cast<char*>(g_pSysMem ?
            g_pSysMem->New(capacity) : malloc(capacity & 0x1fffffff));
        m_bCustomBuffer = false;
        outLength = capacity;
    }
    *reinterpret_cast<int*>(m_pPackedData) = inLength;
    OBOffset = HeaderSize;
    zs.zalloc = 0;
    zs.zfree = 0;
    zs.next_in = static_cast<unsigned char*>(pInBuffer);
    zs.avail_in = inLength;
    if (deflateInit_(&zs, m_iCompressionLevel, ZLIB_VERSION, sizeof(zs)) != Z_OK)
        return false;
    rc = Z_STREAM_ERROR;
    while (rc != Z_STREAM_END)
    {
        zs.next_out = reinterpret_cast<unsigned char*>(workbuf);
        zs.avail_out = sizeof(workbuf);
        rc = deflate(&zs, Z_FINISH);
        size = sizeof(workbuf) - zs.avail_out - bufferOffset;
        m_iPackedDataLength += size;
        if (m_iPackedDataLength > inLength)
        {
            if (inLength + HeaderSize > outLength)
            {
                ModuleDebugBreak();
            }
            memcpy(m_pPackedData + HeaderSize, pInBuffer, inLength);
            m_iPackedDataLength = inLength;
            m_eCompressionType = STORED;
            break;
        }
        memcpy(m_pPackedData + OBOffset, workbuf + bufferOffset, size);
        OBOffset += size;
        bufferOffset = 0;
    }
    deflateEnd(&zs);
    m_iPackedDataLength += HeaderSize;
    *reinterpret_cast<int*>(m_pPackedData + 4) = m_iPackedDataLength;
    m_pPackedData[8] = static_cast<char>(m_eCompressionType);
    return true;
}

bool ZPackedDataChunk::unzip(void* pOutBuffer, int outLength)
{
    if (m_eCompressionType == STORED)
    {
        memcpy(pOutBuffer, m_pPackedData + HeaderSize,
            outLength > m_iRawDataLength ? m_iRawDataLength : outLength);
        return true;
    }
    z_stream zs;
    zs.next_in = reinterpret_cast<unsigned char*>(m_pPackedData + HeaderSize);
    zs.avail_in = m_iPackedDataLength;
    zs.next_out = static_cast<unsigned char*>(pOutBuffer);
    zs.avail_out = outLength;
    zs.zalloc = 0;
    zs.zfree = 0;
    if (inflateInit2_(&zs, -MAX_WBITS, ZLIB_VERSION, sizeof(zs)) != Z_OK)
        return false;
    int errorStatus = inflate(&zs, Z_FINISH);
    inflateEnd(&zs);
    if (errorStatus == Z_STREAM_END || (errorStatus == Z_BUF_ERROR && zs.avail_out == 0))
        return true;
    return false;
}
