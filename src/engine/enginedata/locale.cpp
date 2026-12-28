#include "resourcecollection.h"
#include "engine/system/sysfile.h"
#include "engine/system/sysmemnew.h"
#include <new.h>
#include <string.h>

void Resource::SetKey(const char* key)
{
    int input = 0;
    int output = 0;
    while (key[input] == '/')
        ++input;
    do
    {
        if (key[input] == '/')
        {
            m_key[output] = '/';
            m_filename[output] = '/';
            while (key[input + 1] == '/')
                ++input;
        }
        else
            m_key[output] = m_filename[output] = key[input];
        ++input;
        ++output;
    } while (key[input]);

    strcpy(m_filename + output, ".wav");
}

void Resource::SetData(char* data)
{
    m_data = data;
}

const char* Resource::GetText()
{
    if (m_data[0] & 1)
        return m_data + 1;
    return "";
}

const char* Resource::GetFilename()
{
    return m_filename;
}

const char* Resource::GetMetaInfo()
{
    if (m_data[0] & 2)
    {
        unsigned int offset = 1;
        if (m_data[0] & 1)
            offset = strlen(m_data + 1) + 2;
        return m_data + offset;
    }
    return 0;
}

ResourceCollection::ResourceCollection()
{
    m_buffer = 0;
}

inline void ResourceCollection::ReleaseBuffer()
{
    if (m_buffer)
        delete[] m_buffer;
}

inline void ResourceCollection::SetBuffer(char* buffer)
{
    ReleaseBuffer();
    m_buffer = buffer;
}

void ResourceCollection::LoadFile(char* path)
{
    int size = g_pSysFile->GetSize(path, 0);
    if (size > 0)
    {
        ReleaseBuffer();
        m_buffer = new char[size];
        g_pSysFile->Load(path, m_buffer, size, 0, 0);
    }
}

ResourceCollection::~ResourceCollection()
{
    ReleaseBuffer();
}

char* ResourceCollection::Lookup(const char* key, const char* buffer)
{
    for (;;)
    {
        while (*key == '/')
            ++key;
        int length = 0;
        while (key[length] != '/' && key[length])
            ++length;

        // Each node stores a count byte and one unaligned offset per entry
        // after the first. Offsets are relative to the end of that table.
        const unsigned char count = static_cast<unsigned char>(*buffer);
        const int* offsets = reinterpret_cast<const int*>(buffer + 1);
        const int start = 1 + (count - 1) * 4;
        int first = 0;
        int remaining = count;
        while (remaining > 0)
        {
            const int half = remaining >> 1;
            const int mid = first + half;
            const int offset = mid ? offsets[mid - 1] : 0;
            if (strnicmp(buffer + start + offset, key, length) < 0)
            {
                first = mid + 1;
                remaining -= half + 1;
            }
            else
                remaining = half;
        }

        const int offset = start + (first ? offsets[first - 1] : 0);
        if (first >= count || strnicmp(buffer + offset, key, length))
            return 0;
        buffer += offset + length + 1;
        if (!key[length])
            return buffer[-1] ? 0 : const_cast<char*>(buffer);
        key += length + 1;
    }
}

bool ResourceCollection::HasResource(const char* key)
{
    if (!m_buffer)
        return false;
    return Lookup(key, m_buffer) ? true : false;
}

Resource* ResourceCollection::GetResource(const char* key, Resource* result)
{
    if (m_buffer)
    {
        char* data = Lookup(key, m_buffer);
        if (data)
        {
            result->SetKey(key);
            result->SetData(data);
            return result;
        }
    }
    return 0;
}

const char* ResourceCollection::GetResourceText(const char* id)
{
    Resource result;
    if (GetResource(id, &result))
        return result.GetText();
    return 0;
}

const char* ResourceCollection::GetResourceText(const char* group, const char* id)
{
    char path[200];
    unsigned int length = strlen(group);
    if (length)
    {
        strcpy(path, group);
        path[length++] = '/';
    }
    strcpy(path + length, id);
    const char* result = GetResourceText(path);
    if (!result)
        result = id;
    return result;
}
