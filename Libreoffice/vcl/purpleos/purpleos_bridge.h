/*
 * Purple OS / Aegis64 syscall bridge for full LibreOffice port.
 *
 * Maps LibreOffice's VCL/SAL/avmedia/clipboard/timer calls onto the verified
 * Aegis64 ring-3 application ABI (`src/kernel/app_runtime.rs`, 0x1100+).
 *
 * This header is self-contained C/C++ with zero Linux/X11/Wayland/GTK deps.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Verified Aegis64 application ABI v1 syscall numbers (app_runtime.rs). */
enum PurpleOSSyscall : uint64_t {
    PURPLE_SYS_ABI_VERSION          = 0x1100,
    PURPLE_SYS_STARTUP              = 0x1101,
    PURPLE_SYS_WINDOW_CREATE        = 0x1102,
    PURPLE_SYS_WINDOW_CLOSE         = 0x1103,
    PURPLE_SYS_WINDOW_PRESENT       = 0x1104,
    PURPLE_SYS_WINDOW_POLL          = 0x1105,
    PURPLE_SYS_WINDOW_SIZE          = 0x1106,
    PURPLE_SYS_CONSOLE_WRITE        = 0x1107,
    PURPLE_SYS_MEMORY_MAP           = 0x1108,
    PURPLE_SYS_MEMORY_UNMAP         = 0x1109,
    PURPLE_SYS_PREFERENCE_GET       = 0x110e,
    PURPLE_SYS_PREFERENCE_SET       = 0x110f,
    PURPLE_SYS_NOTIFICATION_SEND    = 0x1110,
    PURPLE_SYS_CLIPBOARD_PUSH       = 0x1111,
    PURPLE_SYS_CLIPBOARD_GET        = 0x1112,
    PURPLE_SYS_SYSTEM_TICKS         = 0x1118,
    PURPLE_SYS_APP_MENU_EXPORT      = 0x1121,
    PURPLE_SYS_FILE_PICKER          = 0x1122,
    PURPLE_SYS_CLIPBOARD_TYPED      = 0x1123,
    PURPLE_SYS_AUDIO_PCM            = 0x1124,
};

/* Window event kinds returned by PURPLE_SYS_WINDOW_POLL. */
enum PurpleOSEventKind : uint32_t {
    PURPLE_EV_NONE      = 0,
    PURPLE_EV_KEY_DOWN  = 1,
    PURPLE_EV_KEY_UP    = 2,
    PURPLE_EV_MOUSE_MOV = 3,
    PURPLE_EV_MOUSE_DN  = 4,
    PURPLE_EV_MOUSE_UP  = 5,
    PURPLE_EV_SCROLL    = 6,
    PURPLE_EV_RESIZE    = 7,
    PURPLE_EV_CLOSE     = 8,
    PURPLE_EV_FOCUS_IN  = 9,
    PURPLE_EV_FOCUS_OUT = 10,
};

struct PurpleOSEvent {
    uint32_t kind;
    int32_t  x;
    int32_t  y;
    uint32_t code;      /* keycode, mouse button, or scroll delta */
    uint32_t modifiers; /* shift/ctrl/alt bitmask */
};

static inline int64_t purpleos_syscall3(uint64_t nr, uint64_t a0, uint64_t a1, uint64_t a2)
{
#if defined(__x86_64__) && defined(PURPLEOS)
    int64_t ret;
    __asm__ volatile(
        "syscall"
        : "=a"(ret)
        : "a"(nr), "D"(a0), "S"(a1), "d"(a2)
        : "rcx", "r11", "memory");
    return ret;
#else
    (void)nr; (void)a0; (void)a1; (void)a2;
    return -38; /* -ENOSYS on host check builds */
#endif
}

int64_t purpleos_window_create(uint32_t width, uint32_t height, const char* title);
int64_t purpleos_window_close(void);
int64_t purpleos_window_present(const uint32_t* argb32_pixels, uint32_t width, uint32_t height);
int64_t purpleos_window_poll(struct PurpleOSEvent* out_event);
int64_t purpleos_window_size(uint32_t* out_w, uint32_t* out_h);
uint64_t purpleos_ticks_ms(void);
int64_t purpleos_clipboard_push(const char* utf8, int is_private);
int64_t purpleos_clipboard_get(uint32_t index, char* out_buf, size_t cap);
int64_t purpleos_notify(const char* title, const char* body, uint64_t level);
void    purpleos_console_write(const char* text, size_t len);
void*   purpleos_mmap(size_t len);
int     purpleos_munmap(void* addr);

/* Verified Aegis64 0x1121 (Application Bar menu export, max 4096 B UTF-8) */
int64_t purpleos_app_menu_export(uint64_t window_id, const char* spec, size_t len);

/* Verified Aegis64 0x1124 (PCM audio sink, max 16384 B per call) */
int64_t purpleos_audio_pcm_start(void);
int64_t purpleos_audio_pcm_stop(void);
int64_t purpleos_audio_pcm_submit(const void* data, size_t len);
int64_t purpleos_audio_pcm_query(void);

#ifdef __cplusplus
}
#endif
