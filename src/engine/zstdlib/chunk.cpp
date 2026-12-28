#include "chunk.h"
#include "engine/system/module_new.h"
#include <string.h>

CHUNK::CHUNK(CHUNK* source, CHUNK* parent)
{
    m_header = 0;
    m_firstChild = 0;
    m_lastChild = 0;
    m_index = 0;
    m_indexSize = 0;
    m_firstData = 0;
    m_lastData = 0;
    m_name = source->m_name;
    m_parent = 0;
    m_prev = 0;
    m_next = 0;
    SetParent(parent, -1);

    for (CHUNK* child = source->m_firstChild; child; child = child->m_next)
        new CHUNK(child, this);
    source->CopyData(this);
}

CHUNK::CHUNK(int name, CHUNK* parent, int index)
{
    m_header = 0;
    m_firstChild = 0;
    m_lastChild = 0;
    m_index = 0;
    m_indexSize = 0;
    m_firstData = 0;
    m_lastData = 0;
    m_name = name;
    m_parent = 0;
    m_prev = 0;
    m_next = 0;
    SetParent(parent, index);
}

inline void CHUNK::ClearIndex()
{
    if (m_index)
    {
        delete[] m_index;
        m_index = 0;
    }
    m_indexSize = 0;
}

inline void CHUNK::Unlink()
{
    if (m_parent)
    {
        if (m_prev)
            m_prev->m_next = m_next;
        else
            m_parent->m_firstChild = m_next;
        if (m_next)
            m_next->m_prev = m_prev;
        else
            m_parent->m_lastChild = m_prev;
        m_prev = m_next = 0;
    }
}

inline CHUNKDATA::~CHUNKDATA()
{
    if (Prev)
        Prev->Next = Next;
    else
        Parent->m_firstData = Next;
    if (Next)
        Next->Prev = Prev;
    else
        Parent->m_lastData = Prev;
    Prev = Next = 0;
    delete[] Data;
}

inline void CHUNK::ClearData()
{
    while (m_firstData)
        delete m_firstData;
    ClearIndex();
}

// Keep the complete destructor callable from the deleting destructor.
#pragma auto_inline(off)
CHUNK::~CHUNK()
{
    ClearIndex();
    if (m_header)
        delete[] m_header;
    while (m_firstChild)
        delete m_firstChild;
    ClearData();
    Unlink();
}

#pragma auto_inline(on)

void CHUNK::Copy(CHUNK* source)
{
    for (CHUNK* child = source->m_firstChild; child; child = child->m_next)
        new CHUNK(child, this);
    int count = source->CountData();
    for (int i = 0; i != count; ++i)
        Add(source->GetData(i), source->DataSize(i));
}

void CHUNK::CopyData(CHUNK* destination)
{
    int count = CountData();
    for (int i = 0; i != count; ++i)
        destination->Add(GetData(i), DataSize(i));
}

CHUNK* CHUNK::Add(int name)
{
    return AddChild(name);
}

void CHUNK::Add(void* data, int size)
{
    new CHUNKDATA(data, size, this, 0);
}

void CHUNK::Add(char* text)
{
    new CHUNKDATA(text, strlen(text) + 1, this, 0);
}

int CHUNK::BuildHeader(bool merge)
{
    m_totalSize = 0;
    int children = 0;
    int pieces = 0;
    for (CHUNK* child = m_firstChild; child; child = child->m_next)
    {
        ++children;
        m_totalSize += child->BuildHeader(merge);
        m_totalSize |= 0x80000000;
    }
    int childSize = m_totalSize & 0x3fffffff;
    for (CHUNKDATA* data = m_firstData; data; data = data->Next)
    {
        m_totalSize += data->Size;
        ++pieces;
    }
    m_totalSize = (m_totalSize + 3) & ~3;
    if (merge)
    {
        if (pieces > 1)
            pieces = 1;
    }
    else if (pieces > 1)
        m_totalSize |= 0x40000000;

    if (m_header)
        delete[] m_header;
    m_header = new int[pieces + 8];
    int* out = m_header;
    *out++ = m_name;
    ++out;
    // The top bits select CHUNKFILE TYPE0 through TYPE3. Children
    // precede the payload and piece lengths exclude the final alignment.
    if (m_totalSize & 0xc0000000)
    {
        ++out;
        if (m_totalSize & 0x80000000)
            *out++ = children;
        if (m_totalSize & 0x40000000)
        {
            *out++ = pieces;
            for (CHUNKDATA* piece = m_firstData; piece; piece = piece->Next)
                *out++ = piece->Size;
        }
        m_header[2] = childSize + (out - m_header) * 4;
    }
    m_headerSize = (out - m_header) * 4;
    m_totalSize += m_headerSize;
    m_header[1] = m_totalSize;
    return m_totalSize & 0x3fffffff;
}

void CHUNK::Write(char** output)
{
    memcpy(*output, m_header, m_headerSize);
    *output += m_headerSize;
    for (CHUNK* child = m_firstChild; child; child = child->m_next)
        child->Write(output);
    int bytes = 0;
    for (CHUNKDATA* data = m_firstData; data; data = data->Next)
    {
        memcpy(*output, data->Data, data->Size);
        *output += data->Size;
        bytes += data->Size;
    }
    int pad = ((bytes + 3) & ~3) - bytes;
    if (pad)
    {
        memset(*output, 0, pad);
        *output += pad;
    }
}

void CHUNK::Save(char* output, bool merge)
{
    BuildHeader(merge);
    Write(&output);
}

int CHUNK::GetFileLen()
{
    BuildHeader(false);
    return m_header[1] & 0x3fffffff;
}

void CHUNK::PrintDir(int indent)
{
    // The retail build retains the directory traversal without its output.
    if (!indent)
        BuildHeader(false);
    char* spaces = new char[indent + 1];
    memset(spaces, ' ', indent);
    spaces[indent] = 0;
    int count = CountData();
    for (int i = 0; i != count; ++i)
        DataSize(i);
    for (CHUNK* child = m_firstChild; child; child = child->m_next)
        child->PrintDir(indent + 6);
    delete[] spaces;
}

CHUNK* CHUNK::AddChild(int name)
{
    return new CHUNK(name, this);
}

inline CHUNKDATA* CHUNK::DataAt(int index)
{
    if (index < m_indexSize)
        return m_index[index];

    if (m_index)
        delete[] m_index;
    // Appends leave the existing prefix valid until a later index is needed.
    m_indexSize = CountData();
    m_index = new CHUNKDATA*[m_indexSize];
    int i = 0;
    for (CHUNKDATA* data = m_firstData; data; data = data->Next)
        m_index[i++] = data;
    if (index >= m_indexSize)
        return 0;
    return m_index[index];
}

void CHUNK::InsertData(int index, void* data, int size)
{
    CHUNKDATA* before = DataAt(index);
    if (before)
    {
        ClearIndex();
        new CHUNKDATA(data, size, this, before);
    }
}

void CHUNK::DeleteData(int index)
{
    if (index < 0)
    {
        while (m_firstData)
            delete m_firstData;
    }
    else
        delete DataAt(index);
    ClearIndex();
}

void CHUNK::CopyDataFrom(CHUNK* destination, int first)
{
    CHUNKDATA* data = m_firstData;
    for (int i = 0; i < first; ++i)
    {
        data = data->Next;
        if (!data)
            return;
    }
    while (data)
    {
        destination->Add(data->Data, data->Size);
        data = data->Next;
    }
}

inline void CHUNK::AppendTo(CHUNK* parent)
{
    m_prev = parent->m_lastChild;
    m_next = 0;
    if (parent->m_lastChild)
        parent->m_lastChild->m_next = this;
    else
        parent->m_firstChild = this;
    parent->m_lastChild = this;
}

void CHUNK::SetParent(CHUNK* parent, int index)
{
    Unlink();
    m_parent = parent;
    if (parent)
    {
        if (index != -1)
        {
            CHUNK* before = parent->CHUNK::GetChild(index);
            if (before)
            {
                m_prev = before->m_prev;
                m_next = before;
                if (m_prev)
                    m_prev->m_next = this;
                else
                    parent->m_firstChild = this;
                before->m_prev = this;
            }
            else
                AppendTo(parent);
        }
        else
            AppendTo(parent);
    }
    else
    {
        m_prev = 0;
        m_next = 0;
    }
}

inline void CHUNKDATA::ReplaceData(const void* data, int size)
{
    char* old = Data;
    Data = new char[size];
    memcpy(Data, data, size);
    Size = size;
    delete[] old;
}

void CHUNK::ReplaceData(int index, const void* data, int size)
{
    CHUNKDATA* piece = DataAt(index);
    if (piece)
        piece->ReplaceData(data, size);
}

void* CHUNK::GetData(int index)
{
    CHUNKDATA* piece = DataAt(index);
    return piece ? piece->Data : 0;
}

int CHUNK::GetLong(int index)
{
    return *static_cast<int*>(GetData(index));
}

float CHUNK::GetFloat(int index)
{
    return *static_cast<float*>(GetData(index));
}

double CHUNK::GetDouble(int index)
{
    return *static_cast<double*>(GetData(index));
}

char* CHUNK::GetString(int index)
{
    return static_cast<char*>(GetData(index));
}

char CHUNK::GetChar(int index)
{
    return *static_cast<char*>(GetData(index));
}

int CHUNK::DataSize(int index)
{
    CHUNKDATA* piece = DataAt(index);
    return piece ? piece->Size : 0;
}

int CHUNK::ChildCount()
{
    int count = 0;
    for (CHUNK* child = m_firstChild; child; child = child->m_next)
        ++count;
    return count;
}

int CHUNK::CountData()
{
    int count = 0;
    for (CHUNKDATA* data = m_firstData; data; data = data->Next)
        ++count;
    return count;
}

int CHUNK::ChildIndex(CHUNK* child)
{
    int index = 0;
    for (CHUNK* node = m_firstChild; node; node = node->m_next)
    {
        if (node == child)
            return index;
        ++index;
    }
    return -1;
}

CHUNK* CHUNK::GetChild(int index)
{
    CHUNK* node = m_firstChild;
    while (index--)
    {
        if (!node)
            return 0;
        node = node->m_next;
    }
    return node;
}

CHUNK* CHUNK::FindChild(int name)
{
    for (CHUNK* child = m_firstChild; child; child = child->m_next)
        if (child->m_name == name)
            return child;
    return 0;
}

CHUNKDATA::CHUNKDATA(void* data, int size, CHUNK* parent, CHUNKDATA* before)
{
    Data = new char[size];
    memcpy(Data, data, size);
    Size = size;
    Parent = parent;
    if (before)
    {
        Prev = before->Prev;
        Next = before;
        if (Prev)
            Prev->Next = this;
        else
            parent->m_firstData = this;
        before->Prev = this;
    }
    else
    {
        Prev = parent->m_lastData;
        Next = 0;
        if (parent->m_lastData)
            parent->m_lastData->Next = this;
        else
            parent->m_firstData = this;
        parent->m_lastData = this;
    }
}
