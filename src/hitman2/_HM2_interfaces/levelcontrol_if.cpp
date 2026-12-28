#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\_HM2_interfaces\\levelcontrol_if.cpp"

#include "engine/ScriptInterfaces/script_factory.h"
#include "levelcontrol_if.h"
#include "engine/ScriptInterfaces/script_command.h"
#include "engine/geomsbase/zprimitive.h"
#include "engine/geomsbase/zenvironment.h"
#include "engine/geomsbase/zshape.h"
#include "engine/geomsbase/zlist.h"
#include "hitman2/characters/zhitman2.h"
#include "hitman2/characters/levelcontrol.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenecom_inline.h"
#include "engine/geomsextend/zactor.h"
#include "engine/system/sysinterface.h"
#include "engine/system/sysinput.h"
#include "engine/enginedata/resourcecollection.h"
#include "hitman2/action_names_inline.h"
#include "engine/enginedata/enginedatabase.h"
#include "hitman2/characters/hitmanground.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "hitman2/characters/inventorysearch.h"
#include "engine/zstdlib/zstring.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/ScriptInterfaces/script_stack.h"
#include "engine/ScriptInterfaces/script_string_result.h"
#include "engine/geomsextend/zlnkwhands.h"
#include "engine/geomsextend/zlnkobj.h"

DEFINE_CALL_TABLE(CLevelControl_if, 50)

CLevelControl_if::CLevelControl_if()
{
    incMapCount();
}

CLevelControl_if::~CLevelControl_if() {}

CLevelControl_if::CLevelControl_if(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
    : OpaqueType_t(serial, buffer)
{
    incMapCount();
    fromSerial(serial, buffer);
}

DEFINE_SCRIPT_SERIALIZATION(CLevelControl_if)

void CLevelControl_if::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    buffer.addUniqueName(getTypeName());
}

DEFINE_GLOBAL_FACTORY(CLevelControl_if, pGlobalLevelCtrlIf)

OpaqueType_t* __fastcall CLevelControl_if::produce(int)
{
    if (!pGlobalLevelCtrlIf)
    {
        pGlobalLevelCtrlIf = new CLevelControl_if;
        pGlobalLevelCtrlIf->buildCMM();
    }
    return pGlobalLevelCtrlIf->referenceCopy();
}

void CLevelControl_if::consume(OpaqueType_t* object)
{
    delete object;
}

void CLevelControl_if::clean() { pGlobalLevelCtrlIf = 0; }

DEFINE_INSTANCE_COUNT(CLevelControl_if)

DEFINE_INSTANCE_METHODS(CLevelControl_if)

void CLevelControl_if::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(CharacterKilled, "CharacterKilled", "", "SceneRef ref, Int Type");
    REGISTER_SCRIPT_CALL(CharacterHarmed, "CharacterHarmed", "", "SceneRef ref, Int Type");
    REGISTER_SCRIPT_CALL(IncHeadshots, "IncHeadshots", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IncAlerts, "IncAlerts", "", "");
    REGISTER_SCRIPT_CALL(IncCloseEncounters, "IncCloseEncounters", "", "");
    REGISTER_SCRIPT_CALL(MissionFailed, "MissionFailed", "", "");
    REGISTER_SCRIPT_CALL(MissionCompleted, "MissionCompleted", "", "");
    REGISTER_SCRIPT_CALL(GetSuitName, "GetSuitName", "String s", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsDeadBody, "IsDeadBody", "Int bIsDead", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsCharacterArmed, "IsCharacterArmed", "Int result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsChangingClothes, "IsChangingClothes", "Float a", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsDraggingBody, "IsDraggingBody", "Float a", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsRunning, "IsRunning", "Float a", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsWalking, "IsWalking", "Float a", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsSneaking, "IsSneaking", "Float a", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsCharacter, "IsCharacter", "Int bIsCharacter", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsKilling, "IsKilling", "Int bIsKilling", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsPunching, "IsPunching", "Int bIsPunching", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsIllegal, "actsIllegal", "Int result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsClimbingThroughWindow, "IsClimbingThroughWindow",
        "Int bIsClimbingThroughWindow", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsPickingLock, "IsPickingLock", "Int bIsPickingLock", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsScopeMode, "IsScopeMode", "Int result", "");
    REGISTER_SCRIPT_CALL(IsMapMode, "IsMapMode", "Int result", "");
    REGISTER_SCRIPT_CALL(WeaponCharacterOperations, "WeaponCharacterOperations", "Int iOperation", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetDoorState, "GetDoorState", "Int iState", "SceneRef ref");
    REGISTER_SCRIPT_CALL(SetActorAnger, "SetActorAnger", "", "SceneRef ref, Int iAnger");
    REGISTER_SCRIPT_CALL(SendCommand, "SendCommand", "", "String szMessage");
    REGISTER_SCRIPT_CALL(SendCommand_r, "SendCommand_i", "", "String message, Int value");
    REGISTER_SCRIPT_CALL(SendCommand_r, "SendCommand_r", "", "String szMessage, SceneRef ref");
    REGISTER_SCRIPT_CALL(FindActor, "FindActor", "SceneRef result", "String a");
    REGISTER_SCRIPT_CALL(TerminateScene, "TerminateScene", "", "");
    REGISTER_SCRIPT_CALL(SetAmbientLightMultiplier, "SetAmbientLightMultiplier",
        "", "SceneRef ref, Float multiplier");
    REGISTER_SCRIPT_CALL(SetAmbientLightMultiplierList, "SetAmbientLightMultiplierList",
        "", "SceneRef list, Float multiplier");
    REGISTER_SCRIPT_CALL(RemoveItemFromInventory, "RemoveItemFromInventory", "", "SceneRef owner, SceneRef item");
    REGISTER_SCRIPT_CALL(AddItemToHitman, "AddItemToHitman", "", "String item");
    REGISTER_SCRIPT_CALL(HasWeaponInInventory, "HasWeaponInInventory", "Int result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(SetAimActorRequestMode, "SetAimActorRequestMode", "", "Int mode");  // Inferred script name.
    REGISTER_SCRIPT_CALL(DrawSpline, "DrawSpline", "", "SceneRef spline");  // Inferred script name.
    REGISTER_SCRIPT_CALL(GetCameraAngles, "GetCameraAngles",
        "Float result1, Float result2", "Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(IsHitmanDead, "IsHitmanDead", "Int result", "");
    REGISTER_SCRIPT_CALL(AddSaveGame, "AddSaveGame", "", "");
    REGISTER_SCRIPT_CALL(MapActionStrings, "MapActionStrings", "String result", "String text");
    REGISTER_SCRIPT_CALL(GCStartEffect, "GCStartEffect", "", "String effect");  // Inferred script name.
    REGISTER_SCRIPT_CALL(OnHitmanDamageNotifyRef, "OnHitmanDamageNotifyRef", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(ForceHitmanLookaround, "ForceHitmanLookaround", "", "Int force");
}

DEFINE_SCRIPT_DISPATCH(CLevelControl_if)

CLevelControl* CLevelControl_if::GetLevelControl()
{
    unsigned int ref = ReadSceneCom("LevelControlCode");
    return ref ? static_cast<CLevelControl*>(ResolveReference(ref)) : 0;
}

void CLevelControl_if::CharacterKilled(OpaqueCallParameters_t& args)
{
    CLevelControl* level = GetLevelControl();
    if (level)
        level->CharacterKilled((int)(*args.input)[0], (CLevelControl::ECharacterType)(*args.input)[1].value);
}

void CLevelControl_if::CharacterHarmed(OpaqueCallParameters_t& args)
{
    CLevelControl* level = GetLevelControl();
    if (level)
        level->CharacterHarmed((int)(*args.input)[0], (CLevelControl::ECharacterType)(*args.input)[1].value);
}

void CLevelControl_if::IncHeadshots(OpaqueCallParameters_t& args)
{
    CLevelControl* level = GetLevelControl();
    if (level)
        level->IncHeadshots();
}

void CLevelControl_if::IncAlerts(OpaqueCallParameters_t& args)
{
    CLevelControl* level = GetLevelControl();
    if (level)
        level->IncAlerts();
}

void CLevelControl_if::IncCloseEncounters(OpaqueCallParameters_t& args)
{
    CLevelControl* level = GetLevelControl();
    if (level)
        level->IncCloseEncounters();
}

void CLevelControl_if::MissionFailed(OpaqueCallParameters_t& args)
{
    CLevelControl* level = GetLevelControl();
    if (level)
        level->MissionFailed();
}

void CLevelControl_if::MissionCompleted(OpaqueCallParameters_t& args)
{
    CLevelControl* level = GetLevelControl();
    if (level)
        level->MissionCompleted();
}

static inline ZHITMAN2* LevelPlayer(int ref)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (geom && geom->IsDerivedFrom(ZHITMAN2::TypeID))
        return static_cast<ZHITMAN2*>(geom);
    return 0;
}

void CLevelControl_if::GetSuitName(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr((int)(*args.input)[0]);
    OpaqueType_t* result = NewStringResult(args);
    if (geom && geom->IsDerivedFrom(ZLNKOBJ::TypeID))
    {
        const char* name = static_cast<ZLNKOBJ*>(geom)->GetMeshName();
        result->setStringValue(name);
    }
    ReturnStringResult(args, result);
}

void CLevelControl_if::IsDeadBody(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (geom && geom->IsDerivedFrom(ZActor::TypeID))
        (*args.output)[0] = (int)(static_cast<ZActor*>(geom)->GetActorState() == ZActor::Inactive);
    else
        (*args.output)[0] = 0;
}

void CLevelControl_if::IsCharacterArmed(OpaqueCallParameters_t& args)
{
    int armed = 0;
    int ref = (*args.input)[0];
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (geom && geom->IsDerivedFrom(ZLNKWHANDS::TypeID))
    {
        ZLNKWHANDS* character = static_cast<ZLNKWHANDS*>(geom);
        ZItem* hands[2];
        hands[0] = character->GetLHandItem();
        hands[1] = character->GetRHandItem();
        for (unsigned int i = 0; i < 2; ++i)
        {
            ZItem* item = hands[i];
            if (item && !(item->m_control & 0x800) && item->IsDerivedFrom(ZItemWeapon::TypeID))
            {
                if (!striwcmp(objectName(item->GetItemTemplate()), "CloseCombat*"))
                {
                    if (armed < 1)
                        armed = 1;
                }
                else if (!striwcmp(objectName(item->GetItemTemplate()), "Gun*"))
                {
                    if (armed < 2)
                        armed = 2;
                }
                else if (!striwcmp(objectName(item->GetItemTemplate()), "Sub*") ||
                         InventorySearch::IsSmg(item) ||
                         !striwcmp(objectName(item->GetItemTemplate()), "Rifle*"))
                {
                    if (armed < 3)
                        armed = 3;
                }
                else
                    armed = 4;
            }
        }
    }
    (*args.output)[0] = armed;
}

void CLevelControl_if::IsChangingClothes(OpaqueCallParameters_t& args)
{
    ZHITMAN2* player = LevelPlayer((*args.input)[0]);
    if (player)
        (*args.output)[0] = (float)player->IsChangingClothes();
    else
        (*args.output)[0] = 0.0f;
}

void CLevelControl_if::IsDraggingBody(OpaqueCallParameters_t& args)
{
    ZHITMAN2* player = LevelPlayer((*args.input)[0]);
    if (player)
    {
        if (player->IsDraggingBody())
            (*args.output)[0] = 1.0f;
        else
            (*args.output)[0] = 0.0f;
    }
    else
        (*args.output)[0] = 0.0f;
}

void CLevelControl_if::IsRunning(OpaqueCallParameters_t& args)
{
    ZHITMAN2* player = LevelPlayer((*args.input)[0]);
    if (player)
    {
        if (player->IsRunning())
            (*args.output)[0] = 1.0f;
        else
            (*args.output)[0] = 0.0f;
    }
    else
        (*args.output)[0] = 0.0f;
}

void CLevelControl_if::IsWalking(OpaqueCallParameters_t& args)
{
    ZHITMAN2* player = LevelPlayer((*args.input)[0]);
    if (player)
    {
        if (player->IsWalking())
            (*args.output)[0] = 1.0f;
        else
            (*args.output)[0] = 0.0f;
    }
    else
        (*args.output)[0] = 0.0f;
}

void CLevelControl_if::IsSneaking(OpaqueCallParameters_t& args)
{
    ZHITMAN2* player = LevelPlayer((*args.input)[0]);
    if (player)
    {
        if (player->IsSneaking())
            (*args.output)[0] = 1.0f;
        else
            (*args.output)[0] = 0.0f;
    }
    else
        (*args.output)[0] = 0.0f;
}

void CLevelControl_if::WeaponCharacterOperations(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    (*args.output)[0] = -1;
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (geom && geom->IsDerivedFrom(ZLNKWHANDS::TypeID))
    {
        ZLNKWHANDS* character = static_cast<ZLNKWHANDS*>(geom);
        ZItem* item = character->GetLHandItem();
        if (item && item->IsDerivedFrom(ZItemWeapon::TypeID))
        {
            ZItemTemplateWeapon* weapon = static_cast<ZItemWeapon*>(item)->GetWeaponTemplate();
            (*args.output)[0] = (int)weapon->GetWeaponOperations();
        }
        item = character->GetRHandItem();
        if (item && item->IsDerivedFrom(ZItemWeapon::TypeID))
        {
            ZItemTemplateWeapon* weapon = static_cast<ZItemWeapon*>(item)->GetWeaponTemplate();
            (*args.output)[0] = (int)weapon->GetWeaponOperations();
        }
    }
}

void CLevelControl_if::IsCharacter(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (geom)
        (*args.output)[0] = (int)geom->IsDerivedFrom(ZLNKOBJ::TypeID);
    else
        (*args.output)[0] = 0;
}

void CLevelControl_if::IsKilling(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZHITMAN2* player = LevelPlayer((*args.input)[0]);
    if (player && player->IsKilling())
        (*args.output)[0] = 1;
}

void CLevelControl_if::IsPunching(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZHITMAN2* player = LevelPlayer((*args.input)[0]);
    if (player && player->IsPunching())
        (*args.output)[0] = 1;
}

void CLevelControl_if::IsIllegal(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZHITMAN2* player = LevelPlayer((*args.input)[0]);
    if (player && player->IsIllegal())
        (*args.output)[0] = 1;
}

void CLevelControl_if::IsClimbingThroughWindow(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZHITMAN2* player = LevelPlayer((*args.input)[0]);
    if (player && player->IsClimbingThroughWindow())
        (*args.output)[0] = 1;
}

void CLevelControl_if::IsPickingLock(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZHITMAN2* player = LevelPlayer((*args.input)[0]);
    if (player && player->IsPickingLock())
        (*args.output)[0] = 1;
}

void CLevelControl_if::IsScopeMode(OpaqueCallParameters_t& args)
{
    ZHITMAN2* player = GetHitmanGround();
    bool scope = player->IsScopeMode();
    (*args.output)[0] = (int)scope;
}

void CLevelControl_if::IsMapMode(OpaqueCallParameters_t& args)
{
    CLevelControl* level = GetLevelControl();
    if (level)
        (*args.output)[0] = (int)level->m_mapMode;
    else
        (*args.output)[0] = 0;
}

void CLevelControl_if::GetDoorState(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    ZGEOM* door = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    int state;
    door->SendCommand(REH2_REGISTER_MESSAGE("DoorStatus", 500), &state, 0);
    (*args.output)[0] = state;
}

void CLevelControl_if::SetActorAnger(OpaqueCallParameters_t& args)
{
    CLevelControl* level = GetLevelControl();
    if (level)
        level->SetActorAnger((int)(*args.input)[0], (*args.input)[1]);
}

void CLevelControl_if::SendCommand_r(OpaqueCallParameters_t& args)
{
    ScriptCommand<1> event;
    event.name = (*args.input)[0].object->getConstStringValue();
    event.values[0] = (*args.input)[1];
    GetLevelControl()->SendCommandToLevelControl(&event);
}

void CLevelControl_if::SendCommand(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].object->getConstStringValue();
    unsigned short message = REH2_REGISTER_MESSAGE(name, 542);
    GetLevelControl()->m_geom->SendCommand(GetLevelControl()->m_geom, message, 0);
}

void CLevelControl_if::FindActor(OpaqueCallParameters_t& args)
{
    OpaqueType_t* name = (*args.input)[0].object;
    CLevelControl* level = GetLevelControl();
    (*args.output)[0] = (int)level->FindActor(name->getConstStringValue());
}

void CLevelControl_if::TerminateScene(OpaqueCallParameters_t& args)
{
    GetLevelControl()->TerminateScene();
}

void CLevelControl_if::SetAmbientLightMultiplier(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    static_cast<ZLIGHT*>(geom)->SetMultiplier((*args.input)[1]);
}

void CLevelControl_if::SetAmbientLightMultiplierList(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (geom && geom->IsDerivedFrom(ZLIST::TypeID))
    {
        ZLIST* list = static_cast<ZLIST*>(geom);
        if (list->m_refs)
        {
            RefRun run;
            list->m_refs->RunInitNxtRef(&run);
            for (unsigned int item = list->m_refs->RunNxtRef(&run); run.link;
                 item = list->m_refs->RunNxtRef(&run))
            {
                ZGEOM* light = g_pSysInterface->m_engine->GeomRefToPtr(item);
                if (light->IsDerivedFrom(ZENVIRONMENT::TypeID))
                    static_cast<ZLIGHT*>(light)->SetMultiplier((*args.input)[1]);
            }
        }
    }
}

void CLevelControl_if::RemoveItemFromInventory(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    int itemRef = (*args.input)[1];
    ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(itemRef);
    // Both builds attempt this virtual type check only when item is null.
    if (!owner || (!item && item->IsDerivedFrom(ZItem::TypeID)))
        return;
    ZEventBase* inventory = owner->FindEvent("Inventory");
    if (inventory)
    {
        inventory->Command(REH2_REGISTER_MESSAGE("MSG_REMOVEITEMFROMINVENTORY", 608),
            (void*)(int)(*args.input)[1]);
        delete item;
    }
}

void CLevelControl_if::AddItemToHitman(OpaqueCallParameters_t& args)
{
    GetLevelControl()->AddItem((*args.input)[0].object->getConstStringValue());
}

void CLevelControl_if::SetAimActorRequestMode(OpaqueCallParameters_t& args)
{
    ZHITMAN2* player = GetHitmanGround();
    if (player)
        player->m_aimActorRequestMode = (*args.input)[0];
}

void CLevelControl_if::HasWeaponInInventory(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZHITMAN2* player = LevelPlayer((*args.input)[0]);
    if (player)
    {
        REFTAB32 items;
        player->SendCommand(player, REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 644), &items);
        RefRun run;
        items.RunInitNxtRef(&run);
        for (unsigned int ref = items.RunNxtRef(&run); run.link; ref = items.RunNxtRef(&run))
        {
            ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (item && item->IsDerivedFrom(ZItemWeapon::TypeID))
            {
                const char* name = objectName(item);
                if (!stristr(name, "fiberwire") && !stristr(name, "CloseCombatChloroform") &&
                    !stristr(name, "GunRuger22Silenced"))
                {
                    (*args.output)[0] = 1;
                    return;
                }
            }
        }
    }
}

void CLevelControl_if::DrawSpline(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    if (!ref)
        return;
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (geom && geom->IsDerivedFrom(ZSHAPE::TypeID))
    {
        g_pSysInterface->FRand(REH2_SOURCE_FILE, 682);
        static_cast<ZSHAPE*>(geom)->DebugDraw(0.001f);
    }
}

void CLevelControl_if::GetCameraAngles(OpaqueCallParameters_t& args)
{
    float point[3];
    point[0] = ReadFloat((*args.input)[0]);
    point[1] = ReadFloat((*args.input)[1]);
    point[2] = ReadFloat((*args.input)[2]);
    // Retained by name in SLUS. Both builds clear these unused results.
    static float fAngles[2];
    fAngles[0] = fAngles[1] = 0.0f;

    REF ref = ReadSceneCom("MainCamera");
    ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    float matrix[9], position[3], target[3], direction[3];
    camera->GetRootTM(matrix, position);
    vcpy(target, point);
    vsub(direction, position, target);
    vnorm(direction);
    vneg(direction);
    camera->GetLocalVect(direction);

    (*args.output)[0] = (float)atan2(direction[0], direction[2]) * (180.0f / 3.14159265f);
    (*args.output)[1] = (float)atan2(direction[1], direction[2]) * (180.0f / 3.14159265f);
}

void CLevelControl_if::IsHitmanDead(OpaqueCallParameters_t& args)
{
    ZHITMAN2* player = GetHitmanGround();
    (*args.output)[0] = (int)player->IsDead();
}

void CLevelControl_if::AddSaveGame(OpaqueCallParameters_t& args)
{
    GetLevelControl()->AddSaveGame();
}

static int __fastcall ExtractKeyFromName(const char* name, int length)
{
    return FindInputNode(name, length);
}

static int __fastcall ExtractKeysFromNames(const char* text, int* nodes)
{
    return ParseInputNames(text, nodes, ExtractKeyFromName);
}

void CLevelControl_if::MapActionStrings(OpaqueCallParameters_t& args)
{
    OpaqueType_t* result = NewStringResult(args);
    const char* name = (*args.input)[0].object->getConstStringValue();
    // The Windows parser assumes that both the resource and expanded text fit.
    char buffer[1024];
    strcpy(buffer, name);
    strcat(buffer, "_pc");
    const char* resource;
    if (g_pSysInterface->m_engine->m_pLocaleResources->HasResource(buffer))
        resource = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("", buffer);
    else
        resource = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("", name);
    char* out = buffer;
    buffer[0] = 0;
    const char* text = resource;
    const char* start;
    while ((start = strchr(text, '$')) != 0)
    {
        memcpy(out, text, start - text);
        out += start - text;
        ++start;
        text = start + strcspn(start, " \n\r\t,.;:-()");
        char action[32];
        // No token length check is present in the original loop.
        memcpy(action, start, text - start);
        action[text - start] = 0;
        bool found = false;
        SActionOverride defaults;
        SActionOverride* mapping = g_pSysInterface->GetConfiguration()->GetKeyMapping(action, 0);
        if (!mapping)
        {
            mapping = &defaults;
            DefaultActionMaps groups;
            for (unsigned int i = 0; i < DefaultActionMaps::Count; ++i)
            {
                for (int j = 0; groups.maps[i][j]; ++j)
                {
                    SInputActionDefinition* definitions = groups.maps[i][j]->GetActionDefinitions();
                    for (int k = 0; definitions[k].pActionName; ++k)
                    {
                        SInputActionDefinition* def = &definitions[k];
                        if (!stricmp(def->pActionName, action))
                        {
                            mapping->iActionActivation = def->iActionActivation;
                            BindAction(mapping, def, ExtractKeysFromNames);
                            found = true;
                        }
                    }
                    if (found)
                        break;
                }
                if (found)
                    break;
            }
        }
        else
            found = true;
        // The build destroys the temporary MYSTR before reading the pointer.
        const char* button;
        if (found)
            button = g_pSysInterface->m_actions->GetButtonName(mapping->dwButtonIncl[0]);
        else
            button = "[invalid]";
        int size = strlen(button);
        memcpy(out, button, size + 1);
        out += size;
    }
    strcat(out, text);
    result->setStringValue(buffer);
    ReturnStringResult(args, result);
}

void CLevelControl_if::GCStartEffect(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].object->getConstStringValue();
    int effect = g_pSysInput->GetGCEffectID(0, name);
    g_pSysInput->StartGCEffect(0, effect);
}

void CLevelControl_if::OnHitmanDamageNotifyRef(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    ZHITMAN2* player = GetHitmanGround();
    player->m_damageNotify = ref;
}

void CLevelControl_if::ForceHitmanLookaround(OpaqueCallParameters_t& args)
{
    int force = (*args.input)[0];
    ZHITMAN2* player = GetHitmanGround();
    if (force)
        player->ForceLookAroundMode();
    else
        player->ReleaseLookAroundMode();
}
