#define STRICT
#include <windows.h>
#include "engine/system/module_new.h"
#include "NifRegistry.h"

NifRegistry::NifRegistry(bool create)
{
    m_key = 0;
    m_create = create;
}

NifRegistry::~NifRegistry()
{
    if (m_key)
        RegCloseKey(m_key);
}

inline long NifRegistry::OpenKey(const char* path)
{
    LONG status;
    if (m_create)
    {
        DWORD disposition;
        status = RegCreateKeyExA(HKEY_LOCAL_MACHINE, path, 0, 0, REG_OPTION_NON_VOLATILE,
            KEY_ALL_ACCESS, 0, &m_key, &disposition);
    }
    else
        status = RegOpenKeyExA(HKEY_LOCAL_MACHINE, path, 0, KEY_ALL_ACCESS, &m_key);
    return status;
}

bool NifRegistry::Open(const char* name)
{
    const char* prefix = "SOFTWARE\\";
    char* path = new char[strlen(name) + strlen(prefix) + 1];
    strcpy(path, prefix);
    strcat(path, name);
    LONG status = OpenKey(path);
    delete[] path;
    if (status != ERROR_SUCCESS)
        return false;
    return true;
}

bool NifRegistry::GetString(const char* name, char* result)
{
    DWORD type = REG_SZ;
    DWORD size;
    if (RegQueryValueExA(m_key, name, 0, &type, 0, &size) != ERROR_SUCCESS)
        return false;
    bool success = RegQueryValueExA(m_key, name, 0, &type,
        reinterpret_cast<BYTE*>(result), &size) == ERROR_SUCCESS;
    return success;
}
