#ifndef REH2_SAVEINV_H
#define REH2_SAVEINV_H

// SLUS CStatisticsScreen::ShowValues and CSaveInv::SetStatistics
// retain the parameter type. The two 11-bit scores are named for their use.
// Counter names follow the numbered groups under the statistics Texts window.
struct sStatStruct
{
    char scene[8];
    unsigned int shotsFired;
    unsigned int closeEncounters;
    unsigned int headshots;
    unsigned int alerts;
    unsigned int enemiesKilled;
    unsigned int enemiesHarmed;
    unsigned int innocentsKilled;
    unsigned int innocentsHarmed;
    unsigned int stealth;
    unsigned int aggression;
    int seconds;
    int savesUsed;
};

class CSaveInvBuffer
{
public:
    CSaveInvBuffer();
    void* Data();
    unsigned int ByteCount();
    unsigned int Read(void* data, unsigned int size);
    unsigned int Write(void* data, unsigned int size);
    void SetByteCount(unsigned int count);
    void ResetPosition();
    void Clear();

private:
    unsigned int m_position;
    unsigned int m_byteCount;
    unsigned char m_buffer[0x4800];
};

#pragma pack(push, 1)

// SLUS provides a one-slot abstract SZBase table beside these five records.
class SZBase
{
public:
    SZBase() {}
    // Inferred from the four named record constructions in SaveInv.cpp.
    explicit SZBase(const char* name);
    virtual int GetType() = 0;

    char m_name[128];
};

class CHeader : public SZBase
{
public:
    CHeader() {}
    CHeader(const char* name, __int64 time, int difficulty, bool completed)
        : SZBase(name)
    {
        m_header.version = 0x10f;
        m_header.flag = completed;
        m_header.timestamp = time;
        m_header.difficulty = difficulty;
    }
    virtual int GetType() { return 0; }
    // Windows copies a packed 45-byte record and supplies the slot number on read.
    struct HeaderData
    {
        __int64 timestamp;
        int difficulty;
        int slot;
        int version;
        bool flag;
        char lastCompletedScene[8];
        char highestCompletedScene[8];
        char scene[8];

        // Both slot scans process valid headers in file number order.
        void CheckSlotGap(int& index, int& nextSlot) const
        {
            if (!nextSlot && ++index != slot)
                nextSlot = index;
        }
    } m_header;
};

class CChooseableWeapon : public SZBase
{
public:
    CChooseableWeapon() {}
    explicit CChooseableWeapon(const char* name);
    virtual int GetType() { return 1; }
};

class CSelectedWeapon : public SZBase
{
public:
    CSelectedWeapon() {}
    explicit CSelectedWeapon(const char* name);
    virtual int GetType() { return 2; }
};

class CStatistics : public SZBase
{
public:
    CStatistics() {}
    CStatistics(const char* name, const sStatStruct& stats);
    virtual int GetType() { return 3; }
    sStatStruct m_stats;
};

class CAmmo : public SZBase
{
public:
    CAmmo() {}
    CAmmo(const char* name, int count);
    virtual int GetType() { return 4; }
    int m_count;
};

#pragma pack(pop)

template<class T>
class CSaveVector
{
public:
    CSaveVector();
    ~CSaveVector();
    bool Load(CSaveInvBuffer* buffer);
    bool Save(CSaveInvBuffer* buffer);
    void AddItem(const T& item);
    int GetNoOfData();
    T* GetPtrElement(int index);
private:
    int m_capacity;
    int m_last;
    T* m_data;
};

class CSaveInventory
{
public:
    CSaveInventory();
    ~CSaveInventory();
    bool LoadVectors(CSaveInvBuffer* buffer);
    bool SaveVectors(CSaveInvBuffer* buffer);

    bool LoadInv(char* path);
    bool SaveInv(char* path);

    void AddHeader(CHeader item);
    void AddChooseableWeapon(CChooseableWeapon item);
    void AddSelectedWeapon(CSelectedWeapon item);
    void AddStatistics(CStatistics item);
    void AddAmmo(CAmmo item);
    int GetNrOfHeaders();
    int GetNrOfChooseableWeapons();
    int GetNrOfSelectedWeapons();
    int GetNrOfStatistics();
    int GetNrOfAmmo();
    CHeader* GetPtrHeader(int index);
    CChooseableWeapon* GetPtrChooseableWeapon(int index);
    CSelectedWeapon* GetPtrSelectedWeapon(int index);
    CStatistics* GetPtrStatistics(int index);
    CStatistics* GetPtrStatistics(const char* name);
    CAmmo* GetPtrAmmo(int index);

private:
    CSaveVector<CHeader> m_header;
    CSaveVector<CChooseableWeapon> m_chooseableWeapon;
    CSaveVector<CSelectedWeapon> m_selectedWeapon;
    CSaveVector<CStatistics> m_statistics;
    CSaveVector<CAmmo> m_ammo;
};

class CGlobalCom;
class REFTAB32;
class MYSTR;

class CSaveInv
{
public:
    CSaveInv();
    ~CSaveInv();
    static MYSTR __fastcall GetFileName(unsigned int slot);
    bool Save(int slot, int difficulty, bool completed, bool skipStatistics);
    bool Load(int slot);
    CHeader::HeaderData GetHeader(int slot);
    void GetHeaders(REFTAB32* slots);
    void AddChooseableWeapon(const char* name);
    void AddAmmo(const char* name, int count, bool replace);
    void ClearAmmo();
    void Clear();
    void ClearSelected();
    // Shared by the level and inventory menus and the C7-1 loading screen.
    void ClearLoadout()
    {
        ClearSelected();
        ClearAmmo();
    }

    void SelectWeapon(const char* name, bool keep);
    MYSTR GetSelectedWeapon(int index);
    int GetNrChooseable();
    int GetNrSelected();
    int GetNrAmmo();
    MYSTR GetChooseable(int index);
    MYSTR GetAmmo(int index, int& count);
    int GetNrStatistics();
    void SetStatistics(sStatStruct stats);
    sStatStruct GetStatistics(const char* scene);
    sStatStruct GetStatistics(int index);

private:
    // Declaration from SLUS and the Windows callers. Access is provisional.
    MYSTR Crypt(MYSTR name);
    MYSTR Crypt(const char* name);

    // The static member names survive in SLUS. Element type and field names are provisional.
    struct LevelName
    {
        const char* number;
        const char* scene;
    };
    static LevelName s_asLevelname[21];
    static CSaveInvBuffer m_Stats;

    CGlobalCom* m_global;
    int m_chooseable;
    int m_ammo;
    int m_selected;
    int m_statistics;
};

#endif
