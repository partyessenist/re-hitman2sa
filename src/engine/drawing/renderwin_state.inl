unsigned int ZRenderD3DWindowState::GetTextureStageCount()
{
    return m_textureStages;
}

void ZRenderD3DWindowState::SetTextureStageCount(unsigned int count)
{
    m_textureStages = count;
}

ZRenderD3DWindowState* ZRenderD3DWindowState::GetWindowState()
{
    return m_self;
}
