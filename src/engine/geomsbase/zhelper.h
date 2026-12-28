#ifndef REH2_ZHELPER_H
#define REH2_ZHELPER_H

#include "zstdobj.h"

class ZHELPER : public ZSTDOBJ
{
public:
    ZHELPER(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual void CalcCenSize();
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void ModifyBox(const float*, const float*, const float*, int);
    virtual void ModifyLine(const float*, const float*, int);
    virtual void ModifySphere(const float*, const float*, const float*, int);
    virtual void ModifyText(const float*, const char*, int);
    virtual void DispText(int);
    virtual void DispLine(int);
    virtual void DispBox(int);
    virtual void DispSphere(int);
    virtual void DispMat(int);

    // Display bits are inferred from the five Disp methods.
    enum Display
    {
        ShowMat = 1,
        ShowSphere = 2,
        ShowLine = 4,
        ShowBox = 8,
        ShowText = 16
    };

    unsigned int m_flags;
    float m_sphere[3];
    float m_box[3];
    float m_length;
    int m_lineColor;
    int m_sphereColor;
    int m_textColor;
    char* m_text;

private:
    void SetDisplay(Display mode, int enabled, unsigned int excluded = 0);
};

#endif
