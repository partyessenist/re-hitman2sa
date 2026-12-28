#ifndef REH2_ZCOLORMASK_H
#define REH2_ZCOLORMASK_H

// PS2 zmalloc.cpp, FDR 1758. dwSize holds the shift to an eight-bit channel.
class ZColorMask
{
    struct _ZColorMask
    {
        unsigned int dwMask[4];
        unsigned int dwPos[4];
        unsigned int dwSize[4];
    };

    _ZColorMask m_Src;
    _ZColorMask m_Dst;

public:
    // Windows helper for the fixed source format of decoded DXT1 blocks.
    template<class T>
    void InitARGB(const T* output)
    {
        m_Src.dwMask[0] = 0xff0000;
        m_Src.dwMask[1] = 0xff00;
        m_Src.dwMask[2] = 0xff;
        m_Src.dwMask[3] = 0xff000000;
        InitShifters(m_Src);
        InitDst(output->red, output->green, output->blue, output->alpha);
    }

    void InitSrc(unsigned int r, unsigned int g, unsigned int b, unsigned int a)
    {
        m_Src.dwMask[0] = r;
        m_Src.dwMask[1] = g;
        m_Src.dwMask[2] = b;
        m_Src.dwMask[3] = a;
        InitShifters(m_Src);
    }

    void InitDst(unsigned int r, unsigned int g, unsigned int b, unsigned int a)
    {
        m_Dst.dwMask[0] = r;
        m_Dst.dwMask[1] = g;
        m_Dst.dwMask[2] = b;
        m_Dst.dwMask[3] = a;
        InitShifters(m_Dst);
    }

    int SrcToDst(unsigned int dwColor, bool bAlphaInvert) const
    {
        unsigned int r = ((((dwColor & m_Src.dwMask[0]) >> m_Src.dwPos[0]) << m_Src.dwSize[0])
            >> m_Dst.dwSize[0]) << m_Dst.dwPos[0];
        unsigned int g = ((((dwColor & m_Src.dwMask[1]) >> m_Src.dwPos[1]) << m_Src.dwSize[1])
            >> m_Dst.dwSize[1]) << m_Dst.dwPos[1];
        unsigned int b = ((((dwColor & m_Src.dwMask[2]) >> m_Src.dwPos[2]) << m_Src.dwSize[2])
            >> m_Dst.dwSize[2]) << m_Dst.dwPos[2];
        unsigned int a;
        if (bAlphaInvert)
            a = ((0xffUL - (((dwColor & m_Src.dwMask[3]) >> m_Src.dwPos[3]) << m_Src.dwSize[3]))
                >> m_Dst.dwSize[3]) << m_Dst.dwPos[3];
        else
            a = ((((dwColor & m_Src.dwMask[3]) >> m_Src.dwPos[3]) << m_Src.dwSize[3])
                >> m_Dst.dwSize[3]) << m_Dst.dwPos[3];
        return b + r + g + a;
    }

private:
    void InitShifters(_ZColorMask& Mask)
    {
        for (unsigned int i = 0; i < 4; ++i)
        {
            unsigned int dwMask = Mask.dwMask[i];
            Mask.dwPos[i] = 0;
            Mask.dwSize[i] = 8;
            while (dwMask && !(dwMask & 1))
            {
                ++Mask.dwPos[i];
                dwMask >>= 1;
            }
            while (dwMask)
            {
                --Mask.dwSize[i];
                dwMask >>= 1;
            }
        }
    }
};

#endif
