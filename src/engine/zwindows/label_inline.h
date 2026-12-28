#ifndef REH2_LABEL_INLINE_H
#define REH2_LABEL_INLINE_H

#include "engine/zwindows/interface.h"

// A leading percent marks literal text. Other labels are localization IDs.
// Preserve MYSTR conversion at both the test and the selected call.
template<class T>
static inline void SetWindowLabel(ZCHAROBJ* object, const T& text)
{
    if (*text == '%')
        object->SetText(text + 1);
    else
        object->SetTextId("", text);
}

#endif
