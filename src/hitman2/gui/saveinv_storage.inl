void CSaveInv::GetHeaders(REFTAB32* slots)
{
    MYSTR path;
    for (int i = 0; i < 100; ++i)
    {
        path = GetFileName(i);
        if (g_pSysFile->Exists(path, false))
            slots->Add(i);
    }
}

void CSaveInv::AddChooseableWeapon(const char* name)
{
    m_global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR key;
    MYSTR weapon;
    for (int i = 0; i < m_chooseable; ++i)
    {
        g_pSysInterface->BeforeFormat()->SPrintF(key, "c%d", i);
        m_global->GetVal(key, weapon);
        if (!strcmp(name, weapon))
            goto done;
    }
    g_pSysInterface->BeforeFormat()->SPrintF(key, "c%d", m_chooseable);
    m_global->SetVal(key, name, CCOM_TYPE_STRING);
    ++m_chooseable;
done:
    return;
}

void CSaveInv::AddAmmo(const char* name, int count, bool replace)
{
    m_global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR key;
    MYSTR ammo;
    int previous = 0;
    for (int i = 0; i < m_ammo; ++i)
    {
        g_pSysInterface->BeforeFormat()->SPrintF(key, "a%d", i);
        if (m_global->GetVal(key, ammo) && !strcmp(name, ammo))
        {
            m_global->GetVal(ammo, &previous);
            // The sum is checked before the replacement flag, even when replacing.
            if (previous + count > 500)
                m_global->SetVal(ammo, 500, CCOM_TYPE_INT32);
            else if (replace)
                m_global->SetVal(ammo, count, CCOM_TYPE_INT32);
            else
                m_global->SetVal(ammo, previous + count, CCOM_TYPE_INT32);
            goto done;
        }
    }
    g_pSysInterface->BeforeFormat()->SPrintF(key, "a%d", m_ammo);
    m_global->SetVal(key, name, CCOM_TYPE_STRING);
    if (count > 500)
        count = 500;
    m_global->SetVal(name, count, CCOM_TYPE_INT32);
    ++m_ammo;
done:
    return;
}

void CSaveInv::ClearAmmo()
{
    m_global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR key;
    MYSTR name;
    for (int i = 0; i < m_ammo; ++i)
    {
        g_pSysInterface->BeforeFormat()->SPrintF(key, "a%d", i);
        if (m_global->GetVal(key, name))
        {
            m_global->RemoveVal(name, 0);
            m_global->RemoveVal(key, 0);
        }
    }
    m_ammo = 0;
}

void CSaveInv::Clear()
{
    ClearAmmo();
    m_global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR key;
    MYSTR name;
    int i;
    for (i = 0; i < m_selected; ++i)
    {
        g_pSysInterface->BeforeFormat()->SPrintF(key, "s%d", i);
        m_global->RemoveVal(key, 0);
    }
    for (i = 0; i < m_chooseable; ++i)
    {
        g_pSysInterface->BeforeFormat()->SPrintF(key, "c%d", i);
        m_global->RemoveVal(key, 0);
    }
    m_selected = 0;
    m_chooseable = 0;
}

void CSaveInv::ClearSelected()
{
    m_global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR key;
    MYSTR name;
    for (int i = 0; i < m_selected; ++i)
    {
        g_pSysInterface->BeforeFormat()->SPrintF(key, "s%d", i);
        m_global->RemoveVal(key, 0);
    }
    m_selected = 0;
}

void CSaveInv::SelectWeapon(const char* name, bool keep)
{
    m_global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR key;
    MYSTR selected;
    MYSTR last;
    MYSTR weapon;
    for (int i = 0; i < m_chooseable; ++i)
    {
        g_pSysInterface->BeforeFormat()->SPrintF(key, "c%d", i);
        m_global->GetVal(key, weapon);
        if (!strcmp(name, weapon))
        {
            g_pSysInterface->BeforeFormat()->SPrintF(selected, "s%d", m_selected);
            m_global->SetVal(selected, name, CCOM_TYPE_STRING);
            ++m_selected;
            int difficulty = CComRead(g_pSysInterface->m_engine->GetGlobalCom(), "lethed");
            if (difficulty == 3 && !keep)
            {
                g_pSysInterface->BeforeFormat()->SPrintF(last, "c%d", m_chooseable - 1);
                m_global->GetVal(last, weapon);
                m_global->SetVal(key, (char*)weapon, CCOM_TYPE_STRING);
                m_global->RemoveVal(last, 0);
                --m_chooseable;
            }
            break;
        }
    }
}

MYSTR CSaveInv::GetSelectedWeapon(int index)
{
    m_global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR key;
    MYSTR result;
    g_pSysInterface->BeforeFormat()->SPrintF(key, "s%d", index);
    m_global->GetVal(key, result);
    return result;
}

int CSaveInv::GetNrSelected()
{
    return m_selected;
}

int CSaveInv::GetNrAmmo()
{
    return m_ammo;
}

int CSaveInv::GetNrChooseable()
{
    return m_chooseable;
}

MYSTR CSaveInv::GetChooseable(int index)
{
    m_global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR key;
    MYSTR result;
    g_pSysInterface->BeforeFormat()->SPrintF(key, "c%d", index);
    m_global->GetVal(key, result);
    return result;
}

MYSTR CSaveInv::GetAmmo(int index, int& count)
{
    m_global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR key;
    MYSTR result;
    g_pSysInterface->BeforeFormat()->SPrintF(key, "a%d", index);
    m_global->GetVal(key, result);
    m_global->GetVal(result, &count);
    return result;
}

int CSaveInv::GetNrStatistics()
{
    return m_statistics;
}

void CSaveInv::SetStatistics(sStatStruct stats)
{
    m_global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR prefix;
    MYSTR key;
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s0", stats.scene);
    if (!m_global->GetVal(key, prefix))
        ++m_statistics;
    g_pSysInterface->BeforeFormat()->SPrintF(prefix, "%s", stats.scene);
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", (char*)prefix, 0);
    m_global->SetVal(key, stats.scene, CCOM_TYPE_STRING);

    unsigned int value = (stats.shotsFired & 0xffff) | (stats.closeEncounters << 16);
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", (char*)prefix, 1);
    m_global->SetVal(key, value, CCOM_TYPE_INT32);

    value = (stats.headshots & 0xffff) | (stats.alerts << 16);
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", (char*)prefix, 2);
    m_global->SetVal(key, value, CCOM_TYPE_INT32);

    value = (stats.enemiesKilled & 0xffff) | (stats.enemiesHarmed << 16);
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", (char*)prefix, 3);
    m_global->SetVal(key, value, CCOM_TYPE_INT32);

    value = (stats.innocentsKilled & 0xffff) | (stats.innocentsHarmed << 16);
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", (char*)prefix, 4);
    m_global->SetVal(key, value, CCOM_TYPE_INT32);

    value = (stats.stealth & 0x7ff) | ((stats.aggression & 0x7ff) << 11)
          | ((unsigned int)stats.savesUsed << 22);
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", (char*)prefix, 5);
    m_global->SetVal(key, value, CCOM_TYPE_INT32);

    value = stats.seconds;
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", (char*)prefix, 6);
    m_global->SetVal(key, value, CCOM_TYPE_INT32);
}

sStatStruct CSaveInv::GetStatistics(const char* scene)
{
    sStatStruct stats;
    int value;
    MYSTR prefix;
    MYSTR key;
    g_pSysInterface->BeforeFormat()->SPrintF(prefix, "%s", scene);
    key = prefix;
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", (char*)prefix, 0);
    if (!m_global->GetVal(key, stats.scene))
    {
        // A missing scene only clears the name. The remaining fields are unspecified.
        strcpy(stats.scene, "");
        return stats;
    }
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", (char*)prefix, 1);
    m_global->GetVal(key, &value);
    stats.shotsFired = value & 0xffff;
    stats.closeEncounters = value >> 16;
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", (char*)prefix, 2);
    m_global->GetVal(key, &value);
    stats.headshots = value & 0xffff;
    stats.alerts = value >> 16;
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", (char*)prefix, 3);
    m_global->GetVal(key, &value);
    stats.enemiesKilled = value & 0xffff;
    stats.enemiesHarmed = value >> 16;
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", (char*)prefix, 4);
    m_global->GetVal(key, &value);
    stats.innocentsKilled = value & 0xffff;
    stats.innocentsHarmed = value >> 16;
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", (char*)prefix, 5);
    m_global->GetVal(key, &value);
    stats.stealth = value & 0x7ff;
    stats.aggression = (value >> 11) & 0x7ff;
    stats.savesUsed = (value >> 22) & 0x3ff;
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", (char*)prefix, 6);
    m_global->GetVal(key, &value);
    stats.seconds = value;
    return stats;
}

sStatStruct CSaveInv::GetStatistics(int index)
{
    return GetStatistics(s_asLevelname[index].scene);
}

MYSTR CSaveInv::Crypt(MYSTR name)
{
    // Windows reserves 64 bytes here. The inventory stores short
    // scene, weapon and ammunition identifiers in this representation.
    const char* text = name;
    char buffer[64];
    unsigned int i;
    for (i = 0; i < name.Length(); ++i)
        buffer[i] = text[i] ^ 0xed;
    buffer[i] = 0;
    MYSTR result(buffer);
    return result;
}

MYSTR CSaveInv::Crypt(const char* name)
{
    MYSTR result(name);
    result = Crypt(result);
    return result;
}

CSaveInventory::CSaveInventory()
{
}

CSaveInventory::~CSaveInventory()
{
}

bool CSaveInventory::LoadVectors(CSaveInvBuffer* buffer)
{
    buffer->ResetPosition();
    if (!m_header.Load(buffer))
        return false;
    if (!m_chooseableWeapon.Load(buffer))
        return false;
    if (!m_selectedWeapon.Load(buffer))
        return false;
    if (!m_statistics.Load(buffer))
        return false;
    if (!m_ammo.Load(buffer))
        return false;
    return true;
}

bool CSaveInventory::SaveVectors(CSaveInvBuffer* buffer)
{
    buffer->Clear();
    if (m_header.Save(buffer) &&
        m_chooseableWeapon.Save(buffer) &&
        m_selectedWeapon.Save(buffer) &&
        m_statistics.Save(buffer) &&
        m_ammo.Save(buffer))
        return true;
    return false;
}

bool CSaveInventory::LoadInv(char* path)
{
    if (!g_pSysFile->Exists(path, false))
        return false;
    CSaveInvBuffer buffer;
    buffer.SetByteCount(g_pSysFile->GetSize(path, false));
    if (!buffer.ByteCount())
        return false;
    if (!g_pSysFile->Load(path, buffer.Data(), buffer.ByteCount(), 0, false))
        return false;
    return LoadVectors(&buffer);
}

bool CSaveInventory::SaveInv(char* path)
{
    CSaveInvBuffer buffer;
    if (SaveVectors(&buffer))
    {
        void* file = g_pSysFile->Create(path);
        if (file)
        {
            unsigned int count = buffer.ByteCount();
            if (g_pSysFile->WriteTo(file, buffer.Data(), count))
            {
                g_pSysFile->Close(file);
                return true;
            }
            g_pSysFile->Close(file);
            g_pSysFile->Delete(path);
        }
    }
    return false;
}

void CSaveInventory::AddHeader(CHeader item)
{
    m_header.AddItem(item);
}

void CSaveInventory::AddChooseableWeapon(CChooseableWeapon item)
{
    m_chooseableWeapon.AddItem(item);
}

void CSaveInventory::AddSelectedWeapon(CSelectedWeapon item)
{
    m_selectedWeapon.AddItem(item);
}

void CSaveInventory::AddStatistics(CStatistics item)
{
    m_statistics.AddItem(item);
}

void CSaveInventory::AddAmmo(CAmmo item)
{
    m_ammo.AddItem(item);
}

int CSaveInventory::GetNrOfChooseableWeapons()
{
    return m_chooseableWeapon.GetNoOfData();
}

int CSaveInventory::GetNrOfSelectedWeapons()
{
    return m_selectedWeapon.GetNoOfData();
}

int CSaveInventory::GetNrOfStatistics()
{
    return m_statistics.GetNoOfData();
}

int CSaveInventory::GetNrOfAmmo()
{
    return m_ammo.GetNoOfData();
}

CHeader* CSaveInventory::GetPtrHeader(int index)
{
    return m_header.GetPtrElement(index);
}

CChooseableWeapon* CSaveInventory::GetPtrChooseableWeapon(int index)
{
    return m_chooseableWeapon.GetPtrElement(index);
}

CSelectedWeapon* CSaveInventory::GetPtrSelectedWeapon(int index)
{
    return m_selectedWeapon.GetPtrElement(index);
}

CAmmo* CSaveInventory::GetPtrAmmo(int index)
{
    return m_ammo.GetPtrElement(index);
}

CStatistics* CSaveInventory::GetPtrStatistics(int index)
{
    return m_statistics.GetPtrElement(index);
}

// The name overload survives in SLUS. Windows retains the indexed one.
inline CStatistics* CSaveInventory::GetPtrStatistics(const char* name)
{
    for (int i = 0; i < GetNrOfStatistics(); ++i)
        if (!strcmp(name, m_statistics.GetPtrElement(i)->m_name))
            return m_statistics.GetPtrElement(i);
    return 0;
}

template<class T>
inline CSaveVector<T>::CSaveVector()
{
    m_last = -1;
    m_capacity = 2;
    m_data = new T[m_capacity];
}

template<class T>
inline CSaveVector<T>::~CSaveVector()
{
    delete[] m_data;
}

template<class T>
inline bool CSaveVector<T>::Load(CSaveInvBuffer* buffer)
{
    int count;
    T item;
    if (buffer->Read(&count, sizeof(count)) != sizeof(count))
        return false;
    for (int i = 0; i < count; ++i)
    {
        if (buffer->Read(&item, sizeof(T)) != sizeof(T))
            return false;
        AddItem(item);
    }
    return true;
}

template<class T>
inline bool CSaveVector<T>::Save(CSaveInvBuffer* buffer)
{
    int count = GetNoOfData();
    return buffer->Write(&count, sizeof(count)) && buffer->Write(m_data, count * sizeof(T));
}

template<class T>
void CSaveVector<T>::AddItem(const T& item)
{
    if (++m_last < m_capacity)
    {
        m_data[m_last] = item;
        return;
    }
    T* old = m_data;
    m_capacity *= 2;
    m_data = new T[m_capacity];
    for (int i = 0; i < m_last; ++i)
        m_data[i] = old[i];
    m_data[m_last] = item;
    delete[] old;
}

template<class T>
inline int CSaveVector<T>::GetNoOfData()
{
    return m_last + 1;
}

template<class T>
inline T* CSaveVector<T>::GetPtrElement(int index)
{
    if (index > m_last)
        return 0;
    return m_data + index;
}
