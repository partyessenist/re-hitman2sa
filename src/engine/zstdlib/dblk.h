#ifndef REH2_DBLK_H
#define REH2_DBLK_H

#include "dbtags.h"

class MYSTR;
class REFTAB;

// PS2 dblk.cpp, FDR 1782. The tag is followed by unaligned payload bytes.
class DBLK
{
public:
    DBLK();
    DBLK(void* Data);
    void SetDataBlock(void* Data);
    unsigned int GetTotalSize();
    int GetCurOffset();
    void SetCurOffset(int Offset);
    void* GetDataBlockPtr();
    unsigned char GetType();
    void Reset();
    void LookupRemap(const unsigned int* pGeomRefRemap, unsigned int lNrGeomRefs,
                     const unsigned int* pMsgRemap, REFTAB* pSndRemap, bool bTestRefBits);
    void NextBlock();
    void Next();
    void Get();
    bool Goto(int lCount);
    void FindNext(unsigned char Type);
    unsigned int GetLen();
    void Cut(void* pCut, long lCutSize);
    void Get(double* Dat, int nr);
    void Get(float* Dat, int nr);
    void Get(unsigned int* Dat, int nr);
    void Get(unsigned short* Dat, int nr);
    void Get(bool* Dat, int nr);
    void Get(short* Dat, int nr);
    void Get(int* Dat, int nr);
    void Get(char* Dat);
    void Get(char** Dat);
    int Get(void** Dat);
    int Get(REFTAB* pRefTab);

    // SLUS has an empty definition. Inlining on Windows is inferred.
    void DumpDataBlock() {}

protected:
    virtual MYSTR ConvertFileName(const char* pFileName);

    class DATABLOCK
    {
        unsigned char m_cType;
    public:
        void SetType(unsigned char cType);
        int IsSameArray()
        {
            if (m_cType == DataTag::End)
                return 0;
            return (m_cType >> DataTag::ArrayBit) & 1;
        }
        unsigned char GetType()
        {
            if (m_cType == DataTag::End)
                return m_cType & 0xff;
            return m_cType & DataTag::TypeMask;
        }
    };
    unsigned int m_lLength;
    DATABLOCK* m_pDataBlock;
    DATABLOCK* m_pDataBlockStart;
};

// FDR 1782. The modifier edits existing fields. The simple editor
// can also grow the block and move the end marker.
class ZModifyDataBlock : public DBLK
{
public:
    ZModifyDataBlock();
    ZModifyDataBlock(void* pData);
    void Set(unsigned int lValue);
    void Set(float fValue);
    void Set(float* pValues, unsigned int lSize);
    void Set(char* pString, unsigned int lSize);
};

class ZSimpleEditDataBlock : public DBLK
{
public:
    ZSimpleEditDataBlock(void* pData, unsigned int lAllocatedLength);
    void Set();
    void Set(double Dat);
    void Set(float Dat);
    void Set(int Dat);
    void Set(unsigned int Dat);
    void Set(char* pString);
    void SetGeomRef(long Dat);
    void SetString(char* pString);
    void Set(void* Dat, unsigned long DatLen, unsigned char UseType);
    void SetMsg(long Dat);
    void SetSnd(long Dat);
    void SetData(unsigned char cType);
    unsigned int GetLength();

protected:
    void Fdw(unsigned char Type);
    void CheckRoom(int DatLen);
    ZSimpleEditDataBlock();
    ZSimpleEditDataBlock(void* Data);
    unsigned int m_lAllocLength;
};

class ZSimpleEditDataBlock2 : public ZSimpleEditDataBlock
{
public:
    ZSimpleEditDataBlock2(void* pData, unsigned int lAllocatedLength);
    void Set(char* Dat, unsigned char UseType);

protected:
    ZSimpleEditDataBlock2(void* Data);
    ZSimpleEditDataBlock2();
};

#endif
