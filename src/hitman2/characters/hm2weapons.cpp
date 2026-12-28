#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\hm2weapons.cpp"

#include "engine/geomsbase/eventtype.h"
#include "hitman2/characters/hm2weapons.h"
#include "engine/zstdlib/zbonecontrol.h"
#include "engine/geomsextend/zitem.h"
#include "hitman2/characters/zhitman2.h"
#include "hitman2/characters/tracklnk_hm2.h"
#include "engine/geomsextend/zlnkobj.h"

#include "hitman2/characters/damage.h"
#include "engine/classinfo.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savegame.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsextend/zlnkwhands.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/dblk_inline.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

__declspec(dllexport) ZGEOMCLASSINFO ZHM2ItemTemplateWeapon_ClassInfo("ZHM2ItemTemplateWeapon", sizeof(ZHM2ItemTemplateWeapon),
    "ZItemTemplateWeapon", ZHM2ItemTemplateWeapon::TypeID, 0, 0, ZGEOMAllocator<ZHM2ItemTemplateWeapon>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZHM2ItemWeapon_ClassInfo("ZHM2ItemWeapon", sizeof(ZHM2ItemWeapon),
    "ZItemWeapon", ZHM2ItemWeapon::TypeID, 0, 0, ZGEOMAllocator<ZHM2ItemWeapon>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZExplosive_ClassInfo("ZExplosive", sizeof(ZExplosive),
    "ZSTDOBJ", 0x20041e, 0, 0, ZGEOMAllocator<ZExplosive>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZPianoWirePart_ClassInfo("ZPianoWirePart", sizeof(ZPianoWirePart),
    "ZSTDOBJ", 0x20041d, 0, 0, ZGEOMAllocator<ZPianoWirePart>::AllocOne);

ZHM2ItemTemplateWeapon::ZHM2ItemTemplateWeapon(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZItemTemplateWeapon(info, name, base)
{
}

void ZHM2ItemTemplateWeapon::CopyDataBlock(DBLK* block)
{
    ZItemTemplateWeapon::CopyDataBlock(block);
    block->NextBlock();
}

void ZHM2ItemTemplateWeapon::CopyData(const ZGEOM* source)
{
    ZItemTemplateWeapon::CopyData(source);
}

ZHM2ItemWeapon::ZHM2ItemWeapon(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZItemWeapon(info, name, base)
{
    m_precision = 0.0f;
    vzero(m_random);
    CalcRandomVector();
}

void ZHM2ItemWeapon::CopyData(const ZGEOM* source)
{
    ZItemWeapon::CopyData(source);
    if (source->IsDerivedFrom(ZHM2ItemWeapon::TypeID))
    {
        const ZHM2ItemWeapon* weapon = static_cast<const ZHM2ItemWeapon*>(source);
        m_precision = weapon->m_precision;
        vcpy(m_random, weapon->m_random);
    }
}

void ZHM2ItemWeapon::SetPrecision(float precision)
{
    m_precision = precision;
}

void ZHM2ItemWeapon::CalcRandomVector()
{
    vzero(m_random);
    m_random[0] = g_pSysInterface->FRand(REH2_SOURCE_FILE, 91) * 2.0f - 1.0f;
    m_random[1] = g_pSysInterface->FRand(REH2_SOURCE_FILE, 92) * 2.0f - 1.0f;
    m_random[2] = g_pSysInterface->FRand(REH2_SOURCE_FILE, 93) * 2.0f - 1.0f;
    vnorm(m_random);
}

bool ZHM2ItemWeapon::GetTarget(float* target) const
{
    ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(m_owner);
    if (owner->IsDerivedFrom(ZTRACKLNKHM2::TypeID) && m_precision > 1.0f / 8192.0f)
    {
        bool found = ZItemWeapon::GetTarget(target);
        float distance[3], offset[3];
        distance[0] = distance[1] = distance[2] = 0.0f;
        owner->GetRootPoint(distance);
        vsub(distance, target);
        float length = sqrt(distance[0] * distance[0] + (distance[1] * distance[1] + distance[2] * distance[2]));
        float scale = ((length - 1000.0f) * 0.001f + 1.0f) * m_precision;
        vcpy(offset, m_random);
        vscalar(offset, scale);
        vadd(target, offset);
        return found;
    }
    return ZItemWeapon::GetTarget(target);
}

ZExplosive::ZExplosive(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_armed = false;
    m_exploded = false;
    m_remove = true;
    m_range = 1000.0f;
    m_damage = 100.0f;
    m_trigger = TIMETYPE();
    m_delay = 0.0f;
    m_duration = 0.0f;
    m_stop = TIMETYPE();
    m_instantDeath = REH2_REGISTER_MESSAGE("Msg_InstantDeath", 152);
    m_bombExplode = REH2_REGISTER_MESSAGE("IKBomb_Explode", 153);
    m_damageMsg = REH2_REGISTER_MESSAGE("MSG_DAMAGE", 154);
    m_explode = REH2_REGISTER_MESSAGE("MSG_EXPLODE", 155);
    m_setDamage = REH2_REGISTER_MESSAGE("MSG_EXPLOSIVESETDAMAGE", 156);
    m_setRange = REH2_REGISTER_MESSAGE("MSG_EXPLOSIVESETRANGE", 157);
    m_setDuration = REH2_REGISTER_MESSAGE("MSG_EXPLOSIVESETEFFECTTIME", 158);
    m_stopEffect = REH2_REGISTER_MESSAGE("MSG_EXPLOSIVESTOPEFFECT", 159);
    m_force = REH2_REGISTER_MESSAGE("BombForceActivate", 160);
    m_started = false;
    m_forced = false;
}

ZExplosive::~ZExplosive() {}

void ZExplosive::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    if (block->GetType() == DataTag::ZMsg)
        block->Get(&m_activate, 1);
    if (block->GetType() == DataTag::GeomRef)
    {
        unsigned int ref;
        block->Get(&ref, 1);
        m_effect = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    }
    block->Get(&m_startEffect, 1);
    block->Get(&m_range, 1);
    block->Get(&m_damage, 1);
    block->Get(&m_remove, 1);
    block->Get(&m_delay, 1);
    ReadOptionalSoundRef(block, m_sound);
    block->NextBlock();
}

void ZExplosive::CopyData(const ZGEOM* source)
{
    const ZExplosive* other = static_cast<const ZExplosive*>(source);
    m_range = other->m_range;
    m_damage = other->m_damage;
    m_exploded = other->m_exploded;
    m_armed = other->m_armed;
    m_activate = other->m_activate;
    m_startEffect = other->m_startEffect;
    m_trigger = other->m_trigger;
    m_delay = other->m_delay;
    m_instantDeath = other->m_instantDeath;
    m_bombExplode = other->m_bombExplode;
    m_damageMsg = other->m_damageMsg;
    m_effect = other->m_effect;
    m_remove = other->m_remove;
    m_sound = other->m_sound;
    m_started = other->m_started;
    ZSTDOBJ::CopyData(source);
}

void ZExplosive::ClassInit()
{
    EnableClassCall(EventType::Command, 0);
    EnableClassCall(EventType::FrameUpdate, 0);
    ZSTDOBJ::ClassInit();
    Parent();
}

void ZExplosive::ClassFrameUpdate()
{
    if (!m_exploded && m_armed && !m_started)
    {
        ZGEOM* owner = static_cast<ZItem*>(Parent())->GetItemOwner();
        if (!owner || !owner->IsDerivedFrom(ZLNKWHANDS::TypeID))
        {
            m_started = true;
            m_trigger = g_pSysInterface->m_frameTime + m_delay;
            static_cast<ZItem*>(Parent())->GetItemTemplate()->SetItemHands(IH_NONE);
        }
    }
    if (!m_exploded && m_armed && m_started &&
        g_pSysInterface->m_frameTime.secs >= m_trigger.secs)
    {
        Explode();
        if (m_remove)
        {
            ZGEOM* parent = Parent();
            if (parent->IsDerivedFrom(ZItem::TypeID))
                delete parent;
        }
    }
    if (m_exploded && m_stop.secs > 0 && g_pSysInterface->m_frameTime.secs >= m_stop.secs)
        DeactivateEffect();
    if (m_forced)
    {
        HandleDamage();
        m_forced = false;
    }
}

int ZExplosive::ClassCommand(unsigned short command, void* data)
{
    if (command == m_force)
        m_forced = true;
    else if (command == m_activate)
        m_armed = true;
    else if (command == m_setDamage)
        m_damage = (float)(int)data;
    else if (command == m_setRange)
        m_range = (float)(int)data;
    else if (command == m_setDuration)
        m_duration = (float)(int)data;
    else if (command == m_stopEffect)
        DeactivateEffect();
    else
        return ZSTDOBJ::ClassCommand(command, data);
    return 0;
}

void ZExplosive::Explode()
{
    ZItem* item = static_cast<ZItem*>(Parent());
    ZGEOM* owner = item->GetItemOwner();
    if (owner && owner->IsDerivedFrom(ZLNKWHANDS::TypeID))
    {
        static_cast<ZLNKWHANDS*>(item->GetItemOwner())->AttachRHandItem(0);
        item->m_pBaseGeom->GetOwnerRoom();
        float matrix[9], position[3];
        item->GetRootTM(matrix, position);
        item->SetItemOwner(0, 0, true);
        item->SetRootTM(matrix, position);
    }
    HandleDamage();
    if (m_effect)
        ActivateEffect();
    SendExplodeBombEvent();
    PlaySound(m_sound);
}

void ZExplosive::HandleDamage()
{
    m_exploded = true;
    float origin[3];
    vzero(origin);
    GetRootPoint(origin);
    ZLIST* list = FindNamedList("TrackLinkObjects");
    if (list && list->m_refs)
    {
        RefRun run;
        list->m_refs->RunInitNxtRef(&run);
        for (unsigned int ref = list->m_refs->RunNxtRef(&run); run.link;
             ref = list->m_refs->RunNxtRef(&run))
        {
            ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (!target->IsDerivedFrom(ZLNKOBJ::TypeID) || !target->m_pBaseGeom->Active())
                continue;
            float position[3], direction[3];
            vcpy(position, target->m_pBaseGeom->Cen());
            target->GetRootPoint(position);
            vsub(direction, position, origin);
            float distance = vnorm(direction);
            if (distance > m_range)
                continue;
            float factor = (m_range - distance) / m_range;
            target->Parent();
            float amount;
            if (!target->IsDerivedFrom(ZHITMAN2::TypeID) && distance < m_range * 0.25)
                amount = 10000000.0f;
            else
                amount = factor * m_damage;
            ZHM2Damage damage(ZHM2Damage::Explosion, 0);
            damage.scale = amount;
            vcpy(damage.position, position);
            vcpy(damage.direction, direction);
            damage.bodyPart = BodyPart::Torso;
            target->SendCommand(m_damageMsg, &damage, 0);
        }
    }
}

inline void ZExplosive::SendExplodeDamage(ZGEOM* target, float amount)
{
    ZHM2Damage damage(ZHM2Damage::Explosion, 0);
    damage.scale = amount;
    damage.bodyPart = BodyPart::Torso;
    target->SendCommand(m_damageMsg, &damage, 0);
}

inline void ZExplosive::SendExplodeDeathEvent(ZGEOM* target, float* position)
{
    target->SendCommand(m_instantDeath, static_cast<void*>(0), 0);
    target->SendCommand(m_bombExplode, position, 0);
}

void ZExplosive::SendExplodeBombEvent()
{
    SendCommandRecursive(g_pSysInterface->m_engine->GeomPtrToRef(Parent()), m_explode, 0);
}

void ZExplosive::ActivateEffect()
{
    ZROOM* room = Parent()->m_pBaseGeom->GetOwnerRoom();
    float matrix[9], position[3];
    GetRootTM(matrix, position);
    const ZBaseGeom* current = 0;
    current = m_effect->m_pBaseGeom;
    while (current)
    {
        ZGEOM* geom = current->m_pExtraGeom;
        if (!geom->m_pBaseGeom->Active())
            geom->MakeActive();
        geom->CallEvents(EventType::Init, 0, 0, 0);
        m_effect->RecurGetNext(&current);
    }
    room->AttachGeom(m_effect, false, true);
    m_effect->SetRootTM(matrix, position);
    m_effect->MakeActive();
    m_effectRef = g_pSysInterface->m_engine->GeomPtrToRef(m_effect);
    SendCommandRecursive(g_pSysInterface->m_engine->GeomPtrToRef(m_effect), m_startEffect, 0);
    if (m_duration > 0.0f)
        m_stop = g_pSysInterface->m_frameTime + m_duration;
    else
        m_stop = TIMETYPE();
}

void ZExplosive::DeactivateEffect()
{
    m_stop = TIMETYPE();
    ZGEOM* effect = g_pSysInterface->m_engine->GeomRefToPtr(m_effectRef);
    if (effect)
        effect->MakeInactive();
}

inline void ZExplosive::InitData()
{
    if (m_effect)
        m_effect->HideRecursive(true);
}

bool ZExplosive::Save(ZSaveGame* save)
{
    if (!ZSTDOBJ::Save(save))
        return false;
    *save << m_armed;
    *save << m_exploded;
    *save << m_remove;
    *save << m_range;
    *save << m_damage;
    *save << m_delay;
    *save << m_trigger;
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_effect);
    *save << m_sound;
    *save << m_effectRef;
    *save << m_stop;
    *save << m_duration;
    *save << m_activate;
    *save << m_startEffect;
    return true;
}

bool ZExplosive::Load(ZLoadGame* load)
{
    if (!ZSTDOBJ::Load(load))
        return false;
    unsigned int ref;
    *load >> m_armed;
    *load >> m_exploded;
    *load >> m_remove;
    *load >> m_range;
    *load >> m_damage;
    *load >> m_delay;
    *load >> m_trigger;
    *load >> ref;
    *load >> m_sound;
    *load >> m_effectRef;
    *load >> m_stop;
    *load >> m_duration;
    *load >> m_activate;
    *load >> m_startEffect;
    m_effect = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    return true;
}

unsigned int ZExplosive::PlaySound(unsigned int sound)
{
    unsigned int result = 0;
    if (sound)
    {
        ZROOM* room = Parent()->m_pBaseGeom->GetOwnerRoom();
        float matrix[9], position[3];
        GetRootTM(matrix, position);
        room->GetLocalMatPos(matrix, position);
        result = room->AddSound3d(matrix, position, sound, 0, 0, 0);
    }
    return result;
}

ZPianoWirePart::ZPianoWirePart(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_active = false;
    m_part = 0;
    m_activate = REH2_REGISTER_MESSAGE("MSG_ACTIVATEPIANOWIRE", 591);
    m_deactivate = REH2_REGISTER_MESSAGE("MSG_DEACTIVATEPIANOWIRE", 592);
}

ZPianoWirePart::~ZPianoWirePart() {}

void ZPianoWirePart::ClassInit()
{
    EnableClassCall(EventType::FrameUpdate, 0);
    EnableClassCall(EventType::Command, 0);
    ZSTDOBJ::ClassInit();
}

void ZPianoWirePart::ClassInit2()
{
    if (!m_part)
        m_active = true;
    ZSTDOBJ::ClassInit2();
}

void ZPianoWirePart::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    if (block->GetType() == DataTag::Long)
        block->Get(&m_part, 1);
    block->NextBlock();
}

void ZPianoWirePart::CopyData(const ZGEOM* source)
{
    const ZPianoWirePart* part = static_cast<const ZPianoWirePart*>(source);
    m_active = part->m_active;
    m_part = part->m_part;
    ZSTDOBJ::CopyData(source);
}

void ZPianoWirePart::SetActive()
{
    m_active = true;
}

int ZPianoWirePart::ClassCommand(unsigned short command, void* data)
{
    if (command == m_activate)
    {
        if (m_part == 0)
            m_active = false;
        else if (m_part == 1 || m_part == 2)
            SetActive();
    }
    else if (command == m_deactivate)
    {
        if (m_part == 0)
            SetActive();
        else if (m_part == 1 || m_part == 2)
            m_active = false;
    }
    else
        return ZSTDOBJ::ClassCommand(command, data);
    return 0;
}

void ZPianoWirePart::OwnerDraw(ZBaseGeom* owner, unsigned int, ZRender* render, ZCAMERA* camera,
    const float* matrix, const float* position, const void*)
{
    if (!m_active)
        return;
    if (!m_part)
    {
        ZSTDOBJ::Draw(render, camera, matrix, position);
        return;
    }

    ZLNKOBJ* actor = static_cast<ZLNKOBJ*>(owner->m_pExtraGeom);
    float right[9], rightPos[3], left[9], leftPos[3];
    actor->GetBoneMatPos(right, rightPos, BoneId::RIGHT_HAND);
    actor->GetBoneMatPos(left, leftPos, BoneId::LEFT_HAND);

    vaddscalar(rightPos, right, 12.0f);
    vaddscalar(rightPos, right + 3, 2.0f);
    vaddscalar(rightPos, right + 6, 5.0f);
    vcpy(right + 3, right + 6);
    vneg(right);
    vcross(right + 6, right + 3, right);
    vneg(right, right + 6);
    vcross(right + 6, right + 3, right);
    vaddscalar(rightPos, right + 6, 5.0f);

    vaddscalar(leftPos, left, 12.0f);
    vaddscalar(leftPos, left + 3, -2.0f);
    vaddscalar(leftPos, left + 6, 5.0f);
    vcpy(left + 3, left + 6);
    vcross(left + 6, left + 3, left);
    vcpy(left, left + 6);
    vcross(left + 6, left + 3, left);
    vaddscalar(leftPos, left + 6, 5.0f);

    actor->GetRootMatPos(right, rightPos);
    actor->GetRootMatPos(left, leftPos);
    camera->GetLocalMatPos(right, rightPos);
    camera->GetLocalMatPos(left, leftPos);
    if (m_part == 1)
    {
        ZSTDOBJ::Draw(render, camera, right, rightPos);
        ZSTDOBJ::Draw(render, camera, left, leftPos);
    }
    else if (m_part == 2)
    {
        float length = vdist(rightPos, leftPos);
        float delta[3];
        vsub(delta, rightPos, leftPos);
        createmat(left, delta, 0);
        vpul(delta, rightPos, leftPos, 0.5f);
        vscalar(left, length * (1.0f / 22.0f));
        ZSTDOBJ::Draw(render, camera, left, delta);
    }
}

void ZPianoWirePart::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    if (camera && m_active)
        ZSTDOBJ::Draw(render, camera, matrix, position);
}

bool ZPianoWirePart::Save(ZSaveGame* save)
{
    if (!ZSTDOBJ::Save(save))
        return false;
    *save << m_active;
    *save << m_part;
    return true;
}

bool ZPianoWirePart::Load(ZLoadGame* load)
{
    if (!ZSTDOBJ::Load(load))
        return false;
    *load >> m_active;
    *load >> m_part;
    return true;
}
