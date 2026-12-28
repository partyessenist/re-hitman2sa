#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\gui\\selectlist.cpp"

#include "engine/zwindows/winsys.h"
#include "engine/zwindows/windowalignment.h"
#include "engine/geomsbase/soundstop_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zwindows/zpanel.h"
#include "engine/zwindows/wingfx.h"
#include "engine/audio/audio.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsextend/zitem.h"
#include "engine/enginedata/resourcecollection.h"
#include <stddef.h>
#include <string.h>
#include "hitman2/gui/selectlist_inline.h"
#include "hitman2/gui/display_inline.h"

#pragma pack(push, 1)
class CSelectList : public CWinEvent<ZWINGROUP>
{
public:
    CSelectList();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void Load3();
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    virtual void Init2();
    virtual void End();
    virtual void Init(ZWINGROUP*, DBREAD&);
    virtual void Open();
    virtual SEntry* Close();
    virtual void SelectNext();
    virtual void SelectPrev();
    virtual void UpdateDisplay();
    virtual void UpdateArrows();
    virtual char* GetStringNr(unsigned int);
    virtual SEntry* GetEntryNr(unsigned int);
    virtual MYSTR GetString(unsigned int);

    void SetPtrs(REF, REF, REF);
    void ReadInput(DBREAD&);
    void SetVisibility(float);
    void PlayScrollSound();
    void UpdateSpacing();
    void ScaleFrame();
    __forceinline void PositionLabel(int i, int y);

    float m_visibility;
    TIMETYPE m_time;
    float m_spacing;
    int m_wave;
    SREF m_sound;
    ZCHAROBJ* m_labels[5];
    REF m_fontRef;
    LINKSORTTIMEPRIOREFTAB m_entries;
    int m_margin;
    unsigned int m_alignment;
    int m_focus;
    int m_firstRow;
    int m_selected;
    int m_offset;
    int m_visible;
    int m_frameWidth;
    REF m_arrowUp;
    REF m_arrowDown;
    REF m_arrowLeft;
    REF m_arrowRight;
    REF m_crossSymbol;
    DisplayFrame m_frame;
    ZFRAME* m_selectionBar;
    int m_labelCount;
    unsigned short m_msgOpen;
    unsigned short m_msgClose;
    unsigned short m_msgGetSelected;
    unsigned short m_msgAddEntry;
    unsigned short m_msgRemoveEntry;
    unsigned short m_msgUp;
    unsigned short m_msgDown;
    unsigned short m_msgClear;
    unsigned short m_msgHighlight;
    unsigned short m_msgCount;
    unsigned short m_msgSetAbs;
    unsigned short m_msgFocusNum;
    unsigned short m_msgHide;
    bool m_fade;
    bool m_keep;
    bool m_hideEmpty;
    bool m_fitRows;
    bool m_alignRight;
    bool m_highlightSingle;
    bool m_hidden;
    bool m_dirty;
    bool m_open;
    bool m_highlight;
    bool m_forceHide;
    bool m_adjustSides;
    bool m_scaled;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZWINGROUP_SelectList_ClassInfo(
    "ZWINGROUP_SelectList", sizeof(CSelectList), 0, "SelectList", "ZWINGROUP",
    0, EventType::Init | EventType::Init2 | EventType::End | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CSelectList>::AllocOne);

CSelectList::CSelectList()
    : m_visibility(0.0f), m_wave(0), m_sound(0), m_entries(16, 18),
      m_focus(0), m_firstRow(0), m_selected(0), m_offset(0), m_visible(0),
      m_dirty(false), m_open(false), m_forceHide(false), m_adjustSides(false), m_scaled(false)
{
    m_msgOpen = REH2_REGISTER_MESSAGE("MSG_SCROLLLISTOPEN", 28);
    m_msgClose = REH2_REGISTER_MESSAGE("MSG_SCROLLLISTCLOSE", 29);
    m_msgGetSelected = REH2_REGISTER_MESSAGE("MSG_SCROLLLISTGETSELECTED", 30);
    m_msgAddEntry = REH2_REGISTER_MESSAGE("MSG_SCROLLLISTADDENTRY", 31);
    m_msgRemoveEntry = REH2_REGISTER_MESSAGE("MSG_SCROLLLISTREMOVEENTRY", 32);
    m_msgUp = REH2_REGISTER_MESSAGE("MSG_SCROLLLISTUP", 33);
    m_msgDown = REH2_REGISTER_MESSAGE("MSG_SCROLLLISTDOWN", 34);
    m_msgClear = REH2_REGISTER_MESSAGE("MSG_SCROLLLISTCLEAR", 35);
    m_msgHighlight = REH2_REGISTER_MESSAGE("MSG_SCROLLLISTHIGHLIGHT", 36);
    m_msgCount = REH2_REGISTER_MESSAGE("MSG_SCROLLLISTCOUNT", 37);
    m_msgSetAbs = REH2_REGISTER_MESSAGE("MSG_SCROLLLISTSETABS", 38);
    m_msgFocusNum = REH2_REGISTER_MESSAGE("MSG_SCROLLLISTFOCUSNUM", 39);
    m_msgHide = REH2_REGISTER_MESSAGE("MSG_SCROLLLISTHIDE", 40);
    memset(m_labels, 0, sizeof(m_labels));
}

void CSelectList::SetPtrs(REF border, REF backlight, REF selectionBar)
{
    SetSelectListFrames(this, border, backlight, selectionBar);
}

void CSelectList::ReadInput(DBREAD& input)
{
    REF border = input;
    REF backlight = input;
    REF selectionBar = input;
    SetPtrs(border, backlight, selectionBar);
    m_arrowUp = input;
    m_arrowDown = input;
    m_arrowLeft = input;
    m_arrowRight = input;
    m_crossSymbol = input;
    if (!m_arrowLeft && !m_arrowRight && !m_crossSymbol)
        m_adjustSides = false;
    else if (m_adjustSides)
    {
        ZGEOM* sides[3];
        sides[0] = g_pSysInterface->m_engine->GeomRefToPtr(m_arrowLeft);
        sides[1] = g_pSysInterface->m_engine->GeomRefToPtr(m_arrowRight);
        sides[2] = g_pSysInterface->m_engine->GeomRefToPtr(m_crossSymbol);
        for (unsigned int i = 0; i < 3; ++i)
        {
            if (sides[i])
            {
                float pos[3];
                sides[i]->m_pBaseGeom->GetPos(pos);
                if (pos[0] > 0.0f)
                    pos[0] += (g_pSysInterface->m_displayWidth - 640.0f) * 0.5f;
                else
                    pos[0] -= (g_pSysInterface->m_displayWidth - 640.0f) * 0.5f;
                sides[i]->SetPos(pos);
            }
        }
    }
    else
    {
        ZGEOM* left = g_pSysInterface->m_engine->GeomRefToPtr(m_arrowLeft);
        ZGEOM* right = g_pSysInterface->m_engine->GeomRefToPtr(m_arrowRight);
        ZGEOM* crossSymbol = g_pSysInterface->m_engine->GeomRefToPtr(m_crossSymbol);
        if (left)
        {
            left->Hide(true);
            left->MakeInactive();
        }
        if (right)
        {
            right->Hide(true);
            right->MakeInactive();
        }
        if (crossSymbol)
        {
            crossSymbol->Hide(true);
            crossSymbol->MakeInactive();
        }
    }
    ReadSelectListSettings(this, input);
}

void CSelectList::Init(ZWINGROUP*, DBREAD& input)
{
    ReadInput(input);
}

inline void CSelectList::UpdateSpacing()
{
    m_frameWidth = m_frame.border->m_width;
    m_spacing = (int)(m_frameWidth + m_frame.border->m_tileSize * 2) - m_frame.border->m_pBaseGeom->Size()[0] * 2.0f;
}

inline void CSelectList::ScaleFrame()
{
    if (GetSystem()->m_widthScale < 1.0f)
    {
        m_selectionBar->SetSize(m_selectionBar->m_width - 2, m_selectionBar->m_height);
        m_scaled = true;
    }
}

void CSelectList::Init2()
{
    CreateSelectListLabels(this);
    m_highlight = false;
    m_geom->Hide(!m_keep);
    m_hidden = !m_keep;
    UpdateSpacing();
    ScaleFrame();
    UpdateDisplay();
}

void CSelectList::End()
{
}

void CSelectList::FrameUpdate()
{
    UpdateSelectListFade(this);
}

static inline bool AdvanceEntry(LINKREFTAB& entries, RefRun& run, SEntry*& entry)
{
    entry = reinterpret_cast<SEntry*>(entries.RunNxtRefPtr(&run));
    return entry != 0;
}

int CSelectList::Command(unsigned short message, void* data)
{
    if (message == m_msgOpen)
    {
        if (data)
            m_highlight = *static_cast<bool*>(data);
        Open();
    }
    else if (message == m_msgClose)
    {
        *static_cast<SEntry**>(data) = Close();
        m_focus = 0;
        m_selected = 0;
    }
    else if (message == m_msgHide)
    {
        m_forceHide = *static_cast<bool*>(data);
        UpdateDisplay();
    }
    else if (message == m_msgAddEntry)
    {
        SEntry* item = static_cast<SEntry*>(data);
        void* payload = m_entries.AddSort(0, 0.0f, item->priority);
        SEntry* entry = reinterpret_cast<SEntry*>(static_cast<unsigned int*>(payload) - 1);
        CopySelectEntry(*entry, item);
        if (!m_forceHide)
        {
            m_geom->HideRecursive(false);
            m_hidden = false;
        }
        SelectEntryAdded(this);
        UpdateDisplay();
    }
    else if (message == m_msgClear)
    {
        RefRun run;
        if (&m_entries)
        {
            m_entries.RunInitNxtRef(&run);
            // The original visits the table even when clearing every entry.
            // VC6 tests the first result and compares later results with zero.
            SEntry* entry = reinterpret_cast<SEntry*>(m_entries.RunNxtRefPtr(&run));
            while (entry)
                if (!AdvanceEntry(m_entries, run, entry))
                    break;
        }
        ClearSelectList(this);
        if (!m_keep)
        {
            m_geom->HideRecursive(true);
            m_hidden = true;
        }
    }
    else if (message == m_msgGetSelected)
        *static_cast<SEntry**>(data) = GetEntryNr(m_selected);
    else if (message == m_msgRemoveEntry)
    {
        int i = 0;
        RefRun run;
        SEntry* item = static_cast<SEntry*>(data);
        if (&m_entries)
        {
            m_entries.RunInitNxtRef(&run);
            SEntry* entry;
            while (AdvanceEntry(m_entries, run, entry))
            {
                if (SameSelectEntry(item, entry))
                {
                    m_entries.RunDelRef(&run);
                    m_dirty = true;
                    if (m_selected < i)
                        break;
                    if (m_selected > i)
                    {
                        --m_selected;
                        break;
                    }
                    // Equality continues the iteration. An earlier selection
                    // or a selection after the removed item ends the search.
                    if (m_selected == i && m_entries.Count() && m_selected > 0)
                    {
                        int count = m_entries.Count();
                        if (m_selected == m_entries.Count() && count >= m_labelCount && m_focus == m_labelCount - 1)
                        {
                            m_firstRow = (m_firstRow ? m_firstRow : m_entries.Count()) - 1;
                        }
                        else if (m_focus)
                            --m_focus;
                        --m_selected;
                    }
                }
                ++i;
            }
        }
        if (!m_entries.Count())
        {
            m_geom->Hide(m_hideEmpty);
            m_hidden = m_hideEmpty;
            m_selected = 0;
            m_focus = 0;
        }
        UpdateDisplay();
    }
    else if (message == m_msgUp)
        SelectNext();
    else if (message == m_msgDown)
        SelectPrev();
    else if (message == m_msgHighlight)
    {
        if (data)
            m_highlight = *static_cast<bool*>(data);
        else
            m_highlight = !m_highlight;
        if (!m_highlight)
        {
            for (int i = 0; i < m_visible && i < m_labelCount; ++i)
                m_labels[i]->SetColor(0u);
        }
        else
            BeginSelectListFade(this);
        UpdateDisplay();
    }
    else if (message == m_msgCount)
        *static_cast<int*>(data) = m_entries.Count();
    else if (message == m_msgSetAbs)
    {
        int i = 0;
        RefRun run;
        SEntry* item = static_cast<SEntry*>(data);
        if (&m_entries)
        {
            m_entries.RunInitNxtRef(&run);
            SEntry* entry;
            while (AdvanceEntry(m_entries, run, entry))
            {
                if (SameSelectEntry(item, entry))
                {
                    SetSelectListIndex(this, i);
                    break;
                }
                ++i;
            }
        }
        UpdateDisplay();
    }
    else if (message == m_msgFocusNum)
    {
        if (data)
        {
            int target = *static_cast<int*>(data);
            if (target != m_focus && target < m_labelCount && target < m_entries.Count())
            {
                MoveSelectListFocus(this, target);
            }
        }
    }
    else
        return CWinEvent<ZWINGROUP>::Command(message, data);
    return 0;
}

void CSelectList::SetVisibility(float amount)
{
    int alpha = (int)(amount * 255.0f);
    SetSelectListAlpha(m_geom, alpha);
}

void CSelectList::Open()
{
    OpenSelectList(this);
    if (m_entries.Count())
    {
        m_geom->HideRecursive(false);
        m_hidden = false;
    }
    else
    {
        m_hidden = (!m_keep) | m_hideEmpty;
        m_geom->HideRecursive(m_hidden);
    }
    UpdateDisplay();
}

SEntry* CSelectList::Close()
{
    GetSystem()->ReleaseFocusedControl(m_geom, true);
    m_open = false;
    if (!m_keep)
    {
        m_geom->HideRecursive(true);
        m_hidden = true;
    }
    return GetEntryNr(m_selected);
}

inline void CSelectList::PlayScrollSound()
{
    DeleteSoundObject(m_sound);
    m_sound = g_pSysInterface->m_engine->m_pRoot->AddSound2d(m_wave);
}

void CSelectList::SelectNext()
{
    SelectListNext(this);
}

void CSelectList::SelectPrev()
{
    SelectListPrev(this);
}

void CSelectList::PositionLabel(int i, int y)
{
    if (m_alignRight)
    {
        m_labels[i]->SetAlignment(WindowAlign::Right);
        if (m_alignment & WindowAlign::Right)
            m_labels[i]->SetPos(m_spacing - 14.0f, y, 0.0f);
        else
            m_labels[i]->SetPos(m_frameWidth - m_spacing, y, 0.0f);
    }
    else
    {
        m_labels[i]->SetAlignment(WindowAlign::Left);
        if (m_alignment & WindowAlign::Right)
            m_labels[i]->SetPos(m_spacing - m_frameWidth, y, 0.0f);
        else
            m_labels[i]->SetPos(14.0f, y, 0.0f);
    }
}

void CSelectList::UpdateDisplay()
{
    BeginSelectListFade(this);
    m_visible = m_entries.Count();
    int y = 0;
    ResizeSelectList(this);
    if (m_open && !m_forceHide)
    {
        if ((m_visible > 1 || (m_visible == 1 && m_highlightSingle)) && m_highlight)
            m_selectionBar->Hide(false);
        else
            m_selectionBar->Hide(true);
        ScrollSelectList(this);
        if (m_alignment & WindowAlign::Right)
            m_selectionBar->SetPos(-4.0f, m_focus * m_margin + 4.0f, 0.0f);
        else
            m_selectionBar->SetPos(4.0f, m_focus * m_margin + 4.0f, 0.0f);
        for (int i = 0; i < m_visible && i < m_labelCount; ++i)
        {
            ShowListEntry(this, i);
            PositionLabel(i, y);
            m_labels[i]->Hide(false);
            y += m_margin;
        }
        for (; i < m_labelCount; ++i)
            m_labels[i]->Hide(true);
    }
    else
    {
        // Both builds refresh alternate labels on the closed path.
        for (int i = 0; i < m_visible && i < m_labelCount; i += 2)
        {
            ShowSelectedEntry(this, i);
            PositionLabel(i, y);
            m_labels[i]->SetColor(0u);
            m_labels[i]->Hide(false);
            y += m_margin;
        }
        for (; i < m_labelCount; ++i)
            m_labels[i]->Hide(true);
    }
    UpdateArrows();
}

void CSelectList::UpdateArrows()
{
    ZGEOM* up = g_pSysInterface->m_engine->GeomRefToPtr(m_arrowUp);
    ZGEOM* down = g_pSysInterface->m_engine->GeomRefToPtr(m_arrowDown);
    if (up && down)
    {
        int rows = m_entries.Count() < m_labelCount ? m_entries.Count() : m_labelCount;
        float pos[3];
        pos[2] = 0;
        if (m_alignRight)
        {
            pos[0] = (m_frameWidth - 16) * DisplayWidthScale(GetSystem());
            pos[1] = -13;
            up->SetPos(pos);
            pos[1] = m_margin * rows + 10.0f;
            down->SetPos(pos);
        }
        else
        {
            pos[0] = -m_frameWidth * DisplayWidthScale(GetSystem());
            pos[1] = -13;
            up->SetPos(pos);
            pos[1] = m_margin * rows + 10.0f;
            down->SetPos(pos);
        }
        if (m_entries.Count() > m_labelCount)
        {
            if (m_firstRow == 0)
            {
                down->Hide(false);
                up->Hide(true);
            }
            else if (m_firstRow == m_entries.Count() - m_labelCount)
            {
                down->Hide(true);
                up->Hide(false);
            }
            else
            {
                if (m_entries.Count() - m_firstRow > m_labelCount)
                    down->Hide(false);
                else
                    down->Hide(true);
                if (m_firstRow > 0)
                    up->Hide(false);
                else
                    up->Hide(true);
            }
        }
        else
        {
            down->Hide(true);
            up->Hide(true);
        }
    }

    if (m_adjustSides)
    {
        float pos[3];
        ZGEOM* left = g_pSysInterface->m_engine->GeomRefToPtr(m_arrowLeft);
        ZGEOM* right = g_pSysInterface->m_engine->GeomRefToPtr(m_arrowRight);
        ZGEOM* crossSymbol = g_pSysInterface->m_engine->GeomRefToPtr(m_crossSymbol);
        if (m_highlight)
        {
            if (left)
            {
                left->m_pBaseGeom->GetPos(pos);
                pos[1] = m_focus * m_margin + 10.0f - 2.0f;
                left->SetPos(pos);
                left->Hide(false);
            }
            else
            {
                right->m_pBaseGeom->GetPos(pos);
                pos[1] = m_focus * m_margin + 10.0f - 2.0f;
                right->SetPos(pos);
                right->Hide(false);
            }
            crossSymbol->m_pBaseGeom->GetPos(pos);
            pos[1] = m_focus * m_margin + 4.0f;
            crossSymbol->SetPos(pos);
            crossSymbol->Hide(false);
        }
        else
        {
            if (left)
                left->Hide(true);
            else
                right->Hide(true);
            crossSymbol->Hide(true);
        }
    }
}

char* CSelectList::GetStringNr(unsigned int index)
{
    if (m_entries.Count())
    {
        SEntry* entry = reinterpret_cast<SEntry*>(m_entries.GetRefPtrNr(index));
        if (entry)
            return entry->text;
    }
    return "";
}

SEntry* CSelectList::GetEntryNr(unsigned int index)
{
    if (m_entries.Count())
        return reinterpret_cast<SEntry*>(m_entries.GetRefPtrNr(index));
    return 0;
}

MYSTR CSelectList::GetString(unsigned int ref)
{
    if (!ref)
        return SelectListShortName("Nothing");
    ZItemTemplate* info = SelectListItemTemplate(ref);
    if (info)
        return SelectListShortName(objectName(info));
    return "[invalid item]";
}

bool CSelectList::Save(ZSaveGame* save)
{
    CWinEvent<ZWINGROUP>::Save(save);
    *save << m_visibility;
    *save << m_time;
    *save << m_sound;
    *save << m_spacing;
    *save << m_focus;
    *save << m_firstRow;
    *save << m_selected;
    *save << m_offset;
    *save << m_visible;
    *save << m_frameWidth;
    *save << m_hidden;
    *save << m_dirty;
    *save << m_open;
    *save << m_highlight;
    *save << m_forceHide;
    *save << m_scaled;
    for (int i = 0; i < m_labelCount; ++i)
        *save << g_pSysInterface->m_engine->GeomPtrToRef(m_labels[i]);
    int count = m_entries.Count();
    *save << count;
    for (i = 0; i < count; ++i)
    {
        SEntry* entry = GetEntryNr(count - i - 1);
        save->Add(entry, sizeof(SEntry));
    }
    return true;
}

bool CSelectList::Load(ZLoadGame* load)
{
    CWinEvent<ZWINGROUP>::Load(load);
    ReadInput(*GetInput());
    *load >> m_visibility;
    *load >> m_time;
    *load >> m_sound;
    *load >> m_spacing;
    *load >> m_focus;
    *load >> m_firstRow;
    *load >> m_selected;
    *load >> m_offset;
    *load >> m_visible;
    *load >> m_frameWidth;
    *load >> m_hidden;
    *load >> m_dirty;
    *load >> m_open;
    *load >> m_highlight;
    *load >> m_forceHide;
    *load >> m_scaled;
    unsigned int ref;
    for (int i = 0; i < m_labelCount; ++i)
    {
        *load >> ref;
        m_labels[i] = static_cast<ZCHAROBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    }
    m_entries.Clear();
    int count;
    *load >> count;
    for (i = 0; i < count; ++i)
    {
        SEntry entry;
        load->Get(&entry, sizeof(entry));
        // AddSort returns the payload immediately after the reference word.
        REF* payload = m_entries.AddSort(0, 0.0f, entry.priority);
        SEntry* dest = reinterpret_cast<SEntry*>(payload - 1);
        *dest = entry;
    }
    return true;
}

void CSelectList::Load2()
{
}

void CSelectList::Load3()
{
    UpdateSpacing();
    if (m_scaled && GetSystem()->m_widthScale > 0.8f)
    {
        m_scaled = false;
        m_selectionBar->SetSize(m_selectionBar->m_width + 2, m_selectionBar->m_height);
    }
    ScaleFrame();
    char text[64];
    for (int i = 0; i < m_visible && i < m_labelCount; ++i)
    {
        if (m_labels[i]->m_text)
        {
            strcpy(text, m_labels[i]->m_text);
            m_labels[i]->Clear();
            m_labels[i]->SetText(text);
        }
    }
}
