#include "engine/zstdlib/reftab.h"
#include "sysfile.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/strreftab.h"
#include "engine/zstdlib/filesystem.h"
#include "engine/zstdlib/iozip.h"
#include "sysinterface.h"
#include "engine/zstdlib/chunk.h"
#include "engine/system/module_debug.h"
#include <string.h>

ZSysFile::ZSysFile()
{
    m_archives = 0;
    m_loadFilter = 0;
}

ZSysFile::~ZSysFile()
{
    RemoveAllBigs();
    delete m_loadFilter;
}

const char* ZSysFile::RemoveSysPath(const char* path)
{
    if (m_loadFilter)
    {
        const char* extension = strrchr(path, '.');
        if (!extension)
        {
            return 0;
        }
        RefRun run;
        if (m_loadFilter)
        {
            m_loadFilter->RunInitNxtRef(&run);
            char* filter = reinterpret_cast<char*>(m_loadFilter->RunNxtRef(&run));
            while (run._RunPtr)
            {
                if ((strchr(filter, '*') ? striwcmp(path, filter) : stricmp(extension, filter)) == 0)
                {
                    return 0;
                }
                filter = reinterpret_cast<char*>(m_loadFilter->RunNxtRef(&run));
            }
        }
    }

    const char* root = g_pSysInterface->m_projectPath;
    if (root && *root)
    {
        unsigned int size = strlen(root);
        if (size <= strlen(path) && memicmp(root, path, size) == 0)
        {
            path += size;
            if (*path == '\\')
            {
                ++path;
            }
        }
    }
    return path;
}

void ZSysFile::SetLoadFilter(const char* extensions)
{
    if (!m_loadFilter)
    {
        m_loadFilter = new STRREFTAB(8, 0);
    }
    MYSTR list(extensions);
    char* start = list;
    while (*start)
    {
        char* end = strchr(start, ';');
        if (!end)
        {
            end = start + strlen(start);
        }
        *end = 0;
        m_loadFilter->AddStr(start);
        start = end + 1;
    }
}

void ZSysFile::RemoveLoadFilter(const char* extension)
{
    if (m_loadFilter != 0)
    {
        m_loadFilter->RemoveStr(extension);
    }
}

void ZSysFile::LoadWholeSceneZip(const char* path)
{
    g_pSysFile->UseBig(path, true);
}

IOFilesystem_t* ZSysFile::CreateZipFile(const char* path)
{
    FsZip_t* stream = new FsZip_t;
    stream->initFS(path, IOFS_CREATE);
    return stream;
}

void ZSysFile::CloseZipFile(IOFilesystem_t* stream)
{
    stream->unloadFS();
    delete stream;
}

void ZSysFile::AddToZipFile(IOFilesystem_t* stream, const char* name, const void* data, unsigned int size)
{
    stream->Add(name, 0, const_cast<void*>(data), size);
}

static inline void NormalizeArchivePath(MYSTR& name)
{
    unsigned int length = name.Length();
    for (unsigned int i = 0; i != length; ++i)
        if (name[i] == '/')
            name[i] = '\\';
}

bool ZSysFile::CheckOtherZipExt(const char* path, const char* extensions)
{
    MYSTR name(path);
    NormalizeArchivePath(name);

    IOFilesystem_t* stream = 0;
    if (m_archives)
    {
        RefRun run;
        m_archives->RunInitNxtRef(&run);
        while (IOFilesystem_t** entry = reinterpret_cast<IOFilesystem_t**>(m_archives->RunNxtRefPtr(&run)))
        {
            IOFilesystem_t* archive = *entry;
            if (!stricmp(archive->fsName, name))
            {
                stream = archive;
                break;
            }
        }
    }

    if (stream)
    {
        STRREFTAB files(256, 0);
        stream->GetDirectory(&files);
        RefRun fileRun;
        files.RunInitNxtRef(&fileRun);
        while (char** item = reinterpret_cast<char**>(files.RunNxtRefPtr(&fileRun)))
        {
            const char* ext = extensions;
            char filter[1024];
            strcpy(filter, "*.");
            const char* file = *item;
            while (ext)
            {
                const char* comma = strchr(ext, ',');
                if (comma)
                {
                    strncpy(filter + 2, ext, comma - ext);
                    filter[2 + (comma - ext)] = 0;
                    ext = comma + 1;
                    if (!striwcmp(file, filter))
                        break;
                }
                else
                {
                    strcpy(filter + 2, ext);
                    if (!striwcmp(file, filter))
                        break;
                    ext = 0;
                }
            }
            if (!ext)
                return true;
        }
    }
    return false;
}

static inline void AddArchiveEntry(CHUNK* output, const char* file, char* data, int size)
{
    CHUNK* chunk = output->Add(1);
    char name[512];
    unsigned int count = strlen(file);
    for (unsigned int i = 0; i != count + 1; ++i)
    {
        if (file[i] == '/')
            name[i] = '\\';
        else
            name[i] = file[i];
    }
    chunk->Add(name);
    chunk->Add(size)->Add(data, size);
}

void ZSysFile::AddExclusiveAllFiles(CHUNK* output, const char* extensions)
{
    if (m_archives)
    {
        RefRun run;
        m_archives->RunInitNxtRef(&run);
        while (IOFilesystem_t** entry = reinterpret_cast<IOFilesystem_t**>(m_archives->RunNxtRefPtr(&run)))
        {
            IOFilesystem_t* archive = *entry;
            STRREFTAB files(256, 0);
            archive->GetDirectory(&files);
            if (!extensions)
                ModuleDebugBreak();
            else
            {
                RefRun fileRun;
                files.RunInitNxtRef(&fileRun);
                while (char** item = reinterpret_cast<char**>(files.RunNxtRefPtr(&fileRun)))
                {
                    const char* file = *item;
                    const char* ext = extensions;
                    char filter[1024];
                    strcpy(filter, "*.");
                    while (ext)
                    {
                        const char* comma = strchr(ext, ',');
                        if (comma)
                        {
                            strncpy(filter + 2, ext, comma - ext);
                            filter[2 + (comma - ext)] = 0;
                            ext = comma + 1;
                        }
                        else
                        {
                            strcpy(filter + 2, ext);
                            ext = 0;
                        }
                        if (!striwcmp(file, filter))
                        {
                            file = 0;
                            break;
                        }
                    }
                    if (!file)
                        continue;

                    bool useArchive = true;
                    if (!RemoveSysPath(file))
                    {
                        MYSTR path = ConvertFileNameFromZipToHD(file);
                        int size = GetSize(path, true);
                        if (size != -1)
                        {
                            char* data = new char[size];
                            if (size == Load(path, data, size, 0, true))
                            {
                                AddArchiveEntry(output, file, data, size);
                                useArchive = false;
                            }
                            delete[] data;
                        }
                    }
                    if (useArchive)
                    {
                        int size = archive->GetSize(file);
                        char* data = new char[size];
                        archive->Load(file, data, size, 0);
                        AddArchiveEntry(output, file, data, size);
                        delete[] data;
                    }
                }
            }
        }
    }
}

void ZSysFile::SyncCloseBig(const char* path)
{
    RefRun iterator;
    if (m_archives != 0)
    {
        m_archives->RunInitNxtRef(&iterator);
        IOFilesystem_t** entry;
        while ((entry = reinterpret_cast<IOFilesystem_t**>(m_archives->RunNxtRefPtr(&iterator))) != 0)
        {
            IOFilesystem_t* current = *entry;
            if (stricmp(current->fsName, path) == 0)
            {
                current->SyncClose();
            }
        }
    }
}

void ZSysFile::SyncOpenBig(const char* path)
{
    RefRun iterator;
    if (m_archives != 0)
    {
        m_archives->RunInitNxtRef(&iterator);
        IOFilesystem_t** entry;
        while ((entry = reinterpret_cast<IOFilesystem_t**>(m_archives->RunNxtRefPtr(&iterator))) != 0)
        {
            IOFilesystem_t* current = *entry;
            if (stricmp(current->fsName, path) == 0)
            {
                current->SyncOpen();
            }
        }
    }
}

void ZSysFile::CreateListOfBigFileSizes(REFTAB* sizes)
{
    if (m_archives)
    {
        RefRun run;
        m_archives->RunInitNxtRef(&run);
        while (IOFilesystem_t** entry = reinterpret_cast<IOFilesystem_t**>(m_archives->RunNxtRefPtr(&run)))
        {
            MYSTR name;
            name = (*entry)->fsName;
            int size = g_pSysFile->GetSize(name, false);
            if (size < 0)
                size = 0;
            sizes->Add(size);
        }
    }
}

bool ZSysFile::UseBig(const char* path, bool flags)
{
    AddBig(path, flags);
    return true;
}

bool ZSysFile::UseBig(CHUNKFILE* files, const char* name)
{
    if (!m_archives)
        m_archives = new LINKREFTAB(4, 1);
    m_archives->AddStart(reinterpret_cast<unsigned int>(new ZBigFile(files, name)));
    return true;
}

bool ZSysFile::BigLoaded(const char* path)
{
    RefRun iterator;
    if (m_archives)
    {
        m_archives->RunInitNxtRef(&iterator);
        IOFilesystem_t** entry;
        while ((entry = reinterpret_cast<IOFilesystem_t**>(m_archives->RunNxtRefPtr(&iterator))) != 0)
        {
            if (stricmp(path, (*entry)->fsName) == 0)
            {
                return true;
            }
        }
    }
    return false;
}

void ZSysFile::InvalidateZipFile(const char* path)
{
    RefRun iterator;
    if (m_archives != 0)
    {
        m_archives->RunInitNxtRef(&iterator);
        IOFilesystem_t** entry;
        while ((entry = reinterpret_cast<IOFilesystem_t**>(m_archives->RunNxtRefPtr(&iterator))) != 0)
        {
            const char* result = RemoveSysPath(path);
            if (result != 0)
            {
                (*entry)->InvalidateFile(result);
            }
        }
    }
}

void* ZSysFile::AddBig(const char* path, bool flags)
{
    MYSTR name(path);
    NormalizeArchivePath(name);

    MYSTR zip(name);
    char* extension = strrchr(zip, '.');
    if (!extension)
        return 0;
    memcpy(extension, ".ZIP", 4);
    if (BigLoaded(zip))
        return 0;
    if (!Exists(zip, true))
        return 0;

    if (!m_archives)
        m_archives = new LINKREFTAB(4, 1);
    FsZip_t* stream = new FsZip_t;
    if (stream->initFS(zip, flags ? IOFS_PRECACHE : IOFS_READONLY))
    {
        if (m_archives)
        {
            RefRun run;
            m_archives->RunInitNxtRef(&run);
            while (IOFilesystem_t** entry = reinterpret_cast<IOFilesystem_t**>(m_archives->RunNxtRefPtr(&run)))
                (*entry)->invalidateRedundantFiles(*stream);
        }
        return m_archives->AddStart(reinterpret_cast<unsigned int>(stream));
    }
    return 0;
}

bool ZSysFile::RemoveBig(const char* path)
{
    MYSTR name(path);
    NormalizeArchivePath(name);

    if (m_archives)
    {
        RefRun run;
        m_archives->RunInitNxtRef(&run);
        while (IOFilesystem_t** entry = reinterpret_cast<IOFilesystem_t**>(m_archives->RunNxtRefPtr(&run)))
        {
            if (!stricmp(name, (*entry)->fsName))
            {
                IOFilesystem_t* stream = *entry;
                stream->unloadFS();
                delete stream;
                m_archives->RunDelRef(&run);
                if (!m_archives->Count())
                {
                    delete m_archives;
                    m_archives = 0;
                }
                return true;
            }
        }
    }
    return false;
}

void ZSysFile::RemoveAllBigs()
{
    RefRun iterator;
    if (m_archives != 0)
    {
        m_archives->RunInitNxtRef(&iterator);
        IOFilesystem_t** entry;
        while ((entry = reinterpret_cast<IOFilesystem_t**>(m_archives->RunNxtRefPtr(&iterator))) != 0)
        {
            IOFilesystem_t* stream = *entry;
            stream->unloadFS();
            delete stream;
            m_archives->RunDelRef(&iterator);
        }
    }
    if (m_archives && m_archives->Count() == 0)
    {
        delete m_archives;
        m_archives = 0;
    }
}

IOFilesystem_t* ZSysFile::GetZipFile(const char* path)
{
    RefRun iterator;
    if (path != 0 && m_archives != 0)
    {
        m_archives->RunInitNxtRef(&iterator);
        IOFilesystem_t** entry;
        while ((entry = reinterpret_cast<IOFilesystem_t**>(m_archives->RunNxtRefPtr(&iterator))) != 0)
        {
            IOFilesystem_t* pack = *entry;
            if (pack->Exists(path))
            {
                return pack;
            }
        }
    }
    return 0;
}

bool ZSysFile::ExistsInZip(const char* path)
{
    const char* relative = RemoveSysPath(path);
    IOFilesystem_t* pack = GetZipFile(relative);
    return pack != 0 ? true : false;
}

int ZSysFile::McSaveData(void*, unsigned int, unsigned int, int)
{
    return -1;
}

void ZSysFile::PrintBigFiles()
{
    RefRun iterator;
    if (m_archives != 0)
    {
        m_archives->RunInitNxtRef(&iterator);
        IOFilesystem_t** entry;
        while ((entry = reinterpret_cast<IOFilesystem_t**>(m_archives->RunNxtRefPtr(&iterator))) != 0)
        {
            (*entry)->Exists("Pack.*");
        }
    }
}

#include "sysfile_memory.inl"

MYSTR ZSysFile::ConvertFilename(const char* path)
{
    return MYSTR(path);
}

bool ZSysFile::PrepareSaveGame(const char*, const char*, char*, int, bool)
{
    return false;
}
