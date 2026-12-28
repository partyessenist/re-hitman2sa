#ifndef REH2_SYSINTERFACE_H
#define REH2_SYSINTERFACE_H

#include "engine/target.h"
#include "engine/timetype.h"
#include "engine/zstdlib/zstring.h"

class ZDllBase;
class ZSoundDllBase;
class CConfiguration;
class ZSaveGame;
class ZLoadGame;
class ZRender;
class ZInputActions;
struct HINSTANCE__;
struct HWND__;
struct SInputList;
class ZOffsetAlloc;
class ZRenderBaseDll;
class CConsoleCommand;
class CConsole;
class CSharedCom;
class ZEngineDataBase;

#pragma pack(push, 1)
// KeyDat uses an eight-byte stride on SLUS and five bytes on Windows.
// The eight Windows fields follow the bit positions in SLUS type 582.
struct KeyDat
{
    float dKeyLastTappedTime;
    struct Flags
    {
        bool bClearOnTime : 1;
        bool bClearAtTest : 1;
        bool bClearTapAtTest : 1;
        bool bClearDoubleAtTest : 1;
        bool bDoubleClick : 1;
        bool bKeyDownTap : 1;
        bool bKeyDownTapActions : 1;
        bool bKeyDown : 1;
    } flags;
};

// Observed Windows fields and virtual slots shared by the engine and renderer.
class ZSysInterface
{
public:
    explicit ZSysInterface(HINSTANCE__* instance);
    virtual void Save(ZSaveGame* save);
    virtual void Load(ZLoadGame* load);
    virtual void SetProgressBarRect(float x, float y, float width, float height);
    virtual void LockRefs();
    virtual void UnlockRefs();
    virtual ~ZSysInterface();
    virtual void Init() = 0;
    virtual void PrintStatus(bool shortReport) = 0;
    virtual void InitializeScripts();
    virtual bool ProcessMessages(HWND__* window) = 0;
    // Descriptive Windows slot name. SLUS stores the flag directly.
    virtual void RequestClose() = 0;
    virtual void CloseDown() = 0;
    virtual void CloseAllWindows() = 0;
    virtual void ReloadScriptDll() = 0;
    virtual void SendWindowMessage(unsigned int id, void* data, unsigned int size) = 0;
    virtual ZDllBase* LoadDll(const char* name) = 0;
    virtual bool FreeDll(ZDllBase* dll) = 0;
    virtual void RestartDisplay() = 0;
    virtual void CloseEngineData() = 0;
    virtual void ParseOptions();
    virtual bool GetOption(const char* name, char** value) const;
    virtual void SetOption(const char* name, const char* value);
    virtual void RemoveOption(const char* name);
    virtual void ParseOptionLine(const char* line, char* name, char* args);
    virtual bool ReadIniFile(const char* filename);
    virtual void LoadConfiguration();
    virtual CConfiguration* GetConfiguration();
    virtual void InitConfiguration() = 0;
    virtual void InitKeyMap() = 0;
    virtual void ClearKeyMap() = 0;
    virtual bool CheckKeyAlways(int key) = 0;
    virtual bool CheckKeyTapAlways(int key) = 0;
    virtual MYSTR GetKeyName(int key) = 0;
    virtual unsigned short GetCharacter(int key) = 0;
    virtual bool IsControllerConnected(unsigned int controller);
    virtual void SetGameName(const char* name) = 0;
    virtual void SetEngineData(ZEngineDataBase* database) = 0;
    virtual MYSTR StreamFile() const;
    virtual MYSTR ProjectPath() const;
    virtual MYSTR DatabasePath() const;
    virtual MYSTR ProjectName() const;
    virtual MYSTR WorldPath() const;
    virtual MYSTR DataPath() const;
    virtual MYSTR ScenesPath() const;
    virtual MYSTR MastersPath() const;
    virtual MYSTR SoundsPath() const;
    virtual MYSTR TexturePath() const;
    virtual MYSTR LocalePath() const;
    virtual MYSTR SaveGamePath() const;
    virtual MYSTR ConvertFileName(const char* name) = 0;
    virtual MYSTR CorrectSceneFileName(const char* filename);
    virtual void SetCmdLine(const char* commandLine);
    virtual void RunMain(char* commandLine) = 0;
    virtual bool RunMainOnce(bool update) = 0;
    virtual void DumpAutoShots() = 0;
    virtual void GetFrameTime() = 0;
    virtual TIMETYPE GetTime() = 0;
    virtual void StillFrame() = 0;
    virtual void ClearTime() = 0;
    virtual void ResetTime() = 0;
    virtual void CalcCycSec() = 0;
    virtual void Sleep(float milliseconds) = 0;
    // Earlier Windows passes a cycle count and optional name. Retail folds both returns.
    virtual void StartCounter(__int64 time, const char* name) = 0;
    virtual void StopCounter(__int64 time, const char* name) = 0;
    virtual ZSysInterface* BeforeFormat();
    virtual int __cdecl Vsprintf(char* buffer, const char* format, char* args);
    virtual int __cdecl SPrintF(char* buffer, const char* format, ...);
    virtual void RegisterCommand(CConsoleCommand* command);
    virtual void UnregisterCommand(CConsoleCommand* command);
    virtual void ExecuteCommand(const char* value);
    virtual CConsole* GetConsole();
    virtual void SRand(int seed, char* file, int line);
    virtual int Rand(char* file, int line);
    virtual float FRand(char* file, int line);
    virtual float FRand1(char* file, int line);
    virtual __int64 TimeStampCounter(char* file, int line) = 0;
    int NextRand()
    {
        m_seed = m_seed * 69069u + 1;
        return (m_seed >> 8) & 0x7fff;
    }
    void InitActionMap();
    void FreeActionMap();
    char* AllocString(unsigned short length);
    void FreeString(const char* string);
    void NormalizePath(MYSTR* path);

    double m_elapsedSeconds;
    double m_clockSeconds;
    TIMETYPE m_time;
    float m_value;
    TIMETYPE m_previousTime;
    unsigned char m_unknown_0020[4];
    float m_lastKeyClear;
    TIMETYPE m_actTime;
    float m_displayDelta;
    TIMETYPE m_eventTime;
    unsigned int m_renderPasses;
    TIMETYPE m_frameTime;
    TIMETYPE m_preFrameTime;
    float m_frameDelta;
    TIMETYPE m_timeAdjustment;
    TIMETYPE m_timer;
    float m_movementRate;
    float m_tickRate;
    bool m_closeRequested;
    bool m_unknown_0055;
    bool m_alwaysPack;
    bool m_fullscreen;
    bool m_displayMemory;
    bool m_displayTimeBar;
    bool m_enableDebugOptions;
    bool m_stitchEnabled;
    bool m_blood;
    bool m_pathfinderInfo;
    bool m_enableScriptRTC;
    bool m_disableOptions;
    bool m_useGameController;
    bool m_enableP5;
    bool m_useDirectInputMouse;
    bool m_useDirectInputKeyboard;
    int m_displayWidth;
    int m_displayHeight;
    int m_pendingWidth;
    int m_pendingHeight;
    int m_colorBits;
    int m_pendingColorBits;
    int m_windowLeft;
    int m_windowTop;
    int m_backColor;
    int m_ambientColor;
    unsigned int m_shadowDetail;
    unsigned int m_textureMip;
    int m_lod;
    ZEngineDataBase* m_engine;
    unsigned int m_unknown_009c;
    MYSTR m_executableDirectory;
    MYSTR m_projectPath;
    MYSTR m_defaultScene;
    MYSTR m_projectFile;
    MYSTR m_pathA;
    MYSTR m_scriptIfDllName;
    MYSTR m_configFile;
    // These four dormant strings occupy the earlier replay interval
    // between ConfigFile and LocaleFile. Active Windows replay paths
    // now belong to ZSysInterfaceWin. The original order here is uncertain.
    MYSTR m_pathB;
    MYSTR m_pathC;
    MYSTR m_pathD;
    MYSTR m_pathE;
    MYSTR m_localeFile;
    MYSTR m_streamFile;
    MYSTR m_windowTitle;
    int m_heroControlMode;
    float m_progressBar[4];
    bool m_refsLocked;
    bool m_disableLight;
    bool m_enableCheats;
    unsigned char m_unknown_07b7;
    int m_valueA;
    int m_valueB;
    float m_timers;
    float m_debug;
    // Earlier Windows toggles this word with the info command.
    unsigned int m_info;
    HINSTANCE__* m_context;
    unsigned char m_unknown_07d0[4];
    HWND__* m_messageWindow;
    HWND__* m_window;
    unsigned int m_unknown_07dc;
    // Inferred names. Position accumulates X, Y and wheel movement.
    unsigned int m_wheelUnitsPerStep;
    float m_mousePosition[3];
    float m_mouseDelta[3];
    unsigned int m_unknown_07fc;
    float m_keyInterval;
    KeyDat m_keys[256];
    KeyDat m_scanKeys[512];
    ZInputActions* m_actions;
    SInputList* m_inputLists;
    ZRender* m_currentRender;
    unsigned char m_unknown_1710[4];
    MYSTR m_masterProject;
    MYSTR m_cmdLine;
    MYSTR m_iniFile;
    bool m_displaySettingsChanged;
    unsigned char m_unknown_1895;
    bool m_suppressWindowRefresh;
    bool m_renderEnabled;
    unsigned char m_unknown_1898;
    bool m_disableConfig;
    unsigned char m_unknown_189a[2];
    union
    {
        ZDllBase* m_module;
        ZSoundDllBase* m_sound;
    };
    union
    {
        ZDllBase* m_renderDll;
        ZRenderBaseDll* m_renderer;
    };
    // The earlier Windows startup loads DirectPlayDll into the third
    // module slot. Retail still clears and releases it.
    ZDllBase* m_directPlayDll;
    unsigned int m_loadGameSlot;
    unsigned char m_unknown_18ac[8];
    MYSTR m_consoleCommands;
    CConsole* m_console;
    bool m_scriptDebug;
    bool m_scriptDebugPrint;
    bool m_debugInputMode;
    bool m_playbackStopped;
    float m_timeMultiplier;
    // Focus sets 0 or 1. Profiling takes and releases an extra activation.
    int m_activationCount;
    CSharedCom* m_options;
    int m_seed;
    CConfiguration* m_configuration;
    ZOffsetAlloc* m_stringAllocator;
    char* m_stringBuffer;
    bool m_seedSet;
};
#pragma pack(pop)

extern REH2_GAME_IMPORT ZSysInterface* g_pSysInterface;

#endif
