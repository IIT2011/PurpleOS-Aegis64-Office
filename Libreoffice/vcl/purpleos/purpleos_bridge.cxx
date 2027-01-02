/*
 * Purple OS / Aegis64 syscall bridge implementation for LibreOffice.
 */
#include "purpleos_bridge.h"

extern "C" {

static uint64_t g_window_handle = 1;

int64_t purpleos_window_create(uint32_t width, uint32_t height, const char* title)
{
    int64_t existing = purpleos_syscall3(PURPLE_SYS_WINDOW_SIZE, g_window_handle, 0, 0);
    if (existing > 0)
        return static_cast<int64_t>(g_window_handle);
    int64_t h = purpleos_syscall3(
        PURPLE_SYS_WINDOW_CREATE,
        reinterpret_cast<uint64_t>(title ? title : "LibreOffice"),
        static_cast<uint64_t>(width),
        static_cast<uint64_t>(height));
    if (h > 0)
        g_window_handle = static_cast<uint64_t>(h);
    return h;
}

int64_t purpleos_window_close(void)
{
    return purpleos_syscall3(PURPLE_SYS_WINDOW_CLOSE, g_window_handle, 0, 0);
}

int64_t purpleos_window_present(const uint32_t* argb32_pixels, uint32_t width, uint32_t height)
{
    const uint64_t byte_len = static_cast<uint64_t>(width) * static_cast<uint64_t>(height) * 4ULL;
    return purpleos_syscall3(
        PURPLE_SYS_WINDOW_PRESENT,
        g_window_handle,
        reinterpret_cast<uint64_t>(argb32_pixels),
        byte_len);
}

int64_t purpleos_window_poll(struct PurpleOSEvent* out_event)
{
    return purpleos_syscall3(
        PURPLE_SYS_WINDOW_POLL,
        g_window_handle,
        reinterpret_cast<uint64_t>(out_event),
        0);
}

int64_t purpleos_window_size(uint32_t* out_w, uint32_t* out_h)
{
    int64_t packed = purpleos_syscall3(PURPLE_SYS_WINDOW_SIZE, g_window_handle, 0, 0);
    if (packed <= 0)
        return packed < 0 ? packed : -1;
    if (out_w)
        *out_w = static_cast<uint32_t>(static_cast<uint64_t>(packed) >> 32);
    if (out_h)
        *out_h = static_cast<uint32_t>(static_cast<uint64_t>(packed) & 0xFFFFFFFFULL);
    return 0;
}

uint64_t purpleos_ticks_ms(void)
{
    int64_t t = purpleos_syscall3(PURPLE_SYS_SYSTEM_TICKS, 0, 0, 0);
    return t > 0 ? static_cast<uint64_t>(t) : 0;
}

int64_t purpleos_clipboard_push(const char* utf8, int is_private)
{
    return purpleos_syscall3(
        PURPLE_SYS_CLIPBOARD_PUSH,
        reinterpret_cast<uint64_t>(utf8),
        static_cast<uint64_t>(is_private ? 1 : 0),
        0);
}

int64_t purpleos_clipboard_get(uint32_t index, char* out_buf, size_t cap)
{
    return purpleos_syscall3(
        PURPLE_SYS_CLIPBOARD_GET,
        static_cast<uint64_t>(index),
        reinterpret_cast<uint64_t>(out_buf),
        static_cast<uint64_t>(cap));
}

int64_t purpleos_notify(const char* title, const char* body, uint64_t level)
{
    return purpleos_syscall3(
        PURPLE_SYS_NOTIFICATION_SEND,
        reinterpret_cast<uint64_t>(title),
        reinterpret_cast<uint64_t>(body),
        level);
}

void purpleos_console_write(const char* text, size_t len)
{
    (void)purpleos_syscall3(
        PURPLE_SYS_CONSOLE_WRITE,
        reinterpret_cast<uint64_t>(text),
        static_cast<uint64_t>(len),
        0);
}

void* purpleos_mmap(size_t len)
{
    int64_t addr = purpleos_syscall3(PURPLE_SYS_MEMORY_MAP, static_cast<uint64_t>(len), 0, 0);
    return addr > 0 ? reinterpret_cast<void*>(static_cast<uintptr_t>(addr)) : nullptr;
}

int purpleos_munmap(void* addr)
{
    int64_t r = purpleos_syscall3(
        PURPLE_SYS_MEMORY_UNMAP,
        reinterpret_cast<uint64_t>(addr),
        0,
        0);
    return r >= 0 ? 0 : -1;
}

} // extern "C"

int64_t purpleos_app_menu_export(uint64_t window_id, const char* spec, size_t len)
{
    if (len > 4096)
        return -22; /* -EINVAL */
    return purpleos_syscall3(
        PURPLE_SYS_APP_MENU_EXPORT,
        window_id,
        reinterpret_cast<uint64_t>(spec),
        static_cast<uint64_t>(len));
}

int64_t purpleos_audio_pcm_start(void)
{
    return purpleos_syscall3(PURPLE_SYS_AUDIO_PCM, 0, 0, 0);
}

int64_t purpleos_audio_pcm_stop(void)
{
    return purpleos_syscall3(PURPLE_SYS_AUDIO_PCM, 1, 0, 0);
}

int64_t purpleos_audio_pcm_submit(const void* data, size_t len)
{
    if (!data || len == 0)
        return 0;
    const size_t chunk = len > 16384 ? 16384 : len;
    return purpleos_syscall3(
        PURPLE_SYS_AUDIO_PCM,
        2,
        reinterpret_cast<uint64_t>(data),
        static_cast<uint64_t>(chunk));
}

int64_t purpleos_audio_pcm_query(void)
{
    return purpleos_syscall3(PURPLE_SYS_AUDIO_PCM, 3, 0, 0);
}
