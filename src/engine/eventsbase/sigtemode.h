#ifndef REH2_SIGTE_MODE_H
#define REH2_SIGTE_MODE_H

// SigteCon_CrossHairMode has the same payload on Windows and PS2.
// Names are provisional. Both Mouse and Initial use the mouse delta.
struct SigteMode
{
    enum { Mouse, Center, FixedPosition, Initial, Hide, Restore };

    int mode;
    float position[3];
};

#endif
