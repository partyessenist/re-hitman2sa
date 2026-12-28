#include "engine/zstdlib/zstring.h"
#include <windows.h>
#include <string.h>

const char* g_installDirectoryError =
    "Hitman 2 does not have the required access to its installation directory.\n"
    "Please make sure you have write permissions to %s\n\n(%s)";

MYSTR __fastcall GetInstallDirectory()
{
    char path[1024];
    DWORD type;
    HKEY key;
    strcpy(path, ".");
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE", 0, KEY_READ, &key) == ERROR_SUCCESS &&
        RegOpenKeyExA(key, "Eidos Interactive", 0, KEY_READ, &key) == ERROR_SUCCESS &&
        RegOpenKeyExA(key, "Hitman 2", 0, KEY_READ, &key) == ERROR_SUCCESS)
    {
        type = REG_SZ;
        DWORD size = sizeof(path);
        RegQueryValueExA(key, "InstallDir", 0, &type, (BYTE*)path, &size);
    }
    return path;
}

bool CheckInstallDirectory()
{
    MYSTR path = GetInstallDirectory();
    if (!path.Length())
        return false;
    MYSTR filename = path + "\\writetest";
    for (;;)
    {
        HANDLE file = CreateFileA(filename, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ,
                                  0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, 0);
        DWORD written;
        // A shared Win32 status keeps the two checks and error paths distinct.
        BOOL status;
        const char* text = "WriteTest";
        if (file == INVALID_HANDLE_VALUE)
            goto failed;
        status = WriteFile(file, text, strlen(text), &written, 0);
        if (!status)
            goto failed;
        status = CloseHandle(file);
        if (!status)
            goto failed;
        DeleteFileA(filename);
        return true;

failed:
        DWORD error = GetLastError();
        if (file != INVALID_HANDLE_VALUE)
            CloseHandle(file);
        DeleteFileA(filename);

        char* description = 0;
        FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
                       FORMAT_MESSAGE_IGNORE_INSERTS, 0, error, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                       (LPSTR)&description, 0, 0);
        char* end = description + strlen(description) - 1;
        while (*end == '\n' || *end == '\r')
            *end-- = 0;

        char message[1024];
        wsprintfA(message, g_installDirectoryError, path.operator char*(), description);
        LocalFree(description);
        switch (MessageBoxA(0, message, "Hitman 2", MB_ABORTRETRYIGNORE | MB_ICONERROR))
        {
        case IDABORT:
            return false;
        case IDRETRY:
            continue;
        case IDIGNORE:
            return true;
        default:
            return false;
        }
    }
}
