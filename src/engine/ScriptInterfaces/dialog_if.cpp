#define REH2_SOURCE_FILE "Z:\\code\\engine\\ScriptInterfaces\\dialog_if.cpp"

#include "engine/ScriptInterfaces/script_factory.h"
#include "engine/ScriptInterfaces/script_string_result.h"
#include "dialog_if.h"
#include "engine/geomsbase/soundstop_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/audio/audio.h"
#include "engine/audio/soundevent.h"
#include "engine/audio/subtitle.h"
#include "engine/geomsextend/zplayer.h"
#include "engine/geomsextend/zactor.h"
#include <stdlib.h>
#include "engine/enginedata/resourcecollection.h"
#include "engine/SDL_Engine/Glacier/saveload.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/eventsbase/cutsequence_inline.h"
#include "engine/eventsbase/cutrequest_inline.h"
#include "engine/system/actions.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsextend/zlnkwhands.h"
#include "engine/geomsextend/ziklnkobj.h"

DEFINE_CALL_TABLE(ZScriptDialogInterface_t, 50)

ZScriptDialogInterface_t::ZScriptDialogInterface_t()
{
    inProgress = false;
    subtitlesActive = false;
    actorB = 0;
    actorA = 0;
    soundRef = 0;
    soundA = 0;
    soundB = 0;
    textDuration = 0;
    time = TIMETYPE();
}

ZScriptDialogInterface_t::~ZScriptDialogInterface_t() {}

ZScriptDialogInterface_t::ZScriptDialogInterface_t(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
    : OpaqueType_t(serial, buffer)
{
    fromSerial(serial, buffer);
    ZLoadGame& game = static_cast<LoadSerialInfo_t&>(serial).gameStream();
    unsigned int refA, refB;
    game >> turnActorA >> turnActorB >> positionA >> positionB >> orientationA >> orientationB;
    game >> headTargetA >> headTargetB;
    game >> inProgress >> subtitlesActive >> cameraToggled;
    game >> control;
    game >> refA;
    game >> refB;
    game >> value85 >> value89;
    game >> textDuration >> time;
    game >> soundRef >> soundA >> soundB;
    actorA = g_pSysInterface->m_engine->GeomRefToPtr(refA);
    actorB = g_pSysInterface->m_engine->GeomRefToPtr(refB);
    getRegisterInfo();
}

void ZScriptDialogInterface_t::toSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    OpaqueType_t::toSerial(serial, buffer);
    ZSaveGame& game = static_cast<SaveSerialInfo_t&>(serial).gameStream();
    unsigned int refA = g_pSysInterface->m_engine->GeomPtrToRef(actorA);
    unsigned int refB = g_pSysInterface->m_engine->GeomPtrToRef(actorB);
    game << turnActorA << turnActorB << positionA << positionB << orientationA << orientationB;
    game << headTargetA << headTargetB;
    game << inProgress << subtitlesActive << cameraToggled;
    game << control;
    game << refA;
    game << refB;
    game << value85 << value89;
    game << textDuration << time;
    game << soundRef << soundA << soundB;
}

void ZScriptDialogInterface_t::fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&) {}

void ZScriptDialogInterface_t::collectOpaqueInfo(OpaqueObjectSerialBuffer_t&) {}

DEFINE_GLOBAL_FACTORY(ZScriptDialogInterface_t, pGlobalDialogIf)

OpaqueType_t* __fastcall ZScriptDialogInterface_t::produce(int)
{
    if (!pGlobalDialogIf)
    {
        pGlobalDialogIf = new ZScriptDialogInterface_t;
        pGlobalDialogIf->buildCMM();
        return pGlobalDialogIf;
    }
    return pGlobalDialogIf->referenceCopy();
}

void ZScriptDialogInterface_t::consume(OpaqueType_t*)
{
    pGlobalDialogIf->cleanCMM();
    delete pGlobalDialogIf;
    pGlobalDialogIf = 0;
}

void ZScriptDialogInterface_t::clean()
{
    if (pGlobalDialogIf)
    {
        pGlobalDialogIf->cleanCMM();
        delete pGlobalDialogIf;
    }
    pGlobalDialogIf = 0;
}

DEFINE_SINGLETON_METHODS(ZScriptDialogInterface_t)

void ZScriptDialogInterface_t::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(SetSound, "SetSound", "", "Float soundA, Float soundB");  // Inferred script name.
    REGISTER_SCRIPT_CALL(SetActorA, "SetActorA", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(SetActorB, "SetActorB", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(SetDlgControl, "SetDlgController", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(DlgInProgress, "DlgInProgress", "Int a", "");
    REGISTER_SCRIPT_CALL(RequestEnter, "RequestEnter", "Int a", "");
    REGISTER_SCRIPT_CALL(Enter, "Enter", "Int a", "");
    REGISTER_SCRIPT_CALL(EnterToggle, "EnterToggle", "", "");
    REGISTER_SCRIPT_CALL(Leave, "Leave", "", "");
    REGISTER_SCRIPT_CALL(ToggleCamera, "ToggleCamera", "", "");
    REGISTER_SCRIPT_CALL(ShowText, "ShowText", "Float a", "String pszText");
    REGISTER_SCRIPT_CALL(ShowText3D, "ShowText3D",
        "Float a", "String key, SceneRef source, Float distance, Float duration");
    REGISTER_SCRIPT_CALL(OneLiner, "OneLiner",
        "SoundRef result", "String key, SceneRef source, Float volume, Float distance");
    REGISTER_SCRIPT_CALL(RemoveText, "RemoveText", "", "");
    REGISTER_SCRIPT_CALL(ResourceExists, "ResourceExists", "Int a", "String a");
    REGISTER_SCRIPT_CALL(GetResource, "GetResource", "String s", "String szKey");
    REGISTER_SCRIPT_CALL(IsShowingText, "IsShowingText", "Int result", "");
    REGISTER_SCRIPT_CALL(ShowSoundText, "ShowSoundText", "", "SoundRef sound");
    REGISTER_SCRIPT_CALL(DisableMapAndDrag, "DisableMapAndDrag", "", "");
}

DEFINE_SCRIPT_DISPATCH(ZScriptDialogInterface_t)

void ZScriptDialogInterface_t::SetActorA(OpaqueCallParameters_t& args)
{
    actorA = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    turnActorA = true;
}

inline void ZScriptDialogInterface_t::TurnActorA(OpaqueCallParameters_t& args)
{
    turnActorA = (*args.input)[0].value != 0;
}

void ZScriptDialogInterface_t::SetActorB(OpaqueCallParameters_t& args)
{
    actorB = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    turnActorB = true;
}

inline void ZScriptDialogInterface_t::TurnActorB(OpaqueCallParameters_t& args)
{
    turnActorB = (*args.input)[0].value != 0;
}

void ZScriptDialogInterface_t::SetSound(OpaqueCallParameters_t& args)
{
    soundA = (*args.input)[0].number;
    soundB = (*args.input)[1].number;
}

void ZScriptDialogInterface_t::SetDlgControl(OpaqueCallParameters_t& args)
{
    control = (*args.input)[0].value;
}

void ZScriptDialogInterface_t::DlgInProgress(OpaqueCallParameters_t& args)
{
    int active = inProgress;
    (*args.output)[0].setInt(active);
}

void ZScriptDialogInterface_t::RequestEnter(OpaqueCallParameters_t& args)
{
    (*args.output)[0].setInt(0);
    if (!actorA || !actorB || !control)
        return;

    if ((int)ReadSceneCom("HitmanDisabled"))
    {
        LINKREFTAB* queue = CutSequenceRequest::Queue();
        if (!queue)
            return;

        CutSequenceRequest* entry = CutSequenceRequest::FromWords(queue->Add(control));
        entry->caller = 0;
        entry->message = REH2_REGISTER_MESSAGE("DLG_ENTER", 362);
    }
    else
        actorA->SendCommand(control,
            REH2_REGISTER_MESSAGE("DLG_ENTER", 364), 0);
    (*args.output)[0].setInt(1);
}

void ZScriptDialogInterface_t::getRegisterInfo()
{
    writeSubtitle = REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", 376);
    clearSubtitles = REH2_REGISTER_MESSAGE("SubTitlesClear", 377);
    displayShow = REH2_REGISTER_MESSAGE("MSG_WEAPONSDISPLAYSHOW", 378);
    cameraSetup = REH2_REGISTER_MESSAGE("DialogCamera_Setup", 379);
    cameraStop = REH2_REGISTER_MESSAGE("DialogCamera_Stop", 380);
    cameraSwitch = REH2_REGISTER_MESSAGE("DialogCamera_Switch", 381);
    choiceCancel = REH2_REGISTER_MESSAGE("MSG_CHOICECANCEL", 382);

    osd = ReadSceneGeom<ZGEOM>("rOSD");
    osdRef = ReadSceneCom("rOSD");
    camera = ReadSceneGeom<ZGEOM>("DialogCamera");
}

static inline void SetDialogActions(bool exclusive)
{
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("OSDCancel", exclusive);
    SetCutSequenceActionOwnership(exclusive);
}

void ZScriptDialogInterface_t::Enter(OpaqueCallParameters_t& args)
{
    (*args.output)[0].setInt(0);
    if (inProgress || !actorA || !actorB)
        return;

    if ((int)ReadSceneCom("HitmanDisabled"))
    {
        g_pSysInterface->m_engine->m_pRoot->SendCommand(control,
            REH2_REGISTER_MESSAGE("Msg_OsdCancel", 401), 0);
        return;
    }
    cameraToggled = true;
    getRegisterInfo();
    ZPlayer* player = ReadSceneGeom<ZPlayer>("HitmanGround");
    if (player)
    {
        player->DisableControls();
        player->ClassCommand(REH2_REGISTER_MESSAGE("SetDialogMaster", 415),
            (void*)g_pSysInterface->m_engine->GeomPtrToRef(actorA));
    }
    if (actorA && actorB)
    {
        actorB->GetRootTM(orientationB, positionB);
        actorA->GetRootTM(orientationA, positionA);
        if (actorA->IsDerivedFrom(ZLNKWHANDS::TypeID))
        {
            ZLNKWHANDS* link = static_cast<ZLNKWHANDS*>(actorA);
            if (turnActorA)
                link->ForceFacing(positionB);
            link->SetDialog(true);
            headTargetA = link->GetHeadTarget();
            link->SetHeadTarget(g_pSysInterface->m_engine->GeomPtrToRef(actorB));
        }
        if (actorB->IsDerivedFrom(ZLNKWHANDS::TypeID))
        {
            ZLNKWHANDS* link = static_cast<ZLNKWHANDS*>(actorB);
            if (turnActorB)
                link->ForceFacing(positionA);
            link->SetDialog(true);
            headTargetB = link->GetHeadTarget();
            link->SetHeadTarget(g_pSysInterface->m_engine->GeomPtrToRef(actorA));
        }
    }
    g_pSysInterface->m_engine->m_pRoot->SendCommand(osdRef, displayShow, 0);
    AdjustHitmanDisabled(1);
    g_pSysInterface->m_engine->m_pRoot->SendCommand(osdRef,
        REH2_REGISTER_MESSAGE("MSG_OSDADDOWNER", 459), (void*)control);

    ZGEOM* crossHair = ReadSceneGeom<ZGEOM>("CrossHair");
    if (crossHair)
        crossHair->Hide(true);

    // Camera setup receives B first and then A. The order field name
    // and the meaning of its four selectors remain provisional.
    struct CameraSetup
    {
        unsigned int actorBRef, actorARef;
        int order[4];
    } setup;
    setup.actorARef = g_pSysInterface->m_engine->GeomPtrToRef(actorA);
    setup.actorBRef = g_pSysInterface->m_engine->GeomPtrToRef(actorB);
    memset(setup.order, 0, sizeof(setup.order));
    setup.order[0] = 1;
    setup.order[1] = 2;
    setup.order[2] = 4;
    setup.order[3] = 3;
    g_pSysInterface->m_engine->m_pRoot->SendCommand(camera, cameraSetup, &setup);
    inProgress = true;
    SetDialogActions(true);
    (*args.output)[0].setInt(1);
}

void ZScriptDialogInterface_t::Leave(OpaqueCallParameters_t& args)
{
    if (!inProgress)
        return;

    inProgress = false;
    if (subtitlesActive)
        RemoveText(args);
    if (osd)
        osd->SendCommand(osd, clearSubtitles, 0);
    if (osd)
        osd->SendCommand(osd, choiceCancel, 0);
    if (camera)
        camera->SendCommand(camera, cameraStop, 0);

    actorA->SendCommand(osdRef, REH2_REGISTER_MESSAGE("MSG_OSDREMOWNER", 519),
        (void*)g_pSysInterface->m_engine->GeomPtrToRef(actorA));
    osd->SendCommand(osdRef, displayShow, (void*)1);

    AdjustHitmanDisabled(-1);
    LINKREFTAB* queue = CutSequenceRequest::Queue();
    if (queue && queue->Count())
    {
        REF ref, caller;
        unsigned short message;
        CutSequenceRequest::Pop(queue, ref, caller, message);
        ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (target)
            target->SendCommand(message, (void*)caller, 0);
    }
    ZGEOM* crossHair = ReadSceneGeom<ZGEOM>("CrossHair");
    if (crossHair)
        crossHair->Hide(false);

    if (actorA->IsDerivedFrom(ZLNKWHANDS::TypeID))
    {
        ZLNKWHANDS* link = static_cast<ZLNKWHANDS*>(actorA);
        if (turnActorA)
        {
            float target[3];
            vaddscalar(target, positionA, orientationA, -100.f);
            link->ForceFacing(target);
        }
        link->SetDialog(false);
        link->SetHeadTarget(headTargetA);
    }
    if (actorB->IsDerivedFrom(ZLNKWHANDS::TypeID))
    {
        ZLNKWHANDS* link = static_cast<ZLNKWHANDS*>(actorB);
        if (turnActorB)
        {
            float target[3];
            vaddscalar(target, positionB, orientationB, -100.f);
            link->ForceFacing(target);
        }
        link->SetDialog(false);
        link->SetHeadTarget(headTargetB);
    }
    actorA = actorB = 0;
    ZPlayer* player = ReadSceneGeom<ZPlayer>("HitmanGround");
    if (player)
        player->EnableControls();
    control = 0;
    SetDialogActions(false);
    actorA = 0;
    actorB = 0;
}

void ZScriptDialogInterface_t::EnterToggle(OpaqueCallParameters_t& args)
{
    (*args.output)[0].setInt(0);
    Enter(args);
    if ((*args.output)[0].value)
    {
        ToggleCamera(args);
        (*args.output)[0].setInt(1);
    }
}

void ZScriptDialogInterface_t::ToggleCamera(OpaqueCallParameters_t& args)
{
    if (inProgress)
    {
        actorA->SendCommand(camera, cameraSwitch, 0);
        cameraToggled = !cameraToggled;
    }
}

void ZScriptDialogInterface_t::ShowText(OpaqueCallParameters_t& args)
{
    const char* text = (*args.input)[0].getConstStringValue();
    (*args.output)[0] = DoShowText(text, true, 0, 100.0f, 2.5f);
}

// Both speech paths use the same setup. The helper name is provisional.
static __forceinline void PlayDialogWave(SREF& ref, REF source, int wave,
                                         float volume, float distance)
{
    if (source)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(source);
        if (geom->IsDerivedFrom(ZIKLNKOBJ::TypeID))
        {
            ref = static_cast<ZIKLNKOBJ*>(geom)->PlaySoundSpeech(wave, SoundEvent::Suppress, 0);
            ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
            if (sound)
            {
                sound->m_volume = volume;
                sound->SetMinDistance(distance);
                if (geom->IsDerivedFrom(ZActor::TypeID))
                    sound->SetPitch(static_cast<ZActor*>(geom)->GetActorVoicePitch());
            }
        }
        else
        {
            ref = static_cast<ZGROUP*>(geom->Parent())->AddSound3d(
                geom->m_pBaseGeom->Mat(), geom->m_pBaseGeom->Pos(), wave, 0, 0, 0);
        }
    }
    else
    {
        ref = g_pSysInterface->m_engine->m_pRoot->AddSound2d(wave);
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
        {
            sound->m_volume = 40.f;
            sound->m_group = SoundGroup::Speech;
        }
    }
}

void ZScriptDialogInterface_t::OneLiner(OpaqueCallParameters_t& args)
{
    SREF ref = 0;
    const char* key = (*args.input)[0].object->getConstStringValue();
    REF source = (*args.input)[1].value;
    float volume = (*args.input)[2];
    float distance = (*args.input)[3];
    if (g_pSysInterface->m_engine->m_pLocaleResources && g_pSysInterface->m_sound)
    {
        Resource result;
        Resource* resource = g_pSysInterface->m_engine->m_pLocaleResources->GetResource(key, &result);
        if (resource)
        {
            const char* name = resource->GetFilename();
            if (name)
            {
                MYSTR filename("*");
                filename += name;
                const char* file = filename;
                int wave = g_pSysInterface->m_sound->FindWave(file);
                if (wave)
                {
                    PlayDialogWave(ref, source, wave, volume, distance);
                }
            }
        }
    }
    (*args.output)[0] = (int)ref;
}

void ZScriptDialogInterface_t::ShowText3D(OpaqueCallParameters_t& args)
{
    float duration = (*args.input)[3];
    float distance = (*args.input)[2];
    StackData_t& source = (*args.input)[1];
    OpaqueType_t* text = (*args.input)[0].object;
    (*args.output)[0] = DoShowText(text->getConstStringValue(), true, source.value, distance, duration);
}

void ZScriptDialogInterface_t::IsShowingText(OpaqueCallParameters_t& args)
{
    if (soundRef)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(soundRef);
        if (sound)
        {
            if (sound->m_duration > 0.0f)
            {
                (*args.output)[0] = 1;
                return;
            }
        }
        else
        {
            (*args.output)[0] = 0;
            return;
        }
    }
    if (TIMETYPE::FromSeconds(textDuration).secs > g_pSysInterface->m_frameTime.secs - time.secs)
        (*args.output)[0] = 1;
    else
    {
        textDuration = 0;
        soundRef = 0;
        (*args.output)[0] = 0;
    }
}

float ZScriptDialogInterface_t::DoShowText(const char* key, bool display, REF speaker,
                                           float volume, float distance)
{
    static float fTime = 0.0f;
    osd = ReadSceneGeom<ZGEOM>("rOSD");
    camera = ReadSceneGeom<ZGEOM>("DialogCamera");

    DynamicStackData_t storage(10);
    FixedStack_t stack(storage, 0, 0);
    OpaqueCallParameters_t args(stack);
    if (subtitlesActive)
        RemoveText(args);
    writeSubtitle = REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", 808);
    if (soundA != 0.f)
        volume = soundA;
    if (soundB != 0.f)
        distance = soundB;
    REF source = 0;
    if (actorA && actorB)
    {
        ZLNKWHANDS* a = 0;
        if (actorA->IsDerivedFrom(ZLNKWHANDS::TypeID))
            a = static_cast<ZLNKWHANDS*>(actorA);
        ZLNKWHANDS* b = 0;
        if (actorB->IsDerivedFrom(ZLNKWHANDS::TypeID))
            b = static_cast<ZLNKWHANDS*>(actorB);
        if (cameraToggled)
        {
            if (a)
                a->DialogTalk(0);
            if (b)
                b->DialogListen(0);
            source = g_pSysInterface->m_engine->GeomPtrToRef(actorA);
        }
        else
        {
            if (a)
                a->DialogListen(0);
            if (b)
                b->DialogTalk(0);
            source = g_pSysInterface->m_engine->GeomPtrToRef(actorB);
        }
    }
    if (speaker)
        source = speaker;

    if (g_pSysInterface->m_engine->m_pLocaleResources && osd)
    {
        Resource result;
        Resource* resource = g_pSysInterface->m_engine->m_pLocaleResources->GetResource(key, &result);
        if (resource)
        {
            const char* text = resource->GetText();
            const char* info = resource->GetMetaInfo();
            if (info)
                atol(resource->GetMetaInfo());
            if (display)
            {
                subtitlesActive = true;
                osd->SendCommand(osd, writeSubtitle, (void*)text);
            }
            if (text)
                fTime = strlen(text) * .03f + 1.f;
            if (fTime < 2.f)
                fTime = 2.f;

            const char* name = resource->GetFilename();
            if (name && g_pSysInterface->m_sound)
            {
                MYSTR filename("*");
                filename += name;
                const char* file = filename;
                int wave = g_pSysInterface->m_sound->FindWave(file);
                if (wave)
                {
                    PlayDialogWave(soundRef, source, wave, volume, distance);
                    fTime = g_pSysInterface->m_sound->GetWaveDuration(wave);
                }
            }
            if (soundRef)
                textDuration = 0.f;
            else
            {
                textDuration = fTime;
                time = g_pSysInterface->m_frameTime;
            }
        }
    }
    return fTime;
}

void ZScriptDialogInterface_t::ShowSoundText(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    if (!g_pSysInterface->m_sound)
        return;
    ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
    if (!sound)
        return;
    int wave = sound->m_wave;
    const char* name = g_pSysInterface->m_sound->GetName(wave);
    if (!name)
        return;

    char key[256];
    GetSubtitleKey(name, key);
    if (subtitlesActive)
        RemoveText();
    soundRef = ref;
    unsigned short message = REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", 957);
    ZGEOM* display = ReadSceneGeom<ZGEOM>("rOSD");
    if (g_pSysInterface->m_engine->m_pLocaleResources && display)
    {
        Resource result;
        Resource* resource = g_pSysInterface->m_engine->m_pLocaleResources->GetResource(key, &result);
        if (resource)
        {
            subtitlesActive = true;
            const char* text = resource->GetText();
            resource->GetMetaInfo();
            display->SendCommand(display, message, const_cast<char*>(text));
        }
    }
}

void ZScriptDialogInterface_t::ResourceExists(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    if (g_pSysInterface->m_engine->m_pLocaleResources)
    {
        const char* id = (*args.input)[0].getConstStringValue();
        (*args.output)[0] = (int)g_pSysInterface->m_engine->m_pLocaleResources->HasResource(id);
    }
}

void ZScriptDialogInterface_t::RemoveText()
{
    if (subtitlesActive)
    {
        osd = ReadSceneGeom<ZGEOM>("rOSD");
        // Windows registers the write message again in the clear slot with a null payload.
        clearSubtitles = REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", 1025);
        if (osd)
            osd->SendCommand(osd, clearSubtitles, 0);
        subtitlesActive = false;
    }
    if (soundRef)
    {
        DeleteSoundObject(soundRef);
        soundRef = 0;
    }
}

void ZScriptDialogInterface_t::RemoveText(OpaqueCallParameters_t& args)
{
    RemoveText();
}

void ZScriptDialogInterface_t::GetResource(OpaqueCallParameters_t& args)
{
    OpaqueType_t* result = NewStringResult(args);
    const char* id = (*args.input)[0].getConstStringValue();
    result->setStringValue(g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("", id));
    ReturnStringResult(args, result);
}

void ZScriptDialogInterface_t::DisableMapAndDrag(OpaqueCallParameters_t& args)
{
    osd = ReadSceneGeom<ZGEOM>("rOSD");
    osd->SendCommand(
        (unsigned int)ReadSceneCom("LevelControl"),
        REH2_REGISTER_MESSAGE("ToggleMap", 1052), (void*)-1);
    ZGEOM* player = ReadSceneGeom<ZGEOM>("HitmanGround");
    if (player && player->IsDerivedFrom(ZPlayer::TypeID))
        static_cast<ZPlayer*>(player)->DragBody(0);
}
