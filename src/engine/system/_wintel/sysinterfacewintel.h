#ifndef REH2_SYSINTERFACEWINTEL_H
#define REH2_SYSINTERFACEWINTEL_H

#include "engine/system/sysinterface.h"
#include "engine/zstdlib/reftab.h"

class ZDllBase;
struct HINSTANCE__;

// Provisional Windows subclass. The base table ends at +0x12c.
// Only overrides and extension slots used by recovered methods are shown.
#pragma pack(push, 1)
class ZSysInterfaceWin : public ZSysInterface
{
public:
    ZSysInterfaceWin(HINSTANCE__* instance);
    virtual void Save(ZSaveGame* save);
    virtual void Load(ZLoadGame* load);
    virtual ~ZSysInterfaceWin();
    virtual void Init();
    virtual void PrintStatus(bool shortReport);
    virtual void InitializeScripts();
    virtual void ParseOptions();
    virtual bool ProcessMessages(HWND__* window);
    virtual void RequestClose();
    virtual void CloseDown();
    virtual void CloseAllWindows();
    virtual void ReloadScriptDll();
    virtual void SendWindowMessage(unsigned int id, void* data, unsigned int size);
    virtual ZDllBase* LoadDll(const char* name);
    virtual bool FreeDll(ZDllBase* dll);
    virtual void RestartDisplay();
    virtual void CloseEngineData();
    virtual void InitConfiguration();
    virtual void InitKeyMap();
    virtual void ClearKeyMap();
    virtual bool CheckKeyAlways(int key);
    virtual bool CheckKeyTapAlways(int key);
    virtual MYSTR GetKeyName(int key);
    virtual unsigned short GetCharacter(int key);
    virtual void SetGameName(const char* name);
    virtual MYSTR ConvertFileName(const char* name);
    virtual void RunMain(char* commandLine);
    virtual bool RunMainOnce(bool update);
    virtual void DumpAutoShots();
    virtual void GetFrameTime();
    virtual TIMETYPE GetTime();
    virtual void StillFrame();
    virtual void ClearTime();
    virtual void ResetTime();
    virtual void CalcCycSec();
    virtual void Sleep(float milliseconds);
    // Earlier Windows passes a cycle count and optional name. Retail folds both returns.
    virtual void StartCounter(__int64 time, const char* name);
    virtual void StopCounter(__int64 time, const char* name);
    virtual void SetEngineData(ZEngineDataBase* database);
    virtual __int64 TimeStampCounter(char* file, int line);
    virtual void SRand(int seed, char* file, int line);
    virtual int Rand(char* file, int line);
    // Inferred folded override, based on the code and multiplier order.
    virtual float FRand(char* file, int line);
    virtual void NotifyDestroy(ZDllBase* dll);
    virtual bool CheckKey(int key);
    virtual bool CheckKeyTap(int key);
    // The two DoubleClick names are inferred from the KeyDat bits.
    virtual bool CheckKeyDoubleClick(int key);
    virtual bool CheckAsyncKey(int key);
    virtual bool CheckScanKey(int key);
    virtual bool CheckScanKeyTap(int key);
    virtual bool CheckScanKeyDoubleClick(int key);
    virtual bool CheckScanKeyAlways(int key);
    virtual bool CheckScanKeyTapAlways(int key);
    virtual bool SaveOptions();
    virtual void Use(ZDllBase* object);
    virtual void Reserved160(unsigned int, unsigned int);  // ret 8. Argument types unknown.
    virtual int Reserved164(unsigned int, unsigned int);  // Zero result and ret 8.
    virtual void Reserved168();
    virtual void Reserved16C();
    virtual void Reserved170();
    // Candidate for the earlier DebugKeyEnabled(int) slot. Retail key checks omit the call.
    virtual bool Reserved174(unsigned int) { return false; }
    virtual int TransferLog(void* data, int size, int type, char* file, int line);

    void InitDll(ZDllBase*& dll, const char* name);
    void EndDll(ZDllBase*& dll);
    void CleanupDlls();
    void Restart();
    void RestartAll();
    bool StartUpMain();
    bool MainWindowInit();
    void GuardedMainLoop(bool update);
    void NormalMainLoop(bool update);
    void UpdateWindowTitle();
    int ReadLog(void* data, int size, int type, char* file, int line);
    int WriteLog(void* data, int size, int type, char* file, int line);

    void StartRecording(const char* path);
    void StartPlayback(const char* path);
    void StopPlayback();
    void StopRecording();
    void TransferInitialState(char* file, int line);
    void FlushRecording();
    void StartReplay(const char* recordFile, const char* playFile);
    void EndReplay();

private:
    inline void SetPackPath(const char* path);

public:
    bool m_pendingFullscreen;
    bool m_usePerformanceCounter;
    unsigned int m_counter;
    MYSTR m_rendererName;
    MYSTR m_packPath;
    MYSTR m_textureExtension;
    MYSTR m_scriptDllName;
    MYSTR m_directPlayDllName;
    MYSTR m_soundDllName;
    MYSTR m_localeDllName;
    MYSTR m_packFile;
    REFTAB32 m_loadedDlls;
    ZDllBase* m_engineDataDll;
    unsigned int m_windowClass;
    bool m_processingMessages;
    MYSTR m_errorLog;
    unsigned int m_exceptionCount;
    MYSTR m_gameName;
    MYSTR m_screenshot;
    __int64 m_ticks;
    double m_smoothedDelta;
    void (ZSysInterfaceWin::*m_frame)(bool);
    bool m_stillFrame;
    bool m_useTryCatchMainLoop;
    bool m_initialized;
    unsigned char m_unknown_1faf;
    MYSTR m_recordFile;
    MYSTR m_recordOption;
    MYSTR m_playOption;
    MYSTR m_playFile;
    bool m_saveRecordRuntime;
    char* m_logBuffer;
    char* m_logCursor;
    int m_logSize;
};
#pragma pack(pop)

#endif
