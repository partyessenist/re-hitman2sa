#ifndef REH2_CCHKPNTLST_H
#define REH2_CCHKPNTLST_H

#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

class CChkPntLst
{
public:
    struct Vertex
    {
        float length;
        float pos[3];
    };

    explicit CChkPntLst(int capacity)
    {
        m_length = 0.0f;
        m_count = capacity;
        m_current = 0;
        m_vertices = 0;
        m_flags = 0;
        if (capacity)
        {
            m_vertices = new Vertex[capacity];
            m_flags = new int[capacity];
            m_indices = new unsigned short[capacity];
            for (int i = 0; i < capacity; ++i)
            {
                m_flags[i] = 0;
                m_indices[i] = 0;
            }
        }
    }

    ~CChkPntLst()
    {
        if (m_vertices)
            delete[] m_vertices;
        if (m_flags)
            delete[] m_flags;
        if (m_indices)
            delete[] m_indices;
    }

    int GetVertAtLen(float length)
    {
        while (m_current > 0 && m_vertices[m_current].length > length)
            --m_current;
        while (m_current < m_count - 1 && m_vertices[m_current].length <= length)
            ++m_current;
        return m_current;
    }

    void GetDirAtVert(float* direction, int i)
    {
        if (i != m_count - 1)
            vsub(direction, m_vertices[i + 1].pos, m_vertices[i].pos);
        else
            vsub(direction, m_vertices[i].pos, m_vertices[i - 1].pos);
    }

    void GetPosAtLen(float* pos, float length)
    {
        if (length < 0.0f)
            vcpy(pos, m_vertices[0].pos);
        else if (length >= m_length)
            vcpy(pos, m_vertices[m_count - 1].pos);
        else
        {
            int i = GetVertAtLen(length);
            vsub(pos, m_vertices[i].pos, m_vertices[i - 1].pos);
            float start = m_vertices[i - 1].length;
            float span = m_vertices[i].length - start;
            if (fast_fabs(span) > 1.0f / 8192.0f)
                vscalar(pos, (length - start) / span);
            vadd(pos, m_vertices[i - 1].pos);
        }
    }

    void GetDirAtLen(float* direction, float length)
    {
        if (length < 0.0f)
            vsub(direction, m_vertices[1].pos, m_vertices[0].pos);
        else if (length >= m_length)
            vsub(direction, m_vertices[m_count - 1].pos, m_vertices[m_count - 2].pos);
        else
        {
            int i = GetVertAtLen(length);
            vsub(direction, m_vertices[i].pos, m_vertices[i - 1].pos);
        }
    }

    int m_current;
    float m_length;
    int m_count;
    Vertex* m_vertices;
    int* m_flags;
    unsigned short* m_indices;
};

#endif
