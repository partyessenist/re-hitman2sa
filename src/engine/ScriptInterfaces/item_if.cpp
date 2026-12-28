#define REH2_SOURCE_FILE "Z:\\code\\engine\\ScriptInterfaces\\item_if.cpp"

#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/geomsbase/zgeomfriend.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsextend/zitem.h"
#include "engine/geomsextend/zlnkwhands.h"
#include "engine/geomsextend/itemgroups_inline.h"
#include "engine/ScriptInterfaces/script_factory.h"
#include "item_if.h"
#include "engine/ScriptInterfaces/script_stack.h"
#include "engine/ScriptInterfaces/script_string_result.h"

DEFINE_CALL_TABLE(ZScriptItemInterface_t, 50)

ZScriptItemInterface_t::ZScriptItemInterface_t(int) {}

ZScriptItemInterface_t::~ZScriptItemInterface_t() {}

ZScriptItemInterface_t::ZScriptItemInterface_t(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
    : OpaqueType_t(serial, buffer)
{
    fromSerial(serial, buffer);
}

DEFINE_SCRIPT_SERIALIZATION(ZScriptItemInterface_t)

void ZScriptItemInterface_t::collectOpaqueInfo(OpaqueObjectSerialBuffer_t&) {}

DEFINE_GLOBAL_FACTORY(ZScriptItemInterface_t, pGlobalItemIf)

OpaqueType_t* __fastcall ZScriptItemInterface_t::produce(int)
{
    if (!pGlobalItemIf)
    {
        // Both platforms pass 12 here, independently of the caller.
        pGlobalItemIf = new ZScriptItemInterface_t(12);
        pGlobalItemIf->buildCMM();
        return pGlobalItemIf;
    }
    return pGlobalItemIf->referenceCopy();
}

void ZScriptItemInterface_t::consume(OpaqueType_t*)
{
    pGlobalItemIf->cleanCMM();
    delete pGlobalItemIf;
    pGlobalItemIf = 0;
}

void ZScriptItemInterface_t::clean() { pGlobalItemIf = 0; }

DEFINE_SINGLETON_METHODS(ZScriptItemInterface_t)

void ZScriptItemInterface_t::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(CreateItem, "CreateItem", "SceneRef result", "String a");
    REGISTER_SCRIPT_CALL(DestroyItem, "DestroyItem", "Int a", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetRef, "GetRef", "SceneRef result", "SceneRef ref, String sZItem2Name");
    REGISTER_SCRIPT_CALL(GetName, "GetName", "String a", "SceneRef ref");
    REGISTER_SCRIPT_CALL(CheckSetOwner, "CheckSetOwner", "Int result", "SceneRef owner, SceneRef item");
    REGISTER_SCRIPT_CALL(SetOwner, "SetOwner", "Int a", "SceneRef owner, SceneRef item");
    REGISTER_SCRIPT_CALL(GetOwner, "GetOwner", "SceneRef result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(SetPosRel, "SetPosRel",
        "Int a", "Int object, Int item, Float x, Float y, Float z, Float dirX, Float dirY, Float dirZ");
    REGISTER_SCRIPT_CALL(AttachRHand, "AttachRHand", "Int a", "SceneRef actor, SceneRef item");
    REGISTER_SCRIPT_CALL(DetachRHand, "DetachRHand", "Int a", "SceneRef actor, SceneRef item");
    REGISTER_SCRIPT_CALL(AttachLHand, "AttachLHand", "Int a", "SceneRef actor, SceneRef item");
    REGISTER_SCRIPT_CALL(AttachItem, "AttachItem", "Int a", "Int rObject, Int rItem");
    REGISTER_SCRIPT_CALL(IsItemAttached, "IsItemAttached", "Int a", "Int rActor, Int rObject, String sZItem2Name");
    REGISTER_SCRIPT_CALL(TransferItem, "TransferItem", "Int a", "SceneRef source, SceneRef dest, SceneRef item");
    REGISTER_SCRIPT_CALL(PickUpItem, "PickUpItem", "", "SceneRef actor, SceneRef item");
    REGISTER_SCRIPT_CALL(GetLHandItem, "GetLHandItem", "SceneRef result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetRHandItem, "GetRHandItem", "SceneRef result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(AddSeeAbleItem, "AddSeeableItem", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(DelSeeAbleItem, "DelSeeableItem", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(EnablePickup, "EnablePickup", "", "SceneRef item, Int enabled");
    REGISTER_SCRIPT_CALL(PlayItemSound, "PlayItemSound", "SoundRef result", "SceneRef item, Int id");
}

DEFINE_SCRIPT_DISPATCH(ZScriptItemInterface_t)

void ZScriptItemInterface_t::AddSeeAbleItem(OpaqueCallParameters_t& args)
{
    ZLIST* track = FindNamedList("TrackLinkObjects");
    track->SendCommand(track, REH2_REGISTER_MESSAGE("Msg_ObjectAdd", 134), reinterpret_cast<void*>((*args.input)[0].value));
}

// Windows and PS2 both register Msg_ObjectAdd here as well.
void ZScriptItemInterface_t::DelSeeAbleItem(OpaqueCallParameters_t& args)
{
    ZLIST* track = FindNamedList("TrackLinkObjects");
    track->SendCommand(track, REH2_REGISTER_MESSAGE("Msg_ObjectAdd", 142), reinterpret_cast<void*>((*args.input)[0].value));
}

static inline ZGEOM* GetValidGeom(unsigned int ref, unsigned int type)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!geom)
        return 0;
    return geom->IsDerivedFrom(type) ? geom : 0;
}

ZItem* ZScriptItemInterface_t::GetValidItem(unsigned int ref) const
{
    return static_cast<ZItem*>(GetValidGeom(ref, ZItem::TypeID));
}

ZIKLNKOBJ* ZScriptItemInterface_t::GetValidIKLnkObj(unsigned int ref) const
{
    return static_cast<ZIKLNKOBJ*>(GetValidGeom(ref, ZLNKWHANDS::TypeID));
}

static inline bool CheckHandOwner(ZLNKWHANDS* actor, ZItem* item)
{
    ZGEOM* owner = item->GetItemOwner();
    if (owner == actor->Parent() || owner == actor)
        return true;
    // Both virtual calls survive on the failure path.
    ZGeomFriend parent(actor->Parent());
    ZGeomFriend info(item->GetItemTemplate());
    return false;
}

static inline void SetScriptOwner(OpaqueCallParameters_t& args, ZItem* item)
{
    ZGEOM* actor = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    ZGROUP* parent = 0;
    if (actor)
        parent = static_cast<ZGROUP*>(actor->Parent());
    item->SetItemOwner((*args.input)[0].value, parent, true);
    (*args.output)[0] = 1;
}

void ZScriptItemInterface_t::CreateItem(OpaqueCallParameters_t& args)
{
    ZGROUP* items = ItemsGroup();
    ZGROUP* weapons = WeaponsGroup();
    WriteInt((*args.output)[0], 0);
    if (!items && !weapons)
        return;
    ZItemTemplate* info;
    if (items)
        info = static_cast<ZItemTemplate*>(items->FindGeom((*args.input)[0].getConstStringValue(), 0));
    else
        info = static_cast<ZItemTemplate*>(weapons->FindGeom((*args.input)[0].getConstStringValue(), 0));
    if (!info)
    {
        (*args.input)[0].getConstStringValue();
        return;
    }
    ZItem* item = info->CreateItem(g_pSysInterface->m_engine->m_pRoot);
    unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(item);
    if (!ref)
        (*args.input)[0].getConstStringValue();
    StackEntry(args.output, 0).setInt(ref);
}

void ZScriptItemInterface_t::DestroyItem(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    if (geom && geom->IsDerivedFrom(ZItem::TypeID))
    {
        delete geom;
        (*args.output)[0] = 1;
    }
}

void ZScriptItemInterface_t::GetRef(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    if (!target)
        return;

    REFTAB32 list;
    target->SendCommand(REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 305), &list, 0);
    RefRun it;
    list.RunInitNxtRef(&it);
    for (unsigned int ref = list.RunNxtRef(&it); it._RunPtr; ref = list.RunNxtRef(&it))
    {
        ZItem* item = REH2_RESOLVE_ITEM(ref);
        if (!item)
            continue;
        const char* text = (*args.input)[1].getConstStringValue();
        ZGeomFriend info(item->GetItemTemplate());
        const char* name = info.m_pName;
        if (!stricmp(name, text))
            (*args.output)[0].setInt(ref);
    }
}

void ZScriptItemInterface_t::GetName(OpaqueCallParameters_t& args)
{
    OpaqueType_t* result = NewStringResult(args);
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    if (geom)
    {
        if (geom->IsDerivedFrom(ZItem::TypeID))
        {
            ZGeomFriend info(static_cast<ZItem*>(geom)->GetItemTemplate());
            result->setStringValue(info.m_pName);
        }
        else
        {
            // The PS2 path constructs the pair and leaves the string empty.
            ZGeomFriend info(geom);
        }
    }
    ReturnStringResult(args, result);
}

void ZScriptItemInterface_t::CheckSetOwner(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[1].value);
    if (!geom || !geom->IsDerivedFrom(ZItem::TypeID))
        return;
    ZItem* item = static_cast<ZItem*>(geom);
    if (item->GetItemOwner())
        return;
    SetScriptOwner(args, item);
}

void ZScriptItemInterface_t::SetOwner(OpaqueCallParameters_t& args)
{
    WriteInt((*args.output)[0], 0);
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[1].value);
    if (!geom || !geom->IsDerivedFrom(ZItem::TypeID))
        return;
    ZItem* item = static_cast<ZItem*>(geom);
    ZGEOM* owner = item->GetItemOwner();
    if (!(*args.input)[0].value && owner)
    {
        float matrix[9], position[3];
        item->GetRootTM(matrix, position);
        owner->m_pBaseGeom->GetOwner(true)->AttachGeom(item, false, true);
        item->SetRootTM(matrix, position);
    }
    SetScriptOwner(args, item);
}

void ZScriptItemInterface_t::GetOwner(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    if (geom && geom->IsDerivedFrom(ZItem::TypeID))
    {
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(static_cast<ZItem*>(geom)->GetItemOwner());
        (*args.output)[0].setInt(ref);
    }
}

void ZScriptItemInterface_t::SetPosRel(OpaqueCallParameters_t& args)
{
    WriteInt((*args.output)[0], 0);
    ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[1].value);
    if (!item || !item->IsDerivedFrom(ZItem::TypeID))
        return;
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    if (!geom)
        return;

    float matrix[9], position[3], direction[3], size[3];
    // Both executables read argument 3 for both Y and Z.
    vset(position, (*args.input)[2].number, (*args.input)[3].number, (*args.input)[3].number);
    vset(direction, (*args.input)[4].number, (*args.input)[5].number, (*args.input)[6].number);
    vnorm(direction);
    geom->GetRootPoint(position);
    geom->GetRootVect(direction);
    createmat(matrix, direction, 0);
    item->m_pBaseGeom->GetSize(size);
    item->GetRootVect(size);
    if (geom->m_pBaseGeom->Active())
        g_pSysInterface->m_engine->GeomPtrToRef(geom->Parent());
    item->SetRootTM(matrix, position);
    WriteInt(StackEntry(args.output, 0), 1);
}

void ZScriptItemInterface_t::GetLHandItem(OpaqueCallParameters_t& args)
{
    ZLNKWHANDS* actor = static_cast<ZLNKWHANDS*>(GetValidIKLnkObj((*args.input)[0].value));
    if (actor)
    {
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(actor->GetLHandItem());
        (*args.output)[0].setInt(ref);
    }
    else
        (*args.output)[0] = 0;
}

void ZScriptItemInterface_t::GetRHandItem(OpaqueCallParameters_t& args)
{
    ZLNKWHANDS* actor = static_cast<ZLNKWHANDS*>(GetValidIKLnkObj((*args.input)[0].value));
    if (actor)
    {
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(actor->GetRHandItem());
        (*args.output)[0].setInt(ref);
    }
    else
        (*args.output)[0] = 0;
}

void ZScriptItemInterface_t::AttachRHand(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZLNKWHANDS* actor = static_cast<ZLNKWHANDS*>(GetValidIKLnkObj((*args.input)[0].value));
    if (!actor)
        return;
    ZItem* item = GetValidItem((*args.input)[1].value);
    if (!item)
        return;
    if (!CheckHandOwner(actor, item))
        return;
    item->Hide(false);
    item->MakeActive();
    actor->ForceRHandItem(item, false);
    (*args.output)[0] = 1;
}

void ZScriptItemInterface_t::AttachLHand(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZLNKWHANDS* actor = static_cast<ZLNKWHANDS*>(GetValidIKLnkObj((*args.input)[0].value));
    if (!actor)
        return;
    ZItem* item = GetValidItem((*args.input)[1].value);
    if (!item)
        return;
    if (!CheckHandOwner(actor, item))
        return;
    item->Hide(false);
    item->MakeActive();
    actor->ForceLHandItem(item, false);
    (*args.output)[0] = 1;
}

void ZScriptItemInterface_t::DetachRHand(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZGEOM* link = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    if (!link || !link->IsDerivedFrom(ZLNKWHANDS::TypeID))
        return;
    ZLNKWHANDS* actor = static_cast<ZLNKWHANDS*>(link);
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[1].value);
    if (!geom || !geom->IsDerivedFrom(ZItem::TypeID))
        return;
    ZItem* item = static_cast<ZItem*>(geom);
    if (!CheckHandOwner(actor, item))
        return;
    actor->AttachRHandItem(0);
    (*args.output)[0] = 1;
}

void ZScriptItemInterface_t::AttachItem(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[1].value);
    if (!geom || !geom->IsDerivedFrom(ZItem::TypeID))
        return;
    ZGEOM* actor = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    if (actor)
    {
        unsigned short msg = REH2_REGISTER_MESSAGE("PlaceItem", 984);
        actor->SendCommand(actor, msg, reinterpret_cast<void*>((*args.input)[1].value));
    }
}

void ZScriptItemInterface_t::IsItemAttached(OpaqueCallParameters_t& args)
{
    // Both builds check the output slot here and leave it alone on failure.
    (*args.output)[0];
    ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[1].value);
    if (!owner)
        return;
    ZGROUP* items = ItemsGroup();
    if (!items)
        return;
    ZGEOM* item = items->FindGeom((*args.input)[2].getConstStringValue(), 0);
    if (!item)
    {
        (*args.input)[2].getConstStringValue();
        return;
    }

    CCom values;
    values.SetVal("rWhosChecking", (unsigned int)(*args.input)[0].value, CCOM_TYPE_GEOMREF);
    values.SetVal("rCheckForItemGroup", ConvPtr(item), CCOM_TYPE_GEOMREF);
    owner->SendCommand(owner, REH2_REGISTER_MESSAGE("MSG_CHECKFORITEMINPLACE", 1039), &values);
    (*args.output)[0] = (int)values.GetVal("rItem");
}

void ZScriptItemInterface_t::TransferItem(OpaqueCallParameters_t& args)
{
    ZGEOM* source = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    ZGEOM* dest = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[1].value);
    if (source && dest)
    {
        ZItem* item = REH2_RESOLVE_ITEM((*args.input)[2].value);
        if (item)
        {
            ZGeomFriend info(item->GetItemTemplate());
            ZGeomFriend from(source->Parent());
            ZGeomFriend to(dest->Parent());
            ZLNKWHANDS* actor = static_cast<ZLNKWHANDS*>(GetValidIKLnkObj((*args.input)[0].value));
            if (actor)
            {
                if (actor->GetRHandItem() == item)
                    actor->ForceRHandItem(0, true);
                if (actor->GetLHandItem() == item)
                    actor->ForceLHandItem(0, true);
            }
            item->SetItemOwner((*args.input)[1].value, static_cast<ZGROUP*>(dest->Parent()), true);
            (*args.output)[0] = 1;
            return;
        }
    }
    (*args.output)[0] = 0;
}

void ZScriptItemInterface_t::PickUpItem(OpaqueCallParameters_t& args)
{
    ZGEOM* actor = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[1].value);
    if (actor && item && actor->IsDerivedFrom(ZLNKWHANDS::TypeID))
        static_cast<ZLNKWHANDS*>(actor)->PickupItem(static_cast<ZItem*>(item));
}

void ZScriptItemInterface_t::EnablePickup(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    if (geom && geom->IsDerivedFrom(ZItem::TypeID))
        static_cast<ZItem*>(geom)->EnablePickup((*args.input)[1].value != 0);
}

void ZScriptItemInterface_t::PlayItemSound(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    unsigned int id = (*args.input)[1].value;
    unsigned int result = 0;
    if (geom && geom->IsDerivedFrom(0x1007D1))
        result = static_cast<ZItem*>(geom)->PlaySound(id);
    (*args.output)[0] = static_cast<int>(result);
}
