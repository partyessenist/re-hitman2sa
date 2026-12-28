#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsextend\\zplayer.cpp"

#include "zplayer.h"
#include "engine/geomsbase/eventtype.h"
#include "movemodify.h"
#include "hitman2/camera/hm2cameraclass.h"
#include "engine/geomsextend/zactor.h"
#include "engine/zstdlib/collisionresponse.h"
#define REH2_OUT_OF_LINE_TIME_SUBTRACTION
#include "engine/timetype_math.inl"
#include "engine/zstdlib/extpolymath.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/zstdlib/consolecommand.h"
#include "engine/audio/audio.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/geomsbase/zroom.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/zbasegeom_inline.h"
#include "engine/system/actions.h"
#include "engine/zstdlib/dblk_inline.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/eventsbase/cuicommand_inline.h"
#include "engine/drawing/zbonemodifybase.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/drawing/renderbase.h"
#include "engine/drawing/baseprim.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/sysinput.h"
#include "engine/zstdlib/ccom.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/zstdlib/zbasegeom.h"
#include "zlnkwhands_inline.h"
#include "engine/zstdlib/zanimfile.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/zmath.h"
#include <string.h>
#include "engine/zstdlib/zmath_inline.h"
#include "zlnksound_inline.h"
#include "zmovement_inline.h"

float ZPlayer::m_fGodMode = 0.0f;
float ZPlayer::m_fDisplayCollisionInfo = 0.0f;

// Only Windows registers GiveAll in the player constructor. The class name is provisional.
class CPlayerGiveAllCommand : public CConsoleCommand
{
public:
    CPlayerGiveAllCommand(char* name, char* help, ZPlayer* player);

    virtual void Execute(char* value);

private:
    ZPlayer* m_player;
};

__declspec(dllexport) ZGEOMCLASSINFO ZPlayer_ClassInfo("ZPlayer", sizeof(ZPlayer), "ZLNKWHANDS", ZPlayer::TypeID, 0, 0, 0);

ZPlayer::ZPlayer(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZLNKWHANDS(info, name, base)
{
    m_showRoom = false;
    m_roomBox = 0;
    vset(m_lastDisplacement, 0.0f, 0.0f, 0.0f);
    m_lastDistance = 0.0f;
    m_time = TIMETYPE(0);
    m_hasPushBox = false;
    vset(m_collisionOffset, 0.0f, -2.6f, 0.0f);
    memset(&m_impact, 0, sizeof(m_impact));
    m_lastMovement = 0;
    m_activeMovement = 0;
    memset(m_movements, 0, sizeof(m_movements));
    m_groundContact = false;
    m_pushDepth = 0;
    m_controlsDisabled = 0;
    g_pSysInput->m_controlsEnabled = true;
    m_collisionDisabled = 0;
    m_controlsEnabled = true;
    m_collisionEnabled = true;
    m_displayCollisionBounds = false;
    m_pool = new LINKREFTAB(32,
        (sizeof(ZActor::MovePoolEntry) + sizeof(REF) - 1) / sizeof(REF));
    g_pSysInterface->m_engine->GetSceneCom()->SetVal("lPoolRefTab", reinterpret_cast<int>(m_pool));
    m_disableT1 = false;
    vset(m_speed, 0.0f, 0.0f, 0.0f);
    vset(m_exSpeed, 0.0f, 0.0f, 0.0f);
    m_flags = MoveIdle;
    m_fireTargets = new LINKREFTAB(8, sizeof(V3) / sizeof(REF));
    mreset(m_contactMatrix);
    vset(m_contactPosition, 0.0f, 0.0f, 0.0f);
    m_savedContact = 0;
    m_centerOffset = 100.0f;
    m_initialized = false;
    m_enterItemRange = REH2_REGISTER_MESSAGE("MSG_ENTERITEMRANGE", 93);
    m_leaveItemRange = REH2_REGISTER_MESSAGE("MSG_LEAVEITEMRANGE", 94);
    m_setBomb = REH2_REGISTER_MESSAGE("SetBomb", 95);
    m_dragDeadBody = REH2_REGISTER_MESSAGE("DragdeadBody", 96);
    m_carryDeadBody = REH2_REGISTER_MESSAGE("CarryDeadBody", 97);
    m_destroyDrag = REH2_REGISTER_MESSAGE("MSG_DESTROYDRAG", 98);
    m_enableControls = REH2_REGISTER_MESSAGE("msg_EnableControls", 99);
    m_disableControls = REH2_REGISTER_MESSAGE("msg_DisableControls", 100);
    m_moveModify = REH2_REGISTER_MESSAGE("MSG_MOVEMODIFY", 101);
    m_godCommand = new CConsoleCommandVar("God", "When set, Hero is immortal", &m_fGodMode);
    g_pSysInterface->RegisterCommand(m_godCommand);
    m_collisionInfoCommand = new CConsoleCommandVar("PlayerCollisionInfo",
        "When set, Hero displays collision ibfo", &m_fDisplayCollisionInfo);
    g_pSysInterface->RegisterCommand(m_collisionInfoCommand);
    m_giveAllCommand = new CPlayerGiveAllCommand("GiveAll", "Gives all available items to Hero", this);
    g_pSysInterface->RegisterCommand(m_giveAllCommand);
    m_showRoomCommand = new CConsoleCommandBool("ShowHeroRoom",
        "When enabled, the name of the Hero's parent room is displayed on screen.", &m_showRoom);
    g_pSysInterface->RegisterCommand(m_showRoomCommand);
    DragBody(0);
    m_soundSet = 0;
    m_notifyFootstep = true;
    m_useToeBones = true;
}

ZPlayer::~ZPlayer()
{
    for (unsigned int i = 0; i <= m_lastMovement; ++i)
        delete m_movements[i];
    delete m_fireTargets;
    if (m_pool)
    {
        delete m_pool;
        g_pSysInterface->m_engine->GetSceneCom()->RemoveVal("lPoolRefTab", 0);
    }
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_collisionInfoCommand);
    delete m_collisionInfoCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_godCommand);
    delete m_godCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_giveAllCommand);
    delete m_giveAllCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_showRoomCommand);
    delete m_showRoomCommand;
}

bool ZPlayer::Save(ZSaveGame* game)
{
    if (!ZLNKWHANDS::Save(game))
        return false;

    *game << m_dragBody;
    *game << m_flags;
    *game << m_groundContact;
    *game << m_speed;
    *game << m_exSpeed;
    *game << m_contactMatrix;
    *game << m_contactPosition;
    *game << m_pushFromMatrix;
    *game << m_pushFromPosition;
    *game << m_pushToMatrix;
    *game << m_pushToPosition;
    *game << m_pushSize;
    *game << m_hasPushBox;
    *game << m_time;
    *game << m_savedContact;
    *game << m_savedCenterMatrix;
    *game << m_savedCenterPosition;
    *game << m_disableT1;
    *game << m_collisionEnabled;
    *game << m_controlsEnabled;
    *game << m_displayCollisionBounds;
    *game << m_collisionDisabled;
    *game << m_controlsDisabled;
    *game << m_pushDepth;
    *game << m_soundSet;
    *game << m_lastDisplacement;
    *game << m_lastDistance;

    for (unsigned int i = 1; i <= m_lastMovement; ++i)
        if (m_movements[i])
            m_movements[i]->Save(game);
    *game << m_activeMovement;
    return true;
}

bool ZPlayer::Load(ZLoadGame* game)
{
    if (!ZLNKWHANDS::Load(game))
        return false;

    *game >> m_dragBody;
    *game >> m_flags;
    *game >> m_groundContact;
    *game >> m_speed;
    *game >> m_exSpeed;
    *game >> m_contactMatrix;
    *game >> m_contactPosition;
    *game >> m_pushFromMatrix;
    *game >> m_pushFromPosition;
    *game >> m_pushToMatrix;
    *game >> m_pushToPosition;
    *game >> m_pushSize;
    *game >> m_hasPushBox;
    *game >> m_time;
    *game >> m_savedContact;
    *game >> m_savedCenterMatrix;
    *game >> m_savedCenterPosition;
    *game >> m_disableT1;
    *game >> m_collisionEnabled;
    *game >> m_controlsEnabled;
    *game >> m_displayCollisionBounds;
    *game >> m_collisionDisabled;
    *game >> m_controlsDisabled;
    *game >> m_pushDepth;
    *game >> m_soundSet;
    *game >> m_lastDisplacement;
    *game >> m_lastDistance;

    vset(m_centerSize, 35.0f, 100.0f, 35.0f);
    CreateMovements();
    for (unsigned int i = 1; i <= m_lastMovement; ++i)
        if (m_movements[i])
            m_movements[i]->Load(game);
    *game >> m_activeMovement;
    m_initialized = true;
    m_time = g_pSysInterface->m_frameTime;
    return true;
}

void ZPlayer::CopyDataBlock(DBLK* block)
{
    ZLNKWHANDS::CopyDataBlock(block);
    m_soundSet = 0;
    ReadOptionalSoundRef(block, m_soundSet);
    block->NextBlock();
    m_pBaseGeom->SetControl(0, GeomCollision::Background);
    CreateExData();
    ZGEOM* parent = Parent();
    parent->m_pBaseGeom->SetControl(0, GeomCollision::Background);
}

void ZPlayer::CopyData(const ZGEOM* source)
{
    ZLNKOBJ::CopyData(source);
    m_pBaseGeom->SetControl(0, GeomCollision::Background);
    ZGEOM* parent = Parent();
    parent->m_pBaseGeom->SetControl(0, GeomCollision::Background);
}

void ZPlayer::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    ZLNKOBJ::Draw(render, camera, matrix, position);
    if (m_displayCollisionBounds)
    {
        float axes[9], center[3], top[3], bottom[3];
        GetCenterMatPos(axes, center);
        vcpy(top, center);
        vcpy(bottom, center);
        camera->GetLocalMatPos(axes, center);
        render->DrawSpherePrim(axes, center, m_centerSize);
        top[1] -= m_centerSize[1];
        bottom[1] -= m_centerOffset;
        camera->GetLocalPoint(top);
        camera->GetLocalPoint(bottom);
        render->DrawLinePrim(top, bottom, BasePrim::PlayerLine);
    }
}

void ZPlayer::PushState()
{
    if (!m_pushDepth++)
    {
        RemoveTargets();
        GetRootCenter(m_savedCenterMatrix, m_savedCenterPosition);
        m_savedContact = GetContactGeom();
        ZGEOM* contact = g_pSysInterface->m_engine->GeomRefToPtr(m_savedContact);
        if (contact)
            contact->GetLocalMatPos(m_savedCenterMatrix, m_savedCenterPosition);
        else
            m_savedContact = 0;
        ZIKLNKOBJ::PushState();
        DisableControls();
    }
}

void ZPlayer::PopState()
{
    if (!--m_pushDepth)
    {
        ZIKLNKOBJ::PopState();
        StopAllAnims();
        EnableControls();
        if (m_savedContact)
        {
            ZGEOM* contact = g_pSysInterface->m_engine->GeomRefToPtr(m_savedContact);
            if (contact)
            {
                contact->GetRootMatPos(m_savedCenterMatrix, m_savedCenterPosition);
                MoveCenterToMatPos(m_savedCenterMatrix, m_savedCenterPosition);
            }
        }
        else
            MoveCenterToMatPos(m_savedCenterMatrix, m_savedCenterPosition);
    }
}

// The GetSuit return type is provisional. The Windows body folds with a zero getter.
unsigned int ZPlayer::GetSuit()
{
    return 0;
}

void ZPlayer::DisplayCollisionsBounds(bool enabled)
{
    m_displayCollisionBounds = enabled;
}

void ZPlayer::DisableT1()
{
    m_disableT1 = true;
}

void ZPlayer::EnableT1()
{
    m_disableT1 = false;
}

void ZPlayer::DisableCollision()
{
    memset(&m_impact, 0, sizeof(m_impact));
    ++m_collisionDisabled;
    m_collisionEnabled = false;
}

void ZPlayer::EnableCollision()
{
    if (!--m_collisionDisabled)
        m_collisionEnabled = true;
}

void ZPlayer::DisableControls()
{
    if (!m_controlsDisabled)
    {
        SendCUICommand(this, "MSG_CUILOCK", REH2_SOURCE_FILE, 341);
        g_pSysInput->m_controlsEnabled = false;
    }
    ++m_controlsDisabled;
    m_controlsEnabled = false;
    m_flags |= MoveControlsDisabled;
}

void ZPlayer::EnableControls()
{
    if (!--m_controlsDisabled)
    {
        m_controlsEnabled = true;
        m_flags &= ~MoveControlsDisabled;
        SendCUICommand(this, "MSG_CUIUNLOCK", REH2_SOURCE_FILE, 357);
        g_pSysInput->m_controlsEnabled = true;
    }
}

bool ZPlayer::Die(bool)
{
    if (m_fGodMode)
        return false;
    return true;
}

void ZPlayer::AnimEnd(const char*, int flags)
{
    if (flags & ZBoneAnim::NotifyMovement)
        GetMovement(m_activeMovement)->AnimEnd();
}

void ZPlayer::GetSettingsFromAnim(ZAnimDefs* defs) const
{
    AnimHeader* anim = defs->anim;
    if (!anim)
    {
        defs->speed = 0.0f;
        defs->frames = 0;
        vset(defs->cycleDist, 0.0f, 0.0f, 0.0f);
        return;
    }
    vcpy(defs->cycleDist, anim->CycleDist);
    float cycle[3];
    vcpy(cycle, defs->cycleDist);
    cycle[1] = 0.0f;
    float len = vlen(cycle);
    defs->frames = AnimFrameSpan(anim);
    defs->speed = len / (defs->frames * 2.4f);
}

void ZPlayer::CalcAnimRemapNames()
{
    ZLNKWHANDS::CalcAnimRemapNames();
    for (unsigned int i = m_lastMovement; i; --i)
        if (m_movements[i])
            m_movements[i]->GetAnims();
}

void ZPlayer::ClassInit2()
{
    ZLNKWHANDS::ClassInit2();
    for (unsigned int i = 1; i <= m_lastMovement; ++i)
        if (m_movements[i])
            m_movements[i]->ClassInit2();
}

void ZPlayer::ClassInit()
{
    SetController(Controller0);
    CreateMovements();
    ZLNKWHANDS::ClassInit();
    m_boneModifier->SetPlayer();
    EnableClassCall(EventType::FrameUpdate, 1000);
    float matrix[9], position[3];
    GetRootTM(matrix, position);
    vset(m_centerSize, 35.0f, 100.0f, 35.0f);
    m_initialized = true;
    MoveToMatPos(matrix, position);
    m_pBaseGeom->CalcMaxMin();
}

static inline void SendDragEnd(const REF& ref, int line)
{
    ZGEOM* previous = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (previous)
        previous->SendCommand(REH2_REGISTER_MESSAGE("MSG_DRAGEND", line), 0, 0);
}

void ZPlayer::DragBody(ZGEOM* body)
{
    if (!(m_flags & MoveDragOrCarry))
    {
        m_dragBody = 0;
        if (body)
        {
            GetLHandItemType();
            m_flags |= MoveDragBody;
            body->SendCommand(REH2_REGISTER_MESSAGE("MSG_DRAGSTART", 480),
                reinterpret_cast<void*>(g_pSysInterface->m_engine->GeomPtrToRef(this)), 0);
            m_dragBody = g_pSysInterface->m_engine->GeomPtrToRef(body);
        }
    }
    else
    {
        m_flags &= ~MoveDragOrCarry;
        SendDragEnd(m_dragBody, 489);
        m_dragBody = 0;
        if (body)
            DragBody(body);
    }
}

void ZPlayer::CarryBody(ZGEOM* body)
{
    if (!(m_flags & MoveDragOrCarry))
    {
        m_dragBody = 0;
        if (body && !GetLHandItemType())
        {
            m_flags |= MoveCarryBody;
            SendCommand(body, REH2_REGISTER_MESSAGE("MSG_DRAGSTART2", 505),
                reinterpret_cast<void*>(9));
            m_dragBody = g_pSysInterface->m_engine->GeomPtrToRef(body);
        }
    }
    else
    {
        m_flags &= ~MoveDragOrCarry;
        SendDragEnd(m_dragBody, 514);
        m_dragBody = 0;
        if (body)
            CarryBody(body);
    }
}

void ZPlayer::GetDefaultCenterSize(float* size)
{
    vcpy(size, m_centerSize);
}

void ZPlayer::PositionCollisionBox(ZCollisionBox* box, ZBaseGeom* geom, const float* start, const float* end)
{
    float half[3], size[3], center[3], position[3], matrix[9];
    if (end)
        vsub(half, end, start);
    else
        vset(half, 0.0f, 0.0f, 0.0f);
    vscalar(half, 0.5f);
    vadd(center, half, start);
    vabs(half);
    GetDefaultCenterSize(size);
    vadd(half, size);
    half[0] += 15.0f;
    half[1] += 30.0f;
    half[2] += 15.0f;
    if (m_hasPushBox)
    {
        half[0] += 50.0f;
        half[2] += 50.0f;
    }
    mreset(matrix);
    if (geom)
    {
        geom->GetRootTM(matrix, position);
        TransformBox(matrix, half);
    }
    box->SetBox(matrix, center, half);
}

float ZPlayer::CheckMoveObjectTorso(float* outPosition, float* outMatrix, ZBaseGeom* geom,
    const float* fromMatrix, const float* fromPosition, const float* toMatrix,
    const float* toPosition, const float* matrix, const float* position)
{
    float y = vdot(fromMatrix + 3, toMatrix + 3);
    float z = vdot(fromMatrix, toMatrix);
    float dot = vdot(fromMatrix + 6, toMatrix + 6);
    if (dot > y)
        dot = y;
    if (dot > z)
        dot = z;
    float angle = ACOS(dot);
    float distance = vdist(fromPosition, toPosition);
    float positionStep = 1.0f;
    float angleStep = 1.0f;
    if (distance != 0.0f)
        positionStep = 0.5f / distance;
    if (fast_fabs(angle) > 1.0f / 8192.0f)
        angleStep = 0.017453292f / angle;
    float step = positionStep < angleStep ? positionStep : angleStep;
    if (step > 0.5f)
        step = 0.5f;
    else if (step < 0.0001f)
        step = 0.0001f;

    float t = 0.0f;
    float increment = 1.0f;
    float result = 0.0f;
    vcpy(outPosition, fromPosition);
    mcpy(outMatrix, fromMatrix);
    if (geom->GetType() & GeomType::Group)
        ModuleDebugBreak();
    else if ((geom->GetType() & GeomType::StdObj) && (geom->Control() & GeomCollision::Hero))
    {
        float basis[9], center[3];
        mcpy(basis, matrix);
        vcpy(center, position);
        geom->Parent()->GetLocalMatPos(basis, center);
        do
        {
            if (!(increment > step))
                break;
            float axes[9], point[3], local[3], relative[9], last[9];
            t = increment + t;
            mpul(axes, fromMatrix, toMatrix, t);
            vpul(point, fromPosition, toPosition, t);
            vsub(local, center, point);
            vmtmul(local, axes);
            mmtmul(relative, basis, axes);
            unsigned int primitive = geom->Prim();
            if (g_pSysInterface->m_renderer->m_collision->CheckSphereCollision(
                primitive, 32, local, relative, m_centerSize))
            {
                mcpy(last, axes);
                t -= increment;
            }
            else
            {
                result = t;
                vcpy(outPosition, point);
                mcpy(outMatrix, axes);
            }
            increment *= 0.5f;
        } while (t != 1.0f);
    }
    return result;
}

bool g_bBomb = false;

int ZPlayer::ClassCommand(unsigned short command, void* data)
{
    if (!m_initialized)
        return 0;
    if (command == m_drop || command == m_pickup || command == m_reloadMessage
        || command == m_pushButton)
        DragBody(0);
    else if (command == m_dragDeadBody)
    {
        ZGEOM* body = g_pSysInterface->m_engine->GeomRefToPtr((unsigned int)data);
        DragBody(body);
    }
    else if (command == m_carryDeadBody)
    {
        ZGEOM* body = g_pSysInterface->m_engine->GeomRefToPtr((unsigned int)data);
        CarryBody(body);
    }
    else if (command == m_enterItemRange)
        AddNearItem((unsigned int)data);
    else if (command == m_leaveItemRange)
        RemoveNearItem((unsigned int)data);
    else if (command == m_moveModify)
    {
        if (m_flags & MoveDead)
            return 0;
        float matrix[9], position[3], size[3], newMatrix[9];
        GetCenterSphere(matrix, position, size);
        SPlayerMoveModify* move = (SPlayerMoveModify*)data;
        if (move->amount > 1.0f)
        {
            if (g_pSysInterface->m_engine->GeomRefToBasePtr(GetContactGeom()) == move->geom)
            {
                unsigned int ref = ReadSceneCom("MainCamera");
                ZHM2CameraClass* camera = static_cast<ZHM2CameraClass*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
                if (!camera || !camera->IsDerivedFrom(ZHM2CameraClass::TypeID))
                    return 0;
                unsigned int contact = g_pSysInterface->m_engine->GeomPtrToRef(move->geom);
                ZBaseGeom* geom = move->geom;
                if (!m_collisionEnabled)
                {
                    float camSize[3], camMatrix[9], camPosition[3];
                    vcpy(camSize, geom->Size());
                    camera->GetRootTM(camMatrix, camPosition);
                    geom->GetLocalMatPos(camMatrix, camPosition);
                    vabs(camPosition);
                    if (camPosition[0] < camSize[0] && camPosition[1] < camSize[1] && camPosition[2] < camSize[2])
                    {
                        camera->m_contact = contact;
                        return 0;
                    }
                }
                if (camera->m_contact == contact)
                    camera->m_contact = 0;
                return 0;
            }

            ZCollisionBox* box = g_pSysInterface->m_renderer->m_collision->LockCollisionBox(0, 0);
            PositionCollisionBox(box, 0, position, 0);
            box->SetPushBox(move->toMatrix, move->toPosition, move->size);
            float oldPosition[3];
            vcpy(oldPosition, position);
            if (box->PushSphereOut(position, size))
            {
                float delta[3];
                vsub(delta, move->toPosition, move->fromPosition);
                if (m_collisionEnabled && vlen(delta) / g_pSysInterface->m_frameDelta > 10.0f)
                {
                    vmtmul(delta, move->fromMatrix);
                    float extent[3], point[3], basis[9], world[3];
                    vcpy(extent, move->size);
                    int axis = 0;
                    if (extent[0] < extent[1])
                        axis = 1;
                    if (extent[axis] < extent[2])
                        axis = 2;
                    vset(point, 0, 0, 0);
                    if (delta[axis] > 0.0f)
                    {
                        float* component = &point[axis];
                        *component = extent[axis] + *component;
                    }
                    else
                        point[axis] -= extent[axis];
                    extent[axis] = 20.0f;
                    mcpy(basis, move->toMatrix);
                    vcpy(world, move->toPosition);
                    vmmul(delta, point, basis);
                    vadd(world, delta);
                    box->SetPushBox(basis, world, extent);
                    vcpy(world, oldPosition);
                    if (box->PushSphereOut(world, size))
                    {
                        g_pSysInterface->m_renderer->m_collision->UnlockCollisionBox(box);
                        Die(true);
                        SetContactGeom(g_pSysInterface->m_engine->GeomPtrToRef(move->geom));
                        return 0;
                    }
                }
            }
            if (vdist(oldPosition, position) > 50.0f)
                SetContactGeom(g_pSysInterface->m_engine->GeomPtrToRef(move->geom));
            else
            {
                mcpy(m_pushFromMatrix, move->fromMatrix);
                vcpy(m_pushFromPosition, move->fromPosition);
                mcpy(m_pushToMatrix, move->toMatrix);
                vcpy(m_pushToPosition, move->toPosition);
                vcpy(m_pushSize, move->size);
                m_hasPushBox = true;
            }
            g_pSysInterface->m_renderer->m_collision->UnlockCollisionBox(box);
        }
        else
        {
            float result[3];
            float amount = CheckMoveObjectTorso(result, newMatrix, move->geom, move->fromMatrix, move->fromPosition,
                move->toMatrix, move->toPosition, matrix, position);
            move->result = amount;
            vcpy(move->toPosition, result);
            mcpy(move->toMatrix, newMatrix);
            move->modified = true;
        }
        return 0;
    }
    else if (command == m_destroyDrag)
    {
        ZGEOM* body = g_pSysInterface->m_engine->GeomRefToPtr(m_dragBody);
        DragBody(0);
        if (body)
            delete body->Parent();
    }
    else if (command == m_enableControls)
        EnableControls();
    else if (command == m_disableControls)
        DisableControls();
    else if (command == m_setBomb)
        g_bBomb = data != 0;
    ZLNKWHANDS::ClassCommand(command, data);
    return 0;
}

const char* ZPlayer::GetAnimNameFromCollision(SIKBoneCollision* collision, bool, int)
{
    return CollisionAnimation(collision);
}

void ZPlayer::ClassFrameUpdate()
{
    m_time = g_pSysInterface->m_frameTime;
    if (m_disableT1)
    {
        ZIKLNKOBJ::ClassFrameUpdate();
        return;
    }
    if (m_initialized)
    {
        M33 matrix;
        V3 position;
        ZGEOM* parent = Parent();
        if (!(parent->m_pBaseGeom->Control() & BaseGeomControl::Hidden))
        {
            DebugControl();
            UpdatePoolGeoms();
            ControlBody();
            UpdateAnimationsAndGroundLink();
            M33 nextMatrix;
            V3 nextPosition;
            GetCenterMatPos(matrix, position);
            mcpy(nextMatrix, matrix);
            vcpy(nextPosition, position);
            MovementControl(matrix, position, nextMatrix, nextPosition);
            CalcBonesFromMotion(matrix, position, nextMatrix, nextPosition);
            UpdateAction();
            SetGroupPos(nextMatrix, nextPosition);
            float dt = g_pSysInterface->m_frameDelta * 60.0f;
            if (dt != 0.0f)
                dt = 1.0f / dt;
            vsub(m_lastDisplacement, nextPosition, position);
            m_lastDistance = vdot(nextMatrix, matrix);
            if (m_lastDistance < 0.0f)
                m_lastDistance = 0.0f;
            m_lastDistance = (1.0f - m_lastDistance) * dt;
            vscalar(m_lastDisplacement, dt);
            UpdateTargets();
            UpdateFootDust();
            SetMainRoom();
            return;
        }
    }
    UpdatePoolGeoms();
}

float ZPlayer::GetLastFrameMovedDistance(float* distance)
{
    vcpy(distance, m_lastDisplacement);
    if (m_lastDistance < 1.0f / 8192.0f)
        return 0.0f;
    return m_lastDistance;
}

void ZPlayer::SetMainRoom()
{
}

bool ZPlayer::GetActiveAnimMovement(float* matrix, float* position) const
{
    if (!CheckBoneMotion(0))
        return false;
    mcpy(matrix, m_groundMatrix);
    vcpy(position, m_groundPosition);
    return true;
}

bool ZPlayer::UseMovementAnimation()
{
    if (!CheckBoneMotion(0))
        return false;
    if (GetBoneControl(0) & ZBoneAnim::BlockMovementAnim)
        return false;
    return true;
}

bool ZPlayer::IsMoveBlocked(AnimHeader* anim, const float*, const float* position,
                            const float* newMatrix, const float* newPosition)
{
    if (anim)
    {
        if ((m_flags & MoveTravel) && vlen2(m_speed) < 0.2f)
            return true;
        float cycle[3];
        cycle[0] = anim->CycleDist[0];
        cycle[1] = 0.0f;
        cycle[2] = anim->CycleDist[2];
        float length = vnorm(cycle);
        if (length)
        {
            float move[3];
            if (MovementCycleAdvance(move, position, newMatrix, newPosition, cycle, length) < 0.0005f)
                return true;
        }
    }
    else if ((m_flags & MoveTravel) && vlen2(m_speed) < 0.2f)
        return true;
    return false;
}

ZMovementBase* ZPlayer::SolveActiveMovement(const float* matrix, const float* position)
{
    if (UseMovementAnimation())
        return GetMovement(MOVEMENT_ANIMATION);
    for (unsigned int i = m_lastMovement; i; --i)
    {
        if (m_movements[i] && m_movements[i]->WantControl(matrix, position, m_speed))
        {
            if (GetMovement(m_activeMovement)->TerminateControl())
            {
                GetMovement(m_activeMovement)->RemoveControl();
                SetActiveMovement(i);
                GetMovement(m_activeMovement)->GotControl();
            }
            break;
        }
    }
    return GetMovement(m_activeMovement);
}

void ZPlayer::MovementControl(float* matrix, float* position, float* newMatrix, float* newPosition)
{
    ZMovementBase* movement = SolveActiveMovement(matrix, position);
    char buffer[0x18000];
    ZCollisionBox* box = g_pSysInterface->m_renderer->m_collision->LockCollisionBox(
        buffer, sizeof(buffer));
    movement->m_collision = box;
    float step = 1.0f / g_pSysInterface->m_movementRate;
    TIMETYPE time = g_pSysInterface->m_frameTime - g_pSysInterface->m_frameDelta;
    TIMETYPE last = time;

    ZGEOM* contact = g_pSysInterface->m_engine->GeomRefToPtr(GetContactGeom());
    ZBaseGeom* parent = 0;
    if (contact)
        parent = contact->m_pBaseGeom->GetDynamicParent();
    float up[3];
    vset(up, 0.0f, 1.0f, 0.0f);
    if (contact && parent)
    {
        float axes[9], center[3];
        parent->GetRootTM(axes, center);
        vcpy(up, axes + 3);
        vsub(position, m_contactPosition);
        vmtmul(position, m_contactMatrix);
        mmtmul(matrix, m_contactMatrix);
        vmmul(position, axes);
        mmmul(matrix, axes);
        vadd(position, center);
    }

    vpul(matrix + 3, matrix + 3, up, 0.1f);
    vnorm(matrix + 3);
    vcross(matrix + 6, matrix + 3, matrix);
    vnorm(matrix + 6);
    vcross(matrix, matrix + 6, matrix + 3);
    float currentMatrix[9], currentPosition[3];
    mcpy(currentMatrix, matrix);
    vcpy(currentPosition, position);
    for (;;)
    {
        time += TIMETYPE::FromSeconds(step);
        float tolerance = step * 0.1f;
        if (time > g_pSysInterface->m_frameTime - tolerance)
            time = g_pSysInterface->m_frameTime;
        PositionCollisionBox(box, 0, currentPosition, 0);
        if (m_hasPushBox)
        {
            float pushMatrix[9], pushPosition[3];
            float fraction = FrameDifference(time, g_pSysInterface->m_frameTime - g_pSysInterface->m_frameDelta);
            fraction /= g_pSysInterface->m_frameDelta;
            mpul(pushMatrix, m_pushFromMatrix, m_pushToMatrix, fraction);
            vpul(pushPosition, m_pushFromPosition, m_pushToPosition, fraction);
            box->SetPushBox(pushMatrix, pushPosition, m_pushSize);
        }
        if (m_collisionEnabled)
            box->GetStrips(GeomCollision::Hero);
        float dt = FrameDifference(time, last);
        movement->OverrideFrameTime(time, dt);
        box->OverrideFrameTime(time, dt);
        movement->Move(currentMatrix, currentPosition, newMatrix, newPosition, m_speed);
        if (time.secs == g_pSysInterface->m_frameTime.secs)
            break;
        mcpy(currentMatrix, newMatrix);
        vcpy(currentPosition, newPosition);
        last = time;
    }

    m_hasPushBox = false;
    ZBaseGeom* next = 0;
    if (contact)
        next = contact->m_pBaseGeom;
    if (!(m_flags & MoveDead))
        next = box->GetDynamicContactGeom(&m_impact, next);
    if (next)
    {
        if (contact)
            contact->m_pBaseGeom->GetDynamicParent();
        next->GetDynamicParent();
        ZGEOM* geom = next->m_pExtraGeom;
        SetContactGeom(g_pSysInterface->m_engine->GeomPtrToRef(geom));
    }
    m_flags &= ~MoveStairs;
    if (box->GetStairsBaseGeom(&m_impact, newPosition, m_centerSize[1] + 10.0f))
    {
        if (m_speed[1] > 0.0f)
            m_flags |= MoveStairsUp;
        else
            m_flags |= MoveStairsDown;
    }

    box->OverrideFrameTime(TIMETYPE(0), 0.0f);
    movement->OverrideFrameTime(TIMETYPE(0), 0.0f);
    g_pSysInterface->m_renderer->m_collision->UnlockCollisionBox(box);
    vset(m_exSpeed, 0.0f, 0.0f, 0.0f);
}

// VC6 emits the tick subtraction just after MovementControl and the
// integer constructor. Keep the three calls in the float overload.
#undef REH2_OUT_OF_LINE_TIME_SUBTRACTION
#define REH2_DEFINE_TIME_SUBTRACTION
#include "engine/timetype_math.inl"
#undef REH2_DEFINE_TIME_SUBTRACTION

void ZPlayer::SetContactGeom(unsigned int geom)
{
    ZGEOM* contact = g_pSysInterface->m_engine->GeomRefToPtr(geom);
    if (contact)
    {
        ZBaseGeom* parent = contact->m_pBaseGeom->GetDynamicParent();
        if (parent)
            parent->GetRootTM(m_contactMatrix, m_contactPosition);
        if (GetContactGeom() != geom)
            m_contactGeom = geom;
    }
    else
        m_contactGeom = 0;
}

void ZPlayer::UpdateAllDisplay()
{
}

void ZPlayer::UpdatePoolGeoms()
{
    vset(m_exSpeed, 0.0f, 0.0f, 0.0f);
    if (!m_pool)
        return;

    float point[3];
    float separation[3];
    CCollisionResponse response;
    float axes[9], matrix[9], center[3], savedMatrix[9];
    GetCenterMatPos(matrix, center);
    vcpy(m_exSpeed, m_speed);
    mcpy(savedMatrix, matrix);
    float top = center[1] + m_centerSize[1];
    float bottom = center[1] - m_centerSize[1];
    if (m_pool)
    {
        RefRun run;
        m_pool->RunInitNxtRef(&run);
        for (unsigned int* ref = (unsigned int*)m_pool->RunNxtRefPtr(&run); ref;
             ref = (unsigned int*)m_pool->RunNxtRefPtr(&run))
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(*ref);
            if (!geom)
            {
                m_pool->RunDelRef(&run);
                continue;
            }

            ZActor::MovePoolEntry* entry = reinterpret_cast<ZActor::MovePoolEntry*>(ref + 1);
            if (geom->m_pBaseGeom->Control() & BaseGeomControl::Hidden)
            {
                geom->SetRootTM(entry->matrix, entry->position);
                continue;
            }

            if (entry->active && m_collisionEnabled)
            {
                float position[3];
                geom->GetRootTM(axes, position);
                vsub(point, entry->position, center);
                point[1] = 0.0f;
                float radius = entry->radius + 30.0f;
                if (vlen2(point) < radius * radius &&
                    position[1] + geom->m_pBaseGeom->Cen()[1] - geom->m_pBaseGeom->Size()[1] < top &&
                    position[1] + geom->m_pBaseGeom->Cen()[1] + geom->m_pBaseGeom->Size()[1] > bottom)
                {
                    vnorm(point);
                    float velocity[3];
                    vsub(velocity, entry->position, position);
                    response.Init(500.0f, entry->weight);
                    response.Collide(m_exSpeed, velocity, point, 0.0f);
                    vadd(point, position, velocity);
                    vsub(separation, point, center);
                    separation[1] = 0.0f;
                    if (entry->weight >= 10000.0f)
                    {
                        vadd(separation, center, m_exSpeed);
                        vsub(separation, point);
                        separation[1] = 0.0f;
                        float length = vnorm(separation);
                        if (length < entry->radius + 30.0f)
                        {
                            vaddscalar(separation, point, separation, entry->radius + 30.0f);
                            separation[1] = position[1];
                            vsub(m_exSpeed, separation, center);
                        }
                    }
                    else
                    {
                        float length = vnorm(separation);
                        if (length < entry->radius + 30.0f)
                        {
                            vaddscalar(point, center, separation, entry->radius + 30.0f);
                            point[1] = entry->position[1];
                        }
                    }
                }
                else
                    vcpy(point, entry->position);
            }
            else
                vcpy(point, entry->position);
            geom->SetRootTM(entry->matrix, point);
        }
    }
    vsub(m_exSpeed, m_speed);
}

void ZPlayer::SetDialog(bool dialog)
{
    if (!dialog && GetDialog())
        StopAllAnims();
    ZLNKWHANDS::SetDialog(dialog);
}

void ZPlayer::SetRootTM(const float* matrix, const float* position)
{
    Parent()->SetRootTM(matrix, position);
}

void ZPlayer::MoveCenterToMatPos(const float* matrix, const float* position)
{
    float center[3], axes[9];
    vcpy(center, position);
    mcpy(axes, matrix);
    if (!GetCutSequence())
    {
        char buffer[0x18000];
        ZCollisionBox* box = g_pSysInterface->m_renderer->m_collision->LockCollisionBox(
            buffer, sizeof(buffer));
        ZMovementBase* movement = GetMovement(MOVEMENT_STAND);
        movement->m_collision = box;
        float start[3], end[3];
        vcpy(start, center);
        start[1] += 50.0f;
        vcpy(end, center);
        end[1] -= 50.0f;
        PositionCollisionBox(box, 0, start, end);
        box->GetStrips(GeomCollision::Hero);
        float speed[3];
        vset(speed, 0.0f, 0.0f, 0.0f);
        SetContactGeom(0);
        if (movement->CheckMovingSphereCollision(&m_impact, start, end, speed))
        {
            vcpy(center, end);
            SetGroundContact(true);
        }
        else
            SetGroundContact(false);
        vset(m_speed, 0.0f, 0.0f, 0.0f);
        g_pSysInterface->m_renderer->m_collision->UnlockCollisionBox(box);
    }
    SetGroupPos(axes, center);
    UpdateTargets();
}

void ZPlayer::MoveToMatPos(const float* matrix, const float* position)
{
    float center[3];
    vcpy(center, position);
    center[1] += m_centerOffset;
    MoveCenterToMatPos(matrix, center);
}

void ZPlayer::SetActiveUpperBody(float time)
{
    if (!(m_flags & MoveWalkOrRun))
        time = 0.0f;
    unsigned int flags = 0;
    AnimHeader* anim = GetCurrentUBAnim(&flags);
    if (anim)
        SetBoneFrameBlend(anim, time, anim->GetBlendTime(), false, flags);
}

void ZPlayer::ResetAllAnimBones()
{
    ZLNKOBJ::ResetAllAnimBones();
}

void ZPlayer::CalcBonesFromMotion(const float* first, const float* second, const float* third, const float* fourth)
{
    m_boneModifier->ResetFrames();
    if (!UseMovementAnimation())
    {
        AnimHeader* anim = 0;
        float time = GetMovement(m_activeMovement)->GetActiveAnim(&anim, first, second, third, fourth);
        if (anim && !(m_flags & MoveDead))
        {
            SetBoneFrameBlend(anim, time, GetMovement(m_activeMovement)->BlendInSpeed(anim), false, 0);
            if (!GetMovement(m_activeMovement)->DisableUpperBody())
                SetActiveUpperBody(time);
        }
    }
}

inline void ZPlayer::AddFireTarget(unsigned int ref, float* position)
{
    DragBody(0);
    if (!ref)
        ref = g_pSysInterface->m_engine->GeomPtrToRef(g_pSysInterface->m_engine->m_pRoot);
    if (m_fireTargets->Count() == 8)
        m_fireTargets->DelRefPtr(m_fireTargets->GetRefPtrNr(0));
    vcpy(reinterpret_cast<float*>(m_fireTargets->Add(ref)), position);
}

void ZPlayer::RemoveFireTarget()
{
    if (m_fireTargets->Count())
        m_fireTargets->DelRefPtr(m_fireTargets->GetRefPtrNr(0));
}

inline unsigned int ZPlayer::GetFireTarget(float* position) const
{
    if (m_fireTargets)
    {
        RefRun run;
        m_fireTargets->RunInitNxtRef(&run);
        for (REF* entry = m_fireTargets->RunNxtRefPtr(&run); entry;
             entry = m_fireTargets->RunNxtRefPtr(&run))
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(*entry);
            if (geom)
            {
                vcpy(position, reinterpret_cast<float*>(entry + 1));
                geom->GetRootPoint(position);
                return *entry;
            }
            m_fireTargets->RunDelRef(&run);
        }
    }
    return 0;
}

void ZPlayer::CallBackAimInPosition()
{
    SetRHandItemState(IS_ACTIVATE);
    ZItemWeapon* right = GetRHandWeapon();
    ZItemWeapon* left = GetLHandWeapon();
    if (right && left)
    {
        int typeR = right->GetWeaponTemplate()->GetWeaponType();
        int typeL = left->GetWeaponTemplate()->GetWeaponType();
        if ((typeR == ZItemTemplateWeapon::Pistol || typeR == ZItemTemplateWeapon::Revolver) &&
            (typeL == ZItemTemplateWeapon::Pistol || typeL == ZItemTemplateWeapon::Revolver))
        {
            right->PlayHalfVolume(true);
            left->PlayHalfVolume(true);
            SetLHandItemState(IS_ACTIVATE);
        }
        else
        {
            right->PlayHalfVolume(false);
            left->PlayHalfVolume(false);
        }
    }
    unsigned int osd = ReadSceneCom("rOSD");
    if (osd)
        SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_UPDATEITEMINFO", 1426), 0);
    RemoveFireTarget();
}

bool __fastcall CheckPointInsideBox(const float* point, const float* matrix, const float* center, const float* size)
{
    float local[3];
    vsub(local, point, center);
    vmmul(local, matrix);
    if (fast_fabs(local[0]) > size[0] || fast_fabs(local[1]) > size[1] || fast_fabs(local[2]) > size[2])
        return false;
    return true;
}

void ZPlayer::AddNearItem(unsigned int item)
{
    m_nearItems.Add(item);
}

void ZPlayer::RemoveNearItem(unsigned int item)
{
    int index = m_nearItems.Find(item);
    if (index != -1)
        m_nearItems.RemoveAt(index);
}

unsigned int ZPlayer::GetNearestEnemy(const float* offset, const float* size)
{
    unsigned int nearest = 0;
    float distance = 1.0e38f;
    float matrix[9], center[3], shift[3];
    GetRootCenter(matrix, center);
    vmmul(shift, offset, matrix);
    vadd(center, shift);

    REFTAB32 list;
    ZBaseGeom* geoms[2048];
    unsigned int count = g_pSysInterface->m_renderer->m_collision->GetGeomsInBox(
        geoms, geoms + 2048, GT_Groups, matrix, center, size, GeomCollision::Shot, false, true, true);
    for (unsigned int i = 0; i != count; ++i)
    {
        ZGEOM* geom = geoms[i]->m_pExtraGeom;
        if (geom && geom->IsDerivedFrom(ZGROUP::TypeID))
        {
            ZActor* actor = static_cast<ZActor*>(static_cast<ZGROUP*>(geom)->FindGeom("ground", 0));
            if (actor && actor->IsDerivedFrom(ZActor::TypeID) && actor->GetActorState())
            {
                float actorMatrix[9], position[3];
                actor->GetRootCenter(actorMatrix, position);
                if (CheckPointInsideBox(position, matrix, center, size))
                {
                    float d = vdist(center, position);
                    if (distance > d)
                    {
                        nearest = g_pSysInterface->m_engine->GeomPtrToRef(actor);
                        distance = d;
                    }
                }
            }
        }
    }
    return nearest;
}

void ZPlayer::SetGroupPos(const float* matrix, const float* position)
{
    float groupPosition[3];
    vaddscalar(groupPosition, position, matrix + 3, -m_centerOffset);
    Parent()->SetRootTM(matrix, groupPosition);
}

void ZPlayer::GetRootCenter(float* matrix, float* position) const
{
    GetCenterMatPos(matrix, position);
}

void ZPlayer::GetCenterMatPos(float* matrix, float* position) const
{
    GetRootTM(matrix, position);
    vaddscalar(position, matrix + 3, m_centerOffset);
}

void ZPlayer::GetCenterSphere(float* matrix, float* position, float* size) const
{
    GetCenterMatPos(matrix, position);
    vcpy(size, m_centerSize);
}

SREF ZPlayer::PlayHMSound(char* name) const
{
    if (m_soundSet && g_pSysInterface->m_sound)
        return PlayLinkSound(this, m_soundSet, name);
    return 0;
}

void ZPlayer::ReloadLHandItem(ZItem*)
{
    DragBody(0);
}

void ZPlayer::ReloadRHandItem(ZItem*)
{
    DragBody(0);
}

void ZPlayer::ForceLHandItem(ZItem* item, bool force)
{
    int type = GetLHandItemType();
    if (!force && type != IH_NONE)
    {
        if (type == IH_ONEHANDED)
            AddAction(HandAction::PutLeft, 0);
        else
            AddAction(HandAction::DropLeft, 0);
        return;
    }
    AttachForcedItem(item, LeftHand);
}

void ZPlayer::ForceRHandItem(ZItem* item, bool force)
{
    int type = GetRHandItemType();
    if (!force && type != IH_NONE)
    {
        if (type == IH_ONEHANDED)
            AddAction(HandAction::PutRight, 0);
        else
            AddAction(HandAction::DropRight, 0);
        return;
    }
    AttachForcedItem(item, RightHand);
}

void ZPlayer::RegisterMovement(ZMovementBase* movement)
{
    unsigned int id = movement->m_id;
    m_movements[id] = movement;
    if (m_lastMovement < id)
        m_lastMovement = id;
}

void ZPlayer::SetActiveMovement(unsigned int id)
{
    m_activeMovement = id;
}

ZMovementBase* ZPlayer::GetMovement(unsigned int id) const
{
    return m_movements[id];
}

void ZPlayer::CreateMovements()
{
    for (unsigned int i = 0; i != m_lastMovement; ++i)
        delete m_movements[i];
    memset(m_movements, 0, sizeof(m_movements));

    RegisterMovement(CreateMovementAnimation());
    RegisterMovement(CreateMovementBaseMove());
    RegisterMovement(CreateMovementStand());
    RegisterMovement(CreateMovementGuide());
    RegisterMovement(CreateMovementAction());
    SetActiveMovement(MOVEMENT_STAND);
}

ZMovementBase* ZPlayer::CreateMovementBaseMove()
{
    return new ZMovementBaseMove(this, MOVEMENT_BASEMOVE);
}

ZMovementBase* ZPlayer::CreateMovementStand()
{
    return new ZMovementStand(this, MOVEMENT_STAND);
}

ZMovementBase* ZPlayer::CreateMovementGuide()
{
    return new ZMovementGuide(this, MOVEMENT_GUIDE);
}

ZMovementBase* ZPlayer::CreateMovementAction()
{
    return new ZMovementAction(this, MOVEMENT_ACTION);
}

ZMovementBase* ZPlayer::CreateMovementAnimation()
{
    return new ZMovementAnimation(this, MOVEMENT_ANIMATION);
}

void ZPlayer::DebugControl()
{
    if (g_pSysInterface->m_actions->CheckAction("CheatMove", 0))
    {
        ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(
            g_pSysInterface->m_currentRender->GetCamera(0)));
        if (camera)
        {
            COLI collision;
            vset(collision.lp, 0.0f, 0.0f, 0.0f);
            camera->GetRootPoint(collision.lp);
            SScreenSelect select;
            if (camera->GetScreenSelect(
                &select, false, GeomCollision::Background | GeomCollision::Shot | GeomCollision::Coli3, 0.0f))
            {
                float center[3], matrix[9];
                vcpy(center, select.p0);
                mreset(matrix);
                center[1] += 120.0f;
                char buffer[0x18000];
                ZCollisionBox* box = g_pSysInterface->m_renderer->m_collision->LockCollisionBox(
                    buffer, sizeof(buffer));
                PositionCollisionBox(box, 0, center, center);
                box->GetStrips(GeomCollision::Hero);
                bool hit = box->CheckSphereCollision(matrix, center, m_centerSize);
                g_pSysInterface->m_renderer->m_collision->UnlockCollisionBox(box);
                if (!hit)
                    MoveToMatPos(matrix, select.p0);
            }
        }
    }
    if (g_pSysInterface->m_actions->CheckAction("ToggleDebugDisplay", 0))
    {
        if (DisplayGround(true))
        {
            DisplayGround(false);
            DisplayCollisionsBounds(false);
        }
        else
            DisplayCollisionsBounds(true);
    }
    if (m_showRoom)
    {
        unsigned int i = 0;
        SBaseGeomRoomList* rooms = Parent()->m_pBaseGeom->GetRoomList();
        if (rooms)
        {
            for (; i != rooms->Count(); ++i)
            {
                MYSTR name = rooms->GetRoomNr(i)->CalcTotalName(false);
                char* leaf = strrchr(name, '/');
                if (!leaf)
                    leaf = name;
                g_pSysInterface->m_currentRender->GetSizeY();
            }
        }
        for (; i < 6; ++i)
            g_pSysInterface->m_currentRender->GetSizeY();
        ZROOM* room = Parent()->m_pBaseGeom->GetOwnerRoom();
        float matrix[9], position[3], center[3], size[3];
        room->m_pBaseGeom->GetCen(center);
        room->GetRootVect(center);
        room->GetRootTM(matrix, position);
        vadd(center, position);
        room->m_pBaseGeom->GetSize(size);
        if (m_roomBox)
            g_pSysInterface->m_engine->m_pRoot->ModifyBox(m_roomBox, matrix, center, size, 0xaa8800, false);
        else
            m_roomBox = g_pSysInterface->m_engine->m_pRoot->AddBox(matrix, center, size, 0xaa8800, false);
    }
    else if (m_roomBox)
    {
        g_pSysInterface->m_currentRender->GetSizeY();
        g_pSysInterface->m_engine->m_pRoot->RemoveBox(m_roomBox);
        m_roomBox = 0;
    }
}

bool ZPlayer::ShouldEmitFootDust() const
{
    if (ZIKLNKOBJ::ShouldEmitFootDust() && (m_flags & MoveRun) && GetGroundContact()
        && vlen2(m_lastDisplacement) > 10.0)
        return true;
    return false;
}

void CPlayerGiveAllCommand::Execute(char*)
{
    m_player->SendCommand(REH2_REGISTER_MESSAGE("MSG_GIVEALLITEMS", 1861), 0, 0);
}

CPlayerGiveAllCommand::CPlayerGiveAllCommand(char* name, char* help, ZPlayer* player)
    : CConsoleCommand(name, help), m_player(player)
{
}

// SLUS names the word after ZPlayer's registration literal.
// Its Windows owner, type and position are inferred.
int Link_T1Obj;
