#ifndef REH2_CHUNK_H
#define REH2_CHUNK_H

// PS2 chunk.h, filesystem.cpp types 590 through 619. CHUNKFILE is a
// variable-length record. Its two flag bits select the on-disk header.
#pragma pack(push, 1)
class CHUNKFILE
{
    struct TYPE0 {};
    struct TYPE1
    {
        int DataOffset;
        int NrDataPieces;
        int PieceSizes[1];
    };
    struct TYPE2
    {
        int DataOffset;
        int NrChunks;
    };
    struct TYPE3
    {
        int DataOffset;
        int NrChunks;
        int NrDataPieces;
        int PieceSizes[1];
    };

    int Name;
    int m_lTotalSize;
    union
    {
        TYPE0 Type0;
        TYPE1 Type1;
        TYPE2 Type2;
        TYPE3 Type3;
    };

    unsigned int GetTotalSize() { return m_lTotalSize & 0x3fffffff; }

public:
    CHUNKFILE* FindChild(int name)
    {
        CHUNKFILE* child = FirstChild();
        if (child)
        {
            // The signed bound rejects nonpositive counts. The unsigned
            // cursor preserves VC6's separate count check in this reader.
            for (unsigned int count = ChildCount(); static_cast<int>(count) > 0; --count)
            {
                if (child->GetName() == name)
                    return child;
                child = reinterpret_cast<CHUNKFILE*>(
                    reinterpret_cast<char*>(child) + child->GetTotalSize());
            }
        }
        return 0;
    }

    int DataSize()
    {
        switch (m_lTotalSize & 0xc0000000)
        {
        case 0x40000000: return GetTotalSize() - Type1.DataOffset;
        case 0x80000000: return GetTotalSize() - Type2.DataOffset;
        case 0xc0000000: return GetTotalSize() - Type3.DataOffset;
        default: return m_lTotalSize - 8;
        }
    }

    void* Data()
    {
        switch (m_lTotalSize & 0xc0000000)
        {
        case 0x40000000: return reinterpret_cast<char*>(this) + Type1.DataOffset;
        case 0x80000000: return reinterpret_cast<char*>(this) + Type2.DataOffset;
        case 0xc0000000: return reinterpret_cast<char*>(this) + Type3.DataOffset;
        default:
            return &Type0;
        }
    }

    int GetFileLen()
    {
        CHUNKFILE* after = Next();
        return reinterpret_cast<char*>(after) - reinterpret_cast<char*>(this);
    }

    int CountData()
    {
        if (!DataSize())
            return 0;
        int NrEles = 1;
        switch (m_lTotalSize & 0xc0000000)
        {
        case 0x40000000: NrEles = Type1.NrDataPieces; break;
        case 0xc0000000: NrEles = Type3.NrDataPieces; break;
        }
        return NrEles;
    }

    int ChildCount()
    {
        if (m_lTotalSize & 0x80000000)
        {
            if (m_lTotalSize & 0x40000000)
                return Type3.NrChunks;
            return Type2.NrChunks;
        }
        return 0;
    }

    int GetName() { return Name; }

    CHUNKFILE* Next()
    {
        return reinterpret_cast<CHUNKFILE*>(reinterpret_cast<char*>(this) + GetTotalSize());
    }

    void* GetData(int name, int* pieces = 0)
    {
        CHUNKFILE* child = FirstChild();
        if (child)
        {
            for (int count = ChildCount(); count > 0; --count)
            {
                if (child->GetName() == name)
                {
                    if (pieces)
                    {
                        switch (child->m_lTotalSize & 0xc0000000)
                        {
                        case 0x40000000: *pieces = child->Type1.NrDataPieces; break;
                        case 0xc0000000: *pieces = child->Type3.NrDataPieces; break;
                        default: *pieces = 1;
                        }
                    }
                    return child->Data();
                }
                child = child->Next();
            }
        }
        return 0;
    }

    CHUNKFILE* FirstChild()
    {
        if (m_lTotalSize & static_cast<int>(0x80000000))
        {
            if ((m_lTotalSize >> 30) & 1)
                return reinterpret_cast<CHUNKFILE*>(Type3.PieceSizes + Type3.NrDataPieces);
            return reinterpret_cast<CHUNKFILE*>(&Type2 + 1);
        }
        return 0;
    }
};
#pragma pack(pop)

class CHUNK;

// Filesystem STABS 643 and 649-651 identify this 20-byte list node, its
// constructor and ReplaceData. Only CHUNK manipulates the list.
class CHUNKDATA
{
    friend class CHUNK;

protected:
    CHUNK* Parent;
    CHUNKDATA* Prev;
    CHUNKDATA* Next;
    char* Data;
    int Size;

    CHUNKDATA(void* data, int size, CHUNK* parent, CHUNKDATA* before);
    ~CHUNKDATA();
    void ReplaceData(const void* data, int size);
};

// PS2 CHUNKFILE::MakeChunk names the editable type. Member and virtual
// method names below are inferred from the Windows tree and file layout.
class CHUNK
{
    friend class CHUNKDATA;

public:
    CHUNK(CHUNK* source, CHUNK* parent);
    CHUNK(int name, CHUNK* parent = 0, int index = -1);

    virtual void Copy(CHUNK* source);
    virtual void CopyData(CHUNK* destination);
    virtual CHUNK* AddChild(int name);
    virtual void Write(char** output);
    virtual int BuildHeader(bool merge);
    virtual ~CHUNK();
    // VC6 emits the three overloads in reverse order.
    virtual void Add(char* text);
    virtual void Add(void* data, int size);
    virtual CHUNK* Add(int name);
    virtual void CopyDataFrom(CHUNK* destination, int first);
    virtual int ChildCount();
    virtual int CountData();
    virtual CHUNK* FindChild(int name);
    virtual int ChildIndex(CHUNK* child);
    virtual CHUNK* GetChild(int index);
    virtual void* GetData(int index);
    virtual int DataSize(int index);
    virtual int GetFileLen();
    virtual int GetLong(int index);
    virtual float GetFloat(int index);
    virtual double GetDouble(int index);
    virtual char* GetString(int index);
    virtual char GetChar(int index);
    virtual void InsertData(int index, void* data, int size);
    virtual void PrintDir(int indent);
    virtual void DeleteData(int index);
    virtual void ReplaceData(int index, const void* data, int size);
    virtual void Save(char* output, bool merge);
    virtual void SetParent(CHUNK* parent, int index);

private:
    CHUNKDATA* DataAt(int index);
    void ClearIndex();
    void ClearData();
    void Unlink();
    void AppendTo(CHUNK* parent);

    int m_totalSize;
    int m_headerSize;
    int* m_header;
    int m_indexSize;
    CHUNKDATA** m_index;
    CHUNKDATA* m_firstData;
    CHUNKDATA* m_lastData;
    int m_name;
    CHUNK* m_firstChild;
    CHUNK* m_lastChild;
    CHUNK* m_parent;
    CHUNK* m_next;
    CHUNK* m_prev;
};

#endif
