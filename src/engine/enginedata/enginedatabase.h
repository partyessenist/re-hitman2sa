#ifndef REH2_Z_ENGINE_DATA_BASE_H
#define REH2_Z_ENGINE_DATA_BASE_H

#include "engine/target.h"
#include "engine/ref.h"
#include "geombuffer.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zstring.h"
#include "engine/timetype.h"

class ResourceCollection;

enum ALLOCSEQUENCESTATUS
{
    AS_ZIPLOAD,
    AS_DLCLOAD,
    AS_TEXTURE,
    AS_GEOMS,
    AS_DATABLOCKS,
    AS_INIT,
    AS_INCLUDESCENE
};

struct SGeomTypeCount
{
    unsigned int m_lGeomType;
    unsigned int m_lGeomCount;
    unsigned int m_lNoNeedExtraGeom;
};

class ZMaterialDesc;

struct SMakeGeomDynamic
{
    REF rGeom;
    unsigned int lControl;
};

class DBLK;
template<int Capacity, class T> class ZStackArray;
typedef ZStackArray<1000, SMakeGeomDynamic> MakeDynArray;

struct ZBaseGeomListHeader
{
    unsigned char m_cTypeLens[8];
    unsigned char m_cUsedLen;
    unsigned char m_cPoolLen;
    unsigned short m_sDummy;
};

// The used length counts DWORDs. Odd blocks begin with a link to the
// next block. The remaining entries are inclusive pairs with tagged pointers.
struct SGeomPairRecursion
{
    ZBaseGeomListHeader* DpInsertList;
    unsigned int* pCur;
    unsigned int* pCurEnd;
    ZBaseGeom* pSingle;

    ZBaseGeom* ReadGeom();
    ZBaseGeom* ReadGeom(unsigned int& tagged);
    void ReadRange(ZBaseGeom*& first, ZBaseGeom*& last);

    // Keep block setup inside InitPair and NextPair. VC6 otherwise outlines just
    // this operation on the third pass in ZROOM::FreeGeomsLists.
    void InitPair(unsigned int list)
    {
        DpInsertList = reinterpret_cast<ZBaseGeomListHeader*>(list);
        while (DpInsertList && DpInsertList->m_cUsedLen < 2)
        {
            if (!(DpInsertList->m_cUsedLen & 1))
            {
                DpInsertList = 0;
                break;
            }
            DpInsertList = *reinterpret_cast<ZBaseGeomListHeader**>(DpInsertList + 1);
        }
        pCur = 0;
        if (DpInsertList)
        {
            pCur = reinterpret_cast<unsigned int*>(DpInsertList + 1);
            if (DpInsertList->m_cUsedLen & 1)
                ++pCur;
            pCurEnd = reinterpret_cast<unsigned int*>(DpInsertList + 1) + DpInsertList->m_cUsedLen;
        }
    }

    void NextPair()
    {
        if (pCur == pCurEnd)
        {
            pCur = 0;
            while (DpInsertList && (DpInsertList->m_cUsedLen & 1))
            {
                DpInsertList = *reinterpret_cast<ZBaseGeomListHeader**>(DpInsertList + 1);
                if (DpInsertList && DpInsertList->m_cUsedLen >= 2)
                {
                    pCur = reinterpret_cast<unsigned int*>(DpInsertList + 1);
                    if (DpInsertList->m_cUsedLen & 1)
                        ++pCur;
                    pCurEnd = reinterpret_cast<unsigned int*>(DpInsertList + 1) + DpInsertList->m_cUsedLen;
                    break;
                }
            }
        }
    }
};

static inline bool InPackedBuffer(const void* pointer, const void* packed)
{
    const char* buffer = static_cast<const char*>(packed);
    if (pointer >= buffer && buffer != 0 &&
        pointer < buffer + ZSysMem::AllocSize(buffer))
        return true;
    return false;
}

class CConsoleCommand;
class CCom;
class CGlobalCom;
class ZGEOM;
class CHUNKFILE;
class CListUser;
class ZCAMERA;
class REFTAB;
class STRREFTAB;
class ZEngineGeomControl;
class ZEventBase;
class ZBaseConRout;
class ZSoundObject;
class ZROUTCLASSINFO;
class ZCLASSINFO;
class ZGROUP;
class ZSaveClass;
class ZSaveGame;
class ZLoadGame;
template<class V> class ZPStrHash;
struct SCompiledGeom;
class ZROOM;

#pragma pack(push, 1)
class ZEventList;
class LINKSORTREFTAB;

class ZGEOMCLASSINFO;
class ZInputActions;
class MMCHK;

// PS2 descriptor 1752. Windows packs the initial pair of flags into two bytes.
struct NewScene
{
    bool _bNew;
    bool _bPush;
    char _SceneName[126];
    LINKREFTAB* _pBigFiles;
    ZROOM* _pRoot;
    REF _rEnvionmentRef;
    LINKSORTREFTAB* _pRouts[32];
    REFTAB* _pDisplayRouts;
    LINKSORTREFTAB* _ppZCameras;
    ZGEOMCLASSINFO* _pClassFirst;
    ZGEOMCLASSINFO* _pClassLast;
    char* _pZMsgStrings[1026];
    ZPStrHash<unsigned int>* _pMessageHash;
    CCom* _pSceneCom;
    TIMETYPE _FrameTime;
    TIMETYPE _PreFrameTime;
    TIMETYPE _ActTime;
    ZInputActions* _pInputActions;
    MMCHK* _pAllGroupsMMChk;
    REFTAB32* _pMaterialDescs;
    char* _pStaticBuffer;
    CHUNKFILE* _pPackedAnims;
    ZGeomBuffer* _pGeomBuffer;
    unsigned int _lLockMinMax;
    void* _pPackedTreeData;
    ZEventList* _pFrameUpdateList;
};

class ZTimeUpdateElement
{
public:
    REF m_rEvent;
    int m_lPrio;
    TIMETYPE m_fUpdateTime;
    ZTimeUpdateElement* m_pPrv;
    ZTimeUpdateElement* m_pNxt;
};

class ZTimeUpdateList
{
public:
    ZTimeUpdateList();
    ZTimeUpdateElement* First() const { return m_first; }
    ZTimeUpdateElement* AddSort(unsigned int ref, int priority);
    virtual void SetTime(ZTimeUpdateElement* element, TIMETYPE time);
    virtual ZTimeUpdateElement* Find(unsigned int ref);
    void Remove(unsigned int ref);
    void LinkBefore(ZTimeUpdateElement* before, ZTimeUpdateElement* element);
    void Relink(ZTimeUpdateElement* element);
    void Unlink(ZTimeUpdateElement* element);
    void Remove(ZTimeUpdateElement* element);
    virtual unsigned int Count();
    void Clear();

private:
    ZTimeUpdateElement m_elements[128];
    ZTimeUpdateElement* m_first;
    unsigned int m_capacity;
    unsigned int m_count;
};

#if defined(REH2_ENGINEDATABASE_EXPORTS) || defined(REH2_ENGINEDATABASE_IMPLEMENTATION)
class __declspec(dllexport) ZEngineDataBase
#else
class ZEngineDataBase
#endif
{
public:
    ZEngineDataBase(const char* path);
    ~ZEngineDataBase();
    void CountNrGeoms(unsigned int& count, unsigned int& bytes, SGeomTypeCount* types, unsigned int entries);
    void HandleLoadGameFailure();
    void CreateGeoms(REFTAB* refs, MakeDynArray* dynamic, const char* data, const char* strings, REFTAB* eventData);
    void CreateRoomTrees();
    void InitializeSimpleMalloc();
    void CloseSimpleMalloc();
    void FreeDlcFiles();
    void CreateBoundTrees();
    void CreateGeomClassInfoData();
    ZMaterialDesc* GetMaterialDesc(unsigned int key);
    static void __fastcall ScratchedDisk();
    void ControlSceneChange();
    bool SaveGame(unsigned int slot);
    bool DeleteSaveGame(unsigned int slot);
    bool LoadGame(unsigned int slot);
    void LoadGame1();
    void LoadGame2();
    void AllocSequence(CHUNKFILE* file);
    void StartUp();
    void TimerUpdate();
    void MainLoop(bool updateRender);
    unsigned short AddGeomResource(const char* name, unsigned int id);
    void DeleteSceneChunk(CHUNKFILE* chunk);
    void FrameUpdate();
    ZROOM* AllocRootGroup();
    void GetDLCFiles(CHUNKFILE* chunk);
    void AddDlc(const char* name);
    void RemapCreatedDataBlock(DBLK* block, const unsigned int* geomRefs,
                               unsigned int count, const unsigned int* messages);
    void MakeDynamicGeomsDynamic(MakeDynArray* geoms);
    void MakeAutoAssignGeomsAutoAssign(MakeDynArray* geoms);
    void CheckAndInitRefs();
    void MarkRunTime();
    bool IsDerivedFrom(unsigned int type, unsigned int base);
    void LoadRoomTrees();
    void LoadBoundTrees();
    void LoadSoundGraph();
    void CreateSoundGraph();
    void DeleteBoundTrees();
    void CheckAndRemoveRefs();
    void DeleteAllGeoms();
    void FreeLightTable();
    void MarkNonRunTime();
    void AddDebugCommands();
    void RemoveDebugCommands();
    void CloseDown();
    bool CallBack(int source, int name, int value);
    bool CheckBaseGeomPtr(void* address);
    void NewEventClass(ZEventBase* event);
    void DeleteEventClass(ZEventBase* event);
    void DeleteEvent(ZGEOM* owner, ZEventBase* event);
    void AddEventToUpdateLists(ZEventBase* event, unsigned int mask);
    void RemoveEventFromUpdateLists(ZEventBase* event, unsigned int mask);
    ZEventBase* AllocGeomCallEvent(ZGEOM* owner);
    ZGEOMCLASSINFO* GetClassInfo(unsigned int type);
    ZCLASSINFO* GetClassInfo(const char* name, int kind);
    ZBaseConRout* AllocRout(const char* name, ZGEOM* owner, ZROUTCLASSINFO* info);
    void SetOnlyEventUpdate(ZEventBase* event) { m_pOnlyEventUpdate = event; }
    ZEventBase* GetOnlyEventUpdate() { return m_pOnlyEventUpdate; }
    ZEngineGeomControl* GetEngineGeomControl() { return m_pEngineGeomControl; }
    bool SceneChangeUpdate() const { return m_bSceneChange; }
    bool IsPaused() { return m_bPause; }
    unsigned int GetNextAnimId();
    void PauseScene(bool pause);
    bool IsPureWorldFile() { return m_bWorldFile; }
    void DeleteCheck(void* pointer);

    bool CheckInPackBuffer(const void* pointer)
    {
        if (pointer >= m_pStaticBuffer && m_pStaticBuffer &&
            pointer < m_pStaticBuffer + ZSysMem::AllocSize(m_pStaticBuffer))
            return true;
        return false;
    }

    bool CheckInAnimBuffer(const void* pointer)
    {
        const void* buffer = m_pPackedAnims;
        return InPackedBuffer(pointer, buffer);
    }

    void SetPackTime(bool packTime) { m_bPackTime = packTime; }
    bool GetPackTime() { return m_bPackTime; }
    CListUser* GetListUser() { return m_pListUser; }
    void UpdateListUserInfoEditor(REFTAB* refs);
    void LockMinMax();
    void UnlockMinMax();
    REH2_GAME_IMPORT bool MinMaxLocked();
    void LockEventCreation();
    void UnlockEventCreation();
    bool EventCreationLocked();
    void EnableResources();
    void DisableResources();
    bool ResourcesDisabled();
    REH2_GAME_IMPORT char* GetStaticBuffer();
    REH2_GAME_IMPORT char* GetAnimBuffer();
    REH2_GAME_IMPORT bool IsLoading();
    void SaveComVals(ZSaveGame* save);
    void LoadComVals(ZLoadGame* load);
    void CalcAllMinMax();
    void ClearSaveLoadFlags();
    void ConnectGates();
    void CalcAllMinMax(REFTAB* refs);
    int GetSceneDepth() const;
    const char* GetSceneName();
    NewScene* PushScene(const char* name);
    void PopScene();
    void PopAllScenes();
    CGlobalCom* GetGlobalCom();
    REH2_GAME_IMPORT CCom* GetSceneCom();
    REH2_GAME_IMPORT bool RunTime();
    REFTAB* GetMaterialDescTab();
    REH2_GAME_IMPORT ZSoundObject* SRefToPtr(SREF ref);
    SREF SPtrToRef(ZSoundObject* sound);
    REH2_GAME_IMPORT REF GeomPtrToRef(ZBaseGeom* geometry);
    REH2_GAME_IMPORT REF GeomPtrToRef(ZGEOM* geometry);
    REH2_GAME_IMPORT ZBaseGeom* GeomRefToBasePtr(unsigned int id);
    REH2_GAME_IMPORT ZGEOM* GeomRefToPtr(unsigned int id);
    bool CheckGRefActive(unsigned int id);
    void InitAllocSequencePercent(CHUNKFILE* file, bool param);
    float SetAllocSequencePercent(ALLOCSEQUENCESTATUS status, const char* name, float percent);
    void EndAllocSequencePercent(CHUNKFILE* file);
    void SaveMsgs(ZSaveGame* save);
    void LoadMsgs(ZLoadGame* load);
    REH2_GAME_IMPORT void RegisterZDefine(const char* definition, char* file, int line);
    REH2_GAME_IMPORT unsigned short RegisterZMsg(const char* name, unsigned int requested, char* file, int line);
    void InitializeGeoms(REFTAB* refs);
    void GetZDefines(const char* names, const void* data);
    REH2_GAME_IMPORT const char* GetZMsgName(unsigned short id);
    bool ForceExtraGeom();
    void SetSaveObject(ZSaveClass* saveObject);
    void GetDefaultDLCFiles(STRREFTAB* files);

protected:
    MYSTR CalcCacheFileName(const char* extension);
    unsigned int GetRoomColiTreeSize();
    void GetRoomColiTreeData(void* buffer, unsigned int size);
    unsigned int GetRoomInsideTreeSize();
    void GetRoomInsideTreeData(void* buffer, unsigned int size);
    unsigned int GetTreesSize();
    void GetTreesData(void* buffer, unsigned int size);
    unsigned int GetStaticSize();
    void GetStaticData(void* buffer, unsigned int size);
    unsigned int GetPrimsSize();
    void GetPrimsData(void* buffer, unsigned int size);
    unsigned int GetGeomsSize();
    void GetGeomsData(void* buffer, unsigned int size);
    unsigned int GetTextureSize();
    void GetTextureData(void* buffer, unsigned int size);
    unsigned int GetSoundDataSize();
    void GetSoundData(void* buffer, unsigned int size);
    unsigned int GetWaveDataSize();
    void GetWaveData(void* buffer, unsigned int size);
    unsigned int GetWaveHeaderDataSize();
    void GetWaveHeaderData(void* buffer, unsigned int size);
    unsigned int GetAnimsSize();
    void GetAnimsData(void* buffer, unsigned int size);
    unsigned int GetGeomFilesSize();
    void GetGeomFilesData(void* buffer, unsigned int size);
    unsigned int GetSoundGraphSize();
    void GetSoundGraphData(void* buffer, unsigned int size);
    void FreeMsgValues();
    void FreeRoutsLists();
    void SendPushPopCommand(bool push);
    void DumpUsedResources();
    void FreeSceneMemory();
    void PopValues(NewScene* scene);
    void PushValues(NewScene* scene);
    void CheckAndMakeStaticContainer();
    ZCAMERA* CreateDefaultCam(ZCAMERA* camera);
    ZGROUP* CorrectEditorDestGroup(SCompiledGeom* compiledGeom, ZGROUP* group);

public:
    ZSaveClass* m_pSaveObject;
    ZGeomBuffer* m_pGeomBuffer;
    REFTAB* m_pDeletedNonRuntimeEvents;
    unsigned int m_lEventCount;
    REF m_rDebugGeom;
    REF m_rParticleControllerGeom;
    LINKREFTAB m_SceneStack;
    CHUNKFILE* m_pPackedAnims;
    REFTAB* m_pRouts[32];
    ZEventList* m_pFrameUpdateList;
    ZTimeUpdateList m_TimeUpdateList;
    ZROOM* m_pRoot;
    float m_fEvenOutTimers;
    ResourceCollection* m_pLocaleResources;
    unsigned int m_lPackedTreeDataLength;
    void* m_pPackedTreeData;
    REFTAB32 m_rtMaterialDescs;
    bool m_bInfAmmo;
    bool m_bLightDisplay;
    bool m_bCameraDisplay;
    bool m_bSoundDisplay;

private:
    bool m_bPause;
    TIMETYPE m_fPauseStart;

    // Inferred from the direct loading flag writes and event walks in ZGeomBuffer.
    friend class ZGeomBuffer;

protected:
    char* m_pRoomColiTreeData;
    char* m_pRoomInsideTreeData;
    bool m_bSceneChange;
    bool m_bLoading;
    bool m_bWorldFile;
    bool m_bRunTime;
    bool m_bEventCreationLock;
    bool m_bPackTime;
    float m_fDisplayPercent;
    int m_lLockMinMax;
    MYSTR m_FileName;
    enum { MessageSlots = 1026 };
    char* m_pZMsgStrings[MessageSlots];
    ZPStrHash<unsigned int>* m_pZMessageHash;
    unsigned int m_iNumRegisteredMessages;
    char* m_pStaticBuffer;
    CCom m_SceneCom;
    int m_lSceneDepth;
    ZEventBase* m_pFirstEvent;
    unsigned int m_lNrEvents;
    ZEngineGeomControl* m_pEngineGeomControl;
    CListUser* m_pListUser;
    unsigned int m_lDisableResources;

private:
    unsigned int m_AnimIdCount;
    ZEventBase* m_pOnlyEventUpdate;

public:
    // The Windows build adds 22 command pointers after m_pOnlyEventUpdate.
    CConsoleCommand* m_cmdReload;
    CConsoleCommand* m_cmdCams;
    CConsoleCommand* m_cmdKillScript;
    CConsoleCommand* m_cmdReloadScripts;
    CConsoleCommand* m_cmdScriptStatus;
    CConsoleCommand* m_cmdGlobals;
    CConsoleCommand* m_cmdZDefines;
    CConsoleCommand* m_cmdMsg;
    CConsoleCommand* m_cmdHira;
    CConsoleCommand* m_cmdDir;
    CConsoleCommand* m_cmdHiraClip;
    CConsoleCommand* m_cmdDirClip;
    CConsoleCommand* m_cmdDump;
    CConsoleCommand* m_cmdInfAmmo;
    CConsoleCommand* m_cmdXpressQuit;
    CConsoleCommand* m_cmdEnableCUI;
    CConsoleCommand* m_cmdDisableCUI;
    CConsoleCommand* m_cmdDumpTrees;
    CConsoleCommand* m_cmdDumpGeomMem;
    CConsoleCommand* m_cmdDumpEventMem;
    CConsoleCommand* m_cmdDumpFrameUpdate;
    CConsoleCommand* m_cmdDumpUsedResources;
};
#pragma pack(pop)

#ifdef REH2_SOURCE_FILE
// Inferred wrapper. Each unit supplies the original file spelling.
// The line belongs to that source revision and can be passed by a caller.
#define REH2_REGISTER_MESSAGE(name, line) \
    (g_pSysInterface->m_engine->RegisterZMsg((name), 0, REH2_SOURCE_FILE, (line)))
#endif

#endif
