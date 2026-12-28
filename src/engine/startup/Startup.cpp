#include <windows.h>

bool FUN_00401040();
bool FUN_00401120();
bool __fastcall FindStreamsFile(char* path);

bool FUN_00401000()
{
    SetErrorMode(1);
    while (!FUN_00401040())
    {
        if (!FUN_00401120())
        {
            SetErrorMode(0);
            return false;
        }
    }
    SetErrorMode(0);
    return true;
}

bool FUN_00401040()
{
    return true;
}

bool FUN_00401046()
{
    char drives[256];
    unsigned int length = GetLogicalDriveStringsA(sizeof(drives), drives);
    for (unsigned int index = 0; index < length;)
    {
        char* drive = drives + index;
        if (GetDriveTypeA(drive) == DRIVE_CDROM && FindStreamsFile(drive))
        {
            return true;
        }
        index += strlen(drive) + 1;
    }
    return true;
}

bool __fastcall FindStreamsFile(char* path)
{
    char file[256];
    strcpy(file, path);
    strcat(file, "streams.wav");
    WIN32_FIND_DATAA data;
    if (FindFirstFileA(file, &data) == INVALID_HANDLE_VALUE)
        return false;
    return true;
}

bool FUN_00401120()
{
    if (MessageBoxA(0, "Please insert Hitman2 CD in any drive", "Missing CD", 5) == 2)
    {
        return false;
    }
    return true;
}
