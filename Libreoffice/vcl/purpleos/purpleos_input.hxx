/*
 * Purple OS / Aegis64 input event translator for LibreOffice VCL.
 *
 * Maps Purple OS compositor/USB-HID keycodes, modifier masks, mouse buttons,
 * and scroll deltas to LibreOffice's canonical `KEY_*` / `MOUSE_*` constants.
 * Pure C++20 with zero X11, Wayland, or GTK dependencies.
 */
#pragma once

#include <cstdint>

namespace purpleos {

/* Purple OS compositor modifier bitmask (ev.modifiers). */
enum PurpleOSMod : uint32_t {
    PURPLE_MOD_SHIFT = 1u << 0,
    PURPLE_MOD_CTRL  = 1u << 1,
    PURPLE_MOD_ALT   = 1u << 2,
    PURPLE_MOD_META  = 1u << 3,
};

/* LibreOffice VCL modifier bits (include/vcl/keycodes.hxx). */
constexpr uint16_t LO_KEY_SHIFT = 0x1000;
constexpr uint16_t LO_KEY_MOD1  = 0x2000; /* Ctrl */
constexpr uint16_t LO_KEY_MOD2  = 0x4000; /* Alt  */
constexpr uint16_t LO_KEY_MOD3  = 0x8000; /* Meta */

/* LibreOffice VCL mouse button bits (include/vcl/event.hxx). */
constexpr uint16_t LO_MOUSE_LEFT   = 0x0001;
constexpr uint16_t LO_MOUSE_MIDDLE = 0x0002;
constexpr uint16_t LO_MOUSE_RIGHT  = 0x0004;

/* Canonical AWT/VCL non-printable key codes (css::awt::Key). */
constexpr uint16_t LO_KEY_NUM0       = 256;
constexpr uint16_t LO_KEY_A          = 512;
constexpr uint16_t LO_KEY_F1         = 768;
constexpr uint16_t LO_KEY_DOWN       = 1024;
constexpr uint16_t LO_KEY_UP         = 1025;
constexpr uint16_t LO_KEY_LEFT       = 1026;
constexpr uint16_t LO_KEY_RIGHT      = 1027;
constexpr uint16_t LO_KEY_HOME       = 1028;
constexpr uint16_t LO_KEY_END        = 1029;
constexpr uint16_t LO_KEY_PAGEUP     = 1030;
constexpr uint16_t LO_KEY_PAGEDOWN   = 1031;
constexpr uint16_t LO_KEY_RETURN     = 1280;
constexpr uint16_t LO_KEY_ESCAPE     = 1281;
constexpr uint16_t LO_KEY_TAB        = 1282;
constexpr uint16_t LO_KEY_BACKSPACE  = 1283;
constexpr uint16_t LO_KEY_SPACE      = 1284;
constexpr uint16_t LO_KEY_INSERT     = 1285;
constexpr uint16_t LO_KEY_DELETE     = 1286;

/* Purple OS compositor special keycode tokens (above Unicode BMP control). */
enum PurpleOSSpecialKey : uint32_t {
    PK_ENTER     = '\n',
    PK_CR        = '\r',
    PK_BACKSPACE = 0x08,
    PK_DEL_ASCII = 0x7f,
    PK_TAB       = '\t',
    PK_ESCAPE    = 0x1b,
    PK_LEFT      = 0x1001,
    PK_RIGHT     = 0x1002,
    PK_UP        = 0x1003,
    PK_DOWN      = 0x1004,
    PK_HOME      = 0x1005,
    PK_END       = 0x1006,
    PK_PAGEUP    = 0x1007,
    PK_PAGEDOWN  = 0x1008,
    PK_INSERT    = 0x1009,
    PK_DELETE    = 0x100a,
    PK_F1        = 0x1101, /* .. PK_F12 = 0x110c */
    PK_F12       = 0x110c,
};

struct TranslatedKey {
    uint16_t vclKeyCode = 0;   /* Includes modifier bits (LO_KEY_SHIFT/MOD1/...) */
    uint16_t charCode   = 0;   /* Printable UTF-16 code unit, 0 for non-printable */
};

struct TranslatedWheel {
    int32_t deltaX = 0;
    int32_t deltaY = 0;
    uint16_t modifiers = 0;
    bool horizontal = false;
};

uint16_t translateModifiers(uint32_t purpleMods);
TranslatedKey translateKey(uint32_t purpleCode, uint32_t purpleMods);
uint16_t translateMouseButton(uint32_t purpleButton);
TranslatedWheel translateWheel(int32_t rawDeltaX, int32_t rawDeltaY, uint32_t purpleMods);

} // namespace purpleos
