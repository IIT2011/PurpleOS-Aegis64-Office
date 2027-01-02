/*
 * Purple OS / Aegis64 compositor surface manager implementation.
 */
#include "purpleos_compositor.hxx"
#include "purpleos_bridge.h"

#include <algorithm>
#include <cstring>

namespace purpleos {

CompositorSurface::~CompositorSurface()
{
    destroy();
}

bool CompositorSurface::ensureCreated(uint32_t width, uint32_t height, const char* title)
{
    if (width == 0 || height == 0)
        return false;
    if (m_open)
        return true;
    const int64_t r = purpleos_window_create(width, height, title ? title : "LibreOffice");
    if (r < 0)
        return false;
    m_width = width;
    m_height = height;
    m_open = true;
    markFullDirty();
    return true;
}

void CompositorSurface::destroy()
{
    if (m_open)
    {
        (void)purpleos_window_close();
        m_open = false;
    }
    m_packed.clear();
    m_width = 0;
    m_height = 0;
    m_dirty = false;
    m_damage = {};
}

void CompositorSurface::markDirty(int32_t x, int32_t y, int32_t w, int32_t h)
{
    if (w <= 0 || h <= 0)
        return;
    if (!m_dirty)
    {
        m_damage = {x, y, w, h};
        m_dirty = true;
        return;
    }
    const int32_t x0 = std::min(m_damage.x, x);
    const int32_t y0 = std::min(m_damage.y, y);
    const int32_t x1 = std::max(m_damage.x + m_damage.w, x + w);
    const int32_t y1 = std::max(m_damage.y + m_damage.h, y + h);
    m_damage = {x0, y0, x1 - x0, y1 - y0};
}

void CompositorSurface::markFullDirty()
{
    m_damage = {0, 0, static_cast<int32_t>(m_width), static_cast<int32_t>(m_height)};
    m_dirty = true;
}

bool CompositorSurface::presentArgb32(
    const uint8_t* srcBytes,
    uint32_t width,
    uint32_t height,
    uint32_t strideBytes)
{
    if (!srcBytes || width == 0 || height == 0 || strideBytes < width * 4)
        return false;

    if (!m_open)
    {
        if (!ensureCreated(width, height, "LibreOffice"))
            return false;
    }

    if (width != m_width || height != m_height)
    {
        m_width = width;
        m_height = height;
        markFullDirty();
    }

    if (!m_dirty)
        return true;

    uint32_t dstW = width;
    uint32_t dstH = height;
    uint32_t winW = 0, winH = 0;
    if (purpleos_window_size(&winW, &winH) >= 0 && winW > 0 && winH > 0)
    {
        dstW = winW;
        dstH = winH;
    }

    const size_t pixelCount = static_cast<size_t>(dstW) * static_cast<size_t>(dstH);
    if (m_packed.size() != pixelCount)
        m_packed.resize(pixelCount);

    if (dstW == width && dstH == height && strideBytes == width * 4)
    {
        std::memcpy(m_packed.data(), srcBytes, pixelCount * 4);
    }
    else
    {
        std::fill(m_packed.begin(), m_packed.end(), 0xff1e1e2eU);
        const uint32_t copyW = std::min(width, dstW);
        const uint32_t copyH = std::min(height, dstH);
        const uint32_t copyBytes = copyW * 4;
        for (uint32_t row = 0; row < copyH; ++row)
        {
            std::memcpy(
                m_packed.data() + static_cast<size_t>(row) * dstW,
                srcBytes + static_cast<size_t>(row) * strideBytes,
                copyBytes);
        }
    }

    const int64_t r = purpleos_window_present(m_packed.data(), dstW, dstH);
    if (r >= 0)
    {
        m_dirty = false;
        m_damage = {};
        return true;
    }
    return false;
}

bool CompositorSurface::pollResize(uint32_t& outW, uint32_t& outH)
{
    uint32_t w = 0, h = 0;
    if (purpleos_window_size(&w, &h) < 0 || w == 0 || h == 0)
        return false;
    outW = w;
    outH = h;
    if (w != m_width || h != m_height)
    {
        m_width = w;
        m_height = h;
        markFullDirty();
        return true;
    }
    return false;
}

} // namespace purpleos
