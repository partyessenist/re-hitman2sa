#ifndef REH2_DISPLAY_INLINE_H
#define REH2_DISPLAY_INLINE_H

#include "engine/ref.h"
#include "engine/zwindows/winsys.h"
#include "engine/zwindows/zlineobj.h"

// Separate GUI cameras draw these groups. Skip them during parent traversal.
static inline void ExcludeCameraRootFromParent(const REF& ref)
{
    ZGROUP* root = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    root->m_groupControl |= ZGROUP::SkipParentTraversal;
}

static inline float DisplayWidthScale(const ZWINDOWS* system)
{
    return system->m_widthScale;
}

template<class T>
inline void BindDisplayEvent(T*& target, const REF& ref, const char* name)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (geom)
    {
        T* event = static_cast<T*>(geom->FindEvent(name));
        if (event)
            target = event;
    }
}

static inline ZCHAROBJ* FindSubtitleOutline(ZLINEOBJ* subtitle)
{
    return static_cast<ZCHAROBJ*>(static_cast<ZGROUP*>(subtitle->Parent())->FindGeom("SubTitles_Outline", 0));
}

static inline void WriteSubtitlePair(ZLINEOBJ* const& subtitle, ZCHAROBJ* const& outline, const char* text)
{
    subtitle->SetText(text);
    outline->SetText(subtitle->m_text);
}

static inline void ClearSubtitlePair(ZLINEOBJ* subtitle, ZCHAROBJ* const& outline)
{
    subtitle->Clear();
    outline->Clear();
}

static inline void SetSubtitleWidth(ZLINEOBJ* subtitle, ZCHAROBJ* const& outline, float width)
{
    subtitle->SetWidth((int)width);
    // The packed outline is a ZCHAROBJ. Only line objects have a width setter.
    if (outline->IsDerivedFrom(ZLINEOBJ::TypeID))
        static_cast<ZLINEOBJ*>(outline)->SetWidth((int)(width * 2.0f));
}

#endif
