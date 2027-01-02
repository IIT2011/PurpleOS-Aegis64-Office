/*
 * Purple OS / Aegis64 input event translator implementation.
 */
#include "purpleos_input.hxx"

namespace purpleos {

uint16_t translateModifiers(uint32_t purpleMods)
{
    uint16_t out = 0;
    if (purpleMods & PURPLE_MOD_SHIFT) out |= LO_KEY_SHIFT;
    if (purpleMods & PURPLE_MOD_CTRL)  out |= LO_KEY_MOD1;
    if (purpleMods & PURPLE_MOD_ALT)   out |= LO_KEY_MOD2;
    if (purpleMods & PURPLE_MOD_META)  out |= LO_KEY_MOD3;
    return out;
}

TranslatedKey translateKey(uint32_t purpleCode, uint32_t purpleMods)
{
    const uint16_t mods = translateModifiers(purpleMods);
    TranslatedKey out{};

    /* F1..F12 */
    if (purpleCode >= PK_F1 && purpleCode <= PK_F12)
    {
        out.vclKeyCode = static_cast<uint16_t>((LO_KEY_F1 + (purpleCode - PK_F1)) | mods);
        return out;
    }

    /* Special navigation & editing keys */
    switch (purpleCode)
    {
        case PK_ENTER:
        case PK_CR:
            out.vclKeyCode = LO_KEY_RETURN | mods;
            return out;
        case PK_BACKSPACE:
        case PK_DEL_ASCII:
            out.vclKeyCode = LO_KEY_BACKSPACE | mods;
            return out;
        case PK_TAB:
            out.vclKeyCode = LO_KEY_TAB | mods;
            return out;
        case PK_ESCAPE:
            out.vclKeyCode = LO_KEY_ESCAPE | mods;
            return out;
        case PK_LEFT:
            out.vclKeyCode = LO_KEY_LEFT | mods;
            return out;
        case PK_RIGHT:
            out.vclKeyCode = LO_KEY_RIGHT | mods;
            return out;
        case PK_UP:
            out.vclKeyCode = LO_KEY_UP | mods;
            return out;
        case PK_DOWN:
            out.vclKeyCode = LO_KEY_DOWN | mods;
            return out;
        case PK_HOME:
            out.vclKeyCode = LO_KEY_HOME | mods;
            return out;
        case PK_END:
            out.vclKeyCode = LO_KEY_END | mods;
            return out;
        case PK_PAGEUP:
            out.vclKeyCode = LO_KEY_PAGEUP | mods;
            return out;
        case PK_PAGEDOWN:
            out.vclKeyCode = LO_KEY_PAGEDOWN | mods;
            return out;
        case PK_INSERT:
            out.vclKeyCode = LO_KEY_INSERT | mods;
            return out;
        case PK_DELETE:
            out.vclKeyCode = LO_KEY_DELETE | mods;
            return out;
        default:
            break;
    }

    /* Printable ASCII letters: normalize to LO_KEY_A..Z for shortcuts. */
    if (purpleCode >= 'a' && purpleCode <= 'z')
    {
        out.vclKeyCode = static_cast<uint16_t>((LO_KEY_A + (purpleCode - 'a')) | mods);
        out.charCode = (mods & (LO_KEY_MOD1 | LO_KEY_MOD2))
            ? 0
            : static_cast<uint16_t>((mods & LO_KEY_SHIFT) ? (purpleCode - 32) : purpleCode);
        return out;
    }
    if (purpleCode >= 'A' && purpleCode <= 'Z')
    {
        out.vclKeyCode = static_cast<uint16_t>((LO_KEY_A + (purpleCode - 'A')) | mods);
        out.charCode = (mods & (LO_KEY_MOD1 | LO_KEY_MOD2))
            ? 0
            : static_cast<uint16_t>(purpleCode);
        return out;
    }
    if (purpleCode >= '0' && purpleCode <= '9')
    {
        out.vclKeyCode = static_cast<uint16_t>((LO_KEY_NUM0 + (purpleCode - '0')) | mods);
        out.charCode = (mods & (LO_KEY_MOD1 | LO_KEY_MOD2))
            ? 0
            : static_cast<uint16_t>(purpleCode);
        return out;
    }
    if (purpleCode == ' ')
    {
        out.vclKeyCode = LO_KEY_SPACE | mods;
        out.charCode = (mods & (LO_KEY_MOD1 | LO_KEY_MOD2)) ? 0 : ' ';
        return out;
    }
    if (purpleCode > 0x20 && purpleCode < 0x7f)
    {
        out.vclKeyCode = static_cast<uint16_t>(mods);
        out.charCode = static_cast<uint16_t>(purpleCode);
        return out;
    }
    /* ASCII control bytes (Ctrl+A..Z, excluding BS/TAB/LF/CR already handled above) */
    if (purpleCode >= 1 && purpleCode <= 26)
    {
        out.vclKeyCode = static_cast<uint16_t>((LO_KEY_A + (purpleCode - 1)) | LO_KEY_MOD1 | mods);
        out.charCode = 0;
        return out;
    }
    return out;
}

uint16_t translateMouseButton(uint32_t purpleButton)
{
    switch (purpleButton)
    {
        case 0:
        case 1: return LO_MOUSE_LEFT;
        case 2: return LO_MOUSE_RIGHT;
        case 3: return LO_MOUSE_MIDDLE;
        default: return 0;
    }
}

TranslatedWheel translateWheel(int32_t rawDeltaX, int32_t rawDeltaY, uint32_t purpleMods)
{
    TranslatedWheel out{};
    out.modifiers = translateModifiers(purpleMods);
    if (rawDeltaX != 0 && rawDeltaY == 0)
    {
        out.horizontal = true;
        out.deltaX = rawDeltaX;
    }
    else
    {
        out.horizontal = false;
        out.deltaY = rawDeltaY;
    }
    return out;
}

} // namespace purpleos
