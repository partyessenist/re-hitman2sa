// SLUS fastlookup.cpp (unit 1775) and the earlier Windows EXE retain
// this bitwise prefix tree immediately after CFastLookup2. Keep it local
// and uncalled. The packed Windows flags occupy one byte each, unlike the
// four-byte bool fields in the EE records.
#pragma pack(push, 1)
struct SFastBinDatArray
{
    void* pLookupDat;
    int lLookupLen;
    void* pDat;
    bool m_bRemoved;

    int GetDifferBitNr(char* pLookup, int lStartBitNr, int lEndBitNr);
};

struct SFastBinSplit
{
    SFastBinDatArray* pBinData;
    int lSplitBitNr;
    SFastBinSplit* pPrev;
    SFastBinSplit* pNxt[2];
};

class CFastLookup
{
public:
    SFastBinSplit* m_pTopBinSplit;
    LINKREFTAB* m_pFastBinSplits;
    LINKREFTAB* m_pFastBinData;

private:
    bool m_bGotStrings;
    int m_lLookupLen;
    int m_lBitNr;
    int m_lBitLen;
    SFastBinSplit* m_pBinSplit;
    SFastBinSplit* m_pPrevBinSplit;
    bool m_bCleanUp;
    void Clear();
    void Init();

public:
    explicit CFastLookup(bool bCleanUp);
    ~CFastLookup();
    void Reset();
    void Set(void* pLookup, void* pDat, int lLookupLen);
    void Set(int lLookup, void* pDat);
    void SetLowerCase(void* pLookup, void* pDat);
    void Remove(void* pLookup, int lLookupLen);
    void RemoveLowerCase(void* pLookup, int lLookupLen);
    void* Get(void* pLookup, int lLookupLen);
    void* GetLowerCase(void* pLookup);
    SFastBinSplit* InsertSplit(SFastBinSplit* pPrevBinSplit, SFastBinSplit* pNxtBinSplit,
        void* pLookup, int lBitNr, int lBitLen);

private:
    void GetLinkData(void* pLookup, int lLookupLen);

    // Inferred common test in Set, Remove and Get.
    bool SameLookup() const;
};
#pragma pack(pop)

inline CFastLookup::CFastLookup(bool bCleanUp)
{
    m_bCleanUp = bCleanUp;
    Init();
}

inline CFastLookup::~CFastLookup()
{
    Clear();
}

inline void CFastLookup::Init()
{
    m_bGotStrings = false;
    m_pFastBinSplits = new LINKREFTAB(8, (sizeof(SFastBinSplit) - 1) / sizeof(unsigned int));
    m_pFastBinData = new LINKREFTAB(8, (sizeof(SFastBinDatArray) - 1) / sizeof(unsigned int));
    m_pTopBinSplit = 0;
}

inline void CFastLookup::Clear()
{
    if (m_bCleanUp && m_bGotStrings && m_pFastBinData)
    {
        RefRun RRun;
        m_pFastBinData->RunInitNxtRef(&RRun);
        REF* pRef;
        while ((pRef = m_pFastBinData->RunNxtRefPtr(&RRun)) != 0)
            delete[] reinterpret_cast<char*>(*pRef);
    }
    delete m_pFastBinData;
    delete m_pFastBinSplits;
}

inline void CFastLookup::Reset()
{
    Clear();
    Init();
}

inline bool CFastLookup::SameLookup() const
{
    return m_pBinSplit && m_lBitNr == m_pBinSplit->lSplitBitNr && m_lBitNr == m_lBitLen;
}

inline void CFastLookup::Set(void* pLookup, void* pDat, int lLookupLen)
{
    GetLinkData(pLookup, lLookupLen);
    if (SameLookup())
    {
        m_pBinSplit->pBinData->pDat = pDat;
        m_pBinSplit->pBinData->m_bRemoved = false;
        return;
    }
    SFastBinSplit* pNewSplit = InsertSplit(m_pPrevBinSplit, m_pBinSplit, pLookup, m_lBitNr, m_lBitLen);
    pNewSplit->pBinData = reinterpret_cast<SFastBinDatArray*>(m_pFastBinData->Add(0) - 1);
    SFastBinDatArray* pBinData = pNewSplit->pBinData;
    pBinData->pLookupDat = pLookup;
    pBinData->lLookupLen = m_lLookupLen;
    pBinData->pDat = pDat;
    pBinData->m_bRemoved = false;
}

inline void CFastLookup::Set(int lLookup, void* pDat)
{
    // The earlier Windows overload passes the address of the by-value
    // argument. Set stores that pointer on insertion, so it can dangle.
    Set(&lLookup, pDat, sizeof(lLookup));
}

inline void CFastLookup::SetLowerCase(void* pLookup, void* pDat)
{
    MYSTR sName(static_cast<char*>(pLookup));
    sName.ToLower();
    char* pName = new char[strlen(static_cast<char*>(pLookup)) + 1];
    strcpy(pName, sName);
    Set(pName, pDat, 0);
}

inline void CFastLookup::Remove(void* pLookup, int lLookupLen)
{
    GetLinkData(pLookup, lLookupLen);
    if (SameLookup())
        m_pBinSplit->pBinData->m_bRemoved = true;
}

inline void CFastLookup::RemoveLowerCase(void* pLookup, int lLookupLen)
{
    MYSTR sName(static_cast<char*>(pLookup));
    sName.ToLower();
    Remove(static_cast<char*>(sName), lLookupLen);
}

inline void* CFastLookup::GetLowerCase(void* pLookup)
{
    MYSTR sName(static_cast<char*>(pLookup));
    sName.ToLower();
    return Get(static_cast<char*>(sName), 0);
}

inline void* CFastLookup::Get(void* pLookup, int lLookupLen)
{
    GetLinkData(pLookup, lLookupLen);
    if (SameLookup() && !m_pBinSplit->pBinData->m_bRemoved)
        return m_pBinSplit->pBinData->pDat;
    return 0;
}

// Inferred helpers share the repeated branch logic in GetLinkData and
// InsertSplit. The first differing bit is counted from the high bit.
static inline int LookupBit(void* pLookup, int lBitNr)
{
    return (static_cast<unsigned char*>(pLookup)[lBitNr >> 3] & (0x80 >> (lBitNr & 7))) ? 1 : 0;
}

inline void CFastLookup::GetLinkData(void* pLookup, int lLookupLen)
{
    if (!lLookupLen)
    {
        m_bGotStrings = true;
        lLookupLen = strlen(static_cast<char*>(pLookup));
    }
    m_lLookupLen = lLookupLen;
    int lBitLen = lLookupLen * 8;
    int lBitNr = 0;
    SFastBinSplit* pBinSplit = m_pTopBinSplit;
    SFastBinSplit* pPrevBinSplit = 0;
    while (pBinSplit)
    {
        int lEndBitNr = pBinSplit->lSplitBitNr;
        if (lBitLen < lEndBitNr)
            lEndBitNr = lBitLen;
        lBitNr = pBinSplit->pBinData->GetDifferBitNr(static_cast<char*>(pLookup), lBitNr, lEndBitNr);
        if (lBitNr != pBinSplit->lSplitBitNr || lBitNr == lBitLen)
            break;
        pPrevBinSplit = pBinSplit;
        pBinSplit = pBinSplit->pNxt[LookupBit(pLookup, lBitNr)];
    }
    m_lBitNr = lBitNr;
    m_pBinSplit = pBinSplit;
    m_lBitLen = lBitLen;
    m_pPrevBinSplit = pPrevBinSplit;
}

static inline void InsertPrefix(SFastBinSplit* pPrevBinSplit, SFastBinSplit* pNxtBinSplit,
    SFastBinSplit* pNewSplit, int lBitNr)
{
    int dir = LookupBit(pNxtBinSplit->pBinData->pLookupDat, lBitNr);
    pNewSplit->lSplitBitNr = lBitNr;
    pNewSplit->pNxt[0] = 0;
    pNewSplit->pNxt[1] = 0;
    pNewSplit->pNxt[dir] = pNxtBinSplit;
    pNewSplit->pPrev = pPrevBinSplit;
    pNxtBinSplit->pPrev = pNewSplit;
}

static inline void SplitBranch(SFastBinSplit* pPrevBinSplit, SFastBinSplit* pNxtBinSplit,
    SFastBinSplit* pNew, SFastBinSplit* pNewSplit, int lBitNr, int lBitLen)
{
    int dir = LookupBit(pNxtBinSplit->pBinData->pLookupDat, lBitNr);
    pNew->lSplitBitNr = lBitNr;
    pNew->pBinData = pNxtBinSplit->pBinData;
    pNew->pNxt[0] = pNewSplit;
    pNew->pNxt[1] = pNewSplit;
    pNew->pNxt[dir] = pNxtBinSplit;
    pNew->pPrev = pPrevBinSplit;
    pNxtBinSplit->pPrev = pNew;
    pNewSplit->lSplitBitNr = lBitLen;
    pNewSplit->pNxt[0] = 0;
    pNewSplit->pNxt[1] = 0;
    pNewSplit->pPrev = pNew;
}

inline SFastBinSplit* CFastLookup::InsertSplit(SFastBinSplit* pPrevBinSplit, SFastBinSplit* pNxtBinSplit,
    void* pLookup, int lBitNr, int lBitLen)
{
    SFastBinSplit* pNewSplit = reinterpret_cast<SFastBinSplit*>(m_pFastBinSplits->Add(0) - 1);
    if (!pPrevBinSplit)
    {
        if (!m_pTopBinSplit)
        {
            m_pTopBinSplit = pNewSplit;
            pNewSplit->pPrev = 0;
            pNewSplit->pNxt[0] = 0;
            pNewSplit->pNxt[1] = 0;
            pNewSplit->lSplitBitNr = lBitLen;
        }
        else if (lBitNr == lBitLen)
        {
            InsertPrefix(0, pNxtBinSplit, pNewSplit, lBitNr);
            m_pTopBinSplit = pNewSplit;
        }
        else
        {
            SFastBinSplit* pNew = reinterpret_cast<SFastBinSplit*>(m_pFastBinSplits->Add(0) - 1);
            SplitBranch(0, pNxtBinSplit, pNew, pNewSplit, lBitNr, lBitLen);
            m_pTopBinSplit = pNew;
        }
    }
    else if (!pNxtBinSplit)
    {
        pPrevBinSplit->pNxt[LookupBit(pLookup, lBitNr)] = pNewSplit;
        pNewSplit->pPrev = pPrevBinSplit;
        pNewSplit->lSplitBitNr = lBitLen;
        pNewSplit->pNxt[0] = 0;
        pNewSplit->pNxt[1] = 0;
    }
    else if (lBitNr == lBitLen)
    {
        InsertPrefix(pPrevBinSplit, pNxtBinSplit, pNewSplit, lBitNr);
        pPrevBinSplit->pNxt[LookupBit(pLookup, pPrevBinSplit->lSplitBitNr)] = pNewSplit;
    }
    else
    {
        SFastBinSplit* pNew = reinterpret_cast<SFastBinSplit*>(m_pFastBinSplits->Add(0) - 1);
        SplitBranch(pPrevBinSplit, pNxtBinSplit, pNew, pNewSplit, lBitNr, lBitLen);
        pPrevBinSplit->pNxt[LookupBit(pLookup, pPrevBinSplit->lSplitBitNr)] = pNew;
    }
    return pNewSplit;
}

inline int SFastBinDatArray::GetDifferBitNr(char* pLookup, int lStartBitNr, int lEndBitNr)
{
    char* p2 = static_cast<char*>(pLookupDat);
    char* pLookupEnd = pLookup + (lEndBitNr >> 3);
    lStartBitNr >>= 3;
    pLookup += lStartBitNr;
    p2 += lStartBitNr;
    lStartBitNr <<= 3;
    int len = pLookupEnd - pLookup;
    int a;
    for (a = 0; a != len; ++a)
        if (pLookup[a] != p2[a])
            break;
    lStartBitNr += a << 3;
    int rest = lEndBitNr - lStartBitNr;
    // If a whole byte differed, seven matching bits already identify
    // the eighth bit as the first difference.
    if (rest > 7)
        rest = 7;
    unsigned char b = 0x80;
    int c;
    for (c = 0; c != rest; ++c)
    {
        if ((pLookup[a] & b) != (p2[a] & b))
            break;
        b >>= 1;
    }
    return lStartBitNr + c;
}
