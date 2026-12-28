#ifndef REH2_DBREAD_H
#define REH2_DBREAD_H

#include "dbtags.h"

class REFTAB;

class DBREAD
{
public:
    DBREAD() : m_pDataBlock(0) {}
    DBREAD& operator=(DBREAD Start);
    DBREAD& operator=(float Value);
    int GetArray(int* pArray);
    int GetArray(float* pArray);
    int GetArray(double* pArray);
    void GetFileName(char* pFileName);
    void Next();
    void GetRefTab(REFTAB* prtGeoms);
    int GetData(void** pData);
    operator float();
    operator int();
    operator unsigned int();
    operator short();
    operator unsigned short();
    operator char*();
    unsigned char GetType()
    {
        // The signed char promotes to -1 for END, so Windows returns 63.
        if (*m_pDataBlock == DataTag::End)
            return *m_pDataBlock;
        return *m_pDataBlock & DataTag::TypeMask;
    }
    void* GetDataBlock() { return m_pDataBlock; }
    void SetDataBlock(void* data) { m_pDataBlock = (char*)data; }
    bool IsValid();

protected:
    int Get32();
    float Get();
    bool IsSameArray();
    char* m_pDataBlock;
};

inline bool DBREAD::IsValid()
{
    return m_pDataBlock != 0;
}

#endif
