#include "sysinterface.h"
#include "engine/system/sysinterface_random.h"
#include "sysinput.h"
#include "sysfile.h"
#include "syscom.h"
#include "engine/zstdlib/strreftab.h"
#include "sysmemnew.h"
#include "actions.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/offsetalloc.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/console.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savetables.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <malloc.h>

inline CConsole* ZSysInterface::GetConsole()
{
    return m_console;
}

ZSysInterface::ZSysInterface(HINSTANCE__*)
{
    m_stringAllocator = 0;
    m_stringBuffer = 0;
    m_seedSet = false;
    g_pSysInterface = this;
    m_loadGameSlot = 0;
    m_refsLocked = false;
    m_stitchEnabled = true;
    m_ambientColor = 0;
    m_backColor = 0;
    m_closeRequested = false;
    m_unknown_0055 = false;
    m_timeMultiplier = 1.0f;
    m_activationCount = 0;
    m_alwaysPack = false;
    m_disableConfig = false;
    m_wheelUnitsPerStep = 0;
    m_displaySettingsChanged = false;
    m_fullscreen = false;
    m_colorBits = 0;
    m_textureMip = 0;
    m_lod = 1;
    m_shadowDetail = 2;
    m_disableOptions = false;
    m_displayMemory = false;
    m_displayTimeBar = false;
    m_enableDebugOptions = false;
    m_blood = true;
    m_pathfinderInfo = false;
    m_enableScriptRTC = false;
    m_useGameController = false;
    m_useDirectInputMouse = false;
    m_useDirectInputKeyboard = false;
    m_enableP5 = false;
    m_enableCheats = false;
    m_heroControlMode = -1;
    m_console = 0;
    m_debug = 0;
    m_disableLight = false;
    m_tickRate = 0;
    m_valueA = 0;
    m_valueB = 0;
    m_inputLists = InputLists;
    m_debugInputMode = false;
    m_options = new CCom;
    m_currentRender = 0;
    m_progressBar[0] = 0.125f;
    m_progressBar[1] = 0.48f;
    m_progressBar[2] = 0.75f;
    m_progressBar[3] = 0.04f;
    m_configuration = 0;
    m_movementRate = 60.0f;
    m_timeAdjustment = TIMETYPE();
    m_frameDelta = 0;
    m_displayDelta = 0;
    m_value = 0;
    m_time = TIMETYPE();
    m_previousTime = TIMETYPE();
    m_movementRate = 60.0f;
    m_renderPasses = 1;
    m_streamFile = "streams.wav";
}

ZSysInterface::~ZSysInterface()
{
    delete m_console;
    if (m_stringBuffer)
        delete[] m_stringBuffer;
    m_stringBuffer = 0;
    if (m_stringAllocator)
        delete m_stringAllocator;
    m_stringAllocator = 0;
    if (m_options)
        delete m_options;
}

int __cdecl ZSysInterface::Vsprintf(char* buffer, const char* format, char* args)
{
    return vsprintf(buffer, format, args);
}

ZSysInterface* ZSysInterface::BeforeFormat()
{
    return this;
}

void ZSysInterface::Save(ZSaveGame* save)
{
    save->SetBufferNr(ST_SYSIF);
    *save << m_clockSeconds;
    *save << m_elapsedSeconds;
    *save << m_time;
    *save << m_value;
    *save << m_previousTime;
    *save << m_lastKeyClear;
    *save << m_actTime;
    *save << m_displayDelta;
    *save << m_eventTime;
    *save << m_renderPasses;
    *save << m_frameTime;
    *save << m_preFrameTime;
    *save << m_frameDelta;
    *save << m_timeAdjustment;
    *save << m_tickRate;
    *save << m_seed;
    *save << m_seedSet;
}

void ZSysInterface::Load(ZLoadGame* load)
{
    load->SetBufferNr(ST_SYSIF);
    *load >> m_clockSeconds;
    *load >> m_elapsedSeconds;
    *load >> m_time;
    *load >> m_value;
    *load >> m_previousTime;
    *load >> m_lastKeyClear;
    *load >> m_actTime;
    *load >> m_displayDelta;
    *load >> m_eventTime;
    *load >> m_renderPasses;
    *load >> m_frameTime;
    *load >> m_preFrameTime;
    *load >> m_frameDelta;
    *load >> m_timeAdjustment;
    *load >> m_tickRate;
    *load >> m_seed;
    *load >> m_seedSet;
}

void ZSysInterface::LockRefs()
{
    m_refsLocked = true;
}

void ZSysInterface::UnlockRefs()
{
    m_refsLocked = false;
}

void ZSysInterface::InitActionMap()
{
    FreeActionMap();
    m_actions = new ZInputActions;
}

void ZSysInterface::FreeActionMap()
{
    if (m_actions)
    {
        delete m_actions;
        m_actions = 0;
    }
}

enum { STRING_BUFFER_SIZE = 0xa000 };

char* ZSysInterface::AllocString(unsigned short length)
{
    if (!m_stringBuffer)
    {
        m_stringBuffer = new char[STRING_BUFFER_SIZE];
        memset(m_stringBuffer, 0, STRING_BUFFER_SIZE);
        m_stringAllocator = new ZOffsetAlloc(0, STRING_BUFFER_SIZE, 0x800);
    }
    unsigned short size = (length + 4) & 0xfffe;
    int offset = m_stringAllocator->Alloc(size, true);
    if (offset < 0)
        ModuleDebugBreak();
    char* start = m_stringBuffer + offset;
    start[size - 1] = 'Z';
    *reinterpret_cast<unsigned short*>(start) = size;
    return start + 2;
}

void ZSysInterface::FreeString(const char* string)
{
    if (!m_stringBuffer)
        ModuleDebugBreak();
    const char* start = string - 2;
    unsigned short size = *reinterpret_cast<const unsigned short*>(start);
    if (start < m_stringBuffer || start + size > m_stringBuffer + STRING_BUFFER_SIZE)
        ModuleDebugBreak();
    if (start[size - 1] != 'Z')
        ModuleDebugBreak();
    m_stringAllocator->Free(start - m_stringBuffer, size);
}

MYSTR ZSysInterface::StreamFile() const
{
    return m_streamFile;
}

MYSTR ZSysInterface::ProjectPath() const
{
    return m_projectPath;
}

MYSTR ZSysInterface::WorldPath() const
{
    return m_projectPath + "Worlds";
}

MYSTR ZSysInterface::DataPath() const
{
    return m_projectPath + "Data";
}

MYSTR ZSysInterface::ScenesPath() const
{
    return m_projectPath + "SCENES";
}

MYSTR ZSysInterface::MastersPath() const
{
    return m_projectPath + "Masters";
}

MYSTR ZSysInterface::SoundsPath() const
{
    return m_projectPath + "Sounds";
}

MYSTR ZSysInterface::LocalePath() const
{
    char* locale = 0;
    if (GetOption("Locale", &locale))
        return m_projectPath + "Locale\\" + locale;
    return m_projectPath + "Locale";
}

MYSTR ZSysInterface::SaveGamePath() const
{
    return m_projectPath + "Save";
}

MYSTR ZSysInterface::ProjectName() const
{
    char* path = strrchr(m_projectPath, ':');
    if (!path)
        return "";
    path = strchr(path, '\\');
    if (!path)
        return "";
    MYSTR name(path + 1);
    char* end = strchr(name, '\\');
    if (!end)
        return "";
    *end = 0;
    return name;
}

MYSTR ZSysInterface::DatabasePath() const
{
    MYSTR project;
    project = ProjectName();
    if (!project.Length())
        return project;
    MYSTR database;
    database = "P:\\";
    database += project;
    return database;
}

MYSTR ZSysInterface::TexturePath() const
{
    MYSTR texture("P:\\");
    texture += ProjectName();
    texture += "\\TextureMaps";
    return texture;
}

MYSTR ZSysInterface::CorrectSceneFileName(const char* filename)
{
    if (!*filename)
        return "";
    MYSTR path(filename);
    if (!strchr(path, ':'))
        path = ScenesPath() + "\\" + filename;
    return path;
}

int __cdecl ZSysInterface::SPrintF(char* buffer, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    int result = vsprintf(buffer, format, args);
    va_end(args);
    return result;
}

void ZSysInterface::SetCmdLine(const char* commandLine)
{
    m_cmdLine = commandLine;
}

void ZSysInterface::SRand(int seed, char* file, int line)
{
    m_seedSet = true;
    m_seed = seed;
}

int ZSysInterface::Rand(char* file, int line)
{
    return NextRand();
}

float ZSysInterface::FRand(char* file, int line)
{
    return RandFraction(this, file, line);
}

float ZSysInterface::FRand1(char* file, int line)
{
    return (Rand(file, line) - 16384.0f) * (1.0f / 16384.0f);
}

void ZSysInterface::RegisterCommand(CConsoleCommand* command)
{
    if (GetConsole())
        GetConsole()->RegisterCommand(command);
}

void ZSysInterface::UnregisterCommand(CConsoleCommand* command)
{
    if (command && GetConsole())
        GetConsole()->UnregisterCommand(command);
}

void ZSysInterface::ExecuteCommand(const char* value)
{
    if (GetConsole())
        GetConsole()->ExecuteCommand(value);
}

void ZSysInterface::NormalizePath(MYSTR* path)
{
    char* text = *path;
    unsigned int length = strlen(text);
    if (length)
    {
        for (unsigned int i = 0; i != length; ++i)
            if (text[i] == '/')
                text[i] = '\\';
        if (text[length - 1] != '\\')
            *path += "\\";
    }
}

void ZSysInterface::SetOption(const char* name, const char* value)
{
    m_options->SetVal(name, value, CCOM_TYPE_STRING);
}

bool ZSysInterface::GetOption(const char* name, char** value) const
{
    char* option = m_options->GetVal(name);
    if (value)
        *value = option;
    return option ? true : false;
}

void ZSysInterface::RemoveOption(const char* name)
{
    m_options->RemoveVal(name, 0);
}

void ZSysInterface::ParseOptions()
{
    char* value;
    if (g_pSysInterface->GetOption("EnableCheats", &value))
        m_enableCheats = true;
    if (g_pSysInterface->GetOption("ConfigFile", &value))
        m_configFile = value;
    if (g_pSysInterface->GetOption("DefaultScene", &value))
    {
        int length = strlen(value);
        if (value[0] == '"' && value[length - 1] == '"')
        {
            m_defaultScene = value + 1;
            m_defaultScene[length - 2] = 0;
        }
        else
            m_defaultScene = value;
    }
    if (g_pSysInterface->GetOption("EnableConsole", &value))
        m_console = new CConsole;
    if (g_pSysInterface->GetOption("EnableDebugOptions", &value))
    {
        m_enableDebugOptions = true;
        m_debug = 1.0f;
    }
    if (g_pSysInterface->GetOption("DisableLight", &value))
        m_disableLight = true;
    if (g_pSysInterface->GetOption("DisableConfig", &value))
        m_disableConfig = true;
    if (g_pSysInterface->GetOption("DisplayMemory", &value))
        m_displayMemory = true;
    if (g_pSysInterface->GetOption("HeroControlMode", &value))
        m_heroControlMode = atol(value);
    if (g_pSysInterface->GetOption("GamepadMode", &value))
        g_pSysInput->m_gamepadFlags |= 1;
    if (g_pSysInterface->GetOption("StreamFile", &value))
        m_streamFile = value;
    if (g_pSysInterface->GetOption("LocaleFile", &value))
        m_localeFile = value;
    if (g_pSysInterface->GetOption("MasterProject", &value))
        m_masterProject = value;
    if (g_pSysInterface->GetOption("NoBlood", &value))
        m_blood = false;
    if (g_pSysInterface->GetOption("ProjectFile", &value))
    {
        m_defaultScene = "";
        m_projectFile = value;
        if (m_projectFile[0] == '"' && strchr(m_projectFile, '"'))
        {
            char* file = static_cast<char*>(_alloca(m_projectFile.Length()));
            strcpy(file, static_cast<char*>(m_projectFile) + 1);
            *strchr(file, '"') = 0;
            m_projectFile = file;
        }
    }
    if (g_pSysInterface->GetOption("ProjectPath", &value))
    {
        m_projectPath = value;
        NormalizePath(&m_projectPath);
        m_projectPath += "Final\\";
    }
    if (g_pSysInterface->GetOption("RawProjectPath", &value))
    {
        m_projectPath = value;
        NormalizePath(&m_projectPath);
    }
    if (g_pSysInterface->GetOption("LevelOfDetail", &value))
    {
        m_lod = atoi(value);
        if (m_lod < 0)
            m_lod = 0;
        if (m_lod > 2)
            m_lod = 2;
    }
    if (g_pSysInterface->GetOption("ShowGeomMem", &value))
        g_pSysMem->m_showGeomMem = true;
    if (g_pSysInterface->GetOption("ScriptDebugPrint", &value))
        m_scriptDebugPrint = true;
}

static unsigned char __fastcall IsSpace(char value)
{
    if (value == ' ')
    {
        return true;
    }
    if (value == '\t')
    {
        return true;
    }
    if (value == '\r')
    {
        return true;
    }
    return value == '\n' ? '\1' : '\0';
}

static const char* __fastcall CopyName(char* destination, const char* source)
{
    while (IsSpace(*source) != 0)
    {
        ++source;
    }
    while (*source != '\0' && IsSpace(*source) == 0)
    {
        *destination = *source;
        ++destination;
        ++source;
    }
    *destination = '\0';
    return source;
}

static const char* __fastcall CopyArgs(char* destination, const char* source)
{
    while (IsSpace(*source) != 0)
    {
        ++source;
    }
    while (*source != '\0')
    {
        *destination = *source;
        ++destination;
        ++source;
    }
    *destination = '\0';
    return source;
}

static void __fastcall RemoveTrailingSpaces(char* text)
{
    // Both versions start at the terminator, so ordinary trailing spaces remain.
    char* end = text + strlen(text);
    while (end != text && IsSpace(*end) != 0)
    {
        *end = '\0';
        --end;
    }
}

void ZSysInterface::ParseOptionLine(const char* line, char* name, char* args)
{
    char buffer[512];
    if (strlen(line) <= sizeof(buffer) - 2)
    {
        strcpy(buffer, line);
        char* sep = strchr(buffer, '=');
        if (sep)
            *sep = ' ';
        const char* rest = CopyName(name, buffer);
        CopyArgs(args, rest);
        RemoveTrailingSpaces(args);
    }
}

static inline void ApplyOptionLine(ZSysInterface* system, const char* line)
{
    char name[512], args[512];
    system->ParseOptionLine(line, name, args);
    if (!stricmp(name, "ConsoleCmd"))
    {
        system->m_consoleCommands += args;
        system->m_consoleCommands += "\n";
    }
    system->SetOption(name, args);
}

bool ZSysInterface::ReadIniFile(const char* filename)
{
    MYSTR commandLine(filename);
    char* current = commandLine;
    char* path = current;
    STRREFTAB arguments(8, 0);
    while (*current)
    {
        if (*current == '@')
        {
            path = current + 1;
            if (*path == '"')
            {
                ++path;
                char* end = strchr(path, '"');
                *end = 0;
                current = end + 1;
            }
            else
            {
                char* end = strchr(path, ' ');
                if (!end)
                {
                    *current = 0;
                    break;
                }
                *end = 0;
                current = end + 1;
            }
        }
        else
        {
            char* end = strchr(current, ' ');
            if (end)
                *end = 0;
            arguments.AddStr(current);
            if (!end)
            {
                *current = 0;
                break;
            }
            current = end + 1;
        }
    }

    m_iniFile = path;
    int size = g_pSysFile->GetSize(path, false);
    if (size < 1)
    {
        g_pSysCom->UPrintFAlways("Unable to find %s", path);
        return false;
    }
    char* buffer = new char[size + 2];
    if (g_pSysFile->Load(path, buffer, size, 0, false) != size)
    {
        delete[] buffer;
        return false;
    }

    buffer[size] = 0;
    current = buffer;
    while (*current)
    {
        while (*current && (*current == '\r' || *current == '\n'))
            ++current;
        char* cr = strchr(current, '\r');
        char* lf = strchr(current, '\n');
        if (!cr)
            cr = strchr(current, 0);
        if (current[0] != '/' && current[1] != '/')
        {
            char oldCR, oldLF;
            if (cr)
            {
                oldCR = *cr;
                *cr = 0;
            }
            if (lf)
            {
                oldLF = *lf;
                *lf = 0;
            }
            ApplyOptionLine(this, current);
            if (cr)
                *cr = oldCR;
            if (lf)
                *lf = oldLF;
        }
        current = cr;
    }

    RefRun run;
    arguments.RunInitNxtRef(&run);
    char* option = reinterpret_cast<char*>(arguments.RunNxtRef(&run));
    while (run._RunPtr)
    {
        ApplyOptionLine(this, option);
        option = reinterpret_cast<char*>(arguments.RunNxtRef(&run));
    }
    delete[] buffer;
    return true;
}

void ZSysInterface::SetProgressBarRect(float x, float y, float width, float height)
{
    m_progressBar[0] = x;
    m_progressBar[1] = y;
    m_progressBar[2] = width;
    m_progressBar[3] = height;
}

void ZSysInterface::InitializeScripts()
{
}

void ZSysInterface::LoadConfiguration()
{
}

CConfiguration* ZSysInterface::GetConfiguration()
{
    return m_configuration;
}

bool ZSysInterface::IsControllerConnected(unsigned int)
{
    return false;
}
