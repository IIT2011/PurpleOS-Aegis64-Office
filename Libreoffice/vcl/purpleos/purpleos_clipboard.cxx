/*
 * Purple OS / Aegis64 clipboard adapter for LibreOffice VCL.
 *
 * Connects LibreOffice copy/paste operations to the verified Aegis64
 * SYS_CLIPBOARD_PUSH (0x1111) and SYS_CLIPBOARD_GET (0x1112) syscalls.
 */
#include "purpleos_bridge.h"

#include <cstring>
#include <string>

namespace purpleos {

class PurpleOSClipboard final
{
public:
    bool setTextUtf8(const std::string& text, bool isPrivate = false)
    {
        return purpleos_clipboard_push(text.c_str(), isPrivate ? 1 : 0) >= 0;
    }

    bool getTextUtf8(std::string& outText, uint32_t index = 0) const
    {
        constexpr size_t kMaxClipboardBytes = 64 * 1024;
        outText.assign(kMaxClipboardBytes, '\0');
        const int64_t n = purpleos_clipboard_get(index, outText.data(), outText.size());
        if (n < 0)
        {
            outText.clear();
            return false;
        }
        const size_t len = static_cast<size_t>(n) < outText.size()
                               ? static_cast<size_t>(n)
                               : outText.size();
        outText.resize(len);
        // Trim trailing NUL if the kernel returned a NUL-terminated buffer.
        const size_t nul = outText.find('\0');
        if (nul != std::string::npos)
            outText.resize(nul);
        return true;
    }
};

static PurpleOSClipboard g_clipboard;

extern "C" int purpleos_clipboard_write_text(const char* utf8, int is_private)
{
    if (!utf8)
        return -1;
    return g_clipboard.setTextUtf8(std::string(utf8), is_private != 0) ? 0 : -1;
}

extern "C" int64_t purpleos_clipboard_read_text(char* out_buf, size_t cap)
{
    if (!out_buf || cap == 0)
        return -1;
    std::string text;
    if (!g_clipboard.getTextUtf8(text, 0))
        return -1;
    const size_t copy_len = text.size() < (cap - 1) ? text.size() : (cap - 1);
    std::memcpy(out_buf, text.data(), copy_len);
    out_buf[copy_len] = '\0';
    return static_cast<int64_t>(copy_len);
}

} // namespace purpleos
