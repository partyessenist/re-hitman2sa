#include "sysinterfacewintel.h"
#include "engine/system/sysinterface_random.h"
#include "timestamp.h"
#include "ExceptionRuntime.h"
#include "engine/startup/_wintel/modules.h"
#include "scankey.h"
#include "engine/system/sysmemnew.h"
#include "engine/SDL_Engine/Glacier/scriptmodules.h"
#include "engine/system/_wintel/cconfigurationwintel.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysfile.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/drawing/renderbase.h"
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "engine/system/sysinput.h"
#include "engine/system/actions.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/_wintel/renderwintel.h"
#include "engine/drawing/_d3d/RenderD3DException.h"
#include "engine/system/syscom.h"
#include "engine/audio/audio.h"
#include "engine/zstdlib/chunk.h"
#include <eh.h>

extern char g_windowClassName[];
extern char g_screenshotName[];

extern void* g_pGlobalCom;

ZSysInterfaceWin::ZSysInterfaceWin(HINSTANCE__* instance) : ZSysInterface(instance)
{
    m_counter = 0;
    m_recordFile = "";
    m_playFile = "";
    m_saveRecordRuntime = false;
    m_logBuffer = 0;
    m_logCursor = 0;
    m_logSize = 0;
    m_stillFrame = false;
    m_unknown_07dc = 0;
    m_actions = 0;
    m_displayWidth = 640;
    m_displayHeight = 480;
    m_windowLeft = -1;
    m_windowTop = -1;
    m_suppressWindowRefresh = false;
    m_renderEnabled = false;
    m_context = instance;
    m_unknown_07fc = 0;
    m_renderDll = 0;
    m_directPlayDll = 0;
    m_module = 0;
    m_unknown_009c = 0;
    m_messageWindow = 0;
    m_window = 0;
    InitKeyMap();
    m_info = 0;
    m_frameTime = TIMETYPE();
    m_preFrameTime = TIMETYPE();
    m_unknown_1898 = 0;
    float* delta = m_mousePosition;
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    m_wheelUnitsPerStep = 120;
    m_currentRender = 0;
    m_debug = 0;
    m_timers = 0;
    m_fullscreen = true;
    m_engineDataDll = 0;
    m_engine = 0;

    char* path = new char[MAX_PATH];
    GetModuleFileNameA(m_context, path, MAX_PATH);
    *strrchr(path, '\\') = 0;
    m_executableDirectory = path;
    delete[] path;

    CHUNK empty('EMPT');
    empty.GetFileLen();
    g_pSysInterface = this;
    m_windowClass = 0;
    if (!MainWindowInit())
        return;

    SetCmdLine("");
    m_ticks = 0;
    m_scriptDebug = false;
    m_scriptDebugPrint = false;
    m_usePerformanceCounter = true;
    m_frame = &ZSysInterfaceWin::NormalMainLoop;
    m_textureExtension = "_pc";
    m_errorLog = GetErrorLogPath();
    g_errorLogPath = &m_errorLog;
    m_useTryCatchMainLoop = false;
    m_exceptionCount = 0;
    _set_se_translator(LogStructuredException);
    m_mouseDelta[0] = 0;
    m_mouseDelta[1] = 0;
    m_mouseDelta[2] = 0;
    g_pGlobalCom = &g_GlobalCom;
}

ZSysInterfaceWin::~ZSysInterfaceWin()
{
    FlushRecording();
    FreeActionMap();
    if (m_window)
    {
        DestroyWindow(m_window);
        m_window = 0;
    }
    UnregisterClassA(g_windowClassName, m_context);
    g_pSysInterface = 0;
}

void ZSysInterfaceWin::Save(ZSaveGame* save)
{
    ZSysInterface::Save(save);
    *save << m_smoothedDelta;
}

void ZSysInterfaceWin::Load(ZLoadGame* load)
{
    ZSysInterface::Load(load);
    *load >> m_smoothedDelta;
    ResetTime();
    CalcCycSec();
}

void ZSysInterfaceWin::Init()
{
    m_processingMessages = false;
    Restart();
    m_screenshot = "pic0001.tga";
    m_initialized = true;
}

void ZSysInterfaceWin::InitializeScripts()
{
    InitializeProjectInterfaces();
}

struct WindowMessage
{
    unsigned int size;
    void* data;
};

void ZSysInterfaceWin::SendWindowMessage(unsigned int id, void* data, unsigned int size)
{
    if (!m_unknown_1898 || !m_messageWindow)
        return;

    WindowMessage* message = new WindowMessage;
    message->size = size;
    // Five message IDs pass payloads through unchanged.
    if (id == 7 || id == 9 || id == 8 || id == 4 || id == 5)
        message->data = data;
    else
    {
        message->data = 0;
        if (data)
        {
            char* copy = new char[size];
            memcpy(copy, data, message->size);
            message->data = copy;
        }
    }

    switch (id)
    {
    case 1:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
    case 10:
        SendMessageA(m_messageWindow, 12345, id, reinterpret_cast<LPARAM>(message));
        break;
    default:
        while (!PostMessageA(m_messageWindow, 12345, id, reinterpret_cast<LPARAM>(message)))
            Sleep(100.0f);
        break;
    }
}

void ZSysInterfaceWin::PrintStatus(bool shortReport)
{
    g_pSysFile->PrintStatus();
    if (!m_closeRequested)
    {
        g_pSysMem->PrintStatus();
        if (!shortReport && g_pSysInterface->m_module)
            g_pSysInterface->m_module->PrintStatus();
    }
}

void ZSysInterfaceWin::RestartAll()
{
    Restart();
    g_pSysFile->Restart();
}

void ZSysInterfaceWin::Restart()
{
    SetGameName(0);
    m_initialized = false;
}

MYSTR ZSysInterfaceWin::ConvertFileName(const char* name)
{
    MYSTR path;
    if (strlen(name) > 1 && name[1] != ':' && memcmp(name, "\\\\", 2) && m_projectPath.Length())
        path += m_projectPath;
    path += name;
    return path;
}

void ZSysInterfaceWin::InitKeyMap()
{
    m_lastKeyClear = 0.0f;
    m_keyInterval = 0.2f;
    memset(m_keys, 0, sizeof(m_keys));
    for (int i = 0; i < 256; ++i)
    {
        m_keys[i].flags.bClearTapAtTest = true;
        m_keys[i].flags.bClearDoubleAtTest = true;
    }
    memset(m_scanKeys, 0, sizeof(m_scanKeys));
    for (int j = 0; j < 512; ++j)
    {
        m_scanKeys[j].flags.bClearTapAtTest = true;
        m_scanKeys[j].flags.bClearDoubleAtTest = true;
    }
}

// The earlier Windows build tests ip_debug after consuming the flag.
// Retail still clears the flag even though debug key queries are disabled.
static const bool debugKeys = false;

#define READ_KEY_FLAG(result, entry, state, clear) \
    do {                                           \
        (result) = (entry).flags.state;            \
        if ((entry).flags.clear)                   \
            (entry).flags.state = false;           \
    } while (0)

bool ZSysInterfaceWin::CheckKey(int key)
{
    bool result;
    READ_KEY_FLAG(result, m_keys[key], bKeyDown, bClearAtTest);
    if (debugKeys && result)
        return true;
    return false;
}

bool ZSysInterfaceWin::CheckKeyTap(int key)
{
    bool result;
    READ_KEY_FLAG(result, m_keys[key], bKeyDownTap, bClearTapAtTest);
    if (debugKeys && result)
        return true;
    return false;
}

bool ZSysInterfaceWin::CheckKeyDoubleClick(int key)
{
    bool result;
    READ_KEY_FLAG(result, m_keys[key], bDoubleClick, bClearDoubleAtTest);
    if (!debugKeys)
        return false;
    return result;
}

bool ZSysInterfaceWin::CheckAsyncKey(int key)
{
    return (GetAsyncKeyState(key) & 0x8000) ? true : false;
}

bool ZSysInterfaceWin::CheckKeyAlways(int key)
{
    bool result;
    READ_KEY_FLAG(result, m_keys[key], bKeyDown, bClearAtTest);
    return result;
}

bool ZSysInterfaceWin::CheckKeyTapAlways(int key)
{
    bool result;
    READ_KEY_FLAG(result, m_keys[key], bKeyDownTap, bClearTapAtTest);
    return result;
}

bool ZSysInterfaceWin::CheckScanKey(int key)
{
    bool result;
    READ_KEY_FLAG(result, m_scanKeys[key], bKeyDown, bClearAtTest);
    if (!debugKeys)
        return false;
    return result;
}

bool ZSysInterfaceWin::CheckScanKeyTap(int key)
{
    bool result;
    READ_KEY_FLAG(result, m_scanKeys[key], bKeyDownTap, bClearTapAtTest);
    if (!debugKeys)
        return false;
    return result;
}

bool ZSysInterfaceWin::CheckScanKeyDoubleClick(int key)
{
    bool result;
    READ_KEY_FLAG(result, m_scanKeys[key], bDoubleClick, bClearDoubleAtTest);
    if (!debugKeys)
        return false;
    return result;
}

bool ZSysInterfaceWin::CheckScanKeyAlways(int key)
{
    bool result;
    READ_KEY_FLAG(result, m_scanKeys[key], bKeyDown, bClearAtTest);
    return result;
}

bool ZSysInterfaceWin::CheckScanKeyTapAlways(int key)
{
    bool result;
    READ_KEY_FLAG(result, m_scanKeys[key], bKeyDownTap, bClearTapAtTest);
    return result;
}

#undef READ_KEY_FLAG

unsigned short ZSysInterfaceWin::GetCharacter(int key)
{
    BYTE state[256];
    GetKeyboardState(state);
    // The local output area spans 12 aligned bytes. Its declared bound is uncertain.
    WORD result[5];
    result[0] = 0;
    UINT scan = MapVirtualKeyA(key, 0);
    int count = ToAscii(key, scan, state, result, 0);
    return count >= 1 ? result[0] : static_cast<WORD>(0);
}

MYSTR ZSysInterfaceWin::GetKeyName(int key)
{
    switch (key)
    {
    case LeftButtonScan: return "Mouse 1";
    case RightButtonScan: return "Mouse 2";
    case MiddleButtonScan: return "Mouse 3";
    case 0x45: return "Num Lock";
    }
    unsigned char name[100];
    if (GetKeyNameTextA(key << 16, reinterpret_cast<char*>(name), 99))
    {
        unsigned char buffer[400];
        unsigned char* p = name;
        unsigned char* dest = buffer;
        while (*p)
            dest += UTC4ToUTF8(dest, *p++);
        return reinterpret_cast<char*>(buffer);
    }
    GetLastError();
    return "";
}

void ZSysInterfaceWin::DumpAutoShots()
{
    if (g_pSysInterface->CheckKeyAlways(VK_CONTROL) && g_pSysInterface->CheckKeyTapAlways(VK_F12))
    {
        strcpy(g_screenshotName, m_screenshot);
        char* digits = strrchr(g_screenshotName, '.');
        if (digits)
        {
            GetTime();
            digits -= 4;
            digits[4] = 0;
            long number = atol(digits);
            digits[4] = '.';
            while (g_pSysFile->Exists(g_screenshotName, false))
            {
                sprintf(digits, "%4d", number++);
                for (int i = 0; i != 4; ++i)
                    if (digits[i] == ' ')
                        digits[i] = '0';
                digits[4] = '.';
            }
            m_currentRender->Dump(g_screenshotName);
            ResetTime();
        }
    }
}

bool ZSysInterfaceWin::RunMainOnce(bool update)
{
    if (!m_renderEnabled)
    {
        if (!m_initialized)
            return false;
        RestartAll();
        if (!StartUpMain())
        {
            CloseDown();
            return false;
        }
        m_renderEnabled = true;
    }
    if (ProcessMessages(0) && !m_initialized && !m_closeRequested)
    {
        (this->*m_frame)(update);
        DumpAutoShots();
        return true;
    }
    CloseDown();
    m_renderEnabled = false;
    return false;
}

void ZSysInterfaceWin::RunMain(char* commandLine)
{
    SetCmdLine(commandLine);
    if (ProcessMessages(0))
    {
        while (RunMainOnce(true) || m_initialized)
        {
        }
    }
    EndReplay();
}

void ZSysInterfaceWin::RestartDisplay()
{
    g_pSysInput->TermDevices();
    static_cast<ZSysInputWin*>(g_pSysInput)->ReleaseDirectInput();
    bool restore = false;
    MYSTR renderer = m_renderDll->m_pName;
    int size[2];
    size[0] = m_displayWidth;
    size[1] = m_displayHeight;
    int fullscreen = m_fullscreen;
    int colorBits = m_colorBits;
    CloseAllWindows();
    EndDll(m_renderDll);
    m_mousePosition[0] = m_displayWidth >> 1;
    m_mousePosition[1] = m_displayHeight >> 1;
    DestroyWindow(m_window);

    MSG msg;
    while (PeekMessageA(&msg, 0, 0, 0, PM_NOREMOVE))
        GetMessageA(&msg, 0, 0, 0);
    ::Sleep(500);
    while (PeekMessageA(&msg, 0, 0, 0, PM_NOREMOVE))
        GetMessageA(&msg, 0, 0, 0);

    MainWindowInit();
    try
    {
        InitDll(m_renderDll, m_rendererName);
        if (!m_renderDll)
        {
            MessageBoxA(0, "This render is not supported. Using old render.", "Fatal error", MB_ICONERROR | MB_TOPMOST);
            restore = true;
        }
        else
            g_pSysInterface->m_renderer->SetupWindow(m_window);
    }
    catch (ZExceptionRender& error)
    {
        const char* message = error.m_message;
        const char* category = error.m_category;
        char text[1024];
        sprintf(text, "%s: %s. Using old render.", category, message);
        CloseAllWindows();
        MessageBoxA(0, text, "Fatal error", MB_ICONERROR | MB_TOPMOST);
        restore = true;
    }

    static_cast<ZSysInputWin*>(g_pSysInput)->CreateDirectInput();
    g_pSysInput->DetectDevices();
    g_pSysInput->InitDevices();
    g_pSysInput->ActivateDevices();

    if (restore)
    {
        m_displayWidth = size[0];
        m_displayHeight = size[1];
        m_colorBits = colorBits;
        m_fullscreen = fullscreen != 0;
        m_mousePosition[0] = m_displayWidth >> 1;
        m_mousePosition[1] = m_displayHeight >> 1;
        try
        {
            EndDll(m_renderDll);
            m_rendererName = renderer;
            InitDll(m_renderDll, m_rendererName);
            if (!m_renderDll)
                g_pSysCom->MKeyExit("Unable to load old render.");
            else
                g_pSysInterface->m_renderer->SetupWindow(m_window);
        }
        catch (ZExceptionRender& error)
        {
            const char* message = error.m_message;
            const char* category = error.m_category;
            g_pSysCom->MKeyExit("Unable to load old render.%s - %s", category, message);
        }
    }
    m_displaySettingsChanged = false;
}

void ZSysInterfaceWin::Use(ZDllBase* object)
{
    m_loadedDlls.Add(reinterpret_cast<unsigned int>(object));
}

void ZSysInterfaceWin::InitDll(ZDllBase*& dll, const char* name)
{
    if (!dll && name && *name)
    {
        dll = LoadDll(name);
        if (dll)
        {
            dll->Init();
            if (!dll->m_Handle)
            {
                FreeDll(dll);
                dll = 0;
            }
        }
    }
}

void ZSysInterfaceWin::EndDll(ZDllBase*& dll)
{
    if (dll)
    {
        dll->End();
        FreeDll(dll);
        dll = 0;
    }
}

bool ZSysInterfaceWin::StartUpMain()
{
    if (!ReadIniFile(m_cmdLine))
        return false;
    ParseOptions();
    if (m_useTryCatchMainLoop)
    {
        m_frame = &ZSysInterfaceWin::GuardedMainLoop;
        g_pSysFile->StartTemp(m_errorLog);
        time_t now;
        time(&now);
        char text[512];
        sprintf(text, "Starting error log on: %s", ctime(&now));
        g_pSysFile->Append(m_errorLog, text, strlen(text));
    }
    m_defaultScene = CorrectSceneFileName(m_defaultScene);
    ResetTime();
    CalcCycSec();
    InitConfiguration();
    RegisterEngineModules();
    InitDll(m_engineDataDll, "EngineData.dll");
    InitDll(m_renderDll, m_rendererName);
    if (!m_renderDll)
    {
        if (!m_rendererName[0])
            g_pSysCom->MKeyExit("No Render is selected. Please select one.");
        else
            g_pSysCom->MKeyExit("Render '%s' is not supported.", m_rendererName.operator char*());
    }
    InitDll(g_pScriptDll, m_scriptDllName);
    InitializeProjectInterfaces();
    InitDll(g_pScriptIfDll, m_scriptIfDllName);
    InitDll(m_module, m_soundDllName);
    if (g_pSysInput)
        g_pSysInput->ActivateDevices();
    RegisterGameModules();
    m_engine->StartUp();
    ResetTime();
    if (g_pSysInterface->m_currentRender)
        static_cast<ZRenderD3DResourceParent*>(g_pSysInterface->m_currentRender)->RestoreFocus();
    CGlobalCom* globals = g_pSysInterface->m_engine->GetGlobalCom();
    // Windows reads the registered class at +0x1e0f and discards the result.
    // The purpose of this access before setting lStringOffset is unknown.
    (void)static_cast<volatile unsigned int&>(m_windowClass);
    globals->SetVal("lStringOffset", 0u, CCOM_TYPE_INT32);
    return true;
}

// Windows-only name provisional. The earlier engine dispatches to the
// empty slot immediately following AddDlc in the database vftable.
void ZSysInterfaceWin::ReloadScriptDll()
{
    DestroyProjectInterfaces();
    NotifyDestroy(g_pScriptDll);
    m_engine->FreeDlcFiles();
    EndDll(g_pScriptDll);
    InitDll(g_pScriptDll, m_scriptDllName);
    InitializeProjectInterfaces();
}

void ZSysInterfaceWin::CloseEngineData()
{
    DestroyProjectInterfaces();
    NotifyDestroy(g_pScriptDll);
    m_closeRequested = true;
    CloseAllWindows();
    m_engine->CloseDown();
    m_engineDataDll->End();
    EndDll(g_pScriptIfDll);
    EndDll(g_pScriptDll);
    PrintStatus(true);
    FreeDll(m_engineDataDll);
    m_engineDataDll = 0;
    m_renderEnabled = false;
    m_initialized = true;
}

void ZSysInterfaceWin::NotifyDestroy(ZDllBase* dll)
{
    if (dll)
    {
        DLLFUNCTION notify = reinterpret_cast<DLLFUNCTION>(GetProcAddress(dll->m_Handle, "NotifyDestroy"));
        if (notify)
            notify();
    }
}

void ZSysInterfaceWin::CloseDown()
{
    NotifyDestroy(m_directPlayDll);
    NotifyDestroy(m_module);
    NotifyDestroy(g_pScriptIfDll);
    DestroyProjectInterfaces();
    NotifyDestroy(g_pScriptDll);
    NotifyDestroy(m_renderDll);
    delete m_configuration;
    m_configuration = 0;
    g_pSysInterface->UnlockRefs();
    EndDll(m_module);
    g_pSysInterface->LockRefs();
    m_closeRequested = true;
    if (m_engine)
        m_engine->CloseDown();
    CloseAllWindows();
    if (m_engineDataDll)
        m_engineDataDll->End();
    PrintStatus(true);
    CleanupDlls();
    EndDll(m_directPlayDll);
    EndDll(g_pScriptIfDll);
    DestroyProjectInterfaces();
    EndDll(g_pScriptDll);
    EndDll(m_renderDll);
    FreeDll(m_engineDataDll);
    m_engineDataDll = 0;
    while (m_loadedDlls.Count())
    {
        ZDllBase* dll = reinterpret_cast<ZDllBase*>(m_loadedDlls.GetRefNr(0));
        FreeDll(dll);
    }
}

void ZSysInterfaceWin::CleanupDlls()
{
    // Releasing a module can invalidate the iterator, so start a fresh walk.
    bool removed;
    do
    {
        removed = false;
        REFTAB* loaded = &m_loadedDlls;
        if (loaded)
        {
            RefRun run;
            loaded->RunInitNxtRef(&run);
            ZDllBase* dll = reinterpret_cast<ZDllBase*>(loaded->RunNxtRef(&run));
            while (run._RunPtr)
            {
                if (dll->CleanupBeforeCloseDown())
                {
                    FreeDll(dll);
                    removed = true;
                    break;
                }
                dll = reinterpret_cast<ZDllBase*>(loaded->RunNxtRef(&run));
            }
        }
    } while (removed);
}

void ZSysInterfaceWin::ClearKeyMap()
{
    TIMETYPE now = m_frameTime;
    if (TIMETYPE::FromSeconds(m_keyInterval).secs < now.secs - TIMETYPE::FromSeconds(m_lastKeyClear).secs)
    {
        m_lastKeyClear = now.secs * (1.0f / 1024.0f);
        for (int i = 0; i < 256; ++i)
            if (m_keys[i].flags.bClearOnTime)
            {
                m_keys[i].flags.bDoubleClick = false;
                m_keys[i].flags.bKeyDownTap = false;
            }
        for (int j = 0; j < 512; ++j)
            if (m_scanKeys[j].flags.bClearOnTime)
            {
                m_scanKeys[j].flags.bDoubleClick = false;
                m_scanKeys[j].flags.bKeyDownTap = false;
            }
    }
}

void ZSysInterfaceWin::GuardedMainLoop(bool update)
{
    try
    {
        NormalMainLoop(update);
    }
    catch (...)
    {
        ++m_exceptionCount;
    }
}

void ZSysInterfaceWin::NormalMainLoop(bool update)
{
    if (!m_unknown_1898 && !m_activationCount)
    {
        MSG msg;
        if (!PeekMessageA(&msg, 0, 0, 0, PM_NOREMOVE))
            WaitMessage();
        return;
    }

    char* file = "Z:\\code\\engine\\system\\_wintel\\sysinterfacewintel.cpp";
    g_pSysInterface->TimeStampCounter(file, 1601);
    GetFrameTime();
    if (m_frameTime.secs & 0x80000000u)
    {
        m_engine->PopScene();
        m_engine->PushScene(m_engine->GetSceneName());
        m_engine->ControlSceneChange();
    }
    else
    {
        if (g_pSysInput)
            g_pSysInput->Update();
        static_cast<ZSysInterfaceWin*>(g_pSysInterface)->TransferInitialState(file, 1612);
        if (m_actions)
            m_actions->Update();
        if (!g_pSysInterface->m_useDirectInputMouse && g_pSysInterface->m_currentRender)
        {
            POINT point;
            GetCursorPos(&point);
            ScreenToClient(g_pSysInterface->m_currentRender->GetWindowHandle(), &point);
            static_cast<ZRenderD3DResourceParent*>(g_pSysInterface->m_currentRender)->MouseMove(0, point.x, point.y);
        }
        m_engine->MainLoop(update);
    }
    ClearKeyMap();
    g_pSysInterface->TimeStampCounter(file, 1628);
}

void ZSysInterfaceWin::SetEngineData(ZEngineDataBase* database)
{
    delete m_engine;
    m_engine = database;
}

void ZSysInterfaceWin::GetFrameTime()
{
    TIMETYPE now = GetTime();
    m_preFrameTime = m_frameTime;
    if (!g_pSysInterface->m_engine->IsPaused())
    {
        TIMETYPE adjusted;
        adjusted.secs = now.secs + m_timeAdjustment.secs;
        m_frameTime = adjusted;
    }
    double delta = m_frameTime.secs - m_preFrameTime.secs;
    m_frameDelta = static_cast<float>(delta * ((1.0f / 1024.0f) / ((m_counter + 1) & 255)));
}

static inline void ReadOptionColor(char*& value, int& color)
{
    int i = 0;
    for (int shift = 16; shift != -8; shift -= 8)
    {
        while (value[i] < '0' || value[i] > '9')
            ++i;
        color |= static_cast<unsigned int>(atol(value + i)) << shift;
        while (value[i] >= '0' && value[i] <= '9')
            ++i;
    }
}

inline void ZSysInterfaceWin::SetPackPath(const char* value)
{
    m_packPath = value;
    NormalizePath(&m_packPath);
    m_alwaysPack = true;
}

static inline bool ReadOptionBool(const char* value)
{
    if (!*value)
        return true;
    return atol(value) != 0;
}

void ZSysInterfaceWin::ParseOptions()
{
    ZSysInterface::ParseOptions();
    char* value;
    if (g_pSysInterface->GetOption("AlwaysPack", &value))
        m_alwaysPack = true;
    if (g_pSysInterface->GetOption("AmbientColor", &value))
        ReadOptionColor(value, m_ambientColor);
    if (g_pSysInterface->GetOption("AutoDumpName", &value))
        m_screenshot = value;
    if (g_pSysInterface->GetOption("BackColor", &value))
        ReadOptionColor(value, m_backColor);
    if (g_pSysInterface->GetOption("ColorDepth", &value))
        m_colorBits = atol(value);
    if (g_pSysInterface->GetOption("DirectPlayDll", &value))
        m_directPlayDllName = value;
    if (g_pSysInterface->GetOption("DisableOptions", &value))
        m_disableOptions = true;
    if (g_pSysInterface->GetOption("DisableStitch", &value))
        m_stitchEnabled = !ReadOptionBool(value);
    if (g_pSysInterface->GetOption("DrawDll", &value))
        m_rendererName = value;
    if (g_pSysInterface->GetOption("EnableScriptRTC", &value))
        m_enableScriptRTC = true;
    if (g_pSysInterface->GetOption("EnableTimers", &value))
        m_timers = 1.0f;
    if (g_pSysInterface->GetOption("ErrorLog", &value))
        m_errorLog = value;
    if (g_pSysInterface->GetOption("LevelOfDetail", &value))
    {
        m_lod = atol(value);
        if (m_lod < 0)
            m_lod = 0;
        if (m_lod > 2)
            m_lod = 2;
    }
    if (g_pSysInterface->GetOption("LoadFilter", &value))
        g_pSysFile->SetLoadFilter(value);
    if (g_pSysInterface->GetOption("LocaleDll", &value))
        m_localeDllName = value;
    if (g_pSysInterface->GetOption("PackFile", &value))
        m_packFile = value;
    if (g_pSysInterface->GetOption("PackPC", &value))
        SetPackPath(value);
    if (g_pSysInterface->GetOption("PackPS2", &value) ||
        g_pSysInterface->GetOption("PackPS2PAL", &value) ||
        g_pSysInterface->GetOption("PackPS2NTSC", &value))
        SetPackPath(value);
    if (g_pSysInterface->GetOption("PackXBox", &value))
        SetPackPath(value);
    if (g_pSysInterface->GetOption("PathfinderInfo", &value))
        m_pathfinderInfo = true;
    if (g_pSysInterface->GetOption("Resolution", &value))
    {
        m_displayWidth = atol(value);
        if (m_displayWidth < 0)
            m_displayWidth = -m_displayWidth;
        int i = 0;
        while (value[i] == '-' || (value[i] >= '0' && value[i] <= '9'))
            ++i;
        m_displayHeight = atol(value + i + 1);
    }
    if (g_pSysInterface->GetOption("ScriptDebug", &value))
        m_scriptDebug = true;
    if (g_pSysInterface->GetOption("ScriptDll", &value))
        m_scriptDllName = value;
    if (g_pSysInterface->GetOption("ScriptIfDll", &value))
        m_scriptIfDllName = value;
    if (g_pSysInterface->GetOption("ShadowDetail", &value))
    {
        m_shadowDetail = atol(value);
        if (static_cast<int>(m_shadowDetail) < 0)
            m_shadowDetail = 0;
        if (static_cast<int>(m_shadowDetail) > 2)
            m_shadowDetail = 2;
    }
    if (g_pSysInterface->GetOption("StartUpperPos", &value))
    {
        m_windowLeft = atol(value);
        int i = 0;
        while (value[i] >= '0' && value[i] <= '9')
            ++i;
        while (value[i] == ',' || value[i] == ' ')
            ++i;
        m_windowTop = atol(value + i);
    }
    if (g_pSysInterface->GetOption("SoundDll", &value))
        m_soundDllName = value;
    if (g_pSysInterface->GetOption("TextureExtension", &value))
        m_textureExtension = value;
    if (g_pSysInterface->GetOption("TextureResolution", &value))
    {
        m_textureMip = atol(value);
        if (static_cast<int>(m_textureMip) < 0)
            m_textureMip = 0;
        if (static_cast<int>(m_textureMip) > 3)
            m_textureMip = 3;
    }
    if (g_pSysInterface->GetOption("UseGameController", &value))
        m_useGameController = true;
    if (g_pSysInterface->GetOption("UseDirectInputMouse", &value))
        m_useDirectInputMouse = true;
    if (g_pSysInterface->GetOption("UseDirectInputKeyboard", &value))
        m_useDirectInputKeyboard = true;
    if (g_pSysInterface->GetOption("UseTryCatchMainLoop", &value))
        m_useTryCatchMainLoop = true;
    if (g_pSysInterface->GetOption("Window", &value))
        m_fullscreen = !ReadOptionBool(value);
    if (g_pSysInterface->GetOption("PlayFile", &value))
        m_playOption = value;
    if (g_pSysInterface->GetOption("RecordFile", &value))
    {
        m_recordOption = value;
        if (m_recordOption.Length())
            g_pSysFile->Delete(m_recordOption);
    }
    if (g_pSysInterface->GetOption("SaveRecordRuntime", &value))
        m_saveRecordRuntime = true;
    if (g_pSysInterface->GetOption("EnableP5", &value))
    {
        m_enableP5 = ReadOptionBool(value);
        if (m_enableP5)
            m_configFile = "HitmanP5Dataglove.cfg";
    }
    StartReplay(m_recordOption, m_playOption);
}

void ZSysInterfaceWin::StartCounter(__int64, const char*)
{
}

void ZSysInterfaceWin::StopCounter(__int64, const char*)
{
}

void ZSysInterfaceWin::UpdateWindowTitle()
{
    SetWindowTextA(m_window, m_gameName);
}

void ZSysInterfaceWin::CloseAllWindows()
{
    while (m_currentRender)
        delete m_currentRender;
}

LRESULT CALLBACK MainWindowProc(HWND, UINT, WPARAM, LPARAM);

// Provisional Windows startup. The class name is writable and shared
// with UnregisterClassA in the destructor.
#pragma optimize("y", off)
bool ZSysInterfaceWin::MainWindowInit()
{
    WNDCLASSEXA info;
    for (int i = 0; i != 1000; ++i)
    {
        sprintf(g_windowClassName + 12, "%3d", i);
        info.cbSize = sizeof(info);
        if (!GetClassInfoExA(m_context, g_windowClassName, &info))
            break;
    }

    int width = GetSystemMetrics(SM_CXFULLSCREEN);
    int height = GetSystemMetrics(SM_CYFULLSCREEN);
    RECT rect;
    rect.left = width / 2 - 320;
    rect.top = height / 2 - 240;
    rect.right = width / 2 + 320;
    rect.bottom = height / 2 + 240;

    // Windows keeps this extra stack word across both resource calls
    // and removes it immediately before registration. Its use is unknown.
    __asm push -1
    info.cbSize = sizeof(info);
    info.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS | CS_OWNDC | CS_PARENTDC;
    info.lpfnWndProc = MainWindowProc;
    info.cbClsExtra = 0;
    info.cbWndExtra = sizeof(this);
    info.hInstance = m_context;
    info.hIcon = 0;
    info.hCursor = LoadCursorA(0, IDC_ARROW);
    info.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    // Windows sets ECX here, before the two name stores. Its purpose
    // is unknown. A separate EBX operand after those stores is unresolved.
    __asm mov ecx, 12674h
    info.lpszMenuName = 0;
    info.lpszClassName = g_windowClassName;
    // The small icon gets an immediate zero, unlike the large icon.
    __asm mov dword ptr info.hIconSm, 0
    // Windows saves all of EAX immediately after the call. The SDK
    // declaration returns a 16-bit ATOM and VC6 otherwise clears the
    // high word. VC6 needs EBX here to keep the rectangle layout.
    // The reference passes the pointer in EAX.
    unsigned int atom;
    __asm
    {
        pop edx
        lea ebx, info
        push ebx
        call dword ptr [RegisterClassExA]
        mov atom, eax
    }

    HWND window = CreateWindowExA(0, g_windowClassName, "",
        WS_POPUP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
        rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
        0, 0, m_context, 0);
    m_window = window;
    if (!window)
        return false;
    SetWindowLongA(window, 0, reinterpret_cast<LONG>(this));
    m_windowClass = atom;
    return true;
}
#pragma optimize("", on)

bool ZSysInterfaceWin::ProcessMessages(HWND__* window)
{
    if (!m_processingMessages)
    {
        m_processingMessages = true;
        MSG msg;
        while (PeekMessageA(&msg, window, 0, 0, PM_NOREMOVE))
        {
            if (!GetMessageA(&msg, window, 0, 0))
                return false;
            TranslateMessage(&msg);

            ZGEOM* geom = 0;
            if (g_pSysInterface->m_engine && g_pSysInterface->m_engine->GetSceneCom())
            {
                CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
                int ref = 0;
                scene->GetVal("rPlayerTime", &ref);
                geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            }
            // Keep the three extra stack words around DispatchMessageA
            // when the scene reference resolves. Their purpose is unknown.
            if (geom)
            {
                __asm
                {
                    push 12efa0h
                    push 12eff0h
                    push 12efe0h
                }
            }
            LRESULT result = DispatchMessageA(&msg);
            if (geom)
            {
                __asm
                {
                    mov dword ptr [esp], 0
                    pop eax
                    mov dword ptr [esp], 0
                    pop eax
                    mov dword ptr [esp], 0
                    pop eax
                }
                // Dispatch can change the scene. Write the actual result
                // through the current scene's signed overload.
                g_pSysInterface->m_engine->GetSceneCom()->SetVal(
                    "rPlayerTime", static_cast<int>(result), CCOM_TYPE_REF);
            }
        }
        m_processingMessages = false;
    }
    return true;
}

void ZSysInterfaceWin::RequestClose()
{
    m_closeRequested = true;
}

void ZSysInterfaceWin::SetGameName(const char* name)
{
    m_gameName = name;
    UpdateWindowTitle();
}

LRESULT CALLBACK MainWindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (!g_pSysCom)
        return 0;
    if (message == g_pSysCom->GetZSystemMessage())
        return g_pSysCom->DecodeZSystemMessage(message, wparam, lparam);

    switch (message)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wparam) != WA_INACTIVE)
        {
            g_pSysInterface->ResetTime();
            g_pSysInterface->m_activationCount = 1;
            if (g_pSysInterface->m_fullscreen)
            {
                SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
                ShowWindow(window, SW_RESTORE);
            }
        }
        else
        {
            g_pSysInterface->m_activationCount = 0;
            if (g_pSysInterface->m_fullscreen)
                SetWindowPos(window, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
            if (g_pSysInterface->m_sound)
                g_pSysInterface->m_sound->MuteAllWaves(0.0f);
        }
        break;
    case WM_SETFOCUS:
        g_pSysInterface->ResetTime();
        g_pSysInterface->m_activationCount = 1;
        if (g_pSysInput)
            g_pSysInput->AcquireDevices();
        break;
    case WM_KILLFOCUS:
        g_pSysInterface->m_activationCount = 0;
        if (g_pSysInput)
            g_pSysInput->UnacquireDevices();
        break;
    case WM_SYSCOMMAND:
        if (wparam == 0x1000)
            MessageBoxA(0, "Knep i roeven", "", MB_OK);
        else if (wparam == SC_RESTORE)
            return 0;
        break;
    case WM_USER + 2000:
        static_cast<ZSysInterfaceWin*>(g_pSysInterface)->m_counter =
            reinterpret_cast<unsigned int>(g_pSysInterface);
        break;
    }
    if (g_pSysInterface->m_currentRender)
        return static_cast<ZRenderD3DResourceParent*>(g_pSysInterface->m_currentRender)->Dispatch(
            message, wparam, lparam);
    return DefWindowProcA(window, message, wparam, lparam);
}

void ZSysInterfaceWin::StillFrame()
{
    m_stillFrame = true;
}

// Keep the frame pointer for the stack record around the counter query.
#pragma optimize("y", off)
TIMETYPE ZSysInterfaceWin::GetTime()
{
    char* file = "Z:\\code\\engine\\system\\_wintel\\sysinterfacewintel.cpp";
    double previous = m_clockSeconds;
    double seconds = clock() * 0.001;
    m_clockSeconds = seconds;
    m_previousTime = m_time;
    m_value = static_cast<float>(seconds - previous);
    m_elapsedSeconds += m_value;
    m_time.secs = static_cast<int>(m_elapsedSeconds * REH2_TICKS_PER_SECOND);

    __int64 last = m_ticks;
    if (m_usePerformanceCounter)
    {
        LARGE_INTEGER counter;
#ifndef REH2_CLOCK_SCALAR
        // Both reads precede the reset. The counter query has an additional
        // three-word stack record containing the current window.
        HWND window = m_window;
        unsigned int sample = static_cast<volatile unsigned int&>(m_counter);
        ZeroMemory(&sample, sizeof(sample));
        m_counter = sample;
        __asm
        {
            push window
            push 2000
            push 276fe9d0h
        }
#else
        m_counter = 0;
#endif
        m_usePerformanceCounter = QueryPerformanceCounter(&counter) != 0;
#ifndef REH2_CLOCK_SCALAR
        __asm
        {
            mov dword ptr [esp], 0
            add esp, 12
        }
#endif
        // The result selects the source for the next sample. Windows
        // consumes this output even when it changes sources.
        m_ticks = counter.QuadPart;
    }
    else
        m_ticks = g_pSysInterface->TimeStampCounter(file, 2243);

    if (!m_stillFrame)
    {
        double elapsed = static_cast<double>(m_ticks - last) / m_tickRate;
        if (elapsed > 1.0)
            elapsed = 1.0;
        if (m_smoothedDelta == 0)
            m_smoothedDelta = elapsed;
        double sample = elapsed * 0.3f;
        m_smoothedDelta = sample + m_smoothedDelta * 0.7f;
        elapsed = min(0.1, m_smoothedDelta);
        elapsed *= m_timeMultiplier;
        // Keep the accumulator update before the display delta store.
        TIMETYPE& current = m_actTime;
        current.secs += TIMETYPE::FromSeconds(static_cast<float>(elapsed)).secs;
        m_displayDelta = static_cast<float>(elapsed);
    }
    m_stillFrame = false;
    TransferLog(&m_clockSeconds, sizeof(m_clockSeconds), 110, file, 2262);
    TransferLog(&m_previousTime, sizeof(m_previousTime), 111, file, 2263);
    TransferLog(&m_value, sizeof(m_value), 112, file, 2264);
    TransferLog(&m_time, sizeof(m_time), 113, file, 2265);
    TransferLog(&m_usePerformanceCounter, sizeof(m_usePerformanceCounter), 114, file, 2267);
    TransferLog(&m_ticks, sizeof(m_ticks), 115, file, 2268);
    TransferLog(&m_smoothedDelta, sizeof(m_smoothedDelta), 116, file, 2270);
    TransferLog(&m_displayDelta, sizeof(m_displayDelta), 117, file, 2271);
    TransferLog(&m_actTime, sizeof(m_actTime), 118, file, 2272);
    return m_actTime;
}
#pragma optimize("", on)

void ZSysInterfaceWin::ClearTime()
{
    m_clockSeconds = 0;
    m_elapsedSeconds = 0;
    m_time = TIMETYPE();
    m_value = 0;
    m_previousTime = TIMETYPE();
    m_preFrameTime = TIMETYPE();
    m_actTime = TIMETYPE();
    m_frameTime = TIMETYPE();
    m_timeAdjustment = TIMETYPE();
    m_smoothedDelta = 0;
    ResetTime();
}

void ZSysInterfaceWin::ResetTime()
{
    char* file = "Z:\\code\\engine\\system\\_wintel\\sysinterfacewintel.cpp";
    if (m_usePerformanceCounter)
    {
        LARGE_INTEGER counter;
        QueryPerformanceCounter(&counter);
        m_ticks = counter.QuadPart;
    }
    else
        m_ticks = g_pSysInterface->TimeStampCounter(file, 2298);
    double clockTicks = clock();
    double seconds = clockTicks * 0.001;
    m_clockSeconds = seconds;
    TransferLog(&m_clockSeconds, sizeof(m_clockSeconds), 103, file, 2306);
    TransferLog(&m_ticks, sizeof(m_ticks), 104, file, 2307);
}

void ZSysInterfaceWin::CalcCycSec()
{
    if (m_tickRate == 0.0f)
    {
        char* file = "Z:\\code\\engine\\system\\_wintel\\sysinterfacewintel.cpp";
        LARGE_INTEGER frequency, ticks;
        bool counterOk = QueryPerformanceCounter(&ticks) != 0;
        bool frequencyOk = QueryPerformanceFrequency(&frequency) != 0;
        m_usePerformanceCounter = counterOk && frequencyOk;
        if (m_usePerformanceCounter)
            m_tickRate = static_cast<float>(frequency.QuadPart);
        else
        {
            __int64 start = g_pSysInterface->TimeStampCounter(file, 2324);
            ::Sleep(1000);
            m_tickRate = static_cast<float>(g_pSysInterface->TimeStampCounter(file, 2326) - start);
        }
        TransferLog(&m_usePerformanceCounter, sizeof(m_usePerformanceCounter), 101, file, 2331);
        TransferLog(&m_tickRate, sizeof(m_tickRate), 102, file, 2332);
    }
}

void ZSysInterfaceWin::Sleep(float milliseconds)
{
    ::Sleep(static_cast<DWORD>(milliseconds));
}

bool ZSysInterfaceWin::FreeDll(ZDllBase* dll)
{
    if (!dll)
        return false;
    if (!m_loadedDlls.Exists(reinterpret_cast<unsigned int>(dll)))
        return false;
    if (g_pSysMem->CheckLink(dll))
    {
        g_pSysMem->SubLink(dll);
        return false;
    }
    m_loadedDlls.Remove(reinterpret_cast<unsigned int>(dll));
    HMODULE handle = dll->m_Handle;
    dll->m_Handle = 0;
    delete dll;
    return g_pSysFile->FreeLib(handle);
}

ZDllBase* ZSysInterfaceWin::LoadDll(const char* name)
{
    RefRun run;
    // The usual REFTAB walk tests the table pointer before RunInitNxtRef.
    REFTAB* loaded = &m_loadedDlls;
    if (loaded)
    {
        loaded->RunInitNxtRef(&run);
        ZDllBase* item = reinterpret_cast<ZDllBase*>(loaded->RunNxtRef(&run));
        while (run._RunPtr)
        {
            if (!stricmp(item->m_pName, name))
            {
                g_pSysMem->AddLink(item);
                return item;
            }
            item = reinterpret_cast<ZDllBase*>(loaded->RunNxtRef(&run));
        }
    }
    MYSTR path;
    if (!strchr(name, '\\'))
        path = m_executableDirectory + "\\" + MYSTR(name);
    else
        path = name;
    HMODULE handle = g_pSysFile->LoadLib(path);
    if (!handle)
    {
        if (GetLastError() == ERROR_MOD_NOT_FOUND)
            g_pSysFile->Exists(path, false);
        return 0;
    }
    DLLCREATE create = reinterpret_cast<DLLCREATE>(GetProcAddress(handle, "Create"));
    ZDllBase* dll = create ? create() : new ZDllBase;
    dll->Set(handle, name);
    loaded->Add(reinterpret_cast<unsigned int>(dll));
    return dll;
}

__int64 ZSysInterfaceWin::TimeStampCounter(char* file, int line)
{
    __int64 value = ReadTimeStamp();
    TransferLog(&value, sizeof(value), 2, file, line);
    return value;
}

#pragma pack(push, 1)
struct DisplayOption
{
    bool handled;
    const char* name;
    const char* value;
};
#pragma pack(pop)

static inline void WriteDisplayOption(void* file, DisplayOption* options, int index, char* text)
{
    options[index].handled = true;
    int count;
    if (options[index].value)
        count = sprintf(text, "%s %s\r\n", options[index].name, options[index].value);
    else
        count = sprintf(text, "%s\r\n", options[index].name);
    g_pSysFile->WriteTo(file, text, count);
}

bool ZSysInterfaceWin::SaveOptions()
{
    if (m_disableOptions)
        return true;
    char* path = m_cmdLine;
    if (*path != '@' || !g_pSysFile->Exists(path + 1, false))
        return false;
    ++path;
    int size = g_pSysFile->GetSize(path, false);
    char* data = new char[size + 1];
    char* line = data;
    g_pSysFile->Load(path, data, size, 0, false);
    data[size] = 0;
    void* file = g_pSysFile->Create(path);

    ZRenderD3DWindowState* renderer = static_cast<ZRenderD3DWindowState*>(m_currentRender);
    SRenderCapabilities caps;
    caps.flags = 0;
    renderer->QueryCapabilities(&caps);
    int setting = 0;
    renderer->GetRenderOption(RenderOption::EMBM, &setting);

    bool fullscreen = m_fullscreen;
    char resolution[16], depth[12], shadows[12], texture[12], detail[12];
    sprintf(resolution, "%dx%d", m_displayWidth, m_displayHeight);
    sprintf(depth, "%d", m_colorBits);
    sprintf(shadows, "%d", m_shadowDetail);
    sprintf(texture, "%d", m_textureMip);
    // The Windows writer formats the detail level but omits it from the table.
    sprintf(detail, "%d", m_lod);

    // A fullscreen configuration consumes Window lines without writing them.
    DisplayOption options[] =
    {
        { fullscreen, "Window", 0 },
        { false, "Resolution", resolution },
        { false, "DrawDll", m_renderDll->m_pName },
        { false, "ColorDepth", depth },
        { false, "ShadowDetail", shadows },
        { false, "TextureResolution", texture },
        { false, 0, 0 }
    };
    char text[256];
    while (line && *line)
    {
        char* next = strchr(line, '\n');
        if (!next)
            next = strchr(line, '\r');
        if (next)
            ++next;
        else
            next = line + strlen(line);

        bool found = false;
        for (int i = 0; options[i].name; ++i)
        {
            if (!memicmp(line, options[i].name, strlen(options[i].name)))
            {
                found = true;
                if (!options[i].handled)
                {
                    WriteDisplayOption(file, options, i, text);
                    break;
                }
            }
        }
        if (!found)
            g_pSysFile->WriteTo(file, line, next - line);
        line = next;
    }
    for (int i = 0; options[i].name; ++i)
    {
        if (!options[i].handled)
        {
            WriteDisplayOption(file, options, i, text);
        }
    }
    g_pSysFile->Close(file);
    delete[] data;
    return true;
}

void ZSysInterfaceWin::InitConfiguration()
{
    m_configuration = new CConfigurationWin;
}

void ZSysInterfaceWin::SRand(int seed, char* file, int line)
{
    TransferLog(&seed, sizeof(seed), 1, file, line);
    m_seed = seed;
}

int ZSysInterfaceWin::Rand(char* file, int line)
{
    int result = NextRand();
    int value = result;
    TransferLog(&value, sizeof(value), 1, file, line);
    return result;
}

float ZSysInterfaceWin::FRand(char* file, int line)
{
    return RandFraction(this, file, line);
}

int ZSysInterfaceWin::TransferLog(void* data, int size, int type, char* file, int line)
{
    if (m_playFile.Length())
        return ReadLog(data, size, type, file, line);
    if (m_recordFile.Length())
        return WriteLog(data, size, type, file, line);
    return 0;
}

void ZSysInterfaceWin::StartRecording(const char* path)
{
    m_recordFile = path;
    m_playbackStopped = false;
}

void ZSysInterfaceWin::StartPlayback(const char* path)
{
    m_playFile = path;
    m_playbackStopped = false;
}

void ZSysInterfaceWin::StopPlayback()
{
    m_playFile = "";
    if (m_logBuffer)
    {
        delete[] m_logBuffer;
        m_logBuffer = 0;
    }
}

void ZSysInterfaceWin::StopRecording()
{
    FlushRecording();
    m_recordFile = "";
}

void ZSysInterfaceWin::TransferInitialState(char* file, int line)
{
    // Replay records contain the original build's source file and line.
    SRand((int)g_pSysInterface->TimeStampCounter("Z:\\code\\engine\\system\\_wintel\\sysinterfacewintel.cpp", 2734), file, line);
    TransferLog(m_keys, sizeof(m_keys), 3, file, line);
    TransferLog(m_scanKeys, sizeof(m_scanKeys), 7, file, line);
    TransferLog(&m_wheelUnitsPerStep, sizeof(m_wheelUnitsPerStep), 4, file, line);
    TransferLog(m_mousePosition, sizeof(m_mousePosition), 5, file, line);
    TransferLog(m_mouseDelta, sizeof(m_mouseDelta), 8, file, line);
    TransferLog(&m_tickRate, sizeof(m_tickRate), 6, file, line);
}

void ZSysInterfaceWin::FlushRecording()
{
    if (m_recordFile.Length())
        g_pSysFile->Save(m_recordFile, m_logBuffer, m_logCursor - m_logBuffer, 0);
    if (m_logBuffer)
        delete[] m_logBuffer;
    m_logBuffer = 0;
    m_logCursor = 0;
    m_logSize = 0;
}

int ZSysInterfaceWin::WriteLog(void* data, int size, int type, char* file, int line)
{
    if (m_recordFile.Length())
    {
        const int bufferSize = 500000000;
        if (!m_logBuffer)
        {
            m_logBuffer = new char[bufferSize];
            m_logCursor = m_logBuffer;
            m_logSize = bufferSize;
        }
        int used = m_logCursor - m_logBuffer;
        if (used + size + 1008u >= m_logSize)
        {
            m_logSize = used;
            return 0;
        }
        char* start = m_logCursor;
        *reinterpret_cast<int*>(m_logCursor) = type;
        m_logCursor += sizeof(int);
        *reinterpret_cast<int*>(m_logCursor) = size;
        m_logCursor += sizeof(int);
        strcpy(m_logCursor, file);
        m_logCursor += strlen(file) + 1;
        *reinterpret_cast<int*>(m_logCursor) = line;
        m_logCursor += sizeof(int);
        memcpy(m_logCursor, data, size);
        m_logCursor += size;
        if (m_saveRecordRuntime)
            g_pSysFile->Append(m_recordFile, start, m_logCursor - start);
        return m_logCursor - m_logBuffer;
    }
    return 0;
}

int ZSysInterfaceWin::ReadLog(void* data, int size, int type, char* file, int line)
{
    if (m_playbackStopped || !m_playFile.Length())
        return 0;
    if (!m_logBuffer)
    {
        m_logSize = g_pSysFile->GetSize(m_playFile, false);
        if (m_logSize <= 0)
        {
            m_playbackStopped = true;
            return 0;
        }
        m_logBuffer = new char[m_logSize];
        m_logCursor = m_logBuffer;
        g_pSysFile->Load(m_playFile, m_logBuffer, m_logSize, 0, false);
    }
    if (m_logCursor - m_logBuffer >= m_logSize)
    {
        m_playbackStopped = true;
        return 0;
    }
    int recordType = *reinterpret_cast<int*>(m_logCursor);
    m_logCursor += sizeof(int);
    int recordSize = *reinterpret_cast<int*>(m_logCursor);
    m_logCursor += sizeof(int);
    char* recordFile = m_logCursor;
    m_logCursor += strlen(recordFile) + 1;
    // Playback skips the recorded line number and compares the filename.
    m_logCursor += sizeof(int);
    if (type != recordType || size != recordSize || stricmp(file, recordFile))
    {
        m_playbackStopped = true;
        return 0;
    }
    char* payload = m_logCursor;
    m_logCursor += recordSize;
    memcpy(data, payload, size);
    return m_logCursor - m_logBuffer;
}

void ZSysInterfaceWin::StartReplay(const char* recordFile, const char* playFile)
{
    if (playFile && *playFile)
        static_cast<ZSysInterfaceWin*>(g_pSysInterface)->StartPlayback(playFile);
    else if (recordFile && *recordFile)
        static_cast<ZSysInterfaceWin*>(g_pSysInterface)->StartRecording(recordFile);
}

void ZSysInterfaceWin::EndReplay()
{
    static_cast<ZSysInterfaceWin*>(g_pSysInterface)->StopRecording();
    static_cast<ZSysInterfaceWin*>(g_pSysInterface)->StopPlayback();
}

void ZSysInterfaceWin::Reserved160(unsigned int, unsigned int)
{
}

int ZSysInterfaceWin::Reserved164(unsigned int, unsigned int)
{
    return 0;
}

void ZSysInterfaceWin::Reserved168()
{
}

void ZSysInterfaceWin::Reserved16C()
{
}

void ZSysInterfaceWin::Reserved170()
{
}
