#ifndef REH2_FASTLOOKUP_H
#define REH2_FASTLOOKUP_H

struct SBinTreeNode;
class ZValTree;
class LINKREFTAB;

struct SFastLink
{
    void* m_pLookup;
    int m_lLookupLen;
    unsigned int m_lVal;
};

#pragma pack(push, 1)
class CFastLookup2
{
public:
    explicit CFastLookup2(int lReftabSize);
    ~CFastLookup2();
    void Reset();
    void Set(const char* pLookup, unsigned int lVal);
    void SetLowerCase(const char* pLookup, unsigned int lVal);
    void Remove(const char* pLookup, int lLookupLen = 0);
    const char* GetFirstString() const;
    SBinTreeNode* First(const char*& szKey, unsigned int& lVal) const;
    SBinTreeNode* Next(SBinTreeNode* iter, const char*& szKey, unsigned int& lVal) const;
    void RemoveLowerCase(const char* pLookup);
    unsigned int GetLowerCase(const char* pLookup);
    unsigned int Get(const char* pLookup) const;
    unsigned int GetFileLen();
    unsigned int SaveToMem(char* pDst, unsigned int lSize);
    void LoadFromMem(char* pSrc, unsigned int lSize);
    bool Exists(const char* pLookup);

protected:
    void LoadStringVal(char* pLookup, unsigned int lVal);
    SFastLink* FindFastLink(LINKREFTAB* pList, const char* pLookup, int lLookupLen) const;
    SFastLink* PrepareFastLink(const char* pLookup, int lLookupLen);
    int CalcChkSum(const char* pLookup, int lLookupLen) const;
    void Clear();

    ZValTree* m_pChkSumTree;
    bool m_bStatic;
    bool m_bRuntime;
};
#pragma pack(pop)

#endif
