#ifndef RENDER_D3D_TEXT_INL
#define RENDER_D3D_TEXT_INL

#include "engine/drawing/_wintel/renderwintel.h"
#include "RenderD3DMeshVertex.h"
#include "RenderD3DDrawMode.h"

extern float g_fontCoordinates[256][2];

static inline void SetOverlayPosition(ZRenderD3DMeshVertex& vertex, float x, float y)
{
    vertex.position[0] = x;
    vertex.position[1] = y;
    vertex.position[2] = 1.0f;
}

// Windows sign-extends the character before indexing the font atlas.
static __forceinline void SetGlyph(ZRenderD3DMeshVertex* vertices, char ch,
    float x, float y, float dx, float dy)
{
    float u = g_fontCoordinates[ch][0];
    float v = g_fontCoordinates[ch][1];
    vertices[0].uv[0] = u;
    vertices[0].uv[1] = v + 6.0f / 128.0f;
    SetOverlayPosition(vertices[0], x, y);
    vertices[1].uv[0] = u + 5.0f / 128.0f;
    vertices[1].uv[1] = v + 6.0f / 128.0f;
    SetOverlayPosition(vertices[1], x + dx, y);
    vertices[2].uv[0] = u;
    vertices[2].uv[1] = v;
    SetOverlayPosition(vertices[2], x, y + dy);
    vertices[3].uv[0] = u + 5.0f / 128.0f;
    vertices[3].uv[1] = v;
    SetOverlayPosition(vertices[3], x + dx, y + dy);
}

inline void ZRenderD3DResourceParent::SetTextViewport(float& width, float& height)
{
    PlotStatCounters(GetTextSizeY() - 1);
    width = static_cast<float>(GetSizeX());
    height = static_cast<float>(GetSizeY());
    SetViewport(0, 0, width, height);
}

inline void ZRenderD3DResourceParent::DrawTextRows(
    char* text, int columns, int rows, const float& width, const float& height, bool direct)
{
    unsigned short indices[4] = { 0, 1, 2, 3 };
    ZRenderD3DMeshVertex vertices[4];
    float dx = GetLetterSizeX() * (2.0f / width);
    float dy = GetLetterSizeY() * (2.0f / height);
    float y = 1.0f - dy;
    int offset = 0;
    for (int row = 0; row < rows; ++row, y -= dy, offset += columns)
    {
        char* cursor = text + offset;
        // The parent and device paths test opposite edges.
        if (direct ? y < -1.0f : y > 1.0f)
            continue;

        float x = -1.0f;
        for (int col = 0; col < columns; ++col, ++cursor, x += dx)
        {
            char ch = *cursor;
            if (ch && ch != '\n' && ch != ' ')
            {
                SetGlyph(vertices, ch, x, y, dx, dy);
                vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = 0xffffffff;
                DrawIndexedMesh(MeshPrimitive::TriangleStrip, vertices, 4, indices, 4);
            }
        }
    }
}

#endif
