/*
 * Purple OS / Aegis64 compositor surface manager for LibreOffice VCL.
 *
 * Manages damage tracking, stride-safe ARGB32 frame presentation, and live
 * resize synchronization against Purple OS's native compositor window ABI
 * (`SYS_WINDOW_CREATE`, `SYS_WINDOW_PRESENT`, `SYS_WINDOW_SIZE`,
 * `SYS_WINDOW_CLOSE`). Zero X11, Wayland, GTK, or Qt dependencies.
 */
#pragma once

#include <cstdint>
#include <vector>

namespace purpleos {

struct DirtyRect {
    int32_t x = 0;
    int32_t y = 0;
    int32_t w = 0;
    int32_t h = 0;

    bool empty() const { return w <= 0 || h <= 0; }
};

class CompositorSurface final {
public:
    CompositorSurface() = default;
    ~CompositorSurface();

    bool ensureCreated(uint32_t width, uint32_t height, const char* title);
    void destroy();

    void markDirty(int32_t x, int32_t y, int32_t w, int32_t h);
    void markFullDirty();
    bool hasDirty() const { return m_dirty; }

    /*
     * Copy a Cairo ARGB32 surface (with arbitrary row stride in bytes) into
     * a tightly packed 32-bit buffer and present it to the Purple OS compositor.
     * Skips the syscall entirely if no region has been dirtied since last frame.
     */
    bool presentArgb32(const uint8_t* srcBytes, uint32_t width, uint32_t height, uint32_t strideBytes);

    /* Query current compositor window size and report true if resized. */
    bool pollResize(uint32_t& outW, uint32_t& outH);

    uint32_t width() const { return m_width; }
    uint32_t height() const { return m_height; }
    bool isOpen() const { return m_open; }

private:
    std::vector<uint32_t> m_packed;
    DirtyRect m_damage{};
    uint32_t m_width = 0;
    uint32_t m_height = 0;
    bool m_dirty = false;
    bool m_open = false;
};

} // namespace purpleos
