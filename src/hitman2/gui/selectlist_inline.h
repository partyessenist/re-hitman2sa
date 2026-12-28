#ifndef REH2_SELECTLIST_INLINE_H
#define REH2_SELECTLIST_INLINE_H

#include "engine/audio/soundset_inline.h"
#include "engine/zstdlib/dbtags.h"
#include "hitman2/gui/selectionentry.h"
#include "hitman2/gui/displayframe.h"

template<class T>
inline void SetSelectListFrames(T* list, REF border, REF backlight, REF selectionBar)
{
    list->m_frame.Resolve(border, backlight);
    list->m_selectionBar = static_cast<ZFRAME*>(g_pSysInterface->m_engine->GeomRefToPtr(selectionBar));
}

static inline void CopySelectEntry(SEntry& entry, const SEntry* item)
{
    entry.priority = item->priority;
    entry.ref = item->ref;
    strncpy(entry.text, item->text, sizeof(entry.text));
}

template<class T>
inline void ClearSelectList(T* list)
{
    list->m_entries.Clear();
    list->m_highlight = false;
    list->m_focus = 0;
    list->m_selected = 0;
    list->m_firstRow = 0;
}

template<class T>
inline void SelectEntryAdded(T* list)
{
    list->m_dirty = true;
    if (!list->m_highlight)
    {
        list->m_selected = 0;
        list->m_focus = 0;
        list->m_firstRow = 0;
    }
}

// Linked entries use signed virtual counts. The draw list indexes its array with unsigned values.
template<class T, class Index>
inline void SetSelectListIndex(T* list, Index i)
{
    list->m_selected = i;
    if (list->m_selected > list->m_entries.Count() - list->m_labelCount)
    {
        list->m_focus = list->m_selected - list->m_entries.Count() + list->m_labelCount;
        list->m_firstRow = list->m_entries.Count() - list->m_labelCount;
    }
    else if (list->m_entries.Count() > list->m_labelCount)
    {
        list->m_focus = 0;
        list->m_firstRow = i;
    }
    else
    {
        list->m_focus = i;
        list->m_firstRow = 0;
    }
}

static inline bool SameSelectEntry(const SEntry* item, const SEntry* entry)
{
    return !stricmp(item->text, entry->text) && item->ref == entry->ref;
}

template<class T>
inline void ShowListEntry(T* list, int i)
{
    unsigned int color = 0;
    list->m_labels[i]->SetText(list->GetStringNr((list->m_firstRow + i) % list->m_visible));
    if (list->m_highlight && (list->m_visible > 1 || (list->m_visible == 1 && list->m_highlightSingle)) &&
        list->m_selected == (list->m_firstRow + i) % list->m_visible)
        color = 0xffffff;
    list->m_labels[i]->SetColor(color);
}

template<class T>
inline void ShowSelectedEntry(T* list, int i)
{
    char* text = list->GetStringNr(list->m_selected);
    if (!*text)
        list->m_labels[i]->Clear();
    else
        list->m_labels[i]->SetText(text);
}

template<class T>
inline void SelectListNext(T* list)
{
    if (list->m_entries.Count() < 2 || list->m_selected + 1 == list->m_entries.Count())
        return;
    list->PlayScrollSound();
    list->m_selected = (list->m_selected + 1) % list->m_entries.Count();
    --list->m_offset;
    list->UpdateDisplay();
}

template<class T>
inline void SelectListPrev(T* list)
{
    if (list->m_entries.Count() < 2 || !list->m_selected)
        return;
    list->PlayScrollSound();
    int count = list->m_entries.Count();
    list->m_selected = (list->m_selected + count - 1) % count;
    ++list->m_offset;
    list->UpdateDisplay();
}

template<class T>
inline void MoveSelectListFocus(T* list, int target)
{
    if (target < list->m_focus)
    {
        int count = list->m_focus - target;
        for (int i = 0; i < count; ++i)
            list->SelectPrev();
    }
    else
    {
        int count = target - list->m_focus;
        for (int i = 0; i < count; ++i)
            list->SelectNext();
    }
}

// The two controls apply the same fade and update the Backlight children.
template<class T>
inline void UpdateSelectListFade(T* list)
{
    if (!list->m_time.secs)
    {
        list->m_visibility += g_pSysInterface->m_displayDelta * 4.0f;
        if (list->m_visibility >= 1.0f)
        {
            list->m_visibility = 1.0f;
            list->m_time = g_pSysInterface->m_actTime;
        }
        list->SetVisibility(list->m_visibility);
    }
    else if (g_pSysInterface->m_actTime.secs - list->m_time.secs > TIMETYPE(5).secs)
    {
        list->m_visibility -= g_pSysInterface->m_displayDelta * 2.0f;
        if (list->m_visibility <= 0.6f)
        {
            list->m_visibility = 0.6f;
            list->m_time = TIMETYPE();
            list->Deactivate(EventType::FrameUpdate, false);
        }
        list->SetVisibility(list->m_visibility);
    }
}
inline void SetSelectListAlpha(ZWINGROUP* const& group, int alpha)
{
    for (const ZBaseGeom* geom = group->m_pBaseGeom; geom; group->RecurGetNext(&geom))
    {
        const char* name = geom->Name();
        geom->Parent()->Name(); // Both builds also read the parent name.
        if (geom->IsDerivedFrom(ZWINOBJ::TypeID) && strstr(name, "Backlight"))
            static_cast<ZWINOBJ*>(geom->m_pExtraGeom)->SetAlpha(alpha);
    }
}

template<class T>
inline void BeginSelectListFade(T* list)
{
    if (list->m_fade)
    {
        if (list->m_visibility < 0.6f)
            list->m_visibility = 0;
        list->Activate(EventType::FrameUpdate);
        list->m_time = TIMETYPE();
        list->FrameUpdate();
    }
}

template<class T>
inline void ResizeSelectList(T* list)
{
    if (list->m_fitRows && list->m_dirty)
    {
        if (list->m_visible && list->m_visible <= list->m_labelCount)
        {
            switch (list->m_visible)
            {
            case 1:
                list->m_frame.border->SetSize(list->m_frameWidth, list->m_margin);
                list->m_frame.backlight->SetSize(list->m_frameWidth, list->m_margin);
                break;
            case 2:
                list->m_frame.border->SetSize(list->m_frameWidth, list->m_margin * 2);
                list->m_frame.backlight->SetSize(list->m_frameWidth, list->m_margin * 2);
                break;
            case 3:
                list->m_frame.border->SetSize(list->m_frameWidth, list->m_margin * 3);
                list->m_frame.backlight->SetSize(list->m_frameWidth, list->m_margin * 3);
                break;
            default:
                list->m_frame.border->SetSize(list->m_frameWidth, list->m_margin * list->m_visible);
                list->m_frame.backlight->SetSize(list->m_frameWidth, list->m_margin * list->m_visible);
                break;
            }
        }
        list->m_dirty = false;
    }
    else if (!list->m_fitRows)
    {
        list->m_frame.border->SetSize(list->m_frameWidth, list->m_margin * list->m_labelCount);
        list->m_frame.backlight->SetSize(list->m_frameWidth, list->m_margin * list->m_labelCount);
    }
}

template<class T>
inline void ScrollSelectList(T* list)
{
    if (list->m_offset > 0)
    {
        if (!list->m_focus)
        {
            if (!list->m_firstRow)
                list->m_firstRow = list->m_visible - 1;
            else
                --list->m_firstRow;
        }
        else
            --list->m_focus;
        --list->m_offset;
    }
    if (list->m_offset < 0)
    {
        if (list->m_focus == list->m_labelCount - 1)
        {
            if (list->m_firstRow == list->m_visible - 1)
                list->m_firstRow = 0;
            else
                ++list->m_firstRow;
        }
        else
            ++list->m_focus;
        ++list->m_offset;
    }
}

static inline ZItemTemplate* SelectListItemTemplate(unsigned int ref)
{
    ZItem* item = REH2_RESOLVE_ITEM(ref);
    return item ? item->GetItemTemplate() : 0;
}

static inline const char* SelectListShortName(const char* key)
{
    return g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
        "AllLevels/Items/ShortNames", key);
}

template<class T>
inline void ReadSelectListSettings(T* list, DBREAD& input)
{
    list->m_keep = (int)input != 0;
    list->m_hideEmpty = (int)input != 0;
    list->m_fitRows = (int)input != 0;
    list->m_alignRight = (int)input != 0;
    list->m_highlightSingle = (int)input != 0;
    list->m_fade = (int)input != 0;
    list->m_labelCount = input;
    list->m_fontRef = input;
    unsigned int sound = 0;
    if (input.GetType() == DataTag::SndRef)
        sound = input;
    if (g_pSysInterface->m_sound && sound)
        list->m_wave = FindSoundSetMember(sound, "OSD_Cursor*");
    list->m_margin = 15;
    list->m_selectionBar->SetColor(0u);
    list->m_alignment = list->m_frame.border->GetAlignment();
}

template<class T>
inline void CreateSelectListLabels(T* list)
{
    ZWinGfxHandler* gfx = list->GetSystem()->GetGfxHandler();
    ZFONT* font = static_cast<ZFONT*>(g_pSysInterface->m_engine->GeomRefToPtr(list->m_fontRef));
    for (int i = 0; i < list->m_labelCount; ++i)
    {
        list->m_labels[i] = gfx->CreateText(list->m_geom, "");
        if (font)
            list->m_labels[i]->SetFont(font);
    }
}

template<class T>
inline void OpenSelectList(T* list)
{
    if (list->m_fade)
    {
        list->m_visibility = 0.0f;
        list->Activate(EventType::FrameUpdate);
        list->m_time = TIMETYPE();
        list->FrameUpdate();
    }
    list->m_open = true;
}

#endif
