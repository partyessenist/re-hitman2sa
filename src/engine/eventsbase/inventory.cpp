#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\inventory.cpp"

#include "engine/eventsbase/cuiaction.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsextend/zplayer.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zgroup_inline.h"
#include "engine/geomsextend/zitem.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/eventsbase/inventory.h"

unsigned int __fastcall AddCUIAction(ZGEOM* geom, const char* name, const char* text, int type,
                                   unsigned short message, unsigned int ref, int priority, int value)
{
    return CreateCUIAction(geom, name, text, type, message, ref, priority, value);
}

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_Inventory_ClassInfo(
    "ZGEOM_Inventory", sizeof(CInventory), 0, "Inventory", "ZGEOM",
    1, EventType::Init | EventType::Init2 | EventType::End | EventType::Command |
        EventType::PushPopScene,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CInventory>::AllocOne);

unsigned short CInventory::m_msgAddToInventorySelection;
unsigned short CInventory::m_msgRemoveFromInventorySelection;
unsigned short CInventory::m_msgConnectCUI;
unsigned short CInventory::m_msgDisconnectCUI;
unsigned short CInventory::m_msgInventorySetActiveLeft;
unsigned short CInventory::m_msgInventorySetActiveRight;
unsigned short CInventory::m_msgGiveAllItems;
unsigned short CInventory::m_msgInventoryOwnerDied;
unsigned short CInventory::m_msgInventoryOwnerRessurect;
unsigned short CInventory::m_msgAddItemToInventory;
unsigned short CInventory::m_msgRemoveItemFromInventory;
unsigned short CInventory::m_msgRemoveWeaponsFromInventory;
unsigned short CInventory::m_msgGetInventoryList;
unsigned short CInventory::m_msgGetInventoryList2;

void CInventory::Init(ZGEOM*, DBREAD& input)
{
    m_initial.Clear();
    if (!(m_flags & EventFlag::AddedAtRunTime))
        input.GetRefTab(&m_initial);
    m_cui = 0;
    RegisterMessages();
}

void CInventory::RegisterMessages()
{
    m_msgConnectCUI = REH2_REGISTER_MESSAGE("MSG_CONNECTCUI", 93);
    m_msgDisconnectCUI = REH2_REGISTER_MESSAGE("MSG_DISCONNECTCUI", 94);
    m_msgAddItemToInventory = REH2_REGISTER_MESSAGE("MSG_ADDITEMTOINVENTORY", 95);
    m_msgRemoveItemFromInventory = REH2_REGISTER_MESSAGE("MSG_REMOVEITEMFROMINVENTORY", 96);
    m_msgRemoveWeaponsFromInventory = REH2_REGISTER_MESSAGE("MSG_REMOVEWEAPONSFROMINVENTORY", 97);
    m_msgGetInventoryList = REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 98);
    m_msgGetInventoryList2 = REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST2", 99);
    m_msgAddToInventorySelection = REH2_REGISTER_MESSAGE("MSG_ADDTOINVENTORYSELECTION", 100);
    m_msgRemoveFromInventorySelection = REH2_REGISTER_MESSAGE("MSG_REMOVEFROMINVENTORYSELECTION", 101);
    m_msgInventorySetActiveLeft = REH2_REGISTER_MESSAGE("MSG_INVENTORYSETACTIVELEFT", 102);
    m_msgInventorySetActiveRight = REH2_REGISTER_MESSAGE("MSG_INVENTORYSETACTIVERIGHT", 103);
    m_msgGiveAllItems = REH2_REGISTER_MESSAGE("MSG_GIVEALLITEMS", 104);
    m_msgInventoryOwnerDied = REH2_REGISTER_MESSAGE("InventoryOwnerDied", 105);
    m_msgInventoryOwnerRessurect = REH2_REGISTER_MESSAGE("InventoryOwnerResurrected", 106);
}

void CInventory::GiveAllItemsInGroup(ZGROUP* group)
{
    for (ZBaseGeom* geom = group->m_first; ForGroupsCheck(geom); geom = geom->Next)
    {
        if (geom->IsDerivedFrom(ZItemTemplate::TypeID))
        {
            ZItemTemplate* info = static_cast<ZItemTemplate*>(geom->m_pExtraGeom);
            bool found = false;
            REFTAB* items = &m_items;
            RefRun iter;
            if (items)
            {
                REH2_FOR_EACH_REF(items, iter, ref)
                {
                    ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(ref);
                    if (item && item->IsDerivedFrom(ZItem::TypeID) && static_cast<ZItem*>(item)->GetItemTemplate() == info)
                    {
                        found = true;
                        break;
                    }
                }
            }
            if (!found)
            {
                unsigned int modelRef = g_pSysInterface->m_engine->GeomPtrToRef(info);
                AddItem(modelRef);
            }
        }
        else if (geom->IsDerivedFrom(ZGROUP::TypeID))
            GiveAllItemsInGroup(static_cast<ZGROUP*>(geom->m_pExtraGeom));
    }
}

void CInventory::GiveAllItems()
{
    bool locked = g_pSysInterface->m_refsLocked;
    g_pSysInterface->UnlockRefs();
    const char* groups[] = {"ItemsGroup", "WeaponsGroup", 0};
    for (const char** name = groups; *name; ++name)
    {
        CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
        int ref = 0;
        scene->GetVal(*name, &ref);
        if (!ref)
            return;
        ZGROUP* group = (ZGROUP*)g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (!group)
            return;
        GiveAllItemsInGroup(group);
        REFTAB* items = &m_items;
        if (items)
        {
            RefRun iter;
            REH2_FOR_EACH_REF(items, iter, id)
            {
                ZItemAmmo* ammo = (ZItemAmmo*)g_pSysInterface->m_engine->GeomRefToPtr(id);
                if (ammo && ammo->IsDerivedFrom(ZItemAmmo::TypeID))
                    ammo->SetNrProjectiles(999);
            }
        }
    }
    if (locked)
        g_pSysInterface->LockRefs();
}

void CInventory::Init2()
{
    if (m_initial.Count())
    {
        AddListToInventory(&m_initial);
        m_initial.Clear();
    }
}

void CInventory::AddListToInventory(REFTAB* list)
{
    if (list && list->Count())
    {
        RefRun iter;
        REH2_FOR_EACH_REF(list, iter, ref)
        {
            ZItem* item = AddItem(ref);
            if (!item)
                continue;
            if (item->m_pBaseGeom->Active())
            {
                item->m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, false);
                item->ClassInit2();
                item->SetItemOwner(g_pSysInterface->m_engine->GeomPtrToRef(m_geom), 0, false);
                item->SetState(IS_HIDE, 0);
            }
            ZItemTemplate* info = item->GetItemTemplate();
            if (info && info->GetItemHands() == IH_TWOHANDED)
                ((ZLNKWHANDS*)m_geom)->ForceLHandItem(item, false);
        }
    }
}

void CInventory::End()
{
}

int CInventory::Command(unsigned short command, void* data)
{
    if (command == m_msgInventorySetActiveLeft || command == m_msgInventorySetActiveRight)
    {
        ZGEOM* cui = g_pSysInterface->m_engine->GeomRefToPtr(m_cui);
        if (cui)
            cui->SendCommand(command, data, 0);
    }
    else if (command == m_msgConnectCUI)
        m_cui = (unsigned int)data;
    else if (command == m_msgDisconnectCUI)
        m_cui = 0;
    else if (command == m_msgAddItemToInventory)
        AddItem((unsigned int)data);
    else if (command == m_msgRemoveItemFromInventory)
        RemoveItem((unsigned int)data);
    else if (command == m_msgGetInventoryList)
    {
        // Copy the list. The second message below exposes the live table instead.
        REFTAB* output = static_cast<REFTAB*>(data);
        if (!output)
            return 0;
        REFTAB* items = &m_items;
        if (items)
        {
            RefRun iter;
            REH2_FOR_EACH_REF(items, iter, ref)
                output->Add(ref);
        }
    }
    else if (command == m_msgGetInventoryList2)
        *static_cast<REFTAB**>(data) = &m_items;
    else if (command == m_msgGiveAllItems)
        GiveAllItems();
    else if (command == m_msgInventoryOwnerDied)
        CreateTakeActions();
    else if (command == m_msgInventoryOwnerRessurect)
        DeleteTakeActions();
    else if (command == m_msgRemoveWeaponsFromInventory)
        RemoveWeapons();
    return 0;
}

unsigned int CInventory::GetItemFromItemTemplate(ZItemTemplate* info, bool matchName)
{
    REFTAB* items = &m_items;
    if (items)
    {
        RefRun iter;
        REH2_FOR_EACH_REF(items, iter, ref)
        {
            ZItem* item = REH2_RESOLVE_ITEM(ref);
            if (!item)
            {
                (char*)m_geom->CalcTotalName(true);
                items->RunDelRef(&iter);
                continue;
            }
            ZItemTemplate* current = item->GetItemTemplate();
            if (!current)
            {
                (char*)item->CalcTotalName(true);
                items->RunDelRef(&iter);
                continue;
            }
            if (current == info || (matchName && !stricmp(objectName(current), objectName(info))))
                return ref;
        }
    }
    return 0;
}

inline unsigned int CInventory::GetItemOfType(int type)
{
    REFTAB* items = &m_items;
    if (items)
    {
        RefRun iter;
        REH2_FOR_EACH_REF(items, iter, ref)
        {
            ZItem* item = REH2_RESOLVE_ITEM(ref);
            if (!item)
            {
                (char*)m_geom->CalcTotalName(true);
                items->RunDelRef(&iter);
                continue;
            }
            ZItemTemplate* current = item->GetItemTemplate();
            if (!current)
            {
                (char*)item->CalcTotalName(true);
                items->RunDelRef(&iter);
                continue;
            }
            if (current->IsDerivedFrom(type))
                return ref;
        }
    }
    return 0;
}

static inline void UpdateInventorySelection(REF cui, const unsigned short& message, REF item)
{
    if (cui)
        g_pSysInterface->m_engine->GeomRefToPtr(cui)->SendCommand(message, (void*)item, 0);
}

ZItem* CInventory::AddItem(unsigned int ref)
{
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!target)
    {
        (char*)m_geom->CalcTotalName(true);
        return 0;
    }
    if (!target->IsDerivedFrom(ZItem::TypeID) && !target->IsDerivedFrom(ZItemTemplate::TypeID))
    {
        (char*)target->CalcTotalName(true), (char*)m_geom->CalcTotalName(true);
        return 0;
    }
    if (target->IsDerivedFrom(ZItem::TypeID))
        static_cast<ZItem*>(target)->GetItemTemplate();
    if (target->IsDerivedFrom(ZItemTemplate::TypeID))
    {
        ZItemTemplate* info = static_cast<ZItemTemplate*>(target);
        ref = g_pSysInterface->m_engine->GeomPtrToRef(
            info->CreateItem(g_pSysInterface->m_engine->m_pRoot));
        target = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        ZItem* item = static_cast<ZItem*>(target);
        if (item)
        {
            item->SetState(IS_HIDE, 0);
            if (info->IsDerivedFrom(ZItemTemplateAmmo::TypeID))
                static_cast<ZItemAmmo*>(item)->AddNrProjectiles(
                    static_cast<ZItemTemplateAmmo*>(info)->GetDefaultProjectilesPerMagazine());
            else
                item->SetItemOwner(g_pSysInterface->m_engine->GeomPtrToRef(m_geom),
                                   static_cast<ZGROUP*>(m_geom->Parent()), false);
        }
    }
    if (target && target->IsDerivedFrom(ZItemAmmo::TypeID))
    {
        ZItemAmmo* item = static_cast<ZItemAmmo*>(target);
        unsigned int ammoRef = GetItemFromItemTemplate(item->GetItemTemplate(), false);
        ZItemAmmo* ammo = static_cast<ZItemAmmo*>(g_pSysInterface->m_engine->GeomRefToPtr(ammoRef));
        if (ammo)
        {
            ammo->AddNrProjectiles(item->GetNrProjectiles());
            delete item;
            return ammo;
        }
        m_items.Add(ref);
        unsigned int owner = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
        item->SetItemOwner(owner, 0, false);
        return item;
    }
    m_items.Add(ref);
    UpdateInventorySelection(m_cui, m_msgAddToInventorySelection, ref);
    return static_cast<ZItem*>(target);
}

void CInventory::RemoveItem(unsigned int ref)
{
    ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    RefRun iter;
    if (!item)
    {
        (char*)m_geom->CalcTotalName(true);
        return;
    }
    if (!m_items.Exists(ref))
    {
        (char*)item->CalcTotalName(true), (char*)m_geom->CalcTotalName(true);
        return;
    }
    m_items.Remove(ref);
    UpdateInventorySelection(m_cui, m_msgRemoveFromInventorySelection, ref);
    REFTAB32* actions = &m_actions;
    if (actions)
    {
        REH2_FOR_EACH_REF(actions, iter, id)
        {
            CAction* action = (CAction*)ResolveReference(id);
            if (!action)
                actions->RunDelRef(&iter);
            else if (action->m_id == ref)
            {
                action->SafeDelete();
                actions->RunDelRef(&iter);
            }
        }
    }
}

inline void CInventory::RemoveAllItems()
{
    bool destroyLeft = false;
    REFTAB* items = &m_items;
    RefRun search;
    if (items)
    {
        REH2_FOR_EACH_REF(items, search, ref)
        {
            if (m_geom->IsDerivedFrom(ZPlayer::TypeID))
            {
                ZItem* item = REH2_RESOLVE_ITEM(ref);
                ZItemTemplate* info = item ? item->GetItemTemplate() : 0;
                if (info && info->GetItemHands() == IH_TWOHANDED &&
                    static_cast<ZPlayer*>(m_geom)->GetLHandItem() == item)
                {
                    destroyLeft = true;
                    break;
                }
            }
        }
    }
    if (destroyLeft)
        static_cast<ZPlayer*>(m_geom)->DestroyLHandItem();

    REFTAB* list = &m_items;
    if (list)
    {
        RefRun iter;
        REH2_FOR_EACH_REF(list, iter, ref)
        {
            list->RunDelRef(&iter);
            UpdateInventorySelection(m_cui, m_msgRemoveFromInventorySelection, ref);
        }
    }
}

void CInventory::CreateTakeActions()
{
    REFTAB* items = &m_items;
    if (items)
    {
        RefRun iter;
        items->RunInitNxtRef(&iter);
        unsigned int id = items->RunNxtRef(&iter);
        if (!iter._RunPtr)
            return;
        int priority = 100;
        for (; iter._RunPtr; id = items->RunNxtRef(&iter))
        {
            ZItem* item = REH2_RESOLVE_ITEM(id);
            if (!item || !item->IsDerivedFrom(ZItem::TypeID))
                continue;
            ZItemTemplate* info = item->GetItemTemplate();
            if (info->GetItemHands() == IH_NONE)
                continue;
            char label[128];
            const char* name = objectName(info);
            const char* pickup = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions", "Pickup");
            const char* shortName = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Items/ShortNames", name);
            g_pSysInterface->BeforeFormat()->SPrintF(label, pickup, shortName);
            unsigned int handle = AddCUIAction(m_geom, label, label, ACTION_TYPE_PICKUP, 0, 0, priority, 0);
            priority -= 10;
            CAction* action = (CAction*)ResolveReference(handle);
            if (action)
            {
                action->m_id = g_pSysInterface->m_engine->GeomPtrToRef(item);
                m_actions.Add(handle);
            }
        }
    }
}

void CInventory::DeleteTakeActions()
{
    unsigned short remove = REH2_REGISTER_MESSAGE("ActionRemove", 552);
    REFTAB32* actions = &m_actions;
    if (actions)
        RemoveActions(actions, remove);
    actions->Clear();
}

void CInventory::RemoveWeapons()
{
    bool repeat = true;
    while (repeat && m_items.Count())
    {
        REFTAB* items = &m_items;
        if (items)
        {
            RefRun iter;
            REH2_FOR_EACH_REF(items, iter, ref)
            {
                repeat = false;
                ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(ref);
                if (item && item->IsDerivedFrom(ZItemWeapon::TypeID))
                {
                    RemoveItem(ref);
                    items->RunDelRef(&iter);
                    repeat = true;
                    break;
                }
            }
        }
    }
}

inline CInventory* CInventory::TransferInventoryTo(ZGEOM* target)
{
    ZEventBase* event = target->FindEvent("Inventory");
    if (!event)
    {
        event = target->AddEventRunTime("ZGEOM_Inventory", 0);
        if (event)
            event->Call(EventType::Init, 0, 0);
    }
    CInventory* inventory = static_cast<CInventory*>(event);
    if (!inventory)
        return 0;
    while (m_items.Count())
    {
        REFTAB* items = &m_items;
        if (items)
        {
            RefRun iter;
            items->RunInitNxtRef(&iter);
            REF ref = items->RunNxtRef(&iter);
            for (; iter._RunPtr; ref = items->RunNxtRef(&iter))
            {
                ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
                if (geom && geom->IsDerivedFrom(ZItem::TypeID))
                    break;
                items->RunDelRef(&iter);
            }
            if (ref)
            {
                RemoveItem(ref);
                ZItem* item = REH2_RESOLVE_ITEM(ref);
                item->SetItemOwner(g_pSysInterface->m_engine->GeomPtrToRef(target), 0, true);
            }
        }
    }
    return inventory;
}

bool CInventory::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_cui;
    *game << m_items;
    return true;
}

bool CInventory::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    RegisterMessages();
    *game >> m_cui;
    *game >> m_items;
    m_actions.Clear();
    return true;
}

void CInventory::Load2()
{
    RefRun iter;
    if (m_geom->m_events->m_events)
    {
        REH2_FOR_EACH_REF(m_geom->m_events->m_events, iter, id)
        {
            CAction* action = (CAction*)ResolveReference(id);
            if (action->m_name && !striwcmp(action->m_name, "Action") && m_items.Exists(action->m_id))
                m_actions.Add(ConvPtr(action));
        }
    }
}
