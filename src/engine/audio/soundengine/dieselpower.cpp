#include "engine/audio/soundengine/dieselpower.h"
#include <windows.h>
#include <stdlib.h>
#include <string.h>

// The pointer catch descriptor names CDPException. Its method names are provisional.
class CDPException
{
public:
    virtual const char* Message();
    virtual int Status();
};

typedef CDieselPowerEngine* (__cdecl *DieselFactory)(int, int, int, float, void*, bool, int, int, char*);

// The two groupings reproduce the Windows static layout. The field names are provisional.
struct DieselPowerState
{
    HMODULE module;
    int status;
    CDieselPowerEngine* engine;
    bool gotVersion;
    int level, api, revision;
    int requiredLevel, requiredInterface, requiredRevision;
    DieselFactory factory;
};

struct DieselPowerText
{
    char message[256];
    char version[64];
};

static DieselPowerText s_text;
static DieselPowerState s_state;
static char s_required[] = "DieselPower Level One, v.1.2.4.";

static bool CheckDieselVersion();

CDieselPowerEngine* __cdecl OpenDieselPower(int a, int b, int c, float d, void* window,
                                           bool e, int f, int g)
{
    if (s_state.module && s_state.factory && s_state.engine)
        return s_state.engine;
    if (!s_state.module)
        s_state.module = LoadLibraryA("DieselPowerImplementation.dll");
    if (s_state.module)
    {
        if (!s_state.factory)
        {
            s_state.factory = reinterpret_cast<DieselFactory>(GetProcAddress(s_state.module, MAKEINTRESOURCEA(1)));
            if (!s_state.factory)
            {
                s_state.status = -8;
                strcpy(s_text.message, "Error getting the factory function from DieselPowerImplementation.dll");
                FreeLibrary(s_state.module);
                s_state.module = 0;
                return 0;
            }
        }
        // A call with all arguments zero requests only the version string.
        if ((!a && !b && !c && d == 0.0f && !window && !e && !f && !g && s_state.factory) || !s_state.gotVersion)
        {
            s_state.engine = s_state.factory(0, 0, 0, 0.0f, 0, false, 0, 0, s_text.version);
            s_state.gotVersion = true;
            if (!a && !b && !c && d == 0.0f && !window && !e && !f && !g)
            {
                s_state.status = 0;
                strcpy(s_text.message, "DieselPower DLL version successfully acquired.");
                return 0;
            }
        }
        bool valid = CheckDieselVersion();
        if (!valid)
        {
            if (s_state.level != s_state.requiredLevel)
            {
                s_state.status = -14;
                strcpy(s_text.message, "The found DieselPower DLL has a different LEVEL version!");
                return 0;
            }
            if (s_state.api != s_state.requiredInterface)
            {
                if (s_state.api > s_state.requiredInterface)
                {
                    s_state.status = -12;
                    strcpy(s_text.message, "The DieselPower Level One DLL has a HIGHER INTERFACE version!");
                    return 0;
                }
                if (s_state.api < s_state.requiredInterface)
                {
                    s_state.status = -13;
                    strcpy(s_text.message, "The DieselPower Level One DLL has a LOWER INTERFACE version!");
                    return 0;
                }
            }
            s_state.status = -14;
            strcpy(s_text.message, "The found DieselPower DLL has a different LEVEL version!");
            return 0;
        }
        try
        {
            // Argument seven participates in the query check only.
            s_state.engine = s_state.factory(a, b, c, d, window, e, g, 0, 0);
            s_state.status = 0;
            strcpy(s_text.message, "DieselPower succesfully loaded, created and initialized.");
            return s_state.engine;
        }
        catch (CDPException* error)
        {
            s_state.status = error->Status();
            strcpy(s_text.message, error->Message());
            s_state.engine = 0;
            return 0;
        }
    }

    s_text.version[0] = 'v';
    s_text.version[1] = '.';
    s_text.version[2] = '0';
    s_text.version[3] = '.';
    s_text.version[4] = '0';
    s_text.version[5] = '.';
    s_text.version[6] = '0';
    s_text.version[7] = '.';
    CheckDieselVersion();
    s_state.status = -11;
    strcpy(s_text.message, "Error loading DieselPowerImplementation.dll - file not found.");
    s_state.module = 0;
    return 0;
}

int __cdecl CloseDieselPower(CDieselPowerEngine* engine)
{
    if (!s_state.module)
    {
        s_state.status = -3;
        strcpy(s_text.message, "DieselPower Level One DLL is not loaded.");
        return -1;
    }
    if (engine && s_state.engine == engine)
    {
        Sleep(1000);
        if (s_state.engine)
            delete s_state.engine;
        s_state.engine = 0;
        if (s_state.module)
        {
            s_state.factory = 0;
            s_state.gotVersion = false;
            if (!FreeLibrary(s_state.module))
            {
                s_state.status = -8;
                strcpy(s_text.message, "Problem releasing the DieselPower Level One DLL");
                return -1;
            }
        }
        s_state.module = 0;
        s_state.gotVersion = false;
        s_state.status = 0;
        strcpy(s_text.message, "Unloaded the DieselPower Level One DLL succesfully.");
        return 0;
    }
    s_state.status = -9;
    if (!engine)
    {
        if (s_state.factory && !s_state.engine)
        {
            s_state.factory = 0;
            s_state.gotVersion = false;
            if (!FreeLibrary(s_state.module))
            {
                s_state.status = -8;
                strcpy(s_text.message, "Problem releasing the DieselPower Level One DLL");
            }
        }
        else
            strcpy(s_text.message, "NULL pointer specified!");
    }
    else
        strcpy(s_text.message, "Invalid pointer specified: Mismatch between the given pointer and the DieselPower mother object pointer.");
    return -1;
}

int __cdecl DieselStatus()
{
    return s_state.status;
}

const char* __cdecl DieselMessage()
{
    return s_text.message;
}

static inline int ReadComponent(const char* version, int& i)
{
    ++i;
    char text[5];
    int len = 0;
    // The DLL contract assumes at most four characters per field.
    while (version[i] != '.')
    {
        if (len < 4)
            text[len++] = version[i++];
    }
    text[len] = 0;
    char* end = &text[len];
    return strtol(text, &end, 10);
}

static inline void ParseDieselVersion(const char* version, int& revision, int& api, int& level, bool initialize)
{
    int part = 0;
    int i = 0;
    if (initialize)
    {
        level = 0;
        api = 0;
        revision = 0;
    }
    while (part != 4)
    {
        if (version[i] == '.')
            ++part;
        if (part == 1)
        {
            level = ReadComponent(version, i);
            continue;
        }
        if (part == 2)
        {
            api = ReadComponent(version, i);
            continue;
        }
        if (part == 3)
        {
            revision = ReadComponent(version, i);
            continue;
        }
        ++i;
    }
}

static bool CheckDieselVersion()
{
    int level, api, revision;
    ParseDieselVersion(s_text.version, revision, api, level, true);
    int targetLevel, targetApi, targetRevision;
    ParseDieselVersion(s_required, targetRevision, targetApi, targetLevel, false);
    s_state.level = level;
    s_state.api = api;
    s_state.revision = revision;
    s_state.requiredLevel = targetLevel;
    s_state.requiredInterface = targetApi;
    s_state.requiredRevision = targetRevision;
    if (level != targetLevel)
        return false;
    if (api != targetApi)
        return false;
    return true;
}
