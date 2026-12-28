#ifndef REH2_INVDETAILS_H
#define REH2_INVDETAILS_H

#include "engine/timetype.h"
#include "engine/zstdlib/zmath_types.h"

class ZLoadGame;
class ZSaveGame;
class ZFONT;
class ZWINGROUP;
class ZWinGfxHandler;
class ZCHAROBJ;
class ZROOM;
class ZCAMERA;
class ZItem;
class ZItemWeapon;

#pragma pack(push, 1)
class CInvDetails
{
public:
    CInvDetails();
    ~CInvDetails();

    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void Load2();

    void InitTexts(ZFONT* title, ZFONT* text, ZWINGROUP* group, ZWinGfxHandler* handler, bool equipment);
    void RefreshItemView(ZItem* item);
    void UpdateItemView();
    void OpenItemView();
    void CloseItemView();
    void FillItemDetails(ZItem* item);
    void SetWeaponLine(ZItem* item, int line, char* text);
    void ClearTexts();
    void ClearPreTexts();
    void SetFreeTexts(char* text);
    void HidePreTexts(bool hide);
    void HideTexts(bool hide);
    void ShowEquipped(bool show);
    void EnableMouse(bool enable);
    int GetNumberOfAmmoClips(ZItemWeapon* weapon);

    TIMETYPE m_lastUpdate;
    TIMETYPE m_lastMove;
    V2 m_mouse;
    V3 m_axis;

    enum { RowCount = 8, PrefixCount = 6 };

    void CreateLabel(ZCHAROBJ*& label, ZWinGfxHandler* handler, ZFONT* font, int color);
    void DeletePreview();
    void ReadViewerMouse();

    // Eight normal and six prefix labels. SetFreeTexts addresses indices 2 through 9.
    ZCHAROBJ* m_texts[RowCount + PrefixCount];
    ZCHAROBJ*& Text(int index) { return m_texts[index]; }
    ZCHAROBJ*& PreText(int index) { return m_texts[RowCount + index]; }
    bool m_equipment;
    bool m_showEquipped;
    bool m_mouseEnabled;
    ZROOM* m_viewer;
    ZCAMERA* m_camera;
    ZItem* m_item;
    M33 m_rotation;
    ZWINGROUP* m_group;
};
#pragma pack(pop)

#endif
