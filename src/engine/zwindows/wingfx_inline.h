#ifndef REH2_WINGFX_INLINE_H
#define REH2_WINGFX_INLINE_H

static inline void FinishTextButton(ZBUTTON* button, ZCHAROBJ* label, unsigned int id, unsigned int alignment)
{
    button->SetControlId(id);
    button->ClassInit();
    button->m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, 0);
    button->ClassInit2();
    button->SetState(ControlState::Normal);
    label->SetAlignment(alignment);
}

#endif
