#define REH2_ENGINEDATABASE_IMPLEMENTATION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\enginedata\\enginedatabase.cpp"

#include "engine/system/module_debug.h"
#include "engine/zstdlib/ccom_read.inl"
#include "enginedatabase.h"
#include "engine/zstdlib/zstring.h"
#include "engine/timetype_math.inl"
#include "zsaveclass.h"
#include "resourcecollection.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/zstdlib/zexception.h"
#include "engine/geomsbase/zmaterialdescriptor.h"
#include "engine/audio/audio.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/iozip.h"
#include "engine/zstdlib/chunk.h"
#include "engine/zstdlib/align16.h"
#include "engine/zstdlib/ztreftab.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/zstdlib/zbasegeom_prim.h"
#include "ListUser.h"
#include "engine/system/sysfile.h"
#include "engine/zstdlib/zhash.h"
#include "eventlist.h"
#include "frameupdatetimer.h"
#include "engine/system/syscom.h"
#include "engine/zstdlib/consolecommand.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zgate.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/zstdlib/zbasegeom_inline.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/geomsbase/zgeom_init.h"
#include "engine/system/sysmemnew.h"

#include "engine/SDL_Engine/Glacier/scriptdll.h"
#include "engine/system/_wintel/sysinterfacewintel.h"

#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savetables.h"
#include "engine/system/cconfiguration.h"
#include "engine/system/actions.h"
#include "engine/zstdlib/strreftab.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ZEngineGeomControl EngineGeomControl;

ZTimeUpdateList::ZTimeUpdateList()
{
    m_first = 0;
    m_capacity = 128;
    m_count = 0;
}

ZTimeUpdateElement* ZTimeUpdateList::AddSort(unsigned int ref, int priority)
{
    if (m_count < m_capacity)
    {
        ZTimeUpdateElement* element = &m_elements[m_count];
        element->m_lPrio = priority;
        element->m_fUpdateTime = TIMETYPE();
        element->m_rEvent = ref;
        ++m_count;
        ZTimeUpdateElement* before = m_first;
        while (before && !before->m_fUpdateTime.secs && priority >= before->m_lPrio)
            before = before->m_pNxt;
        LinkBefore(before, element);
        return element;
    }
    return 0;
}

void ZTimeUpdateList::SetTime(ZTimeUpdateElement* element, TIMETYPE time)
{
    element->m_fUpdateTime = time;
    ZTimeUpdateElement* before = m_first;
    while (before && (time.secs > before->m_fUpdateTime.secs ||
           (time.secs == before->m_fUpdateTime.secs && element->m_lPrio >= before->m_lPrio)))
        before = before->m_pNxt;
    Unlink(element);
    LinkBefore(before, element);
}

ZTimeUpdateElement* ZTimeUpdateList::Find(unsigned int ref)
{
    for (ZTimeUpdateElement* element = m_first; element; element = element->m_pNxt)
        if (element->m_rEvent == ref)
            return element;
    return 0;
}

void ZTimeUpdateList::Remove(unsigned int ref)
{
    // Removing by reference only clears the reference. The pointer overload compacts storage.
    ZTimeUpdateElement* element = Find(ref);
    if (element)
        element->m_rEvent = 0;
}

inline void ZTimeUpdateList::Relink(ZTimeUpdateElement* element)
{
    if (element->m_pPrv)
        element->m_pPrv->m_pNxt = element;
    else
        m_first = element;
    if (element->m_pNxt)
        element->m_pNxt->m_pPrv = element;
}

void ZTimeUpdateList::LinkBefore(ZTimeUpdateElement* before, ZTimeUpdateElement* element)
{
    if (!before)
    {
        if (m_first)
        {
            ZTimeUpdateElement* last = m_first;
            while (last->m_pNxt)
                last = last->m_pNxt;
            element->m_pPrv = last;
            element->m_pNxt = 0;
            last->m_pNxt = element;
        }
        else
        {
            element->m_pPrv = 0;
            element->m_pNxt = 0;
            m_first = element;
        }
    }
    else
    {
        element->m_pPrv = before->m_pPrv;
        element->m_pNxt = before;
        Relink(element);
    }
}

void ZTimeUpdateList::Unlink(ZTimeUpdateElement* element)
{
    if (element->m_pPrv)
        element->m_pPrv->m_pNxt = element->m_pNxt;
    else
        m_first = element->m_pNxt;
    if (element->m_pNxt)
        element->m_pNxt->m_pPrv = element->m_pPrv;
}

void ZTimeUpdateList::Remove(ZTimeUpdateElement* element)
{
    Unlink(element);
    --m_count;
    if (element - m_elements != m_count)
    {
        // Move the entire last slot, then repair both neighboring links.
        memcpy(element, &m_elements[m_count], sizeof(*element));
        Relink(element);
    }
}

unsigned int ZTimeUpdateList::Count()
{
    return m_count;
}

void ZTimeUpdateList::Clear()
{
    m_first = 0;
    m_count = 0;
}

ZEngineDataBase::ZEngineDataBase(const char* path)
    : m_rDebugGeom(0), m_rParticleControllerGeom(0),
      m_SceneStack(8, sizeof(NewScene) / 4), m_bPackTime(false), m_pOnlyEventUpdate(0)
{
    // The Windows build passes the same original filename and line to both virtuals.
    char* source = REH2_SOURCE_FILE;
    g_pSysInterface->SRand((int)g_pSysInterface->TimeStampCounter(source, 260), source, 260);
    m_lDisableResources = 0;
    m_pRoomColiTreeData = 0;
    m_pRoomInsideTreeData = 0;
    m_pListUser = 0;
    m_pEngineGeomControl = &EngineGeomControl;
    m_pFirstEvent = 0;
    m_lNrEvents = 0;
    m_AnimIdCount = 1;
    m_bRunTime = false;
    m_bLoading = false;
    m_lLockMinMax = 0;
    m_bEventCreationLock = false;
    m_FileName = path;
    m_bPause = false;
    m_pGeomBuffer = 0;
    m_bInfAmmo = false;
    m_bLightDisplay = false;
    m_bCameraDisplay = false;
    m_bSoundDisplay = false;
    m_pPackedAnims = 0;
    m_pStaticBuffer = 0;
    m_pPackedTreeData = 0;
    m_lPackedTreeDataLength = 0;
    m_pRoot = 0;
    memset(m_pRouts, 0, sizeof(m_pRouts));
    m_bSceneChange = false;
    memset(m_pZMsgStrings, 0, sizeof(m_pZMsgStrings));
    m_iNumRegisteredMessages = 0;
    m_pZMessageHash = 0;
    m_lSceneDepth = 0;
    m_bWorldFile = false;
    m_pDeletedNonRuntimeEvents = 0;
    m_lEventCount = 0;
    m_pFrameUpdateList = 0;
    m_cmdReload = 0;
    m_cmdCams = 0;
    m_cmdKillScript = 0;
    m_cmdReloadScripts = 0;
    m_cmdScriptStatus = 0;
    m_cmdGlobals = 0;
    m_cmdZDefines = 0;
    m_cmdMsg = 0;
    m_cmdHira = 0;
    m_cmdDir = 0;
    m_cmdHiraClip = 0;
    m_cmdDirClip = 0;
    m_cmdDump = 0;
    m_cmdInfAmmo = 0;
    m_cmdXpressQuit = 0;
    m_cmdEnableCUI = 0;
    m_cmdDisableCUI = 0;
    m_cmdDumpTrees = 0;
    m_cmdDumpGeomMem = 0;
    m_cmdDumpEventMem = 0;
    m_cmdDumpFrameUpdate = 0;
    m_cmdDumpUsedResources = 0;
    m_fEvenOutTimers = 0.0f;
    m_pLocaleResources = new ResourceCollection;
    if (!stricmpend(m_FileName, ".WLD") || !stricmpend(m_FileName, ".WL2"))
        m_bWorldFile = true;
}

ZEngineDataBase::~ZEngineDataBase()
{
    delete m_pLocaleResources;
    FreeRoutsLists();
    DeleteBoundTrees();
    DeleteAllGeoms();
    FreeLightTable();

    LINKREFTAB* stack = &m_SceneStack;
    if (stack)
    {
        RefRun run;
        stack->RunInitNxtRef(&run);
        while (unsigned int* entry = stack->RunNxtRefPtr(&run))
        {
            NewScene* scene = reinterpret_cast<NewScene*>(entry + 1);
            delete scene->_ppZCameras;
        }
    }
    if (m_pStaticBuffer)
    {
        char* buffer = m_pStaticBuffer;
        m_pStaticBuffer = 0;
        delete buffer;
    }
    if (m_pPackedAnims)
        delete m_pPackedAnims;
    FreeMsgValues();
    if (m_pRoomColiTreeData)
    {
        delete m_pRoomColiTreeData;
        m_pRoomColiTreeData = 0;
    }
    if (m_pRoomInsideTreeData)
    {
        delete m_pRoomInsideTreeData;
        m_pRoomInsideTreeData = 0;
    }
}

char* ZEngineDataBase::GetStaticBuffer()
{
    return m_pStaticBuffer;
}

char* ZEngineDataBase::GetAnimBuffer()
{
    return reinterpret_cast<char*>(m_pPackedAnims);
}

void ZEngineDataBase::NewEventClass(ZEventBase* event)
{
    event->m_order = m_lEventCount++;
    ++m_lNrEvents;
    if (m_pFirstEvent)
        m_pFirstEvent->m_next = event;
    event->m_next = 0;
    event->m_prev = m_pFirstEvent;
    m_pFirstEvent = event;
    if (m_bRunTime)
        event->m_flags |= EventFlag::CreatedAtRunTime;
}

void ZEngineDataBase::DeleteEventClass(ZEventBase* event)
{
    if (event->m_next)
        event->m_next->m_prev = event->m_prev;
    else
        m_pFirstEvent = event->m_prev;
    if (event->m_prev)
        event->m_prev->m_next = event->m_next;
    event->m_next = 0;
    event->m_prev = 0;
    if (!(event->m_flags & EventFlag::CreatedAtRunTime) && m_pDeletedNonRuntimeEvents)
        m_pDeletedNonRuntimeEvents->Add(event->m_order);
    --m_lNrEvents;
}

#include "engine/eventsbase/zshotactivate.h"

bool ZEngineDataBase::SaveGame(unsigned int slot)
{
    char* buffer = new char[10000000];
    const ZBaseGeom* geom = g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom;
    while (geom)
    {
        const_cast<ZBaseGeom*>(geom)->SaveCleanup(true);
        g_pSysInterface->m_engine->m_pRoot->RecurGetNext(&geom);
    }

    REF* entry = m_SceneStack.GetRefPtrNr(0);
    MYSTR scene = reinterpret_cast<NewScene*>(entry + 1)->_SceneName;
    MYSTR path = g_pSysInterface->ScenesPath();
    int offset = strlen(path);
    if (memicmp(scene, path, offset))
        offset = 0;
    if (scene[offset] == '\\' || scene[offset] == '/')
        ++offset;

    bool result;
    {
        ZSaveGame save(buffer, 10000000);
        save.SetBufferRange(ST_VERSIONANDSCENENAME, ST_VERSIONANDSCENENAME);
        save.SetBufferNr(ST_VERSIONANDSCENENAME);
        save << 64u;
        save << (static_cast<char*>(scene) + offset);
        result = save.Save(slot, 1);
    }
    {
        ZSaveGame save(buffer, 10000000);
        save.SetBufferRange(ST_DELETEDNONRUNTIMEGENGEOMS, ST_SOUNDDLL);
        if (g_pSysInterface->m_sound)
            g_pSysInterface->m_sound->Save(&save);
        m_pGeomBuffer->Save(&save);
        if (g_pSysInterface->m_renderer)
            g_pSysInterface->m_renderer->Save(&save);
        if (g_pScriptDll)
            static_cast<ZScriptDll*>(g_pScriptDll)->Save(&save);
        save.SetBufferNr(ST_ATTACHTABLE);
        g_pSysInterface->m_actions->Save(&save);
        SaveZShotActivateList(save);
        result |= save.Save(slot, 3);
    }
    {
        ZSaveGame save(buffer, 10000000);
        save.SetBufferRange(ST_INFOBLOCK, ST_MESSAGES);
        save.SetBufferNr(ST_INFOBLOCK);
        save << m_bPause;
        save << m_fPauseStart;
        save << m_AnimIdCount;
        save << m_bInfAmmo;
        g_pSysInterface->Save(&save);
        SaveComVals(&save);
        SaveMsgs(&save);
        result |= save.Save(slot, 2);
    }

    delete[] buffer;
    geom = g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom;
    while (geom)
    {
        const_cast<ZBaseGeom*>(geom)->SaveCleanup(false);
        g_pSysInterface->m_engine->m_pRoot->RecurGetNext(&geom);
    }
    return result;
}

bool ZEngineDataBase::DeleteSaveGame(unsigned int slot)
{
    char path[1024];
    for (int i = 1; i <= 3; ++i)
    {
        sprintf(path, "%s\\%d.%d", g_pSysInterface->SaveGamePath().operator char*(), slot, i);
        g_pSysFile->Delete(path);
        if (g_pSysFile->Exists(path, false))
            return false;
    }
    return true;
}

bool ZEngineDataBase::LoadGame(unsigned int slot)
{
    char buffer[30000];
    ZLoadGame load(buffer, sizeof(buffer));
    load.Load(slot, 1);
    load.SetBufferRange(ST_VERSIONANDSCENENAME, ST_VERSIONANDSCENENAME);
    load.SetBufferNr(ST_VERSIONANDSCENENAME);
    char* scene;
    int version;
    load >> version;
    if (version != 64)
        goto failed;
    scene = 0;
    load >> &scene;
    if (!scene)
        goto failed;
    PopAllScenes();
    PushScene(scene);
    g_pSysInterface->m_loadGameSlot = slot;
    delete[] scene;
    return true;

failed:
    return false;
}

void ZEngineDataBase::LoadGame1()
{
    if (g_pSysInterface->m_loadGameSlot)
    {
        char buffer[30000];
        ZLoadGame load(buffer, sizeof(buffer));
        load.Load(g_pSysInterface->m_loadGameSlot, 2);
        load.SetBufferRange(ST_INFOBLOCK, ST_MESSAGES);
        load.SetBufferNr(ST_INFOBLOCK);
        m_bLoading = true;
        load >> m_bPause;
        load >> m_fPauseStart;
        load >> m_AnimIdCount;
        load >> m_bInfAmmo;
        g_pSysInterface->Load(&load);
        LoadComVals(&load);
        LoadMsgs(&load);
        g_pSysInterface->GetConfiguration()->Load();
    }
}

void ZEngineDataBase::LoadGame2()
{
    if (g_pSysInterface->m_loadGameSlot)
    {
        char* buffer = new char[10000000];
        g_pSysInterface->UnlockRefs();
        ZLoadGame load(buffer, 10000000);
        load.SetBufferRange(ST_DELETEDNONRUNTIMEGENGEOMS, ST_SOUNDDLL);
        load.Load(g_pSysInterface->m_loadGameSlot, 3);
        if (g_pSysInterface->m_renderer)
            g_pSysInterface->m_renderer->Load(&load);
        if (g_pSysInterface->m_sound)
            g_pSysInterface->m_sound->Load(&load);
        m_pGeomBuffer->Load(&load);
        if (g_pSysInterface->m_renderer)
            g_pSysInterface->m_renderer->Load2(&load);
        if (g_pScriptDll)
            static_cast<ZScriptDll*>(g_pScriptDll)->Load(&load);
        load.SetBufferNr(ST_ATTACHTABLE);
        g_pSysInterface->m_actions->Load(&load);
        LoadZShotActivateList(load);
        g_pSysInterface->m_loadGameSlot = 0;
        g_pSysInterface->LockRefs();
        m_bLoading = false;
        delete[] buffer;
        m_pFrameUpdateList->RemoveAddEvents();
        const ZBaseGeom* geom = g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom;
        while (geom)
        {
            if ((geom->Control() & BaseGeomControl::AutoRoomAssign) &&
                (geom->Control() & BaseGeomControl::Dynamic) &&
                !(geom->Control() & BaseGeomControl::NotVisible))
                g_pSysInterface->m_engine->m_pEngineGeomControl->GeomMoved(const_cast<ZBaseGeom*>(geom));
            g_pSysInterface->m_engine->m_pRoot->RecurGetNext(&geom);
        }
    }
}

bool ZEngineDataBase::IsLoading()
{
    return m_bLoading;
}

void ZEngineDataBase::SaveComVals(ZSaveGame* save)
{
    save->SetBufferNr(ST_COMVALS);
    g_pSysInterface->m_engine->GetSceneCom()->Save(save);
    g_pSysInterface->m_engine->GetGlobalCom()->Save(save);
}

void ZEngineDataBase::LoadComVals(ZLoadGame* load)
{
    load->SetBufferNr(ST_COMVALS);
    g_pSysInterface->m_engine->GetSceneCom()->Load(load);
    g_pSysInterface->m_engine->GetGlobalCom()->Load(load);
}

NewScene* ZEngineDataBase::PushScene(const char* name)
{
    if (!name || !*name)
        return 0;
    NewScene* scene = reinterpret_cast<NewScene*>(m_SceneStack.AddStart(1));
    memset(scene, 0, sizeof(NewScene));
    scene->_bNew = true;
    scene->_bPush = true;
    strcpy(scene->_SceneName, name);
    while (char* slash = strchr(scene->_SceneName, '/'))
        *slash = '\\';
    m_bSceneChange = true;
    return scene;
}

void ZEngineDataBase::PopScene()
{
    NewScene* scene = 0;
    LINKREFTAB* stack = &m_SceneStack;
    if (stack)
    {
        RefRun run;
        stack->RunInitNxtRef(&run);
        while (unsigned int* entry = stack->RunNxtRefPtr(&run))
        {
            scene = reinterpret_cast<NewScene*>(entry + 1);
            if (scene->_bPush)
            {
                if (scene->_bNew)
                {
                    // The pending push has not been applied yet. Cancel it.
                    scene->_SceneName[0] = 0;
                    stack->RunDelRef(&run);
                    return;
                }
                break;
            }
        }
    }
    if (scene)
    {
        scene->_bPush = false;
        scene->_bNew = true;
        scene->_SceneName[0] = 0;
        m_bSceneChange = true;
        m_rDebugGeom = 0;
    }
}

void ZEngineDataBase::PopAllScenes()
{
    for (int i = GetSceneDepth(); i > 0; --i)
        PopScene();
}

void ZEngineDataBase::LockMinMax()
{
    ++m_lLockMinMax;
}

void ZEngineDataBase::UnlockMinMax()
{
    --m_lLockMinMax;
}

bool ZEngineDataBase::MinMaxLocked()
{
    return m_lLockMinMax > 0 ? true : false;
}

void ZEngineDataBase::LockEventCreation()
{
    m_bEventCreationLock = true;
}

void ZEngineDataBase::UnlockEventCreation()
{
    m_bEventCreationLock = false;
}

bool ZEngineDataBase::EventCreationLocked()
{
    return m_bEventCreationLock;
}

void ZEngineDataBase::CalcAllMinMax()
{
    if (!m_lLockMinMax && g_pSysInterface->m_engine->m_pRoot)
        g_pSysInterface->m_engine->m_pRoot->CalcCenSizeRecur();
}

void ZEngineDataBase::ClearSaveLoadFlags()
{
    const ZBaseGeom* geom = g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom;
    while (geom)
    {
        const_cast<ZBaseGeom*>(geom)->SetControlDirect(0, BaseGeomControl::SaveGeometry);
        g_pSysInterface->m_engine->m_pRoot->RecurGetNext(&geom);
    }
}

void ZEngineDataBase::ConnectGates()
{
    const ZBaseGeom* geom = g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom;
    while (geom)
    {
        if (geom->IsDerivedFrom(ZGATE::TypeID))
            static_cast<ZGATE*>(geom->m_pExtraGeom)->LinkToOtherGates();
        g_pSysInterface->m_engine->m_pRoot->RecurGetNext(&geom);
    }
}

void ZEngineDataBase::CalcAllMinMax(REFTAB* refs)
{
    // Mark shared ancestors once and visit the deepest groups first.
    PRIOREFTAB groups(32, 0);
    RefRun run;
    if (refs)
    {
        refs->RunInitNxtRef(&run);
        unsigned int ref = refs->RunNxtRef(&run);
        while (run._RunPtr)
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
            if (geom)
            {
                if (!(geom->GetType() & GeomType::Group))
                {
                    geom->CalcCenSize(false);
                    geom = geom->Parent();
                }
                while (geom)
                {
                    ZGROUP* group = static_cast<ZGROUP*>(geom->m_pExtraGeom);
                    if (group->GroupControl() & ZGROUP::BoundsQueued)
                        break;
                    group->SetGroupControl(ZGROUP::BoundsQueued, 0);
                    groups.AddPrio(reinterpret_cast<unsigned int>(group), group->GroupDepth());
                    geom = geom->Parent();
                }
            }
            ref = refs->RunNxtRef(&run);
        }
    }
    groups.Sort();
    groups.RunInitPrevRef(&run);
    ZGROUP* group = reinterpret_cast<ZGROUP*>(groups.RunPrevRef(&run));
    while (run._RunPtr)
    {
        group->CalcCenSize();
        group->SetGroupControl(0, ZGROUP::BoundsQueued);
        group = reinterpret_cast<ZGROUP*>(groups.RunPrevRef(&run));
    }
}

int ZEngineDataBase::GetSceneDepth() const
{
    return m_lSceneDepth;
}

const char* ZEngineDataBase::GetSceneName()
{
    return m_FileName;
}

void ZEngineDataBase::PauseScene(bool pause)
{
    if (m_bPause == pause)
        return;
    if (pause)
    {
        m_fPauseStart = g_pSysInterface->m_actTime;
    }
    else
    {
        g_pSysInterface->m_timeAdjustment += m_fPauseStart - g_pSysInterface->m_actTime;
    }
    m_bPause = pause;
}

MYSTR ZEngineDataBase::CalcCacheFileName(const char* extension)
{
    MYSTR name(m_FileName);
    char* file = strrchr(name, '\\');
    if (!file)
        file = name;
    if (strlen(name) && !strchr(file, '.'))
        name += ".gms";

    if (stricmpend(name, ".gms"))
    {
        if (stricmpend(name, ".zip"))
            return "";
        char* slash = strrchr(name, '\\');
        if (!slash)
            return "";
        MYSTR archive(slash + 1);
        *slash = 0;
        name += "\\Cache\\";
        name += archive;
    }
    if (extension)
        memcpy(strrchr(name, '.') + 1, extension, 3);
    return name;
}

unsigned int ZEngineDataBase::GetRoomColiTreeSize()
{
    MYSTR path = CalcCacheFileName("rmc");
    return g_pSysFile->GetSize(path, false);
}

void ZEngineDataBase::GetRoomColiTreeData(void* buffer, unsigned int size)
{
    MYSTR path = CalcCacheFileName("rmc");
    g_pSysFile->Load(path, buffer, size, 0, false);
}

unsigned int ZEngineDataBase::GetRoomInsideTreeSize()
{
    MYSTR path = CalcCacheFileName("rmi");
    return g_pSysFile->GetSize(path, false);
}

void ZEngineDataBase::GetRoomInsideTreeData(void* buffer, unsigned int size)
{
    MYSTR path = CalcCacheFileName("rmi");
    g_pSysFile->Load(path, buffer, size, 0, false);
}

unsigned int ZEngineDataBase::GetTreesSize()
{
    MYSTR path = CalcCacheFileName("oct");
    return g_pSysFile->GetSize(path, false);
}

void ZEngineDataBase::GetTreesData(void* buffer, unsigned int size)
{
    MYSTR path = CalcCacheFileName("oct");
    g_pSysFile->Load(path, buffer, size, 0, false);
}

unsigned int ZEngineDataBase::GetStaticSize()
{
    MYSTR path = CalcCacheFileName("buf");
    return g_pSysFile->GetSize(path, false);
}

void ZEngineDataBase::GetStaticData(void* buffer, unsigned int size)
{
    MYSTR path = CalcCacheFileName("buf");
    g_pSysFile->Load(path, buffer, size, 0, false);
    SetAllocSequencePercent(AS_TEXTURE, 0, 0.29f);
}

unsigned int ZEngineDataBase::GetPrimsSize()
{
    MYSTR path = CalcCacheFileName("prm");
    return g_pSysFile->GetSize(path, false);
}

void ZEngineDataBase::GetPrimsData(void* buffer, unsigned int size)
{
    MYSTR path = CalcCacheFileName("prm");
    g_pSysFile->Load(path, buffer, size, 0, false);
    SetAllocSequencePercent(AS_TEXTURE, 0, 0.42f);
}

unsigned int ZEngineDataBase::GetGeomsSize()
{
    MYSTR path = CalcCacheFileName("gms");
    return g_pSysFile->GetSize(path, false);
}

void ZEngineDataBase::GetGeomsData(void* buffer, unsigned int size)
{
    MYSTR path = CalcCacheFileName("gms");
    g_pSysFile->Load(path, buffer, size, 0, false);
    SetAllocSequencePercent(AS_TEXTURE, 0, 0.86f);
}

unsigned int ZEngineDataBase::GetTextureSize()
{
    MYSTR path = CalcCacheFileName("tex");
    return g_pSysFile->GetSize(path, false);
}

void ZEngineDataBase::GetTextureData(void* buffer, unsigned int size)
{
    SetAllocSequencePercent(AS_TEXTURE, 0, 0.0f);
    MYSTR path = CalcCacheFileName("tex");
    g_pSysFile->Load(path, buffer, size, 0, false);
    SetAllocSequencePercent(AS_TEXTURE, 0, 0.15f);
}

unsigned int ZEngineDataBase::GetSoundDataSize()
{
    MYSTR path = CalcCacheFileName("snd");
    return g_pSysFile->GetSize(path, false);
}

void ZEngineDataBase::GetSoundData(void* buffer, unsigned int size)
{
    MYSTR path = CalcCacheFileName("snd");
    g_pSysFile->Load(path, buffer, size, 0, false);
    SetAllocSequencePercent(AS_TEXTURE, 0, 0.57f);
}

unsigned int ZEngineDataBase::GetWaveDataSize()
{
    MYSTR path = CalcCacheFileName("wav");
    return g_pSysFile->GetSize(path, false);
}

void ZEngineDataBase::GetWaveData(void* buffer, unsigned int size)
{
    MYSTR path = CalcCacheFileName("wav");
    g_pSysFile->Load(path, buffer, size, 0, false);
}

unsigned int ZEngineDataBase::GetWaveHeaderDataSize()
{
    MYSTR path = CalcCacheFileName("whd");
    return g_pSysFile->GetSize(path, false);
}

void ZEngineDataBase::GetWaveHeaderData(void* buffer, unsigned int size)
{
    MYSTR path = CalcCacheFileName("whd");
    g_pSysFile->Load(path, buffer, size, 0, false);
}

unsigned int ZEngineDataBase::GetAnimsSize()
{
    MYSTR path = CalcCacheFileName("anm");
    return g_pSysFile->GetSize(path, false);
}

void ZEngineDataBase::GetAnimsData(void* buffer, unsigned int size)
{
    MYSTR path = CalcCacheFileName("anm");
    g_pSysFile->Load(path, buffer, size, 0, false);
    SetAllocSequencePercent(AS_TEXTURE, 0, 0.71f);
}

unsigned int ZEngineDataBase::GetGeomFilesSize()
{
    MYSTR path = CalcCacheFileName("zgf");
    return g_pSysFile->GetSize(path, false);
}

void ZEngineDataBase::GetGeomFilesData(void* buffer, unsigned int size)
{
    MYSTR path = CalcCacheFileName("zgf");
    g_pSysFile->Load(path, buffer, size, 0, false);
    SetAllocSequencePercent(AS_TEXTURE, 0, 1.0f);
}

unsigned int ZEngineDataBase::GetSoundGraphSize()
{
    MYSTR path = CalcCacheFileName("sgp");
    return g_pSysFile->GetSize(path, false);
}

void ZEngineDataBase::GetSoundGraphData(void* buffer, unsigned int size)
{
    MYSTR path = CalcCacheFileName("sgp");
    g_pSysFile->Load(path, buffer, size, 0, false);
}

void ZEngineDataBase::SetSaveObject(ZSaveClass* saveObject)
{
    m_pSaveObject = saveObject;
}

void ZEngineDataBase::GetDefaultDLCFiles(STRREFTAB*)
{
}

ZROOM* ZEngineDataBase::AllocRootGroup()
{
    ZBaseGeom* root = g_pSysInterface->m_engine->m_pGeomBuffer->AllocGeom("ROOT", "ZROOM", 0, 0);
    return static_cast<ZROOM*>(root->m_pExtraGeom);
}

void ZEngineDataBase::AddDlc(const char* name)
{
    g_pSysInterface->LoadDll(name);
}

void ZEngineDataBase::GetDLCFiles(CHUNKFILE* chunk)
{
    if (!chunk)
    {
        STRREFTAB files(32, 0);
        GetDefaultDLCFiles(&files);
        RefRun run;
        files.RunInitNxtRef(&run);
        for (unsigned int ref = files.RunNxtRef(&run); run._RunPtr; ref = files.RunNxtRef(&run))
            AddDlc(reinterpret_cast<const char*>(ref));
    }
    else
    {
        CHUNKFILE* dlc = chunk->FindChild(0x46434c44);
        char* name = static_cast<char*>(dlc->Data());
        int count = dlc->CountData();
        for (int i = 0; i != count; ++i)
        {
            SetAllocSequencePercent(AS_DLCLOAD, 0, static_cast<float>(i) / (count - 1));
            if (stricmp(name + strlen(name) - 3, "mbi") && stricmp(name + strlen(name) - 3, "loc"))
                AddDlc(name);
            name += strlen(name) + 1;
        }
    }
    CreateGeomClassInfoData();
}

ZGROUP* ZEngineDataBase::CorrectEditorDestGroup(SCompiledGeom*, ZGROUP* group)
{
    return group;
}

void ZEngineDataBase::RemapCreatedDataBlock(DBLK* block, const unsigned int* geomRefs,
                                            unsigned int count, const unsigned int* messages)
{
    block->LookupRemap(geomRefs, count, messages, 0, false);
}

// SLUS 0x23c330. VC6 eliminates the call before GeomPtrToRef.
void ValidateGeom(ZBaseGeom*)
{
}

bool ZEngineDataBase::ForceExtraGeom()
{
    return true;
}

#include "packedgeoms.h"
#include "packedgeomref.h"
#include "engine/zstdlib/dbdata.h"

// Provisional name for a deferred data pair.
struct GeomDataBlock
{
    ZBaseGeom* geom;
    DataBlockHeader* data;
};

static inline void RemapBlockOnce(ZEngineDataBase* engine, DataBlockHeader* packed, DBLK* block,
                                  const REF* refs, unsigned int count, const unsigned int* messages)
{
    if (!(packed->control & DataBlockHeader::Remapped))
    {
        packed->control |= DataBlockHeader::Remapped;
        engine->RemapCreatedDataBlock(block, refs, count, messages);
    }
}

void ZEngineDataBase::CreateGeoms(REFTAB* refs, MakeDynArray* dynamic, const char* data,
                                  const char* strings, REFTAB* eventData)
{
    unsigned int color = g_pSysMem->SetMemColor(0x808080);
    g_pSysInterface->InitializeScripts();
    MarkNonRunTime();
    char* buffer = const_cast<char*>(data);
    SPackedGeomsHeader* header = reinterpret_cast<SPackedGeomsHeader*>(buffer);
    unsigned int typesOffset = header->StartQuad[SPackedGeomsHeader::GeomTypes];
    PackedGeomArray<SGeomTypeCount>* typeTable =
        PackedGeomArray<SGeomTypeCount>::At(buffer, typesOffset);
    SGeomTypeCount* types = typeTable->Entries();
    unsigned int nTypes = typeTable->count;
    unsigned int count = 0;
    unsigned int bytes = 0;
    CountNrGeoms(count, bytes, types, nTypes);

    unsigned int messagesOffset = header->StartQuad[SPackedGeomsHeader::Messages];
    unsigned int messageCount = *reinterpret_cast<unsigned int*>(buffer + messagesOffset);
    // Entry zero holds the count. DBLK message references index from one.
    const unsigned int* messages = reinterpret_cast<const unsigned int*>(buffer + messagesOffset);
    // The packed total precedes alignment of individual event allocations.
    unsigned int eventSize = header->StartQuad[SPackedGeomsHeader::EventBytes];
    unsigned int* messageMap = static_cast<unsigned int*>(_alloca((messageCount + 1) * sizeof(unsigned int)));
    unsigned int treeOffset = header->StartQuad[SPackedGeomsHeader::Tree];
    const PackedGeomArray<SPackedGeomsTree>* hierarchy =
        PackedGeomArray<SPackedGeomsTree>::At(buffer, treeOffset);
    const SPackedGeomsTree* tree = hierarchy->Entries();
    unsigned int geomCount = hierarchy->count;
    ZStackArray<8192, GeomDataBlock> blocks;
    ZStackArray<512, GeomDataBlock> scripts;
    REF* geomRefs = static_cast<REF*>(_alloca(geomCount * sizeof(REF)));
    for (unsigned int i = 0; i != messageCount; ++i)
    {
        char* message = buffer + messages[i + 1];
        messageMap[i + 1] = REH2_REGISTER_MESSAGE(message, 1398);
    }

    unsigned int countersOffset = header->StartQuad[SPackedGeomsHeader::GroupCounters];
    const SGeomTypeCounters* origin =
        PackedGeomArray<SGeomTypeCounters>::At(buffer, countersOffset)->Entries();
    SGeomTypeOffsets offsets[256];
    SGeomTypeOffsets* dest = offsets;
    // PS2 0x23c608 and 0x23c7e0 use a one-based group number.
    unsigned int groupIndex = 1;
    bool needSpace = true;
    if (!m_pGeomBuffer)
        m_pGeomBuffer = new ZGeomBuffer(count * sizeof(ZBaseGeom), bytes, 0x7800, eventSize + 0x46000);
    g_pSysInterface->m_engine->m_pGeomBuffer->m_eventData = eventData;
    if (!m_pRoot)
    {
        m_pRoot = AllocRootGroup();
        if (m_pRoot)
            m_pRoot->MakeDynamicContainer(true);
    }
    ZGROUP* parent = m_pRoot;

    for (i = 0; i != geomCount; ++i)
    {
        SetAllocSequencePercent(AS_GEOMS, 0, static_cast<float>(i) / geomCount);
        unsigned int offset = tree[i].lCompiledGeomOffset;
        unsigned int up = offset >> SPackedGeomsTree::AscendShift;
        while (up--)
        {
            --dest;
            parent = static_cast<ZGROUP*>(parent->Parent());
        }
        if (needSpace)
        {
            unsigned int total = 0;
            const unsigned int* counts = origin[groupIndex - 1].m_lTypeCounters;
            for (unsigned int j = 0; j != BGLT_SIZE * eGDLT_SIZE; ++j)
                total += *counts++;
            ZBaseGeom* next = m_pGeomBuffer->AllocBaseGeomsSpace(total);
            counts = origin[groupIndex - 1].m_lTypeCounters;
            for (j = 0; j != BGLT_SIZE * eGDLT_SIZE; ++j, ++counts)
            {
                unsigned int members = *counts;
                if (members)
                {
                    dest->GeomTypeBasePtrs[j] = next;
                    next += members;
                }
                else
                    dest->GeomTypeBasePtrs[j] = 0;
            }
            needSpace = false;
        }
        SCompiledGeom* compiled = reinterpret_cast<SCompiledGeom*>(
            buffer + (offset & SPackedGeomsTree::WordIndexMask) * sizeof(unsigned int));
        const char* name = strings + compiled->lOffsetName;
        unsigned int index = GetBaseGeomListType(compiled->lGeomType,
            compiled->lGeomAndGroupCon & SCompiledGeom::GeomControl) +
            compiled->cAssumedGeomDrawList * BGLT_SIZE;
        ZBaseGeom* geom = dest->GeomTypeBasePtrs[index]++;
        if (ForceExtraGeom() || !compiled->CanExtraGeomBeZero())
        {
            g_pSysInterface->m_engine->m_pGeomBuffer->AllocGeom(name, compiled->lGeomType, geom);
            ZGEOM* created = geom->m_pExtraGeom;
            geom->m_pExtraGeom->RegisterInstance(created->m_classInfo->m_lSceneInstanceCount++);
        }
        g_pSysInterface->m_engine->m_pGeomBuffer->LockGeomCreation();
        g_pSysInterface->m_engine->LockEventCreation();
        const float* pos = reinterpret_cast<float*>(buffer + compiled->lOffsetPos);
        const float* mat = reinterpret_cast<float*>(buffer + compiled->lOffsetMat);
        refs->Add(g_pSysInterface->m_engine->GeomPtrToRef(geom));
        geom->SetPrim(compiled->lPrim);
        ZGEOM* extra = geom->m_pExtraGeom;
        if (extra)
        {
            unsigned int start = compiled->lExData;
            if (start)
            {
                CHUNKFILE* chunk = reinterpret_cast<CHUNKFILE*>(const_cast<char*>(strings + start));
                extra->CreateExData();
                ZEngineDataBase* sysDB = g_pSysInterface->m_engine;
                if (sysDB->CheckInPackBuffer(chunk))
                    extra->m_events->chunk = chunk;
                else
                {
                    unsigned int size = chunk->GetFileLen();
                    extra->m_events->chunk = reinterpret_cast<CHUNKFILE*>(new char[size]);
                    memcpy(extra->m_events->chunk, chunk, size);
                }
            }
        }
        geom->m_uListID = tree[i].lLightListID;
        geom->SetMatPos(mat, pos);
        parent = CorrectEditorDestGroup(compiled, parent);
        unsigned int con = geom->Control();
        unsigned int control = (compiled->lGeomAndGroupCon & SCompiledGeom::GeomControl) | con;
        if (control & 0x8080)
            control |= 0x8080;
        if (dynamic && (control & 0x40000))
        {
            SMakeGeomDynamic entry;
            entry.rGeom = g_pSysInterface->m_engine->GeomPtrToRef(geom);
            entry.lControl = control;
            dynamic->Add(entry);
            control &= ~0x44000;
        }
        geom->SetControl(control, ~control);
        parent->AttachGeom(geom, false, false);
        geom->SetControl(geom->Control(), ~geom->Control());
        if (compiled->lGeomType & GeomType::Group)
            ++groupIndex;
        if (offset & SPackedGeomsTree::HasChildren)
        {
            needSpace = true;
            ++dest;
            parent = static_cast<ZGROUP*>(geom->m_pExtraGeom);
        }
        if (geom->GetType() & GeomType::Group)
        {
            ZGROUP* group = static_cast<ZGROUP*>(geom->m_pExtraGeom);
            group->m_worldFileId = compiled->lWorldFileId;
            unsigned int groupControl = group->GroupControl() |
                (compiled->lGeomAndGroupCon & SCompiledGeom::GroupControl);
            group->SetGroupControl(groupControl, ~groupControl);
        }
        if (extra && compiled->lEvents)
        {
            g_pSysInterface->m_engine->UnlockEventCreation();
            const PackedGeomArray<CompiledEvent>* events =
                PackedGeomArray<CompiledEvent>::At(buffer, compiled->lEvents);
            // Advance the cursor here as on EE. VC6 schedules Entries() differently.
            unsigned int remaining = events++->count;
            const CompiledEvent* event = reinterpret_cast<const CompiledEvent*>(events);
            for (; remaining; --remaining, ++event)
            {
                const char* eventName = buffer + event->nameOffset;
                float priority = event->priority;
                ZBaseConRout* routine = static_cast<ZBaseConRout*>(extra->AddEvent(eventName, static_cast<int>(priority)));
                if (routine)
                    routine->RegisterInstance(routine->m_routInfo->m_lSceneInstanceCount++);
            }
            g_pSysInterface->m_engine->LockEventCreation();
        }
        if (compiled->lDataBlock)
        {
            DataBlockHeader* addr = reinterpret_cast<DataBlockHeader*>(buffer + compiled->lDataBlock);
            GeomDataBlock block;
            block.geom = geom;
            block.data = addr;
            blocks.Add(block);
        }
        if (!g_pSysInterface->m_engine->IsLoading() && compiled->lScripts)
        {
            GeomDataBlock block;
            block.geom = geom;
            block.data = reinterpret_cast<DataBlockHeader*>(buffer + compiled->lScripts);
            scripts.Add(block);
        }
        ValidateGeom(geom);
        geomRefs[i] = g_pSysInterface->m_engine->GeomPtrToRef(geom);
        g_pSysInterface->m_engine->m_pGeomBuffer->UnlockGeomCreation();
        g_pSysInterface->m_engine->UnlockEventCreation();
    }

    if (!g_pSysInterface->m_engine->IsLoading())
    {
        unsigned int old = g_pSysMem->SetMemColor(0x8f0fff);
        unsigned int scriptCount = scripts.count;
        if (scriptCount)
        {
            GeomDataBlock* scriptEntry = scripts.entries;
            for (; scriptCount; --scriptCount, ++scriptEntry)
            {
                DataBlockHeader* packed = scriptEntry->data;
                ZBaseGeom* geom = scriptEntry->geom;
                DBLK block(packed);
                RemapBlockOnce(this, packed, &block, geomRefs, geomCount, messageMap);
                if (geom && g_pScriptDll)
                {
                    ZGEOM* extra = geom->m_pExtraGeom;
                    extra->CreateExData();
                    if (!extra->m_events->script)
                        extra->m_events->script = new ExGeomData::SScriptControl;
                    ExGeomData::SScriptControl* script = extra->m_events->script;
                    ExGeomData::SScriptControl::SScriptProcess* binding = new ExGeomData::SScriptControl::SScriptProcess;
                    binding->m_lKey = 0;
                    binding->m_pName = new char[512];
                    strcpy(binding->m_pName, packed->Payload() + 1);
                    binding->m_pImport = static_cast<ZScriptDll*>(g_pScriptDll)->ProduceNewDataExchange();
                    static_cast<ZScriptDll*>(g_pScriptDll)->FillImportData(binding->m_pImport, packed->Payload());
                    ++script->m_iNumScriptsAttached;
                    script->pSP = binding;
                }
            }
        }
        g_pSysMem->SetMemColor(old);
    }
    g_pSysMem->DisableSimpleAlloc();
    unsigned int blockCount = blocks.count;
    if (blockCount)
    {
        GeomDataBlock* blockEntry = blocks.entries;
        for (; blockCount; --blockCount, ++blockEntry)
        {
            DataBlockHeader* packed = blockEntry->data;
            ZBaseGeom* geom = blockEntry->geom;
            DBLK block(packed);
            RemapBlockOnce(this, packed, &block, geomRefs, geomCount, messageMap);
            if (geom->m_pExtraGeom)
            {
                geom->m_pExtraGeom->CopyDataBlock(&block);
                geom->m_pExtraGeom->SetEventsDataBlock(&block);
            }
        }
    }
    g_pSysMem->EnableSimpleAlloc();
    if (header->StartQuad[SPackedGeomsHeader::Defines])
    {
        char* names = buffer + header->StartQuad[SPackedGeomsHeader::Defines];
        char* values = names + strlen(names) + 1;
        DBLK block(values);
        block.LookupRemap(geomRefs, geomCount, messageMap, 0, true);
        GetZDefines(names, values);
    }
    if (!g_pSysInterface->m_disableLight && header->StartQuad[SPackedGeomsHeader::LightLists])
    {
        unsigned int* list = reinterpret_cast<unsigned int*>(
            buffer + header->StartQuad[SPackedGeomsHeader::LightLists]);
        unsigned int size = *list;
        unsigned int old = g_pSysMem->SetMemColor(0x20ff7f);
        char* copy = new char[size];
        memcpy(copy, list + 1, size);
        m_pListUser = new CListUser(copy);
        m_pListUser->ConvertOffsetsToRefs(geomRefs);
        g_pSysMem->SetMemColor(old);
        unsigned int* environments = reinterpret_cast<unsigned int*>(buffer + header->m_lRoomEnvironmentListOffset);
        unsigned int remaining = *environments++;
        while (remaining--)
        {
            unsigned int room = *environments++;
            unsigned int env = *environments++ + sizeof(ZBaseGeom);
            ZBaseGeom* roomGeom = g_pSysInterface->m_engine->GeomRefToBasePtr(
                PackedGeomRef::FromOffset(room + sizeof(ZBaseGeom)));
            ZBaseGeom* environment = g_pSysInterface->m_engine->GeomRefToBasePtr(
                PackedGeomRef::FromOffset(env));
            if (roomGeom && environment)
                static_cast<ZROOM*>(roomGeom->m_pExtraGeom)->SetEnvironment(environment);
        }
    }
    m_pGeomBuffer->InitResourceGeoms(header);
    if (m_bWorldFile)
        UpdateListUserInfoEditor(refs);
    g_pSysMem->SetMemColor(color);
}

void ZEngineDataBase::CountNrGeoms(unsigned int& count, unsigned int& bytes,
                                   SGeomTypeCount* types, unsigned int entries)
{
    if (!m_pRoot)
    {
        ++count;
        bytes += 96;
    }
    for (unsigned int i = 0; i != entries; ++i)
    {
        SGeomTypeCount& entry = types[i];
        count += entry.m_lGeomCount;
        ZGEOMCLASSINFO* info = g_pSysInterface->m_engine->GetClassInfo(entry.m_lGeomType);
        unsigned int size = info ? info->Size() : 24;
        size = Align16(size);
        bytes += size * entry.m_lGeomCount;
        if (!ForceExtraGeom())
            bytes -= size * entry.m_lNoNeedExtraGeom;
    }
    bytes += 0x7800;
    count += 0x112;
}

void ZEngineDataBase::UpdateListUserInfoEditor(REFTAB* refs)
{
    if (m_pListUser)
        delete m_pListUser;
    m_pListUser = new CListUserEditor(refs);
}

void ZEngineDataBase::HandleLoadGameFailure()
{
    g_pSysInterface->m_engine->GetGlobalCom()->SetVal("bLoadGameFailed", true, CCOM_TYPE_BOOL);
    m_bLoading = false;
    g_pSysInterface->m_loadGameSlot = 0;
    PopAllScenes();
    PushScene("MainMenu");
    ControlSceneChange();
}

ZCAMERA* ZEngineDataBase::CreateDefaultCam(ZCAMERA* camera)
{
    if (!camera)
        camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->m_pRoot->CreateGeom(
            "DefaultCam", "ZCAMERA", false, true));
    camera->AddEvent("ZCAMERA_PreviewCamera", -1);
    camera->m_flags |= ZCAMERA::IgnoreGates;
    float position[3] = { 0.0f, 50.0f, -200.0f };
    camera->SetPos(position);
    camera->m_backColor = g_pSysInterface->m_backColor;
    camera->m_priority = 0x40000000;
    camera->m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, 0);
    return camera;
}

void ZEngineDataBase::CheckAndInitRefs()
{
    g_pSysMem->CheckAndInitRefs();
    if (m_pGeomBuffer)
        m_pGeomBuffer->CheckAndInitRefs();
}

void ZEngineDataBase::CheckAndRemoveRefs()
{
    g_pSysMem->CheckAndRemoveRefs();
    if (m_pGeomBuffer)
        m_pGeomBuffer->CheckAndRemoveRefs();
}

void ZEngineDataBase::AllocSequence(CHUNKFILE* file)
{
    PauseScene(false);
    g_pSysInterface->InitKeyMap();
    g_pSysInterface->InitActionMap();
    g_pSysInterface->GetConfiguration()->Apply();
    m_rtMaterialDescs.Clear();
    g_pSysInterface->m_engine->m_pEngineGeomControl->m_moveQueueEnabled = false;
    ZSysInterface* sys = g_pSysInterface;
    sys->m_renderer->InitCollision();
    int primSize = GetPrimsSize();
    int textureSize = GetTextureSize();
    int staticSize = GetStaticSize();
    SetAllocSequencePercent(AS_DLCLOAD, 0, 0.0f);
    if (textureSize < 0 || primSize < 0 || staticSize < 0)
        ModuleDebugBreak();

    unsigned int color = g_pSysMem->SetMemColor(0xe0e0);
    char* textures = new char[textureSize];
    g_pSysMem->SetMemColor(color);
    GetTextureData(textures, textureSize);
    g_pSysInterface->m_renderer->InstallTextureBuffer(textures, textureSize);
    g_pSysMem->SetMemColor(0xe0e000);
    int primCapacity = primSize + 0x60000;
    char* prims = new char[primCapacity];
    g_pSysMem->SetMemColor(0xff0080);
    char* staticBuffer = new char[staticSize];
    GetStaticData(staticBuffer, staticSize);
    m_pStaticBuffer = staticBuffer;
    g_pSysMem->SetMemColor(color);
    GetPrimsData(prims, primSize);
    if (m_pLocaleResources)
        m_pLocaleResources->LoadFile(CalcCacheFileName("loc"));

    g_pSysMem->SetMemColor(0x7777);
    char* sound = 0;
    if (g_pSysInterface->m_sound)
    {
        int soundSize = GetSoundDataSize();
        if (soundSize != -1)
        {
            sound = new char[soundSize];
            GetSoundData(sound, soundSize);
        }
    }
    int animSize = GetAnimsSize();
    if (animSize > 0)
    {
        color = g_pSysMem->SetMemColor(0x808040);
        m_pPackedAnims = reinterpret_cast<CHUNKFILE*>(new char[animSize]);
        g_pSysMem->SetMemColor(color);
        GetAnimsData(m_pPackedAnims, animSize);
    }
    LoadRoomTrees();
    LoadBoundTrees();
    LoadSoundGraph();

    int geomSize = GetGeomsSize();
    char* geoms = new char[Align16(geomSize)];
    GetGeomsData(geoms, geomSize);
    int geomFileSize = GetGeomFilesSize();
    ZPackedDataChunk packed;
    if (geomFileSize > 0)
    {
        char* geomFiles = new char[Align16(geomFileSize)];
        GetGeomFilesData(geomFiles, geomFileSize);
        g_pSysFile->RemoveAllBigs();
        packed.setPackedData(geomFiles);
        int size = packed.unpackedLength();
        g_pSysMem->SetAllocDirection(-1);
        char* files = new char[Align16(size)];
        g_pSysMem->SetAllocDirection(0);
        packed.unzip(files, size);
        delete[] geomFiles;
        g_pSysFile->UseBig(reinterpret_cast<CHUNKFILE*>(files), "GeomFiles");
    }
    else
        g_pSysFile->RemoveAllBigs();

    GetDLCFiles(file);
    DeleteSceneChunk(file);
    if (g_pSysInterface->m_sound)
    {
        if (sound)
            g_pSysInterface->m_sound->InstallSounds(sound);
        if (g_pSysInterface->m_sound->FindWave("*"))
        {
            MYSTR stream = g_pSysInterface->StreamFile();
            char path[256];
            strcpy(path, stream);
            if (path[1] == ':')
                g_pSysInterface->m_sound->InstallStreamWaves(0, stream);
            else
                g_pSysInterface->m_sound->InstallStreamWaves(0, g_pSysInterface->ProjectPath() + stream);
            g_pSysInterface->m_sound->InstallWaveHeaders(GetWaveHeaderDataSize(), CalcCacheFileName("whd"));
            g_pSysInterface->m_sound->InstallWaves(GetWaveDataSize(), CalcCacheFileName("wav"));
        }
    }
    if (!m_bWorldFile)
    {
        packed.setPackedData(geoms);
        int size = packed.unpackedLength();
        g_pSysMem->SetAllocDirection(-1);
        char* data = new char[Align16(size)];
        g_pSysMem->SetAllocDirection(0);
        packed.unzip(data, size);
        delete[] geoms;
        geoms = data;
    }

    g_pSysInterface->m_renderer->InstallPrimBuffer(prims, primCapacity);
    CheckAndInitRefs();
    g_pSysInterface->UnlockRefs();
    LockMinMax();
    REFTAB32 refs;
    REFTAB32 events;
    MakeDynArray dynamic;
    CreateGeoms(&refs, &dynamic, geoms, staticBuffer, &events);
    delete[] geoms;
    ZCAMERA* camera = reinterpret_cast<ZCAMERA*>(g_pSysInterface->m_currentRender->GetCamera(0));
    if (!camera)
    {
        camera = CreateDefaultCam(camera);
        if (camera)
            g_pSysInterface->m_currentRender->AddCamera(camera, 0);
    }
    g_pSysMem->SetMemColor(0x4080a0);
    CheckAndMakeStaticContainer();
    if (!g_pSysInterface->m_engine->IsLoading())
    {
        g_pSysInterface->ClearTime();
        m_fPauseStart = TIMETYPE();
    }
    UnlockMinMax();
    CalcAllMinMax();
    MakeDynamicGeomsDynamic(&dynamic);
    if (!m_bWorldFile)
    {
        CreateRoomTrees();
        CreateBoundTrees();
        m_pRoot->CreateDynamicTrees();
    }
    ConnectGates();
    MakeAutoAssignGeomsAutoAssign(&dynamic);
    CreateSoundGraph();
    m_pStaticBuffer = staticBuffer;
    ClearSaveLoadFlags();
    MarkRunTime();
    g_pSysMem->SetMemColor(0xb0b0b0);
    g_pSysInterface->m_engine->m_pEngineGeomControl->Clear();
    ZEngineGeomControl* control = g_pSysInterface->m_engine->m_pEngineGeomControl;
    control->m_moveQueueEnabled = true;
    if (!g_pSysInterface->m_engine->IsLoading())
        InitializeGeoms(&refs);
    else if (g_pSysInterface->m_loadGameSlot)
        LoadGame2();
    if (geomFileSize > 0)
        g_pSysFile->RemoveBig("GeomFiles");
    for (ZRender* render = g_pSysInterface->m_currentRender; render; render = render->m_previous)
        render->AllocateDrawBuffers();
    g_pSysInterface->m_engine->m_pGeomBuffer->m_eventData = 0;
    g_pSysMem->SetMemColor(color);
    g_frameTimer.Register();
    g_pSysInterface->LockRefs();

    static bool first = true;
    if (!first)
        return;
    first = false;
    if (g_pSysInterface->m_consoleCommands.Length())
    {
        char* command = g_pSysInterface->m_consoleCommands;
        while (char* end = strchr(command, '\n'))
        {
            *end = 0;
            g_pSysInterface->ExecuteCommand(command);
            command = end + 1;
        }
    }
    g_pSysMem->SetMemColor(0xffffff);
}

void ZEngineDataBase::CheckAndMakeStaticContainer()
{
}

void ZEngineDataBase::MakeDynamicGeomsDynamic(MakeDynArray* geoms)
{
    if (!g_pSysInterface->m_engine->IsLoading())
    {
        for (unsigned int i = 0; i != geoms->count; ++i)
        {
            SMakeGeomDynamic& entry = geoms->entries[i];
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(entry.rGeom);
            geom->MakeDynamic(true);
        }
    }
}

void ZEngineDataBase::MakeAutoAssignGeomsAutoAssign(MakeDynArray* geoms)
{
    if (!g_pSysInterface->m_engine->IsLoading())
    {
        for (unsigned int i = 0; i != geoms->count; ++i)
        {
            SMakeGeomDynamic& entry = geoms->entries[i];
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(entry.rGeom);
            if (entry.lControl & 0x4000)
                geom->SetAutoRoomAssign(true);
        }
    }
}

void ZEngineDataBase::MarkRunTime()
{
    if (!m_bRunTime)
    {
        m_bRunTime = true;
        if (m_pGeomBuffer)
            m_pGeomBuffer->MarkRunTime();
    }
}

void ZEngineDataBase::MarkNonRunTime()
{
    if (m_bRunTime)
    {
        m_bRunTime = false;
        if (m_pGeomBuffer)
            m_pGeomBuffer->MarkNonRunTime();
    }
}

bool ZEngineDataBase::RunTime()
{
    return m_bRunTime;
}

void ZEngineDataBase::DeleteAllGeoms()
{
    if (m_pRoot)
    {
        delete m_pRoot;
        m_pRoot = 0;
    }
    if (m_pGeomBuffer)
    {
        delete m_pGeomBuffer;
        m_pGeomBuffer = 0;
    }
}

void ZEngineDataBase::FreeLightTable()
{
    if (m_pListUser)
    {
        delete m_pListUser;
        m_pListUser = 0;
    }
}

bool ZEngineDataBase::IsDerivedFrom(unsigned int type, unsigned int base)
{
    return ZGEOMCLASSINFO::IsDerivedFrom(GetClassInfo(type), base);
}

void ZEngineDataBase::LoadRoomTrees()
{
    unsigned int size = GetRoomColiTreeSize();
    if (size != ~0u)
    {
        unsigned int color = g_pSysMem->SetMemColor(0xff8080);
        m_pRoomColiTreeData = new char[size];
        GetRoomColiTreeData(m_pRoomColiTreeData, size);
        g_pSysInterface->m_renderer->m_collision->InstallCollisionBuffer(m_pRoomColiTreeData, size);
        g_pSysMem->SetMemColor(color);
    }
    size = GetRoomInsideTreeSize();
    if (size != ~0u)
    {
        unsigned int color = g_pSysMem->SetMemColor(0xff8080);
        m_pRoomInsideTreeData = new char[size];
        GetRoomInsideTreeData(m_pRoomInsideTreeData, size);
        g_pSysInterface->m_renderer->m_collision->InstallInsideBuffer(m_pRoomInsideTreeData, size);
        g_pSysMem->SetMemColor(color);
    }
}

void ZEngineDataBase::CreateBoundTrees()
{
    unsigned int color = g_pSysMem->SetMemColor(0xff8080);
    char* data = static_cast<char*>(m_pPackedTreeData);
    if (*reinterpret_cast<int*>(data))
        g_pSysInterface->m_engine->m_pRoot->MakeStaticContainer(true);
    data += 16;
    const ZBaseGeom* geom = g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom;
    while (geom)
    {
        if ((geom->GetType() & GeomType::Group) && geom->IsDerivedFrom(ZTreeGroup::TypeID))
        {
            ZTreeGroup* tree = static_cast<ZTreeGroup*>(geom->m_pExtraGeom);
            if (tree->IsStaticContainer())
                data = tree->LoadBoundTrees(data);
        }
        g_pSysInterface->m_engine->m_pRoot->RecurGetNext(&geom);
    }
    while (*reinterpret_cast<int*>(data) != -1)
        data = g_pSysInterface->m_renderer->m_collision->LoadInternColiTree(data);
    char* strips = data + 4;
    g_pSysInterface->m_renderer->m_collision->LoadUniqueSubStripInfo(
        strips, m_lPackedTreeDataLength - ((strips) - static_cast<char*>(m_pPackedTreeData)));
    g_pSysMem->SetMemColor(color);
}

void ZEngineDataBase::LoadBoundTrees()
{
    unsigned int color = g_pSysMem->SetMemColor(0xff8080);
    if (!m_lPackedTreeDataLength)
    {
        m_lPackedTreeDataLength = GetTreesSize();
        if (!m_lPackedTreeDataLength || m_lPackedTreeDataLength == ~0u)
        {
            m_lPackedTreeDataLength = 0;
            return;
        }
    }
    if (!m_pPackedTreeData)
    {
        m_pPackedTreeData = new char[m_lPackedTreeDataLength];
        GetTreesData(m_pPackedTreeData, m_lPackedTreeDataLength);
    }
    g_pSysMem->SetMemColor(color);
}

void ZEngineDataBase::DeleteBoundTrees()
{
    if (m_pPackedTreeData)
    {
        delete m_pPackedTreeData;
        m_pPackedTreeData = 0;
    }
    m_lPackedTreeDataLength = 0;
}

void ZEngineDataBase::LoadSoundGraph()
{
    if (g_pSysInterface->m_sound)
    {
        unsigned int color = g_pSysMem->SetMemColor(0x7777);
        int size = GetSoundGraphSize();
        if (size > 0)
        {
            char* graph = new char[size];
            GetSoundGraphData(graph, size);
            g_pSysInterface->m_sound->InstallSoundGraph(graph, size);
            g_pSysMem->SetMemColor(color);
        }
    }
}

void ZEngineDataBase::CreateSoundGraph()
{
    if (g_pSysInterface->m_sound)
        g_pSysInterface->m_sound->InitializeSoundGraph();
}

void ZEngineDataBase::InitializeGeoms(REFTAB* refs)
{
    int total = refs->Count() * 2;
    total += m_lNrEvents;
    int index = 0;
    g_pSysInterface->m_engine->m_pRoot->ClassInit();
    RefRun run;
    refs->RunInitNxtRef(&run);
    for (unsigned int ref = refs->RunNxtRef(&run); run._RunPtr; ref = refs->RunNxtRef(&run))
    {
        SetAllocSequencePercent(AS_INIT, 0, static_cast<float>(index++) / total);
        ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
        if (geom)
            geom->ClassInit();
    }

    ZEventBase* event = m_pFirstEvent;
    while (event)
    {
        ZEventBase* next = event->m_prev;
        ++index;
        if (event->m_mask & EventType::Init)
        {
            SetAllocSequencePercent(AS_INIT, 0, static_cast<float>(index) / total);
            ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(event->m_event.m_owner);
            if (owner)
            {
                if ((event->m_mask & RoutCase::InitWhenInactive) || owner->m_pBaseGeom->Active())
                    event->Call(EventType::Init, 0, 0);
                owner->CheckEventInit();
            }
        }
        event = next;
    }

    event = m_pFirstEvent;
    while (event)
    {
        ZEventBase* next = event->m_prev;
        ++index;
        if (event->m_mask & EventType::Init2)
        {
            SetAllocSequencePercent(AS_INIT, 0, static_cast<float>(index) / total);
            ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(event->m_event.m_owner);
            if (owner && ((event->m_mask & RoutCase::InitWhenInactive) || owner->m_pBaseGeom->Active()))
                event->Call(EventType::Init2, 0, 0);
        }
        event = next;
    }

    g_pSysInterface->m_engine->m_pRoot->ClassInit2();
    refs->RunInitNxtRef(&run);
    for (ref = refs->RunNxtRef(&run); run._RunPtr; ref = refs->RunNxtRef(&run))
    {
        SetAllocSequencePercent(AS_INIT, 0, static_cast<float>(index++) / total);
        ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
        if (geom)
        {
            geom->SetControl(BaseGeomControl::EventsInitialized, 0);
            geom->ClassInit2();
        }
    }
}

static inline void SetSceneReference(DBREAD& read, const char* name, CCOMType type)
{
    unsigned int ref = read;
    g_pSysInterface->m_engine->GetSceneCom()->SetVal(name, ref, type);
}

static inline void SetSceneString(DBREAD& read, const char* name, CCOMType type)
{
    char* text = read;
    g_pSysInterface->m_engine->GetSceneCom()->SetVal(name, text, type);
}

void ZEngineDataBase::GetZDefines(const char* names, const void* data)
{
    DBREAD read;
    read.SetDataBlock(static_cast<char*>(const_cast<void*>(data)) + 4);
    while (names)
    {
        // Windows splits the caller's mutable string despite the exported const signature.
        char* next = strchr(names, ',');
        if (next)
            *next++ = 0;
        union
        {
            double doubles[64];
            float floats[64];
            int integers[64];
        } values;
        switch (read.GetType())
        {
        case DataTag::String:
            SetSceneString(read, names, CCOM_TYPE_STRING);
            break;
        case DataTag::File:
            SetSceneString(read, names, CCOM_TYPE_FILE);
            break;
        case DataTag::Double:
        {
            int count = read.GetArray(values.doubles);
            float* converted = static_cast<float*>(_alloca(count * sizeof(float)));
            for (int i = 0; i < count; ++i)
                converted[i] = static_cast<float>(values.doubles[i]);
            g_pSysInterface->m_engine->GetSceneCom()->SetVal(names, converted, count, CCOM_TYPE_FLOAT);
            break;
        }
        case DataTag::Float:
        {
            int count = read.GetArray(values.floats);
            g_pSysInterface->m_engine->GetSceneCom()->SetVal(names, values.floats, count, CCOM_TYPE_FLOAT);
            break;
        }
        case DataTag::Long:
        {
            int count = read.GetArray(values.integers);
            g_pSysInterface->m_engine->GetSceneCom()->SetVal(names, values.integers, count, CCOM_TYPE_INT32);
            break;
        }
        case DataTag::GeomRef:
            SetSceneReference(read, names, CCOM_TYPE_GEOMREF);
            break;
        case DataTag::SndRef:
            SetSceneReference(read, names, CCOM_TYPE_SNDREF);
            break;
        case DataTag::ZMsg:
            SetSceneReference(read, names, CCOM_TYPE_ZMSG);
            break;
        case DataTag::GeomRefTab:
        {
            REFTAB refs(32, 0);
            read.GetRefTab(&refs);
            g_pSysInterface->m_engine->GetSceneCom()->SetVal(names, &refs, CCOM_TYPE_DATA);
            break;
        }
        case DataTag::Data:
        case DataTag::Script:
        {
            const int* value = reinterpret_cast<const int*>(static_cast<char*>(read.GetDataBlock()) + 1);
            g_pSysInterface->m_engine->GetSceneCom()->SetVal(names, value, CCOM_TYPE_DATA);
            read.Next();
            break;
        }
        default:
            return;
        }
        names = next;
    }
}

const char* ZEngineDataBase::GetZMsgName(unsigned short id)
{
    if (id == 0)
    {
        return 0;
    }
    return m_pZMsgStrings[id];
}

unsigned short ZEngineDataBase::RegisterZMsg(const char* name, unsigned int requested, char*, int)
{
    if (!m_pZMessageHash)
    {
        m_pZMessageHash = new ZPStrHash<unsigned int>(MessageSlots);
        RegisterZMsg("CAM_ENTERCAMERA", 1025, 0, 0);
        RegisterZMsg("CAM_LEAVECAMERA", 1024, 0, 0);
        // Both platforms repeat this lookup after the initial insertion.
        RegisterZMsg("CAM_LEAVECAMERA", 1024, 0, 0);
    }
    MYSTR text(name);
    text.ToLower();
    unsigned int* existing = m_pZMessageHash->Get((char*)text);
    if (existing)
        return (unsigned short)*existing;
    unsigned int id = requested;
    if (!id)
        id = ++m_iNumRegisteredMessages;
    m_pZMsgStrings[id] = g_pSysInterface->AllocString(strlen((char*)text) + 1);
    strcpy(m_pZMsgStrings[id], (char*)text);
    m_pZMessageHash->Put(m_pZMsgStrings[id], id);
    return (unsigned short)id;
}

void ZEngineDataBase::FreeMsgValues()
{
    for (unsigned int i = 0; i < MessageSlots; ++i)
        if (m_pZMsgStrings[i])
        {
            g_pSysInterface->FreeString(m_pZMsgStrings[i]);
            m_pZMsgStrings[i] = 0;
        }
    if (m_pZMessageHash)
    {
        delete m_pZMessageHash;
        m_pZMessageHash = 0;
    }
    m_iNumRegisteredMessages = 0;
}

void ZEngineDataBase::SaveMsgs(ZSaveGame* save)
{
    save->SetBufferNr(ST_MESSAGES);
    for (unsigned int i = 0; i < MessageSlots; ++i)
        *save << m_pZMsgStrings[i];
}

void ZEngineDataBase::LoadMsgs(ZLoadGame* load)
{
    load->SetBufferNr(ST_MESSAGES);
    FreeMsgValues();
    m_pZMessageHash = new ZPStrHash<unsigned int>(MessageSlots);
    for (unsigned int i = 0; i < MessageSlots; ++i)
    {
        char* text;
        *load >> &text;
        if (text)
        {
            m_pZMsgStrings[i] = g_pSysInterface->AllocString(strlen(text) + 1);
            strcpy(m_pZMsgStrings[i], text);
            m_pZMessageHash->Put(m_pZMsgStrings[i], i);
            ++m_iNumRegisteredMessages;
            delete[] text;
        }
    }
}

// Provisional Windows command class. The PE exports the three int arguments
// of the database callback. The command passes both strings through them.
class CEngineDebugCommand : public CConsoleCommand
{
public:
    CEngineDebugCommand(char* name, char* help, ZEngineDataBase* engine)
        : CConsoleCommand(name, help)
    {
        m_engine = engine;
    }

    // The prototype places this empty ret 8 before Execute in code
    // order and after it in the table. Parameter types are provisional.
    virtual void Virtual14(void*, void*) {}

    virtual void Execute(char* value)
    {
        m_engine->CallBack(0, reinterpret_cast<int>(GetName()->operator char*()),
                           reinterpret_cast<int>(value));
    }

private:
    ZEngineDataBase* m_engine;
};

// Keep each registration in the caller, including its allocation cleanup.
#define ADD_COMMAND(command, name, help) \
    command = new CEngineDebugCommand(name, help, this); \
    g_pSysInterface->RegisterCommand(command)

void ZEngineDataBase::AddDebugCommands()
{
    ADD_COMMAND(m_cmdCams, "Cams", "Prints list of registered cameras");
    ADD_COMMAND(m_cmdKillScript, "KillScript", "Stops a script");
    ADD_COMMAND(m_cmdReloadScripts, "ReloadScripts", "Reloads and recompiles all scripts");
    ADD_COMMAND(m_cmdReload, "Reload", "Reloads current scene");
    ADD_COMMAND(m_cmdScriptStatus, "ScriptStatus", 0);
    ADD_COMMAND(m_cmdGlobals, "Globals", "Prints list of all entries in global COM");
    ADD_COMMAND(m_cmdZDefines, "ZDefines", "Prints a list of all entries in scene COM");
    ADD_COMMAND(m_cmdMsg, "Msg", 0);
    ADD_COMMAND(m_cmdHira, "Hira", 0);
    ADD_COMMAND(m_cmdDir, "Dir", "Prints the entire scene tree");
    ADD_COMMAND(m_cmdHiraClip, "HiraClip", 0);
    ADD_COMMAND(m_cmdDirClip, "DirClip", "Prints the entire CLIP tree");
    ADD_COMMAND(m_cmdDump, "Dump", 0);
    ADD_COMMAND(m_cmdInfAmmo, "InfAmmo", "Gives Hero infinite ammo");
    ADD_COMMAND(m_cmdXpressQuit, "XpressQuit", "Fast shutdown");
    ADD_COMMAND(m_cmdDisableCUI, "disableCUI", "Hides CUI");
    ADD_COMMAND(m_cmdEnableCUI, "enableCUI", "Unhides CUI");
    ADD_COMMAND(m_cmdDumpTrees, "dumptrees", "Dumps information about all the octrees and quadtrees");
    ADD_COMMAND(m_cmdDumpGeomMem, "dumpgeommem", "Dumps memory usage for each type of geom used in the scene");
    ADD_COMMAND(m_cmdDumpEventMem, "dumpeventmem", "Dumps memory usage for each type of event used in the scene");
    ADD_COMMAND(m_cmdDumpFrameUpdate, "dumpframeupdate", "Dumps frame update list");
    ADD_COMMAND(m_cmdDumpUsedResources, "dumpusedresources", "Dumps used resources list");
}

#undef ADD_COMMAND

#define REMOVE_COMMAND(command) \
    if (g_pSysInterface) \
        g_pSysInterface->UnregisterCommand(command); \
    delete command

void ZEngineDataBase::RemoveDebugCommands()
{
    REMOVE_COMMAND(m_cmdReload);
    REMOVE_COMMAND(m_cmdCams);
    REMOVE_COMMAND(m_cmdKillScript);
    REMOVE_COMMAND(m_cmdReloadScripts);
    REMOVE_COMMAND(m_cmdScriptStatus);
    REMOVE_COMMAND(m_cmdGlobals);
    REMOVE_COMMAND(m_cmdZDefines);
    REMOVE_COMMAND(m_cmdMsg);
    REMOVE_COMMAND(m_cmdHira);
    REMOVE_COMMAND(m_cmdDir);
    REMOVE_COMMAND(m_cmdHiraClip);
    REMOVE_COMMAND(m_cmdDirClip);
    REMOVE_COMMAND(m_cmdDump);
    REMOVE_COMMAND(m_cmdInfAmmo);
    REMOVE_COMMAND(m_cmdXpressQuit);
    REMOVE_COMMAND(m_cmdEnableCUI);
    REMOVE_COMMAND(m_cmdDisableCUI);
    REMOVE_COMMAND(m_cmdDumpTrees);
    REMOVE_COMMAND(m_cmdDumpGeomMem);
    REMOVE_COMMAND(m_cmdDumpEventMem);
    REMOVE_COMMAND(m_cmdDumpFrameUpdate);
    REMOVE_COMMAND(m_cmdDumpUsedResources);
}

#undef REMOVE_COMMAND

void ZEngineDataBase::StartUp()
{
    try
    {
        g_pSysInterface->m_renderer->SetupWindow(g_pSysInterface->m_window);
    }
    catch (ZException error)
    {
        g_pSysCom->MKeyExit("%s: %s", error.m_category, error.m_message);
    }

    MYSTR scene = m_FileName;
    char* separator = strchr(scene, ';');
    if (separator)
    {
        strcpy(m_FileName, separator + 1);
        *separator = 0;
    }
    if (g_pSysInterface->m_sound)
        g_pSysInterface->m_sound->Initialize();
    PushScene(scene);
    ControlSceneChange();
    AddDebugCommands();
}

void ZEngineDataBase::CloseDown()
{
    RemoveDebugCommands();
    DeleteBoundTrees();
    if (g_pSysInterface->m_module)
        g_pSysInterface->m_module->PopScene();
    if (g_pScriptDll)
        g_pScriptDll->PopScene();
    if (g_pSysInterface->m_renderer)
        g_pSysInterface->m_renderer->PopScene();
    FreeSceneMemory();
}

extern void* g_pGlobalCom;

bool ZEngineDataBase::CallBack(int, int name, int value)
{
    const char* command = reinterpret_cast<const char*>(name);
    const char* arg = reinterpret_cast<const char*>(value);
    if (!stricmp(command, "Dir"))
    {
        m_pRoot->PrintStatus(0, arg ? atoi(arg) : 0);
        return true;
    }
    else if (!stricmp(command, "Cams"))
    {
        LINKSORTREFTAB* cameras = g_pSysInterface->m_currentRender->GetCameraList();
        if (cameras)
        {
            RefRun run;
            cameras->RunInitNxtRef(&run);
            while (unsigned int* entry = cameras->RunNxtRefPtr(&run))
            {
                // Earlier enginedatabase.cpp line 2103 prints the sort key, viewport,
                // position, active state and both names. Retail keeps the calls.
                cameras->GetSort(entry);
                ZCAMERA* cam = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(*entry));
                float viewport[4];
                cam->GetViewport(viewport);
                viewport[0] *= g_pSysInterface->m_displayWidth;
                viewport[1] *= g_pSysInterface->m_displayHeight;
                viewport[2] *= g_pSysInterface->m_displayWidth;
                viewport[3] *= g_pSysInterface->m_displayHeight;
                float point[3];
                point[0] = point[1] = point[2] = 0;
                cam->GetRootPoint(point);
                ZGEOM* root = cam->GetCameraRoot();
                cam->IsActive();
                (static_cast<char*>(cam->CalcTotalNameShort(true)),
                    root ? static_cast<char*>(root->CalcTotalNameShort(true)) : 0);
            }
        }
    }
    else if (!strnicmp(command, "KillScript", 10))
    {
        // Earlier lines 2113 and 2115 select a diagnostic based on this result.
        if (arg)
            atoi(arg);
    }
    else if (!strnicmp(command, "ScriptStatus", 10))
    {
        if (g_pScriptDll)
        {
            static_cast<ZScriptDll*>(g_pScriptDll)->GetScriptEngineStatus();
            for (const char* line = static_cast<ZScriptDll*>(g_pScriptDll)->GetNextStatusLine(true);
                 line; line = static_cast<ZScriptDll*>(g_pScriptDll)->GetNextStatusLine(false))
            {
            }
        }
    }
    else if (!stricmp(command, "Globals"))
        static_cast<CSharedCom*>(g_pGlobalCom)->PrintStatus();
    else if (!stricmp(command, "ZDefines"))
        m_SceneCom.PrintStatus();
    else if (!stricmp(command, "Msg"))
    {
        // Earlier line 2155 reports that PrintMsgList requires DisablePack.
    }
    else if (!stricmp(command, "Hira") || !stricmp(command, "Dir"))
        m_pRoot->PrintStatus(0, 0);
    else if (!stricmp(command, "Dump") && arg)
        g_pSysInterface->m_currentRender->Dump(arg);
    else if (!stricmp(command, "Reload"))
    {
        MYSTR scene(GetSceneName());
        PopScene();
        PushScene(scene);
    }
    else if (!stricmp(command, "InfAmmo"))
        m_bInfAmmo = true;
    else if (!stricmp(command, "XpressQuit"))
        exit(0);
    else if (!stricmp(command, "disableCUI"))
    {
        unsigned int ref = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "CUI");
        if (m_pRoot)
            m_pRoot->SendCommand(ref, REH2_REGISTER_MESSAGE("disableCUI", 3140), 0);
    }
    else if (!stricmp(command, "enableCUI"))
    {
        unsigned int ref = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "CUI");
        if (m_pRoot)
            m_pRoot->SendCommand(ref, REH2_REGISTER_MESSAGE("enableCUI", 3148), 0);
    }
    else if (!stricmp(command, "DumpTrees"))
        return true;
    else if (!stricmp(command, "DumpGeomMem"))
        g_pSysInterface->m_engine->m_pGeomBuffer->DumpGeomMem();
    else if (!stricmp(command, "DumpEventMem"))
        g_pSysInterface->m_engine->m_pGeomBuffer->DumpEventMem();
    else if (!stricmp(command, "DumpFrameUpdate"))
        m_pFrameUpdateList->DumpFrameUpdate();
    else if (!stricmp(command, "DumpUsedResources"))
        DumpUsedResources();
    return false;
}

void ZEngineDataBase::DeleteCheck(void* pointer)
{
    if (pointer && !CheckInPackBuffer(pointer))
        ::operator delete(pointer);
}

CGlobalCom* ZEngineDataBase::GetGlobalCom()
{
    return static_cast<CGlobalCom*>(g_pGlobalCom);
}

CCom* ZEngineDataBase::GetSceneCom()
{
    return &m_SceneCom;
}

bool ZEngineDataBase::CheckBaseGeomPtr(void* address)
{
    if (!m_pGeomBuffer)
        return false;
    return m_pGeomBuffer->CheckBaseGeomPtr(address);
}

ZEventBase* ZEngineDataBase::AllocGeomCallEvent(ZGEOM* owner)
{
    ZEventBase* event = new ZEventBase;
    if (event)
    {
        event->m_time = g_pSysInterface->m_frameTime;
        event->m_classCall = g_pSysInterface->m_engine->GeomPtrToRef(owner);
        event->m_event.m_owner = g_pSysInterface->m_engine->GeomPtrToRef(owner);
    }
    return event;
}

ZBaseConRout* ZEngineDataBase::AllocRout(const char* name, ZGEOM*, ZROUTCLASSINFO* info)
{
    if (!info)
    {
        info = static_cast<ZROUTCLASSINFO*>(GetClassInfo(name, CIT_RoutClass));
        if (!info)
            return 0;
    }
    ZBaseConRout* event;
    if (info->RoutCases() & RoutCase::OneInstance)
    {
        event = info->GetOneInstance();
        if (!event)
        {
            event = info->AllocOne();
            info->SetOneInstance(event);
        }
        info->SetInstanceCount(info->GetInstanceCount() + 1);
    }
    else
        event = info->AllocOne();
    event->InitBaseConRout(info, -1);
    return event;
}

static inline void ReleaseEvent(ZEngineDataBase* engine, ZEventBase* event)
{
    event->~ZEventBase();
    engine->m_pGeomBuffer->FreeEventRam(event);
}

void ZEngineDataBase::DeleteEvent(ZGEOM* owner, ZEventBase* event)
{
    if (!owner && event)
        owner = event->m_owner;
    // The Windows build tests bit 2 and then the whole mask.
    if (event && !(event->m_flags & EventFlag::EndForRemoval) &&
        ((event->m_mask & EventType::End) || event->m_mask))
        event->Call(EventType::End, 0, 0);
    if (owner)
        owner->RemoveEventFromList(event);
    if (event->m_classCall)
    {
        ReleaseEvent(this, event);
    }
    else
    {
        ZBaseConRout* routine = static_cast<ZBaseConRout*>(event);
        ZROUTCLASSINFO* info = routine->m_routInfo;
        if (info && info->GetOneInstance())
        {
            if (info->RoutCases() & RoutCase::OneInstance)
            {
                unsigned int count = info->GetInstanceCount() - 1;
                info->SetInstanceCount(count);
                if (!count)
                {
                    info->SetOneInstance(0);
                    ReleaseEvent(this, event);
                }
            }
        }
        else
        {
            ReleaseEvent(this, event);
        }
    }
}

void ZEngineDataBase::AddEventToUpdateLists(ZEventBase* event, unsigned int mask)
{
    int priority = event->m_priority;
    if (mask & EventType::FrameUpdate)
    {
        if (!m_pFrameUpdateList)
            m_pFrameUpdateList = new ZEventList(1000, 200, 200);
        m_pFrameUpdateList->AddEvent(event);
        mask &= ~EventType::FrameUpdate;
    }
    unsigned int ref = ConvPtr(event);
    // Bit 3 uses the embedded timer list. Bit 6 uses a sorted reference table.
    mask &= EventType::TimeUpdate | EventType::PushPopScene;
    for (int i = 0; i != 32 && mask; mask >>= 1, ++i)
    {
        if (mask & 1)
        {
            if (i == 3)
            {
                if (!m_TimeUpdateList.Find(ref))
                    m_TimeUpdateList.AddSort(ref, priority);
            }
            else
            {
                if (!m_pRouts[i])
                    m_pRouts[i] = new LINKSORTREFTAB(64, 0);
                if (!m_pRouts[i]->Exists(ref))
                    static_cast<LINKSORTREFTAB*>(m_pRouts[i])->AddSort(ref, (float)priority, 0);
            }
        }
    }
}

void ZEngineDataBase::RemoveEventFromUpdateLists(ZEventBase* event, unsigned int mask)
{
    if (mask & EventType::FrameUpdate)
    {
        m_pFrameUpdateList->RemoveEvent(event);
        mask &= ~EventType::FrameUpdate;
    }
    unsigned int ref = ConvPtr(event);
    if (mask & EventType::TimeUpdate)
    {
        mask &= ~EventType::TimeUpdate;
        m_TimeUpdateList.Remove(ref);
    }
    mask &= EventType::PushPopScene;
    for (int i = 0; mask; ++i, mask >>= 1)
        if (mask & 1)
            m_pRouts[i]->Remove(ref);
}

void ZEngineDataBase::CreateGeomClassInfoData()
{
    for (ZCLASSINFO* info = g_pClassFirst; info; info = info->Next)
    {
        info->m_lSceneInstanceCount = 0;
        if (info->ClassInfoType() == CIT_GeomClass)
        {
            ZGEOMCLASSINFO* geom = static_cast<ZGEOMCLASSINFO*>(info);
            if (geom->ParentClass())
            {
                for (ZCLASSINFO* parent = g_pClassFirst; parent; parent = parent->Next)
                {
                    if (parent->ClassInfoType() == CIT_GeomClass &&
                        !stricmp(geom->ParentClass(), parent->ClassInfoName()))
                    {
                        geom->Parent = parent;
                        break;
                    }
                }
            }
        }
    }
}

ZGEOMCLASSINFO* ZEngineDataBase::GetClassInfo(unsigned int type)
{
    for (ZCLASSINFO* info = g_pClassFirst; info; info = info->Next)
    {
        if (info->ClassInfoType() == CIT_GeomClass && static_cast<ZGEOMCLASSINFO*>(info)->Type() == type)
            return static_cast<ZGEOMCLASSINFO*>(info);
    }
    return 0;
}

ZCLASSINFO* ZEngineDataBase::GetClassInfo(const char* name, int kind)
{
    for (ZCLASSINFO* info = g_pClassFirst; info; info = info->Next)
    {
        if (info->ClassInfoType() == kind)
        {
            const char* text = info->ClassInfoName();
            if (!stricmp(text, name))
                return info;
            if (kind == CIT_RoutClass && !stricmp(static_cast<ZROUTCLASSINFO*>(info)->RoutName(), name))
                return info;
        }
    }
    return 0;
}

REFTAB* ZEngineDataBase::GetMaterialDescTab()
{
    return &m_rtMaterialDescs;
}

ZMaterialDesc* ZEngineDataBase::GetMaterialDesc(unsigned int key)
{
    REFTAB* materials = &m_rtMaterialDescs;
    if (materials)
    {
        RefRun run;
        materials->RunInitNxtRef(&run);
        ZMaterialDesc* desc = reinterpret_cast<ZMaterialDesc*>(materials->RunNxtRef(&run));
        while (run._RunPtr)
        {
            if (desc->m_textureTypeId == key)
                return desc;
            desc = reinterpret_cast<ZMaterialDesc*>(materials->RunNxtRef(&run));
        }
    }
    return 0;
}

void ZEngineDataBase::InitAllocSequencePercent(CHUNKFILE*, bool)
{
    m_fDisplayPercent = 0.0f;
}

void ZEngineDataBase::EndAllocSequencePercent(CHUNKFILE*)
{
    m_fDisplayPercent = 0.0f;
}

float ZEngineDataBase::SetAllocSequencePercent(ALLOCSEQUENCESTATUS status, const char*, float percent)
{
    if (status == AS_INCLUDESCENE)
        return 0.0f;
    float stages[] = { 0.0f, 0.2f, 0.4f, 0.8f, 0.9f, 0.95f, 1.0f };
    float start = stages[status];
    float value = start + (stages[status + 1] - start) * percent;
    if (m_fDisplayPercent + 0.002f < value)
    {
        m_fDisplayPercent = value;
        if (value != 0.0f && g_pSysInterface->m_currentRender)
            g_pSysInterface->m_currentRender->ProgressBar(value, 0xff7f0000, 0xff7f0000);
    }
    return m_fDisplayPercent;
}

void ZEngineDataBase::FreeRoutsLists()
{
    for (int i = 0; i < 32; ++i)
    {
        if (m_pRouts[i])
        {
            delete m_pRouts[i];
            m_pRouts[i] = 0;
        }
    }
    if (m_pFrameUpdateList)
    {
        delete m_pFrameUpdateList;
        m_pFrameUpdateList = 0;
    }
    m_TimeUpdateList.Clear();
}

void ZEngineDataBase::FreeSceneMemory()
{
    g_pSysInterface->UnlockRefs();
    FreeRoutsLists();
    if (g_pSysInterface->m_renderer->m_collision)
        g_pSysInterface->m_renderer->m_collision->FreeSceneMemory();
    if (m_pRoomColiTreeData)
    {
        delete[] m_pRoomColiTreeData;
        m_pRoomColiTreeData = 0;
    }
    if (m_pRoomInsideTreeData)
    {
        delete[] m_pRoomInsideTreeData;
        m_pRoomInsideTreeData = 0;
    }
    DeleteBoundTrees();
    DeleteAllGeoms();
    g_pSysInterface->m_engine->m_pEngineGeomControl->Clear();
    FreeLightTable();
    m_SceneCom.Clear();
    if (m_pStaticBuffer)
    {
        char* buffer = m_pStaticBuffer;
        m_pStaticBuffer = 0;
        delete buffer;
    }
    if (m_pPackedAnims)
    {
        delete m_pPackedAnims;
        m_pPackedAnims = 0;
    }
    for (ZRender* render = g_pSysInterface->m_currentRender; render; render = render->m_previous)
    {
        render->RemoveCameraList();
        render->FreeDrawBuffers();
    }
    g_pSysInterface->FreeActionMap();
    FreeMsgValues();
    UnlockMinMax();
    if (m_pDeletedNonRuntimeEvents)
    {
        delete m_pDeletedNonRuntimeEvents;
        m_pDeletedNonRuntimeEvents = 0;
    }
    CheckAndRemoveRefs();
    if (g_pSysInterface->m_renderer->m_frame)
        g_pSysInterface->m_renderer->m_frame->CleanSpriteBuffer();
    MarkNonRunTime();
    g_pSysInterface->LockRefs();
}

void ZEngineDataBase::PopValues(NewScene* scene)
{
    --m_lSceneDepth;
    g_pSysInterface->UnlockRefs();
    DeleteBoundTrees();
    if (g_pSysInterface->m_module)
        g_pSysInterface->m_module->PopScene();
    if (g_pScriptDll)
        g_pScriptDll->PopScene();
    if (g_pSysInterface->m_renderer)
        g_pSysInterface->m_renderer->PopScene();
    g_pSysInterface->LockRefs();
    FreeSceneMemory();
    g_pSysFile->RemoveAllBigs();

    m_pPackedAnims = scene->_pPackedAnims;
    m_pStaticBuffer = scene->_pStaticBuffer;
    m_pRoot = scene->_pRoot;
    m_lLockMinMax = scene->_lLockMinMax;
    m_pPackedTreeData = scene->_pPackedTreeData;
    m_pGeomBuffer = scene->_pGeomBuffer;
    if (g_pSysInterface->m_currentRender)
    {
        if (!scene->_ppZCameras)
            scene->_ppZCameras = new LINKSORTREFTAB(8, 0);
        g_pSysInterface->m_currentRender->SetCameraList(scene->_ppZCameras);
    }
    else
        delete scene->_ppZCameras;

    memcpy(m_pRouts, scene->_pRouts, sizeof(m_pRouts));
    memcpy(m_pZMsgStrings, scene->_pZMsgStrings, sizeof(m_pZMsgStrings));
    m_pZMessageHash = scene->_pMessageHash;
    if (scene->_pBigFiles)
        g_pSysFile->m_archives = scene->_pBigFiles;
    g_pSysInterface->m_frameTime = scene->_FrameTime;
    g_pSysInterface->m_preFrameTime = scene->_PreFrameTime;
    g_pSysInterface->ResetTime();
    g_pSysInterface->m_actTime = scene->_ActTime;
    g_pSysInterface->m_actions = scene->_pInputActions;
    m_pFrameUpdateList = scene->_pFrameUpdateList;
}

void ZEngineDataBase::PushValues(NewScene* scene)
{
    if (!m_lSceneDepth && g_pSysInterface->m_displaySettingsChanged)
        g_pSysInterface->RestartDisplay();

    m_rParticleControllerGeom = 0;
    m_pDeletedNonRuntimeEvents = new REFTAB(128, 0);
    m_lEventCount = 0;
    scene->_lLockMinMax = m_lLockMinMax;
    m_lLockMinMax = 0;
    ++m_lSceneDepth;
    if (g_pSysInterface->m_renderer)
        g_pSysInterface->m_renderer->PushScene("");
    if (m_pRoot)
    {
        scene->_pBigFiles = 0;
        scene->_pInputActions = g_pSysInterface->m_actions;
        g_pSysInterface->m_actions = 0;
        scene->_pStaticBuffer = m_pStaticBuffer;
        m_pStaticBuffer = 0;
        scene->_pPackedAnims = m_pPackedAnims;
        m_pPackedAnims = 0;
        scene->_pGeomBuffer = m_pGeomBuffer;
        m_pGeomBuffer = 0;
        scene->_pPackedTreeData = m_pPackedTreeData;
        m_pPackedTreeData = 0;
        scene->_pRoot = m_pRoot;
        scene->_ppZCameras = 0;
        memcpy(scene->_pRouts, m_pRouts, sizeof(m_pRouts));
        scene->_ppZCameras = g_pSysInterface->m_currentRender->GetCameraList();
        g_pSysInterface->m_currentRender->SetCameraList(0);
        g_pSysInterface->m_currentRender->SetCameraList(new LINKSORTREFTAB(8, 0));
        m_pRoot = 0;
        memset(m_pRouts, 0, sizeof(m_pRouts));
        memcpy(scene->_pZMsgStrings, m_pZMsgStrings, sizeof(m_pZMsgStrings));
        scene->_pMessageHash = m_pZMessageHash;
        scene->_FrameTime = g_pSysInterface->m_frameTime;
        scene->_PreFrameTime = g_pSysInterface->m_preFrameTime;
        scene->_ActTime = g_pSysInterface->m_actTime;
        scene->_pFrameUpdateList = m_pFrameUpdateList;
        m_pFrameUpdateList = 0;
        g_pSysInterface->ResetTime();
        memset(m_pZMsgStrings, 0, sizeof(m_pZMsgStrings));
        m_iNumRegisteredMessages = 0;
        m_pZMessageHash = 0;
        FreeMsgValues();
    }
}

void ZEngineDataBase::SendPushPopCommand(bool push)
{
    REFTAB* routines = m_pRouts[6];
    if (routines)
    {
        RefRun run;
        REH2_FOR_EACH_REF(routines, run, ref)
        {
            ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
            if (!event)
            {
                routines->RunDelRef(&run);
                continue;
            }
            ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(event->m_event.m_owner);
            if (!owner)
            {
                routines->RunDelRef(&run);
                continue;
            }
            if (event->m_classCall)
                owner->ClassPushPopScene(push);
            else
                event->Call(EventType::PushPopScene,
                    reinterpret_cast<void*>(static_cast<unsigned int>(push)), 0);
        }
    }
}

void __fastcall ZEngineDataBase::ScratchedDisk()
{
    g_pSysInterface->m_engine->GetGlobalCom()->SetVal("strErrorScene", g_pSysInterface->m_engine->GetSceneName(), CCOM_TYPE_STRING);
    g_pSysInterface->m_engine->PopAllScenes();
    g_pSysInterface->m_engine->PushScene("AllLevels\\ScratchedDisc");
    g_pSysInterface->m_engine->ControlSceneChange();
}

void ZEngineDataBase::ControlSceneChange()
{
    if (!m_bSceneChange)
        return;

    for (int i = 0; i < 2; ++i)
        for (ZRender* render = g_pSysInterface->m_currentRender; render; render = render->m_previous)
            render->Update();
    m_bSceneChange = false;

    LINKREFTAB* stack = &m_SceneStack;
    if (stack)
    {
        RefRun run;
        stack->RunInitNxtRef(&run);
        while (unsigned int* entry = stack->RunNxtRefPtr(&run))
        {
            NewScene* scene = reinterpret_cast<NewScene*>(entry + 1);
            if (!scene->_bNew)
                break;
            if (!scene->_bPush)
            {
                scene->_bNew = false;
                PopValues(scene);
                g_pSysInterface->LockRefs();
                stack->RunDelRef(&run);
                if (!stack->Count())
                    g_pSysInterface->RequestClose();
            }
        }
    }

    LINKREFTAB* reverse = &m_SceneStack;
    if (reverse)
    {
        RefRun run;
        reverse->RunInitPrevRef(&run);
        while (REF* entry = reverse->RunPrevRefPtr(&run))
        {
            NewScene* scene = reinterpret_cast<NewScene*>(entry + 1);
            if (!scene->_bNew)
                continue;
            if (!scene->_bPush)
                ModuleDebugBreak();
            scene->_bNew = false;
            PushValues(scene);
            g_pSysInterface->LockRefs();

            MYSTR name = scene->_SceneName;
            MYSTR path = g_pSysInterface->ScenesPath();
            if (!strchr(name, '.'))
            {
                if (!stricmpend(g_pSysInterface->m_defaultScene, ".zip"))
                    name += ".zip";
                else
                    name += ".gms";
            }
            if (!stricmpend(name, ".gms"))
            {
                // Both calls reference the same "Cache" literal in the Windows image.
                if (stristr(name, "Cache") && !stristr(name, "Cache"))
                {
                    char* separator = strrchr(name, '\\');
                    MYSTR file = separator;
                    *separator = 0;
                    name += "\\Cache\\";
                    name += file;
                }
                if (!strchr(name, ':') && *static_cast<char*>(path))
                {
                    if (!memicmp(name, path, path.Length()))
                        m_FileName = name;
                    else if (path[path.Length() - 1] != ':')
                        m_FileName = path + "\\" + name;
                    else
                        m_FileName = path + name;
                    name = m_FileName;
                }
                else
                    m_FileName = name;
            }
            else if (name.Length())
            {
                if (!strchr(name, ':'))
                {
                    m_FileName = path + "\\" + name;
                    name = m_FileName;
                }
                if (!strchr(name, '.'))
                    name += ".gms";
                m_FileName = name;
            }

            if (g_pSysInterface->m_loadGameSlot)
                LoadGame1();
            if (g_pSysInterface->m_sound)
                g_pSysInterface->m_sound->PushScene(name);
            if (g_pScriptDll)
                g_pScriptDll->PushScene(name);

            g_pSysFile->RemoveAllBigs();
            MYSTR zip = CalcCacheFileName("zip");
            InitAllocSequencePercent(0, false);
            SetAllocSequencePercent(AS_ZIPLOAD, name, 0.0f);
            g_pSysFile->LoadWholeSceneZip(zip);
            SetAllocSequencePercent(AS_ZIPLOAD, name, 1.0f);

            MYSTR sup = CalcCacheFileName("sup");
            int size = g_pSysFile->GetSize(sup, false);
            if (size < 0)
            {
                g_pSysCom->UPrintFAlways("always: ERROR: Unable to find file %s", sup.operator char*());
                ModuleDebugBreak();
            }
            g_pSysMem->SetAllocDirection(-1);
            char* data = new char[size];
            g_pSysMem->SetAllocDirection(0);
            if (size != g_pSysFile->Load(sup, data, size, 0, false))
            {
                g_pSysCom->UPrintFAlways("always: ERROR: Loading file %s", sup.operator char*());
                ModuleDebugBreak();
            }
            SetAllocSequencePercent(AS_INCLUDESCENE, name, 0.0f);
            AllocSequence(reinterpret_cast<CHUNKFILE*>(data));
            g_pSysFile->RemoveBig("GeomFiles");
            g_pSysInterface->m_loadGameSlot = 0;
        }
    }
}

void ZEngineDataBase::DeleteSceneChunk(CHUNKFILE* chunk)
{
    delete chunk;
}

inline void FrameUpdateTimer::RecordClassTime(ZGEOM* owner, ZEventBase* event, int type, __int64 elapsed)
{
    if (!event->m_event.m_timeData)
    {
        AllocateTimeData(event->m_event.m_timeData);
        event->m_event.m_timeData->m_rGeom = g_pSysInterface->m_engine->GeomPtrToRef(owner);
        event->m_event.m_timeData->m_rEvent = ConvPtr(event);
        event->m_event.m_timeData->m_lCurType = type;
        event->m_event.m_timeData->m_pTimerName = owner->m_classInfo->ClassInfoName();
    }
    event->m_event.m_timeData->m_lCurTime += (int)elapsed;
}

void ZEngineDataBase::TimerUpdate()
{
    ZEventBase* only = m_pOnlyEventUpdate;
    while (m_TimeUpdateList.Count())
    {
        ZTimeUpdateElement* element = m_TimeUpdateList.First();
        while (element)
        {
            ZTimeUpdateElement* next = element->m_pNxt;
            ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(element->m_rEvent));
            if (!event)
            {
                m_TimeUpdateList.Remove(element);
                element = next;
                continue;
            }
            if (g_pSysInterface->m_frameTime.secs <= event->m_time.secs)
                return;
            ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(event->m_event.m_owner);
            if (!owner)
            {
                m_TimeUpdateList.Remove(element);
                element = next;
                continue;
            }
            if (!(owner->m_pBaseGeom->Control() & BaseGeomControl::EventsInitialized))
            {
                m_TimeUpdateList.Remove(element);
                element = next;
                continue;
            }

            if (!owner->m_events)
            {
                owner->CalcTotalName(true);
                ModuleDebugBreak();
            }
            if (!owner->m_events->timer)
            {
                owner->CalcTotalName(true);
                ModuleDebugBreak();
            }
            TIMETYPE& current = event->m_time;
            g_pSysInterface->m_eventTime = current;
            event->m_time.secs += (int)(event->m_interval * 1024.0f);
            m_TimeUpdateList.SetTime(element, current);
            if (m_bPause && !(event->m_mask & RoutCase::UpdateWhenPaused))
                break;
            if (event->m_pause.secs && current.secs < event->m_pause.secs)
                break;

            if (event->m_classCall)
            {
                if (!g_pSysCom->m_timeData)
                    event->m_event.m_timeData = 0;
                __int64 ticks = g_pSysInterface->TimeStampCounter(REH2_SOURCE_FILE, 4205);
                if (!only || only == event)
                    g_frameTimer.ClassTimeUpdate(owner);
                if (g_pSysCom->m_timeData)
                {
                    ticks = g_pSysInterface->TimeStampCounter(REH2_SOURCE_FILE, 4215) - ticks;
                    FrameUpdateTimer::RecordClassTime(owner, event, 0x8000008, ticks);
                }
            }
            else if (!only || only == event)
                g_frameTimer.EventTimeUpdate(event);
            break;
        }
    }
}

void ZEngineDataBase::FrameUpdate()
{
    if (m_pFrameUpdateList)
        m_pFrameUpdateList->Update();
}

// Only the first virtual entry is known from the save-object dispatch.
void SoundLort()
{
    if (g_pSysInterface->m_sound)
    {
        g_pSysInterface->m_sound->DispatchSoundEvents();
        g_pSysInterface->m_sound->RenderFrame();
    }
}

void ZEngineDataBase::MainLoop(bool updateRender)
{
    g_pSysInterface->UnlockRefs();
    unsigned int counter = static_cast<ZSysInterfaceWin*>(g_pSysInterface)->m_counter + 1;
    if (g_pSysInterface->m_sound)
        g_pSysInterface->m_sound->InitFrame();
    if (g_pScriptDll && !m_bPause)
        static_cast<ZScriptDll*>(g_pScriptDll)->ScheduleProcesses();

    g_frameTimer.BeginFrame();
    SetSaveObject(0);
    unsigned int color = g_pSysMem->SetMemColor(0x8f0fff);
    TimerUpdate();
    g_pSysMem->SetMemColor(0xffffff);
    counter *= 2;
    FrameUpdate();
    g_pSysMem->SetMemColor(color);
    g_frameTimer.EndFrame();
    g_pSysInterface->m_engine->m_pEngineGeomControl->UpdateMovedGeoms();

    if (updateRender)
    {
        for (ZRender* render = g_pSysInterface->m_currentRender; render; render = render->m_previous)
        {
            render->Update();
            counter *= static_cast<ZSysInterfaceWin*>(g_pSysInterface)->m_counter;
        }
    }
    SoundLort();
    static_cast<ZSysInterfaceWin*>(g_pSysInterface)->m_counter = counter;
    g_pSysCom->SendTimeData();

    if (m_pSaveObject)
    {
        ZSaveClass* object = m_pSaveObject;
        m_pSaveObject = 0;
        if (g_pSysInterface->m_sound)
        {
            g_pSysInterface->m_sound->Pause(true);
            g_pSysInterface->m_sound->RenderFrame();
        }
        object->Save();
        g_pSysInterface->ResetTime();
        if (g_pSysInterface->m_sound)
            g_pSysInterface->m_sound->Pause(false);
    }
    g_pSysInterface->LockRefs();
    ControlSceneChange();
}

// VC6 removes the two calls if the empty bodies precede MainLoop.
void FrameUpdateTimer::BeginFrame()
{
}

void FrameUpdateTimer::EndFrame()
{
}

ZSoundObject* ZEngineDataBase::SRefToPtr(SREF ref)
{
    if (!g_pSysInterface->m_sound)
        return 0;
    return g_pSysInterface->m_sound->SRefToPtr(ref);
}

SREF ZEngineDataBase::SPtrToRef(ZSoundObject* sound)
{
    if (!g_pSysInterface->m_sound)
        return 0;
    return g_pSysInterface->m_sound->SPtrToRef(sound);
}

REF ZEngineDataBase::GeomPtrToRef(ZBaseGeom* geometry)
{
    return m_pGeomBuffer->GeomPtrToRef(geometry);
}

REF ZEngineDataBase::GeomPtrToRef(ZGEOM* geometry)
{
    return m_pGeomBuffer->GeomPtrToRef(geometry);
}

ZBaseGeom* ZEngineDataBase::GeomRefToBasePtr(unsigned int id)
{
    return m_pGeomBuffer->GeomRefToBasePtr(id);
}

ZGEOM* ZEngineDataBase::GeomRefToPtr(unsigned int id)
{
    return m_pGeomBuffer->GeomRefToPtr(id);
}

bool ZEngineDataBase::CheckGRefActive(unsigned int id)
{
    return m_pGeomBuffer->CheckGRefActive(id);
}

unsigned int ZEngineDataBase::GetNextAnimId()
{
    return m_AnimIdCount++;
}

void ZEngineGeomControl::UpdateChangedLights(ZBaseGeom** lights, unsigned int count)
{
    if (g_pSysInterface->m_engine->GetListUser())
        for (unsigned int i = 0; i != count; ++i)
            lights[i]->LightNotifyPotentialDetachment(true);
}

ZEngineGeomControl::ZEngineGeomControl()
{
    m_count = 0;
}

void ZEngineGeomControl::Clear()
{
    m_count = 0;
}

void ZEngineGeomControl::GeomMoved(ZBaseGeom* geometry)
{
    if (!g_pSysInterface->m_engine->IsPureWorldFile())
    {
        if (!m_moveQueueEnabled || (geometry->Control() & (BaseGeomControl::MoveQueued | BaseGeomControl::OwnerDraw)))
            return;
        if (m_count == Capacity)
            UpdateMovedGeoms();
        geometry->SetControl(BaseGeomControl::MoveQueued | BaseGeomControl::LightChanges, 0);
        m_refs[m_count++] = g_pSysInterface->m_engine->GeomPtrToRef(geometry);
    }
    else
    {
        if (g_pSysInterface->m_engine->GetListUser())
            g_pSysInterface->m_engine->GetListUser()->NotifyAllMembers(geometry);
        geometry->AdjustMinMax(0);
    }
}

void ZEngineGeomControl::UpdateMovedGeoms()
{
    unsigned int count = 0;
    for (unsigned int i = 0; i != m_count; ++i)
    {
        ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(m_refs[i]);
        if (geom)
        {
            geom->SetControl(0, BaseGeomControl::MoveQueued);
            m_moved[count++] = geom;
        }
    }

    if (m_moveQueueEnabled)
    {
        m_count = count;
        for (unsigned int j = 0; j != m_count; ++j)
        {
            ZBaseGeom* geom = m_moved[j];
            if (geom->Control() & BaseGeomControl::OwnerDraw)
                continue;
            if (geom->Control() & BaseGeomControl::Dynamic)
                geom->DynamicPosChanged();
            else if (!g_pSysInterface->m_engine->MinMaxLocked())
                geom->AdjustMinMax(0);
        }
        JonsLights();
    }
    m_count = 0;
}

void ZEngineGeomControl::JonsLights()
{
    ZBaseGeom* lights[128];
    unsigned int count = 0;
    for (unsigned int i = 0; i != m_count; ++i)
    {
        ZBaseGeom* geom = m_moved[i];
        if (geom->Control() & BaseGeomControl::InactiveOrHidden)
            continue;
        unsigned int type = geom->GetType();
        if (type & GeomType::Light)
        {
            if (geom->ListId())
                lights[count++] = geom;
        }
        else if (type & GeomType::Group)
        {
            ZGROUP* group = static_cast<ZGROUP*>(geom->m_pExtraGeom);
            const ZBaseGeom* child = group->m_pBaseGeom;
            while (child)
            {
                if (child->ListId() && !(child->Control() & BaseGeomControl::InactiveOrHidden))
                {
                    if ((child->Control() & BaseGeomControl::LightChanges) != BaseGeomControl::LightChanges)
                        const_cast<ZBaseGeom*>(child)->SetControl(BaseGeomControl::LightChanges, 0);
                    if (child->GetType() & GeomType::Light)
                        lights[count++] = const_cast<ZBaseGeom*>(child);
                }
                group->RecurGetNextExclRoom(&child);
            }
        }
    }
    UpdateChangedLights(lights, count);
}

void ZEngineDataBase::EnableResources()
{
    if (m_lDisableResources > 0)
    {
        --m_lDisableResources;
    }
}

void ZEngineDataBase::DisableResources()
{
    ++m_lDisableResources;
}

bool ZEngineDataBase::ResourcesDisabled()
{
    return m_lDisableResources != 0 ? true : false;
}

unsigned short ZEngineDataBase::AddGeomResource(const char* name, unsigned int id)
{
    ModuleDebugBreak();
    return 0;
}

FrameUpdateTimer g_frameTimer;

FrameUpdateTimer::FrameUpdateTimer()
{
    m_mode = 0.0f;
    m_count = 0;
}

FrameUpdateTimer::~FrameUpdateTimer()
{
    if (g_pSysInterface)
    {
        g_pSysInterface->UnregisterCommand(m_command);
        delete m_command;
    }
    m_command = 0;
}

void FrameUpdateTimer::Register()
{
    if (m_command)
    {
        if (g_pSysInterface)
            g_pSysInterface->UnregisterCommand(m_command);
        delete m_command;
    }
    // The original help text disagrees with the mode tests below.
    m_command = new CConsoleCommandVar("calls",
        "1=ClassFrameUpdate 2=EventsFrameUpdate 1=ClassTimeUpdate 3=EventsTimeUpdate", &m_mode);
    g_pSysInterface->RegisterCommand(m_command);
    m_count = 0;
}

void FrameUpdateTimer::Start(const char*)
{
    if (m_frame != g_pSysInterface->m_renderPasses)
    {
        m_count = 0;
        m_frame = g_pSysInterface->m_renderPasses;
    }
    m_ticks = g_pSysInterface->TimeStampCounter(REH2_SOURCE_FILE, 4728);
}

void FrameUpdateTimer::Stop(const char*)
{
    m_ticks = g_pSysInterface->TimeStampCounter(REH2_SOURCE_FILE, 4732) - m_ticks;
    ++m_count;
}

void FrameUpdateTimer::EventFrameUpdate(ZEventBase* event)
{
    if (m_mode == 2.0f)
    {
        Start("EventFrameUpdate");
        event->Call(EventType::FrameUpdate, 0, 0);
        Stop(event->m_name);
    }
    else
        event->Call(EventType::FrameUpdate, 0, 0);
}

void FrameUpdateTimer::ClassFrameUpdate(ZGEOM* owner, ZEventBase* event)
{
    if (!g_pSysCom->m_timeData)
        event->m_event.m_timeData = 0;
    __int64 start = g_pSysInterface->TimeStampCounter(REH2_SOURCE_FILE, 4758);
    if (m_mode == 1.0f)
    {
        const char* type = owner->m_classInfo->ClassInfoName();
        MYSTR name(type);
        name += "::";
        name += objectName(owner);
        Start("ClassFrameUpdate");
        owner->ClassFrameUpdate();
        Stop(name);
    }
    else
        owner->ClassFrameUpdate();

    if (g_pSysCom->m_timeData)
    {
        __int64 elapsed = g_pSysInterface->TimeStampCounter(REH2_SOURCE_FILE, 4775) - start;
        RecordClassTime(owner, event, 0x8000010, elapsed);
    }
}

void FrameUpdateTimer::EventTimeUpdate(ZEventBase* event)
{
    // Profiling mode calls the frame event even in this time-update path.
    if (m_mode == 4.0f)
    {
        Start("EventTimeUpdate");
        event->Call(EventType::FrameUpdate, 0, 0);
        Stop(event->m_name);
    }
    else
        event->Call(EventType::TimeUpdate, 0, 0);
}

void FrameUpdateTimer::ClassTimeUpdate(ZGEOM* owner)
{
    // The unprofiled path uses ClassFrameUpdate in the Windows build.
    if (m_mode == 3.0f)
    {
        Start("ClassTimeUpdate");
        owner->ClassTimeUpdate();
        Stop(objectName(owner));
    }
    else
        owner->ClassFrameUpdate();
}

void ZEngineDataBase::DumpUsedResources()
{
}

void ZEngineDataBase::CreateRoomTrees()
{
}

// The next three Windows exports fold to the same return as CreateRoomTrees.
// SLUS calls the allocator hooks in its two simple-malloc methods.
void ZEngineDataBase::InitializeSimpleMalloc()
{
}

void ZEngineDataBase::CloseSimpleMalloc()
{
}

void ZEngineDataBase::FreeDlcFiles()
{
}

void ZEngineDataBase::RegisterZDefine(const char*, char*, int)
{
}
