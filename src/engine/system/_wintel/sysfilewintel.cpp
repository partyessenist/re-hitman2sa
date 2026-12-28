#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/strreftab.h"
#include "engine/system/sysfile.h"
#include "engine/system/sysfile_memory.inl"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/chunk.h"
#include "engine/zstdlib/iofilesystem.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

FILETIME g_localFileTime;

struct LoadedLibrary
{
    char* name;
    HMODULE module;
    int references;
    CHUNK* first;
    CHUNK* second;

    void Release()
    {
        delete first;
        delete second;
        delete[] name;
    }
};

ZSysFileWin::ZSysFileWin()
{
    Restart();
    m_libraries = new LINKREFTAB(0x20, 4);
    g_pSysFile = this;
}

void ZSysFileWin::Restart()
{
}

void ZSysFileWin::PrintStatus()
{
}

ZSysFileWin::~ZSysFileWin()
{
    if (m_libraries)
    {
        RefRun run;
        m_libraries->RunInitPrevRef(&run);
        LoadedLibrary* library;
        while ((library = reinterpret_cast<LoadedLibrary*>(m_libraries->RunPrevRefPtr(&run))) != 0)
        {
            library->Release();
            FreeLibrary(library->module);
        }
    }
    delete m_libraries;
    g_pSysFile = 0;
}

// Local reconstruction helper. The checked random-access method and
// the sequential CreateFileA call differ only in the scan hint.
static inline HANDLE OpenForReading(const char* path, DWORD scan)
{
    HANDLE handle = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, 0,
                                OPEN_EXISTING, scan | FILE_ATTRIBUTE_NORMAL, 0);
    return handle == INVALID_HANDLE_VALUE ? 0 : handle;
}

// Provisional. GetSize, GetFileTime and Load expect null on failure.
void* ZSysFileWin::Open(const char* path)
{
    return OpenForReading(path, FILE_FLAG_SEQUENTIAL_SCAN);
}

void* ZSysFileWin::OpenForRandomAccess(const char* path)
{
    return OpenForReading(path, FILE_FLAG_RANDOM_ACCESS);
}

void* ZSysFileWin::OpenForAppend(const char* path)
{
    HANDLE handle = CreateFileA(
        path, GENERIC_WRITE, 0, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (handle == INVALID_HANDLE_VALUE)
    {
        return 0;
    }
    SetFilePointer(handle, 0, 0, FILE_END);
    return handle;
}

int ZSysFileWin::Close(void* handle)
{
    return CloseHandle(handle);
}

MYSTR ZSysFileWin::ConvertFileNameFromZipToHD(const char* path)
{
    MYSTR file = g_pSysInterface->m_projectPath;
    file += "\\";
    file += path;
    return file;
}

bool ZSysFileWin::GetFileTime(const char* path, FILETIME* fileTime, bool flags)
{
    FILETIME creationTime;
    FILETIME lastAccessTime;
    if (!flags)
    {
        const char* relative = RemoveSysPath(path);
        IOFilesystem_t* pack = GetZipFile(relative);
        if (pack != 0 && pack->GetFileTime(relative, fileTime))
        {
            return true;
        }
    }

    HANDLE handle = Open(path);
    if (handle == 0)
    {
        return false;
    }
    bool result = ::GetFileTime(handle, &creationTime, &lastAccessTime, fileTime) ? true : false;
    Close(handle);
    return result;
}

__int64 ZSysFileWin::GetFileTime64(const char* path, bool flags)
{
    __int64 result;
    if (GetFileTime(path, reinterpret_cast<FILETIME*>(&result), flags))
    {
        return result;
    }
    return 0;
}

int ZSysFileWin::GetSize(const char* path, bool flags)
{
    if (flags == 0)
    {
        const char* relative = RemoveSysPath(path);
        IOFilesystem_t* pack = GetZipFile(relative);
        if (pack != 0)
        {
            int result = pack->GetSize(relative);
            if (result != -1)
            {
                return result;
            }
        }
    }

    void* handle = Open(path);
    if (handle != 0)
    {
#ifdef REH2_FILE_SIZE_SCALAR
        int result = ::GetFileSize(handle, 0);
#else
        // The Windows call also keeps a local return label and two
        // opaque words below the stdcall arguments. Preserve all three.
        int result;
        __asm
        {
            lea eax, [size_return]
            push eax
            mov eax, 44428886h
            push 62726842h
            xor dword ptr [esp], eax
            push 4450fe0eh
            xor dword ptr [esp], eax
            xor eax, eax
            push eax
            mov eax, handle
            push eax
            call dword ptr [GetFileSize]
            nop
            nop
        size_return:
            add esp, 12
            mov result, eax
        }
#endif
        Close(handle);
        return result;
    }
    return -1;
}

void* ZSysFileWin::Create(const char* path)
{
    char buffer[256];
    HANDLE handle = CreateFileA(
        path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (handle != INVALID_HANDLE_VALUE)
    {
        return handle;
    }
    DWORD error = GetLastError();
    FormatMessageA(
        FORMAT_MESSAGE_FROM_SYSTEM, 0, error, 0, buffer, sizeof(buffer), 0);
    return 0;
}

bool ZSysFileWin::StartTemp(const char* path)
{
    HANDLE file = CreateFileA(
        path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (file == INVALID_HANDLE_VALUE)
    {
        return false;
    }
    Close(file);
    return true;
}

bool ZSysFileWin::Exists(const char* path, bool flags)
{
    WIN32_FIND_DATA findData;
    if (!flags)
    {
        const char* relative = RemoveSysPath(path);
        IOFilesystem_t* pack = GetZipFile(relative);
        if (pack != 0 && pack->Exists(relative))
        {
            return true;
        }
    }

    HANDLE handle = FindFirstFileA(path, &findData);
    if (handle == INVALID_HANDLE_VALUE)
    {
        return false;
    }
    FindClose(handle);
    return true;
}

bool ZSysFileWin::WriteTo(void* handle, void* buffer, int size)
{
    DWORD bytesWritten;
    return ::WriteFile(handle, buffer, size, &bytesWritten, 0) ? true : false;
}

int ZSysFileWin::ReadFrom(void* handle, void* buffer, int size)
{
    DWORD bytesRead;
    if (!::ReadFile(handle, buffer, size, &bytesRead, 0))
    {
        char* message;
        GetLastError();
        FormatMessageA(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
                FORMAT_MESSAGE_IGNORE_INSERTS,
            0, GetLastError(), 0x400, reinterpret_cast<LPSTR>(&message), 0, 0);
        MessageBoxA(0, message, "Error", MB_TOPMOST | MB_ICONINFORMATION);
        LocalFree(message);
    }
    return bytesRead;
}

int ZSysFileWin::ReadFrom(void* handle, void* buffer, int size, int offset)
{
    return 0;
}

int ZSysFileWin::CD(const char* path)
{
    return SetCurrentDirectoryA(path);
}

void ZSysFileWin::MakeDir(const char* path)
{
    char directory[MAX_PATH];
    char error[1024];
    if (strlen(path) > MAX_PATH)
    {
        return;
    }
    strcpy(directory, path);
    char* separator;
    while ((separator = strchr(directory, '\\')) != 0)
    {
        *separator = '/';
    }
    if (!Exists(directory, false))
    {
        separator = strrchr(directory, '/');
        if (separator)
        {
            *separator = 0;
            MakeDir(directory);
            *separator = '/';
        }
        if (!CreateDirectoryA(directory, 0))
        {
            FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, 0, GetLastError(),
                           0, error, 256, 0);
        }
    }
}

int ZSysFileWin::Rename(const char* source, const char* destination)
{
    return MoveFileA(source, destination);
}

int ZSysFileWin::Copy(const char* source, const char* destination)
{
    return CopyFileA(source, destination, true);
}

bool ZSysFileWin::Delete(const char* path)
{
    return DeleteFileA(path) ? true : false;
}

int ZSysFileWin::Load(const char* path, void* buffer, int size, int offset, bool flags)
{
    if (!flags)
    {
        const char* relative = RemoveSysPath(path);
        IOFilesystem_t* pack = GetZipFile(relative);
        if (pack != 0)
        {
            int result = pack->Load(relative, buffer, size, offset);
            if (result != -1)
            {
                return result;
            }
        }
    }
    if (offset != 0)
    {
        FILE* file = fopen(path, "rb");
        if (file != 0)
        {
            fseek(file, offset, 0);
            int result = fread(buffer, 1, size, file);
            fclose(file);
            return result;
        }
    }
    else
    {
        void* handle = Open(path);
        if (handle != 0)
        {
            int result = ReadFrom(handle, buffer, size);
            Close(handle);
            return result;
        }
    }
    return -1;
}

void ZSysFileWin::Save(const char* path, void* buffer, int size, int chunk)
{
    void* first = Create(path);
    if (first == 0)
    {
        return;
    }

    if (chunk != 0 && size > chunk)
    {
        WriteTo(first, buffer, chunk);
        Close(first);
        char* cursor = static_cast<char*>(buffer) + chunk;
        int quotient = size / chunk;
        void* second = OpenForAppend(path);
        int count = quotient - 1;
        while (count)
        {
            WriteTo(second, cursor, chunk);
            cursor += chunk;
            --count;
        }
        int tail = size - quotient * chunk;
        if (tail != 0)
        {
            WriteTo(second, cursor, tail);
        }
        Close(second);
        return;
    }

    WriteTo(first, buffer, size);
    Close(first);
}

void ZSysFileWin::Append(const char* path, void* buffer, int size)
{
    void* handle = OpenForAppend(path);
    if (handle != 0)
    {
        WriteTo(handle, buffer, size);
        Close(handle);
    }
}

HMODULE ZSysFileWin::LoadLib(const char* path)
{
    // The Windows implementation increments the separator address even
    // when the input is a bare filename. Keep that arithmetic in 32 bits.
    const char* name = strrchr(path, '\\');
    if (!name)
    {
        name = reinterpret_cast<const char*>(reinterpret_cast<unsigned int>(path) - 1);
    }
    name = reinterpret_cast<const char*>(reinterpret_cast<unsigned int>(name) + 1);

    RefRun run;
    LoadedLibrary* library;
    if (m_libraries)
    {
        m_libraries->RunInitNxtRef(&run);
        while ((library = reinterpret_cast<LoadedLibrary*>(m_libraries->RunNxtRefPtr(&run))) != 0)
        {
            const char* fileName = library->name;
            if (!stricmp(fileName, name))
            {
                ++library->references;
                return library->module;
            }
        }
    }

    HMODULE module = LoadLibraryA(path);
    char* copy = new char[strlen(name) + 1];
    strcpy(copy, name);
    library = reinterpret_cast<LoadedLibrary*>(
        m_libraries->Add(reinterpret_cast<unsigned int>(copy)) - 1);
    library->module = module;
    library->references = 1;
    library->first = 0;
    library->second = 0;
    return module;
}

bool ZSysFileWin::FreeLib(HMODULE module)
{
    if (m_libraries)
    {
        RefRun run;
        m_libraries->RunInitNxtRef(&run);
        LoadedLibrary* library;
        while ((library = reinterpret_cast<LoadedLibrary*>(m_libraries->RunNxtRefPtr(&run))) != 0)
        {
            if (module == library->module)
            {
                if (--library->references == 0)
                {
                    library->Release();
                    m_libraries->RunDelRef(&run);
                    FreeLibrary(module);
                    return true;
                }
                return false;
            }
        }
    }
    return false;
}

unsigned int ZSysFileWin::GetFilePos(void* file, int table, unsigned long address)
{
    FILE* stream = static_cast<FILE*>(file);
    unsigned int name;
    unsigned int start;
    unsigned int size;
    unsigned int offset;

    while (true)
    {
        fseek(stream, table, SEEK_SET);
        fread(&name, 1, sizeof(name), stream);
        if (!name)
            return 0;
        fseek(stream, table + offsetof(IMAGE_SECTION_HEADER, VirtualAddress), SEEK_SET);
        fread(&start, 1, sizeof(start), stream);
        fread(&size, 1, sizeof(size), stream);
        fread(&offset, 1, sizeof(offset), stream);
        if (address >= start && address < start + size)
            return offset - start + address;
        table += sizeof(IMAGE_SECTION_HEADER);
    }
}

void ZSysFileWin::GetDllExports(const char* path, CHUNK* first, CHUNK* second)
{
    LoadDllExports(path, first, second);
}

void ZSysFileWin::LoadDllExports(const char* path, CHUNK* first, CHUNK* second)
{
    MYSTR file;
    if (!strchr(path, '\\'))
        file = g_pSysInterface->m_executableDirectory + "\\" + path;
    else
        file = path;

    FILE* stream = fopen(file, "rb");
    unsigned int header;
    unsigned int signature;
    fseek(stream, offsetof(IMAGE_DOS_HEADER, e_lfanew), SEEK_SET);
    fread(&header, 1, sizeof(header), stream);
    fseek(stream, header, SEEK_SET);
    fread(&signature, 1, sizeof(signature), stream);
    if (signature == IMAGE_NT_SIGNATURE)
    {
        unsigned short optionalSize;
        fseek(stream, header + offsetof(IMAGE_NT_HEADERS, FileHeader.SizeOfOptionalHeader), SEEK_SET);
        fread(&optionalSize, 1, sizeof(optionalSize), stream);
        header += offsetof(IMAGE_NT_HEADERS, OptionalHeader);
        fseek(stream, header + offsetof(IMAGE_OPTIONAL_HEADER, DataDirectory), SEEK_SET);
        unsigned int exports;
        unsigned int size;
        fread(&exports, 1, sizeof(exports), stream);
        if (!exports)
            exit(0);
        fread(&size, 1, sizeof(size), stream);
        int table = header + optionalSize;
        exports = GetFilePos(stream, table, exports);

        unsigned int names;
        unsigned int offsets;
        fseek(stream, exports + offsetof(IMAGE_EXPORT_DIRECTORY, NumberOfNames), SEEK_SET);
        fread(&names, 1, sizeof(names), stream);
        fseek(stream, exports + offsetof(IMAGE_EXPORT_DIRECTORY, AddressOfNames), SEEK_SET);
        fread(&offsets, 1, sizeof(offsets), stream);
        offsets = GetFilePos(stream, table, offsets);

        const char* info = "_ClassInfo";
        const char* function = "_ExpFunc";
        int infoLength = strlen(info);
        int functionLength = strlen(function);
        for (unsigned int i = 0; i < names; ++i)
        {
            unsigned int offset;
            fseek(stream, offsets + i * sizeof(offset), SEEK_SET);
            fread(&offset, 1, sizeof(offset), stream);
            offset = GetFilePos(stream, table, offset);
            fseek(stream, offset, SEEK_SET);
            char name[100 * 1024];
            fscanf(stream, "%s", name);
            char* at = strchr(name, '@');
            if (at && at - name > infoLength && !memcmp(at - strlen(info), info, infoLength))
                first->Add(name);
            else if (second && name[0] != '?')
            {
                int length = strlen(name);
                if (functionLength <= length &&
                    !strcmp(name + (length - functionLength), function))
                    second->Add(name);
            }
        }
    }
    fclose(stream);
}

__int64 ZSysFileWin::GetCurrentFileTime()
{
    __int64 result;
    GetSystemTimeAsFileTime(reinterpret_cast<FILETIME*>(&result));
    return result;
}

bool ZSysFileWin::FileTimeToSysTime(FILETIME fileTime, SSystemTime* systemTime)
{
    FileTimeToLocalFileTime(&fileTime, &g_localFileTime);
    return FileTimeToSystemTime(&g_localFileTime, systemTime) ? true : false;
}

static inline void BuildSaveDirectory(ZSysFileWin* files, char* directory)
{
    strcpy(directory, g_pSysInterface->m_projectPath);
    strcat(directory, "Savegame\\");
    files->MakeDir(directory);
}

static inline void BuildSavePaths(ZSysFileWin* files, const char* name, char* directory, char* file)
{
    BuildSaveDirectory(files, directory);
    strcat(directory, name);
    files->MakeDir(directory);
    strcpy(file, directory);
    strcat(file, "\\");
    strcat(file, "savedata.bin");
}

int ZSysFileWin::CreateSaveGame(unsigned int, unsigned int, const char* name, const void* data, unsigned int size)
{
    char directory[MAX_PATH];
    char file[MAX_PATH];
    BuildSavePaths(this, name, directory, file);
    Save(file, const_cast<void*>(data), size, 0);
    return 0;
}

int ZSysFileWin::IsValid(unsigned int port, unsigned int slot)
{
    return (port | slot) == 0;
}

void ZSysFileWin::EnumSaveGames(unsigned int, unsigned int, STRREFTAB* names)
{
    char directory[MAX_PATH];
    BuildSaveDirectory(this, directory);
    strcat(directory, "*");
    WIN32_FIND_DATAA entry;
    HANDLE search = FindFirstFileA(directory, &entry);
    if (search != INVALID_HANDLE_VALUE)
    {
        do
        {
            const char* name = entry.cFileName;
            if (!(name[0] == '.' && (!name[1] || (name[1] == '.' && !name[2]))))
                names->AddStr(name);
        } while (FindNextFileA(search, &entry));
        FindClose(search);
    }
}

int ZSysFileWin::LoadSaveGame(unsigned int, unsigned int, const char* name, void*, unsigned int)
{
    char directory[MAX_PATH];
    char file[MAX_PATH];
    BuildSavePaths(this, name, directory, file);
    // The Windows implementation only queries the size and leaves the buffer untouched.
    GetSize(file, false);
    return 0;
}

int ZSysFileWin::SaveGameSize(unsigned int, unsigned int, const char* name, unsigned int* size)
{
    char directory[MAX_PATH];
    char file[MAX_PATH];
    BuildSavePaths(this, name, directory, file);
    *size = GetSize(file, false);
    return 0;
}

int ZSysFileWin::DeleteSaveGame(unsigned int, unsigned int, const char* name)
{
    char directory[MAX_PATH];
    char file[MAX_PATH];
    BuildSavePaths(this, name, directory, file);
    Delete(file);
    RemoveDirectoryA(directory);
    return 0;
}

int ZSysFileWin::GetStatus(int, int, int*)
{
    return 0;
}

int ZSysFileWin::GetNumSlots(int) const
{
    return 0;
}

bool ZSysFileWin::Format(int, int)
{
    return true;
}

bool ZSysFileWin::McFileExists(unsigned int, unsigned int, const char*) const
{
    return false;
}

bool ZSysFileWin::MakeDir(int, int, const char*)
{
    return false;
}

unsigned __int64 ZSysFileWin::GetFreeDiskSpace(const char* directory)
{
    ULARGE_INTEGER available;
    ULARGE_INTEGER total;
    ULARGE_INTEGER freeBytes;
    if (GetDiskFreeSpaceExA(directory, &available, &total, &freeBytes))
        return available.QuadPart;
    return 0;
}
