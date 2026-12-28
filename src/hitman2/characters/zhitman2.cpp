#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\zhitman2.cpp"

#include "zhitman2_inline.h"
#include "engine/zstdlib/zbonecontrol.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/RagdollContainer.h"
#include "engine/geomsbase/zlist.h"
#include "engine/geomsbase/zprimitive.h"
#include "levelcontrol.h"
#include "engine/enginedata/resourcecollection.h"
#include "hitman2/background/doorpickrequest.h"
#include "hitman2/background/peekkeyholerequest.h"
#include "engine/eventsbase/action.h"
#include "hitman2/camera/hm2cameraclass.h"
#include "hitman2/camera/hm2basecamera.h"
#include "engine/zstdlib/dblk.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/geomsextend/itemgroups_inline.h"
#include "zhitman2controls.h"
#include "fuzzystate.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "hitman2/characters/tracklnk_hm2.h"
#include "hitman2/background/changeclothesrequest.h"
#include "engine/audio/audio.h"
#include "engine/system/sysinput.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/timetype_math.inl"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/geomsbase/geomcenter.h"
#include "engine/eventsbase/action_inline.h"
#include "engine/geomsbase/zcamera.h"
#include "hitman2/gui/weaponammo.h"
#include "zhitman2actions_inline.h"
#include "engine/geomsbase/zsndobj.h"
#include "hitman2/gui/guimain_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zstdobj.h"
#include "hitman2/gui/ZOnScreenDisplay.h"
#include "hitman2/characters/inventorysearch.h"
#include "zhitman2autoaim.h"
#include "zhitman2movements.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/system/actionmapdefinition.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenecom_inline.h"
#include "hitman2/characters/difficulty.h"
#include "engine/drawing/renderbase.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/geomsextend/zlnkwhands.h"

__declspec(dllexport) ZGEOMCLASSINFO ZHITMAN2_ClassInfo("ZHITMAN2", sizeof(ZHITMAN2), "ZPlayer", ZHITMAN2::TypeID, 0, 0,
    ZGEOMAllocator<ZHITMAN2>::AllocOne);

SInputActionDefinition ZActionMapActionsHitmanControl[] = {
    {"ToggleDebugDisplay", ActionActivation::Tap, "K_F9+K_LSHIFT", "K_LCONTROL", 0, 0, ActionOption::DebugKey},
    {"CheatMove", ActionActivation::Tap, "K_F9+K_LCONTROL", "K_LSHIFT", 0, 0, ActionOption::DebugKey},
    {"PerformAction", ActionActivation::Tap, "K_RETURN", "0", 0, 0, ActionOption::DebugKey},
    {"DropBody", ActionActivation::Tap, "M_RBUTTON", "0", 0, 0, 0},
    {"ReloadWeapon", ActionActivation::Tap, "K_R", "0", 0, 0, 0},
    {"FireWeapon", ActionActivation::Hold, "M_LBUTTON", "0", 0, 0, 0},
    {"MoveUp", ActionActivation::Hold, "K_W", "0", 0, 0, 0},
    {"MoveDown", ActionActivation::Hold, "K_S", "0", 0, 0, 0},
    {"MoveRight", ActionActivation::Hold, "K_D", "0", 0, 0, 0},
    {"MoveLeft", ActionActivation::Hold, "K_A", "0", 0, 0, 0},
    {"Run", ActionActivation::Hold, "K_LSHIFT", "0", 0, 0, 0},
    {"RunToggle", ActionActivation::Tap, "K_CAPITAL", "0", 0, 0, 0},
    {"LeanOutLeft", ActionActivation::Hold, "K_Z", "0", "0", "LeanOutLeftShoot", 0},
    {"LeanOutRight", ActionActivation::Hold, "K_C", "0", "0", "LeanOutRightShoot", 0},
    {"LeanOutLeftShoot", ActionActivation::ClickHold, "K_Z", "0", 0, 0, 0},
    {"LeanOutRightShoot", ActionActivation::ClickHold, "K_C", "0", 0, 0, 0},
    {"Sneak", ActionActivation::Tap, "K_SPACE", "0", 0, 0, 0},
    {"Crouch", ActionActivation::Hold, "K_LCONTROL", "0", 0, 0, 0},
    {"ToggleCamera", ActionActivation::Tap, "K_F1", "0", 0, 0, 0},
    {"ToggleBinoculars", ActionActivation::Tap, "K_5", "0", 0, 0, 0},
    {"CameraLeft", ActionActivation::None, 0, 0, 0, 0, 0},
    {"CameraRight", ActionActivation::None, 0, 0, 0, 0, 0},
    {"CameraUp", ActionActivation::None, 0, 0, 0, 0, 0},
    {"CameraDown", ActionActivation::None, 0, 0, 0, 0, 0},
    {"DoAction", ActionActivation::Tap, "K_E", "0", 0, 0, 0},
    {"Reload", ActionActivation::Tap, "K_R", "0", 0, 0, 0},
    {"ToggleMouseControl", ActionActivation::Tap, "K_NUMDIVIDE", "0", 0, 0, 0},
    {"AutoAimToggle", ActionActivation::Tap, "K_F2", "0", 0, 0, 0},
    {"GodMode", ActionActivation::None, 0, 0, "K_I>K_O>K_I>K_R>K_U>K_L>K_E>K_Z", 0, ActionOption::Sequence},
    {"AllWeapons", ActionActivation::None, 0, 0, "K_I>K_O>K_I>K_G>K_I>K_V>K_E>K_S", 0, ActionOption::Sequence},
    {"MegaForce", ActionActivation::None, 0, 0, "K_I>K_O>K_I>K_P>K_O>K_W>K_E>K_R", 0, ActionOption::Sequence},
    {"Nailgun", ActionActivation::None, 0, 0, "K_I>K_O>K_I>K_N>K_G>K_U>K_N", 0, ActionOption::Sequence},
    {"Gravity", ActionActivation::None, 0, 0, "K_I>K_O>K_I>K_G>K_R>K_V", 0, ActionOption::Sequence},
    {"LethalCharge", ActionActivation::None, 0, 0, "K_I>K_O>K_I>K_L>K_E>K_P>K_O>K_W", 0, ActionOption::Sequence},
    {"HitmanAli", ActionActivation::None, 0, 0, "K_I>K_O>K_I>K_H>K_I>K_T>K_A>K_L>K_I", 0, ActionOption::Sequence},
    {"HitmanFullLife", ActionActivation::None, 0, 0, "K_I>K_O>K_I>K_H>K_I>K_T>K_L>K_E>K_I>K_F", 0, ActionOption::Sequence},
    {"Bomb", ActionActivation::None, 0, 0, "K_I>K_O>K_I>K_E>K_R", 0, ActionOption::Sequence},
    {"Slomo", ActionActivation::None, 0, 0, "K_I>K_O>K_I>K_S>K_L>K_O", 0, ActionOption::Sequence},
    {"EquipWeapons", ActionActivation::None, 0, 0, "K_I>K_O>K_I>K_E>K_Q>K_P>K_W>K_E>K_A>K_P", 0, ActionOption::Sequence},
    {0}
};

REH2_ACTION_MAP(HitmanControl, false)

SInputActionDefinition ZActionMapActionsHitmanControl3rdPerson[] = {
    {"LockDirection", ActionActivation::Hold, "K_NUMPAD0", "0", 0, 0, 0},
    {"UnlockDirection", ActionActivation::Release, "K_NUMPAD0", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(HitmanControl3rdPerson, false)

SInputActionDefinition ZActionMapActionsHitmanControlGameController[] = {
    {"TurnRight", ActionActivation::None, 0, 0, 0, 0, 0},
    {"TurnLeft", ActionActivation::None, 0, 0, 0, 0, 0},
    {"AimSpeed", ActionActivation::None, 0, 0, 0, 0, 0},
    {"AimSpeedToggle", ActionActivation::None, 0, 0, 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(HitmanControlGameController, false)

SInputActionDefinition ZActionMapActionsHitmanGamepadConfig0[] = {
    {"GCRun", ActionActivation::HoldDown, "GC_LEFT2", "0", 0, 0, 0},
    {"GCSneak", ActionActivation::FastTap, "GC_LEFT1", "0", 0, 0, 0},
    {"GCCrouch", ActionActivation::HoldDown, "GC_LEFT1", "0", "0", "Sneak", 0},
    {0}
};

REH2_ACTION_MAP(HitmanGamepadConfig0, false)

SInputActionDefinition ZActionMapActionsHitmanGamepadConfig1[] = {
    {"GCSneak", ActionActivation::Hold, "GC_LEFT1", "0", 0, 0, 0},
    {"GCCrouch", ActionActivation::Hold, "GC_LEFT2", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(HitmanGamepadConfig1, false)

ZActionMapDefinition** GetHitman2ActionMaps()
{
    static ZActionMapDefinition* aMaps[] = {
        &ZActionMapHitmanControlInstance, &ZActionMapHitmanControl3rdPersonInstance, &ZActionMapHitmanControlGameControllerInstance, 0
    };
    return aMaps;
}

unsigned int ControlSchemeDebug[] = { ZHITMAN2::ThirdPerson, ZHITMAN2::FirstPerson, 0 };
unsigned int ControlSchemeSimple[] = { ZHITMAN2::FirstPerson, 0 };
unsigned int ControlSchemeAdvanced[] = { ZHITMAN2::ThirdPerson, ZHITMAN2::FirstPerson, 0 };

ZHITMAN2::ZHITMAN2(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZPlayer(info, name, base)
{
    m_scriptEvent = REH2_REGISTER_MESSAGE("ScriptEvent", 279);
    m_placeItem2 = REH2_REGISTER_MESSAGE("PlaceItem2", 280);
    m_changeClothes = REH2_REGISTER_MESSAGE("MSG_CHANGECLOTHES", 281);
    m_enableCamera = REH2_REGISTER_MESSAGE("EnableCamera", 282);
    m_disableCamera = REH2_REGISTER_MESSAGE("DisableCamera", 283);
    m_setArmorPoints = REH2_REGISTER_MESSAGE("MSG_SETARMORPOINTS", 284);
    m_projectileHit = REH2_REGISTER_MESSAGE("ProjectileHit", 285);
    m_animalBite = REH2_REGISTER_MESSAGE("AnimalBite", 286);
    m_doorLocked = REH2_REGISTER_MESSAGE("DoorLocked", 287);
    m_storeHitmanValues = REH2_REGISTER_MESSAGE("StoreHitmanGlobalValues", 288);
    m_standardShoeRight = REH2_REGISTER_MESSAGE("MSG_STANDARDSHOERIGHT", 289);
    m_standardShoeLeft = REH2_REGISTER_MESSAGE("MSG_STANDARDSHOELEFT", 290);
    m_operateObject = REH2_REGISTER_MESSAGE("MSG_OPERATEOBJECT", 291);
    m_reloadWeapon = REH2_REGISTER_MESSAGE("MSG_RELOADWEAPON", 292);
    m_fireWeaponAtPos = REH2_REGISTER_MESSAGE("MSG_FIREWEAPONATPOS", 293);
    m_controlMode = REH2_REGISTER_MESSAGE("HitmanControlMode", 294);
    m_previousControlMode = REH2_REGISTER_MESSAGE("HitmanControlModePrevious", 295);
    m_enablePidController = REH2_REGISTER_MESSAGE("EnablePIDController", 296);
    m_setOrientation = REH2_REGISTER_MESSAGE("SetHitmanOrientation", 297);
    m_cameraDirection = REH2_REGISTER_MESSAGE("CameraHitman2Direction", 298);
    m_autoAimTargetRef = REH2_REGISTER_MESSAGE("AutoAimTargetRef", 299);
    m_getInventory = REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST2", 300);
    m_pickLockDoorUnlocked = REH2_REGISTER_MESSAGE("MSG_PICKLOCKDOORUNLOCKED", 301);
    m_damage = REH2_REGISTER_MESSAGE("MSG_DAMAGE", 302);
    m_useBinoculars = REH2_REGISTER_MESSAGE("UseBinoculars", 303);
    m_coolioIn = REH2_REGISTER_MESSAGE("coolioIN", 304);
    m_activateExplosive = REH2_REGISTER_MESSAGE("MSG_ACTIVATEEXPLOSIVE", 305);
    m_canOperateObject = REH2_REGISTER_MESSAGE("CanOperateObject", 306);
    m_climbWindow = REH2_REGISTER_MESSAGE("MSG_CLIMBWINDOW", 307);
    m_climbWall = REH2_REGISTER_MESSAGE("MSG_CLIMBWALL", 308);
    m_binoculars = REH2_REGISTER_MESSAGE("MSG_BINOCULARS", 309);
    m_placeBomb = REH2_REGISTER_MESSAGE("Place_Bomb", 310);
    m_cutSequenceLastFrame = REH2_REGISTER_MESSAGE("CutSequence_LastFrame", 311);
    m_contextPointer = REH2_REGISTER_MESSAGE("MSG_CONTEXTPOINTER", 312);
    m_setBreathTime = REH2_REGISTER_MESSAGE("SetBreathTime", 313);
    m_aimMsg = REH2_REGISTER_MESSAGE("HitmanAiming", 314);
    m_doorStatus = REH2_REGISTER_MESSAGE("DoorStatus", 315);
    m_forceDeath = REH2_REGISTER_MESSAGE("ForceHitmanDeath", 316);
    m_operateOnTarget = REH2_REGISTER_MESSAGE("OperateOnTarget", 317);
    m_suspend = REH2_REGISTER_MESSAGE("MSG_SUSPEND", 318);
    m_requestKeyholePos = REH2_REGISTER_MESSAGE("MSG_REQUESTKEYHOLEPOS", 319);
    m_disableHitman = REH2_REGISTER_MESSAGE("DisableHitman", 320);
    m_firstPersonForce = REH2_REGISTER_MESSAGE("FirstPersonModeForce", 321);
    m_firstPersonRelease = REH2_REGISTER_MESSAGE("FirstPersonModeRelease", 322);
    m_setDialogMaster = REH2_REGISTER_MESSAGE("SetDialogMaster", 323);
    m_reloadDone = REH2_REGISTER_MESSAGE("ReloadDone", 324);
    m_checkWaterEnter = REH2_REGISTER_MESSAGE("CheckInsideWaterEnter", 325);
    m_checkWaterExit = REH2_REGISTER_MESSAGE("CheckInsideWaterExit", 326);
    m_deactivateDoor = REH2_REGISTER_MESSAGE("DeactivateOpenCloseDoor", 327);
    m_activateDoor = REH2_REGISTER_MESSAGE("ActivateOpenCloseDoor", 328);
    m_pushButtonMessage = REH2_REGISTER_MESSAGE("PushButton", 329);
    m_pickLockStop = REH2_REGISTER_MESSAGE("MSG_PICKLOCKSTOP", 330);
    m_lockInTruck = REH2_REGISTER_MESSAGE("MSG_LOCKHITMANINTRUCK", 331);
    m_releaseDrag = REH2_REGISTER_MESSAGE("MSG_HITMANRELEASEDRAG", 332);
    m_allowDrag = REH2_REGISTER_MESSAGE("MSG_HITMANALLOWDRAG", 333);
    m_autoAimDisableOn = REH2_REGISTER_MESSAGE("ForceAutoaimDisableOn", 334);
    m_autoAimDisableOff = REH2_REGISTER_MESSAGE("ForceAutoaimDisableOff", 335);
    m_damageMsg = REH2_REGISTER_MESSAGE("hitmandamagenotify", 336);
    m_disableDrop = REH2_REGISTER_MESSAGE("hitmandisabledrop", 337);
    m_enableDrop = REH2_REGISTER_MESSAGE("hitmanenabledrop", 338);
    m_addItem = REH2_REGISTER_MESSAGE("MSG_ADDITEMTOINVENTORY", 339);
    m_notifyUseItem = REH2_REGISTER_MESSAGE("levelcontrolnotifyuseitem", 340);
    m_notifyPickupItem = REH2_REGISTER_MESSAGE("levelcontrolnotifypickupitem", 341);
    m_notifySuit = REH2_REGISTER_MESSAGE("levelcontrolnotifychangeclothes", 342);

    m_difficulty = 0;
    m_unknown_0c96 = true;
    ZHitmanActionReloadItem::m_bTableInitialized = false;
    m_changingClothes = false;
    m_dragDisabled = false;
    m_lockAction = 0;
    m_stabSequence = 0;
    m_punchSequence = 0;
    m_wireActive = false;
    m_pianoWire = false;
    m_unknown_112b = false;
    m_wireReady = false;
    m_wireReleasePending = false;
    m_sedationHeld = false;
    m_sedationTime = TIMETYPE();
    m_poison = false;
    m_lockMode = 0;
    m_lock = 0;
    m_updateLock = false;
    m_climbingWindow = false;
    m_scopeMode = false;
    m_doorDisabled = false;
    m_noDrop = false;
    m_lastPickup = TIMETYPE();
    m_mapMode = false;
    m_frameStarted = false;
    m_useP5 = false;
    m_valueD = 0;
    m_gamepadConfig = 0;
    m_fireLatched = false;
    m_fireAimPending = false;
    m_firstPersonSince = TIMETYPE();
    m_fireTime = TIMETYPE();
    m_lastPunch = TIMETYPE();
    m_flagB = false;
    m_spareAmmoDirty = true;
    m_reloadHands = 0;
    m_shotsFired = 0;
    m_spareRounds = 0;
    m_encounters = 0;
    m_weaponRecoil = 0.0f;
    m_recoilSum = 0.0f;
    m_roundsChanged = false;
    m_recoilInfo.name = 0;
    m_recoilInfo.x = 0.0f;
    m_recoilInfo.y = 0.0f;
    m_recoilEnabled = true;
    m_lastHit = TIMETYPE();
    m_deathCut = false;
    m_deathTime = TIMETYPE();
    m_deathSound = 0;
    m_breathTime = TIMETYPE();
    m_breathPeriod = 0.0f;
    m_inhale = true;
    m_nightvisionEnabled = false;
    m_binocularMode = false;
    m_turnSpeed = 0.0f;
    vzero(m_turnVector);
    m_turnSign = 0;
    m_turningHead = false;
    vzero(m_headDirection);
    m_lastHeadTurn = TIMETYPE();
    m_moveStart = TIMETYPE();
    m_wasCutSequence = InCutSequence();
    m_skipPlayerDraw = false;
    m_drawInScene = true;
    m_drawFirstPerson = false;
    m_aimTarget = 0;
    m_aimActorRequestMode = 1;
    m_aimScale = 1.0f;
    m_scopeZoom = 1.0f;
    m_turnAngle = 0.0f;
    m_aimColi.ColiRef = 0;
    m_checkAim = false;
    m_aimStep = 0;
    m_aimResult.ColiRef = 0;
    m_crosshair = CrosshairOff;
    m_maxHitPoints = 60.0f;
    m_hitPoints = 60.0f;

    g_pSysInterface->m_actions->AddActionMap(&ZActionMapHitmanControlInstance, "HitmanControl", 0);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapHitmanControl3rdPersonInstance, "HitmanControl3rdPerson", 0);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapHitmanControlGameControllerInstance, "HitmanControlGameController", 0);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapHitmanGamepadConfig0Instance, "HitmanGamepadConfig0", 0);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapHitmanGamepadConfig1Instance, "HitmanGamepadConfig1", 0);
    m_sneakAction = g_pSysInterface->m_actions->GetActionID("Sneak");
    m_shootLeft = g_pSysInterface->m_actions->GetActionID("LeanOutLeftShoot");
    m_shootRight = g_pSysInterface->m_actions->GetActionID("LeanOutRightShoot");
    m_leanLeft = g_pSysInterface->m_actions->GetActionID("LeanOutLeft");
    m_leanRight = g_pSysInterface->m_actions->GetActionID("LeanOutRight");
    m_jumpAction = g_pSysInterface->m_actions->GetActionID("Jump");
    m_crouchAction = g_pSysInterface->m_actions->GetActionID("Crouch");
    m_forwardAction = g_pSysInterface->m_actions->GetActionID("MoveUp");
    m_backAction = g_pSysInterface->m_actions->GetActionID("MoveDown");
    m_leftAction = g_pSysInterface->m_actions->GetActionID("MoveLeft");
    m_rightAction = g_pSysInterface->m_actions->GetActionID("MoveRight");
    m_dropBodyAction = g_pSysInterface->m_actions->GetActionID("DropBody");
    m_fireAction = g_pSysInterface->m_actions->GetActionID("FireWeapon");
    m_cameraAction = g_pSysInterface->m_actions->GetActionID("ToggleCamera");
    m_autoAimAction = g_pSysInterface->m_actions->GetActionID("AutoAimToggle");
    m_runAction = g_pSysInterface->m_actions->GetActionID("Run");
    m_toggleRun = g_pSysInterface->m_actions->GetActionID("RunToggle");
    m_cameraUp = g_pSysInterface->m_actions->GetActionID("CameraUp");
    m_cameraDown = g_pSysInterface->m_actions->GetActionID("CameraDown");
    m_turnRight = g_pSysInterface->m_actions->GetActionID("TurnRight");
    m_turnLeft = g_pSysInterface->m_actions->GetActionID("TurnLeft");
    m_aimSpeedAction = g_pSysInterface->m_actions->GetActionID("AimSpeed");
    m_aimSpeedToggle = g_pSysInterface->m_actions->GetActionID("AimSpeedToggle");
    m_doAction = g_pSysInterface->m_actions->GetActionID("DoAction");
    m_reloadAction = g_pSysInterface->m_actions->GetActionID("ReloadWeapon");
    if (g_pSysInterface->m_useGameController)
        SetupGamepadConfig(0);
    m_punchEffect = 1;
    m_hitEffect = 2;
    m_sniperEffect = 3;
    m_effectA = 4;
    m_effectB = 5;
    m_effectC = 6;
    m_effectD = 7;

    g_pSysInterface->m_actions->DeActivateMap("HitmanControl3rdPerson");
    m_modes[0] = ThirdPerson;
    m_modes[1] = m_modes[2] = m_modes[3] = m_modes[4] = 0;
    m_cameraIndex = 0;
    m_firstPerson = false;
    m_cameraPose = CameraNeutral;
    m_lookAround = false;
    m_turnToCamera = false;
    m_wasFirstPersonB = false;
    m_suitcase = false;
    m_climbActive = false;
    m_forcedMode = false;
    m_autoAimEnabled = false;
    m_autoAimBlocked = false;
    m_fireHeld = false;
    m_previousFire = false;
    m_firePressed = false;
    m_fireReleased = false;
    m_emptyReload = false;
    m_recoilWeapon = 0;
    m_bomb = 0;
    m_dualWeapon = 0;
    m_cameraSet = Debug;
    m_hm2Movement = 0;
    m_blockedPose = 0;
    m_pidEnabled = false;
    m_crouchStart = TIMETYPE();
    m_forceCrouch = false;
    memset(&m_aimResult, 0, sizeof(m_aimResult));
    m_aimDistance = 0.0f;
    m_aimTime = TIMETYPE();
    m_aimTarget = 0;
    m_flagA = true;
    m_cameraToggleBlocked = true;
    m_jumpAccepted = false;
    m_punching = false;
    m_illegal = false;
    m_sneak = false;
    m_runToggle = false;
    m_changingClothes = false;
    m_pendingSkin = 0;
    m_currentSkin = 0;
    m_allowedWeapons = 0;
    m_lastMoveFlags = 0;
    m_lastHM2Movement = 0;
    m_dialogRef = 0;
    memset(m_recoilHistory, 0, sizeof(m_recoilHistory));
    m_waterBox = 0;
    m_headSubmerged = false;
    m_submergedSince = TIMETYPE();
    m_controls = 0;
    m_fuzzy = new FuzzyState;
    m_autoAim = new ZHitman2AutoAim(this);
    m_inputScale = new CEaseInOut(0.05f, 1.0f, 3.5f);
    SetupControls();
    if (g_pSysInterface->m_enableP5 && g_pSysInput->HasP5())
        SetupP5Controls();
}

ZHITMAN2::~ZHITMAN2()
{
    g_pSysInterface->m_actions->RemoveActionMap("HitmanControl");
    g_pSysInterface->m_actions->RemoveActionMap("HitmanControl3rdPerson");
    g_pSysInterface->m_actions->RemoveActionMap("HitmanControlGameController");
    g_pSysInterface->m_actions->RemoveActionMap("HitmanGamepadConfig0");
    g_pSysInterface->m_actions->RemoveActionMap("HitmanGamepadConfig1");
    unsigned int level = ReadSceneCom("LevelControl");
    SendCommand(level, REH2_REGISTER_MESSAGE("RemoveSeeableObject", 612),
        reinterpret_cast<void*>(g_pSysInterface->m_engine->GeomPtrToRef(this)));
    if (m_fuzzy)
        delete m_fuzzy;
    if (m_controls)
        delete m_controls;
    if (m_autoAim)
        delete m_autoAim;
    if (m_inputScale)
        delete m_inputScale;
}

bool ZHITMAN2::Save(ZSaveGame* game)
{
    if (!ZPlayer::Save(game))
        return false;
    *game << (char*)m_actionName << (char*)m_string;
    *game << m_hm2Movement;
    *game << m_previousHM2Movement;
    *game << m_blockedPose;
    *game << m_selfRef;
    *game << m_lastHit;
    *game << m_buttonActionRef;
    *game << m_cutRef;
    *game << m_lastHeadTurn;
    *game << m_fireTime;
    *game << m_changingClothes;
    *game << m_turningHead;
    *game << m_headDirection;
    *game << m_moveStart;
    *game << m_turnVector;
    *game << m_turnSign;
    *game << m_turnSpeed;
    *game << m_bodyTime;
    *game << m_bodyElapsed;
    *game << m_previousMovement;
    *game << m_leanStart;
    *game << m_hitPoints;
    *game << m_maxHitPoints;
    *game << m_firstPersonSince;
    *game << m_stabSequence;
    *game << m_punchSequence;
    *game << m_crouchStart;
    *game << m_aimResult.lp;
    *game << m_aimResult.ln;
    *game << m_aimResult.cp;
    *game << m_aimResult.ColiRef;
    *game << m_aimResult.t;
    *game << m_aimTime;
    *game << m_aimScale;
    *game << m_aimColi.ColiRef;
    *game << m_aimColi.t;
    *game << m_aimColi.cp;
    *game << m_checkAim;
    *game << m_aimStep;
    *game << m_scopeZoom;
    *game << m_aimDistance;
    *game << m_autoAimEnabled;
    *game << m_autoAimBlocked;
    *game << m_nearestEnemy;
    *game << m_aimTarget;
    *game << m_aimCopy;
    *game << m_wireActive;
    *game << m_pianoWire;
    *game << m_wireReady;
    *game << m_unknown_112b;
    *game << m_wireReleasePending;
    *game << m_unknown_112d;
    *game << m_sedationHeld;
    *game << m_sedationTime;
    *game << m_poison;
    *game << m_updateLock;
    *game << m_finishLock;
    *game << m_lockMode;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_lock);
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_pendingSkin);
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_currentSkin);
    *game << m_jumpAccepted;
    *game << m_punching;
    *game << m_illegal;
    *game << m_cameraToggleBlocked;
    *game << m_nightvisionEnabled;
    *game << m_binocularMode;
    *game << m_flagA;
    *game << m_sneak;
    *game << m_climbingWindow;
    *game << m_refA;
    *game << m_refB;
    *game << m_fireHeld;
    *game << m_previousFire;
    *game << m_fireReleased;
    *game << m_firePressed;
    *game << m_fireLatched;
    *game << m_fireAimPending;
    *game << m_flagB;
    *game << m_reloadHands;
    *game << m_roundsChanged;
    *game << m_spareAmmoDirty;
    *game << m_clips;
    *game << m_rounds;
    *game << m_spareRounds;
    *game << m_lastRounds;
    *game << m_weaponRecoil;
    *game << m_recoilSum;
    *game << m_recoilInfo.x;
    *game << m_recoilInfo.y;
    *game << m_recoilInfo.amount;
    *game << m_recoilInfo.decay;
    *game << m_recoilInfo.mode;
    *game << m_recoilEnabled;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_dualWeapon);
    *game << m_shotsFired;
    *game << m_encounters;
    *game << m_valueA;
    *game << m_hasInput;
    *game << m_lookAround;
    *game << m_turnToCamera;
    *game << m_scopeMode;
    *game << m_wasCutSequence;
    *game << m_stickCamPriority;
    *game << m_firstPersonPriority;
    *game << m_wasFirstPersonB;
    *game << m_cameraPose;
    *game << m_cameraIndex;
    *game << m_cameraSet;
    *game << m_pidEnabled;
    *game << m_bomb;
    *game << m_drawInScene;
    *game << m_drawFirstPerson;
    *game << m_skipPlayerDraw;
    *game << m_breathTime;
    *game << m_breathPeriod;
    *game << m_inhale;
    *game << m_valueB;
    *game << m_valueC;
    *game << m_valueD;
    *game << m_tie;
    *game << m_weaponCrosshair;
    *game << m_aimActorRequestMode;
    *game << m_difficulty;
    *game << m_lastMoveFlags;
    *game << m_lastHM2Movement;
    *game << m_dialogRef;
    *game << m_deathCut;
    *game << m_deathTime;
    *game << m_runToggle;
    *game << m_headSubmerged;
    *game << m_submergedSince;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_waterBox);
    *game << (int)m_crosshair;
    *game << m_doorDisabled;
    *game << m_suitcase;
    *game << m_climbActive;
    *game << m_unknown_0c96;
    *game << m_gamepadConfig;
    *game << m_forceCrouch;
    *game << m_emptyReload;
    *game << m_forcedMode;
    *game << m_lastPickup;
    *game << m_modes[0];
    *game << m_modes[1];
    *game << m_modes[2];
    *game << m_modes[3];
    *game << m_modes[4];
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_climbGeom);
    *game << m_noDrop;
    *game << m_wasFirstPersonA;
    *game << m_dragDisabled;
    *game << m_levelControl;
    *game << m_mapMode;
    m_fuzzy->Save(game);
    m_controls->Save(game);
    m_autoAim->Save(game);
    return true;
}

bool ZHITMAN2::MaySave()
{
    REF camera = ReadSceneCom("ScopeCamera");
    int active = 0;
    SendCommand(camera, REH2_REGISTER_MESSAGE("msg_requestkeyholeactive", 818), &active);
    if (active || m_binocularMode || IsScopeMode() || IsPickingLock() || CheckActionQueue(-1) ||
        g_pSysInterface->m_currentRender->m_cutSequenceCount || InCutSequence() || GetDialog())
        return false;
    return true;
}

inline void ZHITMAN2::RequestWeaponsAllowed(int line)
{
    m_allowedWeapons = 0;
    SendCommand(m_currentSkin, REH2_REGISTER_MESSAGE("MSG_REQUESTWEAPONSALLOWED", line), &m_allowedWeapons);
}

bool ZHITMAN2::Load(ZLoadGame* game)
{
    if (!ZPlayer::Load(game))
        return false;
    char buffer[124];
    *game >> buffer;
    m_actionName = buffer;
    *game >> buffer;
    m_string = buffer;
    unsigned int ref;
    *game >> m_hm2Movement;
    *game >> m_previousHM2Movement;
    *game >> m_blockedPose;
    *game >> m_selfRef;
    *game >> m_lastHit;
    *game >> m_buttonActionRef;
    *game >> m_cutRef;
    *game >> m_lastHeadTurn;
    *game >> m_fireTime;
    *game >> m_changingClothes;
    *game >> m_turningHead;
    *game >> m_headDirection;
    *game >> m_moveStart;
    *game >> m_turnVector;
    *game >> m_turnSign;
    *game >> m_turnSpeed;
    *game >> m_bodyTime;
    *game >> m_bodyElapsed;
    *game >> m_previousMovement;
    *game >> m_leanStart;
    *game >> m_hitPoints;
    *game >> m_maxHitPoints;
    *game >> m_firstPersonSince;
    *game >> m_stabSequence;
    *game >> m_punchSequence;
    *game >> m_crouchStart;
    *game >> m_aimResult.lp;
    *game >> m_aimResult.ln;
    *game >> m_aimResult.cp;
    *game >> m_aimResult.ColiRef;
    *game >> m_aimResult.t;
    *game >> m_aimTime;
    *game >> m_aimScale;
    *game >> m_aimColi.ColiRef;
    *game >> m_aimColi.t;
    *game >> m_aimColi.cp;
    *game >> m_checkAim;
    *game >> m_aimStep;
    *game >> m_scopeZoom;
    *game >> m_aimDistance;
    *game >> m_autoAimEnabled;
    *game >> m_autoAimBlocked;
    *game >> m_nearestEnemy;
    *game >> m_aimTarget;
    *game >> m_aimCopy;
    *game >> m_wireActive;
    *game >> m_pianoWire;
    *game >> m_wireReady;
    *game >> m_unknown_112b;
    *game >> m_wireReleasePending;
    *game >> m_unknown_112d;
    *game >> m_sedationHeld;
    *game >> m_sedationTime;
    *game >> m_poison;
    *game >> m_updateLock;
    *game >> m_finishLock;
    *game >> m_lockMode;
    *game >> ref;
    m_lock = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *game >> ref;
    m_pendingSkin = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *game >> ref;
    m_currentSkin = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *game >> m_jumpAccepted;
    *game >> m_punching;
    *game >> m_illegal;
    *game >> m_cameraToggleBlocked;
    *game >> m_nightvisionEnabled;
    *game >> m_binocularMode;
    *game >> m_flagA;
    *game >> m_sneak;
    *game >> m_climbingWindow;
    *game >> m_refA;
    *game >> m_refB;
    m_recoilWeapon = 0;
    *game >> m_fireHeld;
    *game >> m_previousFire;
    *game >> m_fireReleased;
    *game >> m_firePressed;
    *game >> m_fireLatched;
    *game >> m_fireAimPending;
    *game >> m_flagB;
    *game >> m_reloadHands;
    *game >> m_roundsChanged;
    *game >> m_spareAmmoDirty;
    *game >> m_clips;
    *game >> m_rounds;
    *game >> m_spareRounds;
    *game >> m_lastRounds;
    *game >> m_weaponRecoil;
    *game >> m_recoilSum;
    *game >> m_recoilInfo.x;
    *game >> m_recoilInfo.y;
    *game >> m_recoilInfo.amount;
    *game >> m_recoilInfo.decay;
    *game >> m_recoilInfo.mode;
    *game >> m_recoilEnabled;
    *game >> ref;
    m_dualWeapon = static_cast<ZItemWeapon*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *game >> m_shotsFired;
    *game >> m_encounters;
    *game >> m_valueA;
    *game >> m_hasInput;
    *game >> m_lookAround;
    *game >> m_turnToCamera;
    *game >> m_scopeMode;
    *game >> m_wasCutSequence;
    *game >> m_stickCamPriority;
    *game >> m_firstPersonPriority;
    *game >> m_wasFirstPersonB;
    *game >> m_cameraPose;
    *game >> m_cameraIndex;
    *game >> m_cameraSet;
    *game >> m_pidEnabled;
    *game >> m_bomb;
    *game >> m_drawInScene;
    *game >> m_drawFirstPerson;
    *game >> m_skipPlayerDraw;
    *game >> m_breathTime;
    *game >> m_breathPeriod;
    *game >> m_inhale;
    *game >> m_valueB;
    *game >> m_valueC;
    *game >> m_valueD;
    *game >> m_tie;
    *game >> m_weaponCrosshair;
    *game >> m_aimActorRequestMode;
    *game >> m_difficulty;
    *game >> m_lastMoveFlags;
    *game >> m_lastHM2Movement;
    *game >> m_dialogRef;
    *game >> m_deathCut;
    *game >> m_deathTime;
    *game >> m_runToggle;
    *game >> m_headSubmerged;
    *game >> m_submergedSince;
    *game >> ref;
    m_waterBox = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    int crosshair;
    *game >> crosshair;
    m_crosshair = static_cast<ECROSSHAIR>(crosshair);
    *game >> m_doorDisabled;
    *game >> m_suitcase;
    *game >> m_climbActive;
    *game >> m_unknown_0c96;
    *game >> m_gamepadConfig;
    *game >> m_forceCrouch;
    *game >> m_emptyReload;
    *game >> m_forcedMode;
    *game >> m_lastPickup;
    *game >> m_modes[0];
    *game >> m_modes[1];
    *game >> m_modes[2];
    *game >> m_modes[3];
    *game >> m_modes[4];
    *game >> ref;
    m_climbGeom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *game >> m_noDrop;
    *game >> m_wasFirstPersonA;
    *game >> m_dragDisabled;
    *game >> m_levelControl;
    *game >> m_mapMode;
    m_fuzzy->Load(game);
    m_controls->Load(game);
    m_autoAim->Load(game);
    RequestWeaponsAllowed(1063);
    if (g_pSysInterface->m_useGameController)
        SetupGamepadConfig(m_gamepadConfig);
    return true;
}

void ZHITMAN2::ClassInit()
{
    ZPlayer::ClassInit();
    m_defaultAction = 0;
    g_pSysInterface->m_engine->RegisterZDefine("ZGEOMREF HitmanGround;",
        REH2_SOURCE_FILE, 1077);
    m_hasInput = false;
    SetForcedLODLevel(0);
    m_autoAim->Init();
}

void ZHITMAN2::GetDefaultCenterSize(float* size)
{
    vset(size, 40.0f, 95.0f, 40.0f);
}

void ZHITMAN2::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    if (!m_skipPlayerDraw) {
        ZPlayer::Draw(render, camera, matrix, position);
        if (m_autoAimEnabled)
            m_autoAim->Draw(render, camera, matrix, position);
    }
}

void ZHITMAN2::CopyDataBlock(DBLK* block)
{
    ZPlayer::CopyDataBlock(block);
    block->Get(&m_cutRef, 1);
    block->NextBlock();
}

void ZHITMAN2::ClassInit2()
{
    ZPlayer::ClassInit2();
    m_selfRef = g_pSysInterface->m_engine->GeomPtrToRef(this);
    m_cameraSet = g_pSysInterface->m_heroControlMode;
    if (m_cameraSet == -1)
        m_cameraSet = Debug;
    if (m_cameraSet == Simple)
        m_modes[0] = ControlSchemeSimple[0];
    else if (m_cameraSet == Advanced)
        m_modes[0] = ControlSchemeAdvanced[0];
    else if (m_cameraSet == Debug)
        m_modes[0] = ControlSchemeDebug[0];
    else
    {
        ModuleDebugBreak();
    }

    m_cameraIndex = 0;
    SetupCameraLowPrios();

    m_levelControl = ReadSceneCom("LevelControl");
    SendCommand(m_levelControl, REH2_REGISTER_MESSAGE("AddSeeableObject", 1173),
        reinterpret_cast<void*>(m_selfRef));
    m_clips = 0;
    ZEventBase* snooper = AddEventRunTime("ZHITMAN2_CheckVisibleZPlayerSnooper", -1);
    if (snooper)
    {
        snooper->Call(EventType::Init, 0, 0);
        snooper->Call(EventType::Init2, 0, 0);
    }

    REF ref = ReadSceneCom("MainCamera");
    SendCommand(ref, REH2_REGISTER_MESSAGE("CamFollowGeom", 1187),
        reinterpret_cast<void*>(m_selfRef));

    ZGROUP* templates = static_cast<ZGROUP*>(
        static_cast<ZGROUP*>(Parent()->Parent())->FindGeom("HitmanTemplates", 0));
    m_currentSkin = templates->FindGeom("Hitman2", 0);
    m_tie = static_cast<ZGROUP*>(templates->FindGeom("Hitman2_Tie", 0))->FindGeom("Tie", 0);
    if (m_tie)
    {
        m_tie->m_pBaseGeom->SetOwnerDraw(true);
        AttachBaseGeomToBone(m_tie->m_pBaseGeom, BoneId::SPINE_1, 0, 0);
    }
    m_weaponCrosshair = true;

    int difficulty = Difficulty::Get();
    m_difficulty = difficulty;
    if (difficulty == Difficulty::Medium)
        m_maxHitPoints = 50.0f;
    else if (difficulty == Difficulty::Hard)
        m_maxHitPoints = 40.0f;
    m_hitPoints = m_maxHitPoints;
}

bool ZHITMAN2::IsInCutsequence()
{
    bool busy = (g_pSysInterface->m_currentRender->m_cutSequenceCount != 0) | InCutSequence() | GetDialog();
    return busy;
}

CAction* ZHITMAN2::GetNearestActionObject()
{
    float matrix[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0}, position[3] = {0, 0, 0};
    GetRootCenter(matrix, position);
    float best = -1.0e38f;
    CAction* result = 0;
    m_defaultAction = 0;
    for (unsigned int i = 0; i != m_nearItems.count; ++i)
    {
        unsigned int ref = m_nearItems.entries[i];
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (!geom)
        {
            m_nearItems.RemoveAt(i);
            continue;
        }
        if (GetRHandItem() == geom || GetLHandItem() == geom || (geom->m_pBaseGeom->Control() & BaseGeomControl::Hidden))
            continue;
        ZStackArray<32, CAction*>* actions = 0;
        geom->SendCommand(REH2_REGISTER_MESSAGE("Action_GetActionList", 1278), &actions, this);
        if (!actions)
            continue;
        float direction[3];
        CenterInRoot(direction, geom);
        vsub(direction, position);
        vneg(direction);
        float distance = vlen(direction) + 1.0f / 8192.0f;
        float facing = vdot(direction, matrix) / distance;
        for (unsigned int j = 0; j != actions->count; ++j)
        {
            CAction* action = actions->entries[j];
            if (action && !(action->m_actionFlags & CAction::Unavailable) && CanOperateObject(action))
            {
                float score = action->GetPriority() * facing / distance;
                if (score > best)
                {
                    best = score;
                    result = action;
                }
                UpdateDefaultAction(action);
            }
        }
    }
    return result;
}

bool ZHITMAN2::IsDoorInRange(ZGEOM* door, float scale) const
{
    if (m_doorDisabled)
        return false;
    float doorMatrix[9], doorPosition[3], center[3], doorSize[3];
    door->GetRootTM(doorMatrix, doorPosition);
    REH2_READ_GEOM_BOX(door->m_pBaseGeom, center, doorSize);
    doorSize[1] += 20.0f;
    vmmul(center, doorMatrix);
    vadd(doorPosition, center);
    float matrix[9], local[3], size[3];
    GetRootCenter(matrix, center);
    vcpy(local, doorPosition);
    GetLocalPoint(local);
    if (local[2] < 0.0f)
        vset(size, 90.0f, 40.0f, 90.0f);
    else
        vset(size, 30.0f, 40.0f, 40.0f);
    vscalar(size, scale);
    return rectBoxColi(matrix, center, size, doorMatrix, doorPosition, doorSize) ? true : false;
}

static inline void TraceToItem(COLI& hit, float distance)
{
    float length = distance - 5.0f;
    vsetlen(hit.ln, length > 0.0001220703125f ? length : 0.0001220703125f);
    g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &hit, GT_StdObjs, GeomCollision::Background, -1, true, false);
}

bool ZHITMAN2::IsItemActionInRange(CAction* action, int range) const
{
    ZGEOM* geom = action->m_geom;
    ZGEOM* item;
    float matrix[9], position[3];
    if (geom->IsDerivedFrom(ZItem::TypeID))
    {
        item = geom;
        static_cast<ZItem*>(geom)->GetMainMatPos(matrix, position);
        geom->GetRootMatPos(matrix, position);
    }
    else if (geom->Parent() && geom->Parent()->IsDerivedFrom(ZItem::TypeID))
    {
        item = geom->Parent();
        static_cast<ZItem*>(item)->GetMainMatPos(matrix, position);
        item->GetRootMatPos(matrix, position);
    }
    else
    {
        if (!g_pSysInterface->m_engine->GeomRefToPtr(action->m_id))
            return false;
        vset(position, 0.0f, 0.0f, 0.0f);
        mreset(matrix);
        if (geom->IsDerivedFrom(ZIKLNKOBJ::TypeID))
        {
            ZIKLNKOBJ* actor = static_cast<ZIKLNKOBJ*>(geom);
            actor->GetIKBoneMatPos(actor->PelvisBoneIndex(), matrix, position);
        }
        geom->GetRootMatPos(matrix, position);
        item = g_pSysInterface->m_engine->GeomRefToPtr(action->m_id);
    }
    if (!item)
        return false;
    ZItemTemplate* info = item->IsDerivedFrom(ZItemTemplate::TypeID) ? static_cast<ZItemTemplate*>(item)
        : static_cast<ZItem*>(item)->GetItemTemplate();
    if (info->GetItemHands() == IH_NONE)
        return false;
    float playerMatrix[9], playerPosition[3], delta[3];
    GetIKBoneMatPos(PelvisBoneIndex(), playerMatrix, playerPosition);
    GetRootMatPos(playerMatrix, playerPosition);
    GetRootTM(playerMatrix, delta);
    vsub(delta, position, playerPosition);
    vmtmul(delta, playerMatrix);
    if (!(delta[1] > -120.0f && delta[1] < 155.0f))
        return false;
    delta[1] = 0.0f;
    if (!(vlen2(delta) < range * range))
        return false;
    COLI hit;
    hit.m_bBothSides = true;
    hit.ColiRef = 0;
    GetIKBonePos(HeadBoneIndex(), hit.lp);
    GetRootPoint(hit.lp);
    vsub(hit.ln, position, hit.lp);
    TraceToItem(hit, vlen(hit.ln));
    if (!hit.ColiRef || hit.ColiRef == g_pSysInterface->m_engine->GeomPtrToRef(geom))
        return true;
    hit.ColiRef = 0;
    hit.t = 1.0f;
    hit.m_bBothSides = true;
    GetIKBonePos(PelvisBoneIndex(), hit.lp);
    GetRootPoint(hit.lp);
    vsub(hit.ln, position, hit.lp);
    TraceToItem(hit, vlen(hit.ln));
    g_pSysInterface->m_engine->GeomRefToBasePtr(hit.ColiRef);
    if (!hit.ColiRef || hit.ColiRef == g_pSysInterface->m_engine->GeomPtrToRef(geom))
        return true;
    return false;
}

bool ZHITMAN2::IsItemActionInFront(CAction* action, float angle) const
{
    float direction[3], position[3], forward[3];
    vzero(direction);
    action->m_geom->GetRootPoint(direction);
    vzero(position);
    GetRootPoint(position);
    vsub(direction, position);
    direction[1] = 0.0f;
    vnorm(direction);
    vset(forward, 0.0f, 0.0f, -100.0f);
    GetRootVect(forward);
    vnorm(forward);
    return ACOS(vdot(forward, direction)) * (180.0f / 3.14159265f) <= angle;
}

static inline bool FacingClimb(const ZHITMAN2* player, ZGEOM* geom, bool wide, float* local, float* direction)
{
    vzero(local);
    player->GetRootPoint(local);
    geom->GetLocalPoint(local);
    bool negative;
    if (wide)
        negative = local[2] >= 0.0f ? false : true;
    else
        negative = local[0] >= 0.0f ? false : true;
    if (wide)
        vset(direction, 0.0f, 0.0f, 1.0f);
    else
        vset(direction, 1.0f, 0.0f, 0.0f);
    if (!negative)
        vneg(direction);
    geom->GetRootVect(direction);
    player->GetLocalVect(direction);
    float angle = (float)atan2(direction[0], -direction[2]) * (180.0f / 3.14159265f);
    if (fast_fabs(angle) < 15.0f)
        return true;
    return false;
}

bool ZHITMAN2::IsClimbingWindowPossible(ZGEOM* window) const
{
    float matrix[9], position[3], size[3], center[3];
    window->GetRootTM(matrix, position);
    vcpy(size, window->m_pBaseGeom->Size());
    vcpy(center, window->m_pBaseGeom->Cen());
    center[1] -= size[1];
    window->GetRootPoint(center);
    bool wide = false;
    if (size[0] > size[2])
        wide = true;
    float playerMatrix[9], playerCenter[3], delta[3];
    mreset(playerMatrix);
    vcpy(playerCenter, m_pBaseGeom->Cen());
    GetRootMatPos(playerMatrix, playerCenter);
    vsub(delta, playerCenter, center);
    if (vlen(delta) > 120.0f)
        return false;
    float local[3], direction[3];
    return FacingClimb(this, window, wide, local, direction);
}

bool ZHITMAN2::IsClimbingWallPossible(ZGEOM* wall) const
{
    float matrix[9], position[3], size[3], center[3];
    wall->GetRootTM(matrix, position);
    vcpy(size, wall->m_pBaseGeom->Size());
    vcpy(center, wall->m_pBaseGeom->Cen());
    bool wide = false;
    if (size[0] > size[2])
        wide = true;
    float point[3];
    vcpy(point, m_pBaseGeom->Cen());
    GetRootPoint(point);
    wall->GetLocalPoint(point);
    vsub(point, center);
    if (wide && fast_fabs(point[0]) > size[0])
        return false;
    if (fast_fabs(point[2]) > size[2])
        return false;
    ClampActionPoint(point, size);
    vadd(point, center);
    wall->GetRootPoint(point);
    GetLocalPoint(point);
    if (vlen(point) > 150.0f)
        return false;
    float local[3], direction[3];
    return FacingClimb(this, wall, wide, local, direction);
}

static inline void ActionRootCenter(const ZGEOM* geom, float* matrix, float* position, float* offset)
{
    geom->GetRootTM(matrix, position);
    vmmul(offset, geom->m_pBaseGeom->Cen(), matrix);
    vadd(position, offset);
}

static inline void BodyActionOffset(const ZHITMAN2* player, const ZGEOM* geom,
    float* position, float* playerPosition, float* delta)
{
    float matrix[9], playerMatrix[9];
    ActionRootCenter(geom, matrix, position, delta);
    ActionRootCenter(player, playerMatrix, playerPosition, delta);
    vsub(delta, position, playerPosition);
    delta[1] = 0.0f;
}

bool ZHITMAN2::CanOperateObject(CAction* action) const
{
    ZGEOM* geom = action->m_geom;
    switch (action->GetType())
    {
    case ACTION_TYPE_PLACE_ITEM:
    {
        if (m_guide->m_guide)
            return false;
        unsigned int id = action->m_id;
        ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(id);
        if (item)
            return IsItemInInventory(const_cast<char*>(objectName(item)), true) && IsItemActionInRange(action, 120);
        return false;
    }
    case ACTION_TYPE_PICKUP:
    {
        if (geom)
        {
            float range = 120.0f;
            if (!IsItemActionInFront(action, 60.0f))
                range = 90.0f;
            return IsItemActionInRange(action, int(range));
        }
        return false;
    }
    case ACTION_TYPE_PUSH_BUTTON:
    {
        float matrix[9], position[3], playerMatrix[9], playerPosition[3];
        geom->GetRootTM(matrix, position);
        GetRootTM(playerMatrix, playerPosition);
        if (vdist(playerPosition, position) < 100.0f)
            return true;
        return false;
    }
    case ACTION_TYPE_OPEN_DOOR:
    case ACTION_TYPE_CLOSE_DOOR:
        if (m_guide->m_onLadder)
            return false;
        return IsDoorInRange(geom, 1.0f);
    case ACTION_TYPE_LINE_OF_SIGHT:
    {
        float matrix[9], position[3], playerMatrix[9], playerPosition[3], delta[3];
        geom->GetRootTM(matrix, position);
        GetRootCenter(playerMatrix, playerPosition);
        if (vdist(playerPosition, position) < 350.0f)
        {
            GetIKBonePos(HeadBoneIndex(), playerPosition);
            GetRootPoint(playerPosition);
            if (geom->IsDerivedFrom(ZIKLNKOBJ::TypeID))
            {
                ZIKLNKOBJ* actor = static_cast<ZIKLNKOBJ*>(geom);
                actor->GetIKBonePos(actor->HeadBoneIndex(), position);
                actor->GetRootPoint(position);
            }
            vsub(delta, position, playerPosition);
            COLI hit;
            vcpy(hit.lp, playerPosition);
            vcpy(hit.ln, delta);
            hit.m_bBothSides = false;
            hit.ColiRef = 0;
            g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
                &hit, GT_StdObjs, GeomCollision::Sight, -1, true, false);
            g_pSysInterface->m_engine->GeomRefToBasePtr(hit.ColiRef);
            return !hit.ColiRef || hit.ColiRef == g_pSysInterface->m_engine->GeomPtrToRef(geom);
        }
        return false;
    }
    // The drag and clothes cases use the same centers but separate Windows branches.
    case ACTION_TYPE_DRAG_BODY:
    {
        if (m_guide->m_guide)
            return false;
        if (!CanDragBody(geom))
            return false;
        float position[3], playerPosition[3], delta[3];
        BodyActionOffset(this, geom, position, playerPosition, delta);
        if ((float)sqrt(delta[2] * delta[2] + delta[1] * delta[1] + delta[0] * delta[0]) < 50.0f)
            return true;
        if (fast_fabs(GetAngleToObject(g_pSysInterface->m_engine->GeomPtrToRef(geom))) < 80.0f &&
            vdist(playerPosition, position) < 120.0f)
            return true;
        return false;
    }
    case ACTION_TYPE_CHANGE_CLOTHES:
    {
        if (m_guide->m_guide)
            return false;
        if (!CanChangeClothes(geom))
            return false;
        float position[3], playerPosition[3], delta[3];
        BodyActionOffset(this, geom, position, playerPosition, delta);
        if ((float)sqrt(delta[2] * delta[2] + delta[1] * delta[1] + delta[0] * delta[0]) < 50.0f)
            return true;
        if (fast_fabs(GetAngleToObject(g_pSysInterface->m_engine->GeomPtrToRef(geom))) < 80.0f &&
            vdist(playerPosition, position) < 120.0f)
            return true;
        return false;
    }
    case ACTION_TYPE_PEEK_KEYHOLE:
    {
        if (m_lock)
            return false;
        if (IsFiringWeapon())
            return false;
        SPeekKeyHoleRequest request;
        request.viewerRef = 0;
        geom->SendCommand(action->m_message, &request, const_cast<ZHITMAN2*>(this));
        if (request.unavailable)
            return false;
        return IsDoorInRange(geom, 1.0f);
    }
    case ACTION_TYPE_PICK_LOCK:
    {
        if (m_guide->m_guide)
            return false;
        if (m_lock)
            return false;
        DoorPickRequest request;
        request.actorRef = m_selfRef;
        request.advance = false;
        geom->SendCommand(REH2_REGISTER_MESSAGE("MSG_PICKLOCKREQUEST", 1834), &request, 0);
        if (request.complete)
            return false;
        return IsItemInInventory("LockPick", true) && IsDoorInRange(geom, 1.0f);
    }
    case ACTION_TYPE_DROP_BODY:
        return (m_flags & MoveDragBody) ? true : false;
    case ACTION_TYPE_CLIMB_WINDOW:
        if (m_hm2Movement & HM2ClimbWindow)
            return false;
        return IsClimbingWindowPossible(geom);
    case ACTION_TYPE_CLIMB_WALL:
        if (m_hm2Movement & HM2ClimbWall)
            return false;
        return IsClimbingWallPossible(geom);
    case ACTION_TYPE_MESSAGE:
    {
        if (action->m_message == m_placeBomb)
        {
            ZItem* item = GetRHandItem();
            if (!(item && (!strcmp(objectName(item->GetItemTemplate()), "BombCar") ||
                           !strcmp(objectName(item->GetItemTemplate()), "BombRemote"))) &&
                !IsItemInInventory("BombCar", true) && !IsItemInInventory("BombRemote", true))
                return false;
        }
        else if ((!geom->IsDerivedFrom(ZBoxPrimitive::TypeID) && action->m_message == m_pushButtonMessage) ||
                 !strcmp(objectName(geom), "LiftP"))
        {
            ZBaseGeom* player = m_pBaseGeom;
            if (geom->m_pBaseGeom->GetOwnerRoom() != player->GetOwnerRoom())
                return false;
        }
        float size[3], matrix[9], position[3], center[3], geomSize[3], playerMatrix[9];
        vset(size, 90.0f, 40.0f, 90.0f);
        geom->GetRootTM(matrix, position);
        REH2_READ_GEOM_BOX(geom->m_pBaseGeom, center, geomSize);
        geomSize[1] += 20.0f;
        vmmul(center, matrix);
        vadd(position, center);
        GetRootCenter(playerMatrix, center);
        return rectBoxColi(playerMatrix, center, size, matrix, position, geomSize) ? true : false;
    }
    default:
        return true;
    }
}

void ZHITMAN2::OperateObject(CAction* action)
{
    ZGEOM* geom = action->m_geom;
    switch (action->GetType())
    {
    case ACTION_TYPE_PICKUP:
        if (geom->IsDerivedFrom(ZItem::TypeID))
            PickupItem(static_cast<ZItem*>(geom));
        else if (geom->Parent()->IsDerivedFrom(ZItem::TypeID))
            PickupItem(static_cast<ZItem*>(geom->Parent()));
        else if (g_pSysInterface->m_engine->GeomRefToPtr(action->m_id))
        {
            ZItem* item = REH2_RESOLVE_ITEM(action->m_id);
            if (item)
            {
                float matrix[9], position[3];
                if (geom->IsDerivedFrom(ZIKLNKOBJ::TypeID))
                {
                    ZIKLNKOBJ* actor = static_cast<ZIKLNKOBJ*>(geom);
                    actor->GetIKBoneMatPos(actor->PelvisBoneIndex(), matrix, position);
                    float offset[3];
                    vscalar(offset, matrix, 40.0f);
                    vadd(position, offset);
                }
                else
                {
                    vset(position, 0.0f, 0.0f, 0.0f);
                    mreset(matrix);
                    geom->m_pBaseGeom->GetPos(position);
                }
                item->SetPos(position);
                mreset(matrix);
                item->SetMat(matrix);
                PickupItem(item);
            }
        }
        break;
    case ACTION_TYPE_PUSH_BUTTON:
        m_buttonActionRef = ConvPtr(action);
        if (geom->IsDerivedFrom(ZItem::TypeID))
            PushButton(geom);
        else if (geom->Parent()->IsDerivedFrom(ZItem::TypeID))
            PushButton(geom->Parent());
        break;
    case ACTION_TYPE_OPEN_DOOR:
        SendCommand(geom, REH2_REGISTER_MESSAGE("DoorOpen", 1972),
            reinterpret_cast<void*>(m_selfRef));
        break;
    case ACTION_TYPE_CLOSE_DOOR:
        SendCommand(geom, REH2_REGISTER_MESSAGE("DoorClose", 1977),
            reinterpret_cast<void*>(m_selfRef));
        break;
    case ACTION_TYPE_PEEK_KEYHOLE:
    {
        SPeekKeyHoleRequest request;
        request.viewerRef = m_selfRef;
        request.doorRef = g_pSysInterface->m_engine->GeomPtrToRef(geom);
        REF camera = ReadSceneCom("ScopeCamera");
        SendCommand(geom, action->m_message, &request);
        if (!request.unavailable)
        {
            SendCommand(camera, REH2_REGISTER_MESSAGE("PeekKeyHole", 1989), &request);
            SendCommand(camera, m_coolioIn, 0);
        }
        break;
    }
    case ACTION_TYPE_PICK_LOCK:
    {
        EmptyRHand(true);
        float matrix[9], position[3];
        PickLockInitialMatPos(geom, matrix, position);
        m_guideToMatPos->GuideToMatPos(matrix, position, m_PickLockStart, &m_updateLock, 0.0f);
        m_guideToMatPos->m_checkCollision = true;
        m_lock = geom;
        m_finishLock = false;
        m_lockMode = 1;
        ForceLookAroundMode();
        break;
    }
    case ACTION_TYPE_CHANGE_CLOTHES:
        if (geom->IsDerivedFrom(ZActor::TypeID))
        {
            ChangeClothesRequest request;
            request.source = geom;
            SendCommand(this, REH2_REGISTER_MESSAGE("MSG_CHANGECLOTHES", 2029), &request);
        }
        else
            SendCommand(geom, REH2_REGISTER_MESSAGE("MSG_CHANGECLOTHES", 2034), 0);
        break;
    case ACTION_TYPE_DRAG_BODY:
        SendCommand(this, REH2_REGISTER_MESSAGE("DragdeadBody", 2041),
            reinterpret_cast<void*>(g_pSysInterface->m_engine->GeomPtrToRef(geom)));
        m_runToggle = false;
        break;
    case ACTION_TYPE_DROP_BODY:
        DragBody(0);
        break;
    case ACTION_TYPE_CLIMB_WINDOW:
        m_climbGeom = geom;
        m_hm2Movement |= HM2ClimbWindow;
        break;
    case ACTION_TYPE_CLIMB_WALL:
        m_climbGeom = geom;
        m_hm2Movement |= HM2ClimbWall;
        break;
    default:
        action->RunMultiple(m_selfRef);
        break;
    }
}

int ZHITMAN2::ClassCommand(unsigned short command, void* data)
{
    if (command == m_placeItem2)
    {
        if (CheckActionQueue(-1))
            return 0;
        CAction* action = static_cast<CAction*>(data);
        unsigned int ref = action->m_id;
        ZItemContainer* container = static_cast<ZItemContainer*>(action->m_geom);
        unsigned int item = IsItemInInventory(const_cast<char*>(objectName(
            g_pSysInterface->m_engine->GeomRefToPtr(ref))), false);
        if (item)
        {
            DualWeaponsUnEquip();
            EmptyRHand(true);
            if (CheckActionQueue(HandAction::GetRight))
                return 0;
            AddAction(HandAction::GetRight, item);
        }
        ActionPlaceItem(container);
    }
    if (command == m_drop || command == m_use || command == m_pickup ||
        command == m_reloadWeapon || command == m_pushButton)
    {
        m_pianoWire = true;
        RemovePianoWire();
    }
    if (command == m_drop || command == m_pickup)
    {
        if (m_aim.IsEnabled())
        {
            RemoveAimTarget(0.0f, 0);
            m_firstPersonSince = TIMETYPE();
        }
        if (bool(IsDraggingBody()))
        {
            DragBody(0);
            return 0;
        }
    }
    if (command == m_pickup && m_aim.IsEnabled())
    {
        RemoveAimTarget(0.0f, 0);
        m_firstPersonSince = TIMETYPE();
    }

    if (command == m_activateObject)
    {
        CAction* action = static_cast<CAction*>(ResolveReference(reinterpret_cast<unsigned int>(data)));
        if (action && CanOperateObject(action))
            action->RunMultiple(m_selfRef);
    }
    else if (command == m_doorLocked)
    {
        unsigned int osd = ReadSceneCom("rOSD");
        const char* text = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Info", "Locked");
        SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_SHOWINFOTEXT", 2170),
            const_cast<char*>(text));
    }
    else if (command == m_changeClothes)
    {
        ChangeClothesRequest* request = static_cast<ChangeClothesRequest*>(data);
        ZGEOM* geom = request->source;
        if (!geom->IsDerivedFrom(ZIKLNKOBJ::TypeID))
            ActionChangeSuit(geom, static_cast<BundleClothesRequest*>(request)->outfit);
        else
        {
            ZGEOM* suit = g_pSysInterface->m_engine->GeomRefToPtr(static_cast<ZTRACKLNKHM2*>(geom)->GetHitmanAs());
            if (suit)
            {
                ActionTakeSuit(suit);
                geom->ClassCommand(REH2_REGISTER_MESSAGE("MSG_CHANGENUDE", 2190), 0);
            }
            else
                geom->Parent();  // Both binaries discard the result on a missing suit.
        }
    }
    else if (command == m_canOperateObject)
    {
        CAction* action = *static_cast<CAction**>(data);
        *static_cast<int*>(data) = CanOperateObject(action) ? 1 : 0;
    }
    else if (command == m_operateObject)
        OperateObject(*static_cast<CAction**>(data));
    else if (command == m_projectileHit)
    {
        OnProjectileHit(static_cast<SHitInfo*>(data));
        return 0;
    }
    else if (command == m_damage)
    {
        OnDamage(static_cast<ZHM2Damage*>(data));
        return 0;
    }
    else if (command == m_storeHitmanValues)
    {
        const char* dress = GetMeshName();
        if (!dress)
            dress = objectName(Parent());
        g_pSysInterface->m_engine->GetGlobalCom()->SetVal("strHitmanDress", dress, CCOM_TYPE_STRING);
    }
    else if (command == m_firstPersonForce)
        ForceFirstPersonMode();
    else if (command == m_firstPersonRelease)
        ReleaseFirstPersonMode();
    else if (command == m_controlMode)
        PushControlMode(reinterpret_cast<unsigned int>(data));
    else if (command == m_previousControlMode)
        PopControlMode();
    else if (command == m_enablePidController)
        m_pidEnabled = data != 0;
    else if (command == m_reloadWeapon)
    {
        ReloadWeapon(0);
        return 0;
    }
    else if (command == m_fireWeaponAtPos)
        FireWeaponAtPos(static_cast<float*>(data));
    else if (command == m_pickLockDoorUnlocked)
        m_finishLock = true;
    else if (command == m_pickLockStop)
    {
        if (m_lockAction && m_lockAction->GetActionId() == HitmanAction::PickLock)
        {
            m_lockAction->PostAction();
            RemoveAction(m_lockAction);
            StopAllAnims();
        }
    }
    else if (command == m_climbWindow)
        m_hm2Movement |= HM2ClimbWindow;
    else if (command == m_climbWall)
        m_hm2Movement |= HM2ClimbWall;
    else if (command == m_placeBomb)
    {
        ZItem* item = GetRHandItem();
        if (!(item && (!strcmp(objectName(item->GetItemTemplate()), "BombCar") ||
            !strcmp(objectName(item->GetItemTemplate()), "BombRemote"))))
        {
            unsigned int ref = IsItemInInventory("BombCar", true);
            if (!ref)
                ref = IsItemInInventory("BombRemote", true);
            if (ref && EmptyRHand(true))
            {
                AddAction(HandAction::GetRight, ref);
                item = REH2_RESOLVE_ITEM(ref);
            }
            else
                item = 0;
        }
        if (item)
        {
            unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(item);
            if (!CheckActionQueue(HitmanAction::AttachBomb))
            {
                if (m_guide->m_onLadder)
                    AddActionToQueue(new ZHitmanActionAttachBomb(HitmanAction::AttachBomb, this, m_PlaceBombFromLadder, ref, 250.0f));
                else
                    AddActionToQueue(new ZHitmanActionAttachBomb(HitmanAction::AttachBomb, this, m_PlaceBombUnder, ref, 250.0f));
            }
            ArmBomb(item);
        }
    }
    else if (command == m_cutSequenceLastFrame)
    {
        if (m_cutRef == reinterpret_cast<unsigned int>(data))
        {
            unsigned int ref = ReadSceneCom("LevelControlCode");
            unsigned int menu = ReadSceneCom("rINGAMEMENU");
            CLevelControl* level = static_cast<CLevelControl*>(ResolveReference(ref));
            SendCommand(menu, REH2_REGISTER_MESSAGE("MSG_ENABLECONTINUE", 2377), 0);
            if (level)
                level->ToggleMenu();
        }
    }
    else if (command == m_setBreathTime)
        m_breathPeriod = *static_cast<float*>(data);
    else if (command == m_forceDeath)
        Die(true);
    else if (command == m_operateOnTarget)
    {
        ZGEOM* patient = g_pSysInterface->m_engine->GeomRefToPtr(reinterpret_cast<unsigned int>(data));
        if (patient)
        {
            AddActionToQueue(new ZHitmanActionGeneric(HitmanAction::Generic, this, m_Surgery, 100.0f, "PatientKilled", patient, true));
            if (m_nightvisionEnabled)
                ToggleNightvisionGoggles();
            ForceThirdPersonMode();
        }
    }
    else if (command == m_disableHitman)
    {
        DisableT1();
        m_flags = 0;
        m_hm2Movement = 0;
    }
    else if (command == m_setDialogMaster)
    {
        m_dialogRef = reinterpret_cast<unsigned int>(data);
        return 0;
    }
    else if (command == m_reloadDone)
    {
        InvalidateAmmoCount();
    }
    else if (command == m_checkWaterEnter)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(reinterpret_cast<unsigned int>(data));
        if (geom && geom->IsDerivedFrom(ZBoxPrimitive::TypeID))
            m_waterBox = geom;
    }
    else if (command == m_checkWaterExit)
        m_waterBox = 0;
    else if (command == m_deactivateDoor)
        m_doorDisabled = true;
    else if (command == m_activateDoor)
        m_doorDisabled = false;
    else if (command == m_lockInTruck)
        SetHitmanTruckExitEnabled(data != 0);
    else if (command == m_releaseDrag)
    {
        m_dragDisabled = true;
        DragBody(0);
    }
    else if (command == m_allowDrag)
        m_dragDisabled = false;
    else if (command == m_autoAimDisableOn)
        m_autoAimBlocked = true;
    else if (command == m_autoAimDisableOff)
        m_autoAimBlocked = false;
    else if (command == m_disableDrop)
        m_noDrop = true;
    else if (command == m_enableDrop)
        m_noDrop = false;
    ZPlayer::ClassCommand(command, data);
    return 0;
}

static inline void DisplayCheat(ZHITMAN2* player, char* text, int line)
{
    CComRead osd = ReadSceneCom("rOSD");
    player->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_DISPLAYINFO", line), text);
}

void ZHITMAN2::ClassFrameUpdate()
{
    m_frameStarted = true;
    DebugActionQueue();
    if (m_disableT1)
    {
        ZPlayer::ClassFrameUpdate();
        return;
    }
    HandleDeathCutsequence();
    UpdateAimColi();
    UpdateAimingAtTarget();
    float bounds[3] = {30.0f, 60.0f, 70.0f};
    float offset[3] = {0.0f, 0.0f, -bounds[2]};
    m_nearestEnemy = ZPlayer::GetNearestEnemy(offset, bounds);
    ZPlayer::ClassFrameUpdate();
    if (!(m_flags & MoveDead) && !InCutSequence() && !GetDialog())
    {
        CAction* action = GetNearestActionObject();
        if (action || m_actionName.Length())
            UpdateDefaultAction(action);
        if (action)
            UpdateHeadDirection(action->m_geom);
        else
            UpdateHeadDirection(0);
    }
    if (InCutSequence() && !m_wasCutSequence)
        ForceLookAroundMode();
    else if (!InCutSequence() && m_wasCutSequence)
    {
        ReleaseLookAroundMode();
        m_fireLatched = false;
    }
    UpdateHitmanActions();
    QueryChangeSuitPostFrame();
    m_fuzzy->Update(this);
    CheckInsideWaterBox();
    m_wasCutSequence = InCutSequence();
    m_inputScale->Update();

    if (g_pSysInterface->m_actions->CheckActionCheat("GodMode", 0))
    {
        char* text;
        if (!m_fGodMode)
        {
            m_fGodMode = 1.0f;
            text = "CHEAT: Toggling god mode ON";
        }
        else
        {
            m_fGodMode = 0.0f;
            text = "CHEAT: Toggling god mode OFF";
        }
        DisplayCheat(this, text, 2597);
    }
    else if (g_pSysInterface->m_actions->CheckActionCheat("AllWeapons", 0))
    {
        SendCommand(REH2_REGISTER_MESSAGE("MSG_GIVEALLITEMS", 2601), 0, 0);
        DisplayCheat(this, "CHEAT: Equipping all weapons", 2602);
    }
    else if (g_pSysInterface->m_actions->CheckAction("MegaForce", 0))
    {
        ZLIST* list = static_cast<ZLIST*>(g_pSysInterface->m_engine->m_pRoot->FindGeom("TrackLinkObjects", 0));
        if (list && list->m_refs)
        {
            RefRun it;
            list->m_refs->RunInitNxtRef(&it);
            for (unsigned int ref = list->m_refs->RunNxtRef(&it); it._RunPtr; ref = list->m_refs->RunNxtRef(&it))
            {
                ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
                if (geom->IsDerivedFrom(ZTRACKLNKHM2::TypeID))
                    static_cast<ZTRACKLNKHM2*>(geom)->SetBaseForce(10.0f);
            }
        }
        DisplayCheat(this, "CHEAT: Megaforce", 2620);
    }
    else if (g_pSysInterface->m_actions->CheckAction("Nailgun", 0))
    {
        ZRagdollContainer* ragdolls = g_pSysInterface->m_renderer->GetRagdollContainer();
        if (ragdolls->GetNailgunValue() < 0.1f)
        {
            ragdolls->SetCheatValue(1, 1.0f);
            DisplayCheat(this, "CHEAT: Nailgun On", 2628);
        }
        else
        {
            ragdolls->SetCheatValue(1, 0.0f);
            DisplayCheat(this, "CHEAT: Nailgun Off", 2631);
        }
    }
    else if (g_pSysInterface->m_actions->CheckAction("Gravity", 0))
    {
        ZRagdollContainer* ragdolls = g_pSysInterface->m_renderer->GetRagdollContainer();
        if (ragdolls->GetGravityValue() > 0.1f)
        {
            DisplayCheat(this, "CHEAT: Gravity Off", 2639);
            ragdolls->SetCheatValue(2, 0.0f);
        }
        else
        {
            DisplayCheat(this, "CHEAT: Gravity On", 2642);
            ragdolls->SetCheatValue(2, 1500.0f);
        }
    }
    else if (g_pSysInterface->m_actions->CheckAction("LethalCharge", 0))
    {
        ZTRACKLNKHM2::s_bLethalChargeHit ^= true;
        if (ZTRACKLNKHM2::s_bLethalChargeHit)
            DisplayCheat(this, "CHEAT: Toggle Lethal Charge On", 2654);
        else
            DisplayCheat(this, "CHEAT: Toggle Lethal Charge Off", 2659);
    }
    else if (g_pSysInterface->m_actions->CheckActionCheat("HitmanAli", 0))
    {
        ZTRACKLNKHM2::s_bHitmanIsAli ^= true;
        if (ZTRACKLNKHM2::s_bHitmanIsAli)
            DisplayCheat(this, "CHEAT: Hitman Ali On", 2688);
        else
            DisplayCheat(this, "CHEAT: Hitman Ali Off", 2693);
    }
    else if (g_pSysInterface->m_actions->CheckAction("HitmanFullLife", 0))
    {
        m_hitPoints = m_maxHitPoints;
        DisplayCheat(this, "CHEAT: Hitman Full Heal", 2700);
    }
    else if (g_pSysInterface->m_actions->CheckAction("Bomb", 0))
    {
        ZTRACKLNKHM2::s_bHM2Bomb ^= true;
        if (ZTRACKLNKHM2::s_bHM2Bomb)
            DisplayCheat(this, "CHEAT: Bomb On", 2707);
        else
            DisplayCheat(this, "CHEAT: Bomb Off", 2709);
        SendCommand(this, REH2_REGISTER_MESSAGE("SetBomb", 2711),
            reinterpret_cast<void*>(ZTRACKLNKHM2::s_bHM2Bomb));
    }
    else if (g_pSysInterface->m_actions->CheckAction("Slomo", 0))
    {
        ZRagdollContainer* ragdolls = g_pSysInterface->m_renderer->GetRagdollContainer();
        if (ragdolls->GetTimeScale() > 0.5f)
        {
            DisplayCheat(this, "CHEAT: Slomo On", 2717);
            ragdolls->SetCheatValue(3, 0.1f);
        }
        else
        {
            DisplayCheat(this, "CHEAT: Slomo Off", 2720);
            ragdolls->SetCheatValue(3, 1.0f);
        }
    }
    else if (g_pSysInterface->m_actions->CheckActionCheat("EquipWeapons", 0))
    {
        AddItem("GunBeretta92Silenced");
        AddItem("AmmoPistol");
        AddItem("SmgMP5SD6");
        AddItem("AmmoSMG");
        DisplayCheat(this, "CHEAT: Equip Weapons", 2731);
    }
    m_unknown_0c96 = false;
}

void ZHITMAN2::CheckInsideWaterBox()
{
    if (!m_waterBox)
        return;

    float point[3];
    GetIKBonePos(HeadBoneIndex(), point);
    GetRootPoint(point);
    m_waterBox->GetLocalPoint(point);
    if (m_waterBox->CheckPointInsideBound(point))
    {
        if (!m_headSubmerged)
        {
            m_headSubmerged = true;
            m_submergedSince = g_pSysInterface->m_frameTime;
        }
        if (!m_fGodMode)
        {
            float elapsed = AsSeconds(g_pSysInterface->m_frameTime - m_submergedSince - TIMETYPE(4));
            if (elapsed > 1.5f)
            {
                TakeDamageBase(elapsed * 2.0f);
                m_submergedSince = g_pSysInterface->m_frameTime - TIMETYPE(4);
            }
        }
    }
    else
        m_headSubmerged = false;
}

void ZHITMAN2::AddAction(int action, unsigned int geom)
{
    ZItem* item = REH2_RESOLVE_ITEM(geom);
    ZItem* left = GetLHandItem();
    ZLnkAction* next;
    switch (action)
    {
    case HitmanAction::Poison:
        next = new ZHitmanActionPoison(HitmanAction::Poison, this, m_UbPoisonChampagne, geom);
        break;
    case HitmanAction::TriggerRemoteBomb:
        next = new ZHitmanActionTriggerRemoteBomb(HitmanAction::TriggerRemoteBomb, this,
            g_pSysInterface->m_engine->GeomRefToPtr(m_bomb), m_UbDetonnate);
        break;
    case HitmanAction::TakePicture:
        next = new ZHitmanActionTakePicture(HitmanAction::TakePicture, this, m_UbTakePicture);
        break;
    case HitmanAction::DestroyRightItem:
        next = new ZHitmanActionDestroyItem(HitmanAction::DestroyRightItem, this, GetRHandItem());
        break;
    case HitmanAction::DestroyLeftItem:
        next = new ZHitmanActionDestroyItem(HitmanAction::DestroyLeftItem, this, GetLHandItem());
        break;
    case HitmanAction::UpdateWeaponInfo:
        next = new ZHitmanActionUpdateWeaponInfo(HitmanAction::UpdateWeaponInfo);
        break;
    case HitmanAction::GuiAddItemInHands:
        next = new ZHitmanActionGuiAddItemInHands(HitmanAction::GuiAddItemInHands, this, item);
        break;
    case HitmanAction::GuiAddItemInInventory:
        next = new ZHitmanActionGuiAddItemInInventory(HitmanAction::GuiAddItemInInventory, item);
        break;
    case HitmanAction::GuiDropItem:
        next = new ZHitmanActionGuiDropItem(HitmanAction::GuiDropItem, item);
        break;
    case HitmanAction::GuiDropOnSwap:
        next = new ZHitmanActionGuiDropItem(HitmanAction::GuiDropOnSwap, item);
        break;
    case HandAction::GetRight:
        ZLNKWHANDS::AddAction(action, geom);
        AddActionToQueue(new ZHitmanActionGuiAddItemInHands(HitmanAction::GuiAddItemInHands, this, item));
        return;
    case HandAction::PutRight:
        AddActionToQueue(new ZHitmanActionGuiAddItemInInventory(HitmanAction::GuiAddItemInInventory, GetRHandItem()));
        ZLNKWHANDS::AddAction(action, geom);
        return;
    case HandAction::DropRight:
        AddActionToQueue(new ZHitmanActionGuiDropItem(HitmanAction::GuiDropItem, GetRHandItem()));
        ZLNKWHANDS::AddAction(action, geom);
        return;
    case HandAction::PickupRight:
        {
            ZGEOM* owner = item->GetItemOwner();
            if (owner && !item->GetItemOwner()->IsDerivedFrom(ZItemContainer::TypeID))
            {
                if (!owner->IsDerivedFrom(ZActor::TypeID) || static_cast<ZActor*>(owner)->GetActorState() != ZActor::Inactive)
                    return;
            }
            if (!(m_hm2Movement & HM2Crouch))
                ZLNKWHANDS::AddAction(action, geom);
            else
                ActionPickupItem(item, HandAction::PickupRight, this, GetRHand(), m_PickUpCrouch, true);
            AddActionToQueue(new ZHitmanActionGuiAddItemInHands(HitmanAction::GuiPickupItem, this, item));
            return;
        }
    case HandAction::PickupLeft:
        if (!(m_hm2Movement & HM2Crouch))
            ZLNKWHANDS::AddAction(action, geom);
        else
            ActionPickupItem(item, HandAction::PickupLeft, this, GetLHand(), m_PickUpCrouch, true);
        return;
    case HandAction::SwapItems:
        ZLNKWHANDS::AddAction(action, geom);
        if (left)
            AddActionToQueue(new ZHitmanActionGuiAddItemInHands(HitmanAction::GuiAddItemInHands, this, left));
        else
            AddActionToQueue(new ZHitmanActionGuiDropItem(HitmanAction::GuiDropOnSwap, GetRHandItem()));
        return;
    case HitmanAction::Punch:
        PunchAttack();
        return;
    default:
        ZLNKWHANDS::AddAction(action, geom);
        return;
    }
    AddActionToQueue(next);
}

ZLnkAction* ZHITMAN2::CreateLnkAction(unsigned int id)
{
    ZItemTemplate* leftInfo = 0;
    ZItem* item = GetLHandItem();
    if (item)
        leftInfo = item->GetItemTemplate();

    switch (id)
    {
    case HandAction::ReloadLeft:
        {
            if (g_pSysInterface->m_engine->IsLoading())
                return new ZHitmanActionReloadItem(HandAction::ReloadLeft, this, GetLHand(), 0);
            ZItemWeapon* right = GetRHandWeapon();
            ZItemWeapon* left = GetLHandWeapon();
            if (right && left)
            {
                AnimHeader* anim = FindBestAnim("UB_reload_Akimbo_left");
                return new ZHitmanActionReloadItem(HandAction::ReloadLeft, this, GetLHand(), anim);
            }
            break;
        }
    case HandAction::ReloadRight:
    case HitmanAction::ReloadItem:
        {
            if (g_pSysInterface->m_engine->IsLoading())
                return new ZHitmanActionReloadItem(HandAction::ReloadRight, this, GetRHand(), 0);
            ZItemWeapon* right = GetRHandWeapon();
            ZItemWeapon* left = GetLHandWeapon();
            if (right && left && (left->GetWeaponTemplate()->GetWeaponType() == ZItemTemplateWeapon::Pistol ||
                                  left->GetWeaponTemplate()->GetWeaponType() == ZItemTemplateWeapon::Revolver))
                return new ZHitmanActionReloadItem(HitmanAction::ReloadItem, this, GetRHand(), 0);
            if (right)
            {
                if (!strcmp("CloseCombatChloroform", objectName(right->GetWeaponTemplate())))
                    return new ZHitmanActionReloadItem(HitmanAction::ReloadItem, this, GetRHand(), 0);
                if (leftInfo)
                    return new ZHitmanActionReloadItem(HitmanAction::ReloadItem, this, GetRHand(), m_UBReloadGunOnehHand);
            }
            const char* name = ZHitmanActionReloadItem::GetAnimFor(objectName(right->GetItemTemplate()));
            AnimHeader* anim = FindBestAnim(name);
            return new ZHitmanActionReloadItem(HitmanAction::ReloadItem, this, GetRHand(), anim);
        }
    case HitmanAction::Strangulate:
        // Both factories construct the wire preparation action here.
        return new ZHitmanActionStrangulate(HitmanAction::ReadyWire, 0, this, 0,
            m_UBTightenCarrot.anim, m_Carrot, m_UBCarrotMiss);
    }
    return ZLNKWHANDS::CreateLnkAction(id);
}

static inline unsigned int AverageMagazine(ZItemWeapon* right, ZItemWeapon* left)
{
    unsigned int rounds = right->GetProjectilesInMagazine();
    rounds += left->GetProjectilesInMagazine();
    return rounds / 2;
}

static inline bool QueueHandAction(ZHITMAN2* player, int action)
{
    if (player->CheckActionQueue(action))
        return false;
    player->AddAction(action, 0);
    return true;
}

// The pickup path uses double constants for the pitch calculation.
template <class T>
static inline void SetWeaponSound(unsigned int ref, float delay, int line, T pitchRange)
{
    if (ref)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
        {
            sound->m_delay = delay;
            sound->SetPitch((int)((g_pSysInterface->FRand(
                REH2_SOURCE_FILE, line) - T(0.5)) * pitchRange));
        }
    }
}

static inline bool IsHardballer(ZItemTemplate* info)
{
    return !stricmp(objectName(info), "GunHardballer_PICKUP") ||
        !stricmp(objectName(info), "GunHardballerSilenced_PICKUP");
}

bool ZHITMAN2::EmptyRHand(bool allowChange)
{
    if (m_dualWeapon)
        return DualWeaponsUnEquip();
    ZItem* item = GetRHandItem();
    if (item)
    {
        if (item->GetItemTemplate()->GetItemHands() == IH_TWOHANDED && (IsDraggingBody() ? true : false))
            DragBody(0);
        if (item->GetItemTemplate()->GetItemSize() == ZItemTemplate::Small)
        {
            if (!QueueHandAction(this, HandAction::PutRight))
                return false;
        }
        else if (allowChange && !GetLHandItem() && item->IsDerivedFrom(ZItemWeapon::TypeID))
        {
            if (!QueueHandAction(this, HandAction::SwapItems))
                return false;
        }
        else
        {
            if (!QueueHandAction(this, HandAction::DropRight))
                return false;
        }
    }
    return true;
}

bool ZHITMAN2::EmptyLHand(bool allowChange)
{
    if (m_dualWeapon)
        return DualWeaponsUnEquip();
    ZItem* item = GetLHandItem();
    if (item)
    {
        if (IsDraggingBody() ? true : false)
            DragBody(0);
        if (item->GetItemTemplate()->GetItemSize() == ZItemTemplate::Small)
        {
            if (!QueueHandAction(this, HandAction::PutLeft))
                return false;
        }
        else if (allowChange && !GetRHandItem())
        {
            if (!QueueHandAction(this, HandAction::SwapItems))
                return false;
        }
        else
        {
            if (!QueueHandAction(this, HandAction::DropLeft))
                return false;
        }
    }
    return true;
}

int ZHITMAN2::ControlPickup(ZItem* item)
{
    if (CheckActionQueue(HandAction::PickupRight) || CheckActionQueue(HandAction::PickupLeft) || CheckActionQueue(HitmanAction::PickLock)
        || CheckActionQueue(HitmanAction::ChangeClothes) || CheckActionQueue(HitmanAction::Punch))
        return PickupNoQueue;
    ZItemTemplate* info = item->GetItemTemplate();
    if (item->IsDerivedFrom(ZItemWeapon::TypeID))
        m_spareAmmoDirty = true;
    unsigned int sound;
    if (!striwcmp(objectName(info), "*Gun*"))
        sound = PlayHMSound("*PickUpGun*");
    else if (!striwcmp(objectName(info), "*Rifle*"))
        sound = PlayHMSound("*PickUpRif*");
    else if (!striwcmp(objectName(info), "*Knife*"))
        sound = PlayHMSound("*PickUpKnife*");
    else if (!stricmp(objectName(info), "CloseCombatGolfClub"))
        sound = PlayHMSound("*PickUpKnife*");
    else if (!stricmp(objectName(info), "CloseCombatSword"))
        sound = PlayHMSound("*PickUpKnife*");
    else if (!stricmp(objectName(info), "CloseCombatScalpel"))
        sound = PlayHMSound("*PickUpKnife*");
    else
        sound = PlayHMSound("*PickUpItem*");
    SetWeaponSound(sound, 0.8f, 3246, 40.0);

    m_lastPickup = g_pSysInterface->m_frameTime;
    if (m_dualWeapon && !item->IsDerivedFrom(ZItemWeapon::TypeID))
    {
        DualWeaponsLeftHandItemPickupHack(item);
        SendCommand(m_levelControl, m_notifyPickupItem, item);
        return PickupNoQueue;
    }
    bool unequipped = DualWeaponsUnEquip();
    if (DualWeaponsPickup(item))
    {
        SendCommand(m_levelControl, m_notifyPickupItem, item);
        return PickupRightThenPut;
    }
    if (info->IsDerivedFrom(ZItemTemplateContainer::TypeID) && !stricmp(objectName(info), "Suitcase"))
    {
        m_suitcase = true;
        ZItemWeapon* weapon = GetRHandWeapon();
        if (weapon && weapon->GetWeaponTemplate()->HasSniperMode() && !CheckActionQueue(-1))
        {
            AddActionToQueue(new ZHitmanActionRetrieveSniper(HitmanAction::RetrieveSniper, this, m_pickUp[1],
                weapon, static_cast<ZItemContainer*>(item), 1));
            return PickupNoQueue;
        }
    }

    ZItem* right = GetRHandItem();
    ZItem* left = GetLHandItem();
    ZItemTemplate* rightInfo = 0;
    if (right)
        rightInfo = right->GetItemTemplate();
    if (left)
        left->GetItemTemplate();
    if (info->IsDerivedFrom(ZItemTemplateAmmo::TypeID))
    {
        AddAction(HandAction::PickupLeft, g_pSysInterface->m_engine->GeomPtrToRef(item));
        AddAction(HitmanAction::UpdateWeaponInfo, 0);
        AddAction(HitmanAction::GuiAddItemInInventory, g_pSysInterface->m_engine->GeomPtrToRef(item));
        return PickupNoQueue;
    }
    if (info->IsDerivedFrom(ZItemTemplateWeapon::TypeID))
    {
        if (!unequipped)
        {
            if (info->GetItemHands() == IH_TWOHANDED)
            {
                if (!EmptyRHand(false) || !EmptyLHand(false))
                    return PickupNoQueue;
            }
            else if (!EmptyRHand(true))
                return PickupNoQueue;
        }
        SendCommand(m_levelControl, m_notifyPickupItem, item);
        return PickupRight;
    }
    if (info->IsDerivedFrom(ZItemTemplate::TypeID))
    {
        if (info->GetItemHands() == IH_TWOHANDED)
        {
            if (!unequipped && (!EmptyRHand(false) || !EmptyLHand(false)))
                return PickupNoQueue;
            return PickupRight;
        }
        if (!unequipped && !EmptyLHand(true))
            return PickupNoQueue;
        if (info->GetItemSize() == ZItemTemplate::Large)
        {
            if (rightInfo && rightInfo->GetItemHands() == IH_TWOHANDED)
                EmptyRHand(false);
            return PickupLeft;
        }
        SendCommand(m_levelControl, m_notifyPickupItem, item);
        return PickupLeftThenPut;
    }
    if (!stricmp(objectName(info), "BombRemote"))
        m_bomb = 0;
    if (!item->IsDerivedFrom(ZItemWeapon::TypeID))
        return PickupLeftThenPut;
    if (!unequipped && !EmptyRHand(true))
        return PickupNoQueue;
    SendCommand(m_levelControl, m_notifyPickupItem, item);
    return PickupRight;
}

void ZHITMAN2::ControlDrop(ZItem* item)
{
    if (m_noDrop)
        return;
    m_recoilWeapon = 0;
    ZItemTemplate* info = 0;
    if (item)
    {
        info = item->GetItemTemplate();
        if (!MayDropItem(objectName(info)))
            return;
    }
    if (item && !stricmp(objectName(info), "Suitcase"))
    {
        EmptyRHand(false);
        AddAction(HandAction::SwapItems, 0);
        AddAction(HandAction::DropRight, 0);
    }
    else
        ZLNKWHANDS::ControlDrop(item);
    if (item && item->IsDerivedFrom(ZItem::TypeID))
    {
        info = item->GetItemTemplate();
        if (!striwcmp(objectName(info), "BombRemote*"))
            ArmBomb(item);
        else if (!stricmp(objectName(info), "Suitcase"))
            m_suitcase = false;
    }
}

bool ZHITMAN2::MayUseItem(const char* name)
{
    return strcmp(name, "GuidanceSystem") != 0;
}

bool ZHITMAN2::MayDropItem(const char* name)
{
    if (CheckActionQueue(HitmanAction::ReadyWire))
        return false;
    if (CheckActionQueue(HitmanAction::Strangulate))
        return false;
    if (m_wireActive)
        return false;
    if (CheckActionQueue(HitmanAction::Generic))
        return false;
    if (!name)
    {
        ZItem* item = GetRHandItem();
        if (item)
            name = objectName(item->GetItemTemplate());
        else
            return true;
    }
    if (!strcmp(name, "LockPick"))
        return false;
    if (!strcmp(name, "CloseCombatFiberWire"))
        return false;
    if (!strcmp(name, "BombRemoteControl"))
        return false;
    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR scene;
    global->GetVal("strCurrentScene", scene);
    if (!strcmp(name, "GpsTransmitterMicro"))
        return false;
    if (!strcmp(name, "FishFuguPoisonPiece"))
        return false;
    if (!strcmp(name, "GuidanceSystem"))
        return false;
    if (!strcmp(name, "HackingDevice"))
        return false;
    if (!strcmp(name, "Statue"))
        return false;
    if (!strcmp(name, "DollarBills"))
        return false;
    if (!strcmp(name, "KeyWarheads"))
        return false;
    if (!strcmp(name, "MapNukeLocation"))
        return false;
    if (!strcmp(scene, "C1-1") && !strcmp(name, "KeyRoom"))
        return false;
    if (m_noDrop)
        return false;
    return true;
}

void ZHITMAN2::ControlUseOneAlone(unsigned int ref)
{
    bool dual = DualWeaponsUnEquip();
    if (!ref)
        m_recoilWeapon = 0;
    if (DualWeaponEquip(ref, dual))
        return;

    ZItem* right;
    ZItem* left;
    ZItem* item = REH2_RESOLVE_ITEM(ref);
    right = GetRHandItem();
    left = GetLHandItem();
    ZItemTemplate* info = 0;
    if (item)
    {
        info = item->GetItemTemplate();
        if (item->IsDerivedFrom(ZItemWeapon::TypeID))
            m_spareAmmoDirty = true;
    }
    if (m_aim.IsEnabled())
        RemoveAimTarget(0.0f, 0);
    if (item)
    {
        if (!MayUseItem(objectName(info)))
            return;
        if (right)
        {
            ZItemTemplate* other = right->GetItemTemplate();
            if (!stricmp(objectName(info), "PillGlassPoison") &&
                (!stricmp(objectName(other), "DrinkingGlassChampagne") ||
                 !stricmp(objectName(other), "DrinkingGlassWater")))
            {
                unsigned int level = ReadSceneCom("LevelControl");
                SendCommand(level, REH2_REGISTER_MESSAGE("DrinkPoisoned", 3615),
                    reinterpret_cast<void*>(m_selfRef));
                AddActionToQueue(new ZHitmanActionPoison(HitmanAction::Poison, this, m_UbPoisonChampagne, ref));
                return;
            }
            if (!stricmp(objectName(info), "PillGlassPoison") &&
                !stricmp(objectName(other), "Sausages"))
            {
                unsigned int level = ReadSceneCom("LevelControl");
                SendCommand(level, REH2_REGISTER_MESSAGE("SausagePoisoned", 3626),
                    reinterpret_cast<void*>(m_selfRef));
                AddActionToQueue(new ZHitmanActionPoison(HitmanAction::Poison, this, m_UbPoisonChampagne, ref));
                return;
            }
            if (!stricmp(objectName(info), "PillGlassPoison") &&
                !stricmp(objectName(other), "Syringe"))
            {
                AddActionToQueue(new ZHitmanActionPoison(HitmanAction::Poison, this, m_UbPoisonChampagne, ref));
                m_poison = true;
                return;
            }
        }
        if (info->IsDerivedFrom(ZItemTemplateContainer::TypeID) && !stricmp(objectName(info), "Suitcase"))
        {
            ZItemContainer* container = static_cast<ZItemContainer*>(item);
            REFTAB* items = container->GetContainedItems();
            if (items)
            {
                RefRun it;
                items->RunInitNxtRef(&it);
                for (unsigned int entry = items->RunNxtRef(&it); it._RunPtr; entry = items->RunNxtRef(&it))
                {
                    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(entry);
                    if (geom && geom->IsDerivedFrom(ZItemWeapon::TypeID) &&
                        static_cast<ZItemWeapon*>(geom)->GetWeaponTemplate()->HasSniperMode())
                    {
                        AddActionToQueue(new ZHitmanActionRetrieveSniper(HitmanAction::RetrieveSniper, this, m_dropItem[1],
                            static_cast<ZItem*>(geom), container, 0));
                        return;
                    }
                }
            }
        }
        if (!strcmp(objectName(info), "NightvisionGoggles"))
        {
            ToggleNightvisionGoggles();
            return;
        }
        if (left)
        {
            if (!stricmp(objectName(left->GetItemTemplate()), "suitcase"))
            {
                if (item == left)
                    return;
                if (info->GetItemHands() == IH_TWOHANDED)
                {
                    if (!QueueHandAction(this, HandAction::DropLeft))
                        return;
                    if (CheckActionQueue(HandAction::GetRight))
                        return;
                    if (EmptyRHand(false))
                        AddAction(HandAction::GetRight, ref);
                }
                else if (info->IsDerivedFrom(ZItemTemplateWeapon::TypeID) && EmptyRHand(false) && !CheckActionQueue(HandAction::GetRight))
                    AddAction(HandAction::GetRight, ref);
                return;
            }
        }
        if (bool(IsDraggingBody()) && info->GetItemHands() == IH_TWOHANDED)
            DragBody(0);
    }
    if (!item)
    {
        if (!right && left)
        {
            QueueHandAction(this, HandAction::SwapItems);
            return;
        }
    }
    else
    {
        if (item == right)
            return;
        if (item == left)
        {
            if (EmptyRHand(true))
                QueueHandAction(this, HandAction::SwapItems);
            return;
        }
    }

    unsigned int sound = 0;
    float delay = 100.0f;
    if (!dual)
    {
        if (right)
        {
            if (right->GetItemTemplate()->GetItemSize() == ZItemTemplate::Small)
            {
                if (InventorySearch::IsSmg(right) && IsSmgInInventory())
                {
                    if (!QueueHandAction(this, HandAction::DropRight))
                        return;
                }
                else
                {
                    if (!QueueHandAction(this, HandAction::PutRight))
                        return;
                    if (!striwcmp(objectName(right->GetItemTemplate()), "*Knife*"))
                        sound = PlayHMSound("*Knife_Holster*");
                    else
                        sound = PlayHMSound("*Gun_Holster*");
                }
            }
            else if (right->GetItemTemplate()->GetItemHands() == IH_TWOHANDED)
            {
                if (!left && right->IsDerivedFrom(ZItemWeapon::TypeID) &&
                    (!item || item->GetItemTemplate()->GetItemHands() != IH_TWOHANDED))
                {
                    if (!QueueHandAction(this, HandAction::SwapItems))
                        return;
                }
                else if (!QueueHandAction(this, HandAction::DropRight))
                    return;
            }
            else if (!QueueHandAction(this, HandAction::DropRight))
                return;
        }
        if (item && info->GetItemHands() == IH_TWOHANDED && left)
        {
            if (left->GetItemTemplate()->GetItemSize() == ZItemTemplate::Small)
            {
                if (!QueueHandAction(this, HandAction::PutLeft))
                    return;
                if (!striwcmp(objectName(left->GetItemTemplate()), "*Knife*"))
                    sound = PlayHMSound("*Knife_Holster*");
                else
                    sound = PlayHMSound("*Gun_Holster*");
            }
            else if (left->GetItemTemplate()->GetItemHands() == IH_TWOHANDED)
            {
                if (!QueueHandAction(this, HandAction::DropLeft))
                    return;
            }
            else if (!QueueHandAction(this, HandAction::DropLeft))
                return;
        }
        SetWeaponSound(sound, 0.1f, 3868, 40.0f);
    }
    if (ref)
    {
        if (CheckActionQueue(HandAction::GetRight))
            return;
        AddAction(HandAction::GetRight, ref);
        if (item)
        {
            SendCommand(m_levelControl, m_notifyUseItem, item);
        }
        if (sound)
            delay = 600.0f;
        if (!striwcmp(objectName(item->GetItemTemplate()), "*Knife*"))
            sound = PlayHMSound("*Knife_Pull*");
        else
            sound = PlayHMSound("*Gun_Pull*");
        SetWeaponSound(sound, delay * 0.001f, 3897, 40.0f);
    }
    if (info && !stricmp(objectName(info), "CloseCombatChloroform"))
        AddActionToQueue(new ZHitmanActionGeneric(HitmanAction::Generic, this, m_UBTightenChloroform, 92.0f, 0, this, false));
}

bool ZHITMAN2::DualWeaponEquip(unsigned int ref, bool handsFree)
{
    if (!ref || CheckActionQueue(HandAction::GetRight) || CheckActionQueue(HandAction::GetLeft))
        return false;
    ZItemWeapon* weapon = static_cast<ZItemWeapon*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (!weapon || !weapon->IsDerivedFrom(ZItemWeapon::TypeID))
        return false;
    ZItemTemplateWeapon* info = weapon->GetWeaponTemplate();
    if (!IsHardballer(info))
        return false;
    if (!handsFree)
        DualWeaponsFreeHands();
    ZGROUP* group = WeaponsGroup();
    if (!group)
        return false;
    const char* name;
    if (!stricmp(objectName(info), "GunHardballer_PICKUP"))
        name = "GunHardballer";
    else if (!stricmp(objectName(info), "GunHardballerSilenced_PICKUP"))
        name = "GunHardballerSilenced";
    else
        return false;
    ZItemTemplateWeapon* source = static_cast<ZItemTemplateWeapon*>(group->FindGeom(name, 0));
    if (!source || !source->IsDerivedFrom(ZItemTemplateWeapon::TypeID))
        return false;
    if (IsDraggingBody() ? true : false)
        DragBody(0);
    m_dualWeapon = weapon;
    ZItemWeapon* right = static_cast<ZItemWeapon*>(source->CreateItem(g_pSysInterface->m_engine->m_pRoot));
    ZItemWeapon* left = static_cast<ZItemWeapon*>(source->CreateItem(g_pSysInterface->m_engine->m_pRoot));
    right->SetState(IS_HIDE, 0);
    left->SetState(IS_HIDE, 0);
    right->SetItemOwner(g_pSysInterface->m_engine->GeomPtrToRef(this), static_cast<ZGROUP*>(Parent()), false);
    left->SetItemOwner(g_pSysInterface->m_engine->GeomPtrToRef(this), static_cast<ZGROUP*>(Parent()), false);
    AddAction(HandAction::GetRight, g_pSysInterface->m_engine->GeomPtrToRef(right));
    AddAction(HandAction::GetLeft, g_pSysInterface->m_engine->GeomPtrToRef(left));
    SetWeaponSound(PlayHMSound("*Gun_Pull*"), 0.2f, 3992, 40.0f);
    SetWeaponSound(PlayHMSound("*Gun_Pull*"), 0.6f, 4003, 40.0f);
    CGuiMain* gui = GetGuiMain();
    if (gui)
        gui->EquippingDualWeapon(right);
    int rounds = weapon->GetProjectilesInMagazine();
    right->SetProjectilesInMagazine(rounds);
    left->SetProjectilesInMagazine(rounds);
    right->SetBulletInChamber(weapon->GetBulletInChamber());
    left->SetBulletInChamber(weapon->GetBulletInChamber());
    UpdateWeaponInfo(right);
    return true;
}

bool ZHITMAN2::DualWeaponsUnEquip()
{
    if (!m_dualWeapon || CheckActionQueue(-1))
        return false;
    ZItemWeapon* right = static_cast<ZItemWeapon*>(GetRHandItem());
    ZItemWeapon* left = static_cast<ZItemWeapon*>(GetLHandItem());
    if (!right || !left)
        return false;
    m_dualWeapon->SetProjectilesInMagazine(AverageMagazine(right, left));
    m_dualWeapon->SetBulletInChamber(right->GetBulletInChamber());
    m_dualWeapon = 0;
    AddAction(HandAction::PutRight, 0);
    AddAction(HandAction::PutLeft, 0);
    AddActionToQueue(new ZHitmanActionDestroyItem(HitmanAction::DestroyRightItem, this, right));
    AddActionToQueue(new ZHitmanActionDestroyItem(HitmanAction::DestroyLeftItem, this, left));
    SetWeaponSound(PlayHMSound("*Gun_Holster*"), 0.3f, 4092, 40.0f);
    SetWeaponSound(PlayHMSound("*Gun_Holster*"), 0.8f, 4103, 40.0f);
    CGuiMain* gui = GetGuiMain();
    if (gui)
        gui->UnEquippingDualWeapon(right);
    return true;
}

ZItemWeapon* ZHITMAN2::DualWeaponsUnEquipFast()
{
    if (!m_dualWeapon || CheckActionQueue(-1))
        return 0;
    ZItemWeapon* right = static_cast<ZItemWeapon*>(GetRHandItem());
    ZItemWeapon* left = static_cast<ZItemWeapon*>(GetLHandItem());
    if (!right || !left)
        return 0;
    m_dualWeapon->SetProjectilesInMagazine(AverageMagazine(right, left));
    m_dualWeapon->SetBulletInChamber(right->GetBulletInChamber());
    ZItemWeapon* weapon = m_dualWeapon;
    m_dualWeapon = 0;
    ForceRHandItem(0, true);
    ForceLHandItem(0, true);
    right->SetItemOwner(0, g_pSysInterface->m_engine->m_pRoot, true);
    left->SetItemOwner(0, g_pSysInterface->m_engine->m_pRoot, true);
    delete right;
    delete left;
    // Both targets pass the old right-hand pointer to the GUI after deletion.
    CGuiMain* gui = GetGuiMain();
    if (gui)
        gui->UnEquippingDualWeapon(right);
    return weapon;
}

bool ZHITMAN2::DualWeaponsPickup(ZGEOM* geom)
{
    if (!geom)
        return false;
    if (CheckActionQueue(-1))
        return false;
    if (!geom->IsDerivedFrom(ZItemWeapon::TypeID))
        return false;
    if (!IsHardballer(static_cast<ZItemWeapon*>(geom)->GetWeaponTemplate()))
        return false;
    ZItem* right = GetRHandItem();
    ZItem* left = GetLHandItem();
    if (right)
    {
        if (left)
        {
            if (left->GetItemTemplate()->GetItemSize() == ZItemTemplate::Large)
            {
                if (!QueueHandAction(this, HandAction::DropLeft))
                    return false;
            }
            else
            {
                if (!QueueHandAction(this, HandAction::PutLeft))
                    return false;
            }
        }
        ZItemTemplate* info = right->GetItemTemplate();
        if (info->GetItemHands() == IH_TWOHANDED && info->GetItemSize() == ZItemTemplate::Large &&
            !right->IsDerivedFrom(ZItemWeapon::TypeID))
        {
            if (!CheckActionQueue(HandAction::DropRight))
                AddAction(HandAction::DropRight, 0);
        }
        else
        {
            if (!QueueHandAction(this, HandAction::SwapItems))
                return false;
        }
    }
    return true;
}

void ZHITMAN2::DualWeaponsFreeHands()
{
    GetRHandItem();
    GetLHandItem();
    EmptyRHand(false);
    EmptyLHand(false);
}

bool ZHITMAN2::DualWeaponsDrop()
{
    if (!m_dualWeapon)
        return false;
    if (!CheckActionQueue(-1))
    {
        ZItemWeapon* right = static_cast<ZItemWeapon*>(GetRHandItem());
        ZItemWeapon* left = static_cast<ZItemWeapon*>(GetLHandItem());
        ZItemWeapon* weapon = m_dualWeapon;
        m_dualWeapon->SetProjectilesInMagazine(AverageMagazine(right, left));
        AddActionToQueue(new ZHitmanActionDestroyItem(HitmanAction::DestroyRightItem, this, right));
        AddActionToQueue(new ZHitmanActionDestroyItem(HitmanAction::DestroyLeftItem, this, left));
        CGuiMain* gui = GetGuiMain();
        if (gui)
            gui->ActionDroppedItem(weapon);
        ForceRHandItem(weapon, true);
        AddAction(HandAction::DropRight, 0);
        m_dualWeapon = 0;
    }
    return true;
}

void ZHITMAN2::DualWeaponsDropFromInventory(unsigned int ref)
{
    if (ref)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (geom && geom->IsDerivedFrom(ZItem::TypeID) && IsHardballer(static_cast<ZItem*>(geom)->GetItemTemplate()))
        {
            if (!CheckActionQueue(HandAction::GetRight) && !CheckActionQueue(HandAction::DropRight))
            {
                AddAction(HandAction::GetRight, ref);
                AddAction(HandAction::DropRight, 0);
            }
        }
    }
}

void ZHITMAN2::DualWeaponsLeftHandItemPickupHack(ZItem* item)
{
    if (m_dualWeapon)
    {
        if (item->GetItemTemplate()->GetItemSize() == ZItemTemplate::Large)
            DualWeaponsUnEquip();
        else
        {
            item->FreeEvent("QRigidBody");
            item->SetState(IS_HIDE, 0);
            item->SetItemOwner(g_pSysInterface->m_engine->GeomPtrToRef(this), 0, true);
        }
    }
}

void ZHITMAN2::UpdateDefaultAction(CAction* action)
{
    unsigned int ui = ReadSceneCom("CUI");
    bool changed;
    if (action != m_defaultAction)
        changed = true;
    else if (action)
    {
        if (stricmp(action->GetName(), m_actionName))
            changed = true;
        else
            changed = false;
    }
    else if (!m_actionName.Length())
        changed = true;
    else
        changed = false;
    if (changed)
    {
        CCom data;
        if (action && action->GetName())
        {
            data.SetVal("strActionName", action->GetName());
            data.SetVal("rNotifyGeom", int(m_selfRef), CCOM_TYPE_REF);
            data.SetVal("pData", reinterpret_cast<const char*>(action), CCOM_TYPE_PTR);
            data.SetVal("msgMessage", int(m_activateObject), CCOM_TYPE_ZMSG);
            data.SetVal("lPrio", action->GetPriority(), CCOM_TYPE_INT32);
            data.SetVal("lType", int(action->GetType()), CCOM_TYPE_INT32);
            m_actionName = action->GetName();
            SendCommand(ui, REH2_REGISTER_MESSAGE("MSG_ADDACTION", 4407), &data);
        }
        else
            m_actionName = "";
    }
    m_defaultAction = action;
}

void ZHITMAN2::ResetAllAnimBones()
{
    ZPlayer::ResetAllAnimBones();
}

void ZHITMAN2::UpdateHeadDirection(ZGEOM* target)
{
    REF ref = ReadSceneCom("MainCamera");
    ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (camera && !GetMovement(m_activeMovement)->DisableHeadDirection() && !UseMovementAnimation())
    {
        float direction[3];
        vset(direction, 0.0f, 0.0f, 10000.0f);
        float position[3], matrix[9];
        ZGEOM* const& active = camera;
        active->GetRootPoint(direction);
        GetRootTM(matrix, position);
        vsub(direction, position);
        vnorm(direction);
        float* head = m_headDirection;
        if (head[0] == 0.0f && head[1] == 0.0f && head[2] == 0.0f)
            vcpy(head, direction);
        float step = g_pSysInterface->m_frameDelta * 60.0f * (10.0f * 3.14159265f / 180.0f);
        float angle = ACOS(vdot(direction, head));
        if (!m_turningHead && angle > 30.0f * (3.14159265f / 180.0f))
            m_turningHead = true;
        if (m_turningHead)
        {
            if (!vangpul(head, head, direction, step))
                m_lastHeadTurn = g_pSysInterface->m_frameTime;
            if (g_pSysInterface->m_frameTime - m_lastHeadTurn > TIMETYPE(1))
            {
                RemoveHeadTarget();
                m_turningHead = false;
            }
            else
            {
                vmtmul(direction, m_headDirection, matrix);
                vscalar(direction, 1000.0f);
                SetHeadTarget(matrix, direction);
            }
        }
    }
    else
    {
        RemoveHeadTarget();
        m_headDirection[0] = m_headDirection[1] = m_headDirection[2] = 0.0f;
        m_lastHeadTurn = TIMETYPE();
        m_turningHead = false;
    }
}

inline float ZHITMAN2::RelativeHeight(ZGEOM* target) const
{
    float point[3];
    vzero(point);
    target->GetRootPoint(point);
    GetLocalPoint(point);
    return point[1];
}

bool ZHITMAN2::CanChangeClothes(ZGEOM* target) const
{
    if (!target)
        return false;
    if (RelativeHeight(target) > 200.0f)
        return false;
    if (IsDraggingBody())
        return false;
    if (CheckActionQueue(HitmanAction::ChangeClothes))
        return false;
    if (m_currentSkin && target->IsDerivedFrom(ZTRACKLNKHM2::TypeID))
    {
        REF ref = static_cast<ZTRACKLNKHM2*>(target)->GetHitmanAs();
        ZGEOM* skin = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (skin && (skin == m_currentSkin || !strcmp(objectName(skin), objectName(m_currentSkin))))
            return false;
    }
    return true;
}

bool ZHITMAN2::CanDragBody(ZGEOM* body) const
{
    if (m_dragDisabled)
        return false;
    if (!body)
        return false;
    if (GetOwnerMoveSpeed() != 0.0f)
        return false;
    if (IsDraggingBody())
        return false;
    if (RelativeHeight(body) > 200.0f)
        return false;
    return true;
}

static inline bool MatchesDragItem(ZItem* item, const char* name)
{
    if (!item)
        return false;
    ZItemTemplate* info = item->GetItemTemplate();
    return info && !strcmp(objectName(info), name);
}

void ZHITMAN2::DragBody(ZGEOM* body)
{
    if (m_modes[0] == FirstPerson && !IsDraggingBody() && body)
        m_wasFirstPersonB = true;
    if (body)
        PushControlMode(ThirdPerson);
    else if (IsDraggingBody())
        PopControlMode();
    if (body)
    {
        if (MatchesDragItem(GetLHandItem(), "Suitcase") && !EmptyLHand(false))
            return;
        if (MatchesDragItem(GetRHandItem(), "CrateGrocery") && !EmptyRHand(false))
            return;
    }
    ZPlayer::DragBody(body);
}

unsigned int ZHITMAN2::IsItemInInventory(char* name, bool byTemplate) const
{
    REFTAB* inventory;
    const_cast<ZHITMAN2*>(this)->SendCommand(m_getInventory, &inventory, 0);
    return InventorySearch::Find<REF>(inventory, name, byTemplate);
}

bool ZHITMAN2::IsSmgInInventory()
{
    REFTAB* inventory;
    SendCommand(this, m_getInventory, &inventory);
    int count = 0;
    if (inventory)
    {
        RefRun it;
        REH2_FOR_EACH_REF(inventory, it, ref)
        {
            ZItem* item = REH2_RESOLVE_ITEM(ref);
            if (item->IsDerivedFrom(ZItemWeapon::TypeID) && InventorySearch::IsSmg(item))
            {
                if (++count > 1)
                    return true;
            }
        }
    }
    return false;
}

void ZHITMAN2::ActionChangeSuit(ZGEOM* bundle, ZGEOM* skin)
{
    AddActionToQueue(new ZHitmanActionChangeClothes(HitmanAction::ChangeClothes, bundle, skin, this, m_ChangeClothes));
}

inline void ZHITMAN2::SetTieAttached(bool attach)
{
    if (!stricmp(objectName(m_currentSkin), "Hitman2") && m_tie)
    {
        if (attach)
            AttachBaseGeomToBone(m_tie->m_pBaseGeom, BoneId::SPINE_1, 0, 0);
        else
            DetachBaseGeomFromBone(m_tie->m_pBaseGeom, BoneId::SPINE_1);
    }
}

void ZHITMAN2::QueryChangeSuitPostFrame()
{
    if (m_pendingSkin)
    {
        SendCommand(m_levelControl, m_notifySuit, const_cast<char*>(objectName(m_pendingSkin)));
        SetTieAttached(false);
        ChangeMesh(static_cast<ZGROUP*>(m_pendingSkin));
        m_currentSkin = m_pendingSkin;
        SetTieAttached(true);
        m_pendingSkin = 0;
        EnableControls();
        RequestWeaponsAllowed(4699);
    }
}

// SLUS 0x15be20. The group lookup is absent from the retail player.
inline void ZHITMAN2::SetHitmanAsClothes(const char* name)
{
    REF ref = ReadSceneCom("HitmanAsGroup");
    ZGEOM* group = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (group && group->IsDerivedFrom(ZGROUP::TypeID))
    {
        ZGEOM* skin = static_cast<ZGROUP*>(group)->FindGeom(name, 0);
        if (skin)
            SetPendingSkin(skin);
    }
}

void ZHITMAN2::ActionTakeSuit(ZGEOM* skin)
{
    AddActionToQueue(new ZHitmanActionTakeSuit(HitmanAction::TakeSuit, skin, this, m_ChangeClothes));
}

inline bool ZHITMAN2::IsAllowedWeapon(ZItemWeapon* weapon)
{
    if (m_allowedWeapons)
    {
        RefRun run;
        REH2_FOR_EACH_REF(m_allowedWeapons, run, ref)
        {
            ZGEOM* info = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (info == weapon->GetWeaponTemplate())
                return true;
        }
    }
    return false;
}

bool ZHITMAN2::MayCarryWeapon()
{
    if (m_allowedWeapons)
        return m_allowedWeapons->Count() != 0;
    return false;
}

bool ZHITMAN2::IsOnLadder()
{
    if (m_guide && m_guide->m_onLadder)
        return true;
    return false;
}

bool ZHITMAN2::IsOnGuide()
{
    return m_guide && m_guide->m_guide;
}

bool ZHITMAN2::IsWeaponsAllowed()
{
    ZItemWeapon* right = GetRHandWeapon();
    ZItemWeapon* left = GetLHandWeapon();
    if ((!right && !left) || !m_allowedWeapons)
        return true;
    if (right && !IsAllowedWeapon(right))
        return false;
    if (left && !IsAllowedWeapon(left))
        return false;
    return true;
}

static inline int GetSceneInteger(const char* name)
{
    CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
    int value = 0;
    scene->GetVal(name, &value);
    return value;
}

#include "engine/geomsextend/hitinfo.h"

void ZHITMAN2::OnProjectileHit(SHitInfo* info)
{
    if (m_flags & MoveDead)
        return;
    if (GetSceneInteger("lethed") == Difficulty::Easy && m_mapMode)
        return;
    ZGEOM* source = g_pSysInterface->m_engine->GeomRefToPtr(info->source);
    if (!source || source == this)
        return;
    ZItemWeapon* item = static_cast<ZItemWeapon*>(
        g_pSysInterface->m_engine->GeomRefToPtr(info->item));
    if (!item)
        return;
    ZItemTemplateWeapon* weapon = item->GetWeaponTemplate();
    if (!weapon)
        return;
    float origin[3] = {0, 0, 0};
    float point[3] = {0, 0, 0};
    source->GetRootPoint(origin);
    GetRootPoint(point);
    float distance = vdist(origin, point);
    int damage = int(weapon->CalcDamage(item, distance));
    TakeDamage(damage, info->collision->cp, info->collision->ln, 0);
}

void ZHITMAN2::OnDamageNotifyRef()
{
    if (m_damageNotify)
        SendCommand(m_damageNotify, m_damageMsg, 0);
}

void ZHITMAN2::TakeDamage(float damage, float* point, float* direction, unsigned int part)
{
    if (GetDialog())
        SendCommand(m_dialogRef, REH2_REGISTER_MESSAGE("Msg_OsdCancel", 4918), 0);
    SendCommand(GetSceneInteger("LevelControl"), REH2_REGISTER_MESSAGE("ToggleMap", 4920), (void*)-1);
    if (m_sneak)
    {
        m_sneak = false;
        m_flags &= ~MoveSneak;
    }
    if (m_flags & MoveDragBody)
        DragBody(0);

    SIKBoneCollision bone;
    if (!part)
        bone = GetBoneCollision(point, direction);
    else
    {
        bone.bodyPart = part;
        bone.positive = true;
    }
    const char* name = GetAnimNameFromCollision(&bone, false, 0);
    SetHitAnimation(name);
    if (m_difficulty == Difficulty::Easy &&
        (bone.bodyPart == BodyPart::Head || bone.bodyPart == BodyPart::Face))
        bone.bodyPart = BodyPart::Torso;
    if (bone.bodyPart == BodyPart::Head || bone.bodyPart == BodyPart::Face)
        g_pSysInput->StartGCEffect(0, m_hitEffect);
    else
        g_pSysInput->StartGCEffect(0, m_punchEffect);
    TakeDamageBase(GetDamageMultForBone(bone.bodyPart) * damage);
}

void ZHITMAN2::TakeDamageBase(float damage)
{
    if (!m_fGodMode)
    {
        m_hitPoints -= damage;
        OnDamageNotifyRef();
    }
    CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
    int osd = 0;
    scene->GetVal("rOSD", &osd);
    SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_SETHITPOINTS", 4997),
        (void*)int(100.0f / m_maxHitPoints * m_hitPoints));
    if (m_hitPoints <= 0.0f)
        Die(true);
    else
    {
        PlayHMSound("*Hitman_Pain*");
        if (m_hitAnimation && (g_pSysInterface->m_frameTime - m_lastHit).secs > 512)
        {
            m_lastHit = g_pSysInterface->m_frameTime;
            ActivateAnim(m_hitAnimation, ZBoneAnim::StartNow);
        }
    }
}

const char* ZHITMAN2::GetAnimNameFromCollision(SIKBoneCollision* collision, bool, int)
{
    return CollisionAnimation(collision);
}

void ZHITMAN2::UpdateHitmanActions()
{
    if (m_lock && m_updateLock)
    {
        switch (m_lockMode)
        {
        case 1:
            AddActionToQueue(new ZHitmanActionPickLock(HitmanAction::PickLock, this, m_lock, m_PickLockLoop, 1));
            m_lockMode = 0;
            break;
        case 2:
            AddActionToQueue(new ZHitmanActionPickLock(HitmanAction::PickLock, this, m_lock, m_PickLockStop, 2));
            m_updateLock = false;
            m_lockMode = 0;
            break;
        }
    }
    if (g_pSysInterface->m_sound && m_breathPeriod)
    {
        if (!m_breathTime.secs)
            m_breathTime = g_pSysInterface->m_frameTime;
        else if (g_pSysInterface->m_frameTime > m_breathTime + m_breathPeriod)
        {
            if (m_inhale)
            {
                g_pSysInterface->m_engine->m_pRoot->AddSound2d(
                    g_pSysInterface->m_sound->FindInSoundSet(GetSoundSet(), "*HM_BreathInHale*"));
                m_inhale = false;
            }
            else
            {
                g_pSysInterface->m_engine->m_pRoot->AddSound2d(
                    g_pSysInterface->m_sound->FindInSoundSet(GetSoundSet(), "*HM_BreathExHale*"));
                m_inhale = true;
            }
            m_breathTime = TIMETYPE();
        }
    }
}

void ZHITMAN2::Stab(ZItem*)
{
    AnimHeader* cut = m_CutThroat;
    AnimHeader* stab = m_Stabbing;
    if (!CheckActionQueue(-1))
    {
        if (m_modes[0] == FirstPerson)
            stab = m_UBStabKnife1P;
        AddActionToQueue(new ZHitmanActionStab(HitmanAction::Stab, m_stabSequence++, this,
            static_cast<ZLNKWHANDS*>(g_pSysInterface->m_engine->GeomRefToPtr(m_nearestEnemy)), stab, cut));
    }
}

void ZHITMAN2::ActionPlaceItem(ZItemContainer* container)
{
    if (!CheckActionQueue(HitmanAction::PlaceItem))
        AddActionToQueue(new ZHitmanActionPlaceItem(HitmanAction::PlaceItem, this, GetRHand(), m_pickUp[1], container));
}

void ZHITMAN2::ChargeHitEnd()
{
    m_flags &= ~MoveKillAction;
    m_fireLatched = false;
    m_flagA = true;
}

bool ZHITMAN2::ChargetHitAxeActivate()
{
    if (CheckActionQueue(-1))
        return false;
    AddActionToQueue(new ZHitmanActionChargeHitAxe(HitmanAction::ChargeHit, this,
        m_UbTightenAxe, m_UbSwingAxe, m_UBMissAxe));
    return true;
}

bool ZHITMAN2::ChargetHitClubActivate()
{
    if (CheckActionQueue(-1))
        return false;
    AnimHeader* swing = m_UbSwingClub;
    if (m_nearestEnemy)
    {
        ZGEOM* enemy = g_pSysInterface->m_engine->GeomRefToPtr(m_nearestEnemy);
        if (enemy && IsNearestEnemyHeadLocationLow(enemy))
            swing = m_UBSwingClubLow;
    }
    AddActionToQueue(new ZHitmanActionChargeHitClub(HitmanAction::ChargeHit, this,
        m_UbTightenClub, swing, m_UBMissClub));
    return true;
}

// Both versions use the axe action here. The sword and axe callers
// have distinct entry points and allocation unwind records on Windows.
bool ZHITMAN2::ChargeHitSwordActivate()
{
    if (CheckActionQueue(-1))
        return false;
    AddActionToQueue(new ZHitmanActionChargeHitAxe(HitmanAction::ChargeHit, this,
        m_UbTightenAxe, m_UbSwingAxe, m_UBMissAxe));
    return true;
}

bool ZHITMAN2::IsNearestEnemyHeadLocationLow(ZGEOM* enemy)
{
    if (enemy && enemy->IsDerivedFrom(ZLNKWHANDS::TypeID))
    {
        float head[3], other[3], delta[3];
        GetIKBonePos(HeadBoneIndex(), head);
        GetRootPoint(head);
        ZIKLNKOBJ* target = static_cast<ZIKLNKOBJ*>(enemy);
        target->GetIKBonePos(HeadBoneIndex(), other);
        target->GetRootPoint(other);
        vsub(delta, head, other);
        if (delta[1] > 60.0f)
            return true;
    }
    return false;
}

bool ZHITMAN2::StrangulateActivateWire()
{
    ZItem* item = GetRHandItem();
    if (item->IsDerivedFrom(ZItemWeapon::TypeID) &&
        static_cast<ZItemWeapon*>(item)->GetWeaponTemplate()->GetWeaponType() == ZItemTemplateWeapon::Piano)
    {
        if (bool(IsDraggingBody()))
            DragBody(0);
        AnimHeader* tighten = g_pSysInterface->FRand(REH2_SOURCE_FILE, 5275) > 0.5f ?
            m_UBTightenCarrot.anim : m_UbTightenCarrot01;
        if (!CheckActionQueue(-1))
        {
            AddActionToQueue(new ZHitmanActionStrangulate(HitmanAction::ReadyWire, 0, this, 0,
                tighten, m_Carrot, m_UBCarrotMiss));
            return true;
        }
    }
    return false;
}

void ZHITMAN2::StrangulateNearestEnemy()
{
    m_flagA = false;
    ZIKLNKOBJ* enemy = static_cast<ZIKLNKOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_nearestEnemy));
    if (enemy)
    {
        if (!striwcmp(objectName(enemy->Parent()), "Pig_Bip*"))
            enemy = 0;
        else
        {
            float baseMatrix[9], basePoint[3], matrix[9], position[3];
            ZBaseGeom* geom = enemy->m_pBaseGeom;
            geom->GetRootTM(baseMatrix, basePoint);
            enemy->GetRootTM(matrix, position);
            if (vdist(basePoint, position) > 10.0f)
                enemy = 0;
        }
    }
    if (!CheckActionQueue(-1))
    {
        AnimHeader* anim = actorNameMatches(enemy, "ScareCrow") ? m_StrangleScareCrow : m_Carrot;
        AddActionToQueue(new ZHitmanActionStrangulate(HitmanAction::Strangulate, 1, this, enemy,
            m_UBTightenCarrot.anim, anim, m_UBCarrotMiss));
        m_flags |= MoveKillAction;
    }
}

// SLUS 0x15d390. The actor type is inferred from the class test.
inline ZActor* ZHITMAN2::GetNearestEnemy() const
{
    ZGEOM* enemy = g_pSysInterface->m_engine->GeomRefToPtr(m_nearestEnemy);
    if (enemy && enemy->IsDerivedFrom(ZActor::TypeID))
        return static_cast<ZActor*>(enemy);
    return 0;
}

void ZHITMAN2::StrangulateEnd()
{
    m_flags &= ~MoveKillAction;
    m_wireActive = false;
    m_pianoWire = true;
    m_fireLatched = false;
    m_flagA = true;
    m_wireReleasePending = false;
    m_wireReady = false;
    RemovePianoWire();
}

void ZHITMAN2::RemovePianoWire()
{
    if (m_pianoWire)
    {
        m_pianoWire = false;
        m_wireActive = false;
        m_wireReleasePending = false;
        m_wireReady = false;
        ZItem* item = GetRHandItem();
        if (item && item->IsDerivedFrom(ZItemWeapon::TypeID) &&
            static_cast<ZItemWeapon*>(item)->GetWeaponTemplate()->GetWeaponType() == ZItemTemplateWeapon::Piano)
            SendCommandRecursive(g_pSysInterface->m_engine->GeomPtrToRef(item),
                REH2_REGISTER_MESSAGE("MSG_DEACTIVATEPIANOWIRE", 5392), 0);
    }
}

void ZHITMAN2::SedationApplySedative()
{
    ZLNKWHANDS* target = static_cast<ZLNKWHANDS*>(
        g_pSysInterface->m_engine->GeomRefToPtr(m_nearestEnemy));
    if (target && (!striwcmp(objectName(target->Parent()), "Pig_Bip*") ||
                   !stricmp(objectName(target->Parent()), "ScareCrow")))
    {
        SedationEnd();
        return;
    }
    ZItemWeapon* item = static_cast<ZItemWeapon*>(GetRHandItem());
    if (!item)
    {
        SedationEnd();
        return;
    }
    ZItemTemplate* info = item->GetItemTemplate();
    AnimHeader* anim;
    if (!stricmp(objectName(info), "Syringe"))
        anim = m_Chloroform;
    else if (!stricmp(objectName(info), "CloseCombatChloroform"))
        anim = m_Chloroform;
    else
    {
        SedationEnd();
        return;
    }
    if (target)
    {
        float matrix[9], position[3], baseMatrix[9], basePosition[3];
        ZBaseGeom* base = target->m_pBaseGeom;
        base->GetRootTM(baseMatrix, basePosition);
        target->GetRootTM(matrix, position);
        if (!(vdist(basePosition, position) > 10.0f) && !CheckActionQueue(-1))
        {
            AddActionToQueue(new ZHitmanActionSedateTarget(HitmanAction::SedateTarget, this, target, anim, item));
            return;
        }
    }
    SedationEnd();
}

void ZHITMAN2::SedationEnd()
{
    m_sedationHeld = false;
    m_fireLatched = false;
}

void ZHITMAN2::PoisonAttack()
{
    float matrix[9], position[3];
    GetRootTM(matrix, position);
    unsigned int target = m_nearestEnemy;
    if (!CheckActionQueue(-1))
        AddActionToQueue(new ZHitmanActionGeneric(HitmanAction::Generic, this, m_UbStabInjektionA, 30.0f,
            "Msg_Poison", g_pSysInterface->m_engine->GeomRefToPtr(target), false));
}

inline bool ZHITMAN2::ChargeHitPunchActivate()
{
    if (CheckActionQueue(-1))
        return false;
    AddActionToQueue(new ZHitmanActionChargeHitPunch(HitmanAction::ChargeHitPunch, this,
        m_UBTightenFist, m_UbPunchFistA, m_UbPunchFistA));
    return true;
}

void ZHITMAN2::PunchAttack()
{
    if (m_flags & MoveDragBody)
        return;
    bool ladder = m_guide->m_onLadder;
    if (ladder || CheckActionQueue(-1))
        return;
    ZItem* item = GetRHandItem();
    if (!item && !ZTRACKLNKHM2::s_bHitmanIsAli)
        return;
    if ((m_lastPunch + TIMETYPE(1)).secs > g_pSysInterface->m_frameTime.secs)
        return;
    float start[3], end[3];
    GetIKBonePos(NeckBoneIndex(), start);
    vcpy(end, start);
    end[2] -= 120.0f;
    GetRootPoint(start);
    GetRootPoint(end);
    if (IsSolid(start, end))
        return;

    m_fireLatched = true;
    RemoveAimTarget(0.0f, 0);
    if (!item)
    {
        AnimHeader* anim = m_UbPunchFistA;
        if (!CheckActionQueue(-1))
            AddActionToQueue(new ZHitmanActionPunch(HitmanAction::Punch, this, anim, 22.0f, 1.0f));
    }
    else if (item->IsDerivedFrom(ZItemWeapon::TypeID))
    {
        if (item->GetState() == IS_ACTIVATE)
            item->SetState(IS_NORMAL, 0);
        int type = GetRHandItemType();
        float frame = 0.0f;
        // Both builds select an animation only for hand types 1 and 2.
        // For other types the animation is indeterminate in this reconstruction.
        AnimHeader* anim;
        if (type == IH_ONEHANDED)
        {
            anim = m_PunchGun;
            frame = 12.0f;
        }
        else if (type == IH_TWOHANDED)
        {
            if (m_aimDistance < 80.0f)
            {
                anim = m_PunchRifleClose;
                frame = 8.0f;
            }
            else
            {
                anim = m_PunchRifle01;
                frame = 5.0f;
            }
        }
        if (!CheckActionQueue(-1))
            AddActionToQueue(new ZHitmanActionPunchWeapon(HitmanAction::Punch, this, anim, frame,
                static_cast<ZItemWeapon*>(item), 10.0f));
    }
}

inline void ZHITMAN2::PickLockApproach(ZGEOM* door, float* matrix, float* position, bool group)
{
    float doorMatrix[9], doorPosition[3], center[3], size[3], keyhole[3];
    door->GetRootTM(doorMatrix, doorPosition);
    REH2_READ_GEOM_BOX(door->m_pBaseGeom, center, size);
    bool wide = size[2] < size[0] ? true : false;
    vcpy(keyhole, center);
    if (!group)
    {
        if (wide)
            keyhole[0] += size[0] * 0.75f;
        else
            keyhole[2] += size[2] * 0.75f;
        SendCommand(door, m_requestKeyholePos, keyhole);
        if (keyhole[0] > keyhole[2])
            keyhole[0] *= 0.7f;
        else
            keyhole[2] *= 0.7f;
    }

    float origin[3], offset[3];
    vzero(origin);
    GetRootPoint(origin);
    vcpy(offset, origin);
    door->GetLocalPoint(offset);
    if (wide)
        offset[0] = 0.0f;
    else
        offset[2] = 0.0f;
    offset[1] = 0.0f;
    vsetlen(offset, group ? 65.0f : 85.0f);
    door->GetRootVect(offset);
    door->GetRootPoint(keyhole);

    COLI hit;
    vadd(hit.lp, keyhole, offset);
    vset(hit.ln, 0.0f, -250.0f, 0.0f);
    hit.m_bBothSides = false;
    if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &hit, GT_StdObjs, GeomCollision::Background, -1, true, false))
        vcpy(position, hit.cp);
    else
    {
        vcpy(position, hit.lp);
        vadd(position, hit.ln);
    }
    offset[1] = 0.0f;
    createmat(matrix, offset, 0);
}

void ZHITMAN2::PickLockInitialMatPos(ZGEOM* door, float* matrix, float* position)
{
    PickLockApproach(door, matrix, position, false);
}

inline void ZHITMAN2::PickLockInitialMatPosGroup(ZGEOM* door, float* matrix, float* position)
{
    PickLockApproach(door, matrix, position, true);
}

void ZHITMAN2::PickLockEnd()
{
    m_lock = 0;
    m_updateLock = false;
    if (GetLHandWeapon() && !CheckActionQueue(HandAction::SwapItems))
        AddAction(HandAction::SwapItems, 0);
    ReleaseLookAroundMode();
}

// SLUS 0x15e100 and earlier Windows 0x55c9b0. ClassCommand writes
// the float directly in both Windows builds.
inline void ZHITMAN2::SetBreathTime(float seconds)
{
    m_breathPeriod = seconds;
}

void ZHITMAN2::ArmBomb(ZGEOM* item)
{
    unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(item);
    if (m_bomb != ref)
    {
        m_bomb = ref;
        ZGEOM* osd = GetActionOSD();
        osd->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_DISPLAYINFO", 5797),
            "AllLevels/Info/BombHasBeenArmed");
    }
}

static inline ZOnScreenDisplay* GetObjectDrawOSD()
{
    CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
    int ref = 0;
    scene->GetVal("ObjectDrawOSD", &ref);
    return static_cast<ZOnScreenDisplay*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
}

inline void ZHITMAN2::ControlActions()
{
    GetRHandItem();
}

void ZHITMAN2::SetCrosshairType(ECROSSHAIR type)
{
    m_crosshair = type;
    ZOnScreenDisplay* display = GetObjectDrawOSD();
    bool active = m_autoAim->IsAimTargetActive();
    ZOnScreenDisplay::CHTYPE shape = ZOnScreenDisplay::Hidden;
    switch (type)
    {
    case CrosshairOff:
        SetCrosshairEnable(false);
        break;
    case Crosshair1:
        SetCrosshairEnable(true);
        shape = active ? ZOnScreenDisplay::Active1 : ZOnScreenDisplay::Shape1;
        break;
    case Crosshair2:
        SetCrosshairEnable(true);
        shape = active ? ZOnScreenDisplay::Active2 : ZOnScreenDisplay::Shape2;
        break;
    case Crosshair3:
        SetCrosshairEnable(true);
        shape = active ? ZOnScreenDisplay::Active3 : ZOnScreenDisplay::Shape3;
        break;
    case Crosshair4:
        SetCrosshairEnable(false);
        break;
    }
    display->SetCrossHair(shape);
}

void ZHITMAN2::ControlCrosshair(ZItemWeapon* weapon, ZItemTemplateWeapon* info)
{
    if (weapon && info && m_modes[0] != Scoped)
    {
        if (info->CanFireProjectiles())
        {
            if (m_nearestEnemy)
                SetCrosshairType(Crosshair4);
            else
            {
                switch (info->GetWeaponType())
                {
                case ZItemTemplateWeapon::SubMachineGun:
                case ZItemTemplateWeapon::Rifle:
                case ZItemTemplateWeapon::Grenade:
                    SetCrosshairType(Crosshair2);
                    break;
                case ZItemTemplateWeapon::MachineGun:
                case ZItemTemplateWeapon::PumpGun:
                case ZItemTemplateWeapon::ShotGun:
                case ZItemTemplateWeapon::RocketLauncher:
                    SetCrosshairType(Crosshair3);
                    break;
                case ZItemTemplateWeapon::Pistol:
                case ZItemTemplateWeapon::Revolver:
                case ZItemTemplateWeapon::Knife:
                case ZItemTemplateWeapon::Piano:
                case ZItemTemplateWeapon::Other:
                    SetCrosshairType(Crosshair1);
                    break;
                default:
                    SetCrosshairType(Crosshair1);
                    break;
                }
            }
        }
        else
            SetCrosshairType(Crosshair1);
    }
}

void ZHITMAN2::SetCrosshairEnable(bool enable)
{
    ZOnScreenDisplay* display = GetObjectDrawOSD();
    display->ShowCrossHair(enable);
}

void ZHITMAN2::ControlHands()
{
    bool busy = (g_pSysInterface->m_currentRender->m_cutSequenceCount != 0) | InCutSequence() | GetDialog();
    if (busy)
        return;
    if (m_binocularMode || (m_hm2Movement & HM2Falling))
        return;
    unsigned int* mode = m_modes;
    if (!mode)
        return;
    ZItem* item = GetRHandItem();
    GetLHandItem();
    if (*mode == Scoped && m_fireHeld)
    {
        if (item)
            item->IsDerivedFrom(ZItemWeapon::TypeID);
        return;
    }
    if (item && item->IsDerivedFrom(ZItemWeapon::TypeID))
    {
        if (!m_weaponCrosshair)
        {
            m_weaponCrosshair = true;
            SetCrosshairEnable(true);
        }
    }
    else if (m_weaponCrosshair)
    {
        m_weaponCrosshair = false;
        SetCrosshairEnable(false);
    }
    ControlWeaponUse();
    ControlWeapon();
    ControlCloseCombat();
    ControlRecoil();
    if (m_fireLatched && !m_fireHeld &&
        (!GetRHandItem() || (GetRHandItem() && CheckActionQueue(-1) && !m_aim.IsEnabled())))
        m_fireLatched = false;
}

void ZHITMAN2::ControlWeaponUse()
{
    m_previousFire = m_fireHeld;
    m_fireHeld = g_pSysInterface->m_actions->CheckAction(m_fireAction, 0);
    m_roundsChanged = false;
    if (!m_previousFire && m_fireHeld)
        m_firePressed = true;
    else
        m_firePressed = false;
    if (m_previousFire && !m_fireHeld)
        m_fireReleased = true;
    else
        m_fireReleased = false;
    if (g_pSysInterface->m_actions->CheckAction(m_reloadAction, 0))
    {
        ZItemWeapon* right = GetRHandWeapon();
        if (right && !CheckActionQueue(-1))
        {
            ZItemWeapon* left = GetLHandWeapon();
            if (right->GetWeaponTemplate()->CanHaveMagazines())
            {
                unsigned int rounds = right->GetProjectilesInMagazine();
                if (rounds >= (unsigned int)right->GetProjectilesPerMagazine())
                    return;
                m_reloadHands = 1;
                if (left && (left->GetWeaponTemplate()->GetWeaponType() == ZItemTemplateWeapon::Revolver ||
                             left->GetWeaponTemplate()->GetWeaponType() == ZItemTemplateWeapon::Pistol))
                    m_reloadHands |= 2;
            }
        }
    }
}

void ZHITMAN2::ResetFireWeapon()
{
    ZItemWeapon* weapon = GetRHandWeapon();
    if (weapon && weapon->GetState() == IS_ACTIVATE)
        weapon->SetState(IS_NORMAL, 0);
    m_previousFire = false;
    m_fireHeld = false;
    m_firePressed = false;
    m_fireReleased = true;
}

bool ZHITMAN2::IsFiringWeapon() const
{
    if (GetRHandWeapon() && m_fireHeld)
        return true;
    return false;
}

void ZHITMAN2::ControlWeapon()
{
    ZItemWeapon* weapon = 0;
    ZItemTemplateWeapon* info = 0;
    ZItem* item = GetRHandItem();
    if (!item)
        return;
    bool right = item == GetRHandItem();
    ZItemTemplate* itemInfo = item->GetItemTemplate();
    if (item->IsDerivedFrom(ZItemWeapon::TypeID))
    {
        weapon = static_cast<ZItemWeapon*>(item);
        info = weapon->GetWeaponTemplate();
        if (info->CanFireProjectiles() && m_clips > 0)
            weapon->GetProjectilesInMagazine();
    }
    ControlCrosshair(weapon, info);
    if (ControlSpecialItems(item, itemInfo, weapon, info))
        return;
    if (!item->IsDerivedFrom(ZItemWeapon::TypeID))
        return;
    ZItemWeapon* left = GetLHandWeapon();
    if (!CheckActionQueue(-1) && weapon)
    {
        if (right && m_recoilWeapon != weapon)
        {
            m_recoilWeapon = weapon;
            UpdateRecoilInfo(item);
        }
        if (info && info->CanHaveMagazines() && info->CanFireProjectiles() &&
            (m_clips > 0 || g_pSysInterface->m_engine->m_bInfAmmo))
        {
            ReloadWeapon(weapon);
            m_flagB = false;
            if (left && left->GetItemTemplate() == weapon->GetItemTemplate())
            {
                ZItemTemplateWeapon* other = left->GetWeaponTemplate();
                if (other && other->CanHaveMagazines() && other->CanFireProjectiles())
                    ReloadWeapon(left);
            }
        }
    }
    if (!CheckActionQueue(-1))
    {
        if (m_fireHeld)
        {
            if (weapon)
                UseWeapon(weapon);
        }
        else if (weapon)
        {
            if (info->CanFireProjectiles())
            {
                if (m_firstPersonSince.secs && m_modes[0] != FirstPerson)
                {
                    if (weapon->GetState() == IS_ACTIVATE)
                        weapon->SetState(IS_NORMAL, 0);
                    if (left && left->GetState() == IS_ACTIVATE)
                        left->SetState(IS_NORMAL, 0);
                    if ((m_firstPersonSince + TIMETYPE(2)).secs > g_pSysInterface->m_frameTime.secs &&
                        (!CheckActionQueue(HitmanAction::ReloadItem) || CheckActionQueue(HandAction::DropRight)))
                        SetFireAimPos();
                    else
                    {
                        if (m_aim.IsEnabled())
                            RemoveAimTarget(1.0f, 0);
                        m_firstPersonSince = TIMETYPE();
                    }
                }
                else if (m_modes[0] == FirstPerson && !CheckActionQueue(-1))
                {
                    if (weapon->GetState() == IS_ACTIVATE)
                        weapon->SetState(IS_NORMAL, 0);
                    if (left && left->GetState() == IS_ACTIVATE)
                        left->SetState(IS_NORMAL, 0);
                    SetFireAimPos();
                }
            }
            else if (m_aim.IsEnabled())
                RemoveAimTarget(1.0f, 0);
        }
        if ((m_firstPersonSince + TIMETYPE(3)).secs < g_pSysInterface->m_frameTime.secs && m_fireAimPending)
            m_fireAimPending = false;
    }
    else if (m_aim.IsEnabled())
        RemoveAimTarget(1.0f, 0);
    if (weapon)
        UpdateWeaponInfo(weapon);
}

void ZHITMAN2::SetFireAimPos()
{
    float position[3];
    GetFireAimPos(position);
    GetLocalPoint(position);
    SetAimTarget(position, 0.1f, 0);
}

void ZHITMAN2::GetFireAimPos(float* position)
{
    vset(position, 0.0f, 120.0f, 0.0f);
    ZBaseGeom* target = 0;
    if (m_autoAimEnabled && !m_autoAimBlocked)
        target = m_autoAim->GetAimTarget();
    if (!target)
        GetAimDirectionCamera(position);
    else
        CalcAutoAimFirePos(target, position);
}

void ZHITMAN2::UpdateAutoAim()
{
    if (m_autoAimEnabled && !m_autoAimBlocked)
        m_autoAim->Update();
}

void ZHITMAN2::ToggleAutoAim()
{
    if (g_pSysInterface->m_actions->CheckAction(m_autoAimAction, 0))
        m_autoAimEnabled = !m_autoAimEnabled;
}

bool ZHITMAN2::ControlSpecialItems(ZItem* item, ZItemTemplate* info, ZItemWeapon* weapon, ZItemTemplateWeapon* weaponInfo)
{
    if (item != GetRHandItem())
        return false;
    if (weapon && weaponInfo && weaponInfo->GetWeaponType() == ZItemTemplateWeapon::Piano)
    {
        if (m_aim.IsEnabled())
            RemoveAimTarget(0.0f, 0);
        if (m_fireHeld && !m_fireLatched && !m_wireActive && StrangulateActivateWire())
        {
            m_fireLatched = true;
            m_wireActive = true;
        }
        if (m_fireReleased && m_wireActive)
            m_wireReleasePending = true;
        if (m_wireReleasePending && m_wireReady)
        {
            m_wireReleasePending = false;
            StrangulateNearestEnemy();
        }
        return true;
    }
    if (!stricmp(objectName(info), "CloseCombatAxe"))
    {
        if (m_fireHeld && !m_fireLatched)
            m_fireLatched = ChargetHitAxeActivate();
        return true;
    }
    if (!stricmp(objectName(info), "CloseCombatGolfClub"))
    {
        if (m_fireHeld && !m_fireLatched)
            m_fireLatched = ChargetHitClubActivate();
        return true;
    }
    if (!stricmp(objectName(info), "CloseCombatSword"))
    {
        if (m_fireHeld && !m_fireLatched)
        {
            m_fireLatched = true;
            ChargeHitSwordActivate();
        }
        return true;
    }
    if (!stricmp(objectName(info), "CloseCombatChloroform") || !stricmp(objectName(info), "Syringe"))
    {
        if (m_aim.IsEnabled())
            RemoveAimTarget(1.0f, 0);
        if (!stricmp(objectName(info), "Syringe") && m_poison && m_fireHeld)
        {
            PoisonAttack();
            m_poison = false;
        }
        else
        {
            if (m_fireHeld && !m_fireLatched && !m_sedationHeld)
            {
                m_fireLatched = true;
                m_sedationHeld = true;
                m_sedationTime = g_pSysInterface->m_frameTime;
                SedationApplySedative();
            }
            if (m_fireReleased && m_fireLatched && m_sedationHeld)
                m_sedationHeld = false;
        }
        ReloadWeapon(weapon);
        UpdateWeaponInfo(weapon);
        return true;
    }
    if (m_firePressed)
    {
        if (m_fireLatched || item->IsDerivedFrom(ZItemWeapon::TypeID))
            return false;
        if (m_aim.IsEnabled())
            RemoveAimTarget(1.0f, 0);
        if (!stricmp(objectName(info), "PhoneMobile"))
        {
            unsigned int phone = ReadSceneCom("rPhoneMobile");
            SendCommand(phone, REH2_REGISTER_MESSAGE("MSG_USEMOBILE", 6500), 0);
        }
        else if (!stricmp(objectName(info), "SmokeBomb") || !stricmp(objectName(info), "BombRemoteSmall"))
        {
            g_pSysInterface->m_engine->GeomPtrToRef(item);
            ArmBomb(item);
            if (!stricmp(objectName(info), "SmokeBomb") && !CheckActionQueue(HandAction::DropRight))
            {
                AddAction(HandAction::DropRight, 0);
                SendCommandRecursive(g_pSysInterface->m_engine->GeomPtrToRef(item), m_activateExplosive, 0);
                CGuiMain* gui = GetGuiMain();
                if (gui)
                    gui->ActionDroppedItem(item);
            }
        }
        else if (!stricmp(objectName(info), "BombRemoteControl"))
        {
            if (!CheckActionQueue(-1) && g_pSysInterface->m_engine->GeomRefToPtr(m_bomb))
            {
                AddActionToQueue(new ZHitmanActionTriggerRemoteBomb(HitmanAction::TriggerRemoteBomb, this,
                    g_pSysInterface->m_engine->GeomRefToPtr(m_bomb), m_UbDetonnate));
                m_bomb = 0;
                m_fireLatched = true;
            }
        }
        else if (!stricmp(objectName(info), "CameraPolaroid"))
        {
            if (!CheckActionQueue(-1))
                AddActionToQueue(new ZHitmanActionTakePicture(HitmanAction::TakePicture, this, m_UbTakePicture));
            m_fireLatched = true;
        }
        else if (!stricmp(objectName(info), "Binoculars"))
        {
            REF camera = ReadSceneCom("ScopeCamera");
            SendCommand(camera, m_useBinoculars, 0);
            SendCommand(camera, m_coolioIn, 0);
        }
        item->SetState(IS_ACTIVATE, 0);
        return true;
    }
    else if (m_fireReleased && !m_fireLatched && !item->IsDerivedFrom(ZItemWeapon::TypeID))
    {
        if (m_aim.IsEnabled())
            RemoveAimTarget(1.0f, 0);
        if (!stricmp(objectName(info), "NightvisionGoggles"))
            ToggleNightvisionGoggles();
        item->SetState(IS_ACTIVATE, 0);
    }
    return false;
}

void ZHITMAN2::ToggleNightvisionGoggles()
{
    REF camera = ReadSceneCom("ScopeCamera");
    float quality;
    SendCommand(camera, REH2_REGISTER_MESSAGE("Camera_RequestQuality", 6604), &quality);
    if (quality > 1000.0f)
        return;
    if (!m_nightvisionEnabled)
        ForceFirstPersonMode();
    else
        ReleaseFirstPersonMode();
    m_nightvisionEnabled ^= true;
}

void ZHITMAN2::ToggleBinoculars()
{
    if (m_nightvisionEnabled)
        return;
    REF camera = ReadSceneCom("ScopeCamera");
    float quality;
    SendCommand(camera, REH2_REGISTER_MESSAGE("Camera_RequestQuality", 6628), &quality);
    if (quality < 1000.0f)
    {
        SendCommand(camera, REH2_REGISTER_MESSAGE("UseBinoculars", 6631), 0);
        SendCommand(camera, REH2_REGISTER_MESSAGE("coolioIN", 6632), 0);
    }
    else
        SendCommand(camera, REH2_REGISTER_MESSAGE("coolioOUT", 6636), 0);
}

void ZHITMAN2::ReloadWeapon(ZItemWeapon* weapon)
{
    if (!weapon)
    {
        weapon = static_cast<ZItemWeapon*>(GetRHandItem());
        if (!weapon->IsDerivedFrom(ZItemWeapon::TypeID))
            return;
    }
    int hand = 0;
    if (m_reloadHands)
    {
        if (weapon == GetRHandWeapon())
            hand = 1;
        else if (weapon == GetLHandWeapon())
            hand = 2;
    }
    if ((!weapon->GetProjectilesInMagazine() || (m_reloadHands & hand)) &&
        (GetNumberOfAmmoClips(weapon) || g_pSysInterface->m_engine->m_bInfAmmo))
    {
        if (!CheckActionQueue(HandAction::ReloadRight) && !CheckActionQueue(HandAction::ReloadLeft))
        {
            if (!weapon->GetProjectilesInMagazine())
                m_emptyReload = true;
            Reload(weapon);
            m_spareAmmoDirty = true;
            UpdateWeaponInfo(weapon);
            m_reloadHands &= ~hand;
        }
    }
    else if (!weapon->GetBulletInChamber() && m_rounds && !CheckActionQueue(HandAction::ChamberRight) && !CheckActionQueue(HandAction::ChamberLeft))
        Chamber(weapon);
}

inline void ZHITMAN2::WeaponAimWhileLyingDown()
{
    float position[3];
    vset(position, 0.0f, 120.0f, -100.0f);
    SetAimTarget(position, 0.1f, 0);
}

void ZHITMAN2::ControlCloseCombat()
{
    if (!GetRHandItem() && !(m_flags & MoveLeanShoot) &&
        m_fireHeld && !m_fireLatched && !CheckActionQueue(-1))
        PunchAttack();
}

void ZHITMAN2::UseWeapon(ZItem* item)
{
    bool right = item == GetRHandItem();
    ZItemTemplateWeapon* info = static_cast<ZItemTemplateWeapon*>(item->GetItemTemplate());
    if ((m_flags & MoveDragBody) && info && info->GetItemHands() == IH_TWOHANDED)
        DragBody(0);

    switch (info->GetWeaponType())
    {
    case ZItemTemplateWeapon::Knife:
        if (right && !m_previousFire && !m_fireLatched)
        {
            m_fireLatched = true;
            Stab(item);
        }
        break;
    case ZItemTemplateWeapon::Other:
        break;
    default:
        if (IsEnemyWithinPunchDistance())
            PunchAttack();
        else if (!info->HasSniperMode() || (!m_previousFire && !m_guide->m_onLadder))
        {
            float position[3];
            GetFireAimPos(position);
            if (IsPosFrontHitman(position))
                FireWeaponAtPos(position);
        }
        break;
    }
}

bool ZHITMAN2::IsEnemyWithinPunchDistance()
{
    return m_nearestEnemy ? true : false;
}

void ZHITMAN2::CalcAutoAimFirePos(ZBaseGeom* geom, float* position)
{
    if (geom == g_pSysInterface->m_engine->GeomRefToBasePtr(m_aimResult.ColiRef))
    {
        vcpy(position, m_aimResult.cp);
        return;
    }
    if (geom->IsDerivedFrom(ZIKLNKOBJ::TypeID))
    {
        if (!strcmp(geom->Parent()->Name(), "CharlieSidjanTwin_02") ||
            !strcmp(geom->Parent()->Name(), "KGBOfficer_01"))
        {
            ZIKLNKOBJ* actor = static_cast<ZIKLNKOBJ*>(geom->m_pExtraGeom);
            actor->GetIKBonePos(PelvisBoneIndex(), position);
            geom->m_pExtraGeom->GetRootPoint(position);
        }
        else
        {
            static_cast<ZIKLNKOBJ*>(geom->m_pExtraGeom)->GetFocalPoint(position);
            position[1] -= 55.0f;
        }
    }
    else
    {
        vcpy(position, geom->Cen());
        geom->GetRootPoint(position);
    }
}

void ZHITMAN2::FireWeaponAtPos(float* position)
{
    m_fireTime = g_pSysInterface->m_frameTime;
    if (!m_fireAimPending)
    {
        m_fireAimPending = true;
        GetLocalPoint(position);
        SetAimTarget(position, 0.1f, static_cast<ZTARGET::CallBack>(&ZHITMAN2::CallBackAimInPosition));
    }
}

inline void ZHITMAN2::FireWeaponAtRef(unsigned int ref, float* position)
{
    m_fireTime = g_pSysInterface->m_frameTime;
    if (!m_fireAimPending)
    {
        g_pSysInterface->m_engine->GeomRefToPtr(ref)->GetRootPoint(position);
        GetLocalPoint(position);
        m_fireAimPending = true;
        SetAimTarget(position, 0.1f, static_cast<ZTARGET::CallBack>(&ZHITMAN2::CallBackAimInPosition));
    }
}

int ZHITMAN2::GetNumberOfAmmoClips(ZItemWeapon* weapon)
{
    REFTAB* inventory;
    SendCommand(this, m_getInventory, &inventory);
    if (!inventory->Count())
        return 0;
    ZItemTemplateWeapon* info = weapon->GetWeaponTemplate();
    if (!info)
        return 0;
    if (!info->CanHaveMagazines())
        return 0;
    ZItemTemplateAmmo* type = info->GetAmmoTemplate(0);
    int clips = 0;
    if (inventory)
    {
        RefRun it;
        REH2_FOR_EACH_REF(inventory, it, ref)
        {
            ZItemAmmo* ammo = static_cast<ZItemAmmo*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            if (ammo->IsDerivedFrom(ZItemAmmo::TypeID) && ammo->GetItemTemplate() == type)
            {
                m_spareRounds = ammo->GetNrProjectiles();
                if (ammo->GetNrProjectiles() > 0 && ammo->GetNrProjectiles() < weapon->GetProjectilesPerMagazine())
                    clips = 1;
                else
                    clips = ammo->GetNrProjectiles() / weapon->GetProjectilesPerMagazine();
                break;
            }
        }
    }
    return clips;
}

void ZHITMAN2::UpdateWeaponInfo(ZItem* item)
{
    if (!item || !item->IsDerivedFrom(ZItemWeapon::TypeID) || item != GetRHandItem())
        return;
    ZItemWeapon* weapon = static_cast<ZItemWeapon*>(item);
    m_rounds = weapon->GetProjectilesInMagazine();
    weapon->GetBulletInChamber();
    if (m_spareAmmoDirty)
    {
        m_clips = GetNumberOfAmmoClips(weapon);
        m_spareAmmoDirty = false;
        unsigned int ref = ReadSceneCom("WeaponDisplay");
        ZGEOM* display = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (display)
        {
            CWeaponAmmo* ammo = static_cast<CWeaponAmmo*>(display->FindEvent("WeaponAmmo"));
            if (ammo)
                ammo->UpdateSpare();
        }
        m_lastRounds = m_rounds;
    }
    else if (weapon->GetWeaponTemplate()->CanFireProjectiles() && m_rounds != m_lastRounds)
    {
        m_roundsChanged = true;
        m_lastRounds = m_rounds;
        g_pSysInput->StartGCEffect(0, 2);
    }
}

void ZHITMAN2::WeaponShotFired()
{
    ++m_shotsFired;
}

int ZHITMAN2::GetNumberOfAmmoInWeapon(bool inHand, bool spare)
{
    int rounds = 0;
    ZItemWeapon* weapon = GetRHandWeapon();
    if (weapon)
    {
        if (spare)
        {
            GetNumberOfAmmoClips(weapon);
            rounds = m_spareRounds;
        }
        if (inHand)
        {
            rounds += weapon->GetProjectilesInMagazine();
            weapon = GetLHandWeapon();
            if (weapon)
                rounds += weapon->GetProjectilesInMagazine();
        }
    }
    return rounds;
}

bool ZHITMAN2::IsAimPossible()
{
    COLI hit;
    GetIKBonePos(HeadBoneIndex(), hit.lp);
    GetRootPoint(hit.lp);
    ZItemWeapon* weapon = GetRHandWeapon();
    if (!weapon)
        return false;
    float matrix[9], position[3], rootMatrix[9], rootPosition[3];
    weapon->GetFirePosition(matrix, position);
    weapon->GetItemRootTM(rootMatrix, rootPosition);
    vmmul(position, rootMatrix);
    mmmul(matrix, rootMatrix);
    vadd(position, rootPosition);
    vsub(hit.ln, position, hit.lp);
    unsigned int mask = m_pBaseGeom->Control() & GeomCollision::Shot;
    m_pBaseGeom->SetControl(0, mask);
    bool blocked = g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &hit, GT_StdObjs, GeomCollision::Shot, ZSTDOBJ::TypeID, true, false);
    m_pBaseGeom->SetControl(mask, 0);
    return !blocked;
}

void ZHITMAN2::UpdateAimColi()
{
    ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(
        g_pSysInterface->m_currentRender->GetCamera(0)));
    float distance = camera->m_viewDistance;
    if (4000.0f < distance)
        distance = 4000.0f;
    unsigned int mask = m_pBaseGeom->Control() & GeomCollision::Shot;
    m_pBaseGeom->SetControl(0, mask);
    m_aimColi.m_bBothSides = true;
    if (!m_checkAim)
    {
        vset(m_aimColi.lp, 0.0f, 0.0f, m_aimStep * distance * 0.25f);
        vset(m_aimColi.ln, 0.0f, 0.0f, distance * 0.25f);
        camera->m_pBaseGeom->GetRootPointVect(m_aimColi.lp, m_aimColi.ln);
    }
    g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &m_aimColi, GT_StdObjs, GeomCollision::Shot, -1, m_checkAim, !m_checkAim);
    if (m_checkAim)
    {
        if (m_aimColi.t != 1.0f)
        {
            vcpy(m_aimResult.cp, m_aimColi.cp);
            m_aimResult.ColiRef = m_aimColi.ColiRef;
            m_aimResult.t = (m_aimStep + m_aimColi.t) * 0.25f;
            m_aimStep = 0;
            m_aimColi.t = 1.0f;
        }
        else if (m_aimStep == 3)
        {
            m_aimStep = 0;
            m_aimResult.ColiRef = 0;
            m_aimResult.t = 1.0f;
        }
        else
            ++m_aimStep;
    }
    m_checkAim = !m_checkAim;
    if (!m_aimResult.ColiRef)
    {
        V3 origin, forward;
        vset(origin, 0.0f, 0.0f, 0.0f);
        vset(forward, 0.0f, 0.0f, 4000.0f);
        camera->m_pBaseGeom->GetRootPointVect(origin, forward);
        vadd(m_aimResult.cp, origin, forward);
        m_aimResult.t = 1.0f;
    }
    m_pBaseGeom->SetControl(mask, 0);
    V3 origin, forward;
    vset(origin, 0.0f, 0.0f, 0.0f);
    vset(forward, 0.0f, 0.0f, distance * m_aimResult.t);
    camera->m_pBaseGeom->GetRootPointVect(origin, forward);
    vadd(m_aimResult.cp, origin, forward);
    vcpy(m_aimCopy, m_aimResult.cp);
    V3 delta;
    delta[0] = delta[1] = delta[2] = 0.0f;
    GetFocalPoint(delta);
    vsub(delta, m_aimResult.cp);
    GetLocalVect(delta);
    m_aimDistance = (float)sqrt(delta[0] * delta[0] + (delta[1] * delta[1] + delta[2] * delta[2]));
    m_aimTime = g_pSysInterface->m_frameTime;
}

void ZHITMAN2::UpdateAimingAtTarget()
{
    if (!m_aimResult.ColiRef)
    {
        m_aimTarget = 0;
        return;
    }
    if (m_aim.IsEnabled() && m_aimTarget != m_aimResult.ColiRef)
    {
        ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(m_aimResult.ColiRef);
        if (geom && geom->IsDerivedFrom(ZIKLNKOBJ::TypeID))
        {
            m_aimTarget = m_aimResult.ColiRef;
            SendCommand(geom->m_pExtraGeom, m_aimMsg, 0);
        }
        if (m_aimActorRequestMode == 0 && geom && geom->IsDerivedFrom(ZIKLNKOBJ::TypeID))
            m_aimTarget = m_aimResult.ColiRef;
        else if (m_aimActorRequestMode == 1 && geom)
            m_aimTarget = m_aimResult.ColiRef;
    }
}

bool ZHITMAN2::IsPosFrontHitman(float* position)
{
    float local[3];
    vcpy(local, position);
    GetLocalPoint(local);
    if (!m_guide->m_onLadder)
    {
        if (local[2] < 0.0f)
            return true;
        return false;
    }
    float angle = (float)(atan2(local[0], -local[2]) * (180.0 / 3.14159265f));
    if (fast_fabs(angle) > 135.0f)
        return false;
    return true;
}

bool ZHITMAN2::GetAttachedGeomMatPos(const ZBaseGeom* geometry, float* matrix, float* position) const
{
    if (m_modes[0] != Scoped)
    {
        if (!ZLNKOBJ::GetAttachedGeomMatPos(geometry, matrix, position))
            return false;
    }
    else
    {
        unsigned int reference = g_pSysInterface->m_currentRender->GetCamera(0);
        ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(reference);
        camera->GetRootTM(matrix, position);
        GetLocalMatPos(matrix, position);
        position[0] += 10.0f;
    }
    return true;
}

AnimHeader* ZHITMAN2::GetFirstPersonAimAnim() const
{
    ZItemWeapon* weapon = GetRHandWeapon();
    if (!weapon)
        return m_pointRight;
    switch (weapon->GetWeaponTemplate()->GetWeaponType())
    {
    case ZItemTemplateWeapon::Pistol:
    case ZItemTemplateWeapon::Revolver:
        return GetLHandWeapon() ? m_UBAimGuns1P : m_UBAimGun1P;
    case ZItemTemplateWeapon::SubMachineGun:
    case ZItemTemplateWeapon::Rifle:
    case ZItemTemplateWeapon::PumpGun:
    case ZItemTemplateWeapon::ShotGun:
        return m_UBAimRifle1P;
    }
    return m_UBAimRifle1P;
}

AnimHeader* ZHITMAN2::GetAimAnim() const
{
    if (m_firstPerson)
        return GetFirstPersonAimAnim();
    return ZLNKWHANDS::GetAimAnim();
}

bool ZHITMAN2::OnlyVerticalAim() const
{
    return m_firstPerson ? true : false;
}

void ZHITMAN2::ControlRecoil()
{
    for (int i = 0; i < 2; ++i)
        m_recoilHistory[i] = m_recoilHistory[i + 1];
    m_recoilSum *= m_recoilInfo.decay;
    m_weaponRecoil *= 0.5f;
    m_recoilHistory[2] = m_weaponRecoil;
    ZItemWeapon* weapon = GetRHandWeapon();
    if (weapon && m_roundsChanged && weapon->GetWeaponTemplate()->CanFireProjectiles())
    {
        FireShotNotify();
        float sum = m_recoilSum + m_recoilInfo.amount;
        m_recoilSum = sum < 1.0f ? sum : 1.0f;
        m_weaponRecoil = m_recoilSum;
        if (m_difficulty == Difficulty::Easy)
            m_weaponRecoil *= 0.5;
        else if (m_difficulty == Difficulty::Hard)
            m_weaponRecoil *= 1.25;
        if (m_hm2Movement & HM2Crouch)
            m_weaponRecoil = m_weaponRecoil < 0.5f ? m_weaponRecoil : 0.5f;
        m_recoilHistory[2] = m_weaponRecoil;
    }
}

WeaponRecoilInfo RecoilTable[] =
{
    {"RifleM4A1",          0.1f, 1.0f, 0.05f, 0.8f, 1},
    {"RifleAKSU",          1.5f, 1.0f, 0.10f, 0.8f, 1},
    {"RifleFranchiSpas12", 0.2f, 1.0f, 0.20f, 0.8f, 2},
    {"RifleM60",           1.5f, 1.5f, 0.15f, 0.8f, 2},
    {"SmgUzi",             0.6f, 0.6f, 0.20f, 0.8f, 1},
    {"SmgMP5",             0.5f, 0.3f, 0.10f, 0.8f, 1},
    {"SmgMP5SD",           0.4f, 0.3f, 0.07f, 0.8f, 1},
    {"GunDesertEagle",     0.2f, 1.0f, 0.30f, 0.8f, 1},
    {"GunBeretta92",       0.1f, 0.6f, 0.20f, 0.8f, 1},
    {"GunBeretta92Silenced", 0.0f, 0.4f, 0.10f, 0.8f, 1},
    {"Hardballer",         0.0f, 0.7f, 0.22f, 0.8f, 1},
    {"HardballerSilenced", 0.0f, 0.5f, 0.11f, 0.8f, 1},
    {"GunPSM",             0.1f, 0.6f, 0.20f, 0.8f, 2},
    {"GunColtPython",      0.2f, 0.8f, 0.25f, 0.8f, 2},
    {"GunRuger22Silenced", 0.0f, 0.1f, 0.02f, 0.8f, 1},
    {0,                    0.0f, 0.0f, 0.00f, 0.8f, 0}
};

void ZHITMAN2::UpdateRecoilInfo(ZItem* item)
{
    if (!item->IsDerivedFrom(ZItemWeapon::TypeID))
        return;
    ZItemWeapon* weapon = static_cast<ZItemWeapon*>(item);
    ZItemTemplateWeapon* info = weapon->GetWeaponTemplate();
    for (int i = 0; RecoilTable[i].name; ++i)
    {
        if (!stricmp(objectName(info), RecoilTable[i].name))
        {
            m_recoilInfo.name = RecoilTable[i].name;
            m_recoilInfo.x = RecoilTable[i].x;
            m_recoilInfo.y = RecoilTable[i].y;
            m_recoilInfo.amount = RecoilTable[i].amount;
            m_recoilInfo.decay = RecoilTable[i].decay;
            m_recoilInfo.mode = RecoilTable[i].mode;
            return;
        }
    }
    weapon->GetWeaponOperation();
    switch (info->GetWeaponType())
    {
    case ZItemTemplateWeapon::Pistol:
    case ZItemTemplateWeapon::Revolver:
        m_recoilInfo.y = 1.0f;
        m_recoilInfo.amount = 0.3f;
        break;
    case ZItemTemplateWeapon::SubMachineGun:
    case ZItemTemplateWeapon::MachineGun:
    case ZItemTemplateWeapon::Rifle:
        m_recoilInfo.y = 0.5f;
        m_recoilInfo.amount = 0.05f;
        break;
    case ZItemTemplateWeapon::PumpGun:
    case ZItemTemplateWeapon::ShotGun:
        m_recoilInfo.y = 1.0f;
        m_recoilInfo.amount = 0.2f;
        break;
    }
    m_recoilInfo.x = 0.0f;
    m_recoilInfo.name = 0;
    m_recoilInfo.decay = 0.8f;
    m_recoilInfo.mode = 1;
}

inline float ZHITMAN2::SampleRecoil(const float& axis, int line)
{
    if (!m_recoilEnabled)
        return 0.0f;
    ZItemWeapon* weapon = GetRHandWeapon();
    if (!weapon || weapon->GetWeaponTemplate()->HasSniperMode())
        return 0.0f;
    // Every named weapon and the fallback use mode 1 or 2. Both builds leave other modes unspecified.
    float recoil;
    if (m_recoilInfo.mode == 1)
        recoil = g_pSysInterface->FRand(REH2_SOURCE_FILE, line) * axis;
    else if (m_recoilInfo.mode == 2)
        recoil = fast_fabs(axis) *
            (g_pSysInterface->FRand(REH2_SOURCE_FILE, line + 2) - 0.5f) * 2.0f;
    return recoil * m_recoilHistory[0];
}

float ZHITMAN2::GetWeaponRecoilX()
{
    return SampleRecoil(m_recoilInfo.x, 7637);
}

float ZHITMAN2::GetWeaponRecoilY()
{
    return SampleRecoil(m_recoilInfo.y, 7664);
}

AnimHeader* ZHITMAN2::GetCurrentUBAnim(unsigned int* flags)
{
    if (m_flags & MoveCarryBody)
        return m_anim;
    ZItem* right = GetRHandItem();
    ZItem* left = GetLHandItem();
    if (IsDraggingBody())
    {
        if (right && right->IsDerivedFrom(ZItemWeapon::TypeID))
        {
            *flags = BoneFrame::Override;
            return m_UBdragbodylefthand;
        }
        return 0;
    }
    if (right)
    {
        const char* name = objectName(right->GetItemTemplate());
        if (!stricmp(name, "CrateGrocery"))
            return m_UbHoldBox;
        if (!strcmp(name, "Pizza"))
            return m_UbHoldPizza;
        if (!stricmp(name, "BowlSushi"))
            return m_UbHoldSoup;
        if (!stricmp(name, "DrinkingGlassChampagne") || !stricmp(name, "DrinkingGlassWater")
            || !stricmp(name, "Sausages"))
            return m_UbHoldChampagne;
        if (!stricmp(name, "CloseCombatChloroform"))
            return m_UBHoldChloroform;
    }
    if (left)
    {
        if (m_suitcase && !stricmp(objectName(left->GetItemTemplate()), "Suitcase"))
        {
            *flags = BoneFrame::Override;
            // Both builds test the run flag and select the same animation on either path.
            if (HasRunFlag())
                return m_UBHoldCaseRun;
            return m_UBHoldCaseRun;
        }
        if (left->IsDerivedFrom(ZItemWeapon::TypeID) && left->GetItemTemplate()->GetItemHands() == IH_TWOHANDED
            && !CheckActionQueue(HandAction::SwapItems))
        {
            *flags = BoneFrame::Override;
            return m_UbHoldRifleleft;
        }
    }
    ZItemWeapon* weapon = GetRHandWeapon();
    if (weapon)
    {
        switch (weapon->GetWeaponTemplate()->GetWeaponType())
        {
        case ZItemTemplateWeapon::Pistol:
        case ZItemTemplateWeapon::Revolver:
            return GetLHandWeapon() ? m_UBHoldGunBoth.anim : m_UBHoldGunRight.anim;
        case ZItemTemplateWeapon::SubMachineGun:
        case ZItemTemplateWeapon::MachineGun:
        case ZItemTemplateWeapon::Rifle:
        case ZItemTemplateWeapon::PumpGun:
        case ZItemTemplateWeapon::ShotGun:
            return m_UBHoldRifle.anim;
        case ZItemTemplateWeapon::Piano:
            if (m_wireActive)
            {
                if (!striwcmp(objectName(weapon->GetWeaponTemplate()), "*Poison*"))
                    return m_UbPrepareInjektion;
                return m_UBHoldCarrot.anim;
            }
            break;
        }
    }
    return 0;
}

void ZHITMAN2::AddItem(const char* name)
{
    if (IsItemInInventory(const_cast<char*>(name), true))
        return;
    ZGROUP* group = WeaponsGroup();
    if (group)
    {
        ZGEOM* info = group->FindGeom(name, 0);
        if (info && info->IsDerivedFrom(ZItemTemplate::TypeID))
        {
            unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(info);
            SendCommand(m_addItem, reinterpret_cast<void*>(ref), 0);
        }
    }
}

bool ZHITMAN2::Die(bool cutsequence)
{
    if (ZPlayer::Die(cutsequence))
    {
        g_pSysInput->m_controlsEnabled = false;
        RemovePianoWire();
        m_flags |= MoveDead;
        CComRead scope = ReadSceneCom("ScopeCamera");
        SendCommand(scope, REH2_REGISTER_MESSAGE("coolioOUT", 7862), 0);
        if (m_nightvisionEnabled)
        {
            ReleaseFirstPersonMode();
            m_nightvisionEnabled = false;
        }
        unsigned int menu = ReadSceneCom("rINGAMEMENU");
        SendCommand(menu, REH2_REGISTER_MESSAGE("MSG_ENABLECONTINUE", 7870), 0);
        if (cutsequence)
        {
            m_deathCut = true;
            m_deathTime = g_pSysInterface->m_frameTime + 0.5f;
            m_deathSound = 0;
            AnimHeader* anim = GetAnim("Die_Backward");
            if (anim)
                ActivateAnimSegment(anim, ZBoneAnim::StartNow, 0.0f, -1.0f, 3.0f);
            g_pSysInterface->m_timeMultiplier = 0.5f;
        }
        DisableCollision();
        DisableControls();
        ZGEOM* links = g_pSysInterface->m_engine->m_pRoot->FindGeom("TrackLinkObjects", 0);
        if (links)
            links->SendCommandRecursive(REH2_REGISTER_MESSAGE("HITMAN_DEAD", 7894), 0, 0);
        ZItem* right = GetRHandItem();
        if (right)
            right->SetState(IS_NORMAL, 0);
        SlipLHandItem();
        SlipRHandItem();
        RemoveAllActions();
        g_pSysInterface->m_actions->DeActivateMap("HitmanControl");
        g_pSysInterface->m_actions->DeActivateMap("HitmanControl3rdPerson");
        SetHeadTarget(0);
        unsigned int stress = ReadSceneCom("rStressMeter");
        SendCommand(stress, REH2_REGISTER_MESSAGE("HITMAN_DEAD", 7920), 0);
        unsigned int osd = ReadSceneCom("rOSD");
        SendCommand(osd, REH2_REGISTER_MESSAGE("DisableCUI", 7923), 0);
        unsigned int ref = ReadSceneCom("LevelControlCode");
        CLevelControl* level = static_cast<CLevelControl*>(ResolveReference(ref));
        if (level)
            level->HitmanDied();
        return true;
    }
    return false;
}

void ZHITMAN2::HandleDeathCutsequence()
{
    if (m_deathCut && g_pSysInterface->m_frameTime.secs > m_deathTime.secs)
    {
        SetContactGeom(0);
        g_pSysInterface->m_timeMultiplier = 1.0f;
        SendCommand(m_cutRef, REH2_REGISTER_MESSAGE("CutSequence_Start", 7942),
            reinterpret_cast<void*>(m_selfRef));
        if (!m_deathSound)
        {
            if (g_pSysInterface->m_sound)
            {
                g_pSysInterface->m_sound->DeleteSounds(SoundGroup::Speech);
                ZGEOM* osd = GetActionOSD();
                unsigned short command = REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", 7952);
                if (osd)
                    osd->SendCommand(osd, command, 0);
            }
            m_deathSound = PlayHMSound("*Hitman_Die*");
            ZSoundObject* sound = REH2_RESOLVE_SOUND(m_deathSound);
            if (sound)
                sound->SetActiveInRoot(true);
        }
    }
}

void ZHITMAN2::GetSpeedModifier(float* scale)
{
    vset(scale, 1.0f, 1.0f, 1.0f);
}

bool ZHITMAN2::RunOverCallBack(ZBoneAnim*, float, float, unsigned int)
{
    EnableCollision();
    Die(true);
    return true;
}

// The geometry pointer is at +1 on Windows and +4 on PS2.
#pragma pack(push, 1)
class ZMoveNotify
{
public:
    unsigned char m_unknown_0000;
    ZBaseGeom* m_geom;
};
#pragma pack(pop)

void ZHITMAN2::OnCollision(const float* delta, const float* extent, ZMoveNotify* notify)
{
    if (fast_fabs(delta[0]) < extent[0] && fast_fabs(delta[1]) < extent[1] && fast_fabs(delta[2]) < extent[2])
    {
        DisableCollision();
        ZBoneAnim* track = ActivateAnim(m_runOver, ZBoneAnim::StartNow);
        if (track)
            track->AddCallBackAlways(30.0f, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZHITMAN2::RunOverCallBack),
                g_pSysInterface->m_engine->GeomPtrToRef(notify->m_geom));
    }
}

void ZHITMAN2::UpdateAllDisplay()
{
    ZPlayer::UpdateAllDisplay();
}

unsigned int ZHITMAN2::IKTargetCallBackToId(ZTARGET::CallBack callback) const
{
    if (callback == static_cast<ZTARGET::CallBack>(&ZHITMAN2::CallBackAimInPosition))
        return 6;
    if (callback == &ZIKLNKOBJ::CallBackActionTarget)
        return 2;
    return ZIKLNKOBJ::IKTargetCallBackToId(callback);
}

ZTARGET::CallBack ZHITMAN2::IKTargetIdToCallBack(unsigned int id) const
{
    switch (id)
    {
    case 6:
        return static_cast<ZTARGET::CallBack>(&ZHITMAN2::CallBackAimInPosition);
    case 2:
        return &ZIKLNKOBJ::CallBackActionTarget;
    default:
        return ZIKLNKOBJ::IKTargetIdToCallBack(id);
    }
}

void ZHITMAN2::ForceRHandItem(ZItem* item, bool flag)
{
    if (!item)
    {
        unsigned int ref = ReadSceneCom("WeaponDisplay");
        ZGEOM* display = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (display)
        {
            CWeaponAmmo* ammo = static_cast<CWeaponAmmo*>(display->FindEvent("WeaponAmmo"));
            if (ammo)
                ammo->Clear();
        }
    }
    ZPlayer::ForceRHandItem(item, flag);
}

void ZHITMAN2::CallBackAimInPosition()
{
    m_fireAimPending = false;
    if (IsAimPossible())
    {
        ZPlayer::CallBackAimInPosition();
        m_firstPersonSince = g_pSysInterface->m_frameTime;
    }
    else
        m_firstPersonSince = g_pSysInterface->m_frameTime;
}

void ZHITMAN2::RemoveAimTarget(float time, ZTARGET::CallBack callback)
{
    m_fireAimPending = false;
    m_firstPersonSince = TIMETYPE();
    ZLNKWHANDS::RemoveAimTarget(time, callback);
}

bool ZHITMAN2::ClimbOnTruckCallBackB(ZBoneAnim*, float, float, void*)
{
    EnableCollision();
    return true;
}

void ZHITMAN2::ClimbOnTruckCallBackA(ZBoneAnim* track)
{
    DisableCollision();
    track->AddCallBackAlways(1000.0f,
        reinterpret_cast<ZLNKOBJ::BoneAnimCallBack>(&ZHITMAN2::ClimbOnTruckCallBackB), 0);
}

void ZHITMAN2::OnFootContact(const float*, const float*, bool, COLI*)
{
}

void ZHITMAN2::OnExitTruck()
{
    if (m_aim.IsEnabled())
        RemoveAimTarget(0.0f, 0);
}

void ZHITMAN2::UpdateDelayedTurn(float speed, const float* matrix)
{
    float* forward = m_turnVector;
    if (forward[0] == 0.0f && forward[1] == 0.0f && forward[2] == 0.0f)
        vcpy(forward, matrix);
    float threshold = 80.0f * (3.14159265f / 180.0f);
    float step = 1.5f * (3.14159265f / 180.0f);
    if (!IsInCutsequence() && !bool(IsDraggingBody()))
    {
        if (speed != 0.0f)
        {
            threshold = 0.0f;
            step = (speed * 0.3f + 3.0f) * (3.14159265f / 180.0f);
        }
        step *= g_pSysInterface->m_frameDelta * 60.0f;
    }
    else
    {
        step = 3.14159265f / 2.0f;
        threshold = 0.0f;
    }

    float angle = ACOS(vdot(m_turnVector, matrix));
    int sign = 1;
    if (vdot(m_turnVector, matrix + 6) > 0.0f)
        sign = -1;
    if (angle > 3.14159265f / 2.0f)
    {
        if (sign < 0)
            vcpy(m_turnVector, matrix + 6);
        else
            vneg(m_turnVector, matrix + 6);
    }
    if (m_turnSign)
    {
        if (sign != m_turnSign)
        {
            m_turnSign = 0;
            vcpy(m_turnVector, matrix);
        }
    }
    else if (angle > threshold)
        m_turnSign = sign;
    if (m_turnSign)
        vangpul(m_turnVector, m_turnVector, matrix, step);
    m_turnAngle = ACOS(vdot(m_turnVector, matrix));
    float result[9];
    vcpy(result, m_turnVector);
    vcpy(result + 3, matrix + 3);
    vcross(result + 6, result + 3, result);
    mmtmul(result, matrix);
    SetGroundBone(result);
    if (speed <= 0.0001220703125f && m_turnSign && angle < 0.1f)
        m_turnSign = 0;
}

void ZHITMAN2::SetGroupPos(const float* matrix, const float* position)
{
    ZPlayer::SetGroupPos(matrix, position);
    ZHM2CameraClass* camera = static_cast<ZHM2CameraClass*>(
        g_pSysInterface->m_engine->GeomRefToPtr(g_pSysInterface->m_currentRender->GetCamera(0)));
    if (camera->IsDerivedFrom(ZHM2CameraClass::TypeID) && camera->m_controller)
    {
        M33 cameraMatrix;
        V3 cameraPos;
        M33 playerMatrix;
        mcpy(playerMatrix, matrix);
        if (camera->m_controller->UpdateCameraPosition(cameraMatrix, cameraPos, playerMatrix))
            camera->SetRootTM(cameraMatrix, cameraPos);
    }
    if (m_frameStarted)
    {
        UpdateAutoAim();
        UpdateAimColi();
        ControlHands();
    }
}

void ZHITMAN2::MovementControl(float* matrix, float* position, float* newMatrix, float* newPosition)
{
    bool ladder = m_guide->m_onLadder;
    ZPlayer::MovementControl(matrix, position, newMatrix, newPosition);
    if (ladder && ladder != m_guide->m_onLadder)
        RemoveAimTarget(0.0f, 0);
    UpdateDelayedTurn(vdist(position, newPosition), newMatrix);
}

void ZHITMAN2::SetupControls()
{
    if (m_controls)
        delete m_controls;
    if (!g_pSysInterface->m_useGameController)
        m_controls = new ZHitman2ControlMouse(this);
    else
        m_controls = new ZHitman2ControlGamepadBase(this);
}

bool ZHITMAN2::SetupP5Controls()
{
    if (m_controls)
        delete m_controls;
    m_controls = new ZHitman2ControlP5(this);
    m_useP5 = true;
    return true;
}

void ZHITMAN2::SetupGamepadConfig(int config)
{
    m_gamepadConfig = config;
    ZActionMap* map;
    if (config == 0)
    {
        map = g_pSysInterface->m_actions->GetActionMap("HitmanGamepadConfig0");
        m_runAction = map->GetActionID("GCRun");
    }
    else if (config == 1)
        map = g_pSysInterface->m_actions->GetActionMap("HitmanGamepadConfig1");
    m_sneakAction = map->GetActionID("GCSneak");
    m_crouchAction = map->GetActionID("GCCrouch");
}

inline void ZHITMAN2::LeanOut(unsigned int direction, bool shoot)
{
    // The shooting branches test the camera stack a second time.
    if (shoot && !FirstPersonModeOnStack())
    {
        if (!(m_previousMovement & MoveLeanShoot))
            m_leanStart = g_pSysInterface->m_frameTime;
        m_flags |= MoveLeanShoot | direction;
    }
    else
    {
        if (!(m_previousMovement & direction))
            m_leanStart = g_pSysInterface->m_frameTime;
        m_flags |= direction;
    }
    m_runToggle = false;
}

void ZHITMAN2::ControlBody()
{
    m_bodyElapsed = AsSeconds(g_pSysInterface->m_frameTime - m_bodyTime);
    bool busy = g_pSysInterface->m_currentRender->m_cutSequenceCount || InCutSequence() || GetDialog();
    if (!busy)
    {
        ToggleCamera(false);
        m_controls->UpdateInput();
        ToggleAutoAim();
        ZItemWeapon* left = GetLHandWeapon();
        ZItemWeapon* right = GetRHandWeapon();
        if (!left && !right)
            m_flags &= ~MoveHoldingWeapon;
        else
            m_flags |= MoveHoldingWeapon;
        m_flags &= ~MoveBodyControl;
        m_hm2Movement &= ~0x3c;
        m_cameraPose = CameraNeutral;
        if (ControlsEnabled() && !(m_flags & MoveControlsDisabled))
        {
            bool sneak = g_pSysInterface->m_actions->CheckAction(m_sneakAction, 0);
            bool crouch = g_pSysInterface->m_actions->CheckAction(m_crouchAction, 0);
            bool leanLeft = g_pSysInterface->m_actions->CheckAction(m_leanLeft, 0);
            bool leanRight = g_pSysInterface->m_actions->CheckAction(m_leanRight, 0);
            bool shootLeft = g_pSysInterface->m_actions->CheckAction(m_shootLeft, 0);
            bool shootRight = g_pSysInterface->m_actions->CheckAction(m_shootRight, 0);
            bool lean = leanLeft || leanRight || shootLeft || shootRight;
            bool toggle = g_pSysInterface->m_actions->CheckAction(m_toggleRun, 0);
            bool run = g_pSysInterface->m_actions->CheckAction(m_runAction, 0);
            m_controls->ControlBody();
            if (toggle)
                m_runToggle ^= true;
            if (m_gamepadConfig == 1)
                m_sneak = false;
            if (sneak && !run)
            {
                if (m_gamepadConfig == 0)
                    m_sneak = !m_sneak;
                else if (m_gamepadConfig == 1)
                    m_sneak = true;
                m_runToggle = false;
            }
            if (m_sneak && lean)
                m_sneak = false;
            if (m_sneak)
                m_cameraPose = CameraSneak;

            if (shootLeft && !sneak && !(m_previousHM2Movement & HM2Crouch) && !FirstPersonModeOnStack())
                LeanOut(MoveLeanLeft, true);
            else if (shootRight && !sneak && !(m_previousHM2Movement & HM2Crouch) && !FirstPersonModeOnStack())
                LeanOut(MoveLeanRight, true);
            else if (leanLeft && !sneak && !(m_previousHM2Movement & HM2Crouch) && !FirstPersonModeOnStack())
                LeanOut(MoveLeanLeft, false);
            else if (leanRight && !sneak && !(m_previousHM2Movement & HM2Crouch) && !FirstPersonModeOnStack())
                LeanOut(MoveLeanRight, false);
            else if (crouch)
            {
                if (!(m_previousHM2Movement & HM2Crouch))
                    m_crouchStart = g_pSysInterface->m_frameTime;
                m_hm2Movement |= HM2Crouch;
                m_cameraPose = CameraCrouch;
                m_runToggle = false;
            }
            if (!(m_flags & MoveLean))
            {
                if (m_modes[0] == FirstPerson)
                    ControlBody1stPerson();
                else if (m_modes[0] == ThirdPerson)
                    ControlBodyStickCam();
            }
            if (!(m_flags & MoveBodyInput))
                m_flags |= MoveIdle;
            if ((m_previousMovement & MoveRun) && !(m_flags & (MoveRun | MoveBackward)))
            {
                float forward[3];
                vset(forward, 0.0f, 0.0f, -1.0f);
                GetRootVect(forward);
                if (vdot(forward, m_speed) > 5.0f && !m_moveStart.secs)
                    m_moveStart = g_pSysInterface->m_frameTime;
            }
            if (m_moveStart.secs)
            {
                if (m_flags & (MoveTravel | MoveBackward))
                {
                    if (g_pSysInterface->m_frameTime - m_moveStart > TIMETYPE::FromSeconds(0.16f))
                        m_moveStart = TIMETYPE();
                }
                else if (g_pSysInterface->m_frameTime - m_moveStart > TIMETYPE::FromSeconds(1.2f))
                    m_moveStart = TIMETYPE();
                else
                    m_flags |= MoveStopRun;
            }
        }
        else if (m_modes[0] == Scoped)
        {
            if (g_pSysInterface->m_actions->CheckAction(m_crouchAction, 0))
            {
                if (!(m_previousHM2Movement & HM2Crouch))
                    m_crouchStart = g_pSysInterface->m_frameTime;
                m_hm2Movement |= HM2Crouch;
                m_cameraPose = CameraCrouch;
            }
            ControlBodySniper();
        }
        if (m_forceCrouch)
            m_hm2Movement |= HM2Crouch;
        if ((m_flags & MoveDirections) && CheckActiveAnim("Change_Clothes", 0))
        {
            ExecuteCallBack("Change_Clothes");
            UpdateAllDisplay();
            ResetAllAnimBones();
        }
    }
    else
    {
        m_flags &= ~MoveBodyControl;
        m_hm2Movement &= ~0x3c;
        m_cameraPose = CameraNeutral;
        if (m_aim.IsEnabled())
            RemoveAimTarget(0.0f, 0);
        ResetFireWeapon();
    }
    if ((busy || (m_flags & MoveRun) || (m_hm2Movement & 0x10)) && (m_flags & MoveDragBody))
        DragBody(0);
    if (m_sneak)
    {
        if (m_flags & MoveRun)
            m_sneak = false;
        else if (m_hm2Movement & HM2Crouch)
            m_sneak = false;
        else
            m_flags |= MoveSneak;
    }
    if (m_lockAction && (m_flags & (MoveWalk | MoveStrafe)) && m_lockAction->GetActionId() == HitmanAction::PickLock)
    {
        m_lockAction->PostAction();
        RemoveAction(m_lockAction);
        StopAllAnims();
    }
    m_previousMovement = m_flags;
    m_previousHM2Movement = m_hm2Movement;
    if (m_blockedPose & HM2KeepSneak)
        m_cameraPose = CameraSneak;
    else if (m_blockedPose & HM2KeepCrouch)
        m_cameraPose = CameraCrouch;
    m_bodyTime = g_pSysInterface->m_frameTime;
}

void ZHITMAN2::ControlBody1stPerson()
{
    m_controls->ControlBodyTurnBase();
    m_controls->ControlBodyStrafeBase();
}

void ZHITMAN2::ControlBodyStickCam()
{
    m_controls->ControlBodyStrafeBase();
    m_controls->ControlBodyTurnBase();
}

void ZHITMAN2::ControlBodySniper()
{
    m_flags &= ~MoveBodyControl;
    m_valueD &= ~0xb0;
    m_controls->ControlBodyStrafeBase();
    if (m_flags & MoveRun)
    {
        m_flags &= ~MoveRun;
        if (m_hm2Movement & HM2RunLeft)
            m_flags |= MoveStrafeLeft;
        else if (m_hm2Movement & HM2RunRight)
            m_flags |= MoveStrafeRight;
        else
            m_flags |= MoveWalk;
    }
    m_controls->ControlBody();
    m_controls->ControlBodyTurnBase();
}

void ZHITMAN2::GetAimDirectionCamera(float* position)
{
    if (m_aimTime.secs < g_pSysInterface->m_frameTime.secs)
        UpdateAimColi();
    if (IsPosFrontHitman(m_aimResult.cp))
        vcpy(position, m_aimResult.cp);
    else
    {
        vcpy(position, m_aimResult.lp);
        vadd(position, m_aimResult.ln);
    }
}

void ZHITMAN2::ForceFacing(const float* target)
{
    if (m_dialogMovement)
        vcpy(m_dialogMovement->m_facing, target);
}

void ZHITMAN2::TurnHitmanToOrientation(float* target, bool* completed)
{
    float matrix[9], position[3], direction[3];
    GetRootTM(matrix, position);
    vsub(direction, target, matrix);
    direction[1] = 0.0f;
    AnimHeader* anim;
    float angle = (float)(atan2(direction[0], -direction[2]) * (180.0 / 3.14159265f));
    if (angle > 90.0f)
        anim = FindBestAnim("Turn*R*");
    else
        anim = FindBestAnim("Turn*L*");
    m_guideToMatPos->GuideToMatPos(target, position, anim, completed, 10.0f);
}

void ZHITMAN2::ForceFirstPersonMode()
{
    PushControlMode(FirstPerson);
    m_forcedMode = true;
}

void ZHITMAN2::ReleaseFirstPersonMode()
{
    ReleaseCameraFromForcedMode();
    RemoveAimTarget(0.0f, 0);
}

void ZHITMAN2::ForceLookAroundMode()
{
    if (m_modes[0] == FirstPerson)
        m_wasFirstPersonA = true;
    else
        m_wasFirstPersonA = false;
    PushControlMode(ThirdPerson);
    m_lookAround = true;
    m_forcedMode = true;
}

void ZHITMAN2::ReleaseLookAroundMode()
{
    m_lookAround = false;
    ReleaseCameraFromForcedMode();
}

void ZHITMAN2::ForceThirdPersonMode()
{
    if (m_modes[0] != ThirdPerson)
    {
        PushControlMode(ThirdPerson);
        SetupCameraLowPrios();
        m_forcedMode = true;
        ToggleCamera(true);
    }
}

// SLUS 0x163c90. No separate Windows wrapper is known.
inline void ZHITMAN2::ReleaseThirdPersonMode()
{
    ReleaseCameraFromForcedMode();
}

void ZHITMAN2::ReleaseCameraFromForcedMode()
{
    if (m_forcedMode)
    {
        m_forcedMode = false;
        PopControlMode();
    }
}

void ZHITMAN2::PushControlMode(unsigned int mode)
{
    for (int i = 4; i > 0; --i)
        m_modes[i] = m_modes[i - 1];
    m_modes[0] = mode;
}

unsigned int ZHITMAN2::PopControlMode()
{
    unsigned int mode = m_modes[0];
    for (int i = 0; i < 3; ++i)
        m_modes[i] = m_modes[i + 1];
    return mode;
}

bool ZHITMAN2::FirstPersonModeOnStack()
{
    for (int i = 0; i < 5; ++i)
        if (m_modes[i] == FirstPerson)
            return true;
    return false;
}

unsigned int ZHITMAN2::GetHitmanCamera() const
{
    LINKSORTREFTAB* cameras = g_pSysInterface->m_currentRender->GetCameraList();
    if (cameras)
    {
        RefRun run;
        cameras->RunInitNxtRef(&run);
        for (unsigned int ref = cameras->RunNxtRef(&run); run.link; ref = cameras->RunNxtRef(&run))
        {
            ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (camera->IsDerivedFrom(ZHM2CameraClass::TypeID))
                return ref;
        }
    }
    return 0;
}

void ZHITMAN2::ToggleCamera(bool force)
{
    if (!force)
    {
        if (m_forcedMode || m_nightvisionEnabled || m_scopeMode ||
            !g_pSysInterface->m_actions->CheckAction(m_cameraAction, 0) ||
            (IsDraggingBody() ? true : false) || m_changingClothes || m_sedationHeld || m_lock ||
            m_cameraToggleBlocked || m_lookAround)
            return;
    }
    // The invalid selector path raises a diagnostic without assigning a fallback.
    const unsigned int* modes;
    if (m_cameraSet == Simple)
        modes = ControlSchemeSimple;
    else if (m_cameraSet == Advanced)
        modes = ControlSchemeAdvanced;
    else if (m_cameraSet == Debug)
        modes = ControlSchemeDebug;
    else
    {
        ModuleDebugBreak();
    }

    unsigned int previous = m_modes[0];
    m_modes[0] = modes[++m_cameraIndex];
    SetupControlVariables(previous, m_modes[0]);
    if (!m_modes[0])
    {
        m_cameraIndex = 0;
        m_modes[0] = modes[0];
    }
    SetupCameraLowPrios();
}

void ZHITMAN2::SetupCameraLowPrios()
{
    if (m_modes[0] == ThirdPerson)
    {
        m_stickCamPriority = 1001.0f;
        m_firstPersonPriority = 0;
    }
    else if (m_modes[0] == FirstPerson)
    {
        m_stickCamPriority = 0;
        m_firstPersonPriority = 1001.0f;
    }
}

void ZHITMAN2::SetupControlVariables(unsigned int previous, unsigned int next)
{
    if (previous == FirstPerson)
        OnExitFirstPersonMode();
    if (next == FirstPerson)
    {
        RemoveHeadTarget();
        m_firstPersonSince = g_pSysInterface->m_frameTime;
    }
}

void ZHITMAN2::CalcAnimRemapNames()
{
    ZPlayer::CalcAnimRemapNames();
    GetAnims();
}

void ZHITMAN2::GetAnims()
{
    m_Stabbing = GetAnim("Stabbing");
    m_UBStabKnife1P = GetAnim("UB_Stab_Knife_1P");
    m_CutThroat = GetAnim("Cut_Throat");
    m_PunchFist = GetAnim("Punch_Fist");
    m_PunchFistDeep = GetAnim("Punch_Fist_Deep");
    m_UbPunchFistA = GetAnim("Ub_Punch_Fist");
    m_PunchGun = GetAnim("Punch_Gun");
    m_PunchRifle01 = GetAnim("Punch_Rifle_01");
    m_PunchRifle02 = GetAnim("Punch_Rifle_02");
    m_PunchRifleClose = GetAnim("Punch_Rifle_Close");
    m_UbPunchFistB = GetAnim("Ub_Punch_Fist");
    m_UBTightenFist = GetAnim("UB_Tighten_Fist");
    m_StabAxe = GetAnim("Stab_Axe");
    m_UbTightenAxe = GetAnim("Ub_Tighten_Axe");
    m_UbSwingAxe = GetAnim("Ub_Swing_Axe");
    m_UBMissAxe = GetAnim("UB_Miss_Axe");
    m_SwingAxeLow = GetAnim("Swing_Axe_Low");
    m_UbTightenClub = GetAnim("Ub_Tighten_Club");
    m_UbSwingClub = GetAnim("Ub_Swing_Club");
    m_UBMissClub = GetAnim("UB_Miss_Club");
    m_UBSwingClubLow = GetAnim("UB_Swing_Club_Low");
    m_Carrot = GetAnim("Carrot");
    m_UBHoldCarrot.anim = FindBestAnim("UB_Hold_Carrot");
    m_UBTightenCarrot.anim = FindBestAnim("UB_Tighten_Carrot");
    m_UBCarrotMiss = FindBestAnim("UB_Carrot_Miss");
    m_UbTightenCarrot01 = GetAnim("Ub_Tighten_Carrot01");
    GetSettingsFromAnim(&m_UBTightenCarrot);
    m_RetrieveSniperRifle = GetAnim("Retrieve_SniperRifle");
    m_UBAimRifle1P = FindBestAnim("UB_Aim_Rifle_1P");
    m_UBAimGun1P = FindBestAnim("UB_Aim_Gun_1P");
    m_UBAimGuns1P = FindBestAnim("UB_Aim*Guns_1P");
    m_UBHoldCaseA = GetAnim("UB_Hold_Case");
    m_UBReloadGunOnehHand = GetAnim("UB_Reload_Gun_OnehHand");
    m_UBHoldCaseRun = GetAnim("UB_Hold_Case_Run");
    m_UbHoldRifleleft = GetAnim("Ub_Hold_Rifle_left");
    m_UBdragbodylefthand = GetAnim("UB_drag_body_left_hand");
    m_PickUpCrouch = GetAnim("Pick_Up_Crouch");
    m_reloadPumpgun = FindBestAnim("*reload_shotgun");
    m_ChangeClothes = FindBestAnim("Change_Clothes");
    m_Chloroform = FindBestAnim("Chloroform");
    m_UBHoldChloroform = FindBestAnim("UB_Hold_Chloroform");
    m_UBTightenChloroform = FindBestAnim("UB_Tighten_Chloroform");
    m_UbStabInjektionA = FindBestAnim("Ub_Stab_Injektion");
    m_PickLockStart = FindBestAnim("Pick_Lock_Start");
    m_PickLockLoop = FindBestAnim("Pick_Lock_Loop");
    m_PickLockStop = FindBestAnim("Pick_Lock_Stop");
    m_UbStabInjektionB = FindBestAnim("Ub_Stab_Injektion");
    m_UbPoisonMiss = FindBestAnim("Ub_Poison_Miss");
    m_UbPrepareInjektion = FindBestAnim("Ub_Prepare_Injektion");
    m_StrangleScareCrow = GetAnim("Strangle_ScareCrow");
    m_UbHoldBox = GetAnim("Ub_Hold_Box");
    m_UbHoldPizza = GetAnim("Ub_Hold_Pizza");
    m_PlaceBombUnder = GetAnim("Place_Bomb_Under");
    m_PlaceBombFromLadder = GetAnim("Place_Bomb_From_Ladder");
    m_UbHoldSoup = GetAnim("Ub_Hold_Soup");
    m_UbHoldChampagne = GetAnim("Ub_Hold_Champagne");
    m_UbPoisonChampagne = GetAnim("Ub_Poison_Champagne");
    m_UbDetonnate = GetAnim("Ub_Detonnate");
    m_UbTakePicture = GetAnim("Ub_TakePicture");
    m_Surgery = GetAnim("Surgery");
    m_UBHoldRifle.anim = FindBestAnim("UB_Hold_Rifle");
    m_UBHoldGunRight.anim = FindBestAnim("UB_Hold_Gun_Right*");
    m_UBHoldGunBoth.anim = FindBestAnim("UB_Hold_Gun_Both*");
    m_UBHoldCaseB.anim = FindBestAnim("UB_Hold_Case");
    m_UBHoldSoup.anim = FindBestAnim("UB_Hold_Soup");
}

void ZHITMAN2::AnimEnd(const char* name, int flags)
{
    if (!(m_flags & MoveDead))
    {
        if (!strcmp(name, "Stabbing") || !strcmp(name, "Cut_Throat") || !strcmp(name, "Place_Bomb_Under"))
            m_fireLatched = false;
        ZPlayer::AnimEnd(name, flags);
    }
}

void ZHITMAN2::OnEnterFirstPersonMode()
{
    if (!m_firstPerson)
    {
        SetForcedLODLevel(3);
        g_pSysInterface->m_currentRender->m_cameraChanged = true;
        m_drawFirstPerson = true;
        m_firstPerson = true;
        m_drawInScene = false;
        SetTieAttached(false);
    }
}

void ZHITMAN2::OnExitFirstPersonMode()
{
    if (m_firstPerson)
    {
        SetForcedLODLevel(0);
        g_pSysInterface->m_currentRender->m_cameraChanged = true;
        m_drawInScene = true;
        m_drawFirstPerson = false;
        m_firstPerson = false;
        SetTieAttached(true);
        RemoveAimTarget(0, 0);
    }
}

void ZHITMAN2::CreateMovements()
{
    ZPlayer::CreateMovements();
    m_guideToMatPos = new ZHM2MovementGuideToMatPos(this, MOVEMENT_GUIDETOMATPOS);
    RegisterMovement(m_guideToMatPos);
    m_fall = new ZHM2MovementFall(this, MOVEMENT_FALL);
    RegisterMovement(m_fall);
    m_dialogMovement = new ZHM2MovementDialog(this, MOVEMENT_DIALOG);
    RegisterMovement(m_dialogMovement);

    m_baseMove = GetMovement(MOVEMENT_BASEMOVE);
    m_guide = static_cast<ZMovementGuide*>(GetMovement(MOVEMENT_GUIDE));
    m_stand = GetMovement(MOVEMENT_STAND);
}

ZMovementBase* ZHITMAN2::CreateMovementBaseMove()
{
    return new ZHM2MovementBaseMove(this, MOVEMENT_BASEMOVE);
}

ZMovementBase* ZHITMAN2::CreateMovementStand()
{
    return new ZHM2MovementStand(this, MOVEMENT_STAND);
}

ZMovementBase* ZHITMAN2::CreateMovementAction()
{
    return new ZHM2MovementAction(this, MOVEMENT_ACTION);
}

ZMovementBase* ZHITMAN2::CreateMovementGuide()
{
    return new ZHM2MovementGuide(this, MOVEMENT_GUIDE);
}

void ZHITMAN2::SetHitmanTruckExitEnabled(bool enabled)
{
    ZHM2MovementGuide* guide = static_cast<ZHM2MovementGuide*>(m_guide);
    if (guide)
    {
        guide->m_truckExitEnabled = enabled;
        if (!enabled)
            guide->m_passedTruckThreshold = false;
    }
}

void ZHITMAN2::SetAutoAimNotTarget(unsigned int ref)
{
    m_autoAim->AddNotTarget(ref);
}

bool ZHITMAN2::IsSolid(float* start, float* end)
{
    COLI hit;
    vcpy(hit.lp, start);
    vsub(hit.ln, end, start);
    hit.m_bBothSides = true;
    hit.ColiRef = 0;
    bool blocked = g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &hit, GT_StdObjs, GeomCollision::Background, ZSTDOBJ::TypeID, true, true);
    if (hit.ColiRef && g_pSysInterface->m_engine->GeomRefToBasePtr(hit.ColiRef) &&
        g_pSysInterface->m_engine->GeomRefToBasePtr(hit.ColiRef)->IsDerivedFrom(ZLNKOBJ::TypeID))
        return false;
    return blocked;
}

SREF ZHITMAN2::PlaySoundFootStep(bool right)
{
    if (g_pSysInterface->m_sound && GetShoeMaterial() &&
        (!(m_flags & MoveSneak) || (m_flags & MoveRun)) && !(m_hm2Movement & HM2Crouch))
        return ZIKLNKOBJ::PlaySoundFootStep(right);
    return 0;
}

// SLUS also retains the default constructor and stream methods. The
// streams return 1, interpreted as bool like ZHITMAN2::Save and Load.
inline CEaseInOut::CEaseInOut()
    : m_end(0.0f), m_start(0.0f), m_rate(0.0f), m_value(0.0f), m_active(false)
{
}

CEaseInOut::CEaseInOut(float start, float end, float rate)
    : m_end(end), m_start(start), m_rate(rate), m_value(0.0f), m_active(false)
{
    Reset();
}

void CEaseInOut::Reset()
{
    if (!m_active)
        m_value = m_start;
    else
        m_value = m_end;
}

#define EASE_MIN(a, b) ((a) < (b) ? (a) : (b))
#define EASE_MAX(a, b) ((a) > (b) ? (a) : (b))

void CEaseInOut::Update()
{
    if ((!m_active && fast_fabs(m_value - m_start) < 0.0001220703125f) ||
        (m_active && fast_fabs(m_value - m_end) < 0.0001220703125f))
        return;
    float frame = g_pSysInterface->m_frameDelta;
    float step;
    if (m_active)
        step = m_start < m_end ? frame * m_rate : -(frame * m_rate);
    else
        step = m_start < m_end ? -(frame * m_rate * 2.0f) : frame * m_rate * 2.0f;
    m_value += step;
    if (m_start < m_end)
        m_value = EASE_MAX(EASE_MIN(m_value, m_end), m_start);
    else
        m_value = EASE_MAX(EASE_MIN(m_value, m_start), m_end);
}

#undef EASE_MIN
#undef EASE_MAX

inline bool CEaseInOut::Save(ZSaveGame* game)
{
    *game << m_end;
    *game << m_start;
    *game << m_rate;
    *game << m_value;
    *game << m_active;
    return true;
}

inline bool CEaseInOut::Load(ZLoadGame* game)
{
    *game >> m_end;
    *game >> m_start;
    *game >> m_rate;
    *game >> m_value;
    *game >> m_active;
    return true;
}
