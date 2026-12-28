#ifndef REH2_EVENTSBASE_INVENTORY_H
#define REH2_EVENTSBASE_INVENTORY_H

#include "engine/geomsbase/baseevent.h"

class ZItem;
class ZItemTemplate;

#pragma pack(push, 1)
class CInventory : public CBaseEvent<ZGEOM>
{
public:
    static unsigned short m_msgGetInventoryList2;
    static unsigned short m_msgGetInventoryList;
    static unsigned short m_msgRemoveWeaponsFromInventory;
    static unsigned short m_msgRemoveItemFromInventory;
    static unsigned short m_msgAddItemToInventory;
    static unsigned short m_msgInventoryOwnerRessurect;
    static unsigned short m_msgInventoryOwnerDied;
    static unsigned short m_msgGiveAllItems;
    static unsigned short m_msgInventorySetActiveRight;
    static unsigned short m_msgInventorySetActiveLeft;
    static unsigned short m_msgDisconnectCUI;
    static unsigned short m_msgConnectCUI;
    static unsigned short m_msgRemoveFromInventorySelection;
    static unsigned short m_msgAddToInventorySelection;

    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual void End();
    virtual int Command(unsigned short, void*);
    virtual unsigned int GetItemFromItemTemplate(ZItemTemplate*, bool);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();

    void RegisterMessages();
    void GiveAllItemsInGroup(ZGROUP*);
    void GiveAllItems();
    void AddListToInventory(REFTAB*);
    unsigned int GetItemOfType(int type);
    ZItem* AddItem(unsigned int);
    void RemoveItem(unsigned int);
    void RemoveAllItems();
    void CreateTakeActions();
    void DeleteTakeActions();
    void RemoveWeapons();
    CInventory* TransferInventoryTo(ZGEOM* target);

    unsigned int m_cui;
    REFTAB32 m_initial;
    REFTAB32 m_items;
    REFTAB32 m_actions;
};
#pragma pack(pop)

#endif
